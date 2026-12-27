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
/*-------------------------------------------------------------
 * Variational Monte Carlo
 * calculate physical quantities
 *-------------------------------------------------------------
 * by Satoshi Morita 
 *-------------------------------------------------------------*/
#ifndef _SRC_VMCCAL_FSZ
#define _SRC_VMCCAL_FSZ

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vmccal_fsz.h"
#include "matrix.h"
#include "calham_fsz_real.h"
#include "calham_fsz.h"
#include "calgrn_fsz.h"
#include "backflow.h"
#include "backflow_nbody.h"
#include "locgrn_fsz.h"
#include "lslocgrn_fsz.h"
#include "lslocgrn_bf_fsz.h"
#include "nbody_operator.h"
#include "projection.h"
#include "qp.h"
#include "sector_projection.h"
#include "slater.h"

typedef struct {
  BFNBodyScratchSizes sizes;
  BFNBodyScratch scratch;
  int *intBase;
  double complex *complexBase;
  double *doubleBase;
} BFFSZNBodyDiagScratch;

static int BFFSZNBodyDiagSizeMul(size_t left, size_t right,
                                 size_t *value) {
  if(value == NULL || (right != 0 && left > SIZE_MAX/right)) return -1;
  *value = left*right;
  return 0;
}

static void *BFFSZNBodyDiagAlloc(size_t count, size_t width) {
  size_t bytes;
  if(count == 0
     || BFFSZNBodyDiagSizeMul(count, width, &bytes) != 0) {
    return NULL;
  }
  return malloc(bytes);
}

static int BFFSZNBodyDiagScratchInit(BFFSZNBodyDiagScratch *owned) {
  if(owned == NULL) return -1;
  memset(owned, 0, sizeof(*owned));
  if(GetBFNBodyScratchSizes(4, 1, &owned->sizes) != BF_NBODY_OK) {
    return -1;
  }
  owned->intBase =
      (int *)BFFSZNBodyDiagAlloc(owned->sizes.intCount, sizeof(int));
  owned->complexBase = (double complex *)BFFSZNBodyDiagAlloc(
      owned->sizes.complexCount, sizeof(double complex));
  owned->doubleBase = (double *)BFFSZNBodyDiagAlloc(
      owned->sizes.doubleCount, sizeof(double));
  if(owned->intBase == NULL || owned->complexBase == NULL
     || owned->doubleBase == NULL) {
    return -1;
  }
  return BindBFNBodyScratch(
      &owned->sizes, owned->intBase, owned->sizes.intCount,
      owned->complexBase, owned->sizes.complexCount,
      owned->doubleBase, owned->sizes.doubleCount, &owned->scratch)
      == BF_NBODY_OK ? 0 : -1;
}

static void BFFSZNBodyDiagScratchFree(BFFSZNBodyDiagScratch *owned) {
  if(owned == NULL) return;
  free(owned->intBase);
  free(owned->complexBase);
  free(owned->doubleBase);
  memset(owned, 0, sizeof(*owned));
}

static int BFFSZNBodyDiagResultMatches(
    BFNBodyResult result, int reducedOrder, double complex reference,
    double tolerance) {
  const BFNBodyStatus expectedStatus =
      cabs(reference) == 0.0 ? BF_NBODY_PHYSICAL_ZERO : BF_NBODY_OK;
  const BFNBodyStage expectedStage =
      cabs(reference) == 0.0 ? BF_NBODY_STAGE_RATIO
                             : BF_NBODY_STAGE_NONE;
  return result.status == expectedStatus && result.stage == expectedStage
      && result.detail == BF_NBODY_DETAIL_NONE
      && result.reducedOrder == reducedOrder
      && isfinite(creal(result.value)) && isfinite(cimag(result.value))
      && cabs(result.value-reference) <= tolerance;
}

static void BFFSZNBodyDiagCopyState(
    BFNBodyScratch *scratch, const int *eleIdx, const int *eleCfg,
    const int *eleNum, const int *eleProjCnt, const int *eleSpn,
    const int *eleProjBFCnt) {
  memcpy(scratch->eleIdx, eleIdx, (size_t)Nsize*sizeof(int));
  memcpy(scratch->eleCfg, eleCfg, (size_t)Nsite2*sizeof(int));
  memcpy(scratch->eleNum, eleNum, (size_t)Nsite2*sizeof(int));
  memcpy(scratch->eleSpn, eleSpn, (size_t)Nsize*sizeof(int));
  if(NProj > 0) {
    memcpy(scratch->projCnt, eleProjCnt, (size_t)NProj*sizeof(int));
  }
  memcpy(scratch->projBFCnt, eleProjBFCnt,
         (size_t)16*(size_t)Nsite*(size_t)Nrange*sizeof(int));
}

static int BFFSZNBodyDiagDirectValue(
    int n, const int *rsi, const int *rsj, double complex ip,
    const int *eleIdx, const int *eleCfg, const int *eleNum,
    const int *eleProjCnt, const int *eleSpn,
    const int *eleProjBFCnt, BFNBodyScratch *scratch,
    NBodyReduction *reductionOut, double complex *valueOut) {
  NBodyReduction reduction;
  double complex value;

  if(scratch == NULL || reductionOut == NULL || valueOut == NULL
     || !ValidateBFNBodyScratch(scratch, n, 1)
     || ReduceNBodyTerm(
            n, rsi, rsj, eleNum, Nsite2, scratch->rsi, scratch->rsj,
            scratch->maxOrder, &reduction) != 0
     || reduction.kind != NBODY_REDUCED_HOPS
     || reduction.order < 1 || reduction.order > 2) {
    return -1;
  }
  BFFSZNBodyDiagCopyState(
      scratch, eleIdx, eleCfg, eleNum, eleProjCnt, eleSpn,
      eleProjBFCnt);
  if(reduction.order == 1) {
    const int target = scratch->rsi[0];
    const int source = scratch->rsj[0];
    value = GreenFunc1BF_fsz2_workspace(
        target%Nsite, source%Nsite, target/Nsite, source/Nsite, ip,
        scratch->eleIdx, scratch->eleCfg, scratch->eleNum, eleProjCnt,
        scratch->eleSpn, scratch->projCnt, eleProjBFCnt,
        scratch->projBFCnt, scratch->greenBuffer, scratch->pfBufM,
        scratch->affected, scratch->hopIntWork,
        (int)scratch->sizes.hopIntWorkCount, scratch->pfIWork,
        scratch->pfWork, scratch->pfRWork);
  } else {
    const int target0 = scratch->rsi[0];
    const int source0 = scratch->rsj[0];
    const int target1 = scratch->rsi[1];
    const int source1 = scratch->rsj[1];
    value = GreenFunc2BF_fsz2(
        target0%Nsite, source0%Nsite, target1%Nsite, source1%Nsite,
        target0/Nsite, source0/Nsite, target1/Nsite, source1/Nsite,
        ip, scratch->eleIdx, scratch->eleCfg, scratch->eleNum,
        eleProjCnt, scratch->eleSpn, scratch->projCnt, eleProjBFCnt,
        scratch->projBFCnt, scratch->greenBuffer, scratch->affected,
        scratch->hopIntWork, (int)scratch->sizes.hopIntWorkCount,
        scratch->pfIWork, scratch->pfRWork, scratch->pfBufM,
        scratch->pfWork);
  }
  if(memcmp(scratch->eleIdx, eleIdx, (size_t)Nsize*sizeof(int)) != 0
     || memcmp(scratch->eleCfg, eleCfg,
               (size_t)Nsite2*sizeof(int)) != 0
     || memcmp(scratch->eleNum, eleNum,
               (size_t)Nsite2*sizeof(int)) != 0
     || memcmp(scratch->eleSpn, eleSpn,
               (size_t)Nsize*sizeof(int)) != 0) {
    return -1;
  }
  *reductionOut = reduction;
  *valueOut = (double)reduction.sign*value;
  return isfinite(creal(*valueOut)) && isfinite(cimag(*valueOut))
      ? 0 : -1;
}

