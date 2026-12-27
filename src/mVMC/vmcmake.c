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
 * make sample
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "global.h"
#include "metropolis.h"
#include "vmcmake.h"
#include "initial_sample.h"
#include "slater.h"
#ifndef _SRC_VMCMAKE
#define _SRC_VMCMAKE
#include "projection.h"
#include "pfupdate_two_fcmp.h"
#include "matrix.c"
#include "splitloop.h"
#include "qp.h"
#include "rbm.h"

#ifdef _pf_block_update
// Block-update extension.
#include "../pfupdates/pf_interface.h"
#include "gc_size.h"
#include "sampler_block.h"

/* Both handle arrays use local QP indices. Only SlaterElm needs the global
 * offset. Reserve a pair of handles even on a rank with no projection points. */
static void **AllocateSamplerBlocks(int count, int real_mode, int fsz) {
  NBlockUpdateSize = SamplerBlockSize(NExUpdatePath, real_mode, fsz,
      NBlockUpdateSize, getenv("VMC_BLOCK_UPDATE_SIZE"));
  const size_t slots = count > 0 ? (size_t)count : 1;
  return GCCheckedMalloc(GCCheckedMulSize(slots, 2 * sizeof(void *)),
                         "Pfaffian block handles");
}

static void ReleaseSamplerBlocks(int count, int real_mode, void **updator) {
  (real_mode ? updated_tdi_v_free_d : updated_tdi_v_free_z)(
      count, updator, updator + count);
}

static void InitSamplerBlocks(int start, int end, int real_mode,
                              int *spin, void **updator, int prepared) {
  const int count = end - start;
  const int64_t orbital_stride = (int64_t)Nsite2*Nsite2;
  const int64_t inverse_stride = (int64_t)Nsize*Nsize;
  const size_t offset = (size_t)start * orbital_stride;
  void **orbital = updator + count;
  if (real_mode)
    updated_tdi_v_prepare_d(count, Nsite, Nsite2, Nsize, SlaterElm_real + offset,
        orbital_stride, InvM_real, inverse_stride, TmpEleIdx, spin,
        NBlockUpdateSize, updator, orbital, prepared ? PfM_real : NULL);
  else
    updated_tdi_v_prepare_z(count, Nsite, Nsite2, Nsize, SlaterElm + offset,
        orbital_stride, InvM, inverse_stride, TmpEleIdx, spin,
        NBlockUpdateSize, updator, orbital, prepared ? PfM : NULL);
  if (prepared) return;
  if (real_mode) updated_tdi_v_get_pfa_d(count, PfM_real, updator);
  else updated_tdi_v_get_pfa_z(count, PfM, updator);
}
#endif

/* Native buffers are rank-local. A zero-length projection slice still
 * participates in every overlap reduction and makes the same RNG draws. */
typedef struct {
  int real_mode, start, end, rank, size;
  MPI_Comm comm;
  double *pf_real;
  double complex *pf_complex;
  double complex log_ip;
  int *projection;
  double complex *rbm;
  int singular;
#ifdef _pf_block_update
  void **updator;
#endif
} CanonicalProposal;

static CanonicalProposal PartitionProjections(MPI_Comm comm, int real_mode) {
  CanonicalProposal state = {.comm = comm, .real_mode = real_mode};
  MPI_Comm_size(comm, &state.size);
  MPI_Comm_rank(comm, &state.rank);
  SplitLoop(&state.start, &state.end, NQPFull, state.rank, state.size);
  return state;
}

static int RequireCompleteMeasurement(void) {
  return NVMCCalMode == 0 || (NLanczosMode == 0 && !FlagLanczosGuide);
}

/* The ordinary estimator uses the projected amplitude. Lanczos has a
 * separate support policy and still requires all component inverses. */
static int RebuildFixedSz(const int *idx, int start, int end, int real_mode) {
  if (RequireCompleteMeasurement())
    return RebuildCanonicalRange(idx, start, end, real_mode);
  return (real_mode ? CalculateMAll_real : CalculateMAll_fcmp)(idx, start, end);
}

