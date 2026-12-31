/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_REFRESH_H
#define MVMC_CHAIN_REFRESH_H

#include <stdint.h>
#include "pair_arithmetic.h"

/* One warp searches the active column. Break ties by the first row,
 * exactly as the increasing host scan does. Only lane zero uses the
 * final index. All CUDA chain blocks consist of whole warps. */
static CHAIN_FN inline int chainPivotRow(const double *column, int k, int m,
                                        int lane, int width) {
  int row = k;
  double peak = fabs(column[k]);
  CHAIN_ORDERED(double, value, i, k + 1 + lane, m, width, fabs(column[i]),
                if (value > peak) { row = i; peak = value; });
#ifdef __CUDACC__
  for (int d = width / 2; d; d /= 2) {
    const double value = __shfl_down_sync(0xffffffffu, peak, d);
    const int index = __shfl_down_sync(0xffffffffu, row, d);
    if (value > peak || (value == peak && index < row)) {
      row = index;
      peak = value;
    }
  }
  /* Finish every read of this column before lane zero swaps rows. */
  __syncwarp();
#endif
  return row;
}

/* One cooperative block owns an unrotated, real spin-major configuration.
 * The occupied matrix is [0 F; -F^T 0]. Reduce [F I] by partial pivoting,
 * retaining each unscaled diagonal and the one-based row interchange for
 * the same Pfaffian reconstruction as LAPACK. The two results are committed
 * together. Failure requests the full host treatment, never a zero weight.
 * scratch holds n*n doubles, pivots at least n/2 integers. */
static CHAIN_FN inline int chainRefresh(int n, int sites2, const int *occupied,
                                       const double *slater, double *inverse,
                                       double *pf, double *scratch, int *pivots,
                                       int *validBlock) {
  if (validBlock) *validBlock = 0;
  if (n < 2 || n % 2 || sites2 < n || sites2 % 2 ||
      (size_t)sites2 > SIZE_MAX / sizeof(double) / sites2 ||
      !occupied || !slater || !pf || !scratch || !pivots) return 0;
  const int m = n / 2, sites = sites2 / 2;
  /* A candidate needs only its signed value. No division by a small
   * final pivot or inverse construction is needed in that case. */
  const int columns = inverse ? n : m;
  const size_t square = (size_t)m * m;
  double *a = scratch, *x = a + square, *original = x + square, *error = original + square;
  /* Give each warp a column and its lanes contiguous rows. This also
   * avoids a quotient and remainder for every elimination entry. */
#ifdef __CUDACC__
  const int width = warpSize, lane = CHAIN_LANE % width;
  const int first = CHAIN_LANE / width, stride = CHAIN_WIDTH / width;
#else
  const int width = 1, lane = 0, first = 0, stride = 1;
#endif
  int valid = 1;
  for (int i = CHAIN_LANE; i < m; i += CHAIN_WIDTH)
    valid &= occupied[i] >= 0 && occupied[i] < sites &&
             occupied[m+i] >= sites && occupied[m+i] < sites2;
  if (!CHAIN_ALL(valid)) return 0;

  for (int j = first; j < m; j += stride) {
    const double *down = slater + (size_t)occupied[m+j] * sites2;
    for (int i = lane; i < m; i += width) {
      const size_t t = (size_t)j * m + i;
      const double *up = slater + (size_t)occupied[i] * sites2;
      const double f = -down[occupied[i]];
      valid &= isfinite(f) && up[occupied[m+j]] == f &&
               up[occupied[j]] == 0.0 && down[occupied[m+i]] == 0.0;
      if (i != j) valid &= occupied[i] != occupied[j] && occupied[m+i] != occupied[m+j];
      original[t] = a[t] = f;
      if (inverse) x[t] = i == j;
    }
  }
  if (!CHAIN_ALL(valid)) return 0;

  /* Only a valid block may be retried with a different factorization. */
  if (validBlock) *validBlock = 1;
  for (int k = 0; k < m; ++k) {
    double *column = a + (size_t)k * m;
    int selected = k;
    if (first == 0) selected = chainPivotRow(column, k, m, lane, width);
    if (CHAIN_LANE == 0) {
      const double value = column[selected];
      column[selected] = column[k];
      column[k] = value;
      pivots[k] = value != 0.0 && isfinite(value) ? selected + 1 : 0;
    }
    CHAIN_SYNC();
    const int row = pivots[k] - 1;
    if (row < 0) return 0;

    /* The retired column supplies the original elimination multipliers.
     * Never write it while another lane reads it. */
    for (int j = k+1+CHAIN_LANE; j < columns; j += CHAIN_WIDTH) {
      double *target = a + (size_t)j * m;
      const double value = target[row];
      target[row] = target[k];
      target[k] = value / column[k];
      valid &= isfinite(target[k]);
    }
    CHAIN_SYNC();
#ifdef __CUDACC__
    /* The multiplier row k and the retired column stay fixed here. */
    cudaBlock(m, k+1, columns, [&](int i, int j) {
      const double *target = a + (size_t)j * m;
      return target[i] - column[i] * target[k];
    }, [&](int i, int j, double value) {
      if (i == k) return;
      a[(size_t)j*m+i] = value;
      valid &= isfinite(value);
    });
#else
    for (int j = k+1; j < columns; ++j) {
      double *target = a + (size_t)j * m;
      const double factor = target[k];
      for (int i = 0; i < m; ++i) {
        if (i == k) continue;
        target[i] -= column[i] * factor;
        valid &= isfinite(target[i]);
      }
    }
#endif
    CHAIN_SYNC();
  }

  double candidate = 0.0;
  if (CHAIN_LANE == 0) candidate = BFStablePf_real(a, pivots, m);
  if (!CHAIN_ALL(valid)) return 0;

  if (!inverse) {
    /* A nonzero diagonal left by cancellation need not resolve a rank.
     * Refer pivots within roundoff of the input column scale to the
     * full host factorization. A uniformly small column is admissible. */
    for (int j = CHAIN_LANE; j < m; j += CHAIN_WIDTH) {
      const size_t offset = (size_t)j*m;
      const double scale = pairColumnSum(original + offset, m);
      valid &= fabs(a[offset+j]) > (m*DBL_EPSILON) * scale;
    }
    if (!CHAIN_ALL(valid)) return 0;
    if (CHAIN_LANE == 0) *pf = candidate;
    CHAIN_SYNC();
    return isfinite(*pf) && fabs(*pf) >= DBL_MIN;
  }

  /* Check the one-norm of F X - I before replacing the chain state.
   * Reuse the retired left block and the checked residuals for norms. */
  for (int j = first; j < m; j += stride) {
    const size_t start = (size_t)j * m;
    for (int i = lane; i < m; i += width) {
      double dot = 0.0;
      CHAIN_ORDERED(double, term, k, 0, m, 1, original[(size_t)k*m+i] * x[start+k], dot += term);
      error[start+i] = dot - (i == j);
    }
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
  for (int i = first; i < m; i += stride) {
    for (int j = lane; j < m; j += width) {
      inverse[(size_t)i*n+j] = inverse[(size_t)(m+i)*n+m+j] = 0.0;
      pairInverseEntry_real(inverse, m, i, j, x[(size_t)j*m+i]);
    }
  }
  CHAIN_SYNC();
  return 1;
}
#endif
