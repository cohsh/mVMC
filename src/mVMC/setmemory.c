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
 * Allocate and free memory for global array
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/


#include <complex.h>
#include <limits.h>
#include <stdint.h>
#include "backflow.h"
#include "gc_size.h"
#include "global.h"
#include "physcal_lanczos2.h"
#include "setmemory.h"
#include "canonical_config.h"
#include "mvmc_options.h"
#include "splitloop.h"

#ifndef _SRC_SETMEMORY
#define _SRC_SETMEMORY

static void *CheckedLanczos2Calloc(size_t count, size_t elementSize) {
  void *result;
  int rank = 0;
  if (elementSize != 0 && count > SIZE_MAX / elementSize) {
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (rank == 0) {
      fprintf(stderr, "Error: Lanczos2 allocation size overflow.\n");
    }
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }
  result = calloc(count, elementSize);
  if (result == NULL && count != 0) {
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (rank == 0) {
      fprintf(stderr, "Error: failed to allocate Lanczos2 buffers.\n");
    }
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }
  return result;
}

static void *CheckedDefMalloc(size_t count, size_t elementSize,
                              const char *name) {
  void *result;
  int rank = 0;
  if (elementSize != 0 && count > SIZE_MAX / elementSize) {
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (rank == 0) {
      fprintf(stderr, "Error: allocation size overflow for %s.\n", name);
    }
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }
  if (count == 0) return NULL;
  result = malloc(count * elementSize);
  if (result == NULL) {
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (rank == 0) {
      fprintf(stderr, "Error: failed to allocate %s.\n", name);
    }
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }
  return result;
}

