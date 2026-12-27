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
                              int *spin, void **updator) {
  const int count = end - start;
  const int64_t orbital_stride = (int64_t)Nsite2*Nsite2;
  const int64_t inverse_stride = (int64_t)Nsize*Nsize;
  const size_t offset = (size_t)start * orbital_stride;
  void **orbital = updator + count;
  if (real_mode)
    updated_tdi_v_init_d(count, Nsite, Nsite2, Nsize, SlaterElm_real + offset,
        orbital_stride, InvM_real, inverse_stride, TmpEleIdx, spin,
        NBlockUpdateSize, updator, orbital);
  else
    updated_tdi_v_init_z(count, Nsite, Nsite2, Nsize, SlaterElm + offset,
        orbital_stride, InvM, inverse_stride, TmpEleIdx, spin,
        NBlockUpdateSize, updator, orbital);
  if (real_mode) updated_tdi_v_get_pfa_d(count, PfM_real, updator);
  else updated_tdi_v_get_pfa_z(count, PfM, updator);
}
#endif

/* Canonical spin-conserving samplers share the decision and the doubly
 * occupied pair move. Only one of the two Pfaffian buffers is active. */
typedef struct {
  int start, end;
  MPI_Comm comm;
  int *projection;
  double complex *rbm;
  double *pf_real;
  double complex *pf_complex;
  double complex log_ip;
#ifdef _pf_block_update
  void **updator;
#endif
} CanonicalProposal;

static CanonicalProposal BeginCanonicalSample(MPI_Comm comm, int *rank,
    int *proj, double complex *rbm, double *pf_real, double complex *pf_complex) {
  CanonicalProposal proposal = {.comm = comm, .projection = proj, .rbm = rbm,
                                .pf_real = pf_real, .pf_complex = pf_complex};
  int size;
  MPI_Comm_size(comm, &size);
  MPI_Comm_rank(comm, rank);
  SplitLoop(&proposal.start, &proposal.end, NQPFull, *rank, size);

  StartTimer(30);
  if (BurnFlag == 0)
    makeInitialSample(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt,
                      proposal.start, proposal.end, comm);
  else
    copyFromBurnSample(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt);
  if (FlagRBM) MakeRBMCnt(TmpRBMCnt, TmpEleNum);
#ifdef _pf_block_update
  proposal.updator = AllocateSamplerBlocks(proposal.end - proposal.start,
                                          pf_real != NULL, 0);
  for (int mi = 0; mi < Nsize; ++mi) TmpEleSpn[mi] = mi >= Ne;
  InitSamplerBlocks(proposal.start, proposal.end, pf_real != NULL,
                    TmpEleSpn, proposal.updator);
#endif
  return proposal;
}

/* A discarded initial state and a periodic refresh both require a fresh
 * factorization of the current configuration on the same QP partition. */
static int RebuildCanonicalMatrices(CanonicalProposal *proposal) {
  const int start = proposal->start, end = proposal->end;
#ifdef _pf_block_update
  const int real_mode = proposal->pf_real != NULL;
  ReleaseSamplerBlocks(end - start, real_mode, proposal->updator);
  InitSamplerBlocks(start, end, real_mode, TmpEleSpn, proposal->updator);
  return 0;
#else
  return (proposal->pf_real ? CalculateMAll_real : CalculateMAll_fcmp)(
      TmpEleIdx, start, end);
#endif
}

static int AcceptCanonicalProposal(CanonicalProposal *proposal,
    UpdateType type, double complex old_log, int out_step, int in_step);

/* NExUpdatePath=6 only allows empty and doubly occupied sites. Both spins
 * leave the same site. RBM and BackFlow are excluded by input validation. */
