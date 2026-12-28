/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/

#include <complex.h>
#include <math.h>

#include "include/gc_component.h"
#include "include/gc_size.h"
#include "include/global.h"
#include "include/locgrn_gc.h"
#include "include/gc_measure_workspace.h"

#ifndef _SRC_CALGRN_GC
#define _SRC_CALGRN_GC

void CalculateGreenFuncGC(const double w, const double complex ip,
                          const int ncur, int *eleIdx, int *eleCfg,
                          int *eleNum, int *eleProjCnt) {
  const double twoPi = 2.0 * acos(-1.0);
  const GCMeasurePlan plan = requestGCMeasureWorkspace(NBodyGMaxN);

#pragma omp parallel
  {
    int *myEleIdx, *myEleCfg, *myEleNum;
    GCGreenScratch scratch = gcMeasureWorker(plan, eleIdx, eleCfg, eleNum,
                                             &myEleIdx, &myEleCfg, &myEleNum);
    int idx;

#pragma omp master
    { StartTimer(50); }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NCisAjs; idx++) {
#ifdef MVMC_ENABLE_FAULT_INJECTION
      GCComponentRecordOmpWork(GC_OMP_GREEN);
#endif
      const int rsi = CisAjsIdx[idx][0] + CisAjsIdx[idx][1] * Nsite;
      const int rsj = CisAjsIdx[idx][2] + CisAjsIdx[idx][3] * Nsite;
      LocalCisAjs[idx] = GreenFunc1GC(
          rsi, rsj, ip, ncur, myEleIdx, myEleCfg, myEleNum, eleProjCnt,
          &scratch);
    }
#pragma omp master
    {
      StopTimer(50);
      StartTimer(51);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NCisAjsCktAltDC; idx++) {
#ifdef MVMC_ENABLE_FAULT_INJECTION
      GCComponentRecordOmpWork(GC_OMP_GREEN);
#endif
      const int rsi = CisAjsCktAltDCIdx[idx][0] +
                      CisAjsCktAltDCIdx[idx][1] * Nsite;
      const int rsj = CisAjsCktAltDCIdx[idx][2] +
                      CisAjsCktAltDCIdx[idx][3] * Nsite;
      const int rsk = CisAjsCktAltDCIdx[idx][4] +
                      CisAjsCktAltDCIdx[idx][5] * Nsite;
      const int rsl = CisAjsCktAltDCIdx[idx][6] +
                      CisAjsCktAltDCIdx[idx][7] * Nsite;
      PhysCisAjsCktAltDC[idx] +=
          w * GreenFunc2GC(rsi, rsj, rsk, rsl, ip, ncur, myEleIdx,
                           myEleCfg, myEleNum, eleProjCnt, &scratch);
    }
#pragma omp master
    {
      StopTimer(51);
      StartTimer(52);
    }
#pragma omp for
    for (idx = 0; idx < NCisAjs; idx++) {
      PhysCisAjs[idx] += w * LocalCisAjs[idx];
    }
#pragma omp master
    {
      StopTimer(52);
      StartTimer(53);
    }
#pragma omp for
    for (idx = 0; idx < NCisAjsCktAlt; idx++) {
      const int idx0 = CisAjsCktAltIdx[idx][0];
      const int idx1 = CisAjsCktAltIdx[idx][1];
      PhysCisAjsCktAlt[idx] +=
          w * LocalCisAjs[idx0] * conj(LocalCisAjs[idx1]);
    }
#pragma omp master
    {
      StopTimer(53);
      StartTimer(54);
    }
#pragma omp for
    for (idx = 0; idx < NTwist; idx++) {
      double twistWeight = 0.0;
      int fused;
      for (fused = 0; fused < Nsite2; fused++) {
        const int site = TwistIdx[idx][2 * fused];
        const int spin = TwistIdx[idx][2 * fused + 1];
        const int rsi = site + spin * Nsite;
        const int x = LatticeIdx[site][0];
        const int y = LatticeIdx[site][1];
        const int z = LatticeIdx[site][2];
        twistWeight +=
            (x * ParaTwist[idx][3 * fused] +
             y * ParaTwist[idx][3 * fused + 1] +
             z * ParaTwist[idx][3 * fused + 2]) *
            (double)myEleNum[rsi];
      }
      PhysTwist[idx] += w * cexp(I * twoPi * twistWeight);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NNBodyG; idx++) {
      const int nbody = NBodyGN[idx];
      const int offset = NBodyGOffset[idx];
      int k;
      for (k = 0; k < nbody; k++) {
        scratch.rsi[k] = NBodyGIdx[offset + k][0] +
                         NBodyGIdx[offset + k][1] * Nsite;
        scratch.rsj[k] = NBodyGIdx[offset + k][2] +
                         NBodyGIdx[offset + k][3] * Nsite;
      }
      PhysNBodyG[idx] += w * GreenFuncNGC(
          nbody, scratch.rsi, scratch.rsj, ip, ncur, myEleIdx, myEleCfg,
          myEleNum, eleProjCnt, &scratch);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NAnomalousG; idx++) {
#ifdef MVMC_ENABLE_FAULT_INJECTION
      GCComponentRecordOmpWork(GC_OMP_GREEN);
#endif
      const int type = AnomalousG[idx][0];
      const int rs1 = AnomalousG[idx][1] + AnomalousG[idx][2] * Nsite;
      const int rs2 = AnomalousG[idx][3] + AnomalousG[idx][4] * Nsite;
      const double complex green =
          type == 1
              ? GreenFuncPairAddGC(rs1, rs2, ip, ncur, myEleIdx,
                                   myEleCfg, myEleNum, eleProjCnt, &scratch)
              : GreenFuncPairRemoveGC(rs1, rs2, ip, ncur, myEleIdx,
                                      myEleCfg, myEleNum, eleProjCnt,
                                      &scratch);
      PhysAnomalousG[idx] += w * green;
    }
#pragma omp master
    { StopTimer(54); }
  }

  releaseGCMeasureWorkspace();
}

#endif
