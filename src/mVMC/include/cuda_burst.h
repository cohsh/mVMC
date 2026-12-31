/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A read of device memory takes hundreds of cycles. A lane that uses each
 * value before it issues the next read spends most of its time waiting.
 * Evaluate a group of independent terms first and then use them one at a
 * time in the original order, so that no rounding of an ordered sum
 * changes. No term may depend on the use of another term of its group. */
#ifndef MVMC_CUDA_BURST_H
#define MVMC_CUDA_BURST_H
#ifdef __CUDACC__
enum { CudaBurst = 8 };

template <class Read, class Use>
static __device__ __forceinline__ void cudaBurst(int first, int end, int step, Read read, Use use) {
  for (int i = first; i < end; i += CudaBurst*step) {
    decltype(read(i)) value[CudaBurst];
#pragma unroll
    for (int g = 0; g < CudaBurst; ++g)
      if (i + g*step < end) value[g] = read(i + g*step);
#pragma unroll
    for (int g = 0; g < CudaBurst; ++g)
      if (i + g*step < end) use(i + g*step, value[g]);
  }
}

/* Visit every entry of a block once. Neighboring lanes hold neighboring
 * indices along the contiguous direction, and each lane reads ahead
 * across it. Lanes beyond the last complete set stay idle. */
template <class Read, class Use>
static __device__ __forceinline__ void cudaBlock(int contiguous, int first, int end,
                                                 Read read, Use use) {
  const int lanes = blockDim.x, span = contiguous < lanes ? contiguous : lanes;
  const int team = threadIdx.x / span, teams = lanes / span;
  if (team >= teams) return;
  for (int i = threadIdx.x % span; i < contiguous; i += span)
    cudaBurst(first + team, end, teams, [&](int j) { return read(i, j); },
              [&](int j, const decltype(read(i, first)) &value) { use(i, j, value); });
}

/* The two orientations of one updated entry. */
struct CudaPair { double first, second; };
#endif
#endif
