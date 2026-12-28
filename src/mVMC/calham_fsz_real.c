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
 * calculate Hamiltonian
 *-------------------------------------------------------------
 *-------------------------------------------------------------*/

#include "calham_fsz_real.h"
#include "hamiltonian_diagonal.h"

#pragma once

double CalculateHamiltonian_fsz_real(const double ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt,int *eleSpn) {
  double e=0.0;
  int *myEleIdx, *myEleNum, *myProjCntNew,*myEleSpn;
  double *myBuffer;
  double  myEnergy;

  RequestWorkSpaceThreadInt(Nsize+Nsize+Nsite2+NProj);
  RequestWorkSpaceThreadDouble(NQPFull+2*Nsize);
  /* GreenFunc1: NQPFull, GreenFunc2: NQPFull+2*Nsize */

  /*
#pragma omp parallel default(shared)\
  private(myEleIdx,myEleNum,myProjCntNew,myBuffer,myEnergy,idx)  \
  reduction(+:e)
  */
#pragma omp parallel default(none)                                      \
  private(myEleIdx,myEleSpn,myEleNum,myProjCntNew,myBuffer,myEnergy) \
  firstprivate(ip, Nsize, Nsite2, NProj, NQPFull, \
               NTransfer, ParaTransfer, NPairHopping, PairHopping, ParaPairHopping, \
               NExchangeCoupling, ExchangeCoupling, ParaExchangeCoupling, NInterAll, InterAll, ParaInterAll) \
  shared(eleCfg, eleProjCnt, eleIdx, eleNum,eleSpn) reduction(+:e)
  {
    hamiltonianThreadState(eleIdx, eleNum, eleSpn, &myEleIdx, &myEleNum, &myEleSpn, &myProjCntNew);
    myBuffer = GetWorkSpaceThreadDouble(NQPFull+2*Nsize);

    MVMC_FSZ_ENERGY(myEnergy, double, eleNum,
                    GreenFunc1_fsz_real, GreenFunc1_fsz2_real, GreenFunc2_fsz_real, GreenFunc2_fsz2_real,
                    ip, myEleIdx, eleCfg, myEleNum, eleProjCnt, myEleSpn, myProjCntNew, myBuffer);

    #pragma omp master
    {StopTimer(72);}

    e += myEnergy;
  }

  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadDouble();
  return e;
}


