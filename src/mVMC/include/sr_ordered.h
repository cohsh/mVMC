/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_SR_ORDERED_H
#define MVMC_SR_ORDERED_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __CUDACC__
#define SR_ORDERED_HD __host__ __device__
#else
#define SR_ORDERED_HD
#endif

static inline SR_ORDERED_HD double srCenteredValue(double value, double sqrtw, double mean,
                                                   double invNorm, double scale) {
  return (value - sqrtw * mean) * invNorm * scale;
}

/* The lane count is part of the arithmetic order. Each column has one
 * partial sum per row residue class, followed by a fixed binary tree.
 * One CPU worker visits every lane. A CUDA block assigns one per thread. */
enum { SR_ORDERED_LANES = 128 };

static inline SR_ORDERED_HD size_t srOrderedCount(size_t left) {
  return left < SR_ORDERED_LANES ? left : SR_ORDERED_LANES;
}

static inline SR_ORDERED_HD void srOrderedDot(size_t n, const double *column, size_t stride,
                                                const double *x, double *y,
                                                double *sums, size_t lane, size_t step) {
  for (size_t k = lane; k < SR_ORDERED_LANES; k += step) sums[k] = 0.0;
  for (size_t start = 0; start < n; start += SR_ORDERED_LANES) {
    const size_t count = srOrderedCount(n - start);
    for (size_t k = lane; k < count; k += step)
      sums[k] = fma(column[(start + k)*stride], x[start + k], sums[k]);
  }
  for (size_t width = SR_ORDERED_LANES / 2; width; width /= 2) {
#ifdef __CUDA_ARCH__
    __syncthreads();
#endif
    for (size_t k = lane; k < width; k += step) sums[k] += sums[k + width];
  }
  if (!lane) *y = sums[0];
}

static inline SR_ORDERED_HD void srOrderedColumn(size_t n, const double *column,
                                               const double *x, double *y,
                                               double *sums, size_t lane, size_t step) {
  srOrderedDot(n, column, 1, x, y, sums, lane, step);
}

/* Adjacent output rows are independent. Visit columns in ascending order
 * and avoid reading the destination on the first real component. */
static inline SR_ORDERED_HD void srOrderedRows(size_t n, size_t m, const double *a,
                                              const double *y, double *z, int accumulate,
                                              size_t count, double *sums) {
  for (size_t k = 0; k < count; ++k) sums[k] = accumulate ? z[k] : 0.0;
  for (size_t j = 0; j < m; ++j)
    for (size_t k = 0; k < count; ++k)
      sums[k] = fma(a[j * n + k], y[j], sums[k]);
  for (size_t k = 0; k < count; ++k) z[k] = sums[k];
}

#undef SR_ORDERED_HD

static inline int srOrderedShape(int n, int m) {
  return n > 0 && m > 0 && (size_t)n <= SIZE_MAX / sizeof(double) / (size_t)m;
}

/* The caller owns the checked n-by-m column-major workspace. Nonfinite
 * arithmetic propagates to the solver's common convergence checks. */
static inline void srOrderedProduct(int n, int m, const double *a, const double *x,
                                    double *y, double *z, int accumulate) {
  if (!srOrderedShape(n, m)) return;
  double sums[SR_ORDERED_LANES];
  for (int j = 0; j < m; ++j)
    srOrderedColumn(n, a + (size_t)j * n, x, y + j, sums, 0, 1);
  for (size_t i = 0; i < (size_t)n; i += SR_ORDERED_LANES)
    srOrderedRows(n, m, a + i, y, z + i, accumulate, srOrderedCount(n - i), sums);
}

#ifdef __cplusplus
extern "C"
#endif
int cudaSRResidualProduct(int n, int m, const double *a, const double *x,
                          double *y, double *z);

#ifdef __cplusplus
extern "C"
#endif
int cudaSROrderedProduct(int n, int m, const double *a, const double *x,
                         double *y, double *z, int accumulate);

#endif