void SetMemoryDef() {
  int i, j;
  int *pInt;
  double *pDouble;

  /* Int */
  LocSpn = (int*)CheckedDefMalloc((size_t)NTotalDefInt, sizeof(int),
                                  "definition integer tables");
  pInt = LocSpn + Nsite;

  Transfer = (int**)malloc(sizeof(int*)*NTransfer);
  for(i=0;i<NTransfer;i++) {
    Transfer[i] = pInt;
    pInt += 4;
  }

  CoulombIntra = pInt;
  pInt += NCoulombIntra;

  CoulombInter = (int**)malloc(sizeof(int*)*NCoulombInter);
  for(i=0;i<NCoulombInter;i++) {
    CoulombInter[i] = pInt;
    pInt += 2;
  }

  HundCoupling = (int**)malloc(sizeof(int*)*NHundCoupling);
  for(i=0;i<NHundCoupling;i++) {
    HundCoupling[i] = pInt;
    pInt += 2;
  }

  PairHopping = (int**)malloc(sizeof(int*)*NPairHopping);
  for(i=0;i<NPairHopping;i++) {
    PairHopping[i] = pInt;
    pInt += 2;
  }

  ExchangeCoupling = (int**)malloc(sizeof(int*)*NExchangeCoupling);
  for(i=0;i<NExchangeCoupling;i++) {
    ExchangeCoupling[i] = pInt;
    pInt += 2;
  }

  GutzwillerIdx = pInt;
  pInt += Nsite;

  JastrowIdx = (int**)malloc(sizeof(int*)*Nsite);
  for(i=0;i<Nsite;i++) {
    JastrowIdx[i] = pInt;
    pInt += Nsite;
  }

  SpinJastrowIdx = (int**)malloc(sizeof(int*)*Nsite);
  for(i=0;i<Nsite;i++) {
    SpinJastrowIdx[i] = pInt;
    pInt += Nsite;
  }

  DoublonHolon2siteIdx = (int**)malloc(sizeof(int*)*NDoublonHolon2siteIdx);
  for(i=0;i<NDoublonHolon2siteIdx;i++) {
    DoublonHolon2siteIdx[i] = pInt;
    pInt += 2*Nsite;
  }

  DoublonHolon4siteIdx = (int**)malloc(sizeof(int*)*NDoublonHolon4siteIdx);
  for(i=0;i<NDoublonHolon4siteIdx;i++) {
    DoublonHolon4siteIdx[i] = pInt;
    pInt += 4*Nsite;
  }

//RBM
  if (FlagRBM) {
    ChargeRBM_PhysLayerIdx = pInt;
    pInt += Nsite;
    SpinRBM_PhysLayerIdx = pInt;
    pInt += Nsite;
    GeneralRBM_PhysLayerIdx = pInt;
    pInt += Nsite2;

    ChargeRBM_HiddenLayerIdx = pInt;
    pInt += NneuronCharge;
    SpinRBM_HiddenLayerIdx = pInt;
    pInt += NneuronSpin;
    GeneralRBM_HiddenLayerIdx = pInt;
    pInt += NneuronGeneral;

    ChargeRBM_PhysHiddenIdx = (int**)malloc(sizeof(int*)*Nsite);
    for(i=0;i<Nsite;i++) {
      ChargeRBM_PhysHiddenIdx[i] = pInt;
      pInt += NneuronCharge;
    }
    SpinRBM_PhysHiddenIdx = (int**)malloc(sizeof(int*)*Nsite);
    for(i=0;i<Nsite;i++) {
      SpinRBM_PhysHiddenIdx[i] = pInt;
      pInt += NneuronSpin;
    }
    GeneralRBM_PhysHiddenIdx = (int**)malloc(sizeof(int*)*Nsite2);
    for(i=0;i<Nsite2;i++) {
      GeneralRBM_PhysHiddenIdx[i] = pInt;
      pInt += NneuronGeneral;
    }
  }
//RBM

  BFBindDefTables(&pInt);

  int NOrbit;
  iFlgOrbitalGeneral==0 ? (NOrbit=Nsite): (NOrbit=2*Nsite);
  OrbitalIdx = (int**)malloc(sizeof(int*)*NOrbit);
  for(i=0;i<NOrbit;i++) {
    OrbitalIdx[i] = pInt;
    pInt += NOrbit;
    for(j=0;j<NOrbit;j++) {
      OrbitalIdx[i][j]=0;
    }
  }
  OrbitalSgn = (int**)malloc(sizeof(int*)*NOrbit);
  for(i=0;i<NOrbit;i++) {
    OrbitalSgn[i] = pInt;
    pInt += NOrbit;
    for(j=0;j<NOrbit;j++) {
      OrbitalSgn[i][j]=0;
    }
  }

  QPTrans = (int**)CheckedDefMalloc((size_t)NQPTrans, sizeof(int*),
                                    "QPTrans row pointers");
  for(i=0;i<NQPTrans;i++) {
    QPTrans[i] = pInt;
    pInt += Nsite;
  }

  QPTransInv = (int**)CheckedDefMalloc((size_t)NQPTrans, sizeof(int*),
                                       "QPTransInv row pointers");
  for(i=0;i<NQPTrans;i++) {
    QPTransInv[i] = pInt;
    pInt += Nsite;
  }

  QPTransSgn = (int**)CheckedDefMalloc((size_t)NQPTrans, sizeof(int*),
                                       "QPTransSgn row pointers");
  for(i=0;i<NQPTrans;i++) {
    QPTransSgn[i] = pInt;
    pInt += Nsite;
  }

  CisAjsIdx = (int**)malloc(sizeof(int*)*NCisAjs);
  for(i=0;i<NCisAjs;i++) {
    CisAjsIdx[i] = pInt;
    pInt += 4;
  }

  CisAjsCktAltIdx = (int**)malloc(sizeof(int*)*NCisAjsCktAlt);
  for(i=0;i<NCisAjsCktAlt;i++) {
    CisAjsCktAltIdx[i] = pInt;
    pInt += 2;
  }

  CisAjsCktAltDCIdx = (int**)malloc(sizeof(int*)*NCisAjsCktAltDC);
  for(i=0;i<NCisAjsCktAltDC;i++) {
    CisAjsCktAltDCIdx[i] = pInt;
    pInt += 8;
  }

  NBodyGN = pInt;
  pInt += NNBodyG;

  NBodyGOffset = pInt;
  pInt += NNBodyG;

  if (NBodyGTotalFactors > 0) {
    NBodyGIdx = (int**)malloc(sizeof(int*)*NBodyGTotalFactors);
    for(i=0;i<NBodyGTotalFactors;i++) {
      NBodyGIdx[i] = pInt;
      pInt += 4;
    }
  } else {
    NBodyGIdx = NULL;
  }

  LatticeIdx = (int**)malloc(sizeof(int*)*Nsite);
  for(i=0;i<Nsite;i++) {
    LatticeIdx[i] = pInt;
    pInt += 4;
  }

  TwistIdx = (int**)malloc(sizeof(int*)*NTwist);
  for(i=0;i<NTwist;i++) {
    TwistIdx[i] = pInt;
    pInt += 2*Nsite*2;
  }

  InterAll = (int**)malloc(sizeof(int*)*NInterAll);
  for(i=0;i<NInterAll;i++) {
    InterAll[i] = pInt;
    pInt += 8;
  }

  LsTransfer = (int**)CheckedDefMalloc((size_t)NLsTransfer, sizeof(int*),
                                       "LsTransfer row pointers");
  for(i=0;i<NLsTransfer;i++) {
    LsTransfer[i] = pInt;
    pInt += 4;
  }

  LsInterAll = (int**)CheckedDefMalloc((size_t)NLsInterAll, sizeof(int*),
                                       "LsInterAll row pointers");
  for(i=0;i<NLsInterAll;i++) {
    LsInterAll[i] = pInt;
    pInt += 8;
  }

  NBodyInterAllN = pInt;
  pInt += NNBodyInterAll;

  NBodyInterAllOffset = pInt;
  pInt += NNBodyInterAll;

  if (NBodyInterAllTotalFactors > 0) {
    NBodyInterAllIdx = (int**)malloc(sizeof(int*)*NBodyInterAllTotalFactors);
    for(i=0;i<NBodyInterAllTotalFactors;i++) {
      NBodyInterAllIdx[i] = pInt;
      pInt += 4;
    }
  } else {
    NBodyInterAllIdx = NULL;
  }

  AnomalousTerm = (int**)CheckedDefMalloc(
      (size_t)NAnomalousTerm, sizeof(int*), "AnomalousTerm row pointers");
  for(i=0;i<NAnomalousTerm;i++) {
    AnomalousTerm[i] = pInt;
    pInt += 5;
  }

  AnomalousG = (int**)CheckedDefMalloc(
      (size_t)NAnomalousG, sizeof(int*), "AnomalousG row pointers");
  for(i=0;i<NAnomalousG;i++) {
    AnomalousG[i] = pInt;
    pInt += 5;
  }

  QPOptTrans = (int**)CheckedDefMalloc((size_t)NQPOptTrans, sizeof(int*),
                                       "QPOptTrans row pointers");
  for(i=0;i<NQPOptTrans;i++) {
    QPOptTrans[i] = pInt;
    pInt += Nsite;
  }

  QPOptTransSgn = (int**)CheckedDefMalloc((size_t)NQPOptTrans, sizeof(int*),
                                          "QPOptTransSgn row pointers");
  for(i=0;i<NQPOptTrans;i++) {
    QPOptTransSgn[i] = pInt;
    pInt += Nsite;
  }

  OptFlag = pInt;

  ParaTransfer = (double complex*)malloc(sizeof(double complex)*(NTransfer+NInterAll));
  ParaInterAll = ParaTransfer+NTransfer;
  ParaLsTransfer = (double complex*)CheckedDefMalloc(
      (size_t)NLsTransfer + (size_t)NLsInterAll, sizeof(double complex),
      "independent Lanczos parameters");
  ParaLsInterAll = ParaLsTransfer == NULL ? NULL : ParaLsTransfer+NLsTransfer;
  if (NNBodyInterAll > 0) {
    ParaNBodyInterAll = (double complex*)malloc(sizeof(double complex)*NNBodyInterAll);
  } else {
    ParaNBodyInterAll = NULL;
  }
  if (NAnomalousTerm > 0) {
    ParaAnomalousTerm = (double complex*)GCCheckedMalloc(
        GCCheckedMulSize(sizeof(double complex),
                         GCNonnegativeSize(NAnomalousTerm,
                                           "NAnomalousTerm")),
        "ParaAnomalousTerm");
  } else {
    ParaAnomalousTerm = NULL;
  }

  ParaCoulombIntra = (double*)malloc(sizeof(double)*(NTotalDefDouble));
  pDouble = ParaCoulombIntra +NCoulombIntra;

  ParaCoulombInter = pDouble;
  pDouble += NCoulombInter;

  ParaHundCoupling = pDouble;
  pDouble += NHundCoupling;

  ParaPairHopping = pDouble;
  pDouble +=  NPairHopping;

  ParaExchangeCoupling = pDouble;
  pDouble +=  NExchangeCoupling;

//  ParaQPTrans = pDouble;
//  pDouble +=  NQPTrans;

  ParaTwist = (double**)malloc(sizeof(double*)*NTwist);
  for(i=0;i<NTwist;i++) {
    ParaTwist[i] = pDouble;
    pDouble += 3*Nsite*2;
  }

  ParaQPOptTrans = pDouble;
  ParaQPTrans = (double complex*)CheckedDefMalloc(
      (size_t)NQPTrans, sizeof(double complex), "ParaQPTrans");

  /* Restarts and In* files use this layout before any samples are allocated. */
  Para = GCCheckedMalloc(GCCheckedMulSize(sizeof(*Para), (size_t)NPara), "Para");
  Proj = Para;
  RBM = Proj + NProj;
  ProjBF = RBM + FlagRBM * NRBM;
  Slater = ProjBF + NProjBF;
  OptTrans = Slater + NSlater;

  return;
}

