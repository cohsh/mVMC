/*
mVMC - A numerical solver package for a wide range of quantum lattice models based on many-variable Variational Monte Carlo method
Copyright (C) 2016 The University of Tokyo, All rights reserved.

his program is developed based on the mVMC-mini program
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

#ifdef MVMC_SRCG_REAL
#ifdef MVMC_CUDA
#include "cuda_sr.h"
#ifdef MVMC_CUDA_ORDERED
#include "sr_ordered.h"
#endif
#endif
static int SRCheckStoredSolve(int n, const SRCGWorkspace *work, MPI_Comm comm,
                              double *residual, int unit, int scaled);

/* Both scalar types use the real part of the covariance. A complex
 * derivative supplies two real matrices, accumulated in that order. */
typedef struct {
  MPI_Comm comm;
  int distributed, width, unit;
  double rhs_scale;
#ifdef MVMC_CUDA
  CudaSR *device;
  int ordered, inspect;
#endif
} SRCGProduct;

static SRCGProduct SRCGPlanProduct(int n, MPI_Comm comm, int allowPanels) {
  int size;
  MPI_Comm_size(comm, &size);
  SRCGProduct plan = {.comm = comm, .distributed = size > 1, .rhs_scale = 1.0,
                      .width = SRCGProductWidth(n, NVMCSample, size, allowPanels)};
  /* Solve H u = s g with s the smallest power of two at least n. Keeping
   * the original n*tol stopping threshold in these units tightens the
   * physical recurrence tolerance to (n/s)*tol without making small CG
   * denominators even smaller. Never scale the independent residual. */
  plan.unit = allowPanels && !plan.distributed && mvmcOptionEnabled("MVMC_SR_UNIT_TOL");
  if (plan.unit) {
    while (plan.rhs_scale < n) plan.rhs_scale *= 2.0;
    fprintf(stderr, "MVMC_SR_UNIT_TOL active=%d scale=%.0f\n", n, plan.rhs_scale);
  }
#ifdef MVMC_CUDA_ORDERED
  /* Keep the residual check on the independent full-width BLAS operator. */
  plan.ordered = allowPanels && !plan.distributed && plan.width == NVMCSample &&
                 mvmcOptionEnabled("MVMC_SR_ORDERED");
  if (plan.ordered)
    fprintf(stderr, "MVMC_SR_ORDERED active=%d samples=%d lanes=%d\n",
            n, NVMCSample, SR_ORDERED_LANES);
#endif
  if (plan.width < NVMCSample)
    fprintf(stderr, "MVMC_CG_PANELS active=%d samples=%d width=%d\n",
            n, NVMCSample, plan.width);
  return plan;
}

#ifdef MVMC_CUDA
static double SRCGMaxDelta(int n, const double *a, const double *b) {
  double largest = 0.0;
  for (int i = 0; i < n; ++i) {
    const double diff = fabs(a[i] - b[i]);
    if (!isfinite(diff)) return INFINITY;
    if (diff > largest) largest = diff;
  }
  return largest;
}
#endif

static void SRCGFinishProduct(int n, const SRCGWorkspace *work, double *x, double *z) {
  const double invW = 1.0 / Wc;
  const double coef = xdot(n, work->mean, x);
  MVMC_WORK_LOOP(NThread > 1, i, n, "omp parallel for",
    z[i] = invW*z[i] - coef*work->mean[i];
    z[i] += SRDiagonalShift(work->diagonal[i]) * x[i];
  );
}

