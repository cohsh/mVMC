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
/*-------------------------------------------------------------
 * Variational Monte Carlo
 * Stochastic Reconfiguration method by PDPOSV
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/

#include "stcopt_pdposv.h"
#ifndef _SRC_STCOPT_PDPOSV
#define _SRC_STCOPT_PDPOSV

/* An empty ScaLAPACK block still needs an addressable element. */
static int SRLocalSize(int rows, int columns) {
  const size_t count = GCCheckedMulSize((size_t)rows, (size_t)columns);
  return GCCheckedSizeToInt(count ? count : 1, "local SR block");
}

static int SRLocalWorkspace(int matrix, int vector, int global, int copies) {
  const size_t block = GCCheckedAddSize((size_t)matrix, (size_t)vector);
  return GCCheckedSizeToInt(GCCheckedAddSize(GCCheckedMulSize(block, copies),
                                             (size_t)global),
                            "distributed SR workspace");
}

/* Build the local block in the same parameter ordering as the serial
 * solver. The eigensolver uses an additive shift and applies the step size
 * later, during the back transformation. */
static void SRBuildLocalBlock(double *s, double *g, double *x, int rows,
    int columns, int has_rhs, const int *row_slot, const int *column_slot) {
#pragma omp parallel for
  for (int ic = 0; ic < columns; ++ic) {
    const int pj = column_slot[ic];
    for (int ir = 0; ir < rows; ++ir) {
      const int pi = row_slot[ir];
      const size_t index = ir + (size_t)ic * rows;
      if (x == NULL) {
        s[index] = SRDirectMatrix(pi, pj);
      } else {
        s[index] = SRDirectCovariance(pi, pj);
        if (pi == pj) s[index] += 0.1;
      }
    }
  }
  if (has_rhs) {
#pragma omp parallel for
    for (int ir = 0; ir < rows; ++ir) {
      g[ir] = SRDirectRHS(row_slot[ir], x ? 1.0 : -DSROptStepDt);
      if (x) x[ir] = 0.0;
    }
  }
}

/* The matrix and right-hand side share the block-cyclic row layout. */
typedef struct {
  int rank, context, myRow, myColumn;
  int rows, columns, rhsRows;
  int descS[9], descG[9], descZ[9], descX[9];
  int *irToSmatIdx;
  double *s, *g, *w, *z, *x;
} SRDistribution;

enum { SRBlockSize = 64 };

static int SRDescribeBlock(SRDistribution *dist, int n, int width,
                           int processColumns, int *columns,
                           int *descriptor, int *second) {
  int block = SRBlockSize, source = 0, info;
  *columns = M_NUMROC(&width, &block, &dist->myColumn, &source, &processColumns);
  int leading = dist->rows > 0 ? dist->rows : 1;
  int *descriptors[] = {descriptor, second};
  for (int i = 0; i < (second ? 2 : 1); ++i) {
    M_DESCINIT(descriptors[i], &n, &width, &block, &block, &source, &source,
               &dist->context, &leading, &info);
    if (info != 0) {
      fprintf(stderr, "Error: invalid SR descriptor on rank %d (info=%d).\n",
              dist->rank, info);
      MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }
  }
  return SRLocalSize(dist->rows, *columns);
}

static void SRMapSlots(int count, int processes, int coordinate,
                       const int *smatToParaIdx, int *slots, int *global) {
#pragma omp parallel for
  for (int i = 0; i < count; ++i) {
    const int block = (i / SRBlockSize) * processes + coordinate;
    const int index = block * SRBlockSize + i % SRBlockSize;
    if (global) global[i] = index;
    slots[i] = smatToParaIdx[index];
  }
}

