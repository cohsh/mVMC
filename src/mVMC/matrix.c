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
 * matrix Package (LAPACK and Pfapack)
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "./include/matrix.h"
#include "./include/classic_pfaffian_matrix.h"
#include "./include/small_skew.h"
#include "./include/finite_complex.h"
#include "./include/mvmc_options.h"
#ifndef _SRC_MATRIX
#define _SRC_MATRIX
#include <complex.h>
#include <stdint.h>
#ifdef _OPENMP
#include <omp.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <float.h>
#include "./include/global.h"
#include "workspace.c"
#include "backflow_stable.c"

#define D_PfLimit 1.0e-100

/* A complex division can square a tiny pivot and underflow even though
 * its reciprocal is representable. Normalize uniformly small matrices by
 * a power of two before factoring. Ordinary inputs exit the scan early. */
static int normalizeSmallSkew(double complex *a, int n) {
  double largest = 0.0;
  for (int j = 1; j < n; ++j) {
    for (int i = 0; i < j; ++i) {
      const double complex z = a[(size_t)j * n + i];
      if (!finite_complex(z)) return 0;
      largest = fmax(largest, maxComplexComponent(z));
      if (largest >= sqrt(DBL_MIN)) return 0;
    }
  }
  if (largest == 0) return 0;
  const int shift = -ilogb(largest);
  for (int j = 0; j < n; ++j)
    for (size_t i = (size_t)j*n; i <= (size_t)j*n+j; ++i)
      a[i] = scaleComplex(a[i], shift);
  return shift;
}

/* A full factorization can report a zero separator in an invertible
 * matrix. INFO names only the first zero. Check every paired divisor in
 * the upper tridiagonal before calling the inverse kernel. */
static int fullSkewInverse(int n, int *pivots, int failure,
                           double *a, double *work, double *scratch, double *pf,
                           double complex *z, double complex *zwork,
                           double complex *zscratch, double complex *zpf) {
  int info = 0, count = n*n, one = 1;
  const int shift = z ? normalizeSmallSkew(z, n) : 0;
  if (a) M_DSKTRF("U", "N", &n, a, &n, pivots, scratch, &count, &info);
  else M_ZSKTRF("U", "N", &n, z, &n, pivots, zscratch, &count, &info);
  if (info < 0) return info;
  if (info > 0) {
    for (int i = 0; i < n; i += 2) {
      const size_t k = i + (size_t)(i+1)*n;
      const double complex pivot = a ? a[k] : z[k];
      if (!finite_complex(pivot) || exact_complex_zero(pivot)) return info;
    }
  }

  double real_value;
  double complex value;
  if (a) {
    utu2pfa_d(n, a, n, pivots, &real_value);
    value = real_value;
  } else {
    utu2pfa_z(n, z, n, pivots, &value);
    /* Pf(2^k A) = 2^(k n/2) Pf(A). The workspace bounds n*n by INT_MAX. */
    if (shift) value = scaleComplex(value, -shift * (n/2));
  }
  if (!finite_complex(value)) return failure;
  /* Transpose the skew inverse for row-major storage. The original
   * inverse is 2^k times the inverse of the scaled matrix. */
  /* A paired pivot can have an unrepresentable reciprocal even when
   * factorization succeeds. Check the real inverse during sign conversion. */
  if (a) {
    utu2inv_d(n, a, n, pivots, work, scratch, n);
    int invalid = 0;
#pragma omp simd reduction(|:invalid)
    for (int i = 0; i < count; ++i) {
      a[i] = -a[i];
      invalid |= !isfinite(a[i]);
    }
    if (invalid) return failure;
  } else {
    double complex minus_one = -1;
    utu2inv_z(n, z, n, pivots, zwork, zscratch, n);
    if (shift) {
      for (int i = 0; i < count; ++i) z[i] = -scaleComplex(z[i], shift);
    } else {
      M_ZSCAL(&count, &minus_one, z, &one);
    }
    for (int i = 0; i < count; ++i)
      if (!finite_complex(z[i])) return failure;
  }
  if (a) *pf = creal(value);
  else *zpf = value;
  return 0;
}