void FreeMemoryDef() {
  int i, rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  if (rank == 0 && iOneBodyGIdx != NULL) {
    for(i=0;i<2*Nsite;i++)
      free(iOneBodyGIdx[i]);
    free(iOneBodyGIdx);
    iOneBodyGIdx = NULL;
  }

  free(QPOptTransSgn);
  free(QPOptTrans);
  free(ParaNBodyInterAll);
  free(NBodyInterAllIdx);
  free(ParaAnomalousTerm);
  free(AnomalousG);
  free(AnomalousTerm);
  free(InterAll);
  free(LsInterAll);
  free(LsTransfer);
  free(NBodyGIdx);
  free(CisAjsCktAltDCIdx);
  free(CisAjsCktAltIdx);
  free(CisAjsIdx);
  free(QPTransSgn);
  free(QPTrans);
  free(QPTransInv);
  free(OrbitalIdx);
  free(OrbitalSgn);
  free(DoublonHolon4siteIdx);
  free(DoublonHolon2siteIdx);
  free(SpinJastrowIdx);
  free(JastrowIdx);
  free(ParaTransfer);
  free(ParaLsTransfer);
  free(ParaCoulombIntra);
  free(ParaQPTrans);
  free(Para);
  free(ExchangeCoupling);
  free(PairHopping);
  free(HundCoupling);
  free(CoulombInter);
  free(Transfer);
  free(LocSpn);
  BFFreeDefTables();
  /* outer pointer arrays for lattice / twist; row storage is pool-allocated */
  free(LatticeIdx);
  free(TwistIdx);
  free(ParaTwist);
  return;
}