static void SRPrepareDistribution(SRDistribution *dist, MPI_Comm comm, int n,
                                  const int *smatToParaIdx, int diagonalize) {
  int size, dims[2] = {0, 0};
  char order = 'R';
  /* Keep the original timer boundaries of the two solvers. */
  if (!diagonalize) StartTimer(55);
  MPI_Comm_rank(comm, &dist->rank);
  MPI_Comm_size(comm, &size);
  MPI_Dims_create(size, 2, dims);
  if (diagonalize) StartTimer(55);
  dist->context = Csys2blacs_handle(comm);
  Cblacs_gridinit(&dist->context, &order, dims[0], dims[1]);
  Cblacs_gridinfo(dist->context, &dims[0], &dims[1], &dist->myRow, &dist->myColumn);

  int block = SRBlockSize, source = 0, rhsColumns;
  dist->rows = M_NUMROC(&n, &block, &dist->myRow, &source, &dims[0]);
  const int sSize = SRDescribeBlock(dist, n, n, dims[1], &dist->columns,
                                    dist->descS, diagonalize ? dist->descZ : NULL);
  const int gSize = SRDescribeBlock(dist, n, 1, dims[1], &rhsColumns,
                                    dist->descG, diagonalize ? dist->descX : NULL);
  dist->rhsRows = rhsColumns > 0 ? dist->rows : 0;
  RequestWorkSpaceDouble(SRLocalWorkspace(sSize, gSize, n, diagonalize ? 2 : 1));
  dist->s = GetWorkSpaceDouble(sSize);
  dist->z = diagonalize ? GetWorkSpaceDouble(sSize) : NULL;
  dist->g = GetWorkSpaceDouble(gSize);
  dist->x = diagonalize ? GetWorkSpaceDouble(gSize) : NULL;
  dist->w = GetWorkSpaceDouble(n);

  const size_t count = GCCheckedAddSize(GCCheckedMulSize(2, dist->rows), dist->columns);
  RequestWorkSpaceInt(GCCheckedSizeToInt(count, "distributed SR index tables"));
  dist->irToSmatIdx = GetWorkSpaceInt(dist->rows);
  int *rowSlots = GetWorkSpaceInt(dist->rows);
  int *columnSlots = GetWorkSpaceInt(dist->columns);
  SRMapSlots(dist->rows, dims[0], dist->myRow, smatToParaIdx, rowSlots, dist->irToSmatIdx);
  SRMapSlots(dist->columns, dims[1], dist->myColumn, smatToParaIdx, columnSlots, NULL);
  StopTimer(55);
  StartTimer(56);
  SRBuildLocalBlock(dist->s, dist->g, dist->x, dist->rows, dist->columns,
                    rhsColumns > 0, rowSlots, columnSlots);
  StopTimer(56);
}

/* Only the first process column owns the distributed vector. */
static void SRGatherSolution(const SRDistribution *dist, MPI_Comm comm,
                             MPI_Comm *column, int n, double *r) {
  MPI_Comm_split(comm, dist->myColumn, dist->myRow, column);
  for (int i = 0; i < n; ++i) dist->w[i] = 0.0;
  if (dist->myColumn == 0) {
#pragma omp parallel for
    for (int i = 0; i < dist->rhsRows; ++i)
      dist->w[dist->irToSmatIdx[i]] = dist->g[i];
    SafeMpiReduce(dist->w, r, n, *column);
  }
}

static void SRReleaseDistribution(const SRDistribution *dist, MPI_Comm *column) {
  ReleaseWorkSpaceInt();
  ReleaseWorkSpaceDouble();
  if (column) MPI_Comm_free(column);
  Cblacs_gridexit(dist->context);
}

