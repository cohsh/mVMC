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
 * calculate weighted averages of physical quantities
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "finite_complex.h"
#include <complex.h>
#include <stdint.h>
#include "global.h"
#include "backflow.h"
#include "average.h"
#include "physcal_lanczos2.h"
#include "near_zero_guide.h"
#ifndef _SRC_AVERAGE
#define _SRC_AVERAGE

void weightAverageReduce_fcmp(int n, double complex *vec, MPI_Comm comm);
void weightAverageReduce_real(int n, double *vec, MPI_Comm comm);

static size_t CheckPowerLanczosSupport(MPI_Comm comm) {
  PowerLanczosSupportDiagnostic diagnostic;
  PowerLanczosSupportStatus supportStatus = POWER_LANCZOS_SUPPORT_INVALID;
  Lanczos2SolveStatus outputStatus = LANCZOS2_SOLVE_OK;
  double *reduced = PowerLanczosSupportSampleData;
  size_t analyzedCapacity = (size_t)PowerLanczosSupportSampleCapacity;
  const int count =
      PowerLanczosSupportSampleCapacity *
      POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH;
  int statusCode = POWER_LANCZOS_SUPPORT_INVALID;
  int rank = 0;
  int size = 1;
  MPI_Comm_rank(comm,&rank);
  MPI_Comm_size(comm,&size);
  if(size>1) {
    /*
     * Each rank stores only its local NVMCSample rows.  A root-only gather
     * preserves the previous rank-major sample order without replicating a
     * world-sized audit buffer, or its reduction buffer, on every rank.
     */
    if(analyzedCapacity > SIZE_MAX / (size_t)size) {
      if(rank == 0) {
        fprintf(stderr,
                "Error: power-Lanczos gathered support capacity is too "
                "large.\n");
      }
      MPI_Abort(comm,EXIT_FAILURE);
    }
    analyzedCapacity *= (size_t)size;
    if(rank == 0) {
      if(analyzedCapacity >
             SIZE_MAX / POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH ||
         analyzedCapacity * POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH >
             SIZE_MAX / sizeof(double)) {
        fprintf(stderr,
                "Error: power-Lanczos gathered support buffer is too "
                "large.\n");
        MPI_Abort(comm,EXIT_FAILURE);
      }
      reduced = (double*)malloc(
          analyzedCapacity * POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH *
          sizeof(double));
      if(reduced == NULL) {
        fprintf(stderr,
                "Error: failed to allocate power-Lanczos support gather "
                "buffer.\n");
        MPI_Abort(comm,EXIT_FAILURE);
      }
    }
#ifdef _mpi_use
    MPI_Gather(PowerLanczosSupportSampleData,count,MPI_DOUBLE,
               reduced,count,MPI_DOUBLE,0,comm);
#endif
  }
  if(rank == 0) {
    supportStatus = AnalyzePowerLanczosSupport(
        reduced,analyzedCapacity,
        NLanczosStep==2,&diagnostic);
    outputStatus = WritePowerLanczosSupportDiagnostic(
        FileLSSupport,NLanczosStep,NLanczosSupportMode,&diagnostic);
    if(outputStatus != LANCZOS2_SOLVE_OK) {
      fprintf(stderr,
              "Error: power-Lanczos support diagnostic output failed: %s.\n",
              Lanczos2SolveError(outputStatus));
      supportStatus = POWER_LANCZOS_SUPPORT_INVALID;
    }
    statusCode = (int)supportStatus;
    if(supportStatus != POWER_LANCZOS_SUPPORT_PASS) {
      fprintf(stderr,
              "%s: power-Lanczos support %s: "
              "M02-M11=(%.6e,%.6e), score=%.6e, "
              "M03-M12=(%.6e,%.6e), score=%.6e, samples=%zu.\n",
              NLanczosSupportMode == 0 ? "Error" : "Warning",
              PowerLanczosSupportStatusName(supportStatus),
              creal(diagnostic.delta2),cimag(diagnostic.delta2),
              diagnostic.score2,creal(diagnostic.delta3),
              cimag(diagnostic.delta3),diagnostic.score3,
              diagnostic.sampleCount);
    }
  }
#ifdef _mpi_use
  MPI_Bcast(&statusCode,1,MPI_INT,0,comm);
#endif
  if(size>1 && rank == 0) free(reduced);
  if(NLanczosSupportMode == 0 &&
     statusCode != POWER_LANCZOS_SUPPORT_PASS) {
    MPI_Abort(comm,EXIT_FAILURE);
  }
  return rank == 0 ? diagnostic.sampleCount : 0;
}


/* Weight sums are global. A rank with no samples contributes zeros. */
static void invalidAverage(MPI_Comm comm, const char *what) {
  int rank;
  MPI_Comm_rank(comm, &rank);
  if (rank == 0)
    fprintf(stderr, "Error: invalid %s. No result will be written.\n", what);
  BFAbortAfterDiagnostic(comm);
}

