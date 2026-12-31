/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The scalar host worker and a cooperative device block run the same
 * code. Include before the chain kernels. */
#ifdef __CUDACC__
#include "cuda_burst.h"
#define CHAIN_FN __device__
#define CHAIN_LANE ((int)threadIdx.x)
#define CHAIN_WIDTH ((int)blockDim.x)
#define CHAIN_SYNC() __syncthreads()
#define CHAIN_ALL(x) __syncthreads_and(x)
#define CHAIN_COUNT(x) __syncthreads_count(x)
#define CHAIN_SHARED __shared__
#else
#define CHAIN_FN
#define CHAIN_LANE 0
#define CHAIN_WIDTH 1
#define CHAIN_SYNC() ((void)0)
#define CHAIN_ALL(x) (x)
#define CHAIN_COUNT(x) ((x) != 0)
#define CHAIN_SHARED
#endif

/* Delayed products. Both backends round a product and its sum together if
 * the host has an instruction for it, and separately otherwise. */
static CHAIN_FN inline double chainFused(double a, double b, double sum) {
#ifdef MVMC_CHAIN_FUSED
  return fma(a, b, sum);
#else
  return sum + a * b;
#endif
}

/* Use the value read at each index in ascending order. A device lane
 * reads ahead by a group of indices, so the read must not depend on the
 * use of an earlier index. A relayed read first locates its data. */
#ifdef __CUDACC__
#define CHAIN_ORDERED(type, value, i, first, end, step, read, use) \
  cudaBurst(first, end, step, [&](int i) { return read; }, [&](int i, const type &value) { use; })
#define CHAIN_RELAYED(place, at, type, value, i, first, end, step, locate, read, use) \
  cudaRelay(first, end, step, [&](int i) { return locate; }, \
            [&](int i, const place &at) { return read; }, \
            [&](int i, const place &at, const type &value) { use; })
#else
#define CHAIN_ORDERED(type, value, i, first, end, step, read, use) \
  for (int i = first; i < end; i += step) { const type value = read; use; }
#define CHAIN_RELAYED(place, at, type, value, i, first, end, step, locate, read, use) \
  for (int i = first; i < end; i += step) { \
    const place at = locate; \
    const type value = read; \
    use; \
  }
#endif
