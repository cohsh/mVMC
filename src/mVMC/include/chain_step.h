/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_STEP_H
#define MVMC_CHAIN_STEP_H

#include "chain_batch.h"
#include "canonical_math.h"
#include "cuda_hops.h"
#include "hopping_draw.h"

#ifdef __CUDACC__
#define CHAIN_FN __device__
#define CHAIN_LANE ((int)threadIdx.x)
#define CHAIN_WIDTH ((int)blockDim.x)
#define CHAIN_SYNC() __syncthreads()
#define CHAIN_ALL(x) __syncthreads_and(x)
#define CHAIN_CORRECT CorrectSingleRow
#else
#define CHAIN_FN
#define CHAIN_LANE 0
#define CHAIN_WIDTH 1
#define CHAIN_SYNC() ((void)0)
#define CHAIN_ALL(x) (x)
#define CHAIN_CORRECT CorrectSingleRow_real
#endif

#include "chain_refresh.h"
#include "chain_sr.h"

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
    const double *inverse, double pf, int row, int dest, int *direct) {
  const HopTarget hop = {row, dest};
  const double next = pf * hopContraction(m->n, 2*m->sites, 1, m->slater, inverse,
                                          occupied, &hop, 0, 0, 1);
  const int unstable = !chainRegular(fabs(pf), fabs(next));
  if (direct) *direct = unstable;
  if (!unstable) return next;
#ifdef __CUDACC__
  /* Replay the whole batch on the host when a direct value is needed. */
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
  const double *v = m->coupling + (size_t)i*m->sites;
  double h = 0;
  for (int k = 0; k < m->sites; ++k) h += chainCharge(cfg, m->sites, k) * v[k];
  return h;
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

#include "chain_observable.h"

/* Every lane must finish reading the old inverse before any lane writes.
 * A caller that still mirrors the host optionally retains the product. */
static CHAIN_FN inline int chainUpdate(int n, int sites2, const double *slater,
    double *inverse, const int *occupied, HopTarget move,
    double *product, double *scaled, double *mirror, int oppositeOnly) {
  int valid = 1;
  for (int j = CHAIN_LANE; j < n; j += CHAIN_WIDTH) {
    const double value = hopContraction(n, sites2, 1, slater, inverse, occupied, &move,
                                        j, 1, oppositeOnly);
    product[j] = value;
    if (mirror) mirror[j] = value;
    valid &= isfinite(value) && (j != move.row || fabs(value) >= DBL_MIN);
  }
  if (!CHAIN_ALL(valid)) return 0;
  CHAIN_CORRECT(n, move.row, inverse, product, scaled, n%2 == 0);
  CHAIN_SYNC();
  return 1;
}

typedef struct {
  SFMTStream random;
  HopTarget move;
  double pf, logWeight;
  int action, sinceRefresh;
} ChainStep;

/* A cooperative block (one worker on the CPU) completes a whole chain.
 * The sole writer draws, decides and commits labels in Markov order. */
static CHAIN_FN inline int chainDecision(const ChainModel *m, ChainStep *s,
    const int *occupied, const int *cfg, const double *inverse) {
  if (!drawSingleHop(&s->random, m->sites, m->n/2, occupied, cfg, NULL,
                     &s->move.row, &s->move.dest)) return 0;
  const int row = s->move.row, dest = s->move.dest;
  int direct;
  const double next = chainProposedPf(m, occupied, inverse, s->pf, row, dest, &direct);
  const double exponent = chainExponent(m, cfg, occupied[row], dest, NULL);
  const double draw = sfmtReal(sfmtNext(&s->random));
  if (!isfinite(next) || !isfinite(exponent)) return -1;
  const double logNext = next == 0 ? -INFINITY : log(fabs(next));
  const MVMCMetropolisDecision decision =
      realMetropolisDecision(s->logWeight, logNext, exponent, 1.0, draw);
  if (!decision.valid) return -1;
#ifdef __CUDACC__
  /* A device has no extended-precision logl. Defer close decisions to
   * the host, including cancellation between the two amplitude logs. */
  if (draw > 0 && isfinite(logNext)) {
    const double scale = 1 + fabs(s->logWeight) + fabs(logNext) + fabs(exponent);
    if (fabs((double)decision.log_ratio - log(draw)) <= 128*DBL_EPSILON*scale)
      return -1;
  }
#endif
  if (!decision.accepted) return 0;
  s->logWeight = logNext;
  ++s->sinceRefresh;
  /* Once the fast ratio needed repair, never reuse that update even
   * when the direct value itself is well separated from zero. */
  return s->sinceRefresh > m->sites || direct ? 2 : 1;
}

/* A repeated orbital label can map to the same derivative slot. */
static CHAIN_FN inline void chainColumn(const ChainModel *m, const int *occupied,
                                        const int *cfg, const double *inverse, double *column) {
  for (int i = CHAIN_LANE; i < m->rows; i += CHAIN_WIDTH) column[i] = i == 0;
  CHAIN_SYNC();
  if (CHAIN_LANE == 0) {
    for (int i = 0; i < m->sites; ++i) {
      if (m->ngutz) column[1+m->gutz[i]] += chainDensity(cfg, i, i+m->sites);
      if (!m->nj) continue;
      const int charge = chainCharge(cfg, m->sites, i);
      for (int j = i+1; j < m->sites; ++j) {
        const int p = m->jastrow[(size_t)i*m->sites+j];
        column[1+m->ngutz+p] += charge * chainCharge(cfg, m->sites, j);
      }
    }
  }
  chainDerivative(m->n, m->sites, occupied, inverse, m->orbital,
                  column + 1 + m->ngutz + m->nj);
}

static CHAIN_FN inline int chainRebuild(const ChainModel *m, ChainStep *s, const int *occupied,
    double *inverse, double *scratch, int *pivots, ChainResult *result) {
  if (!chainRefresh(m->n, 2*m->sites, occupied, m->slater, inverse, &s->pf, scratch, pivots)) {
#ifdef __CUDACC__
    return 0;
#else
    /* Retry a declined determinant using the original full skew
     * factorization, with private buffers for this OpenMP worker. */
    int *idx = chainSites(m, occupied);
    double *work = malloc((size_t)LapackLWork * sizeof(double));
    const int ok = idx && work && !rebuildProjection(idx, NULL, 0, 0, 0, pivots, work,
                                                      scratch, &s->pf, inverse, NULL, NULL);
    free(idx);
    free(work);
    if (!ok || !isnormal(s->pf)) return 0;
#endif
  }
  if (CHAIN_LANE == 0) {
    s->logWeight = log(fabs(s->pf));
    s->sinceRefresh = 0;
    ++result->refreshes;
  }
  CHAIN_SYNC();
  return 1;
}

static CHAIN_FN inline int runChain(const ChainModel *m, int id, ChainStep *s) {
  const int n = m->n, per = m->samples / m->count;
  const size_t offset = (size_t)id*n;
  int *occupied = m->occupied + offset, *cfg = m->cfg + 2*(size_t)id*m->sites;
  int *pivots = m->pivots + offset;
  double *inverse = m->inverse + offset*n, *scratch = m->scratch + offset*n;
  ChainResult *result = m->result + id;
  /* One writer per operator over all visits of this walker. Reset the
   * accumulators on every new bin, including a complete host retry. */
  double *green = m->green + (size_t)id*(m->ng+m->nd);
  for (int i = CHAIN_LANE; i < m->ng+m->nd; i += CHAIN_WIDTH) green[i] = 0;
  if (CHAIN_LANE == 0) {
    s->random = m->streams[id];
    result->accepted = result->refreshes = result->complete = 0;
  }
  if (!chainRebuild(m, s, occupied, inverse, scratch, pivots, result)) return 0;
  for (int i = CHAIN_LANE; i < 2*m->sites; i += CHAIN_WIDTH) cfg[i] = -1;
  CHAIN_SYNC();
  for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) cfg[occupied[i]] = i;
  CHAIN_SYNC();
  for (int sample = -m->warmup; sample < per; ++sample) {
    for (int k = 0; k < m->interval; ++k) {
      if (CHAIN_LANE == 0) s->action = chainDecision(m, s, occupied, cfg, inverse);
      CHAIN_SYNC();
      const int action = s->action;
      CHAIN_SYNC();
      if (action < 0) return 0;
      if (!action) continue;
      const HopTarget move = s->move;
      if (CHAIN_LANE == 0) {
        cfg[occupied[move.row]] = -1;
        cfg[move.dest] = move.row;
        occupied[move.row] = move.dest;
        ++result->accepted;
      }
      CHAIN_SYNC();
      if (action == 1 && chainUpdate(n, 2*m->sites, m->slater, inverse, occupied,
                                     move, scratch, scratch+n, NULL, 1)) {
        if (CHAIN_LANE == 0) s->pf *= -scratch[move.row];
        CHAIN_SYNC();
        if (isfinite(s->pf) && fabs(s->pf) >= DBL_MIN) continue;
      }
      if (!chainRebuild(m, s, occupied, inverse, scratch, pivots, result)) return 0;
    }
    if (sample < 0) continue;
    const size_t index = (size_t)id*per + sample;
    double *field = m->nj ? m->fields + (size_t)id*m->sites : NULL;
    if (!chainObserve(m, cfg, occupied, inverse, s->pf, field, m->terms + (size_t)id*m->nt,
                      green, m->energy + index)) return 0;
    if (m->rows) chainColumn(m, occupied, cfg, inverse, m->columns + index*m->rows);
  }
  if (CHAIN_LANE == 0) {
    m->streams[id] = s->random;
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
