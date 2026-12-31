/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cuda_runtime.h>
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "include/cuda_hops.h"

#define PF_VALUE double
#define PF_PATH(name) name
#include "include/single_row_correction.h"
#undef PF_PATH
#undef PF_VALUE
#include "include/chain_step.h"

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
static_assert(hopThreads >= ChainWindow && hopThreads == ChainGroups && hopThreads % 32 == 0,
              "The chain block must cover the proposal window and one group of terms per lane");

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
    double *inverse = h.inverse + q*n*n;
    int valid = 1;
    for (size_t j = threadIdx.x; j < n; j += blockDim.x) {
      const double value = hopProduct(h.n, h.sites2, 1, h.slater + q*h.sites2*h.sites2, inverse,
                                      h.occupied, &target, j, 1);
      product[j] = value;
      if (n <= hopThreads) h.output[q*n+j] = value;
      valid &= isfinite(value) && (j != (size_t)target.row || fabs(value) >= DBL_MIN);
    }
    if (__syncthreads_and(valid)) CorrectSingleRow(n, target.row, inverse, product, scaled, n%2 == 0);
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

/* The dynamic shared memory of a block holds the delayed vectors of its
 * walker. The compiler addresses it directly, without a generic pointer.
 *
 * Check random initial states together before starting the long walks.
 * The first energy slot is free until the first observation. The tableau
 * and signed value are consumed together, even after a host repair. */
static __global__ void startChains(ChainModel m, int limit) {
  __shared__ ChainStep state;
  extern __shared__ double vectors[];
  const size_t id = blockIdx.x, offset = id*m.n;
  ChainTableau t;
  double *work = chainOpen(&m, id, vectors, limit, &t);
  chainReset(&state);
  const int ready = chainRebuild(&m, &state, m.occupied + offset, &t, m.slots + 2*id*m.sites,
                                 work, m.order + offset, 0.0);
  if (ready && threadIdx.x == 0) m.energy[id*(m.samples/m.count)] = state.pf;
  chainFinish(&m, id, &state, ready ? ChainStartReady : ChainStartDeclined);
}

/* Completed walkers survive a retry. Every block reads the same initial
 * value before any lane can reach the first measurement. One block may use
 * all registers of its processor. A second one would halve them and send
 * the state of both to memory. */
static __global__ __launch_bounds__(hopThreads, 1) void sampleChains(ChainModel m, int limit, int prepared) {
  __shared__ ChainStep state;
  extern __shared__ double vectors[];
  const int id = blockIdx.x;
  if (prepared && __syncthreads_or(threadIdx.x == 0 && m.result[id].complete == 1)) return;
  const double initial = prepared ? m.energy[id*(m.samples/m.count)] : 0.0;
  runChain(&m, id, &state, vectors, limit, initial);
}

/* Stage short panels of consecutive visits for compact SR. Read each
 * derivative once and retain one ordered accumulator per output row.
 * No partial sums cross a panel boundary. */
enum { MomentRows = 8, MomentVisits = hopThreads / MomentRows };

static __device__ void compactMoments(const ChainModel *m) {
  __shared__ double panel[MomentVisits][MomentRows], energy[MomentVisits];
  const int lane = threadIdx.x % MomentRows, visit = threadIdx.x / MomentRows;
  for (size_t i = (size_t)blockIdx.x*MomentRows + lane; i - lane < (size_t)m->rows;
       i += (size_t)gridDim.x*MomentRows) {
    double mean = 0, square = 0, weighted = 0;
    for (size_t base = 0; base < (size_t)m->samples; base += MomentVisits) {
      const size_t sample = base + visit;
      if (sample < (size_t)m->samples) {
        if (i < (size_t)m->rows) panel[visit][lane] = m->columns[sample*m->rows+i];
        if (!lane) energy[visit] = m->energy[sample];
      }
      __syncthreads();
      if (!visit && i < (size_t)m->rows) {
#pragma unroll
        for (int j = 0; j < MomentVisits; ++j) {
          if (base+j < (size_t)m->samples) {
            const double v = panel[j][lane];
            /* Row zero is exactly one for all accepted chain samples. */
            mean = chainAddProduct(mean, v, 1.0);
            square = chainAddProduct(square, v, v);
            weighted = chainAddProduct(weighted, v, energy[j]);
          }
        }
      }
      __syncthreads();
    }
    if (!visit && i < (size_t)m->rows) {
      m->moments[i] = mean;
      m->moments[m->rows+i] = square;
      m->moments[2*(size_t)m->rows+i] = weighted;
    }
  }
}

