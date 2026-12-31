/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_SR_H
#define MVMC_CHAIN_SR_H
#include "chain_tableau.h"

typedef struct { int key; double entry; } ChainDerivative;
static CHAIN_FN inline ChainDerivative chainDerivativeTerm(const ChainModel *m, const int *slots,
                                                           const ChainTableau *t, int up, int down) {
  const ChainDerivative term = {m->orbital[(size_t)up*m->sites + down - m->sites],
                                t->base[(size_t)slots[down]*t->extent + slots[up]]};
  return term;
}

/* The caller supplies an unrotated, nonsingular, fixed-spin state and a
 * checked signed one-based orbital map. In contractSlaterComponent's
 * row-major convention, the projection weight and Pfaffian cancel against
 * the overlap. Only the up-down block contributes to d log Pf / d F, which
 * is the inverse of F held by a settled tableau. Multiple site pairs can
 * share a parameter. Keep the original electron order and a single writer
 * for this chain's zero-initialized column. */
static CHAIN_FN inline void chainDerivativeRow(const ChainModel *m, const int *occupied,
    const int *slots, const ChainTableau *t, double *out, int i, int lane, int width) {
  CHAIN_ORDERED(ChainDerivative, term, j, m->n/2 + lane, m->n, width,
                chainDerivativeTerm(m, slots, t, occupied[i], occupied[j]),
                out[(term.key > 0 ? term.key : -term.key) - 1] += term.key > 0 ? term.entry : -term.entry);
}

static CHAIN_FN inline void chainDerivative(const ChainModel *m, const int *occupied,
                                           const int *slots, const ChainTableau *t, double *out) {
  CHAIN_SYNC();
  const int pairs = m->n / 2;
#ifdef __CUDACC__
  if (m->orbitalSchedule != ChainSerial) {
    const int warp = CHAIN_LANE / warpSize, lane = CHAIN_LANE % warpSize;
    const int warps = CHAIN_WIDTH / warpSize;
    if (m->orbitalSchedule == ChainUnique) {
      for (int i = warp; i < pairs; i += warps)
        chainDerivativeRow(m, occupied, slots, t, out, i, lane, warpSize);
    } else {
      /* Visit the assigned rows in electron order, even if the occupied
       * sites are permuted. Each row has distinct destination slots. */
      for (int first = 0; first < pairs; first += warpSize) {
        const int i = first + lane;
        const int take = i < pairs && m->group[occupied[i]] % warps == warp;
        unsigned mask = __ballot_sync(0xffffffffu, take);
        while (mask) {
          chainDerivativeRow(m, occupied, slots, t, out, first + __ffs(mask)-1, lane, warpSize);
          __syncwarp();
          mask &= mask-1;
        }
      }
    }
  } else
#endif
  if (!CHAIN_LANE) {
    for (int i = 0; i < pairs; ++i)
      chainDerivativeRow(m, occupied, slots, t, out, i, 0, 1);
  }
  CHAIN_SYNC();
}

static CHAIN_FN inline double chainAddProduct(double sum, double a, double b) {
#ifdef __CUDA_ARCH__
  return __dadd_rn(sum, __dmul_rn(a, b));
#else
  const volatile double term = a * b;
  return sum + term;
#endif
}

/* The last vector is HO. Compact storage needs only O0*Oi and Oi*Oi
 * before it. Stored dense SR forms OO with the existing matrix product.
 * Every chain visit has unit weight. Normalize once in SRReduceMoments. */
static CHAIN_FN inline double chainMoment(const ChainModel *m, size_t element) {
  const size_t rows = m->rows, i = element % rows;
  const int ho = element >= (size_t)m->momentCount - rows;
  const size_t j = m->compact && element >= rows ? i : element / rows;
  double sum = 0.0;
  for (int s = 0; s < m->samples; ++s) {
    const double *o = m->columns + (size_t)s * rows;
    const double right = ho ? m->energy[s] : o[j];
    sum = chainAddProduct(sum, o[i], right);
  }
  return sum;
}

#endif
