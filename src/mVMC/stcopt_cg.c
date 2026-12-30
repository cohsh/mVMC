/*
mVMC - A numerical solver package for a wide range of quantum lattice models based on many-variable Variational Monte Carlo method
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is developed based on the mVMC-mini program
(https://github.com/fiber-miniapp/mVMC-mini)
which follows "The BSD 3-Clause License".

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details. 

You should have received a copy of the GNU General Public License 
along with this program. If not, see http://www.gnu.org/licenses/. 
*/

#include "work_loop.h"
#include "compensated_sum.h"
#include "sr_ordered.h"

typedef struct {
  int pooled;
  double *x, *g, *diagonal, *mean, *real, *imag, *yReal, *yImag, *partialSum, *q, *d, *r;
} SRCGWorkspace;

static SRCGWorkspace SRCGAllocate(int active, int complex_mode) {
  const SRCGLayout l = SRCGWorkspaceLayout(active, NVMCSample, complex_mode);
  /* Only CG retains the packed matrix in the reusable scratch pool.
   * A direct trial must release it before rebuilding the dense overlap. */
  const int pooled = NSRCG && l.count <= INT_MAX;
  double *storage;
  if (pooled) {
    const int count = GCCheckedSizeToInt(l.count, "SR-CG workspace");
    RequestWorkSpaceDouble(count);
    storage = GetWorkSpaceDouble(count);
  } else {
    const size_t bytes = GCCheckedMulSize(l.count, sizeof(*storage));
    storage = NSRCG ? GCCheckedMalloc(bytes, "large SR-CG workspace") : malloc(bytes);
    if (!storage) return (SRCGWorkspace){0};
  }
  return (SRCGWorkspace){
      .pooled = pooled, .x = storage, .g = storage + l.g,
      .diagonal = storage + l.diagonal, .mean = storage + l.mean,
      .real = storage + l.real, .imag = complex_mode ? storage + l.imag : NULL,
      .yReal = storage + l.yReal, .yImag = complex_mode ? storage + l.yImag : NULL,
      .partialSum = storage + l.partialSum, .q = storage + l.q,
      .d = storage + l.d, .r = storage + l.r};
}

static void SRCGRelease(const SRCGWorkspace *work) {
  if (work->pooled) ReleaseWorkSpaceDouble();
  else free(work->x);
}

static inline double SRDiagonalShift(double variance) {
  return variance * DSROptStaDel;
}

static double SRCGThreshold(int n) {
  return DSROptCGTol * DSROptCGTol * (double)n * (double)n;
}

static void SRCGSubtractProduct(int n, const SRCGWorkspace *work, double factor) {
  MVMC_WORK_LOOP(NThread > 1, i, n, "omp parallel for",
    work->r[i] = factor * work->g[i] - work->r[i];
  );
}

/* These vectors and the measured columns are immutable across attempts. */
static void SRInitMoments(const SRActiveSet *set, const SRCGWorkspace *work) {
#pragma omp parallel for
  for (int i = 0; i < set->count; ++i) {
    const int slot = set->slots[i] * set->stride;
    const int row = SRDirectRow(slot);
    work->mean[i] = SRDirectMoment(row);
    work->g[i] = SRDirectRHS(slot, -DSROptStepDt);
    work->diagonal[i] = SRStoredVariance(row);
  }
#ifdef _DEBUG_STCOPT_CG
  for (int i = 0; i < set->count; ++i) fprintf(stderr, "%lg\n", work->g[i]);
#endif
}

#if defined(MVMC_CUDA_HOPS) && defined(MVMC_CUDA_ORDERED)
static void chainEnsureColumns(void);
static int chainParameterGram(const SRActiveSet *set, const double *mean,
                           double invNorm, const double *scale, double *packed);
static int chainActiveProduct(const SRActiveSet *set, double *x, double *z);
#endif

/* Gather either the original columns or the centered, scaled real matrix
 * directly from the stored derivatives. Keep the sample order unchanged. */
