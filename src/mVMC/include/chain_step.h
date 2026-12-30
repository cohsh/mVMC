/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_STEP_H
#define MVMC_CHAIN_STEP_H

#include "chain_batch.h"
#include "chain_proposal.h"
#include "canonical_math.h"
#include "cuda_hops.h"
#include "hopping_draw.h"

#include "chain_lanes.h"
#include "chain_refresh.h"
#include "chain_sr.h"

/* One writer per label, with the same stream order on both backends.
 * All rows have been filled before the first one is overwritten. */
static CHAIN_FN inline void chainReduce(const ChainModel *m, size_t k) {
  if (m->rows) {
    /* The real overlap is a sum of outer products. Interchanging
     * two finite factors preserves the product and its accumulation
     * order. Keep both orientations for the existing SR interface. */
    const size_t rows = m->rows;
    const size_t i = k % rows, j = k / rows;
    const int overlap = !m->stored && j < rows;
    if (overlap && i > j) return;
    const double value = chainMoment(m, k);
    m->moments[k] = value;
    if (overlap && i < j) m->moments[i*rows+j] = value;
    return;
  }
  const size_t stride = (size_t)m->ng + m->nd;
  double sum = 0.0;
  for (int c = 0; c < m->count; ++c) {
    sum += m->green[(size_t)c*stride + k];
    if (!isfinite(sum)) break;
  }
  m->green[k] = sum;
}

#ifndef __CUDACC__
static int *chainSites(const ChainModel *m, const int *occupied) {
  int *idx = malloc((size_t)m->n * sizeof(int));
  if (idx)
    for (int i = 0; i < m->n; ++i) idx[i] = occupied[i] % m->sites;
  return idx;
}
#endif

/* The two orientations of a stored inverse need not be exact negatives.
 * Use the row for proposals and the column product for accepted updates. */
static CHAIN_FN inline double chainProposedPf(const ChainModel *m, const int *occupied,
    const double *inverse, double pf, int row, int dest, int *direct, const double *tile,
    const double *products) {
  const HopTarget hop = {row, dest};
  const int half = m->n / 2, first = row < half ? half : 0;
  const double next = pf * (products ?
      orderedHopDot(products, 1, NULL, occupied, hop, first, first + half, 1) : tile ?
      orderedHopDot(tile + row, m->n, m->slater + (size_t)dest * (2*m->sites),
                    occupied, hop, first, first + half, 1) :
      hopContraction(m->n, 2*m->sites, 1, m->slater, inverse, occupied, &hop, 0, 0, 1));
  const int unstable = !chainRegular(fabs(pf), fabs(next));
  if (direct) *direct = unstable;
  if (!unstable) return next;
#ifdef __CUDACC__
  /* Defer direct evaluation until the block agrees on the affected row. */
  return NAN;
#else
  int *idx = chainSites(m, occupied);
  if (!idx) return NAN;
  idx[row] = dest % m->sites;
  const double value = creal(ClassicProposalPfaffian(idx, NULL, 0, 1));
  free(idx);
  return value;
#endif
}

static CHAIN_FN inline int chainCharge(const int *cfg, int sites, int i) {
  return (cfg[i] >= 0) + (cfg[i+sites] >= 0) - 1;
}

/* Keep the original site order. The diagonal is zero and the table is
 * populated once per parameter set, including shared Jastrow indices. */
static CHAIN_FN inline double chainField(const ChainModel *m, const int *cfg, int i) {
#ifdef __CUDACC__
  /* pairIndex fills both orientations identically. Adjacent lanes can
   * read adjacent sites without changing the summation order. */
  const double *v = m->coupling + i;
  const size_t stride = m->sites;
#else
  const double *v = m->coupling + (size_t)i*m->sites;
  const size_t stride = 1;
#endif
  double h = 0;
  for (int k = 0; k < m->sites; ++k) h += chainCharge(cfg, m->sites, k) * v[k*stride];
  return h;
}

/* Start site sums on the first free warp when computing column products.
 * That caller already synchronizes at its product validity check. */
static CHAIN_FN inline void chainFields(const ChainModel *m, const int *cfg,
                                        double *field, int columns) {
  if (!field) return;
  int first = CHAIN_LANE;
#ifdef __CUDACC__
  first -= ((columns + warpSize - 1) / warpSize * warpSize) % CHAIN_WIDTH;
  if (first < 0) first += CHAIN_WIDTH;
#endif
  for (int i = first; i < m->sites; i += CHAIN_WIDTH)
    field[i] = chainField(m, cfg, i);
  if (!columns) CHAIN_SYNC();
}

