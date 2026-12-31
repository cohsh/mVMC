/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_STEP_H
#define MVMC_CHAIN_STEP_H

#include "chain_batch.h"
#include "chain_proposal.h"
#include "canonical_math.h"
#include "cuda_hops.h"
#include "hopping_draw.h"

#include "chain_lanes.h"
#include "chain_tableau.h"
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

/* One hop needs one entry of the tableau. A transfer of charge also needs
 * the coupling between its sites. Both addresses are valid for any two
 * orbitals of one spin, so a lane can read them before it checks the hop. */
typedef struct { double entry, pair; } ChainLink;
static CHAIN_FN inline ChainLink chainLink(const ChainModel *m, const int *slots,
                                           const ChainTableau *t, ChainHop hop) {
  const size_t sites = m->sites;
  const ChainPlace place = chainPlace(slots, m->sites, hop.from, hop.dest);
  const ChainLink link = {t->base[place.row*sites + place.col],
                          m->nj ? m->coupling[(hop.from % sites)*sites + hop.dest % sites] : 0.0};
  return link;
}

static CHAIN_FN inline double chainRatio(const ChainModel *m, const int *slots,
                                         const ChainTableau *t, ChainHop hop, double entry) {
  const ChainPlace place = chainPlace(slots, m->sites, hop.from, hop.dest);
  return place.sign * chainOwed(t, place.row, place.col, entry);
}

/* The block evaluates a small ratio directly without touching the tableau.
 * Singular or unrepresentable values still require host replay. */
typedef struct {
  int pending, label[8];
  size_t count;
  double pf;
} ChainRepair;

/* Evaluate the signed Pfaffian after one hop. A host worker resolves a
 * declined value with the full skew factorization, including a zero. */
static CHAIN_FN inline int chainRepairValue(const ChainModel *m, const int *occupied, HopTarget move,
                                            double *work, int *order, ChainRepair *repair) {
  CHAIN_SYNC();
  if (!CHAIN_LANE) ++repair->count;
  if (chainDirectValue(m, occupied, move, work, order, &repair->pf)) return 1;
#ifndef __CUDACC__
  int *idx = chainSites(m, occupied);
  if (idx) {
    idx[move.row] = move.dest % m->sites;
    repair->pf = creal(ClassicProposalPfaffian(idx, NULL, 0, 1));
    free(idx);
    return isfinite(repair->pf);
  }
#endif
  return 0;
}

static CHAIN_FN inline int chainCharge(const int *cfg, int sites, int i) {
  return (cfg[i] >= 0) + (cfg[i+sites] >= 0) - 1;
}

#ifdef __CUDACC__
/* Pack the labels of the holes or of the charged sites in ascending order. */
enum { ChainHoles, ChainCharges, ChainPackLimit = 2048 };
static CHAIN_FN inline int chainPack(const ChainModel *m, const int *cfg,
                                     unsigned short *labels, int kind) {
  __shared__ unsigned int masks[ChainPackLimit / 32];
  __shared__ int offsets[ChainPackLimit / 32 + 1];
  const int lane = CHAIN_LANE % warpSize;
  const int length = kind == ChainHoles ? 2*m->sites : m->sites;
  const int groups = (length + warpSize - 1) / warpSize;
  for (int g = CHAIN_LANE / warpSize; g < groups; g += CHAIN_WIDTH / warpSize) {
    const int i = g * warpSize + lane;
    const int keep = i < length && (kind == ChainHoles ? cfg[i] < 0 : chainCharge(cfg, m->sites, i) != 0);
    const unsigned int live = __ballot_sync(0xffffffffu, keep);
    if (lane == 0) masks[g] = live;
  }
  CHAIN_SYNC();
  if (CHAIN_LANE == 0) {
    int total = 0;
    for (int g = 0; g < groups; ++g) {
      offsets[g] = total;
      total += __popc(masks[g]);
    }
    offsets[groups] = total;
  }
  CHAIN_SYNC();
  const int packed = offsets[groups];
  for (int i = CHAIN_LANE; i < length; i += CHAIN_WIDTH) {
    const int group = i / warpSize;
    const unsigned int mask = masks[group], bit = 1u << lane;
    if (mask & bit) labels[offsets[group] + __popc(mask & (bit-1))] = (unsigned short)i;
  }
  CHAIN_SYNC();
  return packed;
}