#ifdef MVMC_CUDA
#include "include/cuda_lu.h"
/* Bound each matrix slab to 16 MiB and never split a configuration across
 * tiles. The sampler and the order of estimator accumulation stay on CPU. */
enum { PairTileLimit = 192 };
typedef struct {
  CudaLU *lu;
  int *rowMap;
  double norm[PairTileLimit];
  int slot[PairTileLimit];
  int capacity, first, end, used;
} PairTile;
#endif

/* Sample indices remain global within a chain, including in diagnostics.
 * Only the saved arrays use local slots. Replay and Lanczos paths can
 * inspect other samples and keep their existing full-chain storage. */
static struct {
  int start, end, offset, count, stream, invert;
#ifdef MVMC_CUDA
  PairTile pairs;
#endif
} sampleStorage;

static size_t sampleSlot(int sample) {
  return (size_t)(sample - sampleStorage.offset);
}

/* Streaming only rotates configurations. Stored derivatives, statistics
 * and diagnostics retain one column or contribution per global visit. */
static size_t configurationSlot(int sample) {
  return sampleStorage.stream ? (size_t)sample % 2 : sampleSlot(sample);
}

static int checkedFixedStream(void) {
  const char *mode = getenv("MVMC_STREAM_FIXED");
  return mode && !strcmp(mode, "checked");
}

static int streamCanonical(int parentSize) {
  /* Delayed updates may still own a pending inverse. */
#ifdef _pf_block_update
  (void)parentSize;
  return 0;
#else
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (getenv("MVMC_MEASUREMENT_FAULT")) return 0;
#endif
  if (NVMCCalMode == 0)
    return ordinarySerialCanonical(parentSize, 0) && mvmcOptionEnabled("MVMC_STREAM_SR");
  return ordinarySerialCanonical(parentSize, 1) &&
         (mvmcOptionEnabled("MVMC_STREAM_FIXED") || checkedFixedStream());
#endif
}