/* Contract only the affected fields. The input planner admits the same
 * bounded charge channel as the ordinary transfer estimator. */
static CHAIN_FN inline double chainExponent(const ChainModel *m, const int *cfg,
                                            int from, int dest, const double *field) {
  const int sites = m->sites;
  const int i = from % sites, j = dest % sites;
  double exponent = 0;
  if (m->ngutz) {
    const int other = from < sites ? sites : 0;
    exponent = gutzExponent(-(cfg[i+other] >= 0), cfg[j+other] >= 0,
                            m->correlation[m->gutz[i]], m->correlation[m->gutz[j]]);
  }
  if (m->nj) {
    const double fi = field ? field[i] : chainField(m, cfg, i);
    const double fj = field ? field[j] : chainField(m, cfg, j);
    exponent += chargeFieldChange(fi, fj, m->coupling[(size_t)i*sites+j]);
  }
  return exponent;
}

/* The block repairs a small ratio directly without touching the current
 * inverse. Singular or unrepresentable values still require host replay. */
typedef struct {
  int pending, label[8];
  size_t count;
  double pf;
} ChainRepair;

#ifdef __CUDACC__
/* For a replacement row b of the occupied skew matrix A, the signed
 * Pfaffian ratio is (b A^-1)[row]. For any approximate inverse X let
 * R = I - A X. If rho = ||R||_1 < 1, then
 * |ratio| <= |(b X)[row]| + max |b X| rho / (1 - rho).
 * Directed rounding encloses every dot product. This rare check can
 * certify a rejection after a declined determinant, never an acceptance.
 * It cannot stand in for an observable or modify the sampled inverse. */
static __device__ __noinline__ int chainCertainRejection(const ChainModel *m,
    const int *occupied, const int *cfg, const double *inverse, HopTarget move,
    double draw, double *scratch) {
  const int n = m->n, j = CHAIN_LANE;
  if (draw <= 0 || n > CHAIN_WIDTH) return 0;
  const size_t stride = 2*m->sites;
  if (m->slater[(size_t)move.dest*stride+move.dest] != 0 ||
      (m->nj && !m->fieldMargin)) return 0;
  int valid = 1;
  if (j < n) {
    const double *x = inverse + (size_t)j*n;
    double norm = 0;
    /* Use column j of X = -transpose(inverse). The certificate does
     * not assume that the stored inverse is exactly skew. */
    for (int i = 0; i <= n; ++i) {
      const int u = i == n ? move.dest : occupied[i];
      const double *a = m->slater + (size_t)u*stride;
      double lo = -(double)(i == j), hi = lo;
      for (int k = 0; k < n; ++k) {
        const int v = occupied[k];
        const double value = a[v];
        valid &= isfinite(value) && value == -m->slater[(size_t)v*stride+u];
        lo = __fma_rd(value, -x[k], lo);
        hi = __fma_ru(value, -x[k], hi);
      }
      valid &= isfinite(lo) && isfinite(hi);
      const double magnitude = fmax(fabs(lo), fabs(hi));
      if (i == n) scratch[n+j] = magnitude;
      else norm = __dadd_ru(norm, magnitude);
    }
    scratch[j] = norm;
  }
  if (!CHAIN_ALL(valid)) return 0;
  int reject = 1;
  if (!j) {
    double rho = 0, peak = 0;
    for (int k = 0; k < n; ++k) {
      rho = fmax(rho, scratch[k]);
      peak = fmax(peak, scratch[n+k]);
    }
    const double exponent = __dadd_ru(chainExponent(m, cfg, occupied[move.row], move.dest, NULL),
                                      m->fieldMargin);
    reject = 0;
    if (rho < 1.0 && isfinite(exponent) && exponent < 128.0) {
      const double error = __ddiv_ru(__dmul_ru(peak, rho), __dsub_rd(1.0, rho));
      const double upper = __dadd_ru(scratch[n+move.row], error);
      /* exp(2x) <= 8^ceil(max(x,0)). Leave another factor of two
       * between the outward bound and the actual acceptance draw. */
      const int shift = 3*(int)ceil(fmax(0.0, exponent));
      reject = __dmul_ru(upper, __dmul_ru(upper, scalbn(1.0, shift))) < 0.5*draw;
    }
  }
  return CHAIN_ALL(reject);
}