#ifdef _pf_block_update
static void PushSamplerBlocks(CanonicalProposal *state, int mi, int mj) {
  const int count = state->end - state->start;
  const int dest = TmpEleIdx[mi] + TmpEleSpn[mi]*Nsite;
  if (mj >= 0) {
    const int dest2 = TmpEleIdx[mj] + TmpEleSpn[mj]*Nsite;
    (state->real_mode ? updated_tdi_v_push_pair_d : updated_tdi_v_push_pair_z)(
        count, dest, mi, dest2, mj, 1, state->updator);
  } else {
    (state->real_mode ? updated_tdi_v_push_d : updated_tdi_v_push_z)(
        count, dest, mi, 1, state->updator);
  }
  if (state->real_mode) updated_tdi_v_get_pfa_d(count, state->pf_real, state->updator);
  else updated_tdi_v_get_pfa_z(count, state->pf_complex, state->updator);
}

static void PopSamplerBlocks(CanonicalProposal *state, int rows) {
  while (rows--)
    (state->real_mode ? updated_tdi_v_pop_d : updated_tdi_v_pop_z)(
        state->end - state->start, 0, state->updator);
}

static void CommitSamplerBlocks(const CanonicalProposal *state) {
  const int count = state->end - state->start;
  if (state->real_mode) memcpy(PfM_real, state->pf_real, count*sizeof(*PfM_real));
  else memcpy(PfM, state->pf_complex, count*sizeof(*PfM));
}
#endif

/* Preserve the global index of each saved sample, including skipped
 * warmup intervals and the first interval of a continued chain. */
#define FOR_EACH_INTERVAL(step, count) \
  for (int step = 0; step < (count); ++step)
#define FOR_EACH_PROPOSAL(step) \
  for (int step = 0, limit = (int)ProposalsPerInterval(); step < limit; ++step)

static int BeginCanonicalIntervals(void) {
  StopTimer(30);
  for (int i = 0; i < Counter_max; ++i) Counter[i] = 0;
  return (int)SamplingIntervals(BurnFlag);
}

/* Each inner rank follows the same chain. Saving a row performs no
 * draws or collectives, so only its measurement owner needs the copy. */
static void saveCanonicalSample(int sample, double complex logIp) {
  if (sample < sampleStorage.offset ||
      sample - sampleStorage.offset >= sampleStorage.count) return;
  const size_t slot = sampleSlot(sample);
  StartTimer(35);
  memcpy(EleIdx + slot*Nsize, TmpEleIdx, (size_t)Nsize*sizeof(*EleIdx));
  memcpy(EleCfg + slot*Nsite2, TmpEleCfg, (size_t)Nsite2*sizeof(*EleCfg));
  memcpy(EleNum + slot*Nsite2, TmpEleNum, (size_t)Nsite2*sizeof(*EleNum));
  if (NProj)
    memcpy(EleProjCnt + slot*NProj, TmpEleProjCnt, (size_t)NProj*sizeof(*EleProjCnt));
  if (iFlgOrbitalGeneral)
    memcpy(EleSpn + slot*Nsize, TmpEleSpn, (size_t)Nsize*sizeof(*EleSpn));
  logSqPfFullSlater[slot] = 2.0 * (LogProjVal(TmpEleProjCnt) + creal(logIp));
  if (FlagRBM) saveRBMCnt((int)slot, TmpRBMCnt);
  StopTimer(35);
}

/* Initialize eleIdx, eleCfg (and eleSpn for FSZ) and place the local spins.
   See InitialSamplePlaceLocalSpin() in initial_sample.c. */
void initSampleWithLocalSpin(int *eleIdx, int *eleCfg, int *eleSpn) {
  if(InitialSamplePlaceLocalSpin(eleIdx,eleCfg,eleSpn)!=0) {
    fprintf(stderr, "error: makeInitialSample: the electrons do not fit into the sites. Check Ncond (or Nelectron), 2Sz and LocSpin.\n");
    MPI_Abort(MPI_COMM_WORLD,EXIT_FAILURE);
  }
  return;
}