static int BFFSZNBodyDiagFullRebuildValue(
    int n, const int *rsi, const int *rsj, double complex ip,
    const int *eleIdx, const int *eleCfg, const int *eleNum,
    const int *eleProjCnt, const int *eleSpn,
    const int *eleProjBFCnt, BFNBodyScratch *scratch,
    NBodyReduction *reductionOut, double complex *valueOut) {
  NBodyReduction reduction;
  double complex ipNew;
  double projRatio;
  int pfDetail = 0;
  int k;

  if(scratch == NULL || reductionOut == NULL || valueOut == NULL
     || !ValidateBFNBodyScratch(scratch, n, 1)
     || ReduceNBodyTerm(
            n, rsi, rsj, eleNum, Nsite2, scratch->rsi, scratch->rsj,
            scratch->maxOrder, &reduction) != 0
     || reduction.kind != NBODY_REDUCED_HOPS
     || reduction.order < 3 || reduction.order > 4) {
    return -1;
  }
  BFFSZNBodyDiagCopyState(
      scratch, eleIdx, eleCfg, eleNum, eleProjCnt, eleSpn,
      eleProjBFCnt);
  for(k=0;k<reduction.order;k++) {
    const int source = scratch->rsj[k];
    const int target = scratch->rsi[k];
    const int electron = eleCfg[source];
    int l;
    if(electron < 0 || electron >= Nsize
       || eleNum[source] != 1 || eleNum[target] != 0
       || eleIdx[electron] != source%Nsite
       || eleSpn[electron] != source/Nsite) {
      return -1;
    }
    for(l=0;l<k;l++) {
      if(scratch->moved[l] == electron
         || scratch->rsi[l] == target || scratch->rsj[l] == source) {
        return -1;
      }
    }
    scratch->moved[k] = electron;
  }
  for(k=0;k<reduction.order;k++) {
    scratch->eleCfg[scratch->rsj[k]] = -1;
    scratch->eleNum[scratch->rsj[k]] = 0;
  }
  for(k=0;k<reduction.order;k++) {
    const int target = scratch->rsi[k];
    const int electron = scratch->moved[k];
    scratch->eleCfg[target] = electron;
    scratch->eleNum[target] = 1;
    scratch->eleIdx[electron] = target%Nsite;
    scratch->eleSpn[electron] = target/Nsite;
  }
  MakeProjCnt(scratch->projCnt, scratch->eleNum);
  MakeProjBFCnt(scratch->projBFCnt, scratch->eleNum);
  if(!IsSectorStateAllowed(scratch->eleNum)) {
    *reductionOut = reduction;
    *valueOut = 0.0+0.0*I;
    return 0;
  }
  MakeSlaterElmBF_fsz_to_serial(
      scratch->slater, scratch->eleNum, scratch->projBFCnt);
  if(CalculatePfM_BF_from_workspace(
         scratch->slater, scratch->eleIdx, scratch->eleSpn,
         0, NQPFull, scratch->candidatePf, &pfDetail, scratch->pfBufM,
         scratch->pfIWork, scratch->pfWork, LapackLWork,
         scratch->pfRWork) != BF_PF_OK) {
    return -1;
  }
  ipNew = CalculateIP_fcmp(
      scratch->candidatePf, 0, NQPFull, MPI_COMM_SELF);
  projRatio = ProjRatio(scratch->projCnt, eleProjCnt);
  *reductionOut = reduction;
  *valueOut =
      (double)reduction.sign*conj(projRatio*ipNew/ip);
  return isfinite(creal(*valueOut)) && isfinite(cimag(*valueOut))
      ? 0 : -1;
}

static void BFFSZNBodyDiagRecordComparison(
    BFNBodyResult result, int reducedOrder, double complex reference,
    double tolerance, int *count, int *failures, double *maxDiff,
    double *maxImag) {
  const double diff = cabs(result.value-reference);
  (*count)++;
  if(!BFFSZNBodyDiagResultMatches(
         result, reducedOrder, reference, tolerance)) {
    (*failures)++;
  }
  if(diff > *maxDiff) *maxDiff = diff;
  if(fabs(cimag(result.value)) > *maxImag) {
    *maxImag = fabs(cimag(result.value));
  }
}