static void SRPackColumns(const SRActiveSet *set, const SRCGWorkspace *work,
                          const double *scale, double *packed, int block) {
  const int n = set->count;
  const int rows = SRRows();
  const double invNorm = scale ? 1.0 / sqrt(creal(Wc)) : 0.0;
  const int local = scale ? SRGramColumns(1) : NVMCSample;
#if defined(MVMC_CUDA_HOPS) && defined(MVMC_CUDA_ORDERED)
  chainEnsureColumns();
#endif
#pragma omp parallel for
  for (int j = 0; j < NVMCSample; ++j) {
    const size_t source = (size_t)j * rows;
    const double sqrtw = !scale ? 0.0 : work->imag
        ? creal(SROptO_Store[source]) : SROptO_Store_real[source];
    for (int i = 0; i < n; ++i) {
      const size_t index = source + SRDirectRow(set->slots[i] * set->stride);
      /* Each destination rank receives its real columns followed by
       * imaginary columns. Raw columns use the same contiguous layout. */
      const size_t at = block == n ? (size_t)j * n + i :
          ((size_t)(i / block) * local + j) * block + i % block;
      const double value = work->imag ? creal(SROptO_Store[index]) : SROptO_Store_real[index];
      packed[at] = scale ? srCenteredValue(value, sqrtw, work->mean[i], invNorm, scale[i]) : value;
      if (work->imag) {
        const double imag = cimag(SROptO_Store[index]);
        packed[at + (size_t)NVMCSample * block] = scale ? imag * invNorm * scale[i] : imag;
      }
    }
  }
}

static int SRPrepareStoredSolve(const SRActiveSet *set, const SRCGWorkspace *work,
                                MPI_Comm comm, int rank, int size, int limit);

static double SRCGQuotient(double numerator, double denominator) {
  if (!isfinite(numerator) || !isfinite(denominator) || fabs(denominator) < 1.0e-20)
    return NAN;
  return numerator / denominator;
}

static void SRCGPrecondition(int n, const double *diagonal,
                             const double *residual, double *out) {
  const double scale = 1.0 + DSROptStaDel;
  const double epsilon = 1.0e-12;
  MVMC_WORK_LOOP(NThread > 1, i, n, "omp parallel for",
    double d = scale * diagonal[i];
    if (!isfinite(d) || fabs(d) < epsilon)
      d = d < 0.0 ? -epsilon : epsilon;
    out[i] = residual[i] / d;
  );
}

// #define _DEBUG_STCOPT_CG
// #define _DEBUG_STCOPT_CG_PRINT_SMAT

inline double xdot(const int n, const double * const p, const double * const q) {
  int i;
  double z=0;
  #pragma loop noalias
  for(i=0;i<n;i++) {
    z += p[i]*q[i];
  }
  return z;
}

inline double get_absmax(int idx_start, int idx_end, const double * const p) {
  int pi;
  if (idx_end <= idx_start) return 0.0;
  double absval_max=fabs(p[idx_start]);

  #pragma loop noalias
  for (  pi=idx_start+1; pi < idx_end; pi ++ ) {
    if ( absval_max < fabs(p[pi]) ) absval_max = fabs(p[pi]) ;
  }
  return absval_max;
}

extern inline double xdot(const int n, const double * const p, const double * const q);
extern inline double get_absmax(int idx_start, int idx_end, const double * const p);

#define MVMC_SRCG_REAL
#include "stcopt_cg_impl.c"
#undef MVMC_SRCG_REAL
#include "stcopt_cg_impl.c"

typedef struct {
  const char *backend;
  size_t bytes;
  double seconds;
} SRGramReport;

/* Defer the finite check to the full update. Preserve product and sum
 * roundoff separately in both orientations of the rectangular operator. */
static inline void SRAccumulateProduct(double a, double b, double *sum, double *error) {
  const double term = a * b;
  *error += fma(a, b, -term);
  mvmcCompensatedStep(term, sum, error, 1);
}

/* Compute u = h - B y as two parts, then the residual B^T u - y of
 * (I + B^T B)y = B^T h. Keep both components through the correction. */
static void SRReducedResidual(int n, int m, const double *b, double *y,
                              double *x, double *low) {
  enum { tile = 128 };
  const int blocks = 1 + (n - 1) / tile;
#pragma omp parallel for schedule(static)
  for (int k = 0; k < blocks; ++k) {
    const int first = k * tile;
    const int width = n - first < tile ? n - first : tile;
    double sum[tile], error[tile] = {0};
    for (int i = 0; i < width; ++i) sum[i] = x[first + i];
    for (int j = 0; j < m; ++j) {
      const double *column = b + (size_t)j * n + first;
#pragma omp simd
      for (int i = 0; i < width; ++i)
        SRAccumulateProduct(-column[i], y[j], sum + i, error + i);
    }
    for (int i = 0; i < width; ++i) {
      x[first + i] = sum[i];
      low[first + i] = error[i];
    }
  }
#pragma omp parallel for schedule(static)
  for (int j = 0; j < m; ++j) {
    const double *column = b + (size_t)j * n;
    double sum = -y[j], error = 0.0;
    for (int i = 0; i < n; ++i) {
      SRAccumulateProduct(column[i], x[i], &sum, &error);
      error = fma(column[i], low[i], error);
    }
    y[j] = sum + error;
  }
}