/* Calculate the parameter change and gather it on rank zero. */
int stcOptMain(double *r, const int nSmat, const int *smatToParaIdx, MPI_Comm comm) {
  MPI_Comm comm_col;
  SRDistribution dist;
  SRPrepareDistribution(&dist, comm, nSmat, smatToParaIdx, 0);
  int info;
#ifdef _DEBUG_STCOPT
  fprintf(stderr, "g:\n");
  for (int ir = 0; ir < dist.rhsRows; ++ir)
    fprintf(stderr, "%lg\n", dist.g[ir]);
  fprintf(stderr, "S:\n");
  for (int ic = 0; ic < dist.columns; ++ic) {
    for (int ir = 0; ir < dist.rows; ++ir)
      fprintf(stderr, "%lg ", dist.s[ir + (size_t)ic * dist.rows]);
    fprintf(stderr, "\n");
  }
#endif
  StartTimer(57);
  const int one = 1;
  M_PDPOSV("U", &nSmat, &one, dist.s, &one, &one, dist.descS,
           dist.g, &one, &one, dist.descG, &info);
  if (info != 0) {
    if (dist.rank == 0) fprintf(stderr, "error: PDPOSV info=%d\n", info);
    SRReleaseDistribution(&dist, NULL);
    return info;
  }
  StopTimer(57);
  StartTimer(58);
  SRGatherSolution(&dist, comm, &comm_col, nSmat, r);
  StopTimer(58);
#ifdef _DEBUG_STCOPT
  fprintf(stderr, "r:\n");
  for (int si = 0; si < nSmat; ++si) fprintf(stderr, "%lg\n", r[si]);
#endif
  SRReleaseDistribution(&dist, &comm_col);
  return info;
}

int StochasticOptDiag(MPI_Comm comm) {
  const int nPara=NPara;

  double *r; /* the parameter change */
  int nSmat;
  int smatToParaIdx[2*NPara];

  int optNum=0;//cutNum=0
  //double sDiag,sDiagMax,sDiagMin;
  //double diagCutThreshold;

  int si; /* index for matrix S */
  int pi; /* index for variational parameters */

  //double rmax;
  //int simax;
  int info=0;

  double complex *para=Para;

  int rank,size;
  MPI_Comm_rank(comm,&rank);
  MPI_Comm_size(comm,&size);

  StartTimer(50);

  si = 0;
  //  for(pi=0;pi<nPara;pi++) {
  for(pi=0;pi<2*nPara;pi++) {
    if(OptFlag[pi]!=1) { /* fixed by OptFlag */
      optNum++;
      continue;
    }else{
      smatToParaIdx[si] = pi;
      si += 1;
    }
  }
  nSmat = si;
  for(si=nSmat;si<2*nPara;si++) {
    smatToParaIdx[si] = -1;
  }

  r  = (double*)malloc(sizeof(double)*nSmat);

  StopTimer(50);
  StartTimer(51);

  info = stcOptMainDiag(r,nSmat,smatToParaIdx,comm, optNum);
  /*
  for(pi=0;pi<nSmat;pi++) {
    printf("DEBUG: pi=%d r= %lf \n",pi,r[pi]);
  }
  */
  StopTimer(51);
  StartTimer(52);

  /* update variatonal parameters */
  if(info==0 && rank==0) {
    /* Complex real/imag entries may map to the same Para element. */
    for(si=0;si<nSmat;si++) {
      pi = smatToParaIdx[si];
//      para[pi] += r[si];
      if(pi%2==0){
        para[pi/2]     += r[si];  // real
      }else{
        para[(pi-1)/2] += r[si]*I; // imag
      }

    }
  }

  StopTimer(52);
  free(r);
  return info;
}