static int dumpBFFSZNBodyDispatchCheck(
    const char *path, double complex ip, const int *eleIdx,
    const int *eleCfg, const int *eleNum, const int *eleProjCnt,
    const int *eleSpn, const int *eleProjBFCnt) {
  const double tolerance = 1.0e-11;
  size_t slaterCount;
  size_t invCount;
  size_t projBFCount;
  size_t squareCount;
  BFFSZNBodyDiagScratch evaluator;
  BFFSZNBodyDiagScratch reference;
  double complex *slaterBefore = NULL;
  double complex *invBefore = NULL;
  double complex *pfBefore = NULL;
  int *idxBefore = NULL;
  int *cfgBefore = NULL;
  int *numBefore = NULL;
  int *projBefore = NULL;
  int *spnBefore = NULL;
  int *projBFBefore = NULL;
  int *occupied = NULL;
  int *empty = NULL;
  int occupiedCount = 0;
  int emptyCount = 0;
  int scalarCount = 0;
  int zeroCount = 0;
  int contraction1Count = 0;
  int direct1SpinConservingCount = 0;
  int direct1SpinChangingCount = 0;
  int direct2SpinConservingCount = 0;
  int direct2MixedCount = 0;
  int direct2SpinChangingCount = 0;
  int rebuild3Count = 0;
  int rebuild4Count = 0;
  int aliasRejectionCount = 0;
  int contractFailures = 0;
  int setupFailures = 0;
  int staleBaseRejectionCount = 0;
  int callerStateChanged = 0;
  int globalStateChanged = 0;
  double maxDirectDiff = 0.0;
  double maxRebuildDiff = 0.0;
  double maxImag = 0.0;
  const long long stateChecksBefore = BFNBodyStateCheckCount;
  const long long stateCheckFailuresBefore =
      BFNBodyStateCheckFailureCount;
  FILE *fp = NULL;
  int orbital;
  int a, b, c, d;
  int status = -1;

  memset(&evaluator, 0, sizeof(evaluator));
  memset(&reference, 0, sizeof(reference));
  if(path == NULL
     || BFFSZNBodyDiagSizeMul(
            (size_t)Nsite2, (size_t)Nsite2, &squareCount) != 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)NQPFull, squareCount, &slaterCount) != 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)Nsize, (size_t)Nsize, &squareCount) != 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)NQPFull, squareCount, &invCount) != 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)Nsite, (size_t)Nrange, &squareCount) != 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)16, squareCount, &projBFCount) != 0
     || BFFSZNBodyDiagScratchInit(&evaluator) != 0
     || BFFSZNBodyDiagScratchInit(&reference) != 0) {
    goto cleanup;
  }
  slaterBefore = (double complex *)BFFSZNBodyDiagAlloc(
      slaterCount, sizeof(double complex));
  invBefore = (double complex *)BFFSZNBodyDiagAlloc(
      invCount, sizeof(double complex));
  pfBefore = (double complex *)BFFSZNBodyDiagAlloc(
      (size_t)NQPFull, sizeof(double complex));
  idxBefore =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsize, sizeof(int));
  cfgBefore =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsite2, sizeof(int));
  numBefore =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsite2, sizeof(int));
  if(NProj > 0) {
    projBefore =
        (int *)BFFSZNBodyDiagAlloc((size_t)NProj, sizeof(int));
  }
  spnBefore =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsize, sizeof(int));
  projBFBefore =
      (int *)BFFSZNBodyDiagAlloc(projBFCount, sizeof(int));
  occupied =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsite2, sizeof(int));
  empty =
      (int *)BFFSZNBodyDiagAlloc((size_t)Nsite2, sizeof(int));
  if(slaterBefore == NULL || invBefore == NULL || pfBefore == NULL
     || idxBefore == NULL || cfgBefore == NULL || numBefore == NULL
     || (NProj > 0 && projBefore == NULL) || spnBefore == NULL
     || projBFBefore == NULL || occupied == NULL || empty == NULL) {
    goto cleanup;
  }
  memcpy(slaterBefore, SlaterElmBF,
         slaterCount*sizeof(double complex));
  memcpy(invBefore, InvM, invCount*sizeof(double complex));
  memcpy(pfBefore, PfM, (size_t)NQPFull*sizeof(double complex));
  memcpy(idxBefore, eleIdx, (size_t)Nsize*sizeof(int));
  memcpy(cfgBefore, eleCfg, (size_t)Nsite2*sizeof(int));
  memcpy(numBefore, eleNum, (size_t)Nsite2*sizeof(int));
  if(NProj > 0) {
    memcpy(projBefore, eleProjCnt, (size_t)NProj*sizeof(int));
  }
  memcpy(spnBefore, eleSpn, (size_t)Nsize*sizeof(int));
  memcpy(projBFBefore, eleProjBFCnt, projBFCount*sizeof(int));
  for(orbital=0;orbital<Nsite2;orbital++) {
    if(eleNum[orbital] == 1) occupied[occupiedCount++] = orbital;
    else empty[emptyCount++] = orbital;
  }
  if(occupiedCount < 4 || emptyCount < 4) {
    setupFailures++;
    goto write_dump;
  }

  {
    const int rsi[1] = {occupied[0]};
    const int rsj[1] = {occupied[0]};
    const BFNBodyResult result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt, eleSpn,
        eleProjBFCnt, &evaluator.scratch);
    scalarCount++;
    if(result.status != BF_NBODY_OK
       || result.stage != BF_NBODY_STAGE_REDUCE
       || result.reducedOrder != 0
       || cabs(result.value-(1.0+0.0*I)) > tolerance) {
      contractFailures++;
    }
  }
  {
    const int rsi[1] = {empty[0]};
    const int rsj[1] = {empty[0]};
    const BFNBodyResult result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt, eleSpn,
        eleProjBFCnt, &evaluator.scratch);
    zeroCount++;
    if(result.status != BF_NBODY_PHYSICAL_ZERO
       || result.stage != BF_NBODY_STAGE_REDUCE
       || result.reducedOrder != 0 || cabs(result.value) != 0.0) {
      contractFailures++;
    }
  }

  for(a=0;a<occupiedCount;a++) {
    for(b=0;b<emptyCount;b++) {
      const int rsi[1] = {empty[b]};
      const int rsj[1] = {occupied[a]};
      NBodyReduction reduction;
      double complex direct;
      BFNBodyResult result;
      int *count = (empty[b]/Nsite == occupied[a]/Nsite)
          ? &direct1SpinConservingCount : &direct1SpinChangingCount;
      if(BFFSZNBodyDiagDirectValue(
             1, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt,
             eleSpn, eleProjBFCnt, &reference.scratch,
             &reduction, &direct) != 0) {
        setupFailures++;
        continue;
      }
      result = GreenFuncNBF_fsz(
          1, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt,
          eleSpn, eleProjBFCnt, &evaluator.scratch);
      BFFSZNBodyDiagRecordComparison(
          result, 1, direct, tolerance, count, &contractFailures,
          &maxDirectDiff, &maxImag);
    }
  }

  for(a=0;a<occupiedCount;a++) {
    for(b=a+1;b<occupiedCount;b++) {
      for(c=0;c<emptyCount;c++) {
        for(d=0;d<emptyCount;d++) {
          int spinChanges;
          int *count = NULL;
          int rsi[2];
          int rsj[2];
          NBodyReduction reduction;
          double complex direct;
          BFNBodyResult result;
          if(c == d) continue;
          rsi[0] = empty[c];
          rsi[1] = empty[d];
          rsj[0] = occupied[a];
          rsj[1] = occupied[b];
          spinChanges =
              (rsi[0]/Nsite != rsj[0]/Nsite)
              + (rsi[1]/Nsite != rsj[1]/Nsite);
          if(spinChanges == 0) count = &direct2SpinConservingCount;
          else if(spinChanges == 1) count = &direct2MixedCount;
          else count = &direct2SpinChangingCount;
          if(BFFSZNBodyDiagDirectValue(
                 2, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
                 eleProjCnt, eleSpn, eleProjBFCnt, &reference.scratch,
                 &reduction, &direct) != 0) {
            setupFailures++;
            continue;
          }
          result = GreenFuncNBF_fsz(
              2, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
              eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
          BFFSZNBodyDiagRecordComparison(
              result, 2, direct, tolerance, count, &contractFailures,
              &maxDirectDiff, &maxImag);
        }
      }
    }
  }

  {
    const int rsi[3] = {
        occupied[2], empty[0], occupied[1]
    };
    const int rsj[3] = {
        occupied[0], occupied[2], occupied[1]
    };
    NBodyReduction reduction;
    double complex direct;
    BFNBodyResult result;
    if(BFFSZNBodyDiagDirectValue(
           3, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt,
           eleSpn, eleProjBFCnt, &reference.scratch,
           &reduction, &direct) != 0 || reduction.order != 1) {
      setupFailures++;
    } else {
      result = GreenFuncNBF_fsz(
          3, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt,
          eleSpn, eleProjBFCnt, &evaluator.scratch);
      BFFSZNBodyDiagRecordComparison(
          result, 1, direct, tolerance, &contraction1Count,
          &contractFailures, &maxDirectDiff, &maxImag);
    }
  }

  {
    const int rsi[1] = {empty[0]};
    const int rsj[1] = {occupied[0]};
    BFNBodyResult result;
    memcpy(evaluator.scratch.eleSpn, eleSpn,
           (size_t)Nsize*sizeof(int));
    result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum, eleProjCnt,
        evaluator.scratch.eleSpn, eleProjBFCnt, &evaluator.scratch);
    aliasRejectionCount++;
    if(result.status != BF_NBODY_INVALID_ARGUMENT
       || result.stage != BF_NBODY_STAGE_CANDIDATE
       || result.detail != BF_NBODY_DETAIL_NONE
       || result.reducedOrder != 0
       || cabs(result.value) != 0.0
       || memcmp(evaluator.scratch.eleSpn, eleSpn,
                 (size_t)Nsize*sizeof(int)) != 0) {
      contractFailures++;
    }
  }

  for(a=0;a<emptyCount;a++) {
    for(b=0;b<emptyCount;b++) {
      for(c=0;c<emptyCount;c++) {
        int rsi[3];
        const int rsj[3] = {
            occupied[0], occupied[1], occupied[2]
        };
        NBodyReduction reduction;
        double complex full;
        BFNBodyResult result;
        if(a == b || a == c || b == c) continue;
        rsi[0] = empty[a];
        rsi[1] = empty[b];
        rsi[2] = empty[c];
        if(BFFSZNBodyDiagFullRebuildValue(
               3, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
               eleProjCnt, eleSpn, eleProjBFCnt, &reference.scratch,
               &reduction, &full) != 0) {
          setupFailures++;
          continue;
        }
        result = GreenFuncNBF_fsz(
            3, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
            eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
        BFFSZNBodyDiagRecordComparison(
            result, 3, full, tolerance, &rebuild3Count,
            &contractFailures, &maxRebuildDiff, &maxImag);
      }
    }
  }

  for(a=0;a<4;a++) {
    for(b=0;b<4;b++) {
      for(c=0;c<4;c++) {
        for(d=0;d<4;d++) {
          int rsi[4];
          const int rsj[4] = {
              occupied[0], occupied[1], occupied[2], occupied[3]
          };
          NBodyReduction reduction;
          double complex full;
          BFNBodyResult result;
          if(a == b || a == c || a == d || b == c
             || b == d || c == d) continue;
          rsi[0] = empty[a];
          rsi[1] = empty[b];
          rsi[2] = empty[c];
          rsi[3] = empty[d];
          if(BFFSZNBodyDiagFullRebuildValue(
                 4, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
                 eleProjCnt, eleSpn, eleProjBFCnt, &reference.scratch,
                 &reduction, &full) != 0) {
            setupFailures++;
            continue;
          }
          result = GreenFuncNBF_fsz(
              4, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
              eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
          BFFSZNBodyDiagRecordComparison(
              result, 4, full, tolerance, &rebuild4Count,
              &contractFailures, &maxRebuildDiff, &maxImag);
        }
      }
    }
  }

  if(BFNBodyStateCheckEnabled) {
    const int rsi[1] = {empty[0]};
    const int rsj[1] = {occupied[0]};
    double complex saved;
    BFNBodyResult result;

    saved = SlaterElmBF[0];
    SlaterElmBF[0] = saved+(1.0+0.5*I);
    result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
        eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
    SlaterElmBF[0] = saved;
    staleBaseRejectionCount++;
    if(result.status != BF_NBODY_WORKSPACE_ERROR
       || result.stage != BF_NBODY_STAGE_DISPATCH
       || result.detail != BF_NBODY_DETAIL_BASE_STATE_STALE
       || result.reducedOrder != 0 || cabs(result.value) != 0.0) {
      contractFailures++;
    }

    saved = PfM[0];
    PfM[0] = saved+(1.0+0.5*I);
    result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
        eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
    PfM[0] = saved;
    staleBaseRejectionCount++;
    if(result.status != BF_NBODY_WORKSPACE_ERROR
       || result.stage != BF_NBODY_STAGE_DISPATCH
       || result.detail != BF_NBODY_DETAIL_BASE_STATE_STALE
       || result.reducedOrder != 0 || cabs(result.value) != 0.0) {
      contractFailures++;
    }

    saved = InvM[0];
    InvM[0] = saved+(1.0+0.5*I);
    result = GreenFuncNBF_fsz(
        1, rsi, rsj, ip, eleIdx, eleCfg, eleNum,
        eleProjCnt, eleSpn, eleProjBFCnt, &evaluator.scratch);
    InvM[0] = saved;
    staleBaseRejectionCount++;
    if(result.status != BF_NBODY_WORKSPACE_ERROR
       || result.stage != BF_NBODY_STAGE_DISPATCH
       || result.detail != BF_NBODY_DETAIL_BASE_STATE_STALE
       || result.reducedOrder != 0 || cabs(result.value) != 0.0) {
      contractFailures++;
    }
  }

  callerStateChanged =
      memcmp(eleIdx, idxBefore, (size_t)Nsize*sizeof(int)) != 0
      || memcmp(eleCfg, cfgBefore, (size_t)Nsite2*sizeof(int)) != 0
      || memcmp(eleNum, numBefore, (size_t)Nsite2*sizeof(int)) != 0
      || (NProj > 0
          && memcmp(eleProjCnt, projBefore,
                    (size_t)NProj*sizeof(int)) != 0)
      || memcmp(eleSpn, spnBefore, (size_t)Nsize*sizeof(int)) != 0
      || memcmp(eleProjBFCnt, projBFBefore,
                projBFCount*sizeof(int)) != 0;
  globalStateChanged =
      memcmp(SlaterElmBF, slaterBefore,
             slaterCount*sizeof(double complex)) != 0
      || memcmp(InvM, invBefore,
                invCount*sizeof(double complex)) != 0
      || memcmp(PfM, pfBefore,
                (size_t)NQPFull*sizeof(double complex)) != 0;

write_dump:
  fp = fopen(path, "w");
  if(fp == NULL) goto cleanup;
  fprintf(fp, "implemented 1\n");
  fprintf(fp, "scalar %d\n", scalarCount);
  fprintf(fp, "physical_zero %d\n", zeroCount);
  fprintf(fp, "contraction1 %d\n", contraction1Count);
  fprintf(fp, "direct1_spin_conserving %d\n",
          direct1SpinConservingCount);
  fprintf(fp, "direct1_spin_changing %d\n",
          direct1SpinChangingCount);
  fprintf(fp, "direct2_spin_conserving %d\n",
          direct2SpinConservingCount);
  fprintf(fp, "direct2_mixed %d\n", direct2MixedCount);
  fprintf(fp, "direct2_spin_changing %d\n",
          direct2SpinChangingCount);
  fprintf(fp, "rebuild3 %d\n", rebuild3Count);
  fprintf(fp, "rebuild4 %d\n", rebuild4Count);
  fprintf(fp, "alias_rejections %d\n", aliasRejectionCount);
  fprintf(fp, "contract_failures %d\n", contractFailures);
  fprintf(fp, "setup_failures %d\n", setupFailures);
  fprintf(fp, "caller_state_changed %d\n", callerStateChanged);
  fprintf(fp, "global_state_changed %d\n", globalStateChanged);
  fprintf(fp, "state_checks %lld\n",
          BFNBodyStateCheckCount-stateChecksBefore);
  fprintf(fp, "state_check_failures %lld\n",
          BFNBodyStateCheckFailureCount-stateCheckFailuresBefore);
  fprintf(fp, "stale_base_rejections %d\n",
          staleBaseRejectionCount);
  fprintf(fp, "max_direct_diff %.17e\n", maxDirectDiff);
  fprintf(fp, "max_rebuild_diff %.17e\n", maxRebuildDiff);
  fprintf(fp, "max_imag %.17e\n", maxImag);
  status =
      contractFailures == 0 && setupFailures == 0
      && callerStateChanged == 0 && globalStateChanged == 0
      && scalarCount > 0 && zeroCount > 0 && contraction1Count > 0
      && direct1SpinConservingCount > 0
      && direct1SpinChangingCount > 0
      && direct2SpinConservingCount > 0 && direct2MixedCount > 0
      && direct2SpinChangingCount > 0
      && rebuild3Count > 0 && rebuild4Count > 0
      && aliasRejectionCount > 0
      && (!BFNBodyStateCheckEnabled || staleBaseRejectionCount == 3)
      && isfinite(maxDirectDiff) && maxDirectDiff <= tolerance
      && isfinite(maxRebuildDiff) && maxRebuildDiff <= tolerance
      && isfinite(maxImag) && maxImag > 1.0e-12 ? 0 : -1;

cleanup:
  if(fp != NULL) fclose(fp);
  BFFSZNBodyDiagScratchFree(&evaluator);
  BFFSZNBodyDiagScratchFree(&reference);
  free(slaterBefore);
  free(invBefore);
  free(pfBefore);
  free(idxBefore);
  free(cfgBefore);
  free(numBefore);
  free(projBefore);
  free(spnBefore);
  free(projBFBefore);
  free(occupied);
  free(empty);
  return status;
}

static int calculateBFFSZIPForFD(int *eleIdx, int *eleSpn, int *eleNum,
                                 const int *eleProjBFCnt,
                                 const int qpStart, const int qpEnd,
                                 double complex *ip) {
  int info;

  MakeSlaterElmBF_fsz(eleNum, eleProjBFCnt);
  info = CalculateMAll_BF_fsz(eleIdx, eleSpn, qpStart, qpEnd);
  *ip = CalculateIP_fcmp(PfM, qpStart, qpEnd, MPI_COMM_SELF);
  return info;
}

static void dumpBFFSZSRDiffCheck(const char *path, int *eleIdx, int *eleSpn,
                                 int *eleNum, const int *eleProjBFCnt,
                                 const int qpStart, const int qpEnd,
                                 const int sample) {
  int *const callerEleNum = eleNum;
  const int *const callerEleProjBFCnt = eleProjBFCnt;
  FILE *fp;
  double complex *diffNoBF;
  double complex *analyticPacked;
  double complex *analyticProjBF;
  double complex *analyticSlater;
  double complex *projBFStore;
  double complex *slaterStore;
  double complex *callerSlaterElmStore;
  double complex ipNoBF = 0.0 + 0.0*I;
  double complex ipBF = 0.0 + 0.0*I;
  double complex ipPlus = 0.0 + 0.0*I;
  double complex ipMinus = 0.0 + 0.0*I;
  double complex fd;
  double complex projBFAnalyticAtMax = 0.0 + 0.0*I;
  double complex projBFFDAtMax = 0.0 + 0.0*I;
  double complex orbitalAnalyticAtMax = 0.0 + 0.0*I;
  double complex orbitalFDAtMax = 0.0 + 0.0*I;
  const double h = 1.0e-6;
  double maxIdentityOrbitalDiff = 0.0;
  double maxProjBFRealDiff = 0.0;
  double maxProjBFImagDiff = 0.0;
  double maxProjBFDiff = 0.0;
  double maxOrbitalRealDiff = 0.0;
  double maxOrbitalImagDiff = 0.0;
  double maxOrbitalDiff = 0.0;
  double maxCallerSlaterRestoreDiff = 0.0;
  int maxIdentityOrbitalIdx = -1;
  int maxProjBFRealIdx = -1;
  int maxProjBFImagIdx = -1;
  int maxProjBFIdx = -1;
  int maxProjBFIsImag = 0;
  int maxOrbitalRealIdx = -1;
  int maxOrbitalImagIdx = -1;
  int maxOrbitalIdx = -1;
  int maxOrbitalIsImag = 0;
  int nonzeroProjBFFDCount = 0;
  int nonzeroOrbitalFDCount = 0;
  int nanCount = 0;
  int fdFailCount = 0;
  int negativeQPTransSignCount = 0;
  int negativeQPOptTransSignCount = 0;
  int negativeOrbitalSignCount = 0;
  int negativeOrbitalInputSignCount = 0;
  int nonzeroThetaCount = 0;
  int infoNoBF;
  int infoBF;
  int infoPlus;
  int infoMinus;
  int noBFReady;
  int bfReady;
  int idx;
  int tableIndex;
  int siteIndex;
  size_t restoreIndex;
  int fixedConfiguration = 0;
  int fixedEleIdx[4] = {0, 1, 1, 3};
  int fixedEleSpn[4] = {0, 0, 1, 1};
  int fixedEleNum[8] = {0};
  int fixedEleProjBFCnt[16*4*3] = {0};
  size_t callerSlaterCount = 0;

  if(path == NULL || path[0] == '\0') return;
  if(NProjBF <= 0 || ProjBF == NULL || NSlater <= 0) return;
  if(NQPFull <= 0 || Nsite2 <= 0
     || BFFSZNBodyDiagSizeMul(
            (size_t)NQPFull, (size_t)Nsite2, &callerSlaterCount) != 0
     || BFFSZNBodyDiagSizeMul(
            callerSlaterCount, (size_t)Nsite2, &callerSlaterCount) != 0) {
    fprintf(stderr, "Error: invalid BF-FSZ SR caller Slater size.\n");
    return;
  }
  if(getenv("MVMC_BF_FSZ_SR_DIFF_FIXED_CONFIG") != NULL) {
    if(Nsite != 4 || Nsite2 != 8 || Nsize != 4 || Nrange != 3) {
      fprintf(stderr,
              "Error: BF-FSZ SR fixed configuration requires "
              "Nsite=4, Nsize=4, and Nrange=3.\n");
      return;
    }
    for(idx=0;idx<4;idx++) {
      fixedEleNum[fixedEleIdx[idx] + fixedEleSpn[idx]*Nsite]++;
    }
    MakeProjBFCnt(fixedEleProjBFCnt, fixedEleNum);
    eleIdx = fixedEleIdx;
    eleSpn = fixedEleSpn;
    eleNum = fixedEleNum;
    eleProjBFCnt = fixedEleProjBFCnt;
    fixedConfiguration = 1;
  }

  diffNoBF = (double complex *)calloc((size_t)2 * (size_t)NSlater, sizeof(double complex));
  analyticPacked = (double complex *)calloc((size_t)2 * (size_t)(NProjBF + NSlater),
                                            sizeof(double complex));
  projBFStore = (double complex *)calloc((size_t)NProjBF, sizeof(double complex));
  slaterStore = (double complex *)calloc((size_t)NSlater, sizeof(double complex));
  callerSlaterElmStore = (double complex *)calloc(
      callerSlaterCount, sizeof(double complex));
  if(diffNoBF == NULL || analyticPacked == NULL ||
      projBFStore == NULL || slaterStore == NULL ||
      callerSlaterElmStore == NULL) {
    fprintf(stderr, "Error: memory allocation failed for BF-FSZ SR diff dump.\n");
    free(diffNoBF);
    free(analyticPacked);
    free(projBFStore);
    free(slaterStore);
    free(callerSlaterElmStore);
    return;
  }
  memcpy(callerSlaterElmStore, SlaterElmBF,
         callerSlaterCount * sizeof(double complex));
  analyticProjBF = analyticPacked;
  analyticSlater = analyticPacked + 2*NProjBF;

  for(idx=0;idx<NProjBF;idx++) projBFStore[idx] = ProjBF[idx];
  for(idx=0;idx<NSlater;idx++) slaterStore[idx] = Slater[idx];

  infoNoBF = CalculateMAll_fsz(eleIdx, eleSpn, qpStart, qpEnd);
  ipNoBF = CalculateIP_fcmp(PfM, qpStart, qpEnd, MPI_COMM_SELF);
  noBFReady = (infoNoBF == 0 && isfinite(creal(ipNoBF)) &&
               isfinite(cimag(ipNoBF)) && cabs(ipNoBF) > 0.0);
  if(noBFReady) {
    SlaterElmDiff_fsz(diffNoBF, ipNoBF, eleIdx, eleSpn);
  } else {
    fdFailCount++;
  }

  infoBF = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                 qpStart, qpEnd, &ipBF);
  bfReady = (infoBF == 0 && isfinite(creal(ipBF)) &&
             isfinite(cimag(ipBF)) && cabs(ipBF) > 0.0);
  if(bfReady) {
    BackFlowDiff_fsz(analyticProjBF, ipBF, eleIdx, eleSpn, eleNum, eleProjBFCnt);
    SlaterElmBFDiff_fsz(analyticSlater, ipBF, eleIdx, eleSpn, eleNum, eleProjBFCnt);
  } else {
    fdFailCount++;
  }

  if(noBFReady && bfReady) {
    for(idx=0;idx<2*NSlater;idx++) {
      const double diff = cabs(analyticSlater[idx] - diffNoBF[idx]);
      if(!isfinite(diff)) {
        nanCount++;
      } else if(diff > maxIdentityOrbitalDiff) {
        maxIdentityOrbitalDiff = diff;
        maxIdentityOrbitalIdx = idx;
      }
    }
  }

  if(bfReady) {
    for(idx=0;idx<NProjBF;idx++) {
      double diff;

      ProjBF[idx] = projBFStore[idx] + h;
      infoPlus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                       qpStart, qpEnd, &ipPlus);
      ProjBF[idx] = projBFStore[idx] - h;
      infoMinus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                        qpStart, qpEnd, &ipMinus);
      ProjBF[idx] = projBFStore[idx];

      if(infoPlus != 0 || infoMinus != 0 ||
          !isfinite(creal(ipPlus)) || !isfinite(cimag(ipPlus)) ||
          !isfinite(creal(ipMinus)) || !isfinite(cimag(ipMinus))) {
        fdFailCount++;
      } else {
        fd = ((ipPlus - ipMinus) / (2.0*h)) / ipBF;
        diff = cabs(fd - analyticProjBF[2*idx]);
        if(!isfinite(diff) || !isfinite(cabs(fd))) {
          nanCount++;
        } else {
          if(cabs(fd) > 1.0e-12) nonzeroProjBFFDCount++;
          if(diff > maxProjBFRealDiff) {
            maxProjBFRealDiff = diff;
            maxProjBFRealIdx = idx;
          }
          if(diff > maxProjBFDiff) {
            maxProjBFDiff = diff;
            maxProjBFIdx = idx;
            maxProjBFIsImag = 0;
            projBFAnalyticAtMax = analyticProjBF[2*idx];
            projBFFDAtMax = fd;
          }
        }
      }

      ProjBF[idx] = projBFStore[idx] + I*h;
      infoPlus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                       qpStart, qpEnd, &ipPlus);
      ProjBF[idx] = projBFStore[idx] - I*h;
      infoMinus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                        qpStart, qpEnd, &ipMinus);
      ProjBF[idx] = projBFStore[idx];

      if(infoPlus != 0 || infoMinus != 0 ||
          !isfinite(creal(ipPlus)) || !isfinite(cimag(ipPlus)) ||
          !isfinite(creal(ipMinus)) || !isfinite(cimag(ipMinus))) {
        fdFailCount++;
      } else {
        fd = ((ipPlus - ipMinus) / (2.0*h)) / ipBF;
        diff = cabs(fd - analyticProjBF[2*idx+1]);
        if(!isfinite(diff) || !isfinite(cabs(fd))) {
          nanCount++;
        } else {
          if(cabs(fd) > 1.0e-12) nonzeroProjBFFDCount++;
          if(diff > maxProjBFImagDiff) {
            maxProjBFImagDiff = diff;
            maxProjBFImagIdx = idx;
          }
          if(diff > maxProjBFDiff) {
            maxProjBFDiff = diff;
            maxProjBFIdx = idx;
            maxProjBFIsImag = 1;
            projBFAnalyticAtMax = analyticProjBF[2*idx+1];
            projBFFDAtMax = fd;
          }
        }
      }
    }

    for(idx=0;idx<NSlater;idx++) {
      double diff;

      Slater[idx] = slaterStore[idx] + h;
      infoPlus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                       qpStart, qpEnd, &ipPlus);
      Slater[idx] = slaterStore[idx] - h;
      infoMinus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                        qpStart, qpEnd, &ipMinus);
      Slater[idx] = slaterStore[idx];

      if(infoPlus != 0 || infoMinus != 0 ||
          !isfinite(creal(ipPlus)) || !isfinite(cimag(ipPlus)) ||
          !isfinite(creal(ipMinus)) || !isfinite(cimag(ipMinus))) {
        fdFailCount++;
      } else {
        fd = ((ipPlus - ipMinus) / (2.0*h)) / ipBF;
        diff = cabs(fd - analyticSlater[2*idx]);
        if(!isfinite(diff) || !isfinite(cabs(fd))) {
          nanCount++;
        } else {
          if(cabs(fd) > 1.0e-12) nonzeroOrbitalFDCount++;
          if(diff > maxOrbitalRealDiff) {
            maxOrbitalRealDiff = diff;
            maxOrbitalRealIdx = idx;
          }
          if(diff > maxOrbitalDiff) {
            maxOrbitalDiff = diff;
            maxOrbitalIdx = idx;
            maxOrbitalIsImag = 0;
            orbitalAnalyticAtMax = analyticSlater[2*idx];
            orbitalFDAtMax = fd;
          }
        }
      }

      Slater[idx] = slaterStore[idx] + I*h;
      infoPlus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                       qpStart, qpEnd, &ipPlus);
      Slater[idx] = slaterStore[idx] - I*h;
      infoMinus = calculateBFFSZIPForFD(eleIdx, eleSpn, eleNum, eleProjBFCnt,
                                        qpStart, qpEnd, &ipMinus);
      Slater[idx] = slaterStore[idx];

      if(infoPlus != 0 || infoMinus != 0 ||
          !isfinite(creal(ipPlus)) || !isfinite(cimag(ipPlus)) ||
          !isfinite(creal(ipMinus)) || !isfinite(cimag(ipMinus))) {
        fdFailCount++;
      } else {
        fd = ((ipPlus - ipMinus) / (2.0*h)) / ipBF;
        diff = cabs(fd - analyticSlater[2*idx+1]);
        if(!isfinite(diff) || !isfinite(cabs(fd))) {
          nanCount++;
        } else {
          if(cabs(fd) > 1.0e-12) nonzeroOrbitalFDCount++;
          if(diff > maxOrbitalImagDiff) {
            maxOrbitalImagDiff = diff;
            maxOrbitalImagIdx = idx;
          }
          if(diff > maxOrbitalDiff) {
            maxOrbitalDiff = diff;
            maxOrbitalIdx = idx;
            maxOrbitalIsImag = 1;
            orbitalAnalyticAtMax = analyticSlater[2*idx+1];
            orbitalFDAtMax = fd;
          }
        }
      }
    }
  }

  for(idx=0;idx<NProjBF;idx++) ProjBF[idx] = projBFStore[idx];
  for(idx=0;idx<NSlater;idx++) Slater[idx] = slaterStore[idx];
  MakeSlaterElmBF_fsz(callerEleNum, callerEleProjBFCnt);
  for(restoreIndex=0;restoreIndex<callerSlaterCount;restoreIndex++) {
    const double diff = cabs(
        SlaterElmBF[restoreIndex] - callerSlaterElmStore[restoreIndex]);
    if(diff > maxCallerSlaterRestoreDiff) {
      maxCallerSlaterRestoreDiff = diff;
    }
  }

  for(tableIndex=0;tableIndex<NMPTrans;tableIndex++) {
    for(siteIndex=0;siteIndex<Nsite;siteIndex++) {
      if(QPTransSgn[tableIndex][siteIndex] < 0) {
        negativeQPTransSignCount++;
      }
    }
  }
  for(tableIndex=0;tableIndex<NQPOptTrans;tableIndex++) {
    for(siteIndex=0;siteIndex<Nsite;siteIndex++) {
      if(QPOptTransSgn[tableIndex][siteIndex] < 0) {
        negativeQPOptTransSignCount++;
      }
    }
  }
  for(tableIndex=0;tableIndex<Nsite2;tableIndex++) {
    for(siteIndex=0;siteIndex<Nsite2;siteIndex++) {
      if(OrbitalSgn[tableIndex][siteIndex] < 0) {
        negativeOrbitalSignCount++;
        if(tableIndex < siteIndex) negativeOrbitalInputSignCount++;
      }
    }
  }
  for(idx=0;idx<8*Nsite*Nrange;idx++) {
    if(eleProjBFCnt[idx] != 0) nonzeroThetaCount++;
  }

  fp = fopen(path, "w");
  if(fp == NULL) {
    fprintf(stderr, "Error: failed to open BF-FSZ SR diff dump file: %s\n", path);
  } else {
    fprintf(fp, "sample %d\n", sample);
    fprintf(fp, "fixed_configuration %d\n", fixedConfiguration);
    fprintf(fp, "configuration 0 0 1 0 1 1 3 1\n");
    fprintf(fp, "info_no_bf %d\n", infoNoBF);
    fprintf(fp, "info_bf %d\n", infoBF);
    fprintf(fp, "nprojbf %d\n", NProjBF);
    fprintf(fp, "nslater %d\n", NSlater);
    fprintf(fp, "ap_flag %d\n", APFlag);
    fprintf(fp, "negative_qptrans_sign_count %d\n",
            negativeQPTransSignCount);
    fprintf(fp, "negative_qpopttrans_sign_count %d\n",
            negativeQPOptTransSignCount);
    fprintf(fp, "negative_orbital_sign_count %d\n",
            negativeOrbitalSignCount);
    fprintf(fp, "negative_orbital_input_sign_count %d\n",
            negativeOrbitalInputSignCount);
    fprintf(fp, "nonzero_theta_count %d\n", nonzeroThetaCount);
    fprintf(fp, "max_abs_caller_slater_restore_diff %.17e\n",
            maxCallerSlaterRestoreDiff);
    fprintf(fp, "ip_bf %.17e %.17e\n", creal(ipBF), cimag(ipBF));
    fprintf(fp, "step %.17e\n", h);
    fprintf(fp, "fd_fail_count %d\n", fdFailCount);
    fprintf(fp, "nan_count %d\n", nanCount);
    fprintf(fp, "nonzero_projbf_fd_count %d\n", nonzeroProjBFFDCount);
    fprintf(fp, "nonzero_orbital_fd_count %d\n", nonzeroOrbitalFDCount);
    fprintf(fp, "max_abs_identity_orbital_diff %.17e\n", maxIdentityOrbitalDiff);
    fprintf(fp, "max_identity_orbital_idx %d\n", maxIdentityOrbitalIdx);
    fprintf(fp, "max_abs_projbf_fd_real %.17e\n", maxProjBFRealDiff);
    fprintf(fp, "max_projbf_real_idx %d\n", maxProjBFRealIdx);
    fprintf(fp, "max_abs_projbf_fd_imag %.17e\n", maxProjBFImagDiff);
    fprintf(fp, "max_projbf_imag_idx %d\n", maxProjBFImagIdx);
    fprintf(fp, "max_abs_projbf_fd_diff %.17e\n", maxProjBFDiff);
    fprintf(fp, "max_projbf_idx %d\n", maxProjBFIdx);
    fprintf(fp, "max_projbf_is_imag %d\n", maxProjBFIsImag);
    fprintf(fp, "max_abs_orbital_fd_real %.17e\n", maxOrbitalRealDiff);
    fprintf(fp, "max_orbital_real_idx %d\n", maxOrbitalRealIdx);
    fprintf(fp, "max_abs_orbital_fd_imag %.17e\n", maxOrbitalImagDiff);
    fprintf(fp, "max_orbital_imag_idx %d\n", maxOrbitalImagIdx);
    fprintf(fp, "max_abs_orbital_fd_diff %.17e\n", maxOrbitalDiff);
    fprintf(fp, "max_orbital_idx %d\n", maxOrbitalIdx);
    fprintf(fp, "max_orbital_is_imag %d\n", maxOrbitalIsImag);
    fprintf(fp, "projbf_analytic_at_max %.17e %.17e\n",
            creal(projBFAnalyticAtMax), cimag(projBFAnalyticAtMax));
    fprintf(fp, "projbf_fd_at_max %.17e %.17e\n",
            creal(projBFFDAtMax), cimag(projBFFDAtMax));
    fprintf(fp, "orbital_analytic_at_max %.17e %.17e\n",
            creal(orbitalAnalyticAtMax), cimag(orbitalAnalyticAtMax));
    fprintf(fp, "orbital_fd_at_max %.17e %.17e\n",
            creal(orbitalFDAtMax), cimag(orbitalFDAtMax));
    fclose(fp);
  }

  free(diffNoBF);
  free(analyticPacked);
  free(projBFStore);
  free(slaterStore);
  free(callerSlaterElmStore);
}

