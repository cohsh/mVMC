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
                                            const double *doublon, const double *field, double pair) {
  const int sites = m->sites;
  const int i = from % sites, j = dest % sites;
  double exponent = 0;
  if (m->ngutz) {
    const int other = from < sites ? sites : 0;
    exponent = gutzExponent(-(cfg[i+other] >= 0), cfg[j+other] >= 0, doublon[i], doublon[j]);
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
    const double exponent = __dadd_ru(chainExponent(m, cfg, from, move.dest, m->doublon, NULL, pair),
                                      m->fieldMargin);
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
enum { ChainWindow = 64 };
#else
enum { ChainWindow = 1 };
#endif
enum { ChainStarts = 160 };

/* A move between two orbitals, the uniform number that decides about it and
 * the position of the first word after both. */
typedef struct { ChainHop pair; int after; double draw; } ChainProposal;

/* The answer of one lane. The hop starts from the orbital of the labeled
 * electron. No other lane has to consult the configuration for the update. */
typedef struct { ChainHop hop; int label, action; ChainPlace place; double ratio; } ChainOutcome;

typedef struct {
  /* The current block of random words follows the previous one. */
  SFMTBlock words[2*SFMT_BLOCKS];
  ChainRepair repair;
  ChainResult tally;
#ifdef __CUDACC__
  /* Keep the cooperative working arrays close to the block. The
   * original allocations cover larger states without truncation. */
  int labels[512], cfg[512], slots[512], order[256];
  double field[256], doublon[256];
  uint64_t marks[512];
#endif
  ChainProposal proposals[ChainStarts];
  ChainOutcome outcomes[ChainWindow];
  int start[ChainWindow];
  double pf;
  int length, sinceRefresh;
} ChainStep;

/* Every lane follows the position in the random words and among the
 * proposals that no configuration can change. */
typedef struct { int cursor, next, ready; } ChainFeed;

/* Move on to the next block of words. The last ones stay readable at
 * negative positions, so that a proposal can cross the boundary. */
static CHAIN_FN inline void chainRefill(SFMTBlock *blocks, ChainFeed *feed) {
  CHAIN_SYNC();
  for (int i = CHAIN_LANE; i < SFMT_BLOCKS; i += CHAIN_WIDTH) blocks[i - SFMT_BLOCKS] = blocks[i];
  CHAIN_SYNC();
  for (int first = 0; first < SFMT_BLOCKS; first += SFMT_SPAN) {
    sfmtSources(blocks, first, CHAIN_LANE, CHAIN_WIDTH);
    CHAIN_SYNC();
    if (CHAIN_LANE == 0) sfmtLinks(blocks, first);
    CHAIN_SYNC();
  }
  feed->cursor -= SFMT_WORDS;
}

/* Each proposal of the mixed ensemble takes exactly four words. Decode all
 * that end in the current block together. */
static CHAIN_FN inline void chainDecodeMixed(const ChainModel *m, ChainStep *s, ChainFeed *feed) {
  SFMTBlock *blocks = s->words + SFMT_BLOCKS;
  if (feed->cursor > SFMT_WORDS - 4) chainRefill(blocks, feed);
  feed->next = 0;
  feed->ready = (SFMT_WORDS - feed->cursor) / 4;
  CHAIN_SYNC();
  for (int t = CHAIN_LANE; t < feed->ready; t += CHAIN_WIDTH) {
    ChainProposal *p = s->proposals + t;
    const int first = feed->cursor + 4*t;
    p->pair = chainMixedPair(m, sfmtWord(blocks, first), sfmtWord(blocks, first+1), sfmtWord(blocks, first+2));
    p->draw = sfmtReal(sfmtWord(blocks, first+3));
    p->after = first + 4;
  }
  CHAIN_SYNC();
}

/* A bounded proposal that runs past the current block leaves its cursor in
 * place. */
static CHAIN_FN inline void chainDecode(const ChainModel *m, SFMTBlock *blocks,
    const int *occupied, const int *cfg, int cursor, int bounded, ChainProposal *p) {
  const ChainHop none = {0, 0};
  int row, dest;
  p->after = cursor;
  const int found = drawSingleHop(blocks, &cursor, m->sites, m->n/2, occupied, cfg, NULL, &row, &dest,
                                  bounded, m->electronFactor, m->siteFactor);
  if (found < 0 || (bounded && found && cursor == SFMT_WORDS)) return;
  p->pair = none;
  if (found) {
    p->pair.from = occupied[row];
    p->pair.dest = dest;
    p->draw = sfmtReal(sfmtTake(blocks, &cursor));
  }
  p->after = cursor;
}

/* Destination retries consume a variable number of words. Decode possible
 * starts concurrently with private cursors, then follow only the links
 * reachable from the current cursor. The window bounds work, never retries.
 * Only a proposal longer than a whole block needs the serial refill. */
static CHAIN_FN inline int chainDecodeRetries(const ChainModel *m, ChainStep *s, ChainFeed *feed,
                                              const int *occupied, const int *cfg, int remaining) {
  SFMTBlock *blocks = s->words + SFMT_BLOCKS;
  for (int attempt = 0;; ++attempt) {
    const int bounded = attempt < 2, starts = bounded && CHAIN_WIDTH > 1 ? ChainStarts : 1;
    if (attempt == 1) chainRefill(blocks, feed);
    for (int t = CHAIN_LANE; t < starts; t += CHAIN_WIDTH)
      chainDecode(m, blocks, occupied, cfg, feed->cursor + t, bounded, s->proposals + t);
    CHAIN_SYNC();
    if (CHAIN_LANE == 0) {
      int length = 0;
      for (int t = 0; t < starts && length < ChainWindow && length < remaining;) {
        const int next = s->proposals[t].after - feed->cursor;
        if (bounded && next == t) break;
        s->start[length++] = t;
        t = bounded ? next : starts;
      }
      s->length = length;
    }
    CHAIN_SYNC();
    const int length = s->length;
    CHAIN_SYNC();
    if (length) return length;
  }
}

/* Prepare the next proposals and return how many the block decides. */
static CHAIN_FN inline int chainDraw(const ChainModel *m, ChainStep *s, ChainFeed *feed,
                                     const int *occupied, const int *cfg, int remaining) {
  if (m->localParts < 0) return chainDecodeRetries(m, s, feed, occupied, cfg, remaining);
  if (feed->next == feed->ready) chainDecodeMixed(m, s, feed);
  int length = feed->ready - feed->next;
  if (length > remaining) length = remaining;
  return length < ChainWindow ? length : ChainWindow;
}

static CHAIN_FN inline const ChainProposal *chainProposal(const ChainModel *m, const ChainStep *s,
                                                          const ChainFeed *feed, int k) {
  return s->proposals + (m->localParts < 0 ? s->start[k] : feed->next + k);
}

/* The first lane of the window with a flag. No lane past the given default
 * may have one. */
static CHAIN_FN inline int chainFirst(int flag, int first) {
#ifdef __CUDACC__
  enum { warps = ChainWindow/warpSize };
  __shared__ int found[warps];
  const int warp = CHAIN_LANE / warpSize;
  if (warp < warps) {
    const unsigned int mask = __ballot_sync(0xffffffffu, flag);
    if (CHAIN_LANE % warpSize == 0) found[warp] = mask ? CHAIN_LANE + __ffs(mask) - 1 : first;
  }
  CHAIN_SYNC();
  for (int w = 0; w < warps; ++w) if (found[w] < first) first = found[w];
#else
  if (flag) first = 0;
#endif
  return first;
}

/* Compare the squared weight ratio with the draw in single precision. The
 * bound is eight times the largest rounding error of both logarithms and of
 * the sum, so an answer never differs from that of the full comparison.
 * Return -1 without one. */
static CHAIN_FN inline int chainScreen(double ratio, double exponent, double draw, double margin) {
  const float size = (float)fabs(ratio), level = (float)draw, x = (float)exponent;
  if (!(size > 1e-30f && size < 1e30f && level > 0.0f)) return -1;
  const float a = logf(size), b = logf(level);
  const float gap = 2.0f*(x + a) - b;
  const float bound = 4e-6f*(1.0f + fabsf(x) + fabsf(a) + fabsf(b)) + (float)margin;
  return gap > bound ? 1 : gap < -bound ? 0 : -1;
}

/* The full comparison. A negative result requests the host treatment. */
static CHAIN_FN inline int chainCompare(const ChainModel *m, const int *cfg, ChainHop hop,
    const double *doublon, const double *field, double pair, double pf, double next, double draw) {
  const double logWeight = log(fabs(pf)), logNext = next == 0 ? -INFINITY : log(fabs(next));
  for (;;) {
    const double exponent = chainExponent(m, cfg, hop.from, hop.dest, doublon, field, pair);
    if (!isfinite(exponent)) return -1;
    const MVMCMetropolisDecision decision =
        realMetropolisDecision(logWeight, logNext, exponent, 1.0, draw);
    if (!decision.valid) return -1;
#ifdef __CUDACC__
    if (draw > 0 && isfinite(logNext)) {
      const double scale = 1 + fabs(logWeight) + fabs(logNext) + fabs(exponent);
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
    return decision.accepted;
  }
}

static CHAIN_FN inline int chainDecision(const ChainModel *m, const ChainStep *s, const int *cfg,
    const int *slots, const ChainTableau *t, const double *doublon, const double *field,
    const ChainProposal *p, const double *repaired, ChainOutcome *out) {
  ChainHop hop;
  if (!chainOrient(cfg, p->pair, &hop)) return 0;
  const ChainPlace place = chainPlace(slots, m->sites, hop.from, hop.dest);
  const ChainLink link = chainLink(m, slots, t, hop);
  const double ratio = place.sign * chainOwed(t, place.row, place.col, link.entry);
  const double next = repaired ? *repaired : s->pf * ratio;
  out->hop = hop;
  out->label = cfg[hop.from];
  out->place = place;
  out->ratio = ratio;
  if (repaired ? !isfinite(next) : !chainRegular(fabs(s->pf), fabs(next))) return -2;
  int accepted = -1;
  if (!repaired) {
    const double exponent = chainExponent(m, cfg, hop.from, hop.dest, doublon, field, link.pair);
    accepted = chainScreen(ratio, exponent, p->draw, field ? m->fieldMargin : 0.0);
  }
  if (accepted < 0) accepted = chainCompare(m, cfg, hop, doublon, field, link.pair, s->pf, next, p->draw);
  if (accepted < 1) return accepted;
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

/* Invert the complete skew matrix of one configuration in private buffers.
 * A singular state returns nothing. The caller releases the inverse. */
static double *chainFullInverse(const ChainModel *m, const int *occupied, int *pivots, double *pf) {
  const size_t square = (size_t)m->n*m->n;
  int *idx = chainSites(m, occupied);
  double *inverse = malloc((2*square + LapackLWork) * sizeof(double));
  const int ok = idx && inverse &&
      !rebuildProjection(idx, NULL, 0, 0, 0, pivots, inverse + 2*square, inverse + square,
                         pf, inverse, NULL, NULL) && isnormal(*pf);
  free(idx);
  if (ok) return inverse;
  free(inverse);
  return NULL;
}

/* Retry a declined configuration using the original full skew
 * factorization. */
static int chainFullRebuild(const ChainModel *m, const int *occupied, ChainTableau *t, int *slots,
                            int *pivots, double *pf) {
  double *inverse = chainFullInverse(m, occupied, pivots, pf);
  const int ok = inverse && chainAssemble(m, occupied, inverse, t, slots);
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
  const double *doublon = m->doublon;
  uint64_t *marks = m->marks + orbitals;
  SFMTBlock *blocks = s->words + SFMT_BLOCKS;
  ChainFeed feed = {m->streams[id].idx, 0, 0};
  ChainTableau t;
  double *work = chainOpen(m, id, vectors, &t);
#ifdef __CUDACC__
  if (sites <= 256) {
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) s->labels[i] = occupied[i];
    for (int i = CHAIN_LANE; initial != 0.0 && i < 2*sites; i += CHAIN_WIDTH) s->slots[i] = slots[i];
    for (int i = CHAIN_LANE; m->ngutz && i < sites; i += CHAIN_WIDTH) s->doublon[i] = doublon[i];
    occupied = s->labels;
    cfg = s->cfg;
    slots = s->slots;
    order = s->order;
    field = m->nj ? s->field : NULL;
    doublon = s->doublon;
    marks = s->marks;
    CHAIN_SYNC();
  }
#endif
  /* One writer per operator over all visits of this walker. Reset the
   * accumulators on every new bin, including a complete host retry. */
  double *green = m->green + (size_t)id*(m->ng+m->nd);
  for (int i = CHAIN_LANE; i < m->ng+m->nd; i += CHAIN_WIDTH) green[i] = 0;
  chainReset(s);
  for (int i = CHAIN_LANE; i < SFMT_BLOCKS; i += CHAIN_WIDTH) blocks[i] = m->streams[id].blocks[i];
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
      const int length = chainDraw(m, s, &feed, occupied, cfg, m->interval-k);
      int status = 0;
      if (CHAIN_LANE < length) {
        ChainOutcome *own = s->outcomes + CHAIN_LANE;
        status = chainDecision(m, s, cfg, slots, &t, doublon, cached,
                               chainProposal(m, s, &feed, CHAIN_LANE), NULL, own);
        own->action = status;
      }
      /* Acceptance and every exceptional status stop speculative work.
       * Only the random words up to that proposal may be consumed. */
      const int last = chainFirst(status != 0, length - 1);
      const ChainProposal *chosen = chainProposal(m, s, &feed, last);
      ChainOutcome result = s->outcomes[last];
      feed.cursor = chosen->after;
      feed.next += last + 1;
      k += last + 1;
      if (!result.action) {
        CHAIN_SYNC();
        continue;
      }
      if (result.action == -2) {
        const HopTarget move = {result.label, result.hop.dest};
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
          s->outcomes[last].action = chainDecision(m, s, cfg, slots, &t, doublon, cached, chosen,
                                                   &s->repair.pf, s->outcomes + last);
        CHAIN_SYNC();
        result.action = s->outcomes[last].action;
        CHAIN_SYNC();
      }
      if (result.action < 0) return chainFinish(m, id, s, ChainDecisionDeclined);
      if (!result.action) continue;
      changed = 1;
      const ChainHop hop = result.hop;
      if (CHAIN_LANE == 0) {
        ++s->sinceRefresh;
        ++s->tally.accepted;
        cfg[hop.from] = -1;
        cfg[hop.dest] = result.label;
        occupied[result.label] = hop.dest;
        if (result.action == 1) {
          s->pf *= result.ratio;
          const int slot = slots[hop.from];
          slots[hop.from] = slots[hop.dest];
          slots[hop.dest] = slot;
        }
      }
      /* No lane reads the configuration again before the exchange has
       * joined them. The shifted fields serve only proposals. A borderline
       * decision still requests full host replay. */
      if (result.action == 1) {
        const ChainShift shift = {incremental ? cached : NULL, m->coupling + (size_t)(hop.from % sites)*sites,
                                  m->coupling + (size_t)(hop.dest % sites)*sites};
        if (chainExchange(&t, result.place.row, result.place.col, result.place.sign * result.ratio, shift)) {
          if (!incremental) chainFields(m, cfg, cached);
          if (isfinite(s->pf) && fabs(s->pf) >= DBL_MIN) continue;
        }
      }
      CHAIN_SYNC();
      chainFields(m, cfg, cached);
      if (!chainRebuild(m, s, occupied, &t, slots, work, order, 0.0))
        return chainFinish(m, id, s, ChainRefreshDeclined);
    }
    /* Restore the original summation order before every measurement
     * and keep the same error bound during discarded warmup intervals. */
    if (incremental && changed) chainFields(m, cfg, cached);
    if (sample < 0) continue;
    const size_t index = (size_t)id*per + sample;
    if (!cached && changed) chainFields(m, cfg, field);
    ChainView view = {cfg, occupied, slots, &t, doublon, field, s->pf, m->terms + (size_t)id*m->nt,
                      green, work, order, &s->repair, 0};
    if (!chainObserve(m, &view, index, changed))
      return chainFinish(m, id, s, ChainObservationDeclined);
    chainDensities(m, cfg, marks, sample, sample + 1 == per, green + m->ng);
    if (m->rows) chainColumn(m, occupied, cfg, slots, &t, m->columns + index*m->rows);
  }
#ifdef __CUDACC__
  if (occupied == s->labels)
    for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) m->occupied[offset+i] = occupied[i];
#endif
  for (int i = CHAIN_LANE; i < SFMT_BLOCKS; i += CHAIN_WIDTH) m->streams[id].blocks[i] = blocks[i];
  if (CHAIN_LANE == 0) m->streams[id].idx = feed.cursor;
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
