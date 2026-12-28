/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_SMALL_SKEW_H
#define MVMC_SMALL_SKEW_H

#include <float.h>
#include <math.h>

/* Principal pivot transforms swap two inputs with their outputs in
 * y = A x. For the pivot block B = [0 b; -b 0] and its coupling C,
 * the new diagonal blocks are B^-1 and D + C^T B^-1 C. The off-diagonal
 * block is -B^-1 C. After every pair has been swapped, x = A^-1 y.
 * Each b multiplies the Pfaffian of the remaining Schur complement.
 *
 * Read only the authoritative column-major upper triangle. Leave the
 * input intact on failure for the general factorization and zero test. */
static inline int pivotSkewBlock(int n, double *a, double *pf) {
  if (n < 2 || n > 8 || n % 2) return 0;
  double m[8][8], original[8][8];
  int order[8];
  double product = 1.0, scale = 0.0;
  for (int i = 0; i < n; ++i) {
    order[i] = i;
    m[i][i] = original[i][i] = 0.0;
    for (int j = 0; j < i; ++j) {
      const double value = a[i*n+j];
      if (!isfinite(value)) return 0;
      if (fabs(value) > scale) scale = fabs(value);
      original[j][i] = m[j][i] = value;
      original[i][j] = m[i][j] = -value;
    }
  }
  if (!isnormal(scale)) return 0;
  for (int last = n-1; last > 0; last -= 2) {
    const int k = order[last];
    int pos = last-1;
    for (int i = 0; i < last-1; ++i)
      if (fabs(m[order[i]][k]) > fabs(m[order[pos]][k])) pos = i;
    const int j = order[pos];
    const double pivot = m[j][k];
    if (!(fabs(pivot) > sqrt(DBL_EPSILON)*scale)) return 0;
    if (pos != last-1) {
      order[pos] = order[last-1];
      product = -product;
    }
    product *= pivot;
    if (!isnormal(product)) return 0;

    const double reciprocal = 1.0 / pivot;
    /* Already pivoted rows still participate in the transform. Exclude
     * just this pair once, outside the triangular update. */
    double u[8], v[8];
    int other[8], count = 0;
    for (int i = 0; i < n; ++i) {
      if (i == j || i == k) continue;
      other[count++] = i;
      u[i] = m[k][i]*reciprocal;
      v[i] = -m[j][i]*reciprocal;
    }
    for (int r = 0; r < count; ++r) {
      const int row = other[r];
      const double arow = m[j][row], brow = m[k][row];
      for (int c = r+1; c < count; ++c) {
        const int col = other[c];
        m[row][col] -= arow*u[col] + brow*v[col];
        m[col][row] = -m[row][col];
      }
      m[j][row] = u[row];
      m[row][j] = -u[row];
      m[k][row] = v[row];
      m[row][k] = -v[row];
    }
    m[j][k] = -reciprocal;
    m[k][j] = reciprocal;
  }

  /* Check every column before committing. Skew symmetry gives the
   * transpose residual for the opposite multiplication order. */
  for (int i = 0; i < n; ++i) {
    /* Accumulate independent columns together, in the original k order. */
    double dot[8] = {0};
    for (int k = 0; k < n; ++k) {
      if (k == i) continue;
      for (int j = 0; j < n; ++j) dot[j] += original[i][k]*m[k][j];
    }
    double error = 0.0, norm = 0.0;
    for (int j = 0; j < n; ++j) {
      norm += fabs(m[i][j]);
      error += fabs(dot[j] - (i == j));
    }
    if (!(error <= 4096*DBL_EPSILON && n*scale*norm < 1/sqrt(DBL_EPSILON))) return 0;
  }
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j) a[i*n+j] = m[i][j];
  *pf = product;
  return 1;
}

/* Keep the full tile extent visible to the optimizer in the inner products. */
static inline int pivotSmallSkew(int n, double *a, double *pf) {
  return n == 8 ? pivotSkewBlock(8, a, pf) : pivotSkewBlock(n, a, pf);
}
#endif
