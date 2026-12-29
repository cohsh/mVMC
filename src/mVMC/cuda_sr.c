/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdint.h>
#include <stdlib.h>
#include "cuda_workspace.h"
#include "include/cuda_sr.h"

typedef struct CudaSRStorage {
  CudaWorkspace workspace;
  int n, samples, parts;
  double *x, *y, *z;
} CudaSRStorage;

void cudaSRDestroy(CudaSR *sr) {
  if (sr->device) {
    cudaWorkspaceRelease(&sr->device->workspace);
    free(sr->device);
    sr->device = NULL;
  }
}

int cudaSRCreate(CudaSR *sr, int n, int samples, int parts, const double *columns) {
  if (n <= 0 || samples <= 0 || (parts != 1 && parts != 2) || !columns || sr->device)
    return 0;
  const size_t limit = SIZE_MAX / sizeof(double);
  if ((size_t)samples > limit || (size_t)n > (limit - samples) / 2) return 0;
  const size_t vectors = 2 * (size_t)n + samples;
  if ((size_t)n > (limit - vectors) / samples / parts) return 0;
  const size_t entries = (size_t)n * samples * parts;
  const size_t bytes = (entries + vectors) * sizeof(double);
  CudaSRStorage *d = calloc(1, sizeof(*d));
  if (!d) return 0;
  *sr = (CudaSR){.device = d};
  if (!cudaWorkspaceInit(&d->workspace, bytes) ||
      cudaMemcpy(d->workspace.data, columns, entries * sizeof(double),
                 cudaMemcpyHostToDevice) != cudaSuccess) {
    cudaSRDestroy(sr);
    return 0;
  }
  sr->matrix_bytes = entries * sizeof(double);
  sr->workspace_bytes = bytes;
  d->n = n;
  d->samples = samples;
  d->parts = parts;
  d->x = d->workspace.data + entries;
  d->z = d->x + n;
  d->y = d->z + n;
  return 1;
}

int cudaSRComponent(CudaSR *sr, int part, const double *x, double *z) {
  CudaSRStorage *d = sr->device;
  if (!d || sr->failed || part < 0 || part >= d->parts) return 0;
  const int n = d->n, m = d->samples;
  const size_t bytes = (size_t)n * sizeof(double);
  const double *a = d->workspace.data + (size_t)part * n * m;
  const double one = 1, zero = 0;
  cublasHandle_t handle = d->workspace.handle;
  if ((!part && cudaMemcpy(d->x, x, bytes, cudaMemcpyHostToDevice) != cudaSuccess) ||
      cublasDgemv(handle, CUBLAS_OP_T, n, m, &one, a, n, d->x, 1, &zero, d->y, 1)
          != CUBLAS_STATUS_SUCCESS ||
      cublasDgemv(handle, CUBLAS_OP_N, n, m, &one, a, n, d->y, 1, part ? &one : &zero,
                  d->z, 1) != CUBLAS_STATUS_SUCCESS) {
    sr->failed = 1;
    return 0;
  }
  if (part + 1 == d->parts) {
    if (cudaMemcpy(z, d->z, bytes, cudaMemcpyDeviceToHost) != cudaSuccess) {
      sr->failed = 1;
      return 0;
    }
    ++sr->products;
  }
  return 1;
}