static int SRCGApplyProduct(int n, double *x, double *z, const SRCGWorkspace *work,
                            SRCGProduct plan) {
  const int inc = 1;
  const double one = 1.0, zero = 0.0;
  double *local = plan.distributed ? work->partialSum : z;
  if (plan.distributed) MPI_Bcast(x, n, MPI_DOUBLE, 0, plan.comm);

  StartTimer(53);
  /* The first panel overwrites the output. DGEMV returns immediately for
   * an empty matrix, so only an empty product needs explicit zeros. */
  if (NVMCSample == 0) memset(local, 0, (size_t)n * sizeof(*local));
  for (int part = 0; part < (work->imag ? 2 : 1); ++part) {
#ifdef MVMC_CUDA
    if (plan.device) {
      if (!cudaSRComponent(plan.device, part, x, local)) {
        StopTimer(53);
        return 0;
      }
      continue;
    }
#endif
    const double *columns = part ? work->imag : work->real;
    double *y = part ? work->yImag : work->yReal;
#ifdef MVMC_CUDA_ORDERED
    if (plan.ordered) {
      srOrderedProduct(n, NVMCSample, columns, x, y, local, part);
      continue;
    }
#endif
    for (int j = 0; j < NVMCSample; ) {
      const int left = NVMCSample - j;
      const int count = left < plan.width ? left : plan.width;
      const double *panel = columns + (size_t)j * n;
      M_DGEMV("T", &n, &count, &one, panel, &n, x, &inc, &zero, y + j, &inc);
      M_DGEMV("N", &n, &count, &one, panel, &n, y + j, &inc,
              (part || j) ? &one : &zero, local, &inc);
      j += count;
    }
  }
  if (plan.distributed) {
    MPI_Barrier(plan.comm);
    SafeMpiAllReduce(local, z, n, plan.comm);
  }

  SRCGFinishProduct(n, work, x, z);
  StopTimer(53);
#ifdef MVMC_CUDA
  /* Probe the same first search direction before either CG trajectory
   * changes it. The scaled iteration first evaluates the zero vector. */
  if (plan.inspect && plan.device && plan.device->products == 1u + (useDiagScale != 0)) {
    plan.device = NULL;
    double *reference = work->partialSum;
    SRCGApplyProduct(n, x, reference, work, plan);
    const double delta = SRCGMaxDelta(n, reference, z);
    fprintf(stderr, "MVMC_SR_FIRST_PRODUCT max_abs=%.17g reference_max=%.17g\n",
            delta, get_absmax(0, n, reference));
  }
#endif
  return 1;
}

static int SRCGIterate(int nSmat, const SRCGWorkspace *work, SRCGProduct product, int scaled);
#ifdef MVMC_CUDA
/* Both modes require the original operator residual. The benchmark must
 * expose the device trajectory to an independent, out-of-process comparison.
 * Only the verification mode repeats the CPU recurrence here. */
static int SRCGTryCUDA(int n, const SRCGWorkspace *work, SRCGProduct plan,
                       int benchmark, int *info) {
  const int parts = work->imag ? 2 : 1;
  CudaSR device = {0};
  const char *reason = NULL;
  const double start = timerSeconds();
  double setup = 0.0;
  double residual = NAN, difference = NAN;
  int steps = 0;
  if (plan.width != NVMCSample) reason = "panels";
  else if (NVMCSample <= 0) reason = "empty";
  else if (!cudaSRCreate(&device, n, NVMCSample, parts, work->real)) reason = "setup";
  else {
    setup = timerSeconds() - start;
    device.ordered = plan.ordered;
    plan.inspect = !benchmark;
    plan.device = &device;
    steps = SRCGIterate(n, work, plan, useDiagScale);
    cudaSRDestroy(&device);
    if (device.failed) reason = "product";
    else if (steps < 0) reason = "iteration";
    else if (!device.products) reason = "idle";
    else if (!SRCheckStoredSolve(n, work, plan.comm, &residual, plan.unit, useDiagScale))
      reason = "residual";
  }
  const double elapsed = timerSeconds() - start;
  const int completed = !reason;
  const int replay = completed && !benchmark;
  if (completed) *info = steps;
  if (replay) {
    /* Keep the candidate in the idle single-rank reduction buffer.
     * Replay in the original CPU workspace, including vector alignment.
     * The replay leaves the correct update in x even on disagreement. */
    const size_t bytes = (size_t)n * sizeof(double);
    memcpy(work->partialSum, work->x, bytes);
    plan.device = NULL;
    *info = SRCGIterate(n, work, plan, useDiagScale);
    if (*info >= 0) difference = SRCGMaxDelta(n, work->x, work->partialSum);
    if (*info != steps || memcmp(work->x, work->partialSum, bytes) != 0)
      reason = "trajectory";
  }
  fprintf(stderr, "MVMC_CUDA_SR active=%d samples=%d parts=%d scaled=%d matrix_bytes=%zu "
          "workspace_bytes=%zu products=%llu iterations=%d residual=%.17g max_delta=%.17g "
          "setup_seconds=%.9g attempt_seconds=%.9g replay_seconds=%.9g result=%s\n",
          n, NVMCSample, parts, useDiagScale != 0, device.matrix_bytes, device.workspace_bytes,
          device.products, steps, residual, difference, setup, elapsed,
          replay ? timerSeconds() - start - elapsed : 0.0,
          reason ? reason : (benchmark ? "device" : "accepted"));
  return completed;
}
#endif
#ifdef _DEBUG_STCOPT_CG_PRINT_SMAT
static void SRCGPrintMatrix(int n, const SRCGWorkspace *work, MPI_Comm comm);
#endif

