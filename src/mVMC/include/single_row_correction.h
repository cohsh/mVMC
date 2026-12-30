/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2016 The University of Tokyo, All rights reserved.
 * Based on the mVMC-mini update kernels by Satoshi Morita.
 *
 * Instantiate for each host scalar type and for a CUDA block owning one
 * real projection. The product is complete before entry. Keep both sides
 * of the inverse, including any roundoff from earlier accepted updates. */
#ifdef __CUDACC__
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
  /* Assign a warp to each row, including the shorter paired block. */
  const size_t first = lane / warpSize, rows = stride / warpSize;
  const size_t column = lane % warpSize, columns = warpSize;
#else
  const size_t lane = 0, stride = 1;
  const size_t first = 0, rows = 1, column = 0, columns = 1;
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
  if (paired) {
    for (size_t i = same + first; i < same + half; i += rows) {
      PF_VALUE *line = inverse + i*n;
#pragma omp simd
      for (size_t j = opposite + column; j < opposite + half; j += columns) {
        const PF_VALUE delta = ROW_MULTIPLY(product[i], scaled[j]);
        line[j] += delta;
#ifdef __CUDACC__
        /* Write the reverse block by rows too. The two orientations
         * retain their own old values and the same operand order. */
        const size_t r = opposite + (i - same), c = same + (j - opposite);
        inverse[r*n+c] -= ROW_MULTIPLY(product[c], scaled[r]);
#else
        inverse[j*n+i] -= delta;
#endif
      }
    }
  } else {
    for (size_t i = first; i < n; i += rows) {
      PF_VALUE *line = inverse + i*n;
      const PF_VALUE a = product[i], b = scaled[i];
#pragma omp simd
      for (size_t j = column; j < n; j += columns)
        line[j] += ROW_MULTIPLY(a, scaled[j]) - ROW_MULTIPLY(product[j], b);
    }
  }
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
