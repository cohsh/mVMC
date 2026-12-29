/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_HOP_BATCH_H
#define MVMC_HOP_BATCH_H

#include "cuda_hops.h"
#include "canonical_config.h"
#include "classic_pfaffian_matrix.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* One lifetime per chain or measurement pass. Only the Slater table
 * survives across calls on the device. The inverse always belongs to the
 * current caller, including when streamed samples switch host buffers. */
typedef struct HopBatch {
  CudaHops *gpu;
  HopTarget *target;
  int *occupied, *slot;
  double *result, *scaled;
  const char *phase;
  int update, requested;
  size_t bytes, device, host, fallback, skipped, terms;
} HopBatch;

static HopBatch beginHops(int update, int eligible) {
  HopBatch b = {0};
  const char *mode = getenv("MVMC_CUDA_HOPS");
  if (!mode || (strcmp(mode, "sample") && strcmp(mode, "measure") &&
                strcmp(mode, "both") && strcmp(mode, "cpu"))) return b;
  b.update = update;
  b.phase = update ? "sample" : "measure";
  b.requested = !strcmp(mode, "both") || !strcmp(mode, b.phase);
  int size;
  MPI_Comm_size(MPI_COMM_WORLD, &size);
  const int capacity = update ? 1 : NTransfer;
  if (!eligible || size != 1 || !ordinaryRealCanonical(NVMCCalMode) ||
      Nsize != 2LL * Ne || !hopStorageBytes(Nsize, Nsite2, NQPFull, capacity))
    return b;
  b.occupied = malloc((size_t)Nsize * sizeof(int));
  b.target = malloc((size_t)capacity * sizeof(HopTarget));
  b.result = malloc((size_t)(update ? Nsize : capacity) * NQPFull * sizeof(double));
  if (update) b.scaled = malloc((size_t)Nsize * sizeof(double));
  else b.slot = malloc((size_t)capacity * sizeof(int));
  if (!b.occupied || !b.target || !b.result || (update ? !b.scaled : !b.slot)) {
    free(b.target);
    b.target = NULL;
    return b;
  }
  if (b.requested) {
    b.gpu = cudaHopsCreate(Nsize, Nsite2, NQPFull, capacity, SlaterElm_real);
    b.bytes = cudaHopsBytes(b.gpu);
  }
  return b;
}

static void endHops(HopBatch *b) {
  if (!b->phase) return;
  fprintf(stderr, "MVMC_CUDA_HOPS phase=%s calls=%zu device=%zu host=%zu "
          "fallback=%zu skipped=%zu terms=%zu workspace_bytes=%zu\n",
          b->phase, b->device + b->host + b->fallback, b->device, b->host,
          b->fallback, b->skipped, b->terms, b->bytes);
  cudaHopsDestroy(b->gpu);
  free(b->target);
  free(b->occupied);
  free(b->slot);
  free(b->result);
  free(b->scaled);
  *b = (HopBatch){0};
}

static int validHopProducts(const HopBatch *b, int count) {
  const size_t width = b->update ? Nsize : count;
  for (size_t i = 0; i < width * NQPFull; ++i)
    if (!isfinite(b->result[i])) return 0;
  if (b->update) {
    for (int q = 0; q < NQPFull; ++q) {
      const double ratio = -b->result[(size_t)q * Nsize + b->target->row];
      if (!isnormal(ratio) || !isnormal(PfM_real[q] * ratio))
        return 0;
    }
  }
  return 1;
}

static int applyHops(HopBatch *b, const int *idx, int count) {
  for (int i = 0; i < Nsize; ++i)
    b->occupied[i] = mvmc_occupied_orbital(i, Nsite, Ne, idx, NULL);
  if (!hopIndicesValid(Nsize, Nsite2, b->occupied, b->target, count, b->update)) {
    ++b->skipped;
    return 0;
  }
  if (b->gpu) {
    if (cudaHopsRun(b->gpu, InvM_real, b->occupied, b->target, count, b->update,
                    b->result) && validHopProducts(b, count)) {
      ++b->device;
      b->terms += count;
      return 1;
    }
    /* Never commit a partial set of projection results. */
    cudaHopsDestroy(b->gpu);
    b->gpu = NULL;
  }
  hostHopProducts(Nsize, Nsite2, NQPFull, SlaterElm_real, InvM_real,
                  b->occupied, b->target, count, b->update, b->result);
  if (!validHopProducts(b, count)) {
    ++b->skipped;
    return 0;
  }
  if (b->requested) ++b->fallback;
  else ++b->host;
  b->terms += count;
  return 1;
}
#endif
