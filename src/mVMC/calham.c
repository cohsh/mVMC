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
 * calculate Hamiltonian
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "calham.h"
#include "hamiltonian_diagonal.h"

#pragma once

double complex CalculateHamiltonian1(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt);
double complex CalculateHamiltonian2(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt);

double CalculateDoubleOccupation(int *eleIdx, const int *eleCfg,
                                 int *eleNum, const int *eleProjCnt) {
  const int *n0 = eleNum;
  const int *n1 = eleNum + Nsite;
  double db=0.0;
  int ri;

#pragma omp master
  {StartTimer(70);}

  /* CoulombIntra */
#pragma omp parallel for private(ri) reduction(+:db)
  for(ri=0;ri<Nsite;ri++) {
    db += (double)(n0[ri] * n1[ri]);
  }

#pragma omp master
  {StopTimer(70);}

  return db;
}

static inline double complex hamiltonianTransferSum(
    double complex energy, double complex ip, int *eleIdx, const int *eleCfg,
    int *eleNum, const int *eleProjCnt, int *projCntNew,
    const double complex *rbmCnt, double complex *rbmCntNew, double complex *buffer) {
  #pragma omp for schedule(dynamic) nowait
  for (int idx = 0; idx < NTransfer; ++idx) {
    const HamiltonianTransfer hop = hamiltonianTransfer(idx);
    energy -= ParaTransfer[idx] * GreenFunc1(hop.ri, hop.rj, hop.t, ip,
        eleIdx, eleCfg, eleNum, eleProjCnt, projCntNew, rbmCnt, rbmCntNew, buffer);
  }
  return energy;
}

double complex CalculateHamiltonian(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt, const double complex *rbmCnt) {
  double complex e=0.0;
  int *myEleIdx, *myEleNum, *myProjCntNew;
  double complex *myRBMCntNew;
  double complex *myBuffer;
  double complex myEnergy;
  int maxNBodyInterAll = (NBodyInterAllMaxN > 2) ? NBodyInterAllMaxN : 2;
  int needNBodyInterAllRWork = (NNBodyInterAll > 0 && NBodyInterAllMaxN > 2);

  RequestWorkSpaceThreadInt(Nsize+Nsite2+NProj+2*maxNBodyInterAll);
  RequestWorkSpaceThreadComplex(NQPFull+maxNBodyInterAll*Nsize + FlagRBM * (NRBM_PhysLayerIdx + Nneuron));
  if (needNBodyInterAllRWork) RequestWorkSpaceThreadDouble(LapackLWork);
  /* GreenFunc1: NQPFull, GreenFunc2/NBodyInterAll: NQPFull+maxNBodyInterAll*Nsize */

  // shared variables: eleCfg, eleProjCnt, eleIdx, eleNum
  // implicitly shared variables: [ip].
  // OpenMP =3.X does NOT allow specifying implicitly shared variable [ip]
  // as shared(), while in OpenMP >4.0 [ip] MUST be specified.
  // Hence we have to fall back to default(shared) here.
#pragma omp parallel default(shared)                                      \
  private(myRBMCntNew, myEleIdx,myEleNum,myProjCntNew,myBuffer,myEnergy) \
  firstprivate(NRBM_PhysLayerIdx, Nneuron, Nsize, Nsite2, NProj, NQPFull, \
               NTransfer, Transfer, ParaTransfer, NPairHopping, PairHopping, ParaPairHopping, \
               NExchangeCoupling, ExchangeCoupling, ParaExchangeCoupling, NInterAll, InterAll, ParaInterAll, \
               maxNBodyInterAll, needNBodyInterAllRWork, LapackLWork, \
               NNBodyInterAll, ParaNBodyInterAll) \
  shared(eleCfg, eleProjCnt, eleIdx, eleNum, rbmCnt, FlagRBM) reduction(+:e)
  {
    hamiltonianThreadState(eleIdx, eleNum, NULL, &myEleIdx, &myEleNum, NULL, &myProjCntNew);
    HamiltonianNBodyWork work = hamiltonianNBodyWork(maxNBodyInterAll, needNBodyInterAllRWork);
    myRBMCntNew = NULL;
    if (FlagRBM) {
      myRBMCntNew  = GetWorkSpaceThreadComplex(NRBM_PhysLayerIdx+Nneuron);
    }
    myBuffer = GetWorkSpaceThreadComplex(NQPFull+maxNBodyInterAll*Nsize);

    myEnergy = hamiltonianStart(eleNum, 1, 0);

    myEnergy = hamiltonianTransferSum(myEnergy, ip, myEleIdx, eleCfg, myEleNum,
        eleProjCnt, myProjCntNew, rbmCnt, myRBMCntNew, myBuffer);

    #pragma omp master
    {StopTimer(71);StartTimer(72);}

    MVMC_FIXED_TWO_BODY(myEnergy, double complex, GreenFunc2,
        ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, myProjCntNew, rbmCnt, myRBMCntNew, myBuffer);

    MVMC_HAMILTONIAN_FINISH(e, myEnergy, GreenFuncN, work,
        ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, rbmCnt, myRBMCntNew, myBuffer, myProjCntNew);
  }

  releaseComplexHamiltonian(needNBodyInterAllRWork);
  return e;
}

