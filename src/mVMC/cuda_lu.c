/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdint.h>
#include <stdlib.h>
#include <cuda_runtime_api.h>
#include <cublas_v2.h>
#include "include/cuda_lu.h"

typedef struct CudaLUBuffers {
  int n, capacity;
  size_t bytes, indicesBytes;
  cublasHandle_t handle;
  double *data, **matrices;
  int *indices;
} CudaLUBuffers;

void cudaLUDestroy(CudaLU *lu) {
  if (!lu) return;
  CudaLUBuffers *d = lu->device;
  if (d) {
    if (d->handle) cublasDestroy(d->handle);
    if (d->indices) cudaFree(d->indices);
    if (d->matrices) cudaFree(d->matrices);
    if (d->data) cudaFree(d->data);
    free(d);
  }
  free(lu->factor);
  free(lu->pivot);
  free(lu);
}

CudaLU *cudaLUCreate(int n, int capacity) {
  if (n <= 0 || capacity <= 0 ||
      (size_t)capacity > SIZE_MAX / (2 * sizeof(double)) / n / n) return NULL;
  const size_t stride = (size_t)n * n;
  const size_t matrices = 2 * (size_t)capacity;
  const size_t bytes = matrices * stride * sizeof(double);
  const size_t indices = (size_t)capacity * (n + (size_t)2) * sizeof(int);
  CudaLU *lu = calloc(1, sizeof(*lu));
  if (!lu) return NULL;
  CudaLUBuffers *d = lu->device = calloc(1, sizeof(*d));
  lu->factor = malloc(bytes);
  lu->pivot = malloc(indices);
  if (!d || !lu->factor || !lu->pivot) {
    cudaLUDestroy(lu);
    return NULL;
  }
  d->n = n;
  d->capacity = capacity;
  d->bytes = bytes;
  d->indicesBytes = indices;
  lu->inverse = lu->factor + stride * capacity;
  lu->info = lu->pivot + (size_t)n * capacity;
  return lu;
}

/* Defer all CUDA calls until the first nonempty batch. A projected
 * calculation can have no eligible configurations in any bin. */
static int prepareDevice(CudaLUBuffers *d) {
  const size_t stride = (size_t)d->n * d->n;
  const size_t matrices = 2 * (size_t)d->capacity;
  double **table = malloc(matrices * sizeof(*table));
  if (!table || cublasCreate(&d->handle) != CUBLAS_STATUS_SUCCESS ||
      cudaMalloc((void **)&d->data, d->bytes) != cudaSuccess ||
      cudaMalloc((void **)&d->indices, d->indicesBytes) != cudaSuccess ||
      cudaMalloc((void **)&d->matrices, matrices * sizeof(*table)) != cudaSuccess) {
    free(table);
    return 0;
  }
  for (size_t i = 0; i < matrices; ++i) table[i] = d->data + i * stride;
  const int ok = cudaMemcpy(d->matrices, table, matrices * sizeof(*table),
                            cudaMemcpyHostToDevice) == cudaSuccess;
  free(table);
  return ok;
}

int cudaLUSolve(CudaLU *lu, int count) {
  if (!lu || count < 1 || count > lu->device->capacity) return 0;
  CudaLUBuffers *d = lu->device;
  if (!d->handle && !prepareDevice(d)) return 0;
  const int n = d->n;
  const size_t entries = (size_t)count * n;
  const size_t bytes = entries * n * sizeof(double);
  int *factorInfo = d->indices + entries, *inverseInfo = factorInfo + count;
  if (cudaMemcpy(d->data, lu->factor, bytes, cudaMemcpyHostToDevice) != cudaSuccess ||
      cublasDgetrfBatched(d->handle, n, d->matrices, n, d->indices, factorInfo, count)
          != CUBLAS_STATUS_SUCCESS ||
      cublasDgetriBatched(d->handle, n, (const double **)d->matrices, n, d->indices,
                          d->matrices + d->capacity, n, inverseInfo, count)
          != CUBLAS_STATUS_SUCCESS ||
      cudaMemcpy(lu->factor, d->data, bytes, cudaMemcpyDeviceToHost) != cudaSuccess ||
      cudaMemcpy(lu->inverse, d->data + (size_t)d->capacity * n * n,
                 bytes, cudaMemcpyDeviceToHost) != cudaSuccess ||
      cudaMemcpy(lu->pivot, d->indices, entries * sizeof(int), cudaMemcpyDeviceToHost)
          != cudaSuccess ||
      cudaMemcpy(lu->info, factorInfo, 2 * (size_t)count * sizeof(int),
                 cudaMemcpyDeviceToHost) != cudaSuccess) return 0;

  for (int k = 0; k < count; ++k) {
    if (!lu->info[k]) lu->info[k] = lu->info[count + k];
    if (lu->info[k]) continue;
    /* Only the final row can pivot at the last step. Use it to identify
     * the index base before computing a determinant sign on the host. */
    int *pivot = lu->pivot + (size_t)k * n;
    const int base = pivot[n - 1] == n;
    for (int i = 0; i < n; ++i) {
      if (pivot[i] < i + base || pivot[i] > n - 1 + base) {
        lu->info[k] = -1;
        break;
      }
      pivot[i] += 1 - base;
    }
  }
  return 1;
}