static void bindRealInverse(double *matrix, size_t entries) {
  InvM_real = matrix;
  PfM_real = matrix + entries;
}

static void allocateRealMatrices(size_t slaterCount, size_t invMatrixCount) {
  const size_t invCount = GCCheckedAddSize(invMatrixCount, NQPFull);
  SlaterElm_real = (double *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(double), slaterCount), "SlaterElm_real");
  bindRealInverse(GCCheckedMalloc(GCCheckedMulSize(sizeof(double), invCount),
                                  "InvM/PfM_real"), invMatrixCount);
}

void SetMemory(MPI_Comm comm, int rank, int size) {
  int i;
  int bfWorkIntCount;
  size_t nbfwork;
  size_t npara;
  size_t nproj;
  size_t nqp;
  size_t nfix;
  size_t ngauss;
  size_t qpCount;
  size_t nsite2;
  size_t nsizeMax;
  size_t nsample;
  size_t sampleActiveCount;
  size_t sampleSiteCount;
  size_t sampleProjCount;
  size_t packCount;
  size_t slaterBlock;
  size_t slaterCount;
  size_t invBlock;
  size_t invMatrixCount;
  size_t invCount;

  npara = GCNonnegativeSize(NPara, "NPara");
  nproj = GCNonnegativeSize(NProj, "NProj");
  nqp = GCNonnegativeSize(NQPFull, "NQPFull");
  nfix = GCNonnegativeSize(NQPFix, "NQPFix");
  ngauss = GCNonnegativeSize(NSPGaussLeg, "NSPGaussLeg");
  qpCount = GCCheckedAddSize(GCCheckedAddSize(nqp, nfix),
                             GCCheckedMulSize(5, ngauss));
  nsite2 = GCNonnegativeSize(Nsite2, "Nsite2");
  nsizeMax = GCNonnegativeSize(NsizeMax, "NsizeMax");
  SplitLoop(&sampleStorage.start, &sampleStorage.end, NVMCSample, rank, size);
  const int local = !FlagGrandCanonical && !NProjBF && !NLanczosMode;
  sampleStorage.offset = local ? sampleStorage.start : 0;
  sampleStorage.count = local ? sampleStorage.end - sampleStorage.start : NVMCSample;
  nsample = GCNonnegativeSize(sampleStorage.count, "saved sample count");
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (getenv("MVMC_TEST_REPORT_STORAGE"))
    printf("MVMC_SAMPLE_STORAGE %d %d %d %d\n", rank, sampleStorage.start,
           sampleStorage.end, sampleStorage.count);
#endif
  int parentSize;
  MPI_Comm_size(comm, &parentSize);
  sampleStorage.invert = mvmcOptionEnabled("MVMC_CHARGE_INVERSION");
  if (sampleStorage.invert) {
    if (!ordinarySerialCanonical(parentSize, 1) || size != 1 ||
        Nsize != Nsite || NLocSpn || (NExUpdatePath != 0 && NExUpdatePath != 1)) {
      fprintf(stderr, "Error: MVMC_CHARGE_INVERSION requires serial, real, half-filled "
              "fixed-Sz measurements without local spins, with update path 0 or 1.\n");
      MPI_Abort(comm, EXIT_FAILURE);
    }
  }
  sampleStorage.stream = size == 1 && streamCanonical(parentSize);
  const size_t configurations = sampleStorage.stream && nsample > 2 ? 2 : nsample;
  sampleActiveCount = GCCheckedMulSize(configurations, nsizeMax);
  sampleSiteCount = GCCheckedMulSize(configurations, nsite2);
  sampleProjCount = GCCheckedMulSize(configurations, nproj);
  /***** Electron Configuration ******/
  EleIdx = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), sampleActiveCount), "EleIdx");
  EleCfg = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), sampleSiteCount), "EleCfg");
  EleNum = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), sampleSiteCount), "EleNum");
  EleProjCnt = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), sampleProjCount), "EleProjCnt");
  if (FlagGrandCanonical != 0) {
    EleNumSample = (int *)GCCheckedMalloc(
        GCCheckedMulSize(sizeof(int), nsample), "EleNumSample");
  } else {
    EleNumSample = NULL;
  }
//[s] MERGE BY TM
  EleSpn = iFlgOrbitalGeneral ? GCCheckedMalloc(
      GCCheckedMulSize(sizeof(*EleSpn), sampleActiveCount), "EleSpn") : NULL;