int getLWork() {
  char uplo='U', mthd='P';
  int n,lda,lwork,info=0;
  double pfaff;
  int iwork;
  double a;
  double optSize1,optSize2;

  /* ask the optimal size of work */
  n=lda=Nsize;
  lwork=-1;
  M_DGETRI(&n, &a, &lda, &iwork, &optSize1, &lwork, &info);
  lwork=-1;
  M_DSKPFA(&uplo, &mthd, &n, &a, &lda, &pfaff, &iwork, &optSize2, &lwork, &info);

  lwork = (optSize1>optSize2) ? (int)optSize1 : (int)optSize2;
  return lwork;
}

int getLWork_fcmp_dim(const int nDim) {
  char uplo='U', mthd='P';
  int n,lda,lwork,info=0;
  double rwork;
  double complex pfaff;
  int iwork;
  double complex a;
  double complex optSize1,optSize2;

  /* ask the optimal size of work */
  n=lda=nDim;
  lwork=-1;
  M_ZGETRI(&n, &a, &lda, &iwork, &optSize1, &lwork, &info);
  lwork=-1;
  M_ZSKPFA(&uplo, &mthd, &n, &a, &lda, &pfaff, &iwork, &optSize2, &lwork, &rwork, &info);

  lwork = (creal(optSize1)>creal(optSize2)) ? (int)creal(optSize1) : (int)creal(optSize2);
  return lwork;
}

int getLWork_fcmp() {
  return getLWork_fcmp_dim(Nsize);
}

/* Use the same matrix convention for an absolute transition as for a
 * full rebuild. The Slater table has global projection indices. */
static int gatherComponent(const int *idx, const int *spin, int qp,
                           double *a, double complex *z, int *upper_orbitals) {
  const size_t offset = (size_t)qp * Nsite2 * Nsite2;
  return mvmc_gather_projection_matrix(Nsite, Nsize, idx, spin,
      a ? SlaterElm_real + offset : NULL, a,
      z ? SlaterElm + offset : NULL, z, upper_orbitals) == MVMC_PFAFFIAN_STATUS_OK;
}

static int buildComponent(const int *idx, const int *spin, int qp,
                          double *a, double complex *z) {
  return gatherComponent(idx, spin, qp, a, z, NULL);
}

/* A failed inverse alone cannot establish a zero. Confirm it with a
 * value-only factorization, keeping underflow and invalid data distinct.
 * Scratch must be private to this invocation (also inside Green loops). */
static double complex componentValue(const int *idx, const int *spin, int qp,
                                     double *a, double complex *z) {
  MVMCAbsolutePfaffianValueResult result;
  if (!buildComponent(idx, spin, qp, a, z)) return NAN;
  const MVMCPfaffianStatus status = a
      ? mvmc_absolute_pfaffian_real_value(a, Nsize, Nsize, 0, &result)
      : mvmc_absolute_pfaffian_complex_value(z, Nsize, Nsize, 0, &result);
  if (status != MVMC_PFAFFIAN_STATUS_OK) return NAN;
  return mvmc_checked_pfaffian_value(&result);
}

double complex ClassicProposalPfaffian(const int *idx, const int *spin, int qp, int real_mode) {
  const size_t element = real_mode ? sizeof(double) : sizeof(double complex);
  if (Nsize <= 0 || (size_t)Nsize > SIZE_MAX / element / Nsize ||
      qp < 0 || qp >= NQPFull) return NAN;
  void *buffer = malloc(element * Nsize * Nsize);
  if (!buffer) return NAN;
  const double complex value = componentValue(idx, spin, qp,
      real_mode ? buffer : NULL, real_mode ? NULL : buffer);
  free(buffer);
  return value;
}

static int RequireCompleteMeasurement(void) {
  return NVMCCalMode == 0 || (NLanczosMode == 0 && !FlagLanczosGuide);
}

/* Delayed updates can yield a tiny residual at an exact zero, e.g.
 * 1 - a*(1/a). Use the relative loss of digits only to trigger a direct
 * evaluation, never to classify a small but finite amplitude as zero.
 * The buffer belongs to the proposal until the Metropolis decision. */
static int CheckClassicTransition(const int *idx, int start, int end,
                                  double *values, double complex *zvalues) {
  if (!RequireCompleteMeasurement()) return 0;
  int refresh = 0;
  for (int q = 0; q < end - start; ++q) {
    const double old = values ? fabs(PfM_real[q]) : cabs(PfM[q]);
    if (old == 0) {
      /* The proposal kernel already evaluated this term directly. */
      refresh = 1;
      continue;
    }
    const double next = values ? fabs(values[q]) : cabs(zvalues[q]);
    if (isfinite(next) && next > sqrt(DBL_EPSILON) * old) continue;
    const double complex direct = ClassicProposalPfaffian(idx, NULL, start + q, values != NULL);
    if (values) values[q] = creal(direct);
    else zvalues[q] = direct;
    refresh = 1;
  }
  return refresh;
}