static void DrawInitialConfiguration(int *eleIdx, int *eleCfg, int *eleNum,
                                     int *eleProjCnt) {
  const int nsite2 = Nsite2;
  int ri,mi,si,rsi;
  /* initialize and local spin */
  initSampleWithLocalSpin(eleIdx,eleCfg,NULL);

  /* itinerant electron */
  if(NExUpdatePath==6) {
    /* doublon-only: place up and down electron at same site */
    for(mi=0;mi<Ne;mi++) {
      do {
        ri = gen_rand32()%Nsite;
      } while (eleCfg[ri] != -1 || LocSpn[ri]==1);
      eleCfg[ri]        = mi;  /* up */
      eleIdx[mi]        = ri;
      eleCfg[ri+Nsite]  = mi;  /* down */
      eleIdx[mi+Ne]     = ri;
    }
  } else {
    const int no_double = NExUpdatePath == 4 || NExUpdatePath == 5;
    for (si = 0; si < 2; ++si) {
      for (mi = 0; mi < Ne; ++mi) {
        if (eleIdx[mi+si*Ne] != -1) continue;
        do {
          ri = gen_rand32()%Nsite;
        } while (eleCfg[ri+si*Nsite] != -1 || LocSpn[ri] == 1 ||
                 (no_double && eleCfg[ri+(1-si)*Nsite] != -1));
        eleCfg[ri+si*Nsite] = mi;
        eleIdx[mi+si*Ne] = ri;
      }
    }
  }

  /* EleNum */
  #pragma omp parallel for default(shared) private(rsi)
  #pragma loop noalias
  for(rsi=0;rsi<nsite2;rsi++) {
    eleNum[rsi] = (eleCfg[rsi] < 0) ? 0 : 1;
  }

  MakeProjCnt(eleProjCnt,eleNum);
}

void copyFromBurnSample(int *eleIdx, int *eleCfg, int *eleNum, int *eleProjCnt) {
  int i,n;
  const int *burnEleIdx = BurnEleIdx;
  n = Nsize + 2*Nsite + 2*Nsite + NProj;
  #pragma loop noalias
  for(i=0;i<n;i++) eleIdx[i] = burnEleIdx[i];
  return;
}

void copyToBurnSample(const int *eleIdx, const int *eleCfg, const int *eleNum, const int *eleProjCnt) {
  int i,n;
  int *burnEleIdx = BurnEleIdx;
  n = Nsize + 2*Nsite + 2*Nsite + NProj;
  #pragma loop noalias
  for(i=0;i<n;i++) burnEleIdx[i] = eleIdx[i];
  return;
}

void sortEleConfig(int *eleIdx, int *eleCfg, const int *eleNum) {
/*   int ri,mi=0; */
/*   for(ri=0;ri<Nsite;ri++) { */
/*     if(eleNum[ri]>0) { */
/*       eleCfg[ri]=mi; */
/*       eleIdx[mi]=ri; */
/*       mi++; */
/*     } else { */
/*       eleCfg[ri]=-1; */
/*     } */
/*   } */
/*   mi=0; */
/*   for(ri=0;ri<Nsite;ri++) { */
/*     if(eleNum[ri+Nsite]>0) { */
/*       eleCfg[ri+Nsite]=mi; */
/*       eleIdx[mi+Ne]=ri; */
/*       mi++; */
/*     } else { */
/*       eleCfg[ri+Nsite]=-1; */
/*     } */
/*   } */

  return;
}

void ReduceCounter(MPI_Comm comm) {
  #ifdef _mpi_use
  int n=Counter_max;
  int recv[n];
  int i;
  int rank,size;
  MPI_Comm_size(comm,&size);
  MPI_Comm_rank(comm,&rank);

  MPI_Allreduce(Counter,recv,n,MPI_INT,MPI_SUM,comm);
  if(rank==0) {
    for(i=0;i<n;i++) Counter[i] = recv[i];
  }
  #endif
  return;
}