static CHAIN_FN inline int chainDirectValue(const ChainModel *m, int *occupied,
    int row, int dest, double *scratch, int *pivots, ChainRepair *repair) {
  const int old = occupied[row];
  CHAIN_SYNC();
  if (!CHAIN_LANE) occupied[row] = dest;
  CHAIN_SYNC();
  const int valid = chainRefresh(m->n, 2*m->sites, occupied, m->slater, NULL,
                                 &repair->pf, scratch, pivots, NULL);
  CHAIN_SYNC();
  if (!CHAIN_LANE) {
    occupied[row] = old;
    ++repair->count;
  }
  CHAIN_SYNC();
  return valid;
}
#endif

#include "chain_observable.h"

/* Every lane must finish reading the old inverse before any lane writes.
 * A caller that still mirrors the host optionally retains the product. */
static CHAIN_FN inline int chainUpdate(int n, int sites2, const double *slater,
    double *inverse, const int *occupied, HopTarget move,
    double *product, double *scaled, double *mirror,
    const ChainModel *chain, const int *cfg, double *field, int narrow) {
  /* A paired correction preserves both exact zero blocks. A full
   * reconstruction has to establish that invariant again. */
  const int columns = narrow ? n/2 : n;
  const int first = move.row < columns ? 0 : columns;
  int valid = 1;
  for (int k = CHAIN_LANE; k < columns; k += CHAIN_WIDTH) {
    const int j = first + k;
    const double value = hopContraction(n, sites2, 1, slater, inverse, occupied, &move,
                                        j, 1, chain != NULL);
    product[j] = value;
    if (narrow) product[columns - first + k] = 0.0;
    if (mirror) mirror[j] = value;
    valid &= isfinite(value) && (j != move.row || fabs(value) >= DBL_MIN);
  }
  chainFields(chain, cfg, field, columns);
  if (!CHAIN_ALL(valid)) return 0;
  if (!CHAIN_CORRECT(n, move.row, inverse, product, scaled, n%2 == 0, narrow)) return 0;
  CHAIN_SYNC();
  return 1;
}

/* Rejections preserve the state. On a device, evaluate a short prefix
 * of the proposal stream against that one state in parallel. Only the
 * first transition or numerical exception can terminate the prefix.
 * A serial host worker never needs to read ahead. */
#ifdef __CUDACC__
enum { ChainWindow = 32, ChainStarts = 5 * ChainWindow };
#else
enum { ChainWindow = 1, ChainStarts = 1 };
#endif

typedef struct {
  HopTarget move;
  int valid, after, action;
  double draw, logNext;
} ChainProposal;

typedef struct {
  SFMTStream random;
  ChainRepair repair;
#ifdef __CUDACC__
  /* Keep the cooperative working vectors close to the block. The
   * original allocations cover larger states without truncation. */
  int labels[256], slots[512];
  double product[256], scaled[256], field[256];
#endif
  ChainProposal proposals[ChainStarts];
  int start[ChainWindow];
  double pf, logWeight;
  int length, used, sinceRefresh, paired, previous;
} ChainStep;

static CHAIN_FN inline void chainDecode(const ChainModel *m, SFMTBlock *blocks,
    const int *occupied, const int *cfg, int cursor, int bounded, ChainProposal *p) {
  p->valid = drawSingleHop(blocks, &cursor, m->sites, m->n/2, occupied, cfg, NULL,
                           &p->move.row, &p->move.dest, bounded, m->electronFactor, m->siteFactor);
  if (p->valid < 0 || (bounded && p->valid && cursor == SFMT_WORDS)) {
    p->after = -1;
    return;
  }
  if (p->valid) p->draw = sfmtReal(sfmtTake(blocks, &cursor));
  p->after = cursor;
}

/* Destination retries consume a variable number of words. Decode possible
 * starts concurrently with private cursors, then follow only the links
 * reachable from the current cursor. The window bounds work, never retries. */
