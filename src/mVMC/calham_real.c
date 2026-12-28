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
#ifndef _SRC_CALHAMREAL
#define _SRC_CALHAMREAL
#include "workspace.h"
#include "complex.h"
#include "slater.h"
#include "locgrn_real.h"
#include "calham_real.h"
#include "hamiltonian_diagonal.h"

/* Only the full Hamiltonian needs work buffers and off-diagonal terms. */
typedef struct {
  double ip;
  const int *eleIdx, *eleCfg, *eleProjCnt;
  const double complex *rbmCnt;
  int maskWords, nRBMCntWorkspace;
} RealHamiltonianInput;

#define MVMC_REAL_HOPS(count, ...) \
  MVMC_HAMILTONIAN_TERMS(threaded, count, "omp for schedule(dynamic) nowait", __VA_ARGS__)

static double realHamiltonianWorker(const int *eleNum, const RealHamiltonianInput *input,
                                    int threaded) {
  if (!input) {
    return hamiltonianDiagonal(eleNum, threaded ? MVMC_DIAGONAL_BARRIER : MVMC_DIAGONAL_SERIAL, 0);
  }
  const int master = !threaded || omp_get_thread_num() == 0;
  int *myEleIdx, *myEleNum, *myProjCntNew;
  hamiltonianThreadState(input->eleIdx, eleNum, NULL, &myEleIdx, &myEleNum, NULL, &myProjCntNew);
  unsigned *changed = input->maskWords ? (unsigned *)GetWorkSpaceThreadInt(input->maskWords) : NULL;
  double complex *myRBMCntNew = input->nRBMCntWorkspace > 0
                               ? GetWorkSpaceThreadComplex(input->nRBMCntWorkspace) : NULL;
  double *myBuffer = GetWorkSpaceThreadDouble(NQPFull+2*Nsize);

  double myEnergy = hamiltonianStart(eleNum, threaded, 1);
  const double ip = input->ip;
  const int *eleCfg = input->eleCfg, *eleProjCnt = input->eleProjCnt;
  const double complex *rbmCnt = input->rbmCnt;
#ifdef _DEBUG
  if (master) printf("    Debug: Transfer\n");
#endif
  MVMC_REAL_HOPS(NTransfer,
    const HamiltonianTransfer hop = hamiltonianTransfer(idx);

    myEnergy -= creal(ParaTransfer[idx])
      * creal(fixedSzGreenShort((FixedSzHop){hop.ri,hop.rj,hop.t},NULL,ip,myEleIdx,eleCfg,
                                myEleNum,eleProjCnt,myProjCntNew,rbmCnt,
                                myRBMCntNew,myBuffer,NULL,NULL,changed));
  );

  if (master) {
    StopTimer(71);
    StartTimer(72);
  }
#ifdef _DEBUG
  if (master) printf("    Debug: PairHopping\n");
#endif
  MVMC_HAMILTONIAN_PAIRS(threaded, myEnergy, double, GreenFunc2_real,
      ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, myProjCntNew, rbmCnt, myRBMCntNew, myBuffer);

#ifdef _DEBUG
  if (master) printf("    Debug: InterAll, NInterAll=%d\n", NInterAll);
#endif
  MVMC_FIXED_INTERALL(threaded, myEnergy, GreenFunc2_real,
      ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, myProjCntNew, rbmCnt, myRBMCntNew, myBuffer);

  if (master) StopTimer(72);
#ifdef _DEBUG
  printf("    Debug: myEnergy=%lf\n", myEnergy);
#endif
  return myEnergy;
}

#undef MVMC_REAL_HOPS

static double realHamiltonianSum(const int *eleNum, const RealHamiltonianInput *input) {
  double e = 0.0;
  if (NThread == 1) {
    e += realHamiltonianWorker(eleNum, input, 0);
  } else {
    #pragma omp parallel default(shared) reduction(+:e)
    {
      e += realHamiltonianWorker(eleNum, input, 1);
    }
  }
  return e;
}

double CalculateHamiltonian_real(const double ip, int *eleIdx, const int *eleCfg,
                                 int *eleNum, const int *eleProjCnt,
                                 const double complex *rbmCnt) {
  const int nRBMCntWorkspace =
      rbmCnt != NULL ? (NRBM_PhysLayerIdx + Nneuron) : 0;

  /* The parameters are fixed throughout this local energy. Check them
   * once and give each worker a private mask for transfer ratios only. */
  const int needed = NTransfer ? projectionTransferWords() : 0;
  const int maskWords = needed <= INT_MAX - Nsize - Nsite2 - NProj ? needed : 0;
  RequestWorkSpaceThreadInt(Nsize+Nsite2+NProj+maskWords);
  RequestWorkSpaceThreadDouble(NQPFull+2*Nsize);
  if (nRBMCntWorkspace > 0) {
    RequestWorkSpaceThreadComplex(nRBMCntWorkspace);
  }
  /* GreenFunc1: NQPFull, GreenFunc2: NQPFull+2*Nsize */
  const RealHamiltonianInput input = {ip, eleIdx, eleCfg, eleProjCnt, rbmCnt,
                                      maskWords, nRBMCntWorkspace};
  const double e = realHamiltonianSum(eleNum, &input);
#ifdef _DEBUG
  printf("    Debug: Release\n");
#endif
  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadDouble();
  if (nRBMCntWorkspace > 0) {
    ReleaseWorkSpaceThreadComplex();
  }
#ifdef _DEBUG
  printf("    Debug: HamRealFinish\n");
#endif
  return e;
}

double CalculateHamiltonian0_real(const int *eleNum) {
  return realHamiltonianSum(eleNum, NULL);
}

#endif
