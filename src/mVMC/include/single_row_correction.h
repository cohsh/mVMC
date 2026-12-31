/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2016 The University of Tokyo, All rights reserved.
 * Based on the mVMC-mini update kernels by Satoshi Morita.
 *
 * Instantiate for each host scalar type and for a CUDA block owning one
 * real projection. The product is complete before entry. Keep both sides
 * of the inverse, including any roundoff from earlier accepted updates. */
#ifdef __CUDACC__
#include "cuda_burst.h"
#define ROW_DEVICE __device__
#define ROW_MULTIPLY __dmul_rn
#define ROW_FINITE isfinite
#define ROW_BARRIER() __syncthreads()
#else
#define ROW_DEVICE
#define ROW_MULTIPLY(a,b) ((a)*(b))
#define ROW_FINITE finite_complex
#define ROW_BARRIER() ((void)0)
#endif

static ROW_DEVICE inline int PF_PATH(CorrectSingleRow)(
    size_t n, size_t row, PF_VALUE *inverse, const PF_VALUE *product,
    PF_VALUE *scaled, int paired, int requirePaired) {
#ifdef __CUDACC__
  const size_t lane = threadIdx.x, stride = blockDim.x;
#else
  const size_t lane = 0, stride = 1;
#endif
  PF_VALUE *pivot = inverse + row*n;
  const PF_VALUE reciprocal = 1.0 / -product[row];
  for (size_t i = lane; i < n; i += stride)
    scaled[i] = ROW_MULTIPLY(pivot[i], reciprocal);
  ROW_BARRIER();

  /* Only disjoint finite vectors reduce the correction to one outer
   * product and its negative transpose. A prepared product already
   * includes every occupied orbital. */
  const size_t half = n/2, same = row < half ? 0 : half, opposite = half - same;
  for (size_t k = lane; paired && k < half; k += stride)
    paired = product[opposite+k] == 0.0 && scaled[same+k] == 0.0 &&
             ROW_FINITE(product[same+k]) && ROW_FINITE(scaled[opposite+k]);
#ifdef __CUDACC__
  paired = __syncthreads_and(paired);
#endif
  /* A caller that omitted the zero block must rebuild if this check
   * fails. The general product remains available to other callers. */
  if (requirePaired && !paired) return 0;
#ifdef __CUDACC__
  if (paired) {
    /* Write the reverse block by rows too. The two orientations
     * retain their own old values and the same operand order. */
    PF_VALUE *forward = inverse + same*n + opposite, *reverse = inverse + opposite*n + same;
    cudaBlock(half, 0, half, [&](size_t j, size_t i) {
      return CudaPair{forward[i*n+j] + ROW_MULTIPLY(product[same+i], scaled[opposite+j]),
                      reverse[i*n+j] - ROW_MULTIPLY(product[same+j], scaled[opposite+i])};
    }, [&](size_t j, size_t i, const CudaPair &value) {
      forward[i*n+j] = value.first;
      reverse[i*n+j] = value.second;
    });
  } else {
    cudaBlock(n, 0, n, [&](size_t j, size_t i) {
      return inverse[i*n+j] + (ROW_MULTIPLY(product[i], scaled[j]) - ROW_MULTIPLY(product[j], scaled[i]));
    }, [&](size_t j, size_t i, PF_VALUE value) { inverse[i*n+j] = value; });
  }
#else
  if (paired) {
    for (size_t i = same; i < same + half; ++i) {
      PF_VALUE *line = inverse + i*n;
#pragma omp simd
      for (size_t j = opposite; j < opposite + half; ++j) {
        const PF_VALUE delta = ROW_MULTIPLY(product[i], scaled[j]);
        line[j] += delta;
        inverse[j*n+i] -= delta;
      }
    }
  } else {
    for (size_t i = 0; i < n; ++i) {
      PF_VALUE *line = inverse + i*n;
      const PF_VALUE a = product[i], b = scaled[i];
#pragma omp simd
      for (size_t j = 0; j < n; ++j)
        line[j] += ROW_MULTIPLY(a, scaled[j]) - ROW_MULTIPLY(product[j], b);
    }
  }
#endif
  ROW_BARRIER();
  /* The same lane owns both operations on the diagonal. */
  for (size_t i = lane; i < n; i += stride) inverse[i*n+row] -= scaled[i];
  for (size_t j = lane; j < n; j += stride) pivot[j] += scaled[j];
  return 1;
}

#undef ROW_BARRIER
#undef ROW_FINITE
#undef ROW_MULTIPLY
#undef ROW_DEVICE
