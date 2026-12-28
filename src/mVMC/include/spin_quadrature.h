/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_SPIN_QUADRATURE_H
#define MVMC_SPIN_QUADRATURE_H

#include <complex.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#ifdef _mpi_use
#include <mpi.h>
#endif
#include "blas_externs.h"
#include "gauleg.h"
#include "legendrepoly.h"

/* Each term of an antiparallel Pfaffian with p up and p down electrons
 * has equally many up-up and down-down pairs. Their sine factors occur
 * in pairs, leaving a polynomial of degree at most p in cos(beta).
 * Multiplication by P_S raises the required degree to p + S. */
static int spinRuleOrder(int original, int pairs, int spin) {
  if (pairs <= 0 || spin < 0 || spin > pairs || spin > INT_MAX - pairs)
    return 0;
  const int k = (pairs + spin) / 2 + 1;
  /* A single point is reserved for the unrotated state. */
  return k > 1 && k < original ? k : 0;
}

/* Gaussian quadrature for the original discrete measure. Construct the
 * Jacobi matrix by orthogonalizing on its support. The spin polynomial
 * is applied later so that the measure here stays positive for S > 0.
 * On success the caller owns k angles followed by k positive weights. */
static double *compressedSpinRule(int n, int k, double *error) {
  if (k < 2 || n <= k || k > INT_MAX / 4 ||
      (size_t)k > SIZE_MAX / sizeof(double) / k ||
      (size_t)n > SIZE_MAX / sizeof(double) / 8) return NULL;
  const int workSize = 3 * k;
  double *jac = calloc((size_t)k * k, sizeof(double));
  double *tmp = calloc((size_t)n * 8, sizeof(double));
  double *rule = malloc(sizeof(double) * 2 * k);
  int ok = 0;
  if (!jac || !tmp || !rule) goto done;
  double *beta = tmp, *weight = beta + n, *x = weight + n;
  double *prev = x + n, *v = prev + n, *work = v + n;
  SpinIntegrationGrid(n, beta, weight);
  double mass = 0.0;
  for (int i = 0; i < n; ++i) {
    if (!(weight[i] > 0.0)) goto done;
    mass += weight[i];
    x[i] = cos(beta[i]);
  }
  double off = 0.0;
  for (int i = 0; i < n; ++i) v[i] = sqrt(weight[i] / mass);
  for (int j = 0; j < k; ++j) {
    double diag = 0.0;
    for (int i = 0; i < n; ++i) diag += x[i] * v[i] * v[i];
    jac[j + (size_t)k * j] = diag;
    if (j + 1 == k) break;
    double norm = 0.0;
    for (int i = 0; i < n; ++i) {
      prev[i] = (x[i] - diag) * v[i] - off * prev[i];
      norm += prev[i] * prev[i];
    }
    if (!(norm > 0.0) || !isfinite(norm)) goto done;
    off = sqrt(norm);
    jac[j + 1 + (size_t)k * j] = off;
    for (int i = 0; i < n; ++i) prev[i] /= off;
    double *swap = v;
    v = prev;
    prev = swap;
  }
  int info;
  M_DSYEV("V", "L", &k, jac, &k, rule, work, &workSize, &info);
  if (info) goto done;
  for (int j = 0; j < k; ++j) {
    const double q = jac[(size_t)k * j];
    if (!(fabs(rule[j]) < 1.0) || !isfinite(q) || q == 0.0) goto done;
    rule[j] = acos(rule[j]);
    rule[k + j] = mass * q * q;
  }
  /* Check every polynomial through degree 2k-1 after converting back to
   * angles. Legendre moments expose losses near the endpoints. */
  *error = 0.0;
  for (int d = 0; d < 2*k; ++d) {
    long double residual = 0.0L;
    for (int i = 0; i < n; ++i)
      residual += weight[i] * LegendrePoly(x[i], d);
    for (int j = 0; j < k; ++j)
      residual -= rule[k + j] * LegendrePoly(cos(rule[j]), d);
    if (!isfinite(residual)) goto done;
    *error = fmax(*error, fabs((double)residual));
  }
  ok = *error <= 256 * DBL_EPSILON * mass;
done:
  free(jac);
  free(tmp);
  if (!ok) free(rule);
  return ok ? rule : NULL;
}

#endif