void ReduceBFProfileCounter(MPI_Comm comm) {
#ifdef _mpi_use
  int n=NBFProfileCounter;
  long long recv[NBFProfileCounter];
  long long recvSource[NBFFSZProfileSource];
  long long recvHist[NBFFSZProfileSource][NBFFSZProfileHist];
  long long recvRatioHist[NBFFSZProfileSource][NBFFSZProfileRatioHist];
  long long recvPfPath[NBFFSZProfileSource][NBFFSZPfPath];
  long long recvInvPath[NBFFSZPfPath];
  long long recvGreenMaterialize[NBFFSZGreenMaterialize];
  long long recvSampleMaterialize[NBFFSZSampleMaterialize];
  long long recvSampleCommit[NBFFSZPfPath];
  long long recvInvGemmCheckCount;
  double recvInvCheckSeconds,recvInvAntisymmetry,recvInvResidual;
  double recvInvGemmDifference;
  double recvInvDetailSeconds[NBFFSZInvDetail];
  int i,j;
  int rank,size;
  if(!BFProfileEnabled && !BFFSZInvGemmCheckEnabled
      && !BFFSZInvDetailProfileEnabled) return;
  MPI_Comm_size(comm,&size);
  MPI_Comm_rank(comm,&rank);

  MPI_Allreduce(BFProfileCounter,recv,n,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) {
    for(i=0;i<n;i++) BFProfileCounter[i] = recv[i];
  }
  MPI_Allreduce(BFFSZProfileCall,recvSource,NBFFSZProfileSource,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) BFFSZProfileCall[i] = recvSource[i];
  MPI_Allreduce(BFFSZProfileChangedSum,recvSource,NBFFSZProfileSource,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) BFFSZProfileChangedSum[i] = recvSource[i];
  MPI_Allreduce(BFFSZProfileAffectedSum,recvSource,NBFFSZProfileSource,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) BFFSZProfileAffectedSum[i] = recvSource[i];
  MPI_Allreduce(BFFSZProfileChangedMax,recvSource,NBFFSZProfileSource,MPI_LONG_LONG,MPI_MAX,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) BFFSZProfileChangedMax[i] = recvSource[i];
  MPI_Allreduce(BFFSZProfileAffectedMax,recvSource,NBFFSZProfileSource,MPI_LONG_LONG,MPI_MAX,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) BFFSZProfileAffectedMax[i] = recvSource[i];
  MPI_Allreduce(BFFSZProfileChangedHist,recvHist,NBFFSZProfileSource*NBFFSZProfileHist,
                MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) for(j=0;j<NBFFSZProfileHist;j++) {
    BFFSZProfileChangedHist[i][j] = recvHist[i][j];
  }
  MPI_Allreduce(BFFSZProfileAffectedHist,recvHist,NBFFSZProfileSource*NBFFSZProfileHist,
                MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) for(j=0;j<NBFFSZProfileHist;j++) {
    BFFSZProfileAffectedHist[i][j] = recvHist[i][j];
  }
  MPI_Allreduce(BFFSZProfileAffectedRatioHist,recvRatioHist,
                NBFFSZProfileSource*NBFFSZProfileRatioHist,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) for(j=0;j<NBFFSZProfileRatioHist;j++) {
    BFFSZProfileAffectedRatioHist[i][j] = recvRatioHist[i][j];
  }
  MPI_Allreduce(BFFSZProfilePfPath,recvPfPath,
                NBFFSZProfileSource*NBFFSZPfPath,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(i=0;i<NBFFSZProfileSource;i++) for(j=0;j<NBFFSZPfPath;j++) {
    BFFSZProfilePfPath[i][j] = recvPfPath[i][j];
  }
  MPI_Allreduce(BFFSZProfileInvPath,recvInvPath,NBFFSZPfPath,
                MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(j=0;j<NBFFSZPfPath;j++) BFFSZProfileInvPath[j] = recvInvPath[j];
  MPI_Allreduce(BFFSZProfileGreenMaterialize,recvGreenMaterialize,
                NBFFSZGreenMaterialize,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(j=0;j<NBFFSZGreenMaterialize;j++) {
    BFFSZProfileGreenMaterialize[j] = recvGreenMaterialize[j];
  }
  MPI_Allreduce(BFFSZProfileSampleMaterialize,recvSampleMaterialize,
                NBFFSZSampleMaterialize,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(j=0;j<NBFFSZSampleMaterialize;j++) {
    BFFSZProfileSampleMaterialize[j] = recvSampleMaterialize[j];
  }
  MPI_Allreduce(BFFSZProfileSampleCommit,recvSampleCommit,
                NBFFSZPfPath,MPI_LONG_LONG,MPI_SUM,comm);
  if(rank==0) for(j=0;j<NBFFSZPfPath;j++) {
    BFFSZProfileSampleCommit[j] = recvSampleCommit[j];
  }
  MPI_Allreduce(&BFFSZProfileInvCheckSeconds,&recvInvCheckSeconds,1,
                MPI_DOUBLE,MPI_MAX,comm);
  MPI_Allreduce(&BFFSZProfileInvAntisymmetryMax,&recvInvAntisymmetry,1,
                MPI_DOUBLE,MPI_MAX,comm);
  MPI_Allreduce(&BFFSZProfileInvResidualMax,&recvInvResidual,1,
                MPI_DOUBLE,MPI_MAX,comm);
  if(rank==0) {
    BFFSZProfileInvCheckSeconds = recvInvCheckSeconds;
    BFFSZProfileInvAntisymmetryMax = recvInvAntisymmetry;
    BFFSZProfileInvResidualMax = recvInvResidual;
  }
  if(BFFSZInvGemmCheckEnabled) {
    MPI_Allreduce(&BFFSZProfileInvGemmCheckCount,&recvInvGemmCheckCount,1,
                  MPI_LONG_LONG,MPI_SUM,comm);
    MPI_Allreduce(&BFFSZProfileInvGemmDifferenceMax,&recvInvGemmDifference,1,
                  MPI_DOUBLE,MPI_MAX,comm);
    if(rank==0) {
      BFFSZProfileInvGemmCheckCount = recvInvGemmCheckCount;
      BFFSZProfileInvGemmDifferenceMax = recvInvGemmDifference;
    }
  }
  if(BFFSZInvDetailProfileEnabled) {
    MPI_Allreduce(BFFSZProfileInvDetailSeconds,recvInvDetailSeconds,
                  NBFFSZInvDetail,MPI_DOUBLE,MPI_MAX,comm);
    if(rank==0) for(i=0;i<NBFFSZInvDetail;i++) {
      BFFSZProfileInvDetailMaxSeconds[i] = recvInvDetailSeconds[i];
    }
  }
#else
  int i;
  if(BFFSZInvDetailProfileEnabled) {
    for(i=0;i<NBFFSZInvDetail;i++) {
      BFFSZProfileInvDetailMaxSeconds[i] = BFFSZProfileInvDetailSeconds[i];
    }
  }
#endif
  return;
}


/* The mi-th electron with spin s hops to site rj */
void makeCandidate_hopping(int *mi_, int *ri_, int *rj_, int *s_, int *rejectFlag_,
                           const int *eleIdx, const int *eleCfg) {
  const int icnt_max = Nsite*Nsite;
  int icnt;
  int mi, ri, rj, s, flag;

  flag = 0; // FALSE
  do {
    mi = gen_rand32()%Ne;
    s = (genrand_real2()<0.5) ? 0 : 1;
    ri = eleIdx[mi+s*Ne];
  } while (LocSpn[ri] == 1);

  icnt = 0;
  do {
    rj = gen_rand32()%Nsite;
    if(icnt> icnt_max){
      flag = 1; // TRUE
      break;
    }
    icnt+=1;
  } while (eleCfg[rj+s*Nsite] != -1 || LocSpn[rj]==1);

  *mi_ = mi;
  *ri_ = ri;
  *rj_ = rj;
  *s_ = s;
  *rejectFlag_ = flag;

  return;
}

/* The mi-th localized spin with spin s hops to hole at site rj */
void makeCandidate_spin_hopping(int *mi_, int *ri_, int *rj_, int *s_, int *rejectFlag_,
                           const int *eleIdx, const int *eleCfg) {
  const int icnt_max = Nsite*Nsite;
  int icnt;
  int mi, ri, rj, s, flag;

  flag = 0; // FALSE
  mi = gen_rand32()%Ne;
  s = (genrand_real2()<0.5) ? 0 : 1;
  ri = eleIdx[mi+s*Ne];

  icnt = 0;
  do {
    rj = gen_rand32()%Nsite;
    if(icnt> icnt_max){
      flag = 1; // TRUE
      break;
    }
    icnt+=1;
  } while (eleCfg[rj+s*Nsite] != -1 || eleCfg[rj+(1-s)*Nsite] != -1 || LocSpn[rj]==1);

  *mi_ = mi;
  *ri_ = ri;
  *rj_ = rj;
  *s_ = s;
  *rejectFlag_ = flag;

  return;
}

/* The mi-th electron with spin s exchanges with the electron on site rj with spin 1-s */
void makeCandidate_exchange(int *mi_, int *ri_, int *rj_, int *s_, int *rejectFlag_,
                           const int *eleIdx, const int *eleCfg, const int *eleNum) {
  int mi, mj, ri, rj, s, t, flag;

  flag = 1; // TRUE
  for(ri=0;ri<Nsite;ri++){
    if((eleNum[ri]+eleNum[ri+Nsite]) == 1){
      flag = 0; // FALSE
      break;
    }
  }
  if(flag) {
    *rejectFlag_ = flag;
    return;
  }

  do {
    mi = gen_rand32()%Ne;
    s = (genrand_real2()<0.5) ? 0 : 1;
    ri = eleIdx[mi+s*Ne];
  } while (eleCfg[ri+(1-s)*Nsite] != -1);
  do {
    mj = gen_rand32()%Ne;
    t = 1-s;
    rj = eleIdx[mj+t*Ne];
  } while (eleCfg[rj+(1-t)*Nsite] != -1);

  *mi_ = mi;
  *ri_ = ri;
  *rj_ = rj;
  *s_ = s;
  *rejectFlag_ = flag;

  return;
}

/* Both the up-spin electron mi and down-spin electron mj hop from ri to rj (doublon-only) */
void makeCandidate_pairhopping(int *mi_, int *mj_, int *ri_, int *rj_, int *rejectFlag_,
                               const int *eleIdx, const int *eleCfg) {
  const int icnt_max = Nsite*Nsite;
  int icnt;
  int mi, mj, ri, rj, flag;

  flag = 0;
  mi = -1;
  mj = -1;
  ri = -1;
  rj = -1;

  if(Ne <= 0) {
    *mi_ = mi;
    *mj_ = mj;
    *ri_ = ri;
    *rj_ = rj;
    *rejectFlag_ = 1;
    return;
  }

  mi = gen_rand32()%Ne;          /* random up electron */
  ri = eleIdx[mi];               /* its site (always a doublon in doublon-only) */
  if(ri < 0 || ri >= Nsite) {
    *mi_ = mi;
    *mj_ = mj;
    *ri_ = ri;
    *rj_ = rj;
    *rejectFlag_ = 1;
    return;
  }

  mj = eleCfg[ri+Nsite];         /* down electron at the same site */
  if(mj < 0 || mj >= Ne) {
    *mi_ = mi;
    *mj_ = mj;
    *ri_ = ri;
    *rj_ = rj;
    *rejectFlag_ = 1;
    return;
  }

  icnt = 0;
  do {
    rj = gen_rand32()%Nsite;
    if(icnt > icnt_max) { flag = 1; break; }
    icnt++;
  } while (eleCfg[rj] != -1 || eleCfg[rj+Nsite] != -1 || LocSpn[rj]==1);
  /* find an empty site on both spins */

  *mi_ = mi; *mj_ = mj; *ri_ = ri; *rj_ = rj; *rejectFlag_ = flag;

  return;
}

/* The mi-th electron with spin s hops to site rj */
void updateEleConfig(int mi, int ri, int rj, int s,
                     int *eleIdx, int *eleCfg, int *eleNum) {
  eleIdx[mi+s*Ne] = rj;
  eleCfg[ri+s*Nsite] = -1;
  eleCfg[rj+s*Nsite] = mi;
  eleNum[ri+s*Nsite] = 0;
  eleNum[rj+s*Nsite] = 1;
  return;
}

void revertEleConfig(int mi, int ri, int rj, int s,
                     int *eleIdx, int *eleCfg, int *eleNum) {
  updateEleConfig(mi, rj, ri, s, eleIdx, eleCfg, eleNum);
}

UpdateType getUpdateType(int path) {
  if(path==0) {
    return HOPPING;
  } else if (path==1) {
    return (genrand_real2()<0.5) ? EXCHANGE : HOPPING; /* exchange or hopping */
  } else if (path==2) {
    if(FlagUpdateWeight) {
      const int selected = SelectUpdateWeight(UpdateWeights, genrand_real2());
      if(selected == UpdateWeightExchange) return EXCHANGE;
      if(selected == UpdateWeightLocalSpinFlip) return LOCALSPINFLIP;
      if(selected == UpdateWeightPairSpinFlip) return PAIRSPINFLIP;
      return NONE;
    }
    if(iFlgOrbitalGeneral==0){
      return EXCHANGE;
    }else{
      if(TwoSz==-1){ //Sz is not conserved
        return (genrand_real2()<0.5) ? EXCHANGE : LOCALSPINFLIP; /* exchange or localspinflip */ //fsz
      }else{
        return EXCHANGE ; /* exchange */
      } 
    }
  }else if(path==3){ //for KondoGC
    if(genrand_real2()<0.5){ // for conduction electrons
      return HOPPING; /* hopping */
    }else{/* Exchange for conductions and local spins, localspinflip for local spins　*/
      return (genrand_real2()<0.5) ? EXCHANGE : LOCALSPINFLIP; /* exchange or localspinflip */
    }
  }else if(path==4) { //for t-J
      return SPINHOPPING; /* spin hopping */
  }else if(path==5) { //for t-J
      return (genrand_real2()<0.5) ? EXCHANGE : SPINHOPPING; /* exchange or spin hopping */
  }else if(path==6){ //for doublon-only
    return PAIRHOPPING; /* pair hopping */
  }
  return NONE;
}


#endif
