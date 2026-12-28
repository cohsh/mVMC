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

#include "stcopt_cg_layout.h"
#include "work_loop.h"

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

static void SRCGSubtractProduct(int n, const SRCGWorkspace *work) {
  MVMC_WORK_LOOP(NThread > 1, i, n, "omp parallel for",
    work->r[i] = work->g[i] - work->r[i];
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

/* Gather either the original columns or the centered, scaled real matrix
 * directly from the stored derivatives. Keep the sample order unchanged. */
static void SRPackColumns(const SRActiveSet *set, const SRCGWorkspace *work,
                          const double *scale, double *packed, int block) {
  const int n = set->count;
  const int rows = SRRows();
  const double invNorm = scale ? 1.0 / sqrt(creal(Wc)) : 0.0;
#pragma omp parallel for
  for (int j = 0; j < NVMCSample; ++j) {
    const size_t dest = (size_t)j * n;
    const size_t source = (size_t)j * rows;
    const double sqrtw = scale ? SROptO_Store_real[source] : 0.0;
    for (int i = 0; i < n; ++i) {
      const size_t index = source + SRDirectRow(set->slots[i] * set->stride);
      if (work->imag) {
        work->real[dest + i] = creal(SROptO_Store[index]);
        work->imag[dest + i] = cimag(SROptO_Store[index]);
      } else {
        const double value = SROptO_Store_real[index];
        /* Send one contiguous block of active rows to each rank. */
        const size_t at = block == n ? dest + i :
            ((size_t)(i / block) * NVMCSample + j) * block + i % block;
        packed[at] = scale ? (value - sqrtw * work->mean[i]) * invNorm * scale[i]
                                     : value;
      }
    }
  }
}

static int SRPrepareStoredSolve(const SRActiveSet *set, const SRCGWorkspace *work,
                                MPI_Comm comm, int rank, int size, int limit);

static int SRCheckStoredSolve(int n, const SRCGWorkspace *work, MPI_Comm comm,
                              double *residual);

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

/* In the active real space let A_ij = sqrt(w_j/W) (O_ij - <O_i>),
 * D = DSROptStaDel diag(A A^T), B = D^(-1/2) A and h = D^(-1/2) g.
 * Then (D + A A^T) x = g gives x = D^(-1/2) (I + B B^T)^(-1) h.
 * In sample space use h - B (I + B^T B)^(-1) B^T h for the inner
 * solution. Both forms require a strictly positive shift on every row.
 * Reuse CG's packed matrix for B and its residual vector for D^(-1/2). */
static const char *SRSolveGram(const SRActiveSet *set, int sample,
                               const SRCGWorkspace *work, MPI_Comm comm, int size) {
  const int n = set->count, m = NVMCSample * size, inc = 1;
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
  int block = n, start = 0, rows = n;
  if (size > 1) {
    /* Redistribute by parameter, retaining all cross-rank sample pairs.
     * Padding is confined to the transport and excluded from BLAS. */
    int rank;
    MPI_Comm_rank(comm, &rank);
    block = n / size + (n % size != 0);
    start = rank * block;
    rows = start >= n ? 0 : (n - start < block ? n - start : block);
    const size_t entries = GCCheckedAddSize(count, m);
    const size_t extra = n % size ? GCCheckedMulSize(block, m) : 0;
    allocation = calloc(GCCheckedAddSize(entries, extra), sizeof(double));
    int failed = allocation == NULL, any;
    MPI_Allreduce(&failed, &any, 1, MPI_INT, MPI_MAX, comm);
    if (any) {
      free(allocation);
      return "allocation";
    }
    gram = allocation;
    rhs = gram + count;
    if (extra) b = rhs + m;
  } else if (count > (size_t)(scale - gram)) {
    /* Borrow idle CG vectors whenever the triangular factor fits. */
    allocation = malloc(GCCheckedMulSize(count, sizeof(*allocation)));
    if (!allocation) return "allocation";
    gram = allocation;
  }
  SRPackColumns(set, work, scale, b, block);
#ifdef _mpi_use
  if (size > 1)
    MPI_Alltoall(MPI_IN_PLACE, 0, MPI_DOUBLE, b, block * NVMCSample, MPI_DOUBLE, comm);
#endif
  const int inner = sample ? rows : m;
  if (rows) {
    M_DSYRK("U", sample ? "T" : "N", &order, &inner, &one, b, &block, &zero, gram, &order);
    if (sample)
      M_DGEMV("T", &rows, &m, &one, b, &block, x + start, &inc, &zero, rhs, &inc);
  }
  if (size > 1)
    MPI_Allreduce(MPI_IN_PLACE, gram, (int)(count + m), MPI_DOUBLE, MPI_SUM, comm);
  for (int j = 0; j < order; ++j) {
    double *diagonal = gram + (size_t)j * order + j;
    *diagonal += 1.0;
    if (!isfinite(*diagonal) || !isfinite(rhs[j])) {
      free(allocation);
      return "gram";
    }
  }
  int info = SRSolvePositive(order, gram, rhs) != 0;
  if (size > 1)
    MPI_Allreduce(MPI_IN_PLACE, &info, 1, MPI_INT, MPI_MAX, comm);
  if (!info && sample && rows)
    M_DGEMV("N", &rows, &m, &minus, b, &block, rhs, &inc, &one, x + start, &inc);
  free(allocation);
  if (info) return "factorization";
  if (size > 1) {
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
static int SRCheckStoredSolve(int n, const SRCGWorkspace *work, MPI_Comm comm,
                              double *residual) {
  SRCGFullProduct(n, work->x, work->r, work, comm);
  SRCGSubtractProduct(n, work);
  const double threshold = SRCGThreshold(n);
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
  if (!useDiagScale) return 1;
  SRCGPrecondition(n, work->diagonal, work->r, work->q);
  const double delta = xdot(n, work->r, work->q);
  return isfinite(delta) && fabs(delta) < threshold;
}

/* Always restore the original columns for the residual and any CG retry.
 * A rejected solution never leaves the workspace. */
static const char *SRAttemptGram(const SRActiveSet *set, const SRCGWorkspace *work,
                                 MPI_Comm comm, int sample) {
  int size, rank;
  MPI_Comm_size(comm, &size);
  MPI_Comm_rank(comm, &rank);
  const int n = set->count, m = NVMCSample * size;
  StartTimer(53);
  const char *reason = SRSolveGram(set, sample, work, comm, size);
  SRPackColumns(set, work, NULL, work->real, set->count);
  StopTimer(53);
  if (reason) return reason;
  double residual;
  int accepted = SRCheckStoredSolve(n, work, comm, &residual);
  if (size > 1) MPI_Allreduce(MPI_IN_PLACE, &accepted, 1, MPI_INT, MPI_MIN, comm);
  if (!accepted) return "residual";
  if (rank == 0) {
    fprintf(stderr, "SR solver: %s active=%d samples=%d order=%d residual=%.17g",
            sample ? "sample" : "direct", n, NVMCSample, sample ? m : n, residual);
    if (size > 1) fprintf(stderr, " ranks=%d", size);
    fputc('\n', stderr);
  }
  return NULL;
}

static const char *SRTryDirectSample(const SRActiveSet *set, double *update, MPI_Comm comm) {
  const SRCGWorkspace work = SRCGAllocate(set->count, 0);
  if (!work.x) return "allocation";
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
  const char *mode = SRSolverMode();
  /* All ranks must enter the same collectives, even when only the
   * parent process received an explicit solver option. */
  enum { CG, AUTO, SAMPLE, DIRECT };
  int choice = CG;
  if (!strcmp(mode, "auto")) choice = AUTO;
  else if (!strcmp(mode, "sample")) choice = SAMPLE;
  else if (!strcmp(mode, "direct")) choice = DIRECT;
  else if (strcmp(mode, "cg") && strcmp(mode, "auto-direct")) choice = -1;
  if (size > 1) MPI_Bcast(&choice, 1, MPI_INT, 0, comm);
  const int requested = choice != CG, automatic = choice == AUTO;
  const int n = set->count, m = NVMCSample > INT_MAX / size ? 0 : NVMCSample * size;
  const int sample = automatic ? m < n : choice == SAMPLE;
  const int order = sample ? m : n, inner = sample ? n : m;
  const char *reason = NULL;
  /* A forced method retains its existing size guard. Only auto compares
   * arithmetic estimates with the configured CG iteration budget. */
  if (!requested) reason = "default";
  else if (choice < 0) reason = "unknown-mode";
  else if (!SRGramSupported() || (size > 1 && !sample))
    reason = "unsupported";
  else if (order < 1 || order > inner) reason = "dimensions";
  else if (size > 1 && ((long long)m * (m + 1LL) > INT_MAX ||
           (long long)(n / size + (n % size != 0)) * NVMCSample > INT_MAX))
    reason = "dimensions";
  else if (size > 1 && automatic && (long long)m * m > (long long)n * NVMCSample)
    reason = "cost";
  else if (automatic && !SRAutoGramFits(order, inner, sample, limit))
    reason = "cost";
  else if (!SRPositiveShift())
    reason = "shift";
  else if (!isfinite(creal(Wc)) || creal(Wc) <= 0.0 || cimag(Wc) != 0.0)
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
