/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cuda_runtime.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "include/cuda_hops.h"

#define PF_VALUE double
#define PF_PATH(name) name
#include "include/single_row_correction.h"
#undef PF_PATH
#undef PF_VALUE

struct CudaHops {
  int n, sites2, projections, capacity, resident;
  size_t bytes, inverseBytes, indexBytes;
  double *slater, *inverse, *output, *scaled;
  HopTarget *targets;
  int *occupied;
  unsigned char *upload;
};

size_t cudaHopsBytes(const CudaHops *hops) {
  return hops ? hops->bytes : 0;
}

void cudaHopsInvalidate(CudaHops *hops) {
  if (hops) hops->resident = 0;
}

void cudaHopsDestroy(CudaHops *hops) {
  if (!hops) return;
  if (hops->slater && cudaFree(hops->slater) != cudaSuccess)
    fprintf(stderr, "Warning: failed to release CUDA hop workspace.\n");
  if (hops->upload && cudaFreeHost(hops->upload) != cudaSuccess)
    fprintf(stderr, "Warning: failed to release CUDA hop staging buffer.\n");
  free(hops);
}

CudaHops *cudaHopsCreate(int n, int sites2, int projections, int capacity,
                         const double *slater) {
  const size_t bytes = hopStorageBytes(n, sites2, projections, capacity);
  if (!slater || !bytes) return NULL;
  CudaHops *h = (CudaHops *)calloc(1, sizeof(*h));
  if (!h) return NULL;
  const size_t entries = (size_t)projections * sites2 * sites2;
  h->inverseBytes = (size_t)projections * n * n * sizeof(double);
  h->indexBytes = (size_t)n * sizeof(int);
  const size_t packed = h->inverseBytes + h->indexBytes + capacity * sizeof(HopTarget);
  if (cudaMalloc((void **)&h->slater, bytes) != cudaSuccess ||
      cudaMallocHost((void **)&h->upload, packed) != cudaSuccess ||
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
  h->output = h->slater + entries;
  h->scaled = h->output + (size_t)projections * (n > capacity ? n : capacity);
  h->inverse = h->scaled + (size_t)projections * n;
  h->occupied = (int *)(h->inverse + (size_t)projections * n * n);
  h->targets = (HopTarget *)(h->occupied + n);
  return h;
}

/* An independent measured state always has its own inverse. */
static __global__ void transferProducts(CudaHops h, size_t length) {
  const size_t step = (size_t)gridDim.x * blockDim.x;
  for (size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x; i < length; i += step)
    h.output[i] = hopProduct(h.n, h.sites2, h.projections, h.slater, h.inverse,
                             h.occupied, h.targets, i, 0);
}

enum { hopThreads = 256 };

/* A block owns an entire projection. All columns must have read the old
 * inverse before the correction starts. The host decides whether the
 * resulting device state can be used again. */
static __global__ void acceptedHop(CudaHops h, HopTarget target) {
  const size_t n = h.n;
  /* Reuse the vectors across all rows of the correction. The global
   * workspace handles vectors larger than the shared tile. */
  __shared__ double vectors[2 * hopThreads];
  for (size_t q = blockIdx.x; q < (size_t)h.projections; q += gridDim.x) {
    double *product = n <= hopThreads ? vectors : h.output + q*n;
    double *scaled = n <= hopThreads ? vectors + hopThreads : h.scaled + q*n;
    for (size_t j = threadIdx.x; j < n; j += blockDim.x) {
      const double value = hopProduct(h.n, h.sites2, h.projections, h.slater, h.inverse,
                                      h.occupied, &target, q*n+j, 1);
      h.output[q*n+j] = value;
      if (n <= hopThreads) product[j] = value;
    }
    __syncthreads();
    if (product[target.row] != 0.0)
      CorrectSingleRow(n, target.row, h.inverse + q*n*n, product, scaled, n%2 == 0);
    __syncthreads();
  }
  /* All blocks substitute target.dest without reading this slot. */
  if (!blockIdx.x && !threadIdx.x) h.occupied[target.row] = target.dest;
}

int cudaHopsRun(CudaHops *h, const double *inverse, const int *occupied,
                const HopTarget *targets, int count, int update, double *output, HopTraffic *traffic) {
  if (!h) return 0;
  const int reuse = h->resident && update;
  cudaHopsInvalidate(h);
  if (!inverse || !output || !traffic || count > h->capacity ||
      !hopIndicesValid(h->n, h->sites2, occupied, targets, count, update)) return 0;
  if (!reuse) {
    /* One contiguous asynchronous upload. The blocking product read
     * below also protects the lifetime of this pinned staging buffer. */
    const size_t size = h->inverseBytes + h->indexBytes;
    const size_t extra = update ? 0 : count * sizeof(HopTarget);
    memcpy(h->upload, inverse, h->inverseBytes);
    memcpy(h->upload + h->inverseBytes, occupied, h->indexBytes);
    if (extra) memcpy(h->upload + size, targets, extra);
    if (cudaMemcpyAsync(h->inverse, h->upload, size + extra, cudaMemcpyHostToDevice) != cudaSuccess)
      return 0;
    ++traffic->inverse_uploads;
    traffic->inverse_bytes += h->inverseBytes;
    ++traffic->h2d_calls;
    traffic->h2d_bytes += size + extra;
  }
  const size_t length = (size_t)h->projections * (update ? h->n : count);
  const unsigned threads = update ? hopThreads : 128;
  const size_t needed = update ? (size_t)h->projections : 1 + (length - 1) / threads;
  const unsigned blocks = needed > 65535 ? 65535 : (unsigned)needed;
  if (update) acceptedHop<<<blocks, threads>>>(*h, *targets);
  else transferProducts<<<blocks, threads>>>(*h, length);
  if (cudaGetLastError() != cudaSuccess ||
      cudaMemcpy(output, h->output, length * sizeof(double), cudaMemcpyDeviceToHost) != cudaSuccess) {
    /* A launch failure can leave the asynchronous upload outstanding. */
    (void)cudaStreamSynchronize(0);
    return 0;
  }
  ++traffic->blocking_copies;
  ++traffic->d2h_calls;
  traffic->d2h_bytes += length * sizeof(double);
  if (reuse) ++traffic->reuses;
  h->resident = update;
  return 1;
}
