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
 * local Green Functions
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/

#include "locgrn_real.h"

#ifndef _SRC_LOCGRN_REAL
#define _SRC_LOCGRN_REAL

/* Short real and complex products share the wrappers in locgrn.c. */
double GreenFuncN_real(int n, int *rsi, int *rsj, double ip,
                       int *idx, const int *cfg, int *num, const int *proj,
                       double *buffer, int *nextProj) {
  return creal(fixedSzGreenTerm(n, rsi, rsj, ip, idx, cfg, num, proj, nextProj,
                                NULL, NULL, buffer, NULL, NULL, NULL, NULL));
}

#endif