static CHAIN_FN inline void chainDraw(const ChainModel *m, ChainStep *s,
    const int *occupied, const int *cfg, int remaining) {
  const int base = s->random.idx;
  if (m->localParts >= 0) {
    /* Each proposal consumes exactly four words. A refill can only
     * occur in the first proposal, with a single writer to the stream. */
    int length = (SFMT_WORDS - base) / 4;
    if (!length) length = 1;
    if (length > ChainWindow) length = ChainWindow;
    if (length > remaining) length = remaining;
    const int t = CHAIN_LANE;
    if (t < length) {
      ChainProposal *p = s->proposals + t;
      int cursor = base + 4*t;
      const uint32_t branch = sfmtTake(s->random.blocks, &cursor);
      const uint32_t a = sfmtTake(s->random.blocks, &cursor);
      const uint32_t b = sfmtTake(s->random.blocks, &cursor);
      p->valid = chainMixedHop(m, cfg, branch, a, b, &p->move.row, &p->move.dest);
      p->draw = sfmtReal(sfmtTake(s->random.blocks, &cursor));
      p->after = cursor;
      s->start[t] = t;
    }
    if (!t) s->length = length;
    CHAIN_SYNC();
    return;
  }
  if (ChainWindow > 1) {
    for (int t = CHAIN_LANE; t < ChainStarts; t += CHAIN_WIDTH)
      chainDecode(m, s->random.blocks, occupied, cfg, base+t, 1, s->proposals+t);
    CHAIN_SYNC();
  }
  if (CHAIN_LANE == 0) {
    int length = 0, t = 0;
    while (ChainWindow > 1 && length < ChainWindow && length < remaining && t < ChainStarts) {
      const int next = s->proposals[t].after;
      if (next < 0) break;
      s->start[length++] = t;
      t = next - base;
    }
    if (!length) {
      /* Only the committed leading draw can refill SFMT. All readers
       * of the old block have finished before this point. */
      chainDecode(m, s->random.blocks, occupied, cfg, base, 0, s->proposals);
      s->start[length++] = 0;
    }
    s->length = length;
  }
  CHAIN_SYNC();
}

static CHAIN_FN inline int chainDecision(const ChainModel *m, const ChainStep *s,
    const int *occupied, const int *cfg, const double *inverse, const double *field,
    ChainProposal *p, const double *repaired, const double *products) {
  if (!p->valid) return 0;
  const int row = p->move.row, dest = p->move.dest;
  int direct = 1;
  const double next = repaired ? *repaired :
      chainProposedPf(m, occupied, inverse, s->pf, row, dest, &direct, NULL, products);
  if (!isfinite(next)) return -2;
  const double draw = p->draw;
  const double logNext = next == 0 ? -INFINITY : log(fabs(next));
  for (;;) {
    const double exponent = chainExponent(m, cfg, occupied[row], dest, field);
    if (!isfinite(exponent)) return -1;
    const MVMCMetropolisDecision decision =
        realMetropolisDecision(s->logWeight, logNext, exponent, 1.0, draw);
    if (!decision.valid) return -1;
#ifdef __CUDACC__
    if (draw > 0 && isfinite(logNext)) {
      const double scale = 1 + fabs(s->logWeight) + fabs(logNext) + fabs(exponent);
      const double margin = field ? m->fieldMargin : 0.0;
      if (fabs((double)decision.log_ratio - log(draw)) <= 128*DBL_EPSILON*scale + margin) {
        /* Rebuild only the two affected fields in the original order
         * and retry the same draw. A close log comparison with the
         * rebuilt values still requires extended precision on the host. */
        if (!margin) return -1;
        field = NULL;
        continue;
      }
    }
#endif
    if (!decision.accepted) return 0;
    break;
  }
  p->logNext = logNext;
  /* Once the fast ratio needed repair, never reuse that update even
   * when the direct value itself is well separated from zero. */
  return s->sinceRefresh >= m->sites || direct ? 2 : 1;
}

/* Correlation derivatives are integer counts. Even the sum of their
 * absolute increments fits exactly in binary64 under this site bound. */
static CHAIN_FN inline void chainCount(double *slot, int value, int parallel) {
#if defined(__CUDA_ARCH__) && __CUDA_ARCH__ >= 600
  if (parallel) {
    if (value) atomicAdd(slot, (double)value);
    return;
  }
#else
  (void)parallel;
#endif
  *slot += value;
}

