/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_REFRESH_H
#define MVMC_CHAIN_REFRESH_H

#include <stdint.h>
#include "pair_arithmetic.h"

/* One cooperative block owns an unrotated, real spin-major configuration.
 * The occupied matrix is [0 F; -F^T 0]. Reduce [F I] by partial pivoting,
 * retaining each unscaled diagonal and the one-based row interchange for
 * the same Pfaffian reconstruction as LAPACK. The two results are committed
 * together. Failure requests the full host treatment, never a zero weight.
 * scratch holds n*n doubles, pivots at least n/2 integers. */
static CHAIN_FN inline int chainRefresh(int n, int sites2, const int *occupied,
                                       const double *slater, double *inverse,
                                       double *pf, double *scratch, int *pivots) {
  if (n < 2 || n % 2 || sites2 < n || sites2 % 2 ||
      (size_t)sites2 > SIZE_MAX / sizeof(double) / sites2 ||
      !occupied || !slater || !inverse || !pf || !scratch || !pivots) return 0;
  const int m = n / 2, sites = sites2 / 2;
  const size_t square = (size_t)m * m;
  double *a = scratch, *x = a + square, *original = x + square, *error = original + square;
  int valid = 1;
  for (int i = CHAIN_LANE; i < m; i += CHAIN_WIDTH)
    valid &= occupied[i] >= 0 && occupied[i] < sites &&
             occupied[m+i] >= sites && occupied[m+i] < sites2;
  if (!CHAIN_ALL(valid)) return 0;

  for (int j = CHAIN_LANE; j < m; j += CHAIN_WIDTH) {
    const double *down = slater + (size_t)occupied[m+j] * sites2;
    for (int i = 0; i < m; ++i) {
      const size_t t = (size_t)j * m + i;
      const double *up = slater + (size_t)occupied[i] * sites2;
      const double f = -down[occupied[i]];
      valid &= isfinite(f) && up[occupied[m+j]] == f &&
               up[occupied[j]] == 0.0 && down[occupied[m+i]] == 0.0;
      if (i != j) valid &= occupied[i] != occupied[j] && occupied[m+i] != occupied[m+j];
      original[t] = a[t] = f;
      x[t] = i == j;
    }
  }
  if (!CHAIN_ALL(valid)) return 0;

  for (int k = 0; k < m; ++k) {
    double *column = a + (size_t)k * m;
    if (CHAIN_LANE == 0) {
      int row = k;
      for (int i = k+1; i < m; ++i)
        if (fabs(column[i]) > fabs(column[row])) row = i;
      const double value = column[row];
      column[row] = column[k];
      column[k] = value;
      pivots[k] = value != 0.0 && isfinite(value) ? row + 1 : 0;
    }
    CHAIN_SYNC();
    const int row = pivots[k] - 1;
    if (row < 0) return 0;

    /* The retired column supplies the original elimination multipliers.
     * Never write it while another lane reads it. */
    for (int j = k+1+CHAIN_LANE; j < n; j += CHAIN_WIDTH) {
      double *target = a + (size_t)j * m;
      const double value = target[row];
      target[row] = target[k];
      target[k] = value / column[k];
      valid &= isfinite(target[k]);
    }
    CHAIN_SYNC();
    const size_t count = (size_t)(n-k-1) * m;
    for (size_t t = CHAIN_LANE; t < count; t += CHAIN_WIDTH) {
      const int i = (int)(t % m);
      if (i == k) continue;
      double *target = a + ((size_t)(k+1) + t / m) * m;
      target[i] -= column[i] * target[k];
      valid &= isfinite(target[i]);
    }
    CHAIN_SYNC();
  }

  double candidate = 0.0;
  if (CHAIN_LANE == 0) candidate = BFStablePf_real(a, pivots, m);
  if (!CHAIN_ALL(valid)) return 0;

  /* Check the one-norm of F X - I before replacing the chain state.
   * Reuse the retired left block and the checked residuals for norms. */
  for (size_t t = CHAIN_LANE; t < square; t += CHAIN_WIDTH) {
    const int i = (int)(t % m), j = (int)(t / m);
    double dot = 0.0;
    for (int k = 0; k < m; ++k)
      dot += original[(size_t)k*m+i] * x[(size_t)j*m+k];
    error[t] = dot - (i == j);
  }
  CHAIN_SYNC();
  for (int j = CHAIN_LANE; j < m; j += CHAIN_WIDTH) {
    const size_t start = (size_t)j * m;
    a[j] = pairColumnSum(original + start, m);
    valid &= pairColumnSum(error + start, m) <= sqrt(DBL_EPSILON);
    error[start] = pairColumnSum(x + start, m);
  }
  CHAIN_SYNC();
  if (CHAIN_LANE == 0) {
    double norm = 0.0, inverseNorm = 0.0;
    for (int j = 0; j < m; ++j) {
      norm = fmax(norm, a[j]);
      inverseNorm = fmax(inverseNorm, error[(size_t)j*m]);
    }
    valid &= pairInverseResolved(candidate, norm * inverseNorm);
  }
  if (!CHAIN_ALL(valid)) return 0;
  if (CHAIN_LANE == 0) *pf = candidate;
  for (int i = 0; i < m; ++i) {
    for (int j = CHAIN_LANE; j < m; j += CHAIN_WIDTH) {
      inverse[(size_t)i*n+j] = inverse[(size_t)(m+i)*n+m+j] = 0.0;
      pairInverseEntry_real(inverse, m, i, j, x[(size_t)j*m+i]);
    }
  }
  CHAIN_SYNC();
  return 1;
}
#endif