static void SRCGVariances(double *diagonal, int offset) {
  MVMC_WORK_LOOP(NThread > 1, i, offset * NPara, "omp parallel for",
    diagonal[i] = SRStoredVariance(i + offset);
  );
}

static int SRCGSolve(MPI_Comm comm) {
  const int offset = AllComplexFlag ? 2 : 1;
  const int nPara = offset * NPara;

  double *sDiagElm = GCCheckedMalloc(GCCheckedMulSize(nPara, sizeof(*sDiagElm)),
                                      "CG diagonal");
  int info = 0;
  int alt_info;
  int fallback_iter;
  int alt_iter;
  int max_iter;
  const char *solver_name;
  const char *alt_solver_name;
  const char *failure_reason;
  static int fallback_info_printed = 0;


  int rank,size;
  MPI_Comm_rank(comm,&rank);
  MPI_Comm_size(comm,&size);

#ifdef _DEBUG_STCOPT_CG
  fprintf(stderr, "DEBUG in %s (%d): Start StochasticOptCG\n", __FILE__, __LINE__);
  fprintf(stderr, "DEBUG in %s (%d): nPara = %d, srOptSize = %d\n", __FILE__, __LINE__, nPara, SROptSize);
#endif

  StartTimer(50);

  SRCGVariances(sDiagElm, offset);
#ifdef _DEBUG_STCOPT_CG
  for (int pi = 0; pi < nPara; ++pi) {
    fprintf(stderr, "DEBUG in %s (%d): sDiagElm[%d] = %lf\n", __FILE__, __LINE__, pi, sDiagElm[pi]);
  }
#endif

  const SRActiveSet set = SRSelectParameters(sDiagElm, 2 / offset);
  const int nSmat = set.count;
  free(sDiagElm);
  StopTimer(50);
#ifdef MVMC_CUDA
  const char *mode = getenv("MVMC_CUDA_SR");
  const int benchmark = mode && strcmp(mode, "benchmark") == 0;
  const int gpu = benchmark || mvmcOptionEnabled("MVMC_CUDA_SR");
#endif
  if (SRSkipEmpty(&set, rank)) {
#ifdef MVMC_CUDA
    if (gpu && !rank) fprintf(stderr, "MVMC_CUDA_SR skipped=inactive\n");
#endif
    return SRFinishStep(&set, NULL, 0, rank, comm);
  }
  StartTimer(51);

  const SRCGWorkspace work = SRCGAllocate(nSmat, AllComplexFlag != 0);
  SRInitMoments(&set, &work);
  max_iter = (NSROptCGMaxIter > 0 ? NSROptCGMaxIter : nSmat);
  solver_name = useDiagScale ? "CG-diag" : "CG";
  alt_solver_name = useDiagScale ? "CG" : "CG-diag";

  const int solved = SRPrepareStoredSolve(&set, &work, comm, rank, size, max_iter);
#ifdef _DEBUG_STCOPT_CG_PRINT_SMAT
  SRCGPrintMatrix(nSmat, &work, comm);
  abort();
#endif

  SRCGProduct product = {0};
#ifdef MVMC_CUDA
  if (gpu && solved && !rank) fprintf(stderr, "MVMC_CUDA_SR skipped=stored\n");
#endif
  if (!solved) {
    product = SRCGPlanProduct(nSmat, comm, 1);
    int finished = 0;
#ifdef MVMC_CUDA
    if (gpu) {
      if (!product.distributed) finished = SRCGTryCUDA(nSmat, &work, product, benchmark, &info);
      else if (!rank) fprintf(stderr, "MVMC_CUDA_SR skipped=distributed\n");
    }
#endif
    if (!finished) info = SRCGIterate(nSmat, &work, product, useDiagScale);
  }
  if (info < 0) {
    fallback_iter = -info - 1;
    if (fallback_iter < 0) fallback_iter = 0;
    failure_reason = (fallback_iter >= max_iter) ? "did not converge" : "became numerically unstable";
    if (rank == 0) {
      fprintf(stderr,
              "warning: SR-%s %s at iter=%d (max_iter=%d).\n",
              solver_name, failure_reason, fallback_iter, max_iter);
    }

    if (NSRCGFallback) {
      if (rank == 0) {
        if (!fallback_info_printed) {
          fprintf(stderr,
                  "remark: in zqp_SRinfo.dat, negative info means "
                  "SR-CG fallback at iteration (info=-(iter+1)).\n");
          fallback_info_printed = 1;
        }
        fprintf(stderr,
                "warning: fallback from SR-%s to SR-%s.\n",
                solver_name, alt_solver_name);
      }
      alt_info = SRCGIterate(nSmat, &work, product, !useDiagScale);
      if (rank == 0 && alt_info >= 0) {
        fprintf(stderr,
                "remark: SR-%s after fallback converged at iter=%d.\n",
                alt_solver_name, alt_info);
      }
      info = -(fallback_iter + 1);
      if (alt_info < 0) {
        alt_iter = -alt_info - 1;
        if (alt_iter < 0) alt_iter = 0;
        failure_reason = (alt_iter >= max_iter) ? "did not converge" : "became numerically unstable";
        if (rank == 0) {
          fprintf(stderr,
                  "%s: fallback SR-%s %s at iter=%d (max_iter=%d). %s.\n",
                  NSRCGAbortOnFail ? "error" : "warning",
                  alt_solver_name, failure_reason, alt_iter, max_iter,
                  NSRCGAbortOnFail ? "Abort" : "Continue with the approximate solution");
        }
        if (NSRCGAbortOnFail) {
          MPI_Abort(comm, EXIT_FAILURE);
        }
      }
    } else {
      if (rank == 0) {
        fprintf(stderr,
                "%s: SR-CG fallback is disabled. %s.\n",
                NSRCGAbortOnFail ? "error" : "warning",
                NSRCGAbortOnFail ? "Abort" : "Continue with the approximate solution");
      }
      if (NSRCGAbortOnFail) {
        MPI_Abort(comm, EXIT_FAILURE);
      }
      info = -(fallback_iter + 1);
    }
  }
#ifdef _DEBUG_STCOPT_CG
  for(int si=0; si<nSmat; ++si){
    fprintf(stderr, "%lg\n", work.x[si]);
  }
#endif

  StopTimer(51);
  StartTimer(52);

  info = SRFinishStep(&set, work.x, info, rank, comm);
  StopTimer(52);
  SRCGRelease(&work);

#ifdef _DEBUG_STCOPT_CG
  fprintf(stderr, "DEBUG in %s (%d): End StochasticOptCG\n", __FILE__, __LINE__);
#endif
  return info;
}

