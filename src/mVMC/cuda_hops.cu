/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cuda_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "include/cuda_hops.h"

struct CudaHops {
  int n, sites2, projections, capacity;
  size_t bytes;
  double *slater, *inverse, *output;
  HopTarget *targets;
  int *occupied;
};

size_t cudaHopsBytes(const CudaHops *hops) {
  return hops ? hops->bytes : 0;
}

void cudaHopsDestroy(CudaHops *hops) {
  if (!hops) return;
  if (hops->slater && cudaFree(hops->slater) != cudaSuccess)
    fprintf(stderr, "Warning: failed to release CUDA hop workspace.\n");
  free(hops);
}

CudaHops *cudaHopsCreate(int n, int sites2, int projections, int capacity,
                         const double *slater) {
  const size_t bytes = hopStorageBytes(n, sites2, projections, capacity);
  if (!slater || !bytes) return NULL;
  CudaHops *h = (CudaHops *)calloc(1, sizeof(*h));
  if (!h) return NULL;
  const size_t entries = (size_t)projections * sites2 * sites2;
  if (cudaMalloc((void **)&h->slater, bytes) != cudaSuccess ||
      cudaMemcpy(h->slater, slater, entries * sizeof(double),
                 cudaMemcpyHostToDevice) != cudaSuccess) {
    cudaHopsDestroy(h);
    return NULL;
  }
  h->n = n;
  h->sites2 = sites2;
  h->projections = projections;
  h->capacity = capacity;
  h->bytes = bytes;
  h->inverse = h->slater + entries;
  h->output = h->inverse + (size_t)projections * n * n;
  h->targets = (HopTarget *)(h->output + (size_t)projections * (n > capacity ? n : capacity));
  h->occupied = (int *)(h->targets + capacity);
  return h;
}

/* One thread owns each dot product. In the update case adjacent threads
 * read adjacent columns of each inverse row in the same iteration. */
template<bool update>
static __global__ void hopProducts(CudaHops h, size_t length) {
  const size_t step = (size_t)gridDim.x * blockDim.x;
  for (size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x; i < length; i += step)
    h.output[i] = hopProduct(h.n, h.sites2, h.projections, h.slater, h.inverse,
                             h.occupied, h.targets, i, update);
}

int cudaHopsRun(CudaHops *h, const double *inverse, const int *occupied,
                const HopTarget *targets, int count, int update, double *output) {
  if (!h || !inverse || !output || count > h->capacity ||
      !hopIndicesValid(h->n, h->sites2, occupied, targets, count, update)) return 0;
  const size_t entries = (size_t)h->projections * h->n * h->n;
  if (cudaMemcpy(h->inverse, inverse, entries * sizeof(double), cudaMemcpyHostToDevice) != cudaSuccess ||
      cudaMemcpy(h->occupied, occupied, h->n * sizeof(int), cudaMemcpyHostToDevice) != cudaSuccess ||
      cudaMemcpy(h->targets, targets, count * sizeof(HopTarget), cudaMemcpyHostToDevice) != cudaSuccess)
    return 0;
  const size_t length = (size_t)h->projections * (update ? h->n : count);
  const unsigned threads = 128;
  const size_t needed = 1 + (length - 1) / threads;
  const unsigned blocks = needed > 65535 ? 65535 : (unsigned)needed;
  if (update) hopProducts<true><<<blocks, threads>>>(*h, length);
  else hopProducts<false><<<blocks, threads>>>(*h, length);
  return cudaGetLastError() == cudaSuccess &&
         cudaMemcpy(output, h->output, length * sizeof(double), cudaMemcpyDeviceToHost) == cudaSuccess;
}
