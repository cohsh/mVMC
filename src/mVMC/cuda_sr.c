/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdint.h>
#include <stdlib.h>
#include "cuda_workspace.h"
#include "include/cuda_sr.h"
#ifdef MVMC_CUDA_ORDERED
#include "include/sr_ordered.h"
#endif

typedef struct CudaSRStorage {
  CudaWorkspace workspace;
  int n, samples, parts;
  double *x, *y, *z;
} CudaSRStorage;

void cudaSRDestroy(CudaSR *sr) {
  if (sr->device) {
    if (!cudaWorkspaceRelease(&sr->device->workspace)) sr->failed = 1;
    free(sr->device);
    sr->device = NULL;
  }
}

/* Store the columns and the product-specific scratch in one allocation. */
static size_t uploadColumns(CudaWorkspace *w, const double *columns, size_t entries, size_t extra) {
  const size_t limit = SIZE_MAX / sizeof(double);
  if (extra > limit || entries > limit - extra) return 0;
  const size_t bytes = (entries + extra) * sizeof(double);
  if (!cudaWorkspaceInit(w, bytes)) return 0;
  if (cudaMemcpy(w->data, columns, entries * sizeof(double), cudaMemcpyHostToDevice)
      == cudaSuccess) return bytes;
  cudaWorkspaceRelease(w);
  return 0;
}

int cudaSRGram(int n, int m, const double *b, double *gram, size_t *workspace_bytes) {
  if (!workspace_bytes) return 0;
  *workspace_bytes = 0;
  if (n <= 0 || m <= 0 || !b || !gram || b == gram ||
      (size_t)n > SIZE_MAX / m || (size_t)m > SIZE_MAX / m) return 0;
  const size_t entries = (size_t)n * m, square = (size_t)m * m;
  CudaWorkspace w = {0};
  const size_t total = uploadColumns(&w, b, entries, square);
  if (!total) return 0;
  double *g = w.data + entries;
  const double one = 1.0, zero = 0.0;
  const size_t bytes = square * sizeof(double);
  /* SYRK leaves the lower triangle untouched. Initialize it for a single
   * synchronous return transfer without exposing stale device memory. */
  const int ok = cudaMemset(g, 0, bytes) == cudaSuccess &&
                 cublasDsyrk(w.handle, CUBLAS_FILL_MODE_UPPER, CUBLAS_OP_T,
                             m, n, &one, w.data, n, &zero, g, m) == CUBLAS_STATUS_SUCCESS &&
                 cudaMemcpy(gram, g, bytes, cudaMemcpyDeviceToHost) == cudaSuccess;
  if (!cudaWorkspaceRelease(&w) || !ok) return 0;
  *workspace_bytes = total;
  return 1;
}

int cudaSRCreate(CudaSR *sr, int n, int samples, int parts, const double *columns) {
  if (n <= 0 || samples <= 0 || (parts != 1 && parts != 2) || !columns || sr->device)
    return 0;
  const size_t limit = SIZE_MAX / sizeof(double);
  if ((size_t)samples > limit || (size_t)n > (limit - samples) / 2) return 0;
  const size_t vectors = 2 * (size_t)n + samples;
  if ((size_t)n > SIZE_MAX / samples / parts) return 0;
  const size_t entries = (size_t)n * samples * parts;
  CudaSRStorage *d = calloc(1, sizeof(*d));
  if (!d) return 0;
  const size_t bytes = uploadColumns(&d->workspace, columns, entries, vectors);
  if (!bytes) {
    free(d);
    return 0;
  }
  *sr = (CudaSR){.device = d};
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

static int applyProduct(CudaSR *sr, const double *a, int part) {
  CudaSRStorage *d = sr->device;
  const int n = d->n, m = d->samples;
  if (sr->ordered) {
#ifdef MVMC_CUDA_ORDERED
    return cudaSROrderedProduct(n, m, a, d->x, d->y, d->z, part);
#else
    return 0;
#endif
  }
  const double one = 1, zero = 0;
  cublasHandle_t handle = d->workspace.handle;
  return cublasDgemv(handle, CUBLAS_OP_T, n, m, &one, a, n, d->x, 1, &zero, d->y, 1)
             == CUBLAS_STATUS_SUCCESS &&
         cublasDgemv(handle, CUBLAS_OP_N, n, m, &one, a, n, d->y, 1, part ? &one : &zero,
                     d->z, 1) == CUBLAS_STATUS_SUCCESS;
}

int cudaSRComponent(CudaSR *sr, int part, const double *x, double *z) {
  CudaSRStorage *d = sr->device;
  if (!d || sr->failed || part < 0 || part >= d->parts) return 0;
  const int n = d->n, m = d->samples;
  const size_t bytes = (size_t)n * sizeof(double);
  const double *a = d->workspace.data + (size_t)part * n * m;
  if ((!part && cudaMemcpy(d->x, x, bytes, cudaMemcpyHostToDevice) != cudaSuccess) ||
      !applyProduct(sr, a, part)) {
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
