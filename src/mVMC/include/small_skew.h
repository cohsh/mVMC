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
    double u[8], v[8];
    for (int i = 0; i < n; ++i) {
      u[i] = m[k][i]*reciprocal;
      v[i] = -m[j][i]*reciprocal;
    }
    for (int row = 0; row < n; ++row) {
      if (row == j || row == k) continue;
      for (int col = row+1; col < n; ++col) {
        if (col == j || col == k) continue;
        m[row][col] -= m[j][row]*u[col] + m[k][row]*v[col];
        m[col][row] = -m[row][col];
      }
    }
    for (int i = 0; i < n; ++i) {
      if (i == j || i == k) continue;
      m[j][i] = u[i];
      m[i][j] = -u[i];
      m[k][i] = v[i];
      m[i][k] = -v[i];
    }
    m[j][k] = -reciprocal;
    m[k][j] = reciprocal;
  }

  /* Check every column before committing. Skew symmetry gives the
   * transpose residual for the opposite multiplication order. */
  for (int i = 0; i < n; ++i) {
    double error = 0.0, norm = 0.0;
    for (int j = 0; j < n; ++j) {
      norm += fabs(m[i][j]);
      double dot = 0.0;
      for (int k = 0; k < n; ++k) dot -= original[i][k]*m[j][k];
      error += fabs(dot - (i == j));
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
