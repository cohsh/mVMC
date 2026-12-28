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

typedef struct {
  size_t count;
  double *x, *g, *diagonal, *mean, *real, *imag, *yReal, *yImag, *partialSum, *q, *d, *r;
} SRCGWorkspace;

static SRCGWorkspace SRCGAllocate(int active, int complex_mode) {
  const SRCGLayout l = SRCGWorkspaceLayout(active, NVMCSample, complex_mode);
  /* The reusable scratch API accepts int lengths. Keep its usual lifetime
   * for small solves and own any larger matrix for this solve alone. */
  double *storage;
  if (l.count <= INT_MAX) {
    const int count = GCCheckedSizeToInt(l.count, "SR-CG workspace");
    RequestWorkSpaceDouble(count);
    storage = GetWorkSpaceDouble(count);
  } else {
    storage = GCCheckedMalloc(GCCheckedMulSize(l.count, sizeof(*storage)),
                              "large SR-CG workspace");
  }
  return (SRCGWorkspace){
      .count = l.count, .x = storage, .g = storage + l.g,
      .diagonal = storage + l.diagonal, .mean = storage + l.mean,
      .real = storage + l.real, .imag = complex_mode ? storage + l.imag : NULL,
      .yReal = storage + l.yReal, .yImag = complex_mode ? storage + l.yImag : NULL,
      .partialSum = storage + l.partialSum, .q = storage + l.q,
      .d = storage + l.d, .r = storage + l.r};
}

static void SRCGRelease(const SRCGWorkspace *work) {
  if (work->count <= INT_MAX) ReleaseWorkSpaceDouble();
  else free(work->x);
}

static inline double SRStoredVariance(int row) {
  const double mean = SRDirectMoment(row);
  return SRDirectMoment(SRRows() + (size_t)row) - mean * mean;
}

static inline double SRDiagonalShift(double variance) {
  return variance * DSROptStaDel;
}

static double SRCGThreshold(int n) {
  return DSROptCGTol * DSROptCGTol * (double)n * (double)n;
}

static void SRCGSubtractProduct(int n, const SRCGWorkspace *work) {
#pragma omp parallel for
  for (int i = 0; i < n; ++i) work->r[i] = work->g[i] - work->r[i];
}

/* Keep the measured columns intact so any solver can reconstruct the
 * original operator for residual checks and retries. */
static void SRPackColumns(int n, const int *slots, const SRCGWorkspace *work) {
  const int rows = SRRows(), offset = work->imag ? 2 : 1;
#pragma omp parallel for
  for (int j = 0; j < NVMCSample; ++j) {
    const size_t dest = (size_t)j * n;
    const size_t source = (size_t)j * rows + offset;
    for (int i = 0; i < n; ++i) {
      const size_t index = source + slots[i];
      if (work->imag) {
        work->real[dest + i] = creal(SROptO_Store[index]);
        work->imag[dest + i] = cimag(SROptO_Store[index]);
      } else {
        work->real[dest + i] = SROptO_Store_real[index];
      }
    }
  }
}