//[e] MERGE BY TM
  logSqPfFullSlater = (double *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(double), configurations), "logSqPfFullSlater");
  BFAllocRuntime(comm);
  bfWorkIntCount = BFWorkIntCount();
  nbfwork = GCNonnegativeSize(bfWorkIntCount, "BF workspace count");
  packCount = GCCheckedAddSize(nsizeMax, nsite2);
  packCount = GCCheckedAddSize(packCount, nsite2);
  packCount = GCCheckedAddSize(packCount, nproj);
  packCount = GCCheckedAddSize(packCount, nbfwork);
  packCount = GCCheckedAddSize(packCount, nsizeMax);

  TmpEleIdx = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), packCount), "temporary electron pack");
  TmpEleCfg = TmpEleIdx + nsizeMax;
  TmpEleNum = TmpEleCfg + nsite2;
  TmpEleProjCnt = TmpEleNum + nsite2;
//[s] MERGE BY TM
  TmpEleProjBFCnt = (nbfwork > 0) ? TmpEleProjCnt + nproj : NULL;
  TmpEleSpn = TmpEleProjCnt + nproj + nbfwork;
//[e] MERGE BY TM

  BurnEleIdx = (int *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(int), packCount), "burn-in electron pack");
  BurnEleCfg = BurnEleIdx + nsizeMax;
  BurnEleNum = BurnEleCfg + nsite2;
  BurnEleProjCnt = BurnEleNum + nsite2;
  BurnEleSpn = BurnEleProjCnt + nproj + nbfwork;

//RBM
  if (FlagRBM) {
    const size_t width = GCCheckedAddSize(NRBM_PhysLayerIdx, Nneuron);
    RBMCnt = GCCheckedMalloc(GCCheckedMulSize(GCCheckedMulSize(nsample, width),
                                              sizeof(*RBMCnt)), "saved RBM counts");
    TmpRBMCnt = (double complex*)malloc( sizeof(double complex)*(NRBM_PhysLayerIdx+Nneuron) );
    BurnRBMCnt = (double complex*)malloc( sizeof(double complex)*(NRBM_PhysLayerIdx+Nneuron) );
  }