/* For real parameter directions take sqrt(w_j/W) times
 * [Re(O_ij) - <Re(O_i)>, Im(O_ij)] as the columns of A. Only the
 * real mean enters the original SR operator. Omit zero imaginary
 * columns for real states. Let
 * D = DSROptStaDel diag(A A^T), B = D^(-1/2) A and h = D^(-1/2) g.
 * Then (D + A A^T) x = g gives x = D^(-1/2) (I + B B^T)^(-1) h.
 * In sample space use h - B (I + B^T B)^(-1) B^T h for the inner
 * solution. Both forms require a strictly positive shift on every row.
 * Reuse CG's packed matrix for B and its residual vector for D^(-1/2). */
static const char *SRSolveGram(const SRActiveSet *set, int sample,
                               const SRCGWorkspace *work, MPI_Comm comm, int size, SRGramReport *report) {
  const int n = set->count, m = SRGramColumns(size), inc = 1;
  const int order = sample ? m : n;
  const double one = 1.0, zero = 0.0, minus = -1.0;
  double *b = work->real, *x = work->x, *scale = work->r;
  /* The moments and active map have already been reduced globally. */
  for (int i = 0; i < n; ++i) {
    const double shift = SRDiagonalShift(work->diagonal[i]);
    if (!isfinite(shift) || shift <= 0.0) return "diagonal";
    scale[i] = 1.0 / sqrt(shift);
    x[i] = work->g[i] * scale[i];
    if (!isfinite(x[i])) return "rhs";
  }
  const size_t count = GCCheckedMulSize(order, order);
  double *gram = sample ? work->partialSum : work->yReal;
  double *rhs = sample ? work->yReal : x;
  double *allocation = NULL;
  const int exchange = size > 1 && sample;
  const int refine = sample && size == 1 && mvmcOptionEnabled("MVMC_SR_GRAM_REFINE");
  int block = n, start = 0, rows = n, rank;
  MPI_Comm_rank(comm, &rank);
  if (size > 1) {
    const size_t entries = GCCheckedAddSize(count, sample ? m : 0);
    if (exchange) block = SRGramBlock(n, size);
    const size_t extra = exchange && n % size ? GCCheckedMulSize(block, m) : 0;
    /* The reduction includes the unused lower triangle and any empty rows. */
    allocation = calloc(GCCheckedAddSize(entries, extra), sizeof(double));
    int failed = allocation == NULL;
    MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, comm);
    if (failed) {
      free(allocation);
      return "allocation";
    }
    gram = allocation;
    if (sample) rhs = gram + count;
    if (extra) b = rhs + m;
  } else if (count > (size_t)((refine ? work->d : scale) - gram)) {
    /* Borrow idle CG vectors whenever the triangular factor fits. */
    allocation = malloc(GCCheckedMulSize(count, sizeof(*allocation)));
    if (!allocation) return "allocation";
    gram = allocation;
  }
  if (exchange) {
    /* Redistribute by parameter, retaining all cross-rank sample pairs.
     * Padding is confined to the transport and excluded from BLAS. */
    start = rank * block;
    rows = start >= n ? 0 : (n - start < block ? n - start : block);
  }
  int computed = 0;
#if defined(MVMC_CUDA_HOPS) && defined(MVMC_CUDA_ORDERED)
  if (!sample && size == 1 && !work->imag)
    computed = chainParameterGram(set, work->mean, 1.0/sqrt(creal(Wc)), scale, gram);
#endif
  if (!computed) SRPackColumns(set, work, scale, b, block);
#ifdef _mpi_use
  if (exchange)
    MPI_Alltoall(MPI_IN_PLACE, 0, MPI_DOUBLE, b, block * SRGramColumns(1), MPI_DOUBLE, comm);
