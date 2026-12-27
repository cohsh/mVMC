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
  #define fn_Rescale4SRCG Rescale4SRCG_real
  
  #define fn_StochasticOptCG StochasticOptCG_real
  #define fn_StochasticOptCG_Init StochasticOptCG_Init_real
  #define fn_StochasticOptCG_Main StochasticOptCG_Main_real
  #define fn_operate_by_S operate_by_S_real
  #define fn_print_Smat_stderr print_Smat_stderr_real

  #define CREAL(x) (x)
  #define CIMAG(x) (0.0)

  #define OFFSET (1)
  #define USE_IMAG (0)
#else // MVMC_SRCG_REAL
  #define fn_Rescale4SRCG Rescale4SRCG_fcmp
  
  #define fn_StochasticOptCG StochasticOptCG_fcmp
  #define fn_StochasticOptCG_Init StochasticOptCG_Init_fcmp
  #define fn_StochasticOptCG_Main StochasticOptCG_Main_fcmp
  #define fn_operate_by_S operate_by_S_fcmp
  #define fn_print_Smat_stderr print_Smat_stderr_fcmp

  #define CREAL(x) creal(x)
  #define CIMAG(x) cimag(x)

  #define OFFSET (2)
  #define USE_IMAG (1)
#endif

int fn_StochasticOptCG(MPI_Comm comm);
void fn_StochasticOptCG_Init(const int nSmat, int *const smatToParaIdx, const SRCGWorkspace *work);
int fn_StochasticOptCG_Main(int nSmat, const SRCGWorkspace *work, MPI_Comm comm, int scaled);
int fn_operate_by_S(const int nSmat, double *x, double *z, const SRCGWorkspace *work, MPI_Comm comm);
void fn_print_Smat_stderr(const int nSmat, const SRCGWorkspace *work, MPI_Comm comm);
void fn_Rescale4SRCG(MPI_Comm comm);

