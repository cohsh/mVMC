/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/

#include <complex.h>

#include "include/gc_size.h"
#include "include/global.h"
#include "include/hamiltonian_diagonal.h"
#include "include/locgrn_gc.h"
#include "include/gc_measure_workspace.h"

#ifndef _SRC_CALHAM_GC
#define _SRC_CALHAM_GC

double CalculateSzGC(const int *eleNum) {
  double sz = 0.0;
  int site;
  for (site = 0; site < Nsite; site++) {
    sz += (double)(eleNum[site] - eleNum[site + Nsite]);
  }
  return 0.5 * sz;
}

double complex CalculateHamiltonianGC(const double complex ip,
                                      const int ncur, int *eleIdx,
                                      int *eleCfg, int *eleNum,
                                      const int *eleProjCnt) {
  double complex energy = 0.0;
  const GCMeasurePlan plan = requestGCMeasureWorkspace(NBodyInterAllMaxN);

#pragma omp parallel reduction(+ : energy)
  {
    int *myEleIdx, *myEleCfg, *myEleNum;
    GCGreenScratch scratch = gcMeasureWorker(plan, eleIdx, eleCfg, eleNum,
                                             &myEleIdx, &myEleCfg, &myEleNum);
    int idx;
    double complex myEnergy;

#pragma omp master
    { StartTimer(70); }
    myEnergy = hamiltonianDiagonal(eleNum, MVMC_DIAGONAL_BARRIER, 0);
#pragma omp master
    {
      StopTimer(70);
      StartTimer(71);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NTransfer; idx++) {
      const int rsi = Transfer[idx][0] + Transfer[idx][1] * Nsite;
      const int rsj = Transfer[idx][2] + Transfer[idx][3] * Nsite;
      myEnergy -= ParaTransfer[idx] *
                  GreenFunc1GC(rsi, rsj, ip, ncur, myEleIdx, myEleCfg,
                               myEleNum, eleProjCnt, &scratch);
    }
#pragma omp master
    {
      StopTimer(71);
      StartTimer(72);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NPairHopping; idx++) {
      const int ri = PairHopping[idx][0];
      const int rj = PairHopping[idx][1];
      myEnergy += ParaPairHopping[idx] * GreenFunc2GC(
          ri, rj, ri + Nsite, rj + Nsite, ip, ncur, myEleIdx, myEleCfg,
          myEleNum, eleProjCnt, &scratch);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NExchangeCoupling; idx++) {
      const int ri = ExchangeCoupling[idx][0];
      const int rj = ExchangeCoupling[idx][1];
      double complex value = GreenFunc2GC(
          ri, rj, rj + Nsite, ri + Nsite, ip, ncur, myEleIdx, myEleCfg,
          myEleNum, eleProjCnt, &scratch);
      value += GreenFunc2GC(ri + Nsite, rj + Nsite, rj, ri, ip, ncur,
                            myEleIdx, myEleCfg, myEleNum, eleProjCnt,
                            &scratch);
      myEnergy += ParaExchangeCoupling[idx] * value;
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NInterAll; idx++) {
      const int rsi = InterAll[idx][0] + InterAll[idx][1] * Nsite;
      const int rsj = InterAll[idx][2] + InterAll[idx][3] * Nsite;
      const int rsk = InterAll[idx][4] + InterAll[idx][5] * Nsite;
      const int rsl = InterAll[idx][6] + InterAll[idx][7] * Nsite;
      myEnergy += ParaInterAll[idx] * GreenFunc2GC(
          rsi, rsj, rsk, rsl, ip, ncur, myEleIdx, myEleCfg, myEleNum,
          eleProjCnt, &scratch);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NNBodyInterAll; idx++) {
      const int nbody = NBodyInterAllN[idx];
      const int offset = NBodyInterAllOffset[idx];
      int k;
      for (k = 0; k < nbody; k++) {
        scratch.rsi[k] = NBodyInterAllIdx[offset + k][0] +
                         NBodyInterAllIdx[offset + k][1] * Nsite;
        scratch.rsj[k] = NBodyInterAllIdx[offset + k][2] +
                         NBodyInterAllIdx[offset + k][3] * Nsite;
      }
      myEnergy += ParaNBodyInterAll[idx] * GreenFuncNGC(
          nbody, scratch.rsi, scratch.rsj, ip, ncur, myEleIdx, myEleCfg,
          myEleNum, eleProjCnt, &scratch);
    }
#pragma omp for schedule(dynamic)
    for (idx = 0; idx < NAnomalousTerm; idx++) {
      const int type = AnomalousTerm[idx][0];
      const int rs1 =
          AnomalousTerm[idx][1] + AnomalousTerm[idx][2] * Nsite;
      const int rs2 =
          AnomalousTerm[idx][3] + AnomalousTerm[idx][4] * Nsite;
      const double complex green =
          type == 1
              ? GreenFuncPairAddGC(rs1, rs2, ip, ncur, myEleIdx,
                                   myEleCfg, myEleNum, eleProjCnt, &scratch)
              : GreenFuncPairRemoveGC(rs1, rs2, ip, ncur, myEleIdx,
                                      myEleCfg, myEleNum, eleProjCnt,
                                      &scratch);
      myEnergy += ParaAnomalousTerm[idx] * green;
    }
#pragma omp master
    { StopTimer(72); }
    energy += myEnergy;
  }

  releaseGCMeasureWorkspace();
  return energy;
}

#endif