void WeightAverageWE(MPI_Comm comm) {
  const int n = FlagGrandCanonical ? 7 : 5;
  double complex local[7] = {Wc, Etot, Etot2, Sztot, Sztot2, Ntot, Ntot2};
  double complex total[7];
  double complex *values = local;
  int size;
  MPI_Comm_size(comm, &size);
  if (size > 1) {
    SafeMpiAllReduce_fcmp(local, total, n, comm);
    values = total;
  }

  Wc = values[0];
  if (!isfinite(creal(Wc)) || creal(Wc) <= 0.0 || cimag(Wc) != 0.0)
    invalidAverage(comm, "total measurement weight");
  const double complex invW = 1.0 / Wc;
  for (int i = 1; i < n; ++i) {
    values[i] *= invW;
    if (!finite_complex(values[i]))
      invalidAverage(comm, "normalized measurement moment");
  }
  Etot = values[1];
  Etot2 = values[2];
  Sztot = values[3];
  Sztot2 = values[4];
  if (FlagGrandCanonical) {
    Ntot = values[5];
    Ntot2 = values[6];
  }
}

/* A dense retry needs only OO. HO was normalized before selecting
 * the active map. Limit temporary storage to one MPI chunk. */
static void SRReduceMoments(size_t count, MPI_Comm comm) {
  const int real = AllComplexFlag == 0;
  const double invW = 1.0 / Wc;
  int size, invalid = 0;
  MPI_Comm_size(comm, &size);
  const size_t chunk = size > 1 && count > D_MpiSendMax ? D_MpiSendMax : count;
  double *sum = NULL;
  double complex *zsum = NULL;
  if (size > 1) {
    if (real) {
      RequestWorkSpaceDouble((int)chunk);
      sum = GetWorkSpaceDouble((int)chunk);
    } else {
      RequestWorkSpaceComplex((int)chunk);
      zsum = GetWorkSpaceComplex((int)chunk);
    }
  }
  for (size_t first = 0; first < count; first += chunk) {
    const size_t n = count - first < chunk ? count - first : chunk;
    if (size > 1) {
      if (real) SafeMpiAllReduce(SROptOO_real + first, sum, (int)n, comm);
      else SafeMpiAllReduce_fcmp(SROptOO + first, zsum, (int)n, comm);
    } else if (real) sum = SROptOO_real;
    else zsum = SROptOO;
#pragma omp parallel for reduction(|:invalid)
    for (size_t i = 0; i < n; ++i) {
      if (real) {
        SROptOO_real[first+i] = sum[i] * invW;
        invalid |= !isfinite(SROptOO_real[first+i]);
      } else {
        SROptOO[first+i] = zsum[i] * invW;
        invalid |= !finite_complex(SROptOO[first+i]);
      }
    }
  }
  if (size > 1) {
    if (real) ReleaseWorkSpaceDouble();
    else ReleaseWorkSpaceComplex();
  }
  if (invalid) invalidAverage(comm, "normalized SR moment");
}

void WeightAverageSROpt(MPI_Comm comm) {
  SRReduceMoments(SRBufferLayout().moments, comm);
}

