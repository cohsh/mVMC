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
#include "calham_real.h"

double CalculateHamiltonian_real(const double ip, int *eleIdx, const int *eleCfg,
                                 int *eleNum, const int *eleProjCnt,
                                 const double complex *rbmCnt) {
  return creal(fixedSzHamiltonian(FIXED_SZ_REAL, ip, eleIdx, eleCfg, eleNum, eleProjCnt, rbmCnt, NULL));
}

double CalculateHamiltonian0_real(const int *eleNum) {
  return creal(CalculateHamiltonian0(eleNum));
}

#endif