/* Calculate the CoulombIntra, CoulombInter, Hund terms, */
/* which can be calculated by number operators. */
/* This function will be used in the Lanczos mode */
double complex CalculateHamiltonian0(const int *eleNum) {
  double complex e = 0.0;
#pragma omp parallel default(shared) reduction(+:e)
  {
    e += hamiltonianDiagonal(eleNum, MVMC_DIAGONAL_BARRIER, 0);
  }
  return e;
}

/* Calculate the transfer terms, */
/* which can be calculated by 1-body Green function. */
/* This function will be used in the Lanczos mode */
double complex CalculateHamiltonian1(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt) {
  double complex e=0.0;
  int *myEleIdx, *myEleNum, *myProjCntNew;
  double complex *myBuffer;
  double complex myEnergy;

  RequestWorkSpaceThreadInt(Nsize+Nsite2+NProj);
  RequestWorkSpaceThreadComplex(NQPFull);
  /* GreenFunc1: NQPFull */

#pragma omp parallel default(shared)\
  private(myEleIdx,myEleNum,myProjCntNew,myBuffer,myEnergy)  \
  reduction(+:e)
  {
    hamiltonianThreadState(eleIdx, eleNum, NULL, &myEleIdx, &myEleNum, NULL, &myProjCntNew);
    myBuffer = GetWorkSpaceThreadComplex(NQPFull);

    myEnergy = 0.0;

    myEnergy = hamiltonianTransferSum(myEnergy, ip, myEleIdx, eleCfg, myEleNum,
        eleProjCnt, myProjCntNew, NULL, NULL, myBuffer);

    e += myEnergy;
  }

  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadComplex();
  return e;
}

/* Calculate the exchange coupling, pair hopping, interAll terms, */
/* which can be calculated by 2-body Green function. */
/* This function will be used in the Lanczos mode */
double complex CalculateHamiltonian2(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt) {
  double e=0.0;
  int *myEleIdx, *myEleNum, *myProjCntNew;
  double complex *myBuffer;
  double complex myEnergy;

  RequestWorkSpaceThreadInt(Nsize+Nsite2+NProj);
  RequestWorkSpaceThreadComplex(NQPFull+2*Nsize);
  /* GreenFunc2: NQPFull+2*Nsize */

#pragma omp parallel default(shared)\
  private(myEleIdx,myEleNum,myProjCntNew,myBuffer,myEnergy)  \
  reduction(+:e)
  {
    hamiltonianThreadState(eleIdx, eleNum, NULL, &myEleIdx, &myEleNum, NULL, &myProjCntNew);
    myBuffer = GetWorkSpaceThreadComplex(NQPFull+2*Nsize);

    myEnergy = 0.0;

    MVMC_FIXED_TWO_BODY(myEnergy, double, GreenFunc2,
        ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, myProjCntNew, NULL, NULL, myBuffer);

    e += myEnergy;
  }

  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadComplex();
  return e;
}