static CHAIN_FN inline void chainColumn(const ChainModel *m, const int *occupied,
                                        const int *cfg, const double *inverse,
                                        double *output, double *tile) {
  double *column = tile ? tile : output;
  for (int i = CHAIN_LANE; i < m->rows; i += CHAIN_WIDTH) column[i] = i == 0;
  CHAIN_SYNC();
  int workers = 1;
#if defined(__CUDA_ARCH__) && __CUDA_ARCH__ >= 600
  if (m->sites <= (1 << 26)) workers = CHAIN_WIDTH;
#endif
  int count = m->sites, stride = 1;
  const unsigned short *sites = NULL;
#ifdef __CUDACC__
  /* Only charged sites contribute to a pair. Double occupancies also
   * belong to this list, so the same traversal covers on-site factors. */
  __shared__ unsigned short charged[ChainTransferLimit];
  if (m->nj && m->sites <= ChainTransferLimit) {
    count = chainPack(m, cfg, charged, ChainCharges);
    sites = charged;
    if (workers > 1) stride = warpSize;
  }
#endif
  if (CHAIN_LANE < workers) {
    const int lane = CHAIN_LANE % stride;
    for (int row = CHAIN_LANE/stride; row < count; row += workers/stride) {
      const int i = sites ? sites[row] : row;
      if (!lane && m->ngutz)
        chainCount(column + 1+m->gutz[i], chainDensity(cfg, i, i+m->sites), workers > 1);
      if (!m->nj) continue;
      const int charge = chainCharge(cfg, m->sites, i);
      if (!charge) continue;
      for (int col = row + 1 + lane; col < count; col += stride) {
        const int j = sites ? sites[col] : col;
        const int p = m->jastrow[(size_t)i*m->sites+j];
        chainCount(column + 1+m->ngutz+p, charge * chainCharge(cfg, m->sites, j), workers > 1);
      }
    }
  }
  chainDerivative(m, occupied, inverse, column + 1 + m->ngutz + m->nj);
  if (tile) {
    for (int i = CHAIN_LANE; i < m->rows; i += CHAIN_WIDTH) output[i] = column[i];
    CHAIN_SYNC();
  }
}

#ifndef __CUDACC__
static int chainBlockInverse(int n, const double *inverse) {
  /* Narrow updates skip both same-spin blocks. Never discard
   * residual entries of a general skew inverse to force that path. */
  const int half = n/2;
  for (int i = 0; i < n; ++i) {
    const double *block = inverse + (size_t)i*n + (i < half ? 0 : half);
    for (int j = 0; j < half; ++j)
      if (block[j] != 0.0) return 0;
  }
  return 1;
}

static int chainFullRebuild(const ChainModel *m, const int *occupied, double *inverse,
    double *scratch, int *pivots, double *pf) {
  int *idx = chainSites(m, occupied);
  double *work = malloc((size_t)LapackLWork * sizeof(double));
  const int ok = idx && work && !rebuildProjection(idx, NULL, 0, 0, 0, pivots, work,
                                                    scratch, pf, inverse, NULL, NULL);
  free(idx);
  free(work);
  return ok && isnormal(*pf);
}
#endif

static CHAIN_FN inline int chainRebuild(const ChainModel *m, ChainStep *s, const int *occupied,
    double *inverse, double *scratch, int *pivots, ChainResult *result, double initial) {
  int validBlock, paired = 1;
  if (initial != 0.0) {
    if (!CHAIN_LANE) s->pf = initial;
  } else if (!chainRefresh(m->n, 2*m->sites, occupied, m->slater, inverse,
                           &s->pf, scratch, pivots, &validBlock)) {
    if (!validBlock) return 0;
#ifdef __CUDACC__
    /* Only a failure before the first successful rebuild leaves the
     * random cursor and occupations untouched. */
    if (!CHAIN_LANE && !result->refreshes) result->complete = ChainStartDeclined;
    return 0;
#else
    /* Retry a declined determinant using the original full skew
     * factorization, with private buffers for this OpenMP worker. */
    if (!chainFullRebuild(m, occupied, inverse, scratch, pivots, &s->pf)) return 0;
    paired = chainBlockInverse(m->n, inverse);
#endif
  }
  if (CHAIN_LANE == 0) {
    s->paired = paired;
    s->logWeight = log(fabs(s->pf));
    s->sinceRefresh = 0;
    ++result->refreshes;
  }
  CHAIN_SYNC();
  return 1;
}

static CHAIN_FN inline int chainDecline(ChainResult *result, int reason) {
  if (!CHAIN_LANE) result->complete = reason;
  return 0;
}