static int AttemptPairHop(CanonicalProposal *proposal, double complex old_log) {
  int mi, mj, ri, rj, reject;
  const int start = proposal->start, end = proposal->end;
  int *proj = proposal->projection;
  Counter[2]++;
  StartTimer(31);
  makeCandidate_pairhopping(&mi, &mj, &ri, &rj, &reject, TmpEleIdx, TmpEleCfg);
  StopTimer(31);
  if (reject) return 0;

  StartTimer(33);
  StartTimer(65);
  updateEleConfig(mi, ri, rj, 0, TmpEleIdx, TmpEleCfg, TmpEleNum);
  UpdateProjCnt(ri, rj, 0, proj, TmpEleProjCnt, TmpEleNum);
  updateEleConfig(mj, ri, rj, 1, TmpEleIdx, TmpEleCfg, TmpEleNum);
  UpdateProjCnt(ri, rj, 1, proj, proj, TmpEleNum);
  StopTimer(65);

  StartTimer(66);
#ifdef _pf_block_update
  const int count = end - start;
  (proposal->pf_real ? updated_tdi_v_push_pair_d : updated_tdi_v_push_pair_z)(
      count, rj, mi, rj+Nsite, mj+Ne, 1, proposal->updator);
  if (proposal->pf_real)
    updated_tdi_v_get_pfa_d(count, proposal->pf_real, proposal->updator);
  else
    updated_tdi_v_get_pfa_z(count, proposal->pf_complex, proposal->updator);
#else
  if (proposal->pf_real)
    CalculateNewPfMTwo2_real(mi, 0, mj, 1, proposal->pf_real, TmpEleIdx, start, end);
  else
    CalculateNewPfMTwo2_fcmp(mi, 0, mj, 1, proposal->pf_complex, TmpEleIdx, start, end);
#endif
  StopTimer(66);

  const int accepted = AcceptCanonicalProposal(proposal, PAIRHOPPING, old_log, 0, 0);
  if (accepted) {
    StartTimer(68);
#ifdef _pf_block_update
    if (proposal->pf_real) updated_tdi_v_get_pfa_d(count, PfM_real, proposal->updator);
    else updated_tdi_v_get_pfa_z(count, PfM, proposal->updator);
#else
    (proposal->pf_real ? UpdateMAllTwo_real : UpdateMAllTwo_fcmp)(
        mi, 0, mj, 1, ri, ri, TmpEleIdx, start, end);
#endif
    StopTimer(68);
    for (int i = 0; i < NProj; ++i) TmpEleProjCnt[i] = proj[i];
    Counter[3]++;
  } else {
#ifdef _pf_block_update
    if (proposal->pf_real) StartTimer(66);
    for (int i = 0; i < 2; ++i)
      (proposal->pf_real ? updated_tdi_v_pop_d : updated_tdi_v_pop_z)(
          count, 0, proposal->updator);
    if (proposal->pf_real) StopTimer(66);
#endif
    revertEleConfig(mj, ri, rj, 1, TmpEleIdx, TmpEleCfg, TmpEleNum);
    revertEleConfig(mi, ri, rj, 0, TmpEleIdx, TmpEleCfg, TmpEleNum);
  }
  StopTimer(33);
  return accepted;
}

/* Evaluate BurnFlag after any failed initial state has been replaced. */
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

