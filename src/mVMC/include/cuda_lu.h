/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CUDA_LU_H
#define MVMC_CUDA_LU_H

/* Column-major matrices, packed consecutively. No CUDA types in callers. */
typedef struct {
  double *factor, *inverse;
  int *pivot, *info;
  struct CudaLUBuffers *device;
} CudaLU;

/* A null handle or a failed call invalidates the entire batch.
 * Destroy the workspace after failure. Only matrices with info == 0
 * in a successful batch have valid results and LAPACK pivots. */
CudaLU *cudaLUCreate(int n, int capacity);
void cudaLUDestroy(CudaLU *lu);
int cudaLUSolve(CudaLU *lu, int count);

#endif