static CHAIN_FN inline int runChain(const ChainModel *m, int id, ChainStep *s, double *tile,
                                    double initial) {
  const int n = m->n, per = m->samples / m->count;
  const size_t offset = (size_t)id*n;
  int *occupied = m->occupied + offset, *cfg = m->cfg + 2*(size_t)id*m->sites;
  int *pivots = m->pivots + offset;
  double *inverse = m->inverse + offset*n, *scratch = m->scratch + offset*n;
  double *product = scratch, *scaled = scratch+n;
  double *field = m->nj ? m->fields + (size_t)id*m->sites : NULL;
#ifdef __CUDACC__
  if (n <= 256 && m->sites <= 256) {
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) s->labels[i] = occupied[i];
    occupied = s->labels;
    cfg = s->slots;
    product = s->product;
    scaled = s->scaled;
    field = m->nj ? s->field : NULL;
    CHAIN_SYNC();
  }
#endif
  ChainResult *result = m->result + id;
  /* One writer per operator over all visits of this walker. Reset the
   * accumulators on every new bin, including a complete host retry. */
  double *green = m->green + (size_t)id*(m->ng+m->nd);
  for (int i = CHAIN_LANE; i < m->ng+m->nd; i += CHAIN_WIDTH) green[i] = 0;
  if (CHAIN_LANE == 0) {
    s->random = m->streams[id];
    s->repair.count = 0;
    result->accepted = result->refreshes = result->complete = 0;
    result->bounded = 0;
  }
  if (!chainRebuild(m, s, occupied, inverse, scratch, pivots, result, initial)) return 0;
  for (int i = CHAIN_LANE; i < 2*m->sites; i += CHAIN_WIDTH) cfg[i] = -1;
  CHAIN_SYNC();
  for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) cfg[occupied[i]] = i;
  CHAIN_SYNC();
  /* When one lane per site is available, build the ordered fields once
   * per configuration. Rejections, direct ratio checks and observations
   * preserve the charges. A scalar worker needs only two fields per hop. */
  double *cached = m->sites <= CHAIN_WIDTH ? field : NULL;
  chainFields(m, cfg, cached, 0);
  int incremental = 0;
#ifdef __CUDACC__
  incremental = cached && m->fieldMargin > 0.0;