/* Never read partial Green sums or SR columns from a failed chain. */
static __global__ void reduceChains(ChainModel m, size_t elements) {
  for (int i = 0; i < m.count; ++i)
    if (m.result[i].complete != 1) return;
  if (m.compact) {
    compactMoments(&m);
    return;
  }
  for (size_t k = (size_t)blockIdx.x*blockDim.x + threadIdx.x; k < elements;
       k += (size_t)gridDim.x*blockDim.x)
    chainReduce(&m, k);
}

int cudaChainRelease(ChainDevice *workspace) {
  const int ok = !workspace->data || cudaFree(workspace->data) == cudaSuccess;
  free(workspace->out);
  *workspace = ChainDevice{};
  return ok;
}

static void reportWalker(int id, const ChainResult *result) {
  const char *reason = "initial-state";
  switch (result->complete) {
    case ChainStartDeclined: reason = "initial-inverse"; break;
    case ChainRatioDeclined: reason = "proposal-ratio"; break;
    case ChainDecisionDeclined: reason = "acceptance"; break;
    case ChainRefreshDeclined: reason = "inverse-refresh"; break;
    case ChainObservationDeclined: reason = "observation"; break;
  }
  fprintf(stderr, "MVMC_CHAIN_REPLAY chain=%d accepted=%d reason=%s\n", id, result->accepted, reason);
}

/* A declined walker does not hold up the others. The host repeats it from
 * its checkpoint with the same arithmetic and returns the results to the
 * device. The checkpoint itself remains, since a later failure can still
 * request a replay of the complete ensemble. */
static int replayWalkers(ChainModel *host, const ChainModel *device, const std::vector<int> &list, ChainWalk walk) {
  const size_t n = host->n, per = host->samples / host->count;
  const std::vector<int> occupied(host->occupied, host->occupied + n*host->count);
  const std::vector<SFMTStream> streams(host->streams, host->streams + host->count);
  const struct { void *device; const void *host; size_t bytes; } parts[] = {
    {device->occupied, host->occupied, n*sizeof(int)},
    {device->streams, host->streams, sizeof(SFMTStream)},
    {device->energy, host->energy, per*sizeof(double)},
    {device->squareTrace, host->squareTrace, host->squareSide ? per*sizeof(ChainSquare) : 0},
    {device->controls, host->controls, host->useControls ? per*sizeof(ChainControl) : 0},
    {device->green, host->green, ((size_t)host->ng + host->nd)*sizeof(double)},
    {device->columns, host->columns, host->rows*per*sizeof(double)},
    {device->result, host->result, sizeof(ChainResult)}};
  int ok = walk(host, list.data(), (int)list.size());
  for (const int i : list)
    for (const auto &part : parts) {
      if (!ok || !part.bytes) continue;
      ok = cudaMemcpy((char *)part.device + i*part.bytes, (const char *)part.host + i*part.bytes,
                      part.bytes, cudaMemcpyHostToDevice) == cudaSuccess;
      host->uploaded += part.bytes;
    }
  std::copy(occupied.begin(), occupied.end(), host->occupied);
  std::copy(streams.begin(), streams.end(), host->streams);
  host->replayed += (int)list.size();
  return ok;
}

/* Shared bytes for as many delayed products as fit next to the static
 * variables of both kernels. */