static int SRTryStoredSolve(const SRActiveSet *set, const SRCGWorkspace *work,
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
#pragma omp parallel for
  for (int i = 0; i < n; ++i) {
    double d = scale * diagonal[i];
    if (!isfinite(d) || fabs(d) < epsilon)
      d = d < 0.0 ? -epsilon : epsilon;
    out[i] = residual[i] / d;
  }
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
 * Reuse CG's packed matrix for B and its search direction for D^(-1/2). */
static const char *SRSolveGram(int n, int m, int sample, const SRCGWorkspace *work) {
  const int order = sample ? m : n, inner = sample ? n : m, inc = 1;
  const double one = 1.0, zero = 0.0, minus = -1.0;
  const double invNorm = 1.0 / sqrt(creal(Wc));
  double *b = work->real, *x = work->x, *scale = work->d;
  for (int i = 0; i < n; ++i) {
    const double shift = SRDiagonalShift(work->diagonal[i]);
    if (!isfinite(shift) || shift <= 0.0) return "diagonal";
    scale[i] = 1.0 / sqrt(shift);
    x[i] = work->g[i] * scale[i];
    if (!isfinite(x[i])) return "rhs";
  }
  const int rows = SRRows();
#pragma omp parallel for
  for (int j = 0; j < m; ++j) {
    const double sqrtw = SROptO_Store_real[(size_t)j * rows];
    double *column = b + (size_t)j * n;
    for (int i = 0; i < n; ++i)
      column[i] = (column[i] - sqrtw * work->mean[i]) * invNorm * scale[i];
  }

  const size_t count = GCCheckedMulSize(order, order);
  double *gram = malloc(GCCheckedMulSize(count, sizeof(*gram)));
  if (!gram) return "allocation";
  /* SRSolvePositive reads only the upper triangle. */
  M_DSYRK("U", sample ? "T" : "N", &order, &inner, &one, b, &n, &zero, gram, &order);
  double *rhs = sample ? work->yReal : x;
  if (sample)
    M_DGEMV("T", &n, &m, &one, b, &n, x, &inc, &zero, rhs, &inc);
  for (int j = 0; j < order; ++j) {
    double *diagonal = gram + (size_t)j * order + j;
    *diagonal += 1.0;
    if (!isfinite(*diagonal) || !isfinite(rhs[j])) {
      free(gram);
      return "gram";
    }
  }
  const int info = SRSolvePositive(order, gram, rhs);
  free(gram);
  if (info) return "factorization";
  if (sample)
    M_DGEMV("N", &n, &m, &minus, b, &n, rhs, &inc, &one, x, &inc);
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
  operate_by_S_real(n, work->x, work->r, work, comm);
  SRCGSubtractProduct(n, work);
  const double threshold = SRCGThreshold(n);
  const double norm2 = xdot(n, work->r, work->r);
  *residual = sqrt(norm2);
  if (!isfinite(threshold) || !isfinite(norm2) || !(norm2 < threshold)) return 0;
  if (!useDiagScale) return 1;
  SRCGPrecondition(n, work->diagonal, work->r, work->q);
  const double delta = xdot(n, work->r, work->q);
  return isfinite(delta) && fabs(delta) < threshold;
}

static int SRTryStoredSolve(const SRActiveSet *set, const SRCGWorkspace *work,
                            MPI_Comm comm, int rank, int size, int limit) {
  const char *mode = getenv("MVMC_SR_SOLVER");
  if (!mode || !*mode || !strcmp(mode, "cg")) return 0;
  const int n = set->count, m = NVMCSample;
  const int automatic = !strcmp(mode, "auto");
  const int sample = automatic ? m < n : !strcmp(mode, "sample");
  const int order = sample ? m : n, inner = sample ? n : m;
  const char *reason = NULL;
  /* Never allocate a square system larger than the packed columns.
   * Auto reserves at most half their size and skips the dense solve
   * if forming the Gram costs as much as the CG matvec budget. */
  if (!automatic && !sample && strcmp(mode, "direct")) reason = "unknown-mode";
  else if (work->imag || FlagGrandCanonical || size != 1 || NSplitSize != 1)
    reason = "unsupported";
  else if (order < 1 || order > inner) reason = "dimensions";
  else if (automatic && (order > inner / 2 || order / 2 >= limit))
    reason = "cost";
  else if (!isfinite(DSROptStaDel) || DSROptStaDel <= 0.0)
    reason = "shift";
  else if (!isfinite(creal(Wc)) || creal(Wc) <= 0.0 || cimag(Wc) != 0.0)
    reason = "weight";
  else {
    StartTimer(53);
    reason = SRSolveGram(n, m, sample, work);
    SRPackColumns(n, set->slots, work);
    StopTimer(53);
    double residual;
    if (!reason && !SRCheckStoredSolve(n, work, comm, &residual)) reason = "residual";
    if (!reason) {
      fprintf(stderr, "SR solver: %s active=%d samples=%d order=%d residual=%.17g\n",
              sample ? "sample" : "direct", n, m, order, residual);
      return 1;
    }
    /* Restore the zero starting point. CG overwrites all other scratch. */
    for (int i = 0; i < n; ++i) work->x[i] = 0.0;
  }
  if (rank == 0)
    fprintf(stderr, "SR solver: cg active=%d samples=%d reason=%s\n", n, m, reason);
  return 0;
}

int StochasticOptCG(MPI_Comm comm)
{
  int ret=0;
  if(AllComplexFlag==0){
    if(RescaleSmat) Rescale4SRCG_real(comm);
    ret = StochasticOptCG_real(comm);
  }else{
    if(RescaleSmat) Rescale4SRCG_fcmp(comm);
    ret = StochasticOptCG_fcmp(comm);
  }
  return ret;
}