void VMCMakeSample(MPI_Comm comm) {
  int nOutStep;
  UpdateType updateType;
  int mi,mj,ri,rj,s,t,i;
  int nAccept=0;

  double complex logIpOld;
  int projCntNew[NProj > 0 ? NProj : 1];
  double complex rbmCntNew[
      NRBM_PhysLayerIdx + Nneuron > 0 ? NRBM_PhysLayerIdx + Nneuron : 1];
  double complex pfMNew[NQPFull];

  int rejectFlag, rank;
  CanonicalProposal proposal = BeginCanonicalSample(comm, &rank, projCntNew,
      rbmCntNew, NULL, pfMNew);
  const int qpStart = proposal.start, qpEnd = proposal.end;
#ifdef _pf_block_update
  const int qpNum = qpEnd - qpStart;
  void **pfUpdator = proposal.updator;
#else
  CalculateMAll_fcmp(TmpEleIdx,qpStart,qpEnd);
#endif
  // printf("DEBUG: maker1: PfM=%lf\n",creal(PfM[0]));
  logIpOld = CalculateLogIP_fcmp(PfM,qpStart,qpEnd,comm);

  if( !isfinite(creal(logIpOld) + cimag(logIpOld)) ) {
    if(rank==0) fprintf(stderr,"waring: VMCMakeSample remakeSample logIpOld=%e\n",creal(logIpOld)); //TBC
    makeInitialSample(TmpEleIdx,TmpEleCfg,TmpEleNum,TmpEleProjCnt,
                      qpStart,qpEnd,comm);
    RebuildCanonicalMatrices(&proposal);
    if (FlagRBM) {
      MakeRBMCnt(TmpRBMCnt, TmpEleNum);
    }
    //printf("DEBUG: maker2: PfM=%lf\n",creal(PfM[0]));
    logIpOld = CalculateLogIP_fcmp(PfM,qpStart,qpEnd,comm);
    BurnFlag = 0;
  }
  nOutStep = BeginCanonicalIntervals();

  FOR_EACH_INTERVAL(outStep, nOutStep) {
    FOR_EACH_PROPOSAL(inStep) {

      updateType = getUpdateType(NExUpdatePath);

      if(updateType==HOPPING || updateType==SPINHOPPING) { /* hopping or spin hopping */
        Counter[0]++;

        StartTimer(31);
        switch(updateType){
          case HOPPING:
            makeCandidate_hopping(&mi, &ri, &rj, &s, &rejectFlag, TmpEleIdx, TmpEleCfg);
            break;
          case SPINHOPPING:
            makeCandidate_spin_hopping(&mi, &ri, &rj, &s, &rejectFlag, TmpEleIdx, TmpEleCfg);
            break;
          default:
            if (rank == 0) fprintf(stderr, "error: strange updateType \n");
            exit(1);
        }
        StopTimer(31);

        if(rejectFlag) continue;

        StartTimer(32);
        StartTimer(60);
        /* The mi-th electron with spin s hops to site rj */
        updateEleConfig(mi,ri,rj,s,TmpEleIdx,TmpEleCfg,TmpEleNum);
        UpdateProjCnt(ri,rj,s,projCntNew,TmpEleProjCnt,TmpEleNum);
        if (FlagRBM) {
          UpdateRBMCnt(ri,rj,s,rbmCntNew,TmpRBMCnt,TmpEleNum);
        }
        //MakeRBMCnt(rbmCntNew, TmpEleNum);
        StopTimer(60);

        StartTimer(61);
#ifdef _pf_block_update
        updated_tdi_v_push_z(qpNum, rj+s*Nsite, mi+s*Ne, 1, pfUpdator);
        updated_tdi_v_get_pfa_z(qpNum, pfMNew, pfUpdator);
#else
        //CalculateNewPfM2(mi,s,pfMNew,TmpEleIdx,qpStart,qpEnd);
        CalculateNewPfM2(mi,s,pfMNew,TmpEleIdx,qpStart,qpEnd);
#endif
        //printf("DEBUG: out %d in %d pfMNew=%lf \n",outStep,inStep,creal(pfMNew[0]));
        StopTimer(61);

        if (AcceptCanonicalProposal(&proposal, updateType, logIpOld, outStep, inStep)) {
          StartTimer(63);
#ifdef _pf_block_update
          // Inv already updated. Only need to get PfM again.
          updated_tdi_v_get_pfa_z(qpNum, PfM, pfUpdator);
#else
          // UpdateMAll will change SlaterElm, InvM (including PfM)
          UpdateMAll(mi,s,TmpEleIdx,qpStart,qpEnd);
#endif
          StopTimer(63);

          for(i=0;i<NProj;i++) TmpEleProjCnt[i] = projCntNew[i];
          if(FlagRBM) {
            for(i=0;i<NRBM_PhysLayerIdx + Nneuron;i++) TmpRBMCnt[i] = rbmCntNew[i];
          }
          logIpOld = proposal.log_ip;
          nAccept++;
          Counter[1]++;
        } else { /* reject */
#ifdef _pf_block_update
          updated_tdi_v_pop_z(qpNum, 0, pfUpdator);
#endif
          revertEleConfig(mi,ri,rj,s,TmpEleIdx,TmpEleCfg,TmpEleNum);
        }
        StopTimer(32);

      } else if(updateType==EXCHANGE) { /* exchange */
        Counter[2]++;

        StartTimer(31);
        makeCandidate_exchange(&mi, &ri, &rj, &s, &rejectFlag,
                               TmpEleIdx, TmpEleCfg, TmpEleNum);
        StopTimer(31);

        if(rejectFlag) continue;

        StartTimer(33);
        StartTimer(65);

        /* The mi-th electron with spin s exchanges with the electron on site rj with spin 1-s */
        t = 1-s;
        mj = TmpEleCfg[rj+t*Nsite];

        /* The mi-th electron with spin s hops to rj */
        updateEleConfig(mi,ri,rj,s,TmpEleIdx,TmpEleCfg,TmpEleNum);
        UpdateProjCnt(ri,rj,s,projCntNew,TmpEleProjCnt,TmpEleNum);
        if (FlagRBM) {
          UpdateRBMCnt(ri,rj,s,rbmCntNew,TmpRBMCnt,TmpEleNum);
        }
        /* The mj-th electron with spin t hops to ri */
        updateEleConfig(mj,rj,ri,t,TmpEleIdx,TmpEleCfg,TmpEleNum);
        UpdateProjCnt(rj,ri,t,projCntNew,projCntNew,TmpEleNum);
        if (FlagRBM) {
          UpdateRBMCnt(rj,ri,t,rbmCntNew,rbmCntNew,TmpEleNum);
        }

        StopTimer(65);
        StartTimer(66);

#ifdef _pf_block_update
        updated_tdi_v_push_pair_z(qpNum,
                                  rj+s*Nsite, mi+s*Ne,
                                  ri+t*Nsite, mj+t*Ne,
                                  1, pfUpdator);
        updated_tdi_v_get_pfa_z(qpNum, pfMNew, pfUpdator);
#else
        CalculateNewPfMTwo2_fcmp(mi, s, mj, t, pfMNew, TmpEleIdx, qpStart, qpEnd);
#endif
        StopTimer(66);
        if (AcceptCanonicalProposal(&proposal, updateType, logIpOld, outStep, inStep)) {
          StartTimer(68);
#ifdef _pf_block_update
          // Inv already updated. Only need to get PfM again.
          updated_tdi_v_get_pfa_z(qpNum, PfM, pfUpdator);
#else
          UpdateMAllTwo_fcmp(mi, s, mj, t, ri, rj, TmpEleIdx,qpStart,qpEnd);
#endif
          StopTimer(68);

          for(i=0;i<NProj;i++) TmpEleProjCnt[i] = projCntNew[i];
          if (FlagRBM) {
            for(i=0;i<NRBM_PhysLayerIdx + Nneuron;i++) TmpRBMCnt[i] = rbmCntNew[i];
          }
          logIpOld = proposal.log_ip;
          nAccept++;
          Counter[3]++;
        } else { /* reject */
#ifdef _pf_block_update
          updated_tdi_v_pop_z(qpNum, 0, pfUpdator);
          updated_tdi_v_pop_z(qpNum, 0, pfUpdator);
#endif
          revertEleConfig(mj,rj,ri,t,TmpEleIdx,TmpEleCfg,TmpEleNum);
          revertEleConfig(mi,ri,rj,s,TmpEleIdx,TmpEleCfg,TmpEleNum);
        }
        StopTimer(33);

      } else if (updateType == PAIRHOPPING) {
        if (AttemptPairHop(&proposal, logIpOld)) {
          logIpOld = proposal.log_ip;
          nAccept++;
        }
      }

      if(nAccept>Nsite) {
        // Recalculate PfM and InvM.
        StartTimer(34);
        RebuildCanonicalMatrices(&proposal);
        //printf("DEBUG: maker3: PfM=%lf\n",creal(PfM[0]));
        logIpOld = CalculateLogIP_fcmp(PfM,qpStart,qpEnd,comm);
        StopTimer(34);
        nAccept=0;
      }
    } /* end of instep */

    saveCanonicalSample(outStep - (nOutStep - NVMCSample), logIpOld);

  } /* end of outstep */

  copyToBurnSample(TmpEleIdx,TmpEleCfg,TmpEleNum,TmpEleProjCnt);
  if (FlagRBM) {
    copyToBurnSampleRBM(TmpRBMCnt);
  }
  BurnFlag=1;

#ifdef _pf_block_update
  // Free-up updator space.
  ReleaseSamplerBlocks(qpNum, 0, pfUpdator);
  free(pfUpdator);
#endif

  return;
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

int makeInitialSample(int *eleIdx, int *eleCfg, int *eleNum, int *eleProjCnt,
                      const int qpStart, const int qpEnd, MPI_Comm comm) {
  const int nsite2 = Nsite2;
  int flag=1,flagRdc,loop=0;
  int ri,mi,si,rsi;
  int rank,size;
  MPI_Comm_size(comm,&size);
  MPI_Comm_rank(comm,&rank);
  
  do {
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
    } else if (NExUpdatePath == 4 || NExUpdatePath == 5){
      for(si=0;si<2;si++) {
        for(mi=0;mi<Ne;mi++) {
          if(eleIdx[mi+si*Ne]== -1) {
            do {
              ri = gen_rand32()%Nsite;
            } while (eleCfg[ri+si*Nsite]!= -1 || eleCfg[ri+(1-si)*Nsite]!= -1 || LocSpn[ri]==1);
            eleCfg[ri+si*Nsite] = mi;
            eleIdx[mi+si*Ne] = ri;
          }
        }
      }
    }else{
      for(si=0;si<2;si++) {
        for(mi=0;mi<Ne;mi++) {
          if(eleIdx[mi+si*Ne]== -1) {
            do {
              ri = gen_rand32()%Nsite;
            } while (eleCfg[ri+si*Nsite]!= -1 || LocSpn[ri]==1);
            eleCfg[ri+si*Nsite] = mi;
            eleIdx[mi+si*Ne] = ri;
          }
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

    flag = CalculateMAll_fcmp(eleIdx,qpStart,qpEnd);
    //printf("DEBUG: maker4: PfM=%lf\n",creal(PfM[0]));
    if(size>1) {
      MPI_Allreduce(&flag,&flagRdc,1,MPI_INT,MPI_MAX,comm);
      flag = flagRdc;
    }

    loop++;
    if(loop>100) {
      if(rank==0) fprintf(stderr, "error: makeInitialSample: Too many loops\n");
      MPI_Abort(MPI_COMM_WORLD,EXIT_FAILURE);
    }
  } while (flag>0);
 
  return 0;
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
  eleIdx[mi+s*Ne] = ri;
  eleCfg[ri+s*Nsite] = mi;
  eleCfg[rj+s*Nsite] = -1;
  eleNum[ri+s*Nsite] = 1;
  eleNum[rj+s*Nsite] = 0;
  return;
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