static size_t chainShared(int sites) {
  const void *const kernels[] = {(const void *)startChains, (const void *)sampleChains};
  const size_t one = 2*(size_t)sites*sizeof(double);
  size_t products = ChainDelay;
  int id, limit;
  if (cudaGetDevice(&id) != cudaSuccess ||
      cudaDeviceGetAttribute(&limit, cudaDevAttrMaxSharedMemoryPerBlockOptin, id) != cudaSuccess) return 0;
  for (const void *kernel : kernels) {
    cudaFuncAttributes attrs;
    if (cudaFuncGetAttributes(&attrs, kernel) != cudaSuccess || attrs.sharedSizeBytes > (size_t)limit) return 0;
    const size_t fit = (limit - attrs.sharedSizeBytes) / one;
    if (fit < products) products = fit;
  }
  for (const void *kernel : kernels)
    if (cudaFuncSetAttribute(kernel, cudaFuncAttributeMaxDynamicSharedMemorySize, (int)(products*one)) != cudaSuccess)
      return 0;
  return products*one;
}

int cudaChainBatch(ChainModel *host, unsigned char *buffer, ChainDevice *workspace,
                   ChainStart prepare, ChainWalk walk) {
  host->recovered = 0;
  host->replayed = 0;
  host->downloaded = 0;
  ChainModel device = *host;
  device.electronFactor = UINT32_MAX / (host->n / 2);
  device.siteFactor = UINT32_MAX / host->sites;
  const size_t length = host->outputEnd - host->outputStart;
  const int fresh = !workspace->data;
  if (fresh) {
    workspace->out = (unsigned char *)malloc(length);
    workspace->shared = chainShared(host->sites);
    if (!workspace->out || !workspace->shared ||
        cudaMalloc((void **)&workspace->data, host->bytes) != cudaSuccess) return 0;
  }
  const int limit = (int)(workspace->shared / (2*(size_t)host->sites*sizeof(double)));
  /* Successful bins leave the exact occupations and SFMT states in place.
   * Only SR changes the parameters in the prefix before that snapshot. */
  unsigned char *data = workspace->data, *out = workspace->out;
  host->uploaded = fresh ? host->inputs : (host->rows ? host->outputStart : 0);
  int ok = chainBind(&device, data) &&
           (!host->uploaded || cudaMemcpy(data, buffer, host->uploaded, cudaMemcpyHostToDevice)
                                  == cudaSuccess) &&
           cudaMemsetAsync(device.result, 0, host->count*sizeof(ChainResult)) == cudaSuccess;
  const size_t size = chainReductionSize(host);
  const size_t offset = (unsigned char *)host->result - (buffer + host->outputStart);
  ChainResult *status = (ChainResult *)(out + offset);
  /* Later bins start from an already sampled state. Keep their normal
   * single launch and synchronize early only on the first ensemble. */
  int starting = fresh && host->count > 1;
  int prepared = 0;
  while (ok) {
    if (starting) {
      startChains<<<host->count, hopThreads, workspace->shared>>>(device, limit);
      const size_t bytes = host->count*sizeof(ChainResult);
      if (cudaGetLastError() != cudaSuccess ||
          cudaMemcpy(status, device.result, bytes, cudaMemcpyDeviceToHost) != cudaSuccess) return 0;
      host->downloaded += bytes;
    } else {
      sampleChains<<<host->count, hopThreads, workspace->shared>>>(device, limit, prepared);
      if (cudaGetLastError() != cudaSuccess) return 0;
      if (size) {
        const size_t blocks = host->compact ? 1 + (host->rows-1)/MomentRows :
          1 + (size-1)/hopThreads;
        reduceChains<<<(unsigned)(blocks > 65535 ? 65535 : blocks), hopThreads>>>(device, size);
        if (cudaGetLastError() != cudaSuccess) return 0;
      }
      if (cudaMemcpy(out, data + host->outputStart, length, cudaMemcpyDeviceToHost) != cudaSuccess)
        return 0;
      host->downloaded += length;
    }
#ifdef MVMC_ENABLE_FAULT_INJECTION
    /* Give up on a part of a complete ensemble. The first walker belongs to
     * it, since the reduction has already replaced its correlations. */
    if (!starting && !host->replayed && getenv("MVMC_TEST_CHAIN_REPLAY"))
      for (int i = 0; i < host->count; i += 3) status[i].complete = ChainRefreshDeclined;
#endif
    /* Only an untouched starting configuration can be resumed on the device.
     * Completed walkers keep their results. */
    std::vector<int> declined;
    int pending = 0;
    for (int i = 0; i < host->count; ++i) {
      if (status[i].complete == (starting ? ChainStartReady : 1)) continue;
      ++pending;
      if (prepared || status[i].complete != ChainStartDeclined) {
        reportWalker(i, status+i);
        declined.push_back(i);
        continue;
      }
      const size_t elements = (size_t)host->sites * host->sites, orbitals = 2*(size_t)host->sites;
      const size_t bytes = elements * sizeof(double), slots = orbitals * sizeof(int);
      double pf;
      if (!prepare(host, i, &pf)) {
        reportWalker(i, status+i);
        return 0;
      }
      if (cudaMemcpy(device.tableau + i*elements, host->tableau + i*elements,
                     bytes, cudaMemcpyHostToDevice) != cudaSuccess ||
          cudaMemcpy(device.slots + i*orbitals, host->slots + i*orbitals,
                     slots, cudaMemcpyHostToDevice) != cudaSuccess ||
          cudaMemcpy(device.energy + i*(host->samples/host->count), &pf,
                     sizeof(pf), cudaMemcpyHostToDevice) != cudaSuccess) return 0;
      host->uploaded += bytes + slots + sizeof(pf);
      ++host->recovered;
    }
    if (!starting && !pending) break;
    if (!declined.empty() && !replayWalkers(host, &device, declined, walk)) return 0;
    starting = 0;
    prepared = 1;
  }
  /* A failed copy cannot advance the host checkpoint. Replay overwrites
   * every derivative column before the solver is allowed to read it. */
  const size_t columns = chainColumnTransfer(host);
  if (ok && columns)
    ok = cudaMemcpy(host->columns, device.columns, columns,
                    cudaMemcpyDeviceToHost) == cudaSuccess;
  if (ok && fresh && host->localParts >= 0)
    fprintf(stderr, "MVMC_CHAIN_TILE bytes=%zu\n", workspace->shared);
  if (ok && host->deferred) {
    /* Tableaus and their work space have retired. The next step rebuilds
     * from the labels and stream, so only the final columns remain live. */
    workspace->columns = device.columns;
    workspace->scratch = device.tableau;
    workspace->available = (unsigned char *)device.columns - (unsigned char *)device.tableau;
    workspace->sent = workspace->returned = 0;
    workspace->checked = workspace->invalid = 0;
  }
  return ok;
}