/* calculate average of Green functions */
/* Only rank=0 process will have the result */
size_t WeightAverageGreenFunc(MPI_Comm comm) {
  int n;
  double complex *vec;
  double *vec_real;
  /* Green functions */
  /* CisAjs, CisAjsCktAlt and CisAjsCktAltDC */
  //n = NCisAjs+NCisAjsCktAlt+NCisAjsCktAltDC;
  n = NCisAjs+NCisAjsCktAlt+NCisAjsCktAltDC+NTwist;
  vec = PhysCisAjs;
  weightAverageReduce_fcmp(n,vec,comm);

  if (NNBodyG > 0) {
    vec = PhysNBodyG;
    weightAverageReduce_fcmp(NNBodyG,vec,comm);
  }

  if (NAnomalousG > 0) {
    weightAverageReduce_fcmp(NAnomalousG, PhysAnomalousG, comm);
  }

  if(NLanczosMode>0 && NLanczosStep==1){
    /* QQQQ */
    n = NLSHam*NLSHam*NLSHam*NLSHam;
    //if(AllComplexFlag==0 && iFlgOrbitalGeneral==0){
    if(AllComplexFlag==0){
      vec_real=QQQQ_real;
      weightAverageReduce_real(n,vec_real,comm);
    }
    else{
      vec = QQQQ;
      weightAverageReduce_fcmp(n,vec,comm);
    }
    if(NLanczosMode>1){
      /* QCisAjsQ and QCisAjsCktAltQ */
      n = NLSHam*NLSHam*NCisAjs + NLSHam*NLSHam*(NCisAjsCktAltDC+NCisAjsCktAlt);
      if(AllComplexFlag==0){
        vec_real=QCisAjsQ_real;
        weightAverageReduce_real(n,vec_real,comm);
      }
      else{
        vec = QCisAjsQ;
        weightAverageReduce_fcmp(n, vec, comm);
      }
    }
  }
  if(NLanczosMode>0 && NLanczosStep==2){
    Lanczos2SolveStatus lanczos2Status;
    int rank = 0;
    MPI_Comm_rank(comm,&rank);
    LS2MomentBasisShift = creal(Etot);
    /*
     * Every rank must center its local moments in the same basis before
     * their reduction.  WeightAverageWE already all-reduces Etot; keep
     * that invariant local to this use site as defensive hardening.
     */
    SafeMpiBcast(&LS2MomentBasisShift,1,comm);
    if(AllComplexFlag==0){
      lanczos2Status = BuildLanczos2ShiftedMomentReal(
          LS2Moment_real,LS2SamplePower_real,LS2SampleWeight,
          LS2SampleValid,(size_t)NVMCSample,LS2MomentBasisShift);
      if(lanczos2Status != LANCZOS2_SOLVE_OK) {
        fprintf(stderr,
                "Error: Lanczos2 shifted moment construction failed on "
                "rank %d: %s.\n",
                rank,Lanczos2SolveError(lanczos2Status));
        MPI_Abort(comm,EXIT_FAILURE);
      }
      weightAverageReduce_real(LANCZOS2_MOMENT_COUNT,LS2Moment_real,comm);
    }else{
      lanczos2Status = BuildLanczos2ShiftedMomentComplex(
          LS2Moment,LS2SamplePower,LS2SampleWeight,LS2SampleValid,
          (size_t)NVMCSample,LS2MomentBasisShift);
      if(lanczos2Status != LANCZOS2_SOLVE_OK) {
        fprintf(stderr,
                "Error: Lanczos2 shifted moment construction failed on "
                "rank %d: %s.\n",
                rank,Lanczos2SolveError(lanczos2Status));
        MPI_Abort(comm,EXIT_FAILURE);
      }
      weightAverageReduce_fcmp(LANCZOS2_MOMENT_COUNT,LS2Moment,comm);
    }
  }
  if(NLanczosMode>0){
    return CheckPowerLanczosSupport(comm);
  }
  return 0;
}

void weightAverageReduce_fcmp(int n, double  complex *vec, MPI_Comm comm) {
  int i;
  const double complex invW = 1.0/Wc;
  double complex *buf;
  int rank,size;
  MPI_Comm_rank(comm,&rank);
  MPI_Comm_size(comm,&size);

  if(size>1) {
    RequestWorkSpaceComplex(n);
    buf = GetWorkSpaceComplex(n);

    SafeMpiReduce_fcmp(vec,buf,n,comm);
    if(rank==0) {
      #pragma omp parallel for default(shared) private(i)
      #pragma loop noalias
      for(i=0;i<n;i++) vec[i] = buf[i] * invW;
    }

    ReleaseWorkSpaceComplex();
  } else {
    #pragma omp parallel for default(shared) private(i)
    #pragma loop noalias
    for(i=0;i<n;i++) vec[i] *= invW;
  }

  return;
}

void weightAverageReduce_real(int n, double *vec, MPI_Comm comm) {
    int i;
    const double invW = 1.0/Wc;
    double *buf;
    int rank,size;
    MPI_Comm_rank(comm,&rank);
    MPI_Comm_size(comm,&size);

    if(size>1) {
      RequestWorkSpaceDouble(n);
      buf = GetWorkSpaceDouble(n);

      SafeMpiReduce(vec,buf,n,comm);
      if(rank==0) {
#pragma omp parallel for default(shared) private(i)
#pragma loop noalias
        for(i=0;i<n;i++) vec[i] = buf[i] * invW;
      }

      ReleaseWorkSpaceDouble();
    } else {
#pragma omp parallel for default(shared) private(i)
#pragma loop noalias
      for(i=0;i<n;i++) vec[i] *= invW;
    }

    return;
}

/* Entries before NZG_MIN_W are sums; the last two are a minimum and a
 * maximum.  Keep these diagnostics unnormalized. */
void WeightAverageNearZeroGuide(MPI_Comm comm) {
  int size;
  MPI_Comm_size(comm, &size);
  if(size > 1) {
    double send[NZG_COUNT], recv[NZG_COUNT];
    int i;
    for(i=0; i<NZG_COUNT; i++) send[i] = NearZeroGuideStat[i];
    MPI_Allreduce(send, recv, NZG_MIN_W, MPI_DOUBLE, MPI_SUM, comm);
    MPI_Allreduce(send + NZG_MIN_W, recv + NZG_MIN_W, 1,
                  MPI_DOUBLE, MPI_MIN, comm);
    MPI_Allreduce(send + NZG_MAX_RATIO, recv + NZG_MAX_RATIO, 1,
                  MPI_DOUBLE, MPI_MAX, comm);
    for(i=0; i<NZG_COUNT; i++) NearZeroGuideStat[i] = recv[i];
  }
}

#endif
