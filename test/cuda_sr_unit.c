/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Independent rank-one identities with exactly representable integer sums.
 * Exercise odd dimensions and repeated use after the host columns change. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cuda_sr.h"

static double left(int i, int k) { return k ? i % 5 - 2 : i % 7 - 3; }

static int check(int n, int m, int parts) {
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

int main(void) {
  CudaSR state = {0};
  double dummy = 0;
  if (cudaSRCreate(&state, INT_MAX, INT_MAX, 2, &dummy) || state.device ||
      !check(4099, 129, 1) || !check(4099, 129, 2)) {
    fprintf(stderr, "CUDA SR product check failed\n");
    return 1;
  }
  return 0;
}