static int rebuildProjection(const int *idx, const int *spin, int start, int q, int small,
                             int *pivots, double *work, double *scratch,
                             double *pf, double *inverse,
                             double complex *zwork, double complex *zscratch) {
  const size_t output = (size_t)q * Nsize * Nsize;
  double *matrix = inverse ? inverse + output : NULL;
  double complex *zmatrix = inverse ? NULL : InvM + output;
  /* SKTRF reads only UPLO='U' and overwrites the orbital map with its
   * own pivots. The small pivot transform needs the full input. */
  if (!gatherComponent(idx, spin, start + q, matrix, zmatrix, small ? NULL : pivots))
    return -1;
  if (small && pivotSmallSkew(Nsize, matrix, pf+q)) return 0;
  return fullSkewInverse(Nsize, pivots, q+1, matrix, work, scratch, pf ? pf+q : NULL,
                         zmatrix, zwork, zscratch, zmatrix ? PfM+q : NULL);
}

enum RebuildMode { REQUIRE_INVERSE, ALLOW_SINGULAR, BACKFLOW_FSZ };

static double squareOneNorm(const double *f, int n) {
  double norm = 0;
  for (int j = 0; j < n; ++j) {
    double column = 0;
    for (int i = 0; i < n; ++i) column += fabs(f[(size_t)j * n + i]);
    if (!isfinite(column)) return INFINITY;
    if (column > norm) norm = column;
  }
  return norm;
}

/* If roundoff could cost half the digits, defer to the full skew path.
 * That path also owns the distinction between a zero and underflow. */
static int usableRealInverse(int n, double pf, double norm, const double *inverse,
                             double *worst) {
  const double condition = norm * squareOneNorm(inverse, n);
  if (!isnormal(pf) || !(condition > 0 && condition < 1 / sqrt(DBL_EPSILON))) return 0;
  if (worst && condition > *worst) *worst = condition;
  return 1;
}

/* The mirrored inverse requires both same-spin blocks to vanish.
 * The occupied kernel checks the authoritative triangle exactly. */
static int tryPairDeterminant(const int *idx, int qp, double *f, int *pivots,
                              double *work, double *pf, double *inverse) {
  if (BFStableBuild_real(SlaterElm_real, idx, qp, 0, NULL, NULL, f, pivots) != BF_PF_OK)
    return 0;
  const double norm = squareOneNorm(f, Ne);
  double candidate;
  if (BFStableFactor_real(f, &candidate, inverse, pivots, work, LapackLWork,
                          qp, 0) != BF_PF_OK ||
      !usableRealInverse(Ne, candidate, norm, f, NULL)) return 0;
  *pf = candidate;
  return 1;
}

/* Assign each projection to one worker. Return at the first failure
 * in its increasing subsequence, keeping the original local index. */
static int rebuildProjectionWorker(const int *idx, const int *spin, int start, int end,
                                   int real, enum RebuildMode mode, int try_pair,
                                   int worker, int workers, int *failed) {
  const int square = Nsize * Nsize;
  int *pivots = GetWorkSpaceThreadInt(Nsize);
  double *matrix = real ? GetWorkSpaceThreadDouble(square) : NULL;
  double *work = GetWorkSpaceThreadDouble(LapackLWork);
  double complex *zmatrix = real ? NULL : GetWorkSpaceThreadComplex(square);
  double complex *zwork = real ? NULL : GetWorkSpaceThreadComplex(LapackLWork);
  const int small = real && !spin && Nsize <= 8 &&
      mvmcPairReductionAllowed(NVMCCalMode, NSRCG) && mvmcOptionEnabled("MVMC_SMALL_SKEW");
  int local_error = 0;
  for (size_t index = worker; index < (size_t)(end - start); index += workers) {
    const int q = (int)index;
    if (try_pair && tryPairDeterminant(idx, start + q, matrix, pivots, work,
                                      PfM_real + q, InvM_real + (size_t)q * square))
      continue;
    if (mode == BACKFLOW_FSZ)
      local_error = calculateMAll_BF_fsz_child(idx, spin, start, end, q,
                       zmatrix, pivots, zwork, LapackLWork, work, PfM, InvM);
    else
      local_error = rebuildProjection(idx, spin, start, q, small, pivots, work, matrix,
                        real ? PfM_real : NULL, real ? InvM_real : NULL, zwork, zmatrix);
    if (mode == ALLOW_SINGULAR && local_error >= 0 &&
        (local_error || (real ? PfM_real[q] : PfM[q]) == 0)) {
      /* A successful inverse and a zero product imply underflow.
       * Only a failed inverse can represent a singular component. */
      if (local_error && componentValue(idx, spin, start + q, matrix, zmatrix) == 0) {
        /* An accepted zero has no inverse. Clear the stale factorization. */
        const size_t base = (size_t)q * square;
        if (real) {
          PfM_real[q] = 0;
          memset(InvM_real + base, 0, square * sizeof(*InvM_real));
        } else {
          PfM[q] = 0;
          memset(InvM + base, 0, square * sizeof(*InvM));
        }
        local_error = 0;
      } else if (!local_error) {
        local_error = q + 1;
      }
    }
    if (local_error) {
      *failed = q;
      return local_error;
    }
  }
  return 0;
}

