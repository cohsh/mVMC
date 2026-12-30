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
#ifdef MVMC_CUDA_HOPS
#include "cuda_hops.h"
#endif

static double left(int i, int k) { return k ? i % 5 - 2 : i % 7 - 3; }

#ifdef MVMC_CUDA_HOPS
/* Independent dyadic oracle. A nonskew inverse exposes transposition
 * errors and a nonzero Slater diagonal tests destination substitution. */
static int checkHops(void) {
  enum { n = 34, sites = 68, projections = 3, capacity = 5, length = n * projections };
  double slater[projections * sites * sites], inverse[projections * n * n];
  double host[length + 1], device[length + 1];
  int occupied[n];
  const HopTarget hops[capacity] = {{0, 1}, {16, 33}, {17, 35}, {27, 49}, {33, 67}};
  for (int i = 0; i < n; ++i) occupied[i] = 2*i;
  for (int i = 0; i < projections * sites * sites; ++i)
    slater[i] = left(i, 0) + 0x1p-24;
  slater[sites + 1] = 1.0;
  slater[sites + 2] = 1.0 + 0x1p-30;
  if (cudaHopsCreate(0, sites, projections, capacity, slater) ||
      cudaHopsCreate(n, sites, projections, 0, slater) ||
      cudaHopsCreate(INT_MAX, INT_MAX, INT_MAX, capacity, slater)) return 0;
  CudaHops *state = cudaHopsCreate(n, sites, projections, capacity, slater);
  if (!state) return 0;
  HopTraffic traffic = {0};
  int ok = cudaHopsBytes(state) >= sizeof(slater) + sizeof(inverse);
  for (int pass = 0; ok && pass < 4; ++pass) {
    const int update = pass % 2;
    const int count = update ? 1 : capacity - pass;
    const HopTarget *targets = hops + (pass == 3 ? capacity - 1 : 0);
    const int outputs = (update ? n : count) * projections;
    for (int i = 0; i < projections * n * n; ++i) inverse[i] = left(i + pass, 1);
    if (pass == 0) {
      /* The separately rounded product (1-u)(1+u) cancels 1 exactly.
       * A fused subtraction would instead leave a nonzero residual. */
      memset(inverse, 0, n * sizeof(double));
      inverse[0] = 1.0;
      inverse[1] = -(1.0 - 0x1p-30);
    }
    for (int i = 0; i <= length; ++i) host[i] = device[i] = NAN;
    if (pass == 0 && (cudaHopsRun(state, inverse, occupied, hops, capacity + 1, 0, device, &traffic) ||
                      cudaHopsRun(state, inverse, occupied, hops, 1, 1, device, &traffic))) {
      ok = 0;
      break;
    }
    if (update) occupied[targets->row] = targets->dest;
    hostHopProducts(n, sites, projections, slater, inverse, occupied, targets, count, update, host);
    ok = cudaHopsRun(state, inverse, occupied, targets, count, update, device, &traffic);
    for (int k = 0; ok && k < outputs; ++k) {
      const int q = update ? k/n : k%projections;
      const HopTarget hop = targets[update ? 0 : k/projections];
      const double *matrix = inverse + q*n*n;
      const double *row = slater + (q*sites + hop.dest)*sites;
      double expected = 0;
      for (int j = n - 1; j >= 0; --j) {
        const int site = j == hop.row ? hop.dest : occupied[j];
        const volatile double term = row[site] * matrix[update ? j*n + k%n : hop.row*n + j];
        expected -= term;
      }
      ok = host[k] == expected && device[k] == expected;
    }
    ok = ok && isnan(host[outputs]) && isnan(device[outputs]);
    if (update) occupied[targets->row] = 2*targets->row;
  }
  cudaHopsDestroy(state);
  return ok && traffic.inverse_uploads == 4 && !traffic.reuses &&
         traffic.d2h_calls == 4 && traffic.blocking_copies == 4;
}

/* Independent reference: each occupied spin pair forms a two-by-two
 * skew block. Its inverse is known from the two orbital labels. Move
 * both ends, including columns beyond the first CUDA thread group. */
static int checkResidentHops(void) {
  enum { n = 260, sites = 2*n, projections = 3, pairs = n/2 };
  static double slater[projections * sites * sites], inverse[projections * n * n];
  double result[projections * n];
  int occupied[n];
  for (int i = 0; i < n; ++i) occupied[i] = 2*i;
  for (int q = 0; q < projections; ++q) {
    double *s = slater + q*sites*sites;
    for (int i = 0; i < pairs; ++i) {
      for (int k = 0; k < 4; ++k) {
        const int a = 2*i + k%2, b = 2*(pairs+i) + k/2;
        s[a*sites+b] = 1 << (q+k);
        s[b*sites+a] = -s[a*sites+b];
      }
    }
  }
  CudaHops *state = cudaHopsCreate(n, sites, projections, 1, slater);
  if (!state) return 0;
  HopTraffic traffic = {0};
  const int rows[] = {0, pairs, 0, pairs, n-1, pairs-1, n-1, pairs-1};
  int ok = 1;
  for (int step = 0; ok && step < 8; ++step) {
    if (step == 4) {
      /* A host rebuild can replace the matrix at the very same address. */
      occupied[n-1] ^= 1;
      occupied[pairs-1] ^= 1;
      cudaHopsInvalidate(state);
    }
    for (int q = 0; q < projections; ++q) {
      double *x = inverse + q*n*n;
      for (int i = 0; i < pairs; ++i) {
        const int j = i + pairs;
        x[j*n+i] = 1.0 / slater[(q*sites + occupied[i])*sites + occupied[j]];
        x[i*n+j] = -x[j*n+i];
      }
    }
    const int row = rows[step];
    const int old = occupied[row], partner = occupied[(row + pairs)%n];
    const HopTarget hop = {row, old ^ 1};
    occupied[row] = hop.dest;
    ok = cudaHopsRun(state, inverse, occupied, &hop, 1, 1, result, &traffic);
    for (int q = 0; ok && q < projections; ++q) {
      const double *s = slater + q*sites*sites;
      const double pivot = -s[hop.dest*sites+partner] / s[old*sites+partner];
      for (int j = 0; ok && j < n; ++j)
        ok = result[q*n+j] == (j == row ? pivot : 0.0);
    }
  }
  cudaHopsDestroy(state);
  return ok && traffic.reuses == 6 && traffic.inverse_uploads == 2 &&
         traffic.inverse_bytes == 2*sizeof(inverse) && traffic.h2d_calls == 2 &&
         traffic.h2d_bytes == 2*(sizeof(inverse)+sizeof(occupied)) &&
         traffic.d2h_calls == 8 && traffic.d2h_bytes == 8*sizeof(result) &&
         traffic.blocking_copies == 8;
}
#endif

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
#ifdef MVMC_CUDA_HOPS
  if (!checkHops() || !checkResidentHops()) {
    fprintf(stderr, "CUDA hop product check failed\n");
    return 1;
  }
#endif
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