#ifdef MVMC_CUDA_ORDERED
#include "include/sr_ordered.h"

int cudaChainRestore(ChainDevice *d, double *columns, size_t bytes) {
  if (cudaMemcpy(columns, d->columns, bytes, cudaMemcpyDeviceToHost) != cudaSuccess) return 0;
  d->returned += bytes;
  return 1;
}

static __global__ void centerChains(const double *columns, size_t rows, int active,
    const int *slots, const double *mean, double invNorm, const double *scale, double *packed) {
  const size_t offset = (size_t)blockIdx.x * rows;
  for (int k = threadIdx.x; k < active; k += blockDim.x) {
    const double value = columns[offset + slots[k]];
    packed[(size_t)blockIdx.x*active+k] =
        srCenteredValue(value, columns[offset], mean[k], invNorm, scale[k]);
  }
}

/* One block forms a 32 by 32 upper-triangular tile. Each thread
 * accumulates four entries, visiting samples in order within each
 * 128-column panel. The explicit fused operations and ordered additions
 * keep the reduction independent of the device block schedule. */
static __global__ void parameterGram(int n, int samples, const double *b, double *g) {
  if (blockIdx.x > blockIdx.y) return;
  __shared__ double left[8][32], right[8][32];
  const int lane = threadIdx.x, part = threadIdx.y;
  const int i = 32*blockIdx.x + lane, j = 32*blockIdx.y + lane;
  double total[4] = {0};
  for (int start = 0; start < samples; start += SR_ORDERED_LANES) {
    double panel[4] = {0};
    for (int base = start; base < samples && base-start < SR_ORDERED_LANES; base += 8) {
      const int col = base + part;
      const size_t offset = (size_t)col*n;
      left[part][lane] = col < samples && i < n ? b[offset+i] : 0.0;
      right[part][lane] = col < samples && j < n ? b[offset+j] : 0.0;
      __syncthreads();
#pragma unroll
      for (int k = 0; k < 8; ++k) {
#pragma unroll
        for (int t = 0; t < 4; ++t)
          panel[t] = fma(left[k][lane], right[k][part+8*t], panel[t]);
      }
      __syncthreads();
    }
#pragma unroll
    for (int t = 0; t < 4; ++t) total[t] += panel[t];
  }
  for (int t = 0; t < 4; ++t) {
    const int col = 32*blockIdx.y + part + 8*t;
    if (i < n && col < n && i <= col) g[(size_t)col*n+i] = total[t];
  }
}