#ifdef MVMC_CUDA
#include "include/cuda_lu.h"

/* Keep the occupied block, determinant sign and inverse layout independent
 * of the LU provider. Each configuration occupies a contiguous run of QPs. */
static int packPairRange(CudaLU *lu, double *norm, int slot, const int *idx,
                         int start, int count, int *rowMap) {
  for (int q = 0; q < count; ++q) {
    double *f = lu->factor + (size_t)(slot + q) * Ne * Ne;
    if (BFStableBuild_real(SlaterElm_real, idx, start + q, 0, NULL, NULL, f, rowMap)
        != BF_PF_OK) return 0;
    norm[slot + q] = squareOneNorm(f, Ne);
  }
  return 1;
}

static int unpackPairRange(const CudaLU *lu, const double *norm, int slot, int count,
                           double *worst) {
  *worst = 1.0;
  for (int q = 0; q < count; ++q) {
    const int k = slot + q;
    if (lu->info[k]) return 0;
    const size_t offset = (size_t)k * Ne * Ne;
    const double pf = BFStablePf_real(lu->factor + offset, lu->pivot + (size_t)k * Ne, Ne);
    const double *f = lu->inverse + offset;
    if (!usableRealInverse(Ne, pf, norm[k], f, worst) ||
        BFStableExpand_real(f, InvM_real + (size_t)q * Nsize * Nsize, Ne) != BF_PF_OK)
      return 0;
    PfM_real[q] = pf;
  }
  return 1;
}
#endif

/* Rebuild independent projections in parallel. No worker inspects another
 * worker's failure flag. Report the same first failing index as an ordered
 * serial pass, including negative LAPACK argument errors. */
static int rebuildProjectionRange(const int *idx, const int *spin,
                                  int start, int end, int real, enum RebuildMode mode) {
  if (start == end) return 0;
  if (Nsize <= 0 || LapackLWork < 0 || Nsize > (INT_MAX - LapackLWork) / Nsize)
    return -1;
  const int square = Nsize * Nsize;
  const int count = end - start;
  const int try_pair = real && !spin && mode == ALLOW_SINGULAR &&
      Ne <= Nsite && LapackLWork >= Ne && mvmcPairReductionAllowed(NVMCCalMode, NSRCG) &&
      mvmcOptionEnabled("MVMC_PAIR_DETERMINANT");
  int first = count, status = 0;
  RequestWorkSpaceThreadInt(Nsize);
  RequestWorkSpaceThreadDouble(LapackLWork + (real ? square : 0));
  if (!real) RequestWorkSpaceThreadComplex(square + LapackLWork);

  if (NThread == 1 || count == 1) {
    status = rebuildProjectionWorker(idx, spin, start, end, real, mode, try_pair, 0, 1, &first);
  } else {
#pragma omp parallel
    {
      int q, worker = 0, workers = 1;
#ifdef _OPENMP
      worker = omp_get_thread_num();
      workers = omp_get_num_threads();
#endif
      const int error = rebuildProjectionWorker(idx, spin, start, end, real, mode, try_pair,
                                                worker, workers, &q);
      if (error) {
#pragma omp critical(mvmc_first_projection_failure)
        {
          if (q < first) {
            first = q;
            status = error;
          }
        }
      }
    }
  }
  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadDouble();
  if (!real) ReleaseWorkSpaceThreadComplex();
  return status;
}