#endif
  for (int sample = -m->warmup; sample < per; ++sample) {
    int changed = sample <= 0;
    for (int k = 0; k < m->interval;) {
      chainDraw(m, s, occupied, cfg, m->interval-k);
      const double *products = NULL;
#ifdef __CUDACC__
      /* Distribute the independent terms of each proposed row across
       * a warp. The deciding lanes still sum in electron order. Reuse
       * the measurement tile between visits, including after a rejection. */
      if (m->stageProducts) {
        const int half = n/2, pitch = half | 1;
        for (int t = CHAIN_LANE/warpSize; t < s->length; t += CHAIN_WIDTH/warpSize) {
          const ChainProposal *p = s->proposals + s->start[t];
          if (!p->valid) continue;
          const int row = p->move.row;
          const int first = row < half ? half : 0;
          const double *line = inverse + (size_t)row*n + first;
          const double *v = m->slater + (size_t)p->move.dest*(2*m->sites);
          for (int j = CHAIN_LANE % warpSize; j < half; j += warpSize)
            tile[t*pitch+j] = __dmul_rn(line[j], v[occupied[first+j]]);
        }
        CHAIN_SYNC();
        if (CHAIN_LANE < ChainWindow) products = tile + CHAIN_LANE*pitch;
      }
#endif
      if (CHAIN_LANE < ChainWindow) {
        int status = 0;
        if (CHAIN_LANE < s->length) {
          ChainProposal *p = s->proposals + s->start[CHAIN_LANE];
          status = chainDecision(m, s, occupied, cfg, inverse, cached, p, NULL, products);
          p->action = status;
        }
        /* Acceptance and every exceptional status stop speculative work.
         * Only the random words up to that proposal may be consumed. */
        int used = 1;
#ifdef __CUDACC__
        const unsigned stop = __ballot_sync(0xffffffffu, status != 0);
        used = stop ? __ffs(stop) : s->length;
#endif
        if (!CHAIN_LANE) {
          s->used = used;
          s->random.idx = s->proposals[s->start[used-1]].after;
        }
      }
      CHAIN_SYNC();
      const int used = s->used;
      ChainProposal *chosen = s->proposals + s->start[used-1];
      int action = chosen->action;
      const HopTarget move = chosen->move;
      k += used;
      CHAIN_SYNC();
#ifdef __CUDACC__
      if (action == -2) {
        if (!chainDirectValue(m, occupied, move.row, move.dest, scratch, pivots, &s->repair)) {
          if (chainCertainRejection(m, occupied, cfg, inverse, move, chosen->draw, scratch)) {
            if (!CHAIN_LANE) ++result->bounded;
            continue;
          }
          return chainDecline(result, ChainRatioDeclined);
        }
        if (!CHAIN_LANE)
          chosen->action = chainDecision(m, s, occupied, cfg, inverse, cached, chosen, &s->repair.pf, NULL);
        CHAIN_SYNC();
        action = chosen->action;
        CHAIN_SYNC();
      }
#endif
      if (action < 0) return chainDecline(result, ChainDecisionDeclined);
      if (!action) continue;
      changed = 1;
      if (CHAIN_LANE == 0) {
        s->logWeight = chosen->logNext;
        ++s->sinceRefresh;
        s->previous = occupied[move.row];
        cfg[s->previous] = -1;
        cfg[move.dest] = move.row;
        occupied[move.row] = move.dest;
        ++result->accepted;
      }
      CHAIN_SYNC();
      if (incremental) {
        /* A hop subtracts one charge at the source and adds one at
         * the destination. Use this cheaper field only for proposals.
         * A borderline decision still requests full host replay. */
        const int i = CHAIN_LANE;
        if (i < m->sites) {
          const size_t src = s->previous % m->sites, dst = move.dest % m->sites;
          cached[i] -= m->coupling[src*m->sites+i];
          cached[i] += m->coupling[dst*m->sites+i];
        }
      } else if (action != 1) chainFields(m, cfg, cached, 0);
      if (action == 1 && chainUpdate(n, 2*m->sites, m->slater, inverse, occupied,
                                     move, product, scaled, NULL, m, cfg,
                                     incremental ? NULL : cached, s->paired)) {
        if (CHAIN_LANE == 0) s->pf *= -product[move.row];
        CHAIN_SYNC();
        if (isfinite(s->pf) && fabs(s->pf) >= DBL_MIN) continue;
      }
      if (!chainRebuild(m, s, occupied, inverse, scratch, pivots, result, 0.0))
        return chainDecline(result, ChainRefreshDeclined);
    }
    /* Restore the original summation order before every measurement
     * and keep the same error bound during discarded warmup intervals. */
    if (incremental && changed) chainFields(m, cfg, cached, 0);
    if (sample < 0) continue;
    const size_t index = (size_t)id*per + sample;
    if (!cached) chainFields(m, cfg, field, 0);
    double *terms = m->terms + (size_t)id*m->nt;
    double *outputTile = m->stageOutputs ? tile : NULL;
    if (!chainObserve(m, cfg, occupied, inverse, s->pf, field, terms,
                      green, m->energy + index, &s->repair, scratch, pivots,
                      m->rows ? NULL : outputTile, changed))
      return chainDecline(result, ChainObservationDeclined);
    if (m->squareSide && !CHAIN_LANE) {
      /* Preserve the weight of every visit. The first visit of each bin
       * always recomputes both counts, including after a host replay. */
      if (changed) {
        ChainSquare value = {0, 0};
        for (int up = 0; up < m->sites; ++up) {
          const int down = up + m->sites;
          const int spin = (cfg[up] >= 0) - (cfg[down] >= 0);
          value.doubles += chainDensity(cfg, up, down);
          value.staggered += chainSublattice(up, m->squareSide)*spin;
        }
        m->squareTrace[index] = value;
      } else m->squareTrace[index] = m->squareTrace[index-1];
    }
    if (m->useControls) chainControlVisit(m, cfg, terms, scratch, index, changed);
    if (m->rows) chainColumn(m, occupied, cfg, inverse, m->columns + index*m->rows, outputTile);
  }
#ifdef __CUDACC__
  if (occupied == s->labels)
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) m->occupied[offset+i] = occupied[i];
#endif
  if (CHAIN_LANE == 0) {
    m->streams[id] = s->random;
    result->direct = s->repair.count;
    result->complete = 1;
  }
  return 1;
}

#undef CHAIN_CORRECT
#undef CHAIN_ALL
#undef CHAIN_SYNC
#undef CHAIN_WIDTH
#undef CHAIN_LANE
#undef CHAIN_FN
#endif