/* Plain and diagonally preconditioned CG share one workspace, iteration
 * and fallback contract. The initial update is zero on both attempts. */
static int SRCGRecurrence(int nSmat, const SRCGWorkspace *work, SRCGProduct product, int scaled) {
  double *x = work->x, *g = work->g, *q = work->q, *d = work->d, *r = work->r;
  const int limit = NSROptCGMaxIter > 0 ? NSROptCGMaxIter : nSmat;
  const double threshold = SRCGThreshold(nSmat);
  /* CG writes every other scratch vector before reading it. Neither
   * attempt changes the packed columns, the moments or the RHS. */
  memset(x, 0, (size_t)nSmat * sizeof(*x));
  if (scaled && !SRCGApplyProduct(nSmat, x, r, work, product)) return -1;
  MVMC_WORK_LOOP(NThread > 1, i, nSmat, "omp parallel for",
    const double rhs = product.rhs_scale * g[i];
    r[i] = scaled ? rhs - r[i] : rhs;
    if (!scaled) d[i] = r[i];
  );
  if (scaled) SRCGPrecondition(nSmat, work->diagonal, r, d);
  double delta = xdot(nSmat, r, d);
  int iter;
  for (iter = 0; iter < limit; ++iter) {
    if (!isfinite(delta)) return -(iter + 1);
    if (fabs(delta) < threshold) break;
    if (!SRCGApplyProduct(nSmat, d, q, work, product)) return -(iter + 1);
    const double dq = xdot(nSmat, d, q);
    const double alpha = SRCGQuotient(delta, dq);
    if (!isfinite(alpha)) return -(iter + 1);
    /* Keep x and the recursive residual together between refreshes. */
    const int refresh = (iter + 1) % 20 == 0;
    MVMC_WORK_LOOP(NThread > 1, i, nSmat, "omp parallel for",
      x[i] += alpha * d[i];
      if (!refresh) r[i] -= alpha * q[i];
    );
    if (refresh) {
      if (!SRCGApplyProduct(nSmat, x, r, work, product)) return -(iter + 1);
      SRCGSubtractProduct(nSmat, work, product.rhs_scale);
    }
    if (scaled) SRCGPrecondition(nSmat, work->diagonal, r, q);
    const double *direction = scaled ? q : r;
    const double next = xdot(nSmat, r, direction);
    const double beta = SRCGQuotient(next, delta);
    if (!isfinite(beta)) return -(iter + 1);
    /* Preserve the historical floating-point order in each mode. */
    delta = scaled ? next : beta * delta;
    MVMC_WORK_LOOP(NThread > 1, i, nSmat, "omp parallel for",
      d[i] = direction[i] + beta * d[i];
    );
  }
  if (iter == limit && (!isfinite(delta) || fabs(delta) >= threshold))
    return limit == INT_MAX ? -INT_MAX : -(limit + 1);
  return iter;
}