int RebuildCanonicalRange(const int *idx, int start, int end, int real_mode) {
  return rebuildProjectionRange(idx, NULL, start, end, real_mode, ALLOW_SINGULAR);
}

int CalculateMAll_fsz(const int *eleIdx,const int *eleSpn, const int qpStart, const int qpEnd) {
  return rebuildProjectionRange(eleIdx, eleSpn, qpStart, qpEnd, 0, REQUIRE_INVERSE);
}

int calculateMAll_child_fsz(const int *eleIdx,const int *eleSpn, const int qpStart, const int qpEnd, const int qpidx,
    double complex *bufM, int *iwork, double complex *work, int lwork,double *rwork) {
  return rebuildProjection(eleIdx, eleSpn, qpStart, qpidx, 0, iwork,
                           NULL, NULL, NULL, NULL, work, bufM);
}

/* Calculate PfM and InvM from qpidx=qpStart to qpEnd */
int CalculateMAll_fsz_real(const int *eleIdx,const int *eleSpn, const int qpStart, const int qpEnd) {
  return rebuildProjectionRange(eleIdx, eleSpn, qpStart, qpEnd, 1, REQUIRE_INVERSE);
}

int calculateMAll_child_fsz_real(const int *eleIdx,const int *eleSpn, const int qpStart, const int qpEnd, const int qpidx,
    double *bufM, int *iwork, double *work, int lwork) {
  return rebuildProjection(eleIdx, eleSpn, qpStart, qpidx, 0, iwork,
                           work, bufM, PfM_real, InvM_real, NULL, NULL);
}

//==============s fcmp =============//
/* Calculate PfM and InvM from qpidx=qpStart to qpEnd */
int CalculateMAll_fcmp(const int *eleIdx, const int qpStart, const int qpEnd) {
  return CalculateMAll_fsz(eleIdx, NULL, qpStart, qpEnd);
}

int calculateMAll_child_fcmp(const int *eleIdx, const int qpStart, const int qpEnd, const int qpidx,
    double complex *bufM, int *iwork, double complex *work, int lwork,double *rwork) {
  return rebuildProjection(eleIdx, NULL, qpStart, qpidx, 0, iwork,
                           NULL, NULL, NULL, NULL, work, bufM);
}

int CalculateMAll_BF_fsz(const int *eleIdx, const int *eleSpn, int qpStart, int qpEnd) {
  return rebuildProjectionRange(eleIdx, eleSpn, qpStart, qpEnd, 0, BACKFLOW_FSZ);
}

int CalculatePfM_BF_fsz(const int *eleIdx, const int *eleSpn, const int qpStart, const int qpEnd,
    double complex *pfMOut, int *failureDetail) {
  return CalculatePfM_BF_fsz_from(SlaterElmBF, eleIdx, eleSpn, qpStart, qpEnd,
      pfMOut, failureDetail);
}

int CalculatePfM_BF_fsz_from(const double complex *sltElmBF, const int *eleIdx,
    const int *eleSpn, const int qpStart, const int qpEnd,
    double complex *pfMOut, int *failureDetail) {
  const int qpNum = qpEnd-qpStart;
  int qpidx;

  int status = BF_FSZ_PF_OK;
  int detail = 0;

  double complex *myBufM;
  double complex *myWork;
  int *myIWork;
  int myStatus;
  int myDetail;
  double *myRWork;

  RequestWorkSpaceThreadInt(Nsize);
  RequestWorkSpaceThreadComplex(Nsize*Nsize+LapackLWork);
  RequestWorkSpaceThreadDouble(LapackLWork);

#pragma omp parallel default(shared)              \
  private(myIWork,myWork,myRWork,myStatus,myDetail,myBufM)
  {
    myIWork = GetWorkSpaceThreadInt(Nsize);
    myBufM  = GetWorkSpaceThreadComplex(Nsize*Nsize);
    myWork  = GetWorkSpaceThreadComplex(LapackLWork);
    myRWork = GetWorkSpaceThreadDouble(LapackLWork);

#pragma omp for private(qpidx)
    for(qpidx=0;qpidx<qpNum;qpidx++) {
      myDetail = 0;
      myStatus = calculatePfM_BF_fsz_child_from(sltElmBF, eleIdx, eleSpn,
          qpStart, qpidx, myBufM, myIWork, myWork, LapackLWork, myRWork,
          pfMOut, &myDetail);
      if(myStatus!=BF_FSZ_PF_OK) {
#pragma omp critical
        {
          if(myStatus > status) {
            status = myStatus;
            detail = myDetail;
          }
        }
      }
    }
  }

  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadComplex();
  ReleaseWorkSpaceThreadDouble();
  if(failureDetail != NULL) *failureDetail = detail;
  return status;
}