/* Null means that the lattice exceeds the shared list. */
static CHAIN_FN inline const unsigned short *chainCharged(const ChainModel *m, const int *cfg, int *count) {
  __shared__ unsigned short charged[ChainPackLimit];
  if (m->sites > ChainPackLimit) return NULL;
  *count = chainPack(m, cfg, charged, ChainCharges);
  return charged;
}
#endif

/* Sum over the charged sites in the original site order. A neutral site
 * adds exactly zero. The diagonal is zero and the table is populated once
 * per parameter set, including shared Jastrow indices. A null list visits
 * every site. */
static CHAIN_FN inline double chainField(const ChainModel *m, const int *cfg, int i,
                                         const unsigned short *charged, int count) {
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
  CHAIN_RELAYED(int, site, double, value, k, 0, count, 1, charged ? charged[k] : k, v[site*stride],
                { const int charge = chainCharge(cfg, m->sites, site); if (charge) h += charge * value; });
  return h;
}

static CHAIN_FN inline void chainFields(const ChainModel *m, const int *cfg, double *field) {
  if (!field) return;
  const unsigned short *charged = NULL;
  int count = m->sites;
#ifdef __CUDACC__
  charged = chainCharged(m, cfg, &count);
#endif
  for (int i = CHAIN_LANE; i < m->sites; i += CHAIN_WIDTH)
    field[i] = chainField(m, cfg, i, charged, count);
  CHAIN_SYNC();
}

/* Contract only the affected fields. The input planner admits the same
 * bounded charge channel as the ordinary transfer estimator. */
static CHAIN_FN inline double chainExponent(const ChainModel *m, const int *cfg, int from, int dest,
                                            const double *field, double pair) {
  const int sites = m->sites;
  const int i = from % sites, j = dest % sites;
  double exponent = 0;
  if (m->ngutz) {
    const int other = from < sites ? sites : 0;
    exponent = gutzExponent(-(cfg[i+other] >= 0), cfg[j+other] >= 0,
                            m->correlation[m->gutz[i]], m->correlation[m->gutz[j]]);
  }
  if (m->nj) {
    const double fi = field ? field[i] : chainField(m, cfg, i, NULL, sites);
    const double fj = field ? field[j] : chainField(m, cfg, j, NULL, sites);
    exponent += chargeFieldChange(fi, fj, pair);
  }
  return exponent;
}

#ifdef __CUDACC__
/* Let F be the block of pair amplitudes on the occupied sites. For a new
 * row b of F, belonging to an up electron, the ratio is (b F^-1)[row]. For
 * any approximate inverse X let R = I - F X. If rho = ||R||_1 < 1, then
 * |ratio| <= |(b X)[row]| + max |b X| rho / (1 - rho).
 * A down electron replaces a column. Use the transposed factors for it.
 * Directed rounding encloses every dot product. This rare check can
 * certify a rejection after a declined determinant, never an acceptance.
 * It cannot stand in for an observable or modify the sampled state. It
 * reads a settled tableau. A call takes its own copy of the model, whose
 * address would otherwise force every reader in the walker loop to local
 * memory. */
