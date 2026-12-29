/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CUDA_WORKSPACE_H
#define MVMC_CUDA_WORKSPACE_H

#include <cuda_runtime_api.h>
#include <cublas_v2.h>

/* Own one handle and one contiguous double buffer per solver workspace. */
typedef struct {
  cublasHandle_t handle;
  double *data;
} CudaWorkspace;

static inline int cudaWorkspaceRelease(CudaWorkspace *w) {
  int ok = 1;
  if (w->handle && cublasDestroy(w->handle) != CUBLAS_STATUS_SUCCESS) ok = 0;
  if (w->data && cudaFree(w->data) != cudaSuccess) ok = 0;
  *w = (CudaWorkspace){0};
  return ok;
}

static inline int cudaWorkspaceInit(CudaWorkspace *w, size_t bytes) {
  if (cublasCreate(&w->handle) != CUBLAS_STATUS_SUCCESS) return 0;
  if (cudaMalloc((void **)&w->data, bytes) == cudaSuccess) return 1;
  cudaWorkspaceRelease(w);
  return 0;
}

#endif