int CalculatePfM_BF_fsz_from_workspace(const double complex *sltElmBF,
    const int *eleIdx, const int *eleSpn, const int qpStart, const int qpEnd,
    double complex *pfMOut, int *failureDetail, double complex *bufM,
    int *iwork, double complex *work, int lwork, double *rwork) {
  if(qpStart == qpEnd && qpStart >= 0 && qpEnd <= NQPFull) {
    if(failureDetail != NULL) *failureDetail = 0;
    return BF_FSZ_PF_OK;
  }
  return CalculatePfM_BF_from_workspace(sltElmBF, eleIdx, eleSpn, qpStart,
      qpEnd, pfMOut, failureDetail, bufM, iwork, work, lwork, rwork);
}

int CalculatePfM_BF_from_workspace(const double complex *sltElmBF,
    const int *eleIdx, const int *eleSpn, int qpStart, int qpEnd,
    double complex *pfMOut, int *failureDetail, double complex *bufM,
    int *iwork, double complex *work, int lwork, double *rwork) {
  int qpNum;
  int qpidx;
  int status = BF_PF_OK;
  int detail = 0;

  if(failureDetail != NULL) *failureDetail = 0;
  if(sltElmBF == NULL || eleIdx == NULL || eleSpn == NULL || pfMOut == NULL
     || bufM == NULL || iwork == NULL || work == NULL || rwork == NULL
     || qpStart < 0 || qpStart >= qpEnd || qpEnd > NQPFull
     || Nsize <= 0 || Nsite2 <= 0 || lwork < LapackLWork) {
    return BF_PF_INVALID_ARGUMENT;
  }

  qpNum = qpEnd-qpStart;
  for(qpidx=0;qpidx<qpNum;qpidx++) {
    int myDetail = 0;
    int myStatus = calculatePfM_BF_fsz_child_from(sltElmBF, eleIdx, eleSpn,
        qpStart, qpidx, bufM, iwork, work, lwork, rwork, pfMOut, &myDetail);
    if(myStatus > status) {
      status = myStatus;
      detail = myDetail;
    }
  }

  if(failureDetail != NULL) *failureDetail = detail;
  return status;
}

static BF_FSZ_MAllResult BF_FSZ_MAllResultValue(const int status,
    const int stage, const int qpidx, const int lapackInfo) {
  BF_FSZ_MAllResult result;
  result.status = status;
  result.stage = stage;
  result.qpidx = qpidx;
  result.lapackInfo = lapackInfo;
  return result;
}