//RBM

  /***** Slater Elements ******/
  slaterBlock = GCCheckedMulSize(nsite2, nsite2);
  slaterCount = GCCheckedMulSize(nqp, slaterBlock);
  invBlock = GCCheckedMulSize(nsizeMax, nsizeMax);
  invMatrixCount = GCCheckedMulSize(nqp, invBlock);
  invCount = GCCheckedAddSize(invMatrixCount, nqp);
  SlaterElm = (double complex *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(double complex), slaterCount), "SlaterElm");
  InvM = (double complex *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(double complex), invCount), "InvM/PfM");
  PfM = InvM + invMatrixCount;
  if (!AllComplexFlag) allocateRealMatrices(slaterCount, invMatrixCount);

  /***** Quantum Projection *****/
  QPFullWeight = (double complex *)GCCheckedMalloc(
      GCCheckedMulSize(sizeof(double complex), qpCount), "QP weights/spin nodes");
  QPFixWeight= QPFullWeight + nqp;
  SPGLCos    = QPFixWeight + nfix;
  SPGLSin    = SPGLCos + ngauss;
  SPGLCosSin = SPGLSin + ngauss;
  SPGLCosCos = SPGLCosSin + ngauss;
  SPGLSinSin = SPGLCosCos + ngauss;

  /***** Stochastic Reconfiguration *****/
  if (NVMCCalMode == 0) {
    SRConfigureStorage(comm);
    const SRLayout layout = SRBufferLayout();
    const size_t rows = (size_t)layout.rows;
    const size_t overlap = (size_t)layout.moments - rows;
    const int real = AllComplexFlag == 0;
    if (real) {
      SROptOO_real = GCCheckedMalloc(
          GCCheckedMulSize(layout.elements, sizeof(*SROptOO_real)), "real SR");
      SROptHO_real = SROptOO_real + overlap;
      SROptO_real = SROptOO_real + layout.moments;
      SROptOO = SROptHO = NULL;
      SROptO = GCCheckedMalloc(
          GCCheckedMulSize(rows, 2*sizeof(*SROptO)), "SR derivatives");
    } else {
      SROptOO = GCCheckedMalloc(
          GCCheckedMulSize(layout.elements, sizeof(*SROptOO)), "complex SR");
      SROptHO = SROptOO + overlap;
      SROptO = SROptOO + layout.moments;
      SROptOO_real = SROptHO_real = SROptO_real = NULL;
    }

    if (NSRCG != 0 || NStoreO != 0) {
      const size_t count = GCCheckedMulSize(rows, nsample);
      if (real)
        SROptO_Store_real = GCCheckedMalloc(
            GCCheckedMulSize(count, sizeof(*SROptO_Store_real)), "real stored O");
      else
        SROptO_Store = GCCheckedMalloc(
            GCCheckedMulSize(count, sizeof(*SROptO_Store)), "complex stored O");
    }
    /* StoreOptData and CalcAveVar use int offsets. */
    const size_t records = GCCheckedMulSize(
        GCNonnegativeSize(NSROptItrSmp, "NSROptItrSmp"), GCCheckedAddSize(npara, 2));
    GCCheckedSizeToInt(records, "SR parameter history");
    SROptData = GCCheckedMalloc(
        GCCheckedMulSize(records, sizeof(*SROptData)), "SR parameter history");
  }

  /***** Physical Quantity *****/
  if(NVMCCalMode==1){
    PhysCisAjs  = (double complex*)malloc(sizeof(double complex)
                    *(NCisAjs+NCisAjsCktAlt+NCisAjsCktAltDC+NCisAjs+NCisAjsCktAltDC + NTwist));
    PhysCisAjsCktAlt   = PhysCisAjs       + NCisAjs;
    PhysCisAjsCktAltDC = PhysCisAjsCktAlt + NCisAjsCktAlt;
    PhysTwist = PhysCisAjsCktAltDC + NCisAjsCktAltDC;
    LocalCisAjs = PhysTwist + NTwist;
    //LocalCisAjs = PhysCisAjsCktAltDC + NCisAjsCktAltDC;
    LocalCisAjsCktAltDC = LocalCisAjs + NCisAjs;
    if (NNBodyG > 0) {
      PhysNBodyG = (double complex*)malloc(sizeof(double complex)*NNBodyG);
    } else {
      PhysNBodyG = NULL;
    }
    if (NAnomalousG > 0) {
      PhysAnomalousG = (double complex*)GCCheckedMalloc(
          GCCheckedMulSize(sizeof(double complex), (size_t)NAnomalousG),
          "PhysAnomalousG");
    } else {
      PhysAnomalousG = NULL;
    }

    if(NLanczosMode>0 && NLanczosStep==1){
      QQQQ = (double complex*)malloc(sizeof(double complex)
        *(NLSHam*NLSHam*NLSHam*NLSHam + NLSHam*NLSHam) );
      LSLQ = QQQQ + NLSHam*NLSHam*NLSHam*NLSHam;
      //for real
      QQQQ_real = (double*)malloc(sizeof(double)
      *(NLSHam*NLSHam*NLSHam*NLSHam + NLSHam*NLSHam) );
      LSLQ_real = QQQQ_real + NLSHam*NLSHam*NLSHam*NLSHam;

      if(NLanczosMode>1){
        QCisAjsQ = (double complex*)malloc(sizeof(double complex)
          *(NLSHam*NLSHam*NCisAjs + NLSHam*NLSHam*(NCisAjsCktAltDC+NCisAjsCktAlt) + NLSHam*NCisAjs) );
        QCisAjsCktAltQ = QCisAjsQ + NLSHam*NLSHam*NCisAjs;
        QCisAjsCktAltQDC = QCisAjsCktAltQ + NLSHam*NLSHam*NCisAjsCktAlt;
        LSLCisAjs = QCisAjsCktAltQDC + NLSHam*NLSHam*NCisAjsCktAltDC;
        //for real
        QCisAjsQ_real = (double *)malloc(sizeof(double )
        *(NLSHam*NLSHam*NCisAjs + NLSHam*NLSHam*(NCisAjsCktAltDC+NCisAjsCktAlt) + NLSHam*NCisAjs) );
        QCisAjsCktAltQ_real = QCisAjsQ_real + NLSHam*NLSHam*NCisAjs;
        QCisAjsCktAltQDC_real = QCisAjsCktAltQ_real + NLSHam*NLSHam*NCisAjsCktAlt;
        LSLCisAjs_real = QCisAjsCktAltQDC_real + NLSHam*NLSHam*NCisAjsCktAltDC;

      }
    }
    if(NLanczosMode>0){
      size_t sampleCount;
      if(NVMCSample <= 0 ||
         (size_t)NVMCSample >
             SIZE_MAX / POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH ||
         NVMCSample >
             INT_MAX / POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH) {
        int rank = 0;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        if(rank == 0) {
          fprintf(stderr,
                  "Error: power-Lanczos support audit requires a positive "
                  "representable sample count.\n");
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
      PowerLanczosSupportSampleCapacity = NVMCSample;
      sampleCount = (size_t)PowerLanczosSupportSampleCapacity;
      PowerLanczosSupportSampleData = (double*)CheckedLanczos2Calloc(
          sampleCount * POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH,
          sizeof(double));
    }
    if(NLanczosMode>0 && NLanczosStep==2){
      const size_t sampleCount = (size_t)NVMCSample;
      if(NVMCSample <= 0) {
        int rank = 0;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        if(rank == 0) {
          fprintf(stderr,
                  "Error: Lanczos2 requires a positive NVMCSample.\n");
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
      if(AllComplexFlag==0){
        LS2Moment_real = (double*)CheckedLanczos2Calloc(
            LANCZOS2_MOMENT_COUNT + LANCZOS2_POWER_COUNT,
            sizeof(double));
        LS2LocalPower_real = LS2Moment_real + LANCZOS2_MOMENT_COUNT;
        LS2SamplePower_real = (double*)CheckedLanczos2Calloc(
            sampleCount * LANCZOS2_POWER_COUNT, sizeof(double));
      }else{
        LS2Moment = (double complex*)CheckedLanczos2Calloc(
            LANCZOS2_MOMENT_COUNT + LANCZOS2_POWER_COUNT,
            sizeof(double complex));
        LS2LocalPower = LS2Moment + LANCZOS2_MOMENT_COUNT;
        LS2SamplePower = (double complex*)CheckedLanczos2Calloc(
            sampleCount * LANCZOS2_POWER_COUNT,
            sizeof(double complex));
      }
      LS2SampleWeight = (double*)CheckedLanczos2Calloc(
          sampleCount, sizeof(double));
      LS2SampleValid = (unsigned char*)CheckedLanczos2Calloc(
          sampleCount, sizeof(unsigned char));
    }
  }

  initializeWorkSpaceAll();
  return;
}

void FreeMemory() {
  FreeWorkSpaceAll();
#ifdef MVMC_CUDA
  cudaLUDestroy(sampleStorage.pairs.lu);
  free(sampleStorage.pairs.rowMap);
  sampleStorage.pairs = (PairTile){0};
#endif

  if(NVMCCalMode==1){
    free(PhysCisAjs);
    free(PhysNBodyG);
    free(PhysAnomalousG);
    if(NLanczosMode>0 && NLanczosStep==1){
      free(QQQQ);
      free(QQQQ_real);
      if(NLanczosMode>1){
        free(QCisAjsQ);
        free(QCisAjsQ_real);
      }
    }
    if(NLanczosMode>0 && NLanczosStep==2){
      free(LS2Moment);
      free(LS2Moment_real);
      free(LS2SamplePower);
      free(LS2SamplePower_real);
      free(LS2SampleWeight);
      free(LS2SampleValid);
    }
    if(NLanczosMode>0){
      free(PowerLanczosSupportSampleData);
    }
  }

  if(NVMCCalMode==0){
    free(SROptData);
    if (AllComplexFlag == 0) free(SROptO);
    free(SROptOO_real);
    free(SROptOO);
    if(NSRCG!=0 || NStoreO!=0){
      if(AllComplexFlag==0){ //real & sz=0
        free(SROptO_Store_real);
      }else{
        free(SROptO_Store);
      }
    }
  }

  free(QPFullWeight);

  free(InvM);
  free(SlaterElm);

  if (AllComplexFlag == 0){
    free(InvM_real);
    free(SlaterElm_real);
  }
  BFFreeRuntime();

  free(BurnEleIdx);
  free(TmpEleIdx);
  free(logSqPfFullSlater);
  free(EleProjCnt);
  free(EleIdx);
  free(EleNum);
  free(EleNumSample);
  free(EleSpn);
  free(EleCfg);

  return;
}

#endif