#endif
  const int inner = sample ? rows : SRGramColumns(1);
  if (rows) {
#ifdef MVMC_CUDA
    const char *mode = sample && size == 1 ? getenv("MVMC_CUDA_GRAM") : NULL;
    const double begin = mode ? timerSeconds() : 0.0;
    if (mode && !strcmp(mode, "1")) {
      computed = cudaSRGram(n, m, b, gram, &report->bytes);
      report->backend = computed ? "device" : "fallback";
    } else if (mode && !strcmp(mode, "cpu")) {
      report->backend = "cpu";
    }
#endif
    /* A failed transfer may have overwritten part of the output.
     * Recompute the entire upper triangle from the unchanged host columns. */
    if (!computed)
      M_DSYRK("U", sample ? "T" : "N", &order, &inner, &one, b, &block, &zero, gram, &order);
#ifdef MVMC_CUDA
    if (report->backend) report->seconds = timerSeconds() - begin;
#endif
    if (sample)
      M_DGEMV("T", &rows, &m, &one, b, &block, x + start, &inc, &zero, rhs, &inc);
  }
  /* For BB^T the local sample products add directly. The parameter
   * RHS is already global. Only B^T h needs reduction with B^T B. */
#ifdef _mpi_use
  if (size > 1)
    MPI_Reduce(rank ? gram : MPI_IN_PLACE, rank ? NULL : gram,
               (int)(count + (sample ? m : 0)), MPI_DOUBLE, MPI_SUM, 0, comm);
#endif
  int info = 0;
  if (rank == 0) {
    for (int j = 0; j < order; ++j) {
      double *diagonal = gram + (size_t)j * order + j;
      *diagonal += 1.0;
      if (!isfinite(*diagonal) || !isfinite(rhs[j])) {
        info = -1;
        break;
      }
    }
    if (!info) info = SRSolvePositive(order, gram, rhs) != 0;
  }
  if (size > 1) {
    MPI_Bcast(&info, 1, MPI_INT, 0, comm);
    if (!info) MPI_Bcast(rhs, order, MPI_DOUBLE, 0, comm);
  }
  if (!info && sample && rows) {
    double *image = x + start;
    if (refine) {
      SRReducedResidual(n, m, b, rhs, x, work->d);
      M_DPOTRS("U", &m, &inc, gram, &m, rhs, &m, &info);
      /* The factor is no longer needed. Apply the small correction to
       * the update once, avoiding repeated rounding of its leading bits. */
      image = work->q;
    }
    if (!info) {
      M_DGEMV("N", &rows, &m, &minus, b, &block, rhs, &inc, refine ? &zero : &one, image, &inc);
      if (refine)
        for (int i = 0; i < n; ++i) x[i] += work->d[i] + image[i];
    }
  }
  free(allocation);
  if (info) return info < 0 ? "gram" : "factorization";
  if (exchange) {
    for (int i = 0; i < n; ++i)
      if (i < start || i - start >= rows) x[i] = 0.0;
    MPI_Allreduce(MPI_IN_PLACE, x, n, MPI_DOUBLE, MPI_SUM, comm);
  }
  for (int i = 0; i < n; ++i) {
    x[i] *= scale[i];
    if (!isfinite(x[i])) return "update";
  }
  return NULL;
}

/* Test the original, uncentered matrix-free operator, including its
 * subtraction of the mean and its actual diagonal shift. Also enforce
 * the requested preconditioned criterion when diagonal scaling is on. */
static int SRCheckAppliedProduct(int n, const SRCGWorkspace *work,
                                 double *residual, int unit, int scaled) {
  SRCGSubtractProduct(n, work, 1.0);
  const double threshold = SRCGThreshold(unit ? 1 : n);
  const double norm2 = xdot(n, work->r, work->r);
  *residual = sqrt(norm2);
  if (!isfinite(threshold) || !isfinite(norm2) || !(norm2 < threshold)) return 0;
  if (!NSRCG) {
    /* The scaled operator is I + B B^T. Bound the residual relative
     * to its RHS, even if a loose CG tolerance was supplied. */
    double rhs = 0.0, error = 0.0;
    for (int i = 0; i < n; ++i) {
      const double scale = sqrt(SRDiagonalShift(work->diagonal[i]));
      rhs = hypot(rhs, work->g[i] / scale);
      error = hypot(error, work->r[i] / scale);
    }
    return isfinite(rhs) && isfinite(error) && DSROptCGTol > 0.0
           && error <= fmin(DSROptCGTol, 1.0e-10) * rhs;
  }
  if (!scaled) return 1;
  SRCGPrecondition(n, work->diagonal, work->r, work->q);
  const double delta = xdot(n, work->r, work->q);
  return isfinite(delta) && fabs(delta) < threshold;
}