static int chainUpload(ChainDevice *d, void *to, const void *from, size_t bytes) {
  if (cudaMemcpy(to, from, bytes, cudaMemcpyHostToDevice) != cudaSuccess) return 0;
  d->sent += bytes;
  return 1;
}

int cudaChainGram(ChainDevice *d, int rows, int samples, int active, const int *slots,
                    const double *mean, double invNorm, const double *scale, double *gram) {
  const size_t width = (size_t)active*sizeof(double);
  const size_t indices = (size_t)active*sizeof(int);
  if (active < 1 || active >= rows || samples > INT_MAX-SR_ORDERED_LANES) return 0;
  const size_t bytes = width*samples, square = width*active;
  if (bytes > d->available || square > d->available-bytes) return 0;
  if (2*width+indices > d->available-bytes) return 0;
  double *b = d->scratch, *mu = b + (size_t)active*samples, *weight = mu + active;
  int *index = (int *)(weight + active);
  if (!chainUpload(d, index, slots, indices) || !chainUpload(d, mu, mean, width) ||
      !chainUpload(d, weight, scale, width)) return 0;
  centerChains<<<samples,hopThreads>>>(d->columns, rows, active, index, mu, invNorm, weight, b);
  if (cudaGetLastError() != cudaSuccess) return 0;
  /* After centering, the row metadata can be reused for the Gram matrix. */
  double *g = mu;
  const unsigned tiles = 1 + (active-1)/32;
  if (tiles > 65535 || cudaMemsetAsync(g, 0, square) != cudaSuccess) return 0;
  parameterGram<<<dim3(tiles,tiles),dim3(32,8)>>>(active, samples, b, g);
  if (cudaGetLastError() != cudaSuccess ||
      cudaMemcpy(gram, g, square, cudaMemcpyDeviceToHost) != cudaSuccess) return 0;
  d->returned += square;
  return 1;
}

int cudaChainProduct(ChainDevice *d, int rows, int samples, double *x, double *z) {
  const size_t width = (size_t)rows*sizeof(double);
  if (2*width + (size_t)samples*sizeof(double) > d->available) return 0;
  double *in = d->scratch, *out = in + rows, *tmp = out + rows;
  if (!chainUpload(d, in, x, width)) return 0;
  if (!cudaSRResidualProduct(rows, samples, d->columns, in, tmp, out) ||
      cudaMemcpy(z, out, width, cudaMemcpyDeviceToHost) != cudaSuccess) return 0;
  d->returned += width;
  return 1;
}
#endif