static int SRCGIterate(int nSmat, const SRCGWorkspace *work, SRCGProduct product, int scaled) {
  const int status = SRCGRecurrence(nSmat, work, product, scaled);
  /* Restore physical units on every exit, including failures for which
   * the input explicitly permits retaining the partial update. */
  if (product.rhs_scale != 1.0) {
    const double inverse = 1.0 / product.rhs_scale;
    for (int i = 0; i < nSmat; ++i) work->x[i] *= inverse;
  }
  /* The CUDA caller checks the same full product after releasing the
   * device. Check the physical residual here for an independent CPU run. */
#ifdef MVMC_CUDA
  if (product.device) return status;
#endif
  if (product.unit && status >= 0) {
    double residual;
    if (!SRCheckStoredSolve(nSmat, work, product.comm, &residual, 1, scaled))
      return status == INT_MAX ? -INT_MAX : -(status + 1);
  }
  return status;
}

/* Keep the full-width operator for the independent Gram residual check
 * and the diagnostic matrix, even when iterative CG uses panels. */
static void SRCGFullProduct(int n, double *x, double *z, const SRCGWorkspace *work, MPI_Comm comm) {
  SRCGApplyProduct(n, x, z, work, SRCGPlanProduct(n, comm, 0));
}

#ifdef _DEBUG_STCOPT_CG_PRINT_SMAT
static void SRCGPrintMatrix(int nSmat, const SRCGWorkspace *work, MPI_Comm comm) {
  int si, sj;
  const size_t entries = GCCheckedMulSize(nSmat, nSmat);
  double *S = GCCheckedMalloc(GCCheckedMulSize(entries, sizeof(*S)), "CG debug matrix");
  double *xs = GCCheckedMalloc(GCCheckedMulSize(nSmat, sizeof(*xs)), "CG debug vector");
  for (si = 0; si < nSmat; ++si) xs[si] = 0.0;

  for(si=0; si<nSmat; ++si){
    xs[si] = 1.0;
    SRCGFullProduct(nSmat, xs, S+(size_t)si*nSmat, work, comm);
    xs[si] = 0.0;
  }

  for(si=0; si<nSmat; ++si){
  for(sj=0; sj<nSmat; ++sj){
    fprintf(stderr, "%lg ", S[si+(size_t)nSmat*sj]);
  }
  fprintf(stderr, "\n");
  }

  free(xs);
  free(S);
}

#endif

/* Only the in-place rescaling depends on the scalar storage type. */
#define fn_Rescale4SRCG Rescale4SRCG_real
#define OFFSET 1
#else
#define fn_Rescale4SRCG Rescale4SRCG_fcmp
#define OFFSET 2
#endif

