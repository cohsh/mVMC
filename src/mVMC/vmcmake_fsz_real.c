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
 * make sample
 *-------------------------------------------------------------
 *-------------------------------------------------------------*/
#include "vmcmake_fsz_real.h"
#ifndef _SRC_VMCMAKE_FSZ_REAL
#define _SRC_VMCMAKE_FSZ_REAL

/* Keep both external entry points while sharing the FSZ sampler and its
 * initial configuration generator with the complex kernels. */
void VMCMakeSample_fsz_real(MPI_Comm comm) {
  MakeSampleFSZ(comm, 1);
}

int makeInitialSample_fsz_real(int *eleIdx, int *eleCfg, int *eleNum,
    int *eleProjCnt, int *eleSpn, int qpStart, int qpEnd, MPI_Comm comm) {
  return InitialSampleFSZ(eleIdx, eleCfg, eleNum, eleProjCnt, eleSpn,
                          qpStart, qpEnd, comm, 1);
}

#endif
