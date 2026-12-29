/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cuda_runtime.h>
#include "include/sr_ordered.h"

static __global__ void srColumns(int n, const double *a, const double *x, double *y) {
  __shared__ double sums[SR_ORDERED_LANES];
  const size_t j = blockIdx.x;
  srOrderedColumn(n, a + j * n, x, y + j, sums, threadIdx.x, SR_ORDERED_LANES);
}

static __global__ void srRows(int n, int m, const double *a, const double *y,
                              double *z, int accumulate) {
  const size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
  if (i < (size_t)n) {
    double sum;
    srOrderedRows(n, m, a + i, y, z + i, accumulate, 1, &sum);
  }
}

/* Both launches use the default stream. The caller checks completion
 * when it copies the final component back to the host. */
extern "C" int cudaSROrderedProduct(int n, int m, const double *a, const double *x,
                                   double *y, double *z, int accumulate) {
  if (!srOrderedShape(n, m)) return 0;
  srColumns<<<m, SR_ORDERED_LANES>>>(n, a, x, y);
  if (cudaGetLastError() != cudaSuccess) return 0;
  const int blocks = 1 + (n - 1) / SR_ORDERED_LANES;
  srRows<<<blocks, SR_ORDERED_LANES>>>(n, m, a, y, z, accumulate);
  return cudaGetLastError() == cudaSuccess;
}