static void fn_Rescale4SRCG(MPI_Comm comm) {
  int i, ismp;
  int rank;
  
  const int nPara=NPara;
  const int srOptSize=SROptSize;
  /* The rescale reparametrizes only the Slater block: Para is laid out as
     Proj | RBM | ProjBF | Slater | OptTrans (see SetMemory in setmemory.c).
     RBM/ProjBF/OptTrans parameters enter lnPsi non-linearly or are not
     divided below, so their O columns must not be scaled. */
  const int sltStart = NProj + FlagRBM*NRBM + NProjBF;
  const int sltEnd   = sltStart + NSlater;
  MPI_Comm_rank(comm, &rank);
  if (NProj <= 0 || NProj >= nPara || NSlater <= 0) {
    return;
  }
  #ifdef MVMC_SRCG_REAL
    double *srOptO=SROptOO_real;
    double *srOptHO=SROptHO_real;
    double *srOptOO=SROptOO_real + OFFSET*srOptSize;
    double *srOptO_Store=SROptO_Store_real;
  #else
    double complex *srOptO=SROptOO;
    double complex *srOptHO=SROptHO;
    double complex *srOptOO=SROptOO + OFFSET*srOptSize;
    double complex *srOptO_Store=SROptO_Store;
  #endif

  if (srOptO_Store == NULL) {
    if (rank == 0) {
      #ifdef MVMC_SRCG_REAL
      fprintf(stderr,
              "error: RescaleSmat requested but SROptO_Store_real is not allocated "
              "(NSRCG=%d, NStoreO=%d, AllComplexFlag=%d). "
              "Set NSRCG=1 or NStoreO!=0.\n",
              NSRCG, NStoreO, AllComplexFlag);
      #else
      fprintf(stderr,
              "error: RescaleSmat requested but SROptO_Store is not allocated "
              "(NSRCG=%d, NStoreO=%d, AllComplexFlag=%d). "
              "Set NSRCG=1 or NStoreO!=0.\n",
              NSRCG, NStoreO, AllComplexFlag);
      #endif
    }
    MPI_Abort(comm, EXIT_FAILURE);
  }

  double srOptOO_ProjMax,srOptOO_SlaterMax;
  double rescaleOO_SlaterRatio, rescaleO_SlaterRatio;
  double *r; /* the parameter change */
  
  RequestWorkSpaceDouble(OFFSET*nPara);
  r = GetWorkSpaceDouble(OFFSET*nPara);

  SRCGVariances(r, OFFSET);
#ifdef _DEBUG_STCOPT
  for (int pi = 0; pi < OFFSET * nPara; ++pi)
    fprintf(stderr, "DEBUG in %s (%d): r[%d] = %lf\n", __FILE__, __LINE__, pi, r[pi]);
#endif
  srOptOO_ProjMax   = get_absmax(0,                OFFSET*NProj, r);
  srOptOO_SlaterMax = get_absmax(OFFSET*sltStart, OFFSET*sltEnd, r);
  if(srOptOO_ProjMax < 1e-10 ) {
     ReleaseWorkSpaceDouble();
     return;
  }
  if(srOptOO_SlaterMax < 1e-10 ) {
     srOptOO_SlaterMax = 1e-10 ; 
  }
  rescaleOO_SlaterRatio = srOptOO_ProjMax / srOptOO_SlaterMax ;
  rescaleO_SlaterRatio = sqrt(rescaleOO_SlaterRatio);
  
  #pragma omp parallel for default(shared) private(i)
  #pragma loop noalias
  for(i = OFFSET*sltStart; i < OFFSET*sltEnd; i ++ ) {
     srOptOO[i+OFFSET] *= rescaleOO_SlaterRatio;
     srOptO[i+OFFSET]  *= rescaleO_SlaterRatio;
     srOptHO[i+OFFSET] *= rescaleO_SlaterRatio;
  }

  #pragma omp parallel for default(shared) private(ismp, i)
  #pragma loop noalias
  for(ismp = 0; ismp < NVMCSample; ismp ++ ) {
    for(i = OFFSET*sltStart; i < OFFSET*sltEnd; i ++ ) {
     srOptO_Store[(size_t)ismp * SRRows() + i + OFFSET] *= rescaleO_SlaterRatio;
    }
  }

  #pragma omp parallel for default(shared) private(i)
  #pragma loop noalias
  for(i = 0; i < NSlater; i ++ ) {
    Slater[i] /= rescaleO_SlaterRatio ; 
  } 

  ReleaseWorkSpaceDouble();

  return;
}

#undef fn_Rescale4SRCG
#undef OFFSET