static __device__ __noinline__ int chainCertainRejection(ChainModel model,
    const int *occupied, const int *cfg, const int *slots, const double *base, HopTarget move,
    double draw, double *work) {
  const ChainModel *m = &model;
  const int pairs = m->n/2, sites = m->sites, j = CHAIN_LANE, up = move.row < pairs;
  if (draw <= 0 || pairs > CHAIN_WIDTH || (m->nj && !m->fieldMargin)) return 0;
  const int *rows = occupied + (up ? 0 : pairs), *cols = occupied + (up ? pairs : 0);
  int valid = 1;
  if (j < pairs) {
    double norm = 0;
    for (int i = 0; i <= pairs; ++i) {
      const int u = i == pairs ? move.dest : rows[i];
      double lo = -(double)(i == j), hi = lo;
      CHAIN_ORDERED(CudaPair, term, k, 0, pairs, 1,
                    (CudaPair{m->pairing[up ? (size_t)u*sites + cols[k]-sites : (size_t)cols[k]*sites + u-sites],
                              base[up ? (size_t)slots[cols[k]]*sites + slots[rows[j]]
                                      : (size_t)slots[rows[j]]*sites + slots[cols[k]]]}), {
        lo = __fma_rd(term.first, term.second, lo);
        hi = __fma_ru(term.first, term.second, hi);
      });
      valid &= isfinite(lo) && isfinite(hi);
      const double magnitude = fmax(fabs(lo), fabs(hi));
      if (i == pairs) work[pairs+j] = magnitude;
      else norm = __dadd_ru(norm, magnitude);
    }
    work[j] = norm;
  }
  if (!CHAIN_ALL(valid)) return 0;
  int reject = 1;
  if (!j) {
    double rho = 0, peak = 0;
    for (int k = 0; k < pairs; ++k) {
      rho = fmax(rho, work[k]);
      peak = fmax(peak, work[pairs+k]);
    }
    const int from = occupied[move.row];
    const double pair = m->nj ? m->coupling[(size_t)(from % sites)*sites + move.dest % sites] : 0.0;
    const double exponent = __dadd_ru(chainExponent(m, cfg, from, move.dest, NULL, pair), m->fieldMargin);
    reject = 0;
    if (rho < 1.0 && isfinite(exponent) && exponent < 128.0) {
      const double error = __ddiv_ru(__dmul_ru(peak, rho), __dsub_rd(1.0, rho));
      const double upper = __dadd_ru(work[pairs + move.row % pairs], error);
      /* exp(2x) <= 8^ceil(max(x,0)). Leave another factor of two
       * between the outward bound and the actual acceptance draw. */
      const int shift = 3*(int)ceil(fmax(0.0, exponent));
      reject = __dmul_ru(upper, __dmul_ru(upper, scalbn(1.0, shift))) < 0.5*draw;
    }
  }
  return CHAIN_ALL(reject);
}
#endif

#include "chain_observable.h"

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
  ChainResult tally;
#ifdef __CUDACC__
  /* Keep the cooperative working arrays close to the block. The
   * original allocations cover larger states without truncation. */
  int labels[512], cfg[512], slots[512], order[256];
  double field[256];
#endif
  double partial[ChainPartial];
  ChainProposal proposals[ChainStarts];
  int start[ChainWindow];
  double pf, logWeight;
  int length, used, sinceRefresh;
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