/* The two FSZ entry points differ only in the BackFlow kernels and their
 * diagnostics. The measurement and SR contracts are shared. */
void VMCMainCal_fsz(MPI_Comm comm_parent, MPI_Comm comm) {
  const int backflow = NProjBF > 0;
  const char *label = backflow ? "VMC_BF_MainCal_fsz" : "VMCMainCal";
  const char *diffPath = getenv("MVMC_BF_FSZ_SR_DIFF_DUMP");
  const char *dispatchPath = getenv("MVMC_BF_FSZ_NBODY_DISPATCH_DUMP");
  int dispatched = 0;
  BFNBodyOracle oracle;
  MeasurementBatch batch = beginMeasurement(comm_parent, comm, backflow ? &oracle : NULL);
  LanczosMeasurement ls = {0};
  beginLocalVectors(&ls, &batch, comm_parent);
  for (int sample = batch.start; sample < batch.end; ++sample) {
    MeasurementSample s = measurementSample(sample);
    double complex ip, e;
    StartTimer(40);
    if (backflow) {
      MakeSlaterElmBF_fsz(s.num, s.bf);
      if (NVMCCalMode == 1 && batch.rank == 0 && sample == batch.start &&
          diffPath && *diffPath)
        dumpBFFSZSRDiffCheck(diffPath, s.idx, s.spin, s.num, s.bf, 0, NQPFull, sample);
    }
    if (!measuredAmplitude(&batch, sample, &s, &ip)) continue;
    if (backflow) {
      if (!finite_complex(ip)) {
        fprintf(stderr, "warning: VMC_BF_MainCal_fsz rank:%d sample:%d ip=%e %e\n",
                batch.rank, sample, creal(ip), cimag(ip));
        continue;
      }
      if (oracle.enabled && cabs(ip) > 0.0 &&
          BFNBodyOracleDumpSample(&oracle, sample, ip, s.idx, s.cfg, s.num,
                                   s.proj, s.spin, s.bf) != 0) {
        fprintf(stderr, "Error: BF-FSZ N-body configuration oracle failed on "
                "parent rank %d sample %d.\n", batch.parentRank, sample);
        MPI_Abort(comm_parent, EXIT_FAILURE);
      }
      if (batch.parentRank == 0 && !dispatched && dispatchPath && *dispatchPath) {
        if (dumpBFFSZNBodyDispatchCheck(dispatchPath, ip, s.idx, s.cfg, s.num,
                                        s.proj, s.spin, s.bf) != 0)
          MPI_Abort(comm_parent, EXIT_FAILURE);
        dispatched = 1;
      }
    }
    const double w = measurementWeight(sample, ip, LogProjVal(s.proj), NULL);
    if (!isfinite(w)) {
      fprintf(stderr, "warning: %s rank:%d sample:%d w=%e\n", label, batch.rank, sample, w);
      continue;
    }
    StartTimer(41);
    if (backflow)
      e = CalculateHamiltonianBF_fsz(ip, s.idx, s.cfg, s.num, s.proj, s.spin, s.bf);
    else if (AllComplexFlag == 0)
      e = CalculateHamiltonian_fsz_real(creal(ip), s.idx, s.cfg, s.num, s.proj, s.spin);
    else
      e = CalculateHamiltonian_fsz(ip, s.idx, s.cfg, s.num, s.proj, s.spin);
    const int profile = backflow && BFFSZC2DetailProfileEnabled;
    const double start = profile ? BFFSZC2DetailMonotonicSeconds() : 0.0;
    const double sz = CalculateSz_fsz(ip, s.idx, s.cfg, s.num, s.proj, s.spin);
    if (profile) BFFSZC2DetailSzSecondsRank0 += BFFSZC2DetailMonotonicSeconds() - start;
    StopTimer(41);
    if (!finite_complex(e)) {
      fprintf(stderr, "warning: %s rank:%d sample:%d e=%e\n",
              label, batch.rank, sample, creal(e));
      continue;
    }
    if (!measureLocalVector(&ls, &batch, comm_parent, sample, &s, e, ip, w)) continue;
    Sztot += w * sz;
    Sztot2 += w * sz * sz;
    accumulateMeasurement(&batch, sample, &s, ip, w, e);
    if (NVMCCalMode == 1) {
      StartTimer(42);
      if (backflow)
        CalculateGreenFuncBF_fsz(w, ip, s.idx, s.cfg, s.num, s.spin, s.proj, s.bf);
      else
        CalculateGreenFunc_fsz(w, ip, s.idx, s.cfg, s.num, s.spin, s.proj);
      StopTimer(42);
      if (NLanczosMode > 0) accumulateLocalVector(w);
    }
  }
  finishLocalVectors(&ls, &batch, comm_parent);
  if (backflow) BFNBodyOracleClose(&oracle);
  finishMeasurement(&batch, comm_parent);
}

void VMC_BF_MainCal_fsz(MPI_Comm comm_parent, MPI_Comm comm) {
  VMCMainCal_fsz(comm_parent, comm);
}

#endif
