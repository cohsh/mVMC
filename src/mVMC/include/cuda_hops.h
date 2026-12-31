/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CUDA_HOPS_H
#define MVMC_CUDA_HOPS_H

#include <stddef.h>
#include <stdint.h>
#include "cuda_burst.h"

typedef struct CudaHops CudaHops;
typedef struct { int row, dest; } HopTarget;
typedef struct {
  size_t inverse_uploads, inverse_bytes, reuses;
  size_t h2d_calls, h2d_bytes, d2h_calls, d2h_bytes, blocking_copies;
} HopTraffic;

#ifdef __cplusplus
extern "C" {
#endif

/* The Slater table is immutable for the lifetime of the workspace. */
CudaHops *cudaHopsCreate(int n, int sites2, int projections, int capacity,
                         const double *slater);
void cudaHopsDestroy(CudaHops *hops);
size_t cudaHopsBytes(const CudaHops *hops);

/* Call after any host-only change to the chain inverse. A rejected
 * proposal does not change the inverse. Measurements always reload. */
void cudaHopsInvalidate(CudaHops *hops);

/* Supply absolute occupied orbital indices. For an accepted hop, count
 * is one and the configuration already includes the new destination.
 * Output is [projection][column] for updates and [hop][projection] for
 * measurements. Successful updates advance a speculative device copy.
 * Discard it if the host declines the result. Traffic excludes setup. */
int cudaHopsRun(CudaHops *hops, const double *inverse, const int *occupied,
                const HopTarget *targets, int count, int update, double *output, HopTraffic *traffic);

#ifdef __cplusplus
}
#endif

/* Account for the Slater table, the current inverse, the scaled pivot,
 * the larger output shape and both index arrays without overflowing any intermediate. */
static inline size_t hopStorageBytes(int n, int sites2, int projections, int capacity) {
  if (n <= 0 || sites2 < n || projections <= 0 || capacity <= 0 ||
      (size_t)capacity > SIZE_MAX / sizeof(HopTarget)) return 0;
  size_t indices = (size_t)capacity * sizeof(HopTarget);
  if ((size_t)n > (SIZE_MAX - indices) / sizeof(int)) return 0;
  indices += (size_t)n * sizeof(int);
  const size_t limit = (SIZE_MAX - indices) / sizeof(double) / projections;
  if ((size_t)sites2 > limit / sites2) return 0;
  size_t entries = (size_t)sites2 * sites2;
  if ((size_t)n > (limit - entries) / n) return 0;
  entries += (size_t)n * n;
  if ((size_t)n > limit - entries) return 0;
  entries += n;
  const size_t width = n > capacity ? n : capacity;
  if (width > limit - entries) return 0;
  return indices + (entries + width) * projections * sizeof(double);
}

static inline int hopIndicesValid(int n, int sites2, const int *occupied,
                                  const HopTarget *targets, int count, int update) {
  if (!occupied || !targets || count <= 0 || (update && (update != 1 || count != 1)))
    return 0;
  for (int j = 0; j < n; ++j)
    if (occupied[j] < 0 || occupied[j] >= sites2) return 0;
  for (int k = 0; k < count; ++k)
    if (targets[k].row < 0 || targets[k].row >= n ||
        targets[k].dest < 0 || targets[k].dest >= sites2) return 0;
  return !update || occupied[targets[0].row] == targets[0].dest;
}

/* Both layouts keep the same electron order. The line begins at
 * the first contracted component, even for a transposed tile. */
#ifdef __CUDACC__
__host__ __device__
#endif
static inline double orderedHopDot(const double *line, size_t stride, const double *v,
                                   const int *occupied, HopTarget hop,
                                   int first, int end, int oppositeOnly) {
  double sum = 0.0;
#ifdef __CUDA_ARCH__
  cudaBurst(first, end, 1, [&](int j) {
    const double a = line[(j - first) * stride];
    const int orbital = !oppositeOnly && j == hop.row ? hop.dest : occupied[j];
    return v ? __dmul_rn(a, v[orbital]) : a;
  }, [&](int, double term) { sum = __dsub_rn(sum, term); });
#else
  for (int j = first; j < end; ++j) {
    const double a = line[(j - first) * stride];
    const int orbital = !oppositeOnly && j == hop.row ? hop.dest : occupied[j];
    /* Keep multiplication and subtraction separate even with contraction enabled. */
    const volatile double term = v ? a * v[orbital] : a;
    sum -= term;
  }
#endif
  return sum;
}

/* Keep the inverse orientation explicit. A stored inverse need not be
 * exactly antisymmetric after a sequence of floating-point updates. */
#ifdef __CUDACC__
__host__ __device__
#endif
static inline double hopContraction(int n, int sites2, int projections,
                                const double *slater, const double *inverse,
                                const int *occupied, const HopTarget *targets,
                                size_t index, int update, int oppositeOnly) {
  const size_t q = update ? index / n : index % projections;
  const HopTarget hop = targets[update ? 0 : index / projections];
  const double *v = slater + (q * sites2 + hop.dest) * sites2;
  const double *line = inverse + q * n * n +
                       (update ? index % n : (size_t)hop.row * n);
  const size_t stride = update ? n : 1;
  /* For unrotated fixed-spin chains the entire same-spin Slater
   * block is zero. All other callers retain the full contraction. */
  const int first = oppositeOnly && hop.row < n/2 ? n/2 : 0;
  const int end = first + (oppositeOnly ? n/2 : n);
  return orderedHopDot(line + first * stride, stride, v, occupied, hop, first, end, oppositeOnly);
}

#ifdef __CUDACC__
__host__ __device__
#endif
static inline double hopProduct(int n, int sites2, int projections,
                                const double *slater, const double *inverse,
                                const int *occupied, const HopTarget *targets,
                                size_t index, int update) {
  return hopContraction(n, sites2, projections, slater, inverse, occupied, targets,
                        index, update, 0);
}

/* Host reference for the same ordered products, before Pfaffian weighting. */
static inline void hostHopProducts(int n, int sites2, int projections,
                                   const double *slater, const double *inverse,
                                   const int *occupied, const HopTarget *targets,
                                   int count, int update, double *output) {
  if (!slater || !inverse || !output || !hopStorageBytes(n, sites2, projections, count) ||
      !hopIndicesValid(n, sites2, occupied, targets, count, update)) return;
  const size_t length = (size_t)projections * (update ? n : count);
  for (size_t i = 0; i < length; ++i)
    output[i] = hopProduct(n, sites2, projections, slater, inverse,
                           occupied, targets, i, update);
}

#endif