static CHAIN_FN inline int chainDecision(const ChainModel *m, const ChainStep *s, const int *occupied,
    const int *cfg, const int *slots, const ChainTableau *t, const double *field,
    ChainProposal *p, const double *repaired) {
  if (!p->valid) return 0;
  const ChainHop hop = {occupied[p->move.row], p->move.dest};
  const ChainLink link = chainLink(m, slots, t, hop);
  const double next = repaired ? *repaired : s->pf * chainRatio(m, slots, t, hop, link.entry);
  if (repaired ? !isfinite(next) : !chainRegular(fabs(s->pf), fabs(next))) return -2;
  const double draw = p->draw;
  const double logNext = next == 0 ? -INFINITY : log(fabs(next));
  for (;;) {
    const double exponent = chainExponent(m, cfg, hop.from, hop.dest, field, link.pair);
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
   * when the direct value itself is well separated from zero. A hop out
   * of a nearly singular state would subtract nearly equal numbers. */
  return s->sinceRefresh >= m->sites || repaired || !chainRegular(fabs(next), fabs(s->pf)) ? 2 : 1;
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

static CHAIN_FN inline void chainColumn(const ChainModel *m, const int *occupied, const int *cfg,
                                        const int *slots, ChainTableau *t, double *output) {
  /* The idle vectors of a settled tableau stage any column that fits. */
  chainSettle(t);
  double *column = (size_t)m->rows <= 2*ChainDelay*(size_t)t->extent ? t->left : output;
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
  if (m->nj) sites = chainCharged(m, cfg, &count);
  if (sites && workers > 1) stride = warpSize;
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
  chainDerivative(m, occupied, slots, t, column + 1 + m->ngutz + m->nj);
  if (column == output) return;
  for (int i = CHAIN_LANE; i < m->rows; i += CHAIN_WIDTH) output[i] = column[i];
  CHAIN_SYNC();
}

/* Bind the tableau of one walker. The return value is its remaining work
 * space. A block can supply its own vectors. */
static CHAIN_FN inline double *chainOpen(const ChainModel *m, int id, double *vectors, ChainTableau *t) {
  const size_t sites = m->sites, delayed = ChainDelay*sites;
  double *own = m->scratch + (size_t)id*m->work;
  t->base = m->tableau + (size_t)id*sites*sites;
  t->left = vectors ? vectors : own;
  t->right = t->left + delayed;
  t->extent = m->sites;
  t->pending = 0;
  return own + 2*delayed;
}

#ifndef __CUDACC__
/* Fill the tableau of one configuration from the inverse of its complete
 * skew matrix. The blocks between equal spins vanish exactly. Residuals
 * found there have no more digits than the block that is used. */
static int chainAssemble(const ChainModel *m, const int *occupied, const double *inverse,
                         ChainTableau *t, int *slots) {
  const int pairs = m->n/2, sites = m->sites;
  int *pair = malloc(2*(size_t)sites*sizeof(int));
  if (!pair) return 0;
  for (int i = 0; i < 2*sites; ++i) {
    pair[i] = -1;
    slots[i] = i % sites;
  }
  for (int k = 0; k < pairs; ++k) {
    const int up = occupied[k], down = occupied[pairs+k];
    pair[up] = pair[down] = k;
    slots[up] = down - sites;
    slots[down] = up;
  }
  t->pending = 0;
  int valid = 1;
  for (int i = 0; i < sites; ++i) {
    const double *source = m->pairing + (size_t)i*sites;
    double *line = t->base + (size_t)i*sites;
    for (int j = 0; j < sites; ++j) line[j] = pair[i] < 0 && pair[sites+j] < 0 ? source[j] : 0.0;
    for (int a = 0; a < pairs; ++a) {
      double value = 0.0;
      if (pair[i] >= 0) value = inverse[(size_t)(pairs + pair[i])*m->n + a];
      else for (int b = 0; b < pairs; ++b)
        value += source[occupied[pairs+b] - sites] * inverse[(size_t)(pairs + b)*m->n + a];
      const double *row = m->pairing + (size_t)occupied[a]*sites;
      for (int j = 0; j < sites; ++j)
        if (pair[sites+j] < 0) line[j] -= value * row[j];
      line[occupied[pairs+a] - sites] = value;
    }
    for (int j = 0; j < sites; ++j) valid &= isfinite(line[j]);
  }
  free(pair);
  return valid;
}

/* Retry a declined configuration using the original full skew
 * factorization, with private buffers for this OpenMP worker. */
static int chainFullRebuild(const ChainModel *m, const int *occupied, ChainTableau *t, int *slots,
                            int *pivots, double *pf) {
  const size_t square = (size_t)m->n*m->n;
  int *idx = chainSites(m, occupied);
  double *inverse = malloc((2*square + LapackLWork) * sizeof(double));
  const int ok = idx && inverse &&
      !rebuildProjection(idx, NULL, 0, 0, 0, pivots, inverse + 2*square, inverse + square,
                         pf, inverse, NULL, NULL) &&
      isnormal(*pf) && chainAssemble(m, occupied, inverse, t, slots);
  free(idx);
  free(inverse);
  return ok;
}
#endif

/* The start of a walker can reuse a tableau together with its signed value. */
static CHAIN_FN inline int chainRebuild(const ChainModel *m, ChainStep *s, const int *occupied,
    ChainTableau *t, int *slots, double *work, int *order, double initial) {
  if (initial != 0.0) {
    if (!CHAIN_LANE) s->pf = initial;
  } else if (!chainRefresh(m, occupied, t, slots, order, work, &s->pf)) {
#ifdef __CUDACC__
    return 0;
#else
    if (!chainFullRebuild(m, occupied, t, slots, order, &s->pf)) return 0;
#endif
  }
  if (CHAIN_LANE == 0) {
    s->logWeight = log(fabs(s->pf));
    s->sinceRefresh = 0;
    ++s->tally.refreshes;
  }
  CHAIN_SYNC();
  return 1;
}

static CHAIN_FN inline void chainReset(ChainStep *s) {
  if (CHAIN_LANE) return;
  s->repair.count = 0;
  s->tally.accepted = s->tally.refreshes = s->tally.bounded = 0;
}

/* The counters stay with the block until the walker completes or stops. */
static CHAIN_FN inline int chainFinish(const ChainModel *m, int id, const ChainStep *s, int outcome) {
  if (!CHAIN_LANE) {
    ChainResult result = s->tally;
    result.complete = outcome;
    result.direct = s->repair.count;
    m->result[id] = result;
  }
  return outcome == 1;
}

static CHAIN_FN inline int runChain(const ChainModel *m, int id, ChainStep *s, double *vectors,
                                    double initial) {
  const int n = m->n, sites = m->sites, per = m->samples / m->count;
  const size_t offset = (size_t)id*n, orbitals = 2*(size_t)id*sites;
  int *occupied = m->occupied + offset, *order = m->order + offset;
  int *cfg = m->cfg + orbitals, *slots = m->slots + orbitals;
  double *field = m->nj ? m->fields + (size_t)id*sites : NULL;
  ChainTableau t;
  double *work = chainOpen(m, id, vectors, &t);
#ifdef __CUDACC__
  if (sites <= 256) {
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) s->labels[i] = occupied[i];
    for (int i = CHAIN_LANE; initial != 0.0 && i < 2*sites; i += CHAIN_WIDTH) s->slots[i] = slots[i];
    occupied = s->labels;
    cfg = s->cfg;
    slots = s->slots;
    order = s->order;
    field = m->nj ? s->field : NULL;
    CHAIN_SYNC();
  }
#endif
  /* One writer per operator over all visits of this walker. Reset the
   * accumulators on every new bin, including a complete host retry. */
  double *green = m->green + (size_t)id*(m->ng+m->nd);
  for (int i = CHAIN_LANE; i < m->ng+m->nd; i += CHAIN_WIDTH) green[i] = 0;
  chainReset(s);
  if (CHAIN_LANE == 0) s->random = m->streams[id];
  for (int i = CHAIN_LANE; i < 2*sites; i += CHAIN_WIDTH) cfg[i] = -1;
  CHAIN_SYNC();
  int valid = 1;
  for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
    const int site = occupied[i] - (i < n/2 ? 0 : sites);
    if (site >= 0 && site < sites) cfg[occupied[i]] = i;
    else valid = 0;
  }
  CHAIN_SYNC();
  for (int i = CHAIN_LANE; valid && i < n; i += CHAIN_WIDTH) valid = cfg[occupied[i]] == i;
  if (!CHAIN_ALL(valid)) return chainFinish(m, id, s, 0);
  /* Only a failure before the first successful rebuild leaves the random
   * cursor and the occupations untouched. */
  if (!chainRebuild(m, s, occupied, &t, slots, work, order, initial))
    return chainFinish(m, id, s, ChainStartDeclined);
  /* A block keeps the ordered fields of its configuration. Rejections,
   * direct ratio checks and observations preserve the charges. A scalar
   * worker needs only two fields per hop. */
  double *cached = CHAIN_WIDTH > 1 ? field : NULL;
  chainFields(m, cfg, cached);
  const int incremental = cached && m->fieldMargin > 0.0;
  for (int sample = -m->warmup; sample < per; ++sample) {
    int changed = sample <= 0;
    for (int k = 0; k < m->interval;) {
      chainDraw(m, s, occupied, cfg, m->interval-k);
      if (CHAIN_LANE < ChainWindow) {
        int status = 0;
        if (CHAIN_LANE < s->length) {
          ChainProposal *p = s->proposals + s->start[CHAIN_LANE];
          status = chainDecision(m, s, occupied, cfg, slots, &t, cached, p, NULL);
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
      if (action == -2) {
        if (!chainRepairValue(m, occupied, move, work, order, &s->repair)) {
#ifdef __CUDACC__
          chainSettle(&t);
          if (chainCertainRejection(*m, occupied, cfg, slots, t.base, move, chosen->draw, work)) {
            if (!CHAIN_LANE) ++s->tally.bounded;
            continue;
          }
#endif
          return chainFinish(m, id, s, ChainRatioDeclined);
        }
        if (!CHAIN_LANE)
          chosen->action = chainDecision(m, s, occupied, cfg, slots, &t, cached, chosen, &s->repair.pf);
        CHAIN_SYNC();
        action = chosen->action;
        CHAIN_SYNC();
      }
      if (action < 0) return chainFinish(m, id, s, ChainDecisionDeclined);
      if (!action) continue;
      changed = 1;
      const int from = occupied[move.row];
      const ChainPlace place = chainPlace(slots, sites, from, move.dest);
      CHAIN_SYNC();
      if (CHAIN_LANE == 0) {
        s->logWeight = chosen->logNext;
        ++s->sinceRefresh;
        cfg[from] = -1;
        cfg[move.dest] = move.row;
        occupied[move.row] = move.dest;
        ++s->tally.accepted;
      }
      CHAIN_SYNC();
      if (incremental) {
        /* A hop subtracts one charge at the source and adds one at
         * the destination. Use this cheaper field only for proposals.
         * A borderline decision still requests full host replay. */
        const double *removed = m->coupling + (size_t)(from % sites)*sites;
        const double *added = m->coupling + (size_t)(move.dest % sites)*sites;
        for (int i = CHAIN_LANE; i < sites; i += CHAIN_WIDTH) {
          const double loss = removed[i], gain = added[i];
          double value = cached[i];
          value -= loss;
          value += gain;
          cached[i] = value;
        }
      } else chainFields(m, cfg, cached);
      if (action == 1) {
        chainFactors(&t, place.row, place.col);
        CHAIN_SYNC();
        if (CHAIN_LANE == 0) s->pf *= place.sign * t.left[(size_t)t.pending*sites + place.row];
        const int exchanged = chainExchange(&t, place.row, place.col);
        if (CHAIN_LANE == 0) {
          const int slot = slots[from];
          slots[from] = slots[move.dest];
          slots[move.dest] = slot;
        }
        CHAIN_SYNC();
        if (exchanged && isfinite(s->pf) && fabs(s->pf) >= DBL_MIN) continue;
      }
      if (!chainRebuild(m, s, occupied, &t, slots, work, order, 0.0))
        return chainFinish(m, id, s, ChainRefreshDeclined);
    }
    /* Restore the original summation order before every measurement
     * and keep the same error bound during discarded warmup intervals. */
    if (incremental && changed) chainFields(m, cfg, cached);
    if (sample < 0) continue;
    const size_t index = (size_t)id*per + sample;
    if (!cached && changed) chainFields(m, cfg, field);
    const ChainView view = {cfg, occupied, slots, &t, field, s->pf, m->terms + (size_t)id*m->nt,
                            green, work, order, &s->repair};
    if (!chainObserve(m, &view, changed))
      return chainFinish(m, id, s, ChainObservationDeclined);
    ChainSquare square = {0, 0};
    if (m->squareSide) {
      /* Preserve the weight of every visit. The first visit of each bin
       * always recomputes both counts, including after a host replay. */
      if (changed) square = chainSquareVisit(m, cfg);
      if (!CHAIN_LANE) m->squareTrace[index] = changed ? square : m->squareTrace[index-1];
    }
    if (!chainVisitSums(m, cfg, view.terms, s->partial, index, square.staggered, changed))
      return chainFinish(m, id, s, ChainObservationDeclined);
    if (m->rows) chainColumn(m, occupied, cfg, slots, &t, m->columns + index*m->rows);
  }
#ifdef __CUDACC__
  if (occupied == s->labels)
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) m->occupied[offset+i] = occupied[i];
#endif
  if (CHAIN_LANE == 0) m->streams[id] = s->random;
  return chainFinish(m, id, s, 1);
}

#undef CHAIN_RELAYED
#undef CHAIN_ORDERED
#undef CHAIN_COUNT
#undef CHAIN_ALL
#undef CHAIN_SYNC
#undef CHAIN_WIDTH
#undef CHAIN_LANE
#undef CHAIN_FN
#endif
