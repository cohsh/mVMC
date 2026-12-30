/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The scalar host worker and a cooperative device block use the same
 * pivot and skew-update code. Include before the chain kernels. */
#ifdef __CUDACC__
#define CHAIN_FN __device__
#define CHAIN_LANE ((int)threadIdx.x)
#define CHAIN_WIDTH ((int)blockDim.x)
#define CHAIN_SYNC() __syncthreads()
#define CHAIN_ALL(x) __syncthreads_and(x)
#define CHAIN_CORRECT CorrectSingleRow
#else
#define CHAIN_FN
#define CHAIN_LANE 0
#define CHAIN_WIDTH 1
#define CHAIN_SYNC() ((void)0)
#define CHAIN_ALL(x) (x)
#define CHAIN_CORRECT CorrectSingleRow_real
#endif
