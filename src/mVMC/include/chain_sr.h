/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_SR_H
#define MVMC_CHAIN_SR_H

/* The caller supplies an unrotated, nonsingular, fixed-spin state and a
 * checked signed one-based orbital map. In contractSlaterComponent's
 * row-major convention, the projection weight and Pfaffian cancel against
 * the overlap. Only the up-down block contributes to d log Pf / d F.
 * Multiple site pairs can share a parameter. Keep the original electron
 * order and a single writer for this chain's zero-initialized column. */
static CHAIN_FN inline void chainDerivative(int n, int sites, const int *occupied,
                                           const double *inverse, const int *orbital,
                                           double *slaterDerivative) {
  CHAIN_SYNC();
  if (CHAIN_LANE == 0) {
    const int pairs = n / 2;
    for (int i = 0; i < pairs; ++i) {
      const int *map = orbital + (size_t)occupied[i] * sites;
      for (int j = pairs; j < n; ++j) {
        const int key = map[occupied[j] - sites];
        const double entry = inverse[(size_t)i * n + j];
        slaterDerivative[(key > 0 ? key : -key) - 1] += key > 0 ? -entry : entry;
      }
    }
  }
  CHAIN_SYNC();
}

/* One output per worker. The last column of the direct SR moment buffer
 * is HO, so the final operand there is the measured local energy.
 * Keep the unweighted sample order and defer normalization to SRReduceMoments. */
static CHAIN_FN inline double chainMoment(int rows, int samples, const double *columns,
                                         const double *energy, size_t element) {
  const size_t i = element % rows, j = element / rows;
  double sum = 0.0;
  for (int s = 0; s < samples; ++s) {
    const double *o = columns + (size_t)s * rows;
    const double right = j == (size_t)rows ? energy[s] : o[j];
#ifdef __CUDA_ARCH__
    sum = __dadd_rn(sum, __dmul_rn(o[i], right));
#else
    const volatile double term = o[i] * right;
    sum += term;
#endif
  }
  return sum;
}

#endif
