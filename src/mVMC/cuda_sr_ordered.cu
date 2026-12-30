/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cuda_runtime.h>
#include "include/sr_ordered.h"

/* The full-width residual is independent of the centered Gram product.
 * Give a block to each output coordinate in both contractions. */
static __global__ void srColumns(int n, size_t pitch, size_t stride,
    const double *a, const double *x, double *y) {
  __shared__ double sums[SR_ORDERED_LANES];
  srOrderedDot(n, a + blockIdx.x*pitch, stride, x, y + blockIdx.x,
               sums, threadIdx.x, SR_ORDERED_LANES);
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
static int orderedProduct(int n, int m, const double *a, const double *x,
                                   double *y, double *z, int accumulate, int residual) {
  if (!srOrderedShape(n, m)) return 0;
  srColumns<<<m, SR_ORDERED_LANES>>>(n, n, 1, a, x, y);
  if (cudaGetLastError() != cudaSuccess) return 0;
  if (residual) {
    srColumns<<<n, SR_ORDERED_LANES>>>(m, 1, n, a, y, z);
  } else {
    const int blocks = 1 + (n - 1) / SR_ORDERED_LANES;
    srRows<<<blocks, SR_ORDERED_LANES>>>(n, m, a, y, z, accumulate);
  }
  return cudaGetLastError() == cudaSuccess;
}

extern "C" int cudaSRResidualProduct(int n, int m, const double *a, const double *x,
                                    double *y, double *z) {
  return orderedProduct(n, m, a, x, y, z, 0, 1);
}

extern "C" int cudaSROrderedProduct(int n, int m, const double *a, const double *x,
                                   double *y, double *z, int accumulate) {
  return orderedProduct(n, m, a, x, y, z, accumulate, 0);
}