static int SRCheckStoredSolve(int n, const SRCGWorkspace *work, MPI_Comm comm,
                              double *residual, int unit, int scaled) {
  SRCGFullProduct(n, work->x, work->r, work, comm);
  return SRCheckAppliedProduct(n, work, residual, unit, scaled);
}

/* A rejected solution never leaves the workspace. On a failed device
 * check, restore the original columns for the full host test and retry. */
static const char *SRAttemptGram(const SRActiveSet *set, const SRCGWorkspace *work,
                                 MPI_Comm comm, int sample) {
  int size, rank;
  MPI_Comm_size(comm, &size);
  MPI_Comm_rank(comm, &rank);
  const int n = set->count, m = SRGramColumns(size);
  StartTimer(53);
  SRGramReport report = {0};
  const char *reason = SRSolveGram(set, sample, work, comm, size, &report);
  double residual;
  int accepted = 0;
#if defined(MVMC_CUDA_HOPS) && defined(MVMC_CUDA_ORDERED)
  if (!reason && chainActiveProduct(set, work->x, work->r)) {
    SRCGFinishProduct(n, work, work->x, work->r);
    accepted = SRCheckAppliedProduct(n, work, &residual, 0, useDiagScale);
  }
#endif
  if (!accepted) SRPackColumns(set, work, NULL, work->real, set->count);
  StopTimer(53);
  if (reason) return reason;
  if (!accepted) accepted = SRCheckStoredSolve(n, work, comm, &residual, 0, useDiagScale);
  if (size > 1) MPI_Allreduce(MPI_IN_PLACE, &accepted, 1, MPI_INT, MPI_MIN, comm);
  if (!accepted) return "residual";
  if (rank == 0) {
    fprintf(stderr, "SR solver: %s active=%d samples=%d order=%d residual=%.17g",
            sample ? "sample" : "direct", n, NVMCSample, sample ? m : n, residual);
    if (size > 1) fprintf(stderr, " ranks=%d", size);
    if (work->imag) fprintf(stderr, " components=2");
    if (report.backend)
      fprintf(stderr, " gram=%s workspace_bytes=%zu gram_seconds=%.9g",
              report.backend, report.bytes, report.seconds);
    fputc('\n', stderr);
  }
  return NULL;
}

static const char *SRTryDirectSample(const SRActiveSet *set, double *update, MPI_Comm comm) {
  const SRCGWorkspace work = SRCGAllocate(set->count, AllComplexFlag != 0);
  int failed = !work.x, size;
  MPI_Comm_size(comm, &size);
  if (size > 1) MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, comm);
  if (failed) {
    if (work.x) SRCGRelease(&work);
    return "allocation";
  }
  SRInitMoments(set, &work);
  const char *reason = SRAttemptGram(set, &work, comm, 1);
  if (!reason) memcpy(update, work.x, (size_t)set->count * sizeof(*update));
  SRCGRelease(&work);
  return reason;
}

/* Prepare the original operator once, whether used by the residual check,
 * by CG, or by both. Return one only for an accepted dense update. */
static int SRPrepareStoredSolve(const SRActiveSet *set, const SRCGWorkspace *work,
                                MPI_Comm comm, int rank, int size, int limit) {
  const int requested = srChoice != SR_DEFAULT && srChoice != SR_AUTO_DIRECT;
  const int automatic = srChoice == SR_AUTO;
  const int n = set->count, m = SRGramColumns(size);
  const int sample = automatic ? m < n : srChoice == SR_SAMPLE;
  const char *reason = !requested ? "default" : srChoice < 0 ? "unknown-mode"
      : SRGramRestriction(n, size, sample, automatic, limit);
  if (!reason && !SRPositiveShift()) reason = "shift";
  if (!reason && (!isfinite(creal(Wc)) || creal(Wc) <= 0.0 || cimag(Wc) != 0.0))
    reason = "weight";
  if (!reason) {
    reason = SRAttemptGram(set, work, comm, sample);
    if (!reason) return 1;
  } else {
    SRPackColumns(set, work, NULL, work->real, set->count);
  }
  if (requested && rank == 0)
    fprintf(stderr, "SR solver: cg active=%d samples=%d reason=%s\n", n, NVMCSample, reason);
  return 0;
}

int StochasticOptCG(MPI_Comm comm)
{
  if (RescaleSmat) {
    if (AllComplexFlag) Rescale4SRCG_fcmp(comm);
    else Rescale4SRCG_real(comm);
  }
  return SRCGSolve(comm);
}
