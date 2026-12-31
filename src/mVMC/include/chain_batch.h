/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_BATCH_H
#define MVMC_CHAIN_BATCH_H
#include <stdint.h>
#include <stddef.h>
#include "../../sfmt/SFMT-stream.h"

typedef struct { int from, dest; } ChainHop;
typedef struct { int first, second; } ChainDensity;
typedef struct { int doubles, staggered; } ChainSquare;
enum { ChainKineticControl, ChainChargeControl, ChainSpinControl, ChainCurrentControl, ChainControlCount };
typedef struct { double values[ChainControlCount]; } ChainControl;
/* Outer products that one tableau collects at most before it adds them,
 * ordered partial sums of one visit, and visits that share a word of marks. */
enum { ChainDelay = 24, ChainGroups = 256, ChainMarks = 64 };
typedef struct { int accepted, refreshes, complete, bounded; size_t direct; } ChainResult;
typedef struct {
  int n, sites, nt, ng, nd, nu, ngutz, nj, rows;
  int count, samples, interval, warmup, fullGreen, squareSide;
  int localParts, useControls;
  int stored, compact, momentCount, deferred;
  int orbitalSchedule, recovered, replayed, ordered;
  uint32_t electronFactor, siteFactor;
  double *pairing, *correlation, *hopping, *onsite, *doublon;
  /* Pair correlations and their sums over the charges are integers in units
   * of DBL_EPSILON, so that no order of the terms changes a sum. */
  int64_t *coupling, *fields;
  ChainHop *hop;
  ChainDensity *density;
  int *gutz, *jastrow, *orbital, *group;
  int *occupied;
  SFMTStream *streams;
  ChainResult *result;
  ChainSquare *squareTrace;
  ChainControl *controls;
  double *energy, *green, *moments;
  double *columns, *tableau, *scratch, *terms;
  int *cfg, *slots, *order;
  uint64_t *marks;
  size_t work, inputs, outputStart, outputEnd, bytes, columnBytes, uploaded, downloaded;
} ChainModel;

enum { ChainStartReady = 2, ChainStartDeclined = -1, ChainRatioDeclined = -2,
       ChainDecisionDeclined = -3, ChainRefreshDeclined = -4, ChainObservationDeclined = -5 };

enum { ChainSerial = 1, ChainRowUnique, ChainUnique };

typedef struct {
  unsigned char *data, *out;
  size_t shared;
  double *columns, *scratch;
  size_t available, sent, returned;
  int checked, invalid;
} ChainDevice;

/* Tableaus are private scratch. Stored SR columns occupy the tail so the
 * host can bind the solver's own allocation instead of making a copy. */
static inline int chainBind(ChainModel *m, unsigned char *buffer) {
  size_t bytes = 0;
  const size_t n = m->n, sites = m->sites, count = m->count, total = m->samples;
  const size_t observations = (size_t)m->ng + m->nd, rows = m->rows;
  if (sizeof(size_t) < 8 || n < 2 || sites < 2 || !count || !total || total % count ||
      n > 2*sites || sites > SIZE_MAX/64/sites/count) return 0;
  /* Private work of one walker: a matrix over the electron pairs with its
   * column scales, and the delayed vectors of a host worker. */
  const size_t pairs = n/2;
  m->work = pairs*(pairs + 1) + 2*ChainDelay*sites;
#define CHAIN_ARRAY(field, type, length) do {                                \
  const size_t entries = (length);                                          \
  if (entries > (SIZE_MAX - bytes - 7) / sizeof(type)) return 0;             \
  m->field = buffer ? (type *)(buffer + bytes) : NULL;                       \
  bytes = (bytes + entries * sizeof(type) + 7) & ~(size_t)7;                 \
} while (0)
  CHAIN_ARRAY(pairing, double, sites*sites);
  CHAIN_ARRAY(correlation, double, (size_t)m->ngutz + m->nj);
  CHAIN_ARRAY(hopping, double, m->nt);
  CHAIN_ARRAY(onsite, double, sites);
  CHAIN_ARRAY(hop, ChainHop, (size_t)m->nt + m->ng);
  CHAIN_ARRAY(density, ChainDensity, m->nd);
  CHAIN_ARRAY(gutz, int, m->ngutz ? sites : 0);
  CHAIN_ARRAY(doublon, double, m->ngutz ? sites : 0);
  CHAIN_ARRAY(jastrow, int, m->nj && rows ? sites*sites : 0);
  CHAIN_ARRAY(coupling, int64_t, m->nj ? sites*sites : 0);
  CHAIN_ARRAY(orbital, int, rows ? sites*sites : 0);
  CHAIN_ARRAY(group, int, rows ? sites : 0);
  m->outputStart = bytes;
  CHAIN_ARRAY(occupied, int, n*count);
  CHAIN_ARRAY(streams, SFMTStream, count);
  m->inputs = bytes;
  CHAIN_ARRAY(result, ChainResult, count);
  CHAIN_ARRAY(energy, double, total);
  CHAIN_ARRAY(squareTrace, ChainSquare, m->squareSide ? total : 0);
  CHAIN_ARRAY(controls, ChainControl, m->useControls ? total : 0);
  CHAIN_ARRAY(moments, double, m->momentCount);
  CHAIN_ARRAY(green, double, observations*count);
  /* A completed ensemble leaves the ordered sum in the first row.
   * The other rows are scratch, including on a full host retry. */
  m->outputEnd = bytes - (count-1)*observations*sizeof(double);
  CHAIN_ARRAY(tableau, double, count*sites*sites);
  CHAIN_ARRAY(scratch, double, count*m->work);
  CHAIN_ARRAY(terms, double, count*m->nt);
  CHAIN_ARRAY(fields, int64_t, m->nj ? sites*count : 0);
  CHAIN_ARRAY(cfg, int, 2*sites*count);
  CHAIN_ARRAY(slots, int, 2*sites*count);
  CHAIN_ARRAY(order, int, n*count);
  CHAIN_ARRAY(marks, uint64_t, m->nd ? 2*sites*count : 0);
  CHAIN_ARRAY(columns, double, rows*total);
  m->columnBytes = sizeof(double)*rows*total;
#undef CHAIN_ARRAY
  m->bytes = bytes;
  return 1;
}

static inline size_t chainColumnTransfer(const ChainModel *m) {
  return m->stored && !m->deferred ? m->columnBytes : 0;
}

static inline size_t chainReductionSize(const ChainModel *m) {
  if (m->rows) return m->momentCount;
  return m->count > 1 ? (size_t)m->ng + m->nd : 0;
}

#ifdef __cplusplus
extern "C" {
#endif
/* The host solves the start of one walker, or repeats a list of them. */
typedef int (*ChainStart)(const ChainModel *, int, double *);
typedef int (*ChainWalk)(const ChainModel *, const int *, int);
int cudaChainBatch(ChainModel *model, unsigned char *buffer, ChainDevice *workspace,
                   ChainStart prepare, ChainWalk walk);
int cudaChainRelease(ChainDevice *workspace);
#ifdef MVMC_CUDA_ORDERED
int cudaChainRestore(ChainDevice *d, double *columns, size_t bytes);
int cudaChainGram(ChainDevice *d, int rows, int samples, int active, const int *slots,
                    const double *mean, double invNorm, const double *scale, double *gram);
int cudaChainProduct(ChainDevice *d, int rows, int samples, double *x, double *z);
#endif
#ifdef __cplusplus
}
#endif

#endif
