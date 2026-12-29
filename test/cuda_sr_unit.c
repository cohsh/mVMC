/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Independent rank-one identities with exactly representable integer sums.
 * Exercise odd dimensions and repeated use after the host columns change. */
#include <limits.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cuda_sr.h"
#ifdef MVMC_CUDA_ORDERED
#include "sr_ordered.h"
#endif

static double left(int i, int k) { return k ? i % 5 - 2 : i % 7 - 3; }

/* Independent column dot products are exact for these dyadic inputs.
 * Poison the output and change the input at the same address on each call. */
static int checkGram(void) {
  enum { rows = 257, cols = 19 };
  const int shapes[][2] = {{1, 1}, {rows, cols}, {1, cols}, {rows, 1}, {rows, cols}};
  double b[rows*cols] = {0}, gram[cols*cols];
  size_t bytes = 1;
  if (cudaSRGram(INT_MAX, INT_MAX, b, gram, &bytes) || bytes ||
      cudaSRGram(0, 1, b, gram, &bytes) || cudaSRGram(1, 0, b, gram, &bytes)) return 0;
  for (size_t pass = 0; pass < sizeof(shapes) / sizeof(shapes[0]); ++pass) {
    const int n = shapes[pass][0], m = shapes[pass][1];
    for (int j = 0; j < m; ++j)
      for (int i = 0; i < n; ++i)
        b[j*n + i] = left(i + j + (int)pass, j % 2);
    b[0] += 0x1p-20;  /* The squared norm needs more than FP32 precision. */
    for (int i = 0; i < m*m; ++i) gram[i] = NAN;
    bytes = 0;
    if (!cudaSRGram(n, m, b, gram, &bytes) || bytes < (size_t)n*m*sizeof(double)) return 0;
    for (int j = 0; j < m; ++j)
      for (int i = 0; i <= j; ++i) {
        double dot = 0;
        for (int k = 0; k < n; ++k) dot += b[i*n + k] * b[j*n + k];
        if (gram[j*m + i] != dot) return 0;
      }
  }
  return 1;
}

static int check(int n, int m, int parts, int ordered) {
  const size_t entries = (size_t)n * m * parts;
  double *columns = malloc(entries * sizeof(double));
  double *x = malloc((size_t)n * sizeof(double)), *z = malloc((size_t)n * sizeof(double));
  CudaSR state = {0};
  double weight[2] = {0};
  int ok = 0;
  if (!columns || !x || !z) goto done;
  for (int k = 0; k < parts; ++k) {
    for (int j = 0; j < m; ++j) {
      double right = k ? j % 3 - 1 : j % 4 + 1;
      weight[k] += right * right;
      for (int i = 0; i < n; ++i)
        columns[((size_t)k*m + j)*n + i] = left(i, k) * right;
    }
  }
  if (!cudaSRCreate(&state, n, m, parts, columns)) goto done;
  state.ordered = ordered;
  memset(columns, 0, entries * sizeof(double));
  for (int pass = 1; pass <= 3; ++pass) {
    double dot[2] = {0};
    for (int i = 0; i < n; ++i) {
      x[i] = (i + pass) % 11 - 5;
      for (int k = 0; k < parts; ++k) dot[k] += left(i, k) * x[i];
    }
    for (int k = 0; k < parts; ++k)
      if (!cudaSRComponent(&state, k, x, z)) goto done;
    for (int i = 0; i < n; ++i) {
      double expected = 0;
      for (int k = 0; k < parts; ++k) expected += weight[k] * dot[k] * left(i, k);
      if (z[i] != expected) goto done;
    }
  }
  ok = state.products == 3 && state.matrix_bytes == entries * sizeof(double);
done:
  cudaSRDestroy(&state);
  free(z);
  free(x);
  free(columns);
  return ok;
}

#ifdef MVMC_CUDA_ORDERED
/* An independent extended-precision sum bounds the error of both products.
 * Odd dimensions, cancellation and non-binary fractions expose differences
 * that exactly representable rank-one columns cannot detect. */
static int compareOrdered(void) {
  enum { n = 257, m = 19, parts = 2 };
  double a[parts*m*n], x[n], host[n], device[n], y[m];
  long double reference[n] = {0}, magnitude[n] = {0};
  CudaSR state = {0};
  for (int i = 0; i < n; ++i) x[i] = (i % 11 - 5) / 7.0;
  for (int k = 0; k < parts; ++k) {
    for (int j = 0; j < m; ++j) {
      double *column = a + (k*m + j)*n;
      long double dot = 0, scale = 0;
      for (int i = 0; i < n; ++i) {
        column[i] = ((7*i + 3*j + k) % 29 - 14) / (11.0 + j);
        long double term = (long double)column[i] * x[i];
        dot += term;
        scale += fabsl(term);
      }
      for (int i = 0; i < n; ++i) {
        reference[i] += column[i] * dot;
        magnitude[i] += fabs(column[i]) * scale;
      }
    }
    srOrderedProduct(n, m, a + k*m*n, x, y, host, k);
  }
  if (!cudaSRCreate(&state, n, m, parts, a)) return 0;
  state.ordered = 1;
  int ok = 1;
  for (int k = 0; k < parts; ++k)
    if (!cudaSRComponent(&state, k, x, device)) ok = 0;
  cudaSRDestroy(&state);
  if (!ok || memcmp(host, device, sizeof(host))) return 0;
  for (int i = 0; i < n; ++i)
    if (!isfinite(host[i]) || fabsl(reference[i] - host[i]) >
        2 * DBL_EPSILON * (n + parts*m) * magnitude[i]) return 0;
  return 1;
}
#endif

int main(void) {
  CudaSR state = {0};
  double dummy = 0;
  if (!checkGram()) {
    fprintf(stderr, "CUDA sample-space Gram check failed\n");
    return 1;
  }
  if (cudaSRCreate(&state, INT_MAX, INT_MAX, 2, &dummy) || state.device ||
#ifdef MVMC_CUDA_ORDERED
      !compareOrdered() || !check(4099, 129, 1, 1) || !check(4099, 129, 2, 1) ||
#endif
      !check(4099, 129, 1, 0) || !check(4099, 129, 2, 0)) {
    fprintf(stderr, "CUDA SR product check failed\n");
    return 1;
  }
  return 0;
}