static BF_FSZ_MAllResult calculateMAll_BF_fsz_child_from(
    const double complex *sltElmBF, const int *eleIdx, const int *eleSpn,
    const int qpStart, const int qpidx, double complex *pfMOut,
    double complex *invMOut, const size_t invMQpStride,
    double complex *bufM, int *iwork, double complex *work,
    int lwork, double *rwork) {
  const int nsize = Nsize;
  const int globalQpidx = qpStart+qpidx;
  const double complex *sltE = sltElmBF
      + (size_t)globalQpidx*(size_t)Nsite2*(size_t)Nsite2;
  double complex *invM = invMOut+(size_t)qpidx*invMQpStride;
  char uplo='U',mthd='P';
  int m=nsize,n=nsize,lda=nsize,info=0;
  int i,j;
  double complex pfaff;

  for(i=0;i<nsize;i++) {
    const int rsi = eleIdx[i]+eleSpn[i]*Nsite;
    const double complex *sltE_i = sltE+(size_t)rsi*(size_t)Nsite2;
    double complex *bufM_i = bufM+(size_t)i*(size_t)nsize;
    for(j=0;j<nsize;j++) {
      const int rsj = eleIdx[j]+eleSpn[j]*Nsite;
      bufM_i[j] = -sltE_i[rsj];
    }
  }
  memcpy(invM,bufM,sizeof(double complex)*(size_t)nsize*(size_t)nsize);

  M_ZSKPFA(&uplo,&mthd,&n,bufM,&lda,&pfaff,iwork,work,&lwork,rwork,&info);
  if(info != 0) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_LAPACK_FAILURE,
        BF_FSZ_MALL_STAGE_PFAFFIAN,globalQpidx,info);
  }
  if(!(isfinite(creal(pfaff)) && isfinite(cimag(pfaff)))) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_NONFINITE,
        BF_FSZ_MALL_STAGE_PFAFFIAN,globalQpidx,0);
  }

  M_ZGETRF(&m,&n,invM,&lda,iwork,&info);
  if(info != 0) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_LAPACK_FAILURE,
        BF_FSZ_MALL_STAGE_GETRF,globalQpidx,info);
  }
  M_ZGETRI(&n,invM,&lda,iwork,work,&lwork,&info);
  if(info != 0) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_LAPACK_FAILURE,
        BF_FSZ_MALL_STAGE_GETRI,globalQpidx,info);
  }
  for(i=0;i<nsize*nsize;i++) {
    invM[i] = -invM[i];
    if(!(isfinite(creal(invM[i])) && isfinite(cimag(invM[i])))) {
      return BF_FSZ_MAllResultValue(BF_FSZ_MALL_NONFINITE,
          BF_FSZ_MALL_STAGE_INVERSE,globalQpidx,0);
    }
  }
  pfMOut[qpidx] = pfaff;
  return BF_FSZ_MAllResultValue(BF_FSZ_MALL_OK,BF_FSZ_MALL_STAGE_NONE,
      globalQpidx,0);
}

BF_FSZ_MAllResult CalculateMAll_BF_fsz_from_workspace(
    const double complex *sltElmBF, const int *eleIdx, const int *eleSpn,
    const int qpStart, const int qpEnd, double complex *pfMOut,
    double complex *invMOut, const size_t invMQpStride,
    double complex *bufM, int *iwork, double complex *work,
    int lwork, double *rwork) {
  const size_t nsizeSquared = (size_t)Nsize*(size_t)Nsize;
  const int qpNum = qpEnd-qpStart;
  int qpidx,i;

  if(qpStart < 0 || qpEnd < qpStart || qpEnd > NQPFull) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_INVALID_ARGUMENT,
        BF_FSZ_MALL_STAGE_NONE,qpStart,0);
  }
  if(qpNum == 0) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_OK,BF_FSZ_MALL_STAGE_NONE,
        qpStart,0);
  }
  if(sltElmBF == NULL || eleIdx == NULL || eleSpn == NULL || pfMOut == NULL
      || invMOut == NULL || bufM == NULL || iwork == NULL || work == NULL
      || rwork == NULL || lwork < Nsize || invMQpStride < nsizeSquared
      || invMQpStride > (size_t)PTRDIFF_MAX
      || (qpNum > 1 && invMQpStride > SIZE_MAX/(size_t)(qpNum-1))) {
    return BF_FSZ_MAllResultValue(BF_FSZ_MALL_INVALID_ARGUMENT,
        BF_FSZ_MALL_STAGE_NONE,qpStart,0);
  }
  for(i=0;i<Nsize;i++) {
    if(eleIdx[i] < 0 || eleIdx[i] >= Nsite
        || (eleSpn[i] != 0 && eleSpn[i] != 1)) {
      return BF_FSZ_MAllResultValue(BF_FSZ_MALL_INVALID_ARGUMENT,
          BF_FSZ_MALL_STAGE_NONE,qpStart,0);
    }
  }
  for(qpidx=0;qpidx<qpNum;qpidx++) {
    const BF_FSZ_MAllResult result = calculateMAll_BF_fsz_child_from(
        sltElmBF,eleIdx,eleSpn,qpStart,qpidx,pfMOut,invMOut,invMQpStride,
        bufM,iwork,work,lwork,rwork);
    if(result.status != BF_FSZ_MALL_OK) return result;
  }
  return BF_FSZ_MAllResultValue(BF_FSZ_MALL_OK,BF_FSZ_MALL_STAGE_NONE,
      qpStart,0);
}