/* calculate the parameter change r from SOpt */
int stcOptMainDiag(double *const r, int const nSmat, int *const smatToParaIdx,
               MPI_Comm comm, int const optNum) {
  MPI_Comm comm_col;
  SRDistribution dist;
  int m, n;
  /* for PDSYEVD */
  char jobz,uplo;
  int lwork, liwork, is, js, iz, jz;
  double workSize; int iworkSize;
  double *work;
  int *iwork;

  /* for truncation */
  double eigenMax,eigenMin,eigenCut;
  int cutIdx=0;

  /* for PDGEMV */
  char trans;
  double alpha, beta;
  int ig, jg, ix, jx, incg, incx;

  int info;
  const double dSROptStepDt = DSROptStepDt;
  const double dSROptRedCut = DSROptRedCut;

  int si, ir;
  double rmax;
  int imax;
  SRPrepareDistribution(&dist, comm, nSmat, smatToParaIdx, 1);
  const int rank = dist.rank;
  double *s = dist.s, *z = dist.z, *g = dist.g, *x = dist.x, *w = dist.w;
  int *descs = dist.descS, *descz = dist.descZ, *descg = dist.descG, *descx = dist.descX;
  StartTimer(57);

  /***** diagonalize the matrix s by PDSYEVD *****/
  jobz='V'; uplo='U'; n=nSmat; is=1; js=1; iz=1; jz=1;
  /* ask optimal size of workspace */
  lwork=-1; liwork=1; work=&workSize; iwork=&iworkSize;
  M_PDSYEVD(&jobz, &uplo, &n, s, &is, &js, descs, w, z, &iz, &jz, descz,
            work, &lwork, iwork, &liwork, &info);
  lwork=(int)work[0]; liwork=iwork[0];
  /* allocate memory for workspace */
  
  work  = (double*)malloc(sizeof(double)*lwork);
  iwork = (int*)malloc(sizeof(int)*liwork);
  /* diagonalization */
  M_PDSYEVD(&jobz, &uplo, &n, s, &is, &js, descs, w, z, &iz, &jz, descz,
            work, &lwork, iwork, &liwork, &info);
  /* free memory for work space */
  free(work);
  free(iwork);
  /* error handle */
  if(info!=0) {
    if(rank==0) fprintf(stderr,"error: PDSYEVD info=%d\n",info);
    SRReleaseDistribution(&dist, NULL);
    return info;
  }
  /* end of diagonalization */

  StopTimer(57);

  /***** calculate index for truncation *****/
  eigenMax=w[nSmat-1]; eigenMin=w[0]; /* eigenvalues are ascending order */
  eigenCut=eigenMax*dSROptRedCut;
  for(si=0;si<nSmat;++si){
    if( w[si] > eigenCut){
      cutIdx=si; /* w[si] will be truncated if si<cutIdx */
      break;
    }
  }

  /***** calculate x=(U^T)*g *****/
  trans='T'; m = n = nSmat;
  alpha=1.0; beta=0.0; incx = incg = 1;
  is = js = ig = jg = ix = jx = 1;
  /* x = alpha*(z^T)*g + beta*x */
  M_PDGEMV(&trans, &m, &n, &alpha, z, &iz, &jz, descz,
           g, &ig, &jg, descg, &incg, &beta,
           x, &ix, &jx, descx, &incx);
  
  /***** multiply the inverse of eigenvalues by the vector x *****/
  /* x = (Lambda^(-1))*(U^T)*g */
  #pragma omp parallel for default(shared) private(ir,si)
  for(ir=0;ir<dist.rhsRows;ir++) {
    si = dist.irToSmatIdx[ir]; /* global row index */
    if(si<cutIdx) {
      x[ir] = 0.0; /* truncated part */
    } else {
      x[ir] /= w[si]; /* now x_i = sum_l (1/w_i)*U_{li}*g{l} */
    }
  }

  /***** calculate U*x *****/
  trans='N';
  alpha = -dSROptStepDt; beta=0.0;
  /* g = alpha*z*x + beta*g = -dt*U*x */
  M_PDGEMV(&trans, &m, &n, &alpha, z, &iz, &jz, descz,
           x, &ix, &jx, descx, &incx, &beta,
           g, &ig, &jg, descg, &incg);
  SRGatherSolution(&dist, comm, &comm_col, nSmat, r);

  /*** print zqp_SRinfo.dat ***/
  if(rank==0) {
    rmax = r[0]; imax=0;;
    for(si=0;si<nSmat;si++) {
      if(fabs(rmax) < fabs(r[si])) {
        rmax = r[si]; imax=si;
      }
    }
    fprintf(FileSRinfo, "%5d %5d %5d %5d % .5e % .5e % .5e %5d\n",NPara,nSmat,optNum,cutIdx,
            eigenMax,eigenMin,rmax,smatToParaIdx[imax]);
  }

  /*** check inf and nan ***/
  if(rank==0) {
    for(si=0;si<nSmat;si++) {
      if( !isfinite(r[si]) ) {
        fprintf(stderr, "StcOpt: r[%d]=%.10lf\n",si,r[si]);
        return 1;
      }
    }
  }

  SRReleaseDistribution(&dist, &comm_col);
  return info;
}
#endif