int fn_StochasticOptCG(MPI_Comm comm) {
  const int nPara=OFFSET*NPara;
  const int srOptSize=SROptSize;
#ifdef MVMC_SRCG_REAL
  const double *srOptO=SROptOO_real;
  const double *srOptOOdiag=SROptOO_real + srOptSize;
#else
  const double complex *srOptO=SROptOO;
  const double complex *srOptOOdiag=SROptOO + 2*srOptSize;
#endif

  double *sDiagElm = GCCheckedMalloc(GCCheckedMulSize(nPara, sizeof(*sDiagElm)),
                                      "CG diagonal");
  int pi, info = 0;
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
  fprintf(stderr, "DEBUG in %s (%d): nPara = %d, srOptSize = %d\n", __FILE__, __LINE__, nPara, srOptSize);
#endif

  StartTimer(50);

  #pragma omp parallel for default(shared) private(pi)
  #pragma loop noalias
  for(pi=0;pi<nPara;pi++) {
    /* calculate diagonal elements of S */
    /* S[pi][pi] = OO[pi+offset][pi+offset] - O[pi+offset] * O[pi+offset]; */
    sDiagElm[pi] = CREAL(srOptOOdiag[pi+OFFSET]) - CREAL(srOptO[pi+OFFSET]) * CREAL(srOptO[pi+OFFSET]);
  }
#ifdef _DEBUG_STCOPT_CG
  for(pi=0;pi<nPara;pi++) {
    fprintf(stderr, "DEBUG in %s (%d): sDiagElm[%d] = %lf\n", __FILE__, __LINE__, pi, sDiagElm[pi]);
  }
#endif

  const SRActiveSet set = SRSelectParameters(sDiagElm, 2 / OFFSET);
  const int nSmat = set.count;
  int *const smatToParaIdx = set.slots;
  free(sDiagElm);
  StopTimer(50);
  if (SRSkipEmpty(&set, rank))
    return SRFinishStep(&set, NULL, 0, rank, comm);
  StartTimer(51);

  const SRCGWorkspace work = SRCGAllocate(nSmat, USE_IMAG);
  fn_StochasticOptCG_Init(nSmat, smatToParaIdx, &work);
  max_iter = (NSROptCGMaxIter > 0 ? NSROptCGMaxIter : nSmat);
  solver_name = useDiagScale ? "CG-diag" : "CG";
  alt_solver_name = useDiagScale ? "CG" : "CG-diag";

#ifdef _DEBUG_STCOPT_CG_PRINT_SMAT
  fn_print_Smat_stderr(nSmat, &work, comm);
  abort();
#endif

  info = fn_StochasticOptCG_Main(nSmat, &work, comm, useDiagScale);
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
      fn_StochasticOptCG_Init(nSmat, smatToParaIdx, &work);
      alt_info = fn_StochasticOptCG_Main(nSmat, &work, comm, !useDiagScale);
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
int fn_StochasticOptCG_Main(int nSmat, const SRCGWorkspace *work, MPI_Comm comm, int scaled) {
  double *x = work->x, *g = work->g, *q = work->q, *d = work->d, *r = work->r;
  const int limit = NSROptCGMaxIter > 0 ? NSROptCGMaxIter : nSmat;
  const double threshold = DSROptCGTol * DSROptCGTol * (double)nSmat * (double)nSmat;
  if (scaled) fn_operate_by_S(nSmat, x, r, work, comm);
#pragma omp parallel for
  for (int i = 0; i < nSmat; ++i) {
    r[i] = scaled ? g[i] - r[i] : g[i];
    if (!scaled) d[i] = r[i];
  }
  if (scaled) SRCGPrecondition(nSmat, work->diagonal, r, d);
  double delta = xdot(nSmat, r, d);
  int iter;
  for (iter = 0; iter < limit; ++iter) {
    if (!isfinite(delta)) return -(iter + 1);
    if (fabs(delta) < threshold) break;
    fn_operate_by_S(nSmat, d, q, work, comm);
    const double dq = xdot(nSmat, d, q);
    const double alpha = SRCGQuotient(delta, dq);
    if (!isfinite(alpha)) return -(iter + 1);
#pragma omp parallel for
    for (int i = 0; i < nSmat; ++i) x[i] += alpha * d[i];

    /* Recompute the residual from the original right-hand side periodically. */
    if ((iter + 1) % 20 == 0) {
      fn_operate_by_S(nSmat, x, r, work, comm);
#pragma omp parallel for
      for (int i = 0; i < nSmat; ++i) r[i] = g[i] - r[i];
    } else {
#pragma omp parallel for
      for (int i = 0; i < nSmat; ++i) r[i] -= alpha * q[i];
    }
    if (scaled) SRCGPrecondition(nSmat, work->diagonal, r, q);
    const double *direction = scaled ? q : r;
    const double next = xdot(nSmat, r, direction);
    const double beta = SRCGQuotient(next, delta);
    if (!isfinite(beta)) return -(iter + 1);
    /* Preserve the historical floating-point order in each mode. */
    delta = scaled ? next : beta * delta;
#pragma omp parallel for
    for (int i = 0; i < nSmat; ++i) d[i] = direction[i] + beta * d[i];
  }
  if (iter == limit && (!isfinite(delta) || fabs(delta) >= threshold))
    return limit == INT_MAX ? -INT_MAX : -(limit + 1);
  return iter;
}

/* calculate  z = S*x */
/* S is the overlap matrix*/
/* S[i][j] = OO[i+1][j+1] - OO[i+1][0] * OO[0][j+1]; */
int fn_operate_by_S(int nSmat, double *x, double *z, const SRCGWorkspace *work, MPI_Comm comm) {
  int info=0;
  int si;
  int incx = 1, incy = 1;
  double coef;
  double one = 1.0, zero = 0.0;
  double invW = 1.0/Wc;
  char transT='T';
  char transN='N';

  double *sdiag = work->diagonal, *stcO = work->mean, *z_local = work->partialSum;
  double *stcOs_real = work->real, *y_real = work->yReal;
#ifndef MVMC_SRCG_REAL
  double *stcOs_imag = work->imag, *y_imag = work->yImag;
#endif

  MPI_Bcast(x, nSmat, MPI_DOUBLE, 0, comm);
  
  StartTimer(53);
  #pragma omp parallel for default(shared) private(si)
  #pragma loop noalias
  for(si=0;si<nSmat;++si) {
    z[si] = 0.0;
    z_local[si] = 0.0;
  }

  // y_real[sample] = sum{si} x[si] * O_real[si][sample]
  M_DGEMV(&transT, &nSmat, &NVMCSample, &one, stcOs_real, &nSmat, x, &incx, &zero, y_real, &incy);
#ifndef MVMC_SRCG_REAL
  // y_imag[sample] = sum{si} x[si] * O_imag[si][sample]
  M_DGEMV(&transT, &nSmat, &NVMCSample, &one, stcOs_imag, &nSmat, x, &incx, &zero, y_imag, &incy);
#endif

  // z_local[si] = sum{sample} O_real[si][sample] * y_real[sample] + O_imag[si][sample] * y_imag[sample]
  M_DGEMV(&transN, &nSmat, &NVMCSample, &one, stcOs_real, &nSmat, y_real, &incx, &zero, z_local, &incy);

#ifndef MVMC_SRCG_REAL
  M_DGEMV(&transN, &nSmat, &NVMCSample, &one, stcOs_imag, &nSmat, y_imag, &incx, &one, z_local, &incy);
#endif

  MPI_Barrier(comm);
  /* compute <OO>*x */
  SafeMpiAllReduce(z_local, z, nSmat, comm);
 
  /* compute <O>*x */
  coef = xdot(nSmat, stcO, x);

  /* y = S*x */
  #pragma omp parallel for default(shared) private(si)
  #pragma loop noalias
  for(si=0;si<nSmat;++si) {
    z[si] = invW*z[si] - coef*stcO[si];
    /* modify diagonal elements */
    // z[si] += DSROptStaDel * x[si];

    z[si] += sdiag[si]*DSROptStaDel*x[si];
  }

  StopTimer(53);

  return info;
}

void fn_StochasticOptCG_Init(const int nSmat, int *const smatToParaIdx, const SRCGWorkspace *work) {
  const double dt = 2.0*DSROptStepDt;
  int si,pi;

  double *g = work->g, *sdiag = work->diagonal, *stcO = work->mean;

#ifdef MVMC_SRCG_REAL
  const double *srOptO=SROptOO_real;
  const double *srOptOOdiag=SROptOO_real + SROptSize;
  const double *srOptO_Store = SROptO_Store_real;
  const double *srOptHO=SROptHO_real;
#else
  const double complex *srOptO=SROptOO;
  const double complex *srOptOOdiag=SROptOO + 2*SROptSize;
  const double complex *srOptO_Store = SROptO_Store;
  const double complex *srOptHO=SROptHO;
#endif
  const double srOptHO_0 = CREAL(srOptHO[0]);

#ifdef _DEBUG_STCOPT_CG
  fprintf(stderr, "DEBUG in %s (%d): Start stcOptCG_Init\n", __FILE__, __LINE__);
#endif
  
  /* Clear the complete workspace when retrying with the alternate solver. */
#pragma omp parallel for
  for (size_t k = 0; k < work->count; ++k) work->x[k] = 0.0;
#pragma omp parallel for
  for (int sample = 0; sample < NVMCSample; ++sample) {
    const size_t column = (size_t)sample * nSmat;
    const size_t offset = (size_t)sample * SRRows();
    for (int k = 0; k < nSmat; ++k) {
      const size_t index = offset + smatToParaIdx[k] + OFFSET;
      work->real[column + k] = CREAL(srOptO_Store[index]);
#ifndef MVMC_SRCG_REAL
      work->imag[column + k] = CIMAG(srOptO_Store[index]);
#endif
    }
  }

  /* calculate the energy gradient * (-dt) */
  /* energy gradient = 2.0*( HO[i+1] - H * O[i+1]) */
  #pragma omp parallel for default(shared) private(si,pi)
  #pragma loop noalias
  for(si=0;si<nSmat;++si) {
    pi = smatToParaIdx[si];
    
    stcO[si] = CREAL(srOptO[pi+OFFSET]);
    g[si] = -dt*(CREAL(srOptHO[pi+OFFSET]) - srOptHO_0 * CREAL(srOptO[pi+OFFSET]));

    sdiag[si] = CREAL(srOptOOdiag[pi+OFFSET]) - CREAL(srOptO[pi+OFFSET]) * CREAL(srOptO[pi+OFFSET]);
  }

#ifdef _DEBUG_STCOPT_CG
  for(int i=0; i<nSmat; ++i){
    fprintf(stderr, "%lg\n", g[i]);
  }

  fprintf(stderr, "DEBUG in %s (%d): End stcOptCG_Init\n", __FILE__, __LINE__);
#endif

  return;
}

void fn_print_Smat_stderr(const int nSmat, const SRCGWorkspace *work, MPI_Comm comm){
  int si, sj;
  const size_t entries = GCCheckedMulSize(nSmat, nSmat);
  double *S = GCCheckedMalloc(GCCheckedMulSize(entries, sizeof(*S)), "CG debug matrix");
  double *xs = GCCheckedMalloc(GCCheckedMulSize(nSmat, sizeof(*xs)), "CG debug vector");
  for (si = 0; si < nSmat; ++si) xs[si] = 0.0;

  for(si=0; si<nSmat; ++si){
    xs[si] = 1.0;
    fn_operate_by_S(nSmat, xs, S+(size_t)si*nSmat, work, comm);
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

void fn_Rescale4SRCG(MPI_Comm comm) {
  int i, ismp;
  int pi; /* index for variational parameters */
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

  #pragma omp parallel for default(shared) private(pi)
  #pragma loop noalias
  for(pi=0;pi<OFFSET*nPara;pi++) {
    /* r[i] is temporarily used for diagonal elements of S */
    /* S[i][i] = OO[pi+1][pi+1] - OO[0][pi+1] * OO[0][pi+1]; */
    r[pi]   = CREAL(srOptOO[pi+OFFSET]) - CREAL(srOptO[pi+OFFSET]) * CREAL(srOptO[pi+OFFSET]);
#ifdef _DEBUG_STCOPT
  fprintf(stderr, "DEBUG in %s (%d): r[%d] = %lf\n", __FILE__, __LINE__, pi, r[pi]);
#endif
  }	
  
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

#undef fn_StochasticOptCG
#undef fn_StochasticOptCG_Init
#undef fn_StochasticOptCG_Main
#undef fn_operate_by_S
#undef fn_print_Smat_stderr

#undef CREAL
#undef CIMAG
#undef OFFSET
#undef USE_IMAG