int calculatePfM_BF_fsz_child_from(
       const double complex *sltElmBF,
       const int *eleIdx,
       const int *eleSpn,
       const int qpStart,
       const int qpidx,
       double complex *bufM,
       int *iwork,
       double complex *work,
       int lwork,
       double *rwork,
       double complex *pfMOut,
       int *failureDetail
       )
{
#pragma procedure serial
  int msi,msj;
  int rsi,rsj;

  char uplo='U', mthd='P';
  int n,lda,info=0;
  double complex pfaff;

  const int nsize = Nsize;

  const double complex *sltE = sltElmBF + (qpidx+qpStart)*Nsite2*Nsite2;
  const double complex *sltE_i;

  double complex *bufM_i;

  n=lda=Nsize;

#pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    rsi = eleIdx[msi] + eleSpn[msi]*Nsite;
    bufM_i = bufM + msi*Nsize;
    sltE_i = sltE + rsi*Nsite2;
#pragma loop norecurrence
    for(msj=0;msj<nsize;msj++) {
      rsj = eleIdx[msj] + eleSpn[msj]*Nsite;
      bufM_i[msj] = -sltE_i[rsj];
    }
  }

  M_ZSKPFA(&uplo, &mthd, &n, bufM, &lda, &pfaff, iwork, work, &lwork, rwork, &info);
  if(info!=0) {
    if(failureDetail != NULL) *failureDetail = info;
    return info < 0 ? BF_FSZ_PF_INVALID_ARGUMENT : BF_FSZ_PF_LAPACK_FAILURE;
  }
  if(!(isfinite(creal(pfaff)) && isfinite(cimag(pfaff)))) {
    if(failureDetail != NULL) *failureDetail = qpidx+qpStart;
    return BF_FSZ_PF_NONFINITE;
  }
  pfMOut[qpidx] = pfaff;
  return BF_FSZ_PF_OK;
}

int calculateMAll_BF_fsz_child(
       const int *eleIdx,
       const int *eleSpn,
       const int qpStart,
       const int qpEnd,
       const int qpidx,
       double complex *bufM,
       int *iwork,
       double complex *work,
       int lwork,
       double *rwork,
       double complex *pfM,
       double complex *invMAll
       )
{
#pragma procedure serial
  int msi,msj;
  int rsi,rsj;

  char uplo='U', mthd='P';
  int m,n,lda,nsq,one,info=0;
  double complex pfaff,minus_one;

  const int nsize = Nsize;

  const double complex *sltE = SlaterElmBF + (qpidx+qpStart)*Nsite2*Nsite2;
  const double complex *sltE_i;

  double complex *invM = invMAll + qpidx*Nsize*Nsize;
  double complex *bufM_i;

  (void)qpEnd;

  m=n=lda=Nsize;
  nsq=n*n;
  one=1;
  minus_one=-1.0;

#pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    rsi = eleIdx[msi] + eleSpn[msi]*Nsite;
    bufM_i = bufM + msi*Nsize;
    sltE_i = sltE + rsi*Nsite2;
#pragma loop norecurrence
    for(msj=0;msj<nsize;msj++) {
      rsj = eleIdx[msj] + eleSpn[msj]*Nsite;
      bufM_i[msj] = -sltE_i[rsj];
    }
  }

  for(msi=0;msi<nsize*nsize;msi++) invM[msi] = bufM[msi];

  M_ZSKPFA(&uplo, &mthd, &n, bufM, &lda, &pfaff, iwork, work, &lwork, rwork, &info);

  if(info!=0) return info;
  if(!(isfinite(creal(pfaff)) && isfinite(cimag(pfaff)))) return qpidx+1;
  pfM[qpidx] = pfaff;

  M_ZGETRF(&m, &n, invM, &lda, iwork, &info);
  if(info!=0) return info;
  M_ZGETRI(&n, invM, &lda, iwork, work, &lwork, &info);
  if(info!=0) return info;

  M_ZSCAL(&nsq, &minus_one, invM, &one);

  return info;
}

//==============e fcmp =============//

//==============s real =============//
/* Calculate PfM and InvM from qpidx=qpStart to qpEnd */
int CalculateMAll_real(const int *eleIdx, const int qpStart, const int qpEnd) {
  return CalculateMAll_fsz_real(eleIdx, NULL, qpStart, qpEnd);
}

int calculateMAll_child_real(const int *eleIdx, const int qpStart, const int qpEnd, const int qpidx,
    double *bufM, int *iwork, double *work, int lwork, double* PfM_real, double *InvM_real) {
  return rebuildProjection(eleIdx, NULL, qpStart, qpidx, 0, iwork,
                           work, bufM, PfM_real, InvM_real, NULL, NULL);
}


#endif
