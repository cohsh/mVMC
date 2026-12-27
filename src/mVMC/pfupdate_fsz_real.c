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
 * fast Pfaffian update
 *-------------------------------------------------------------
 *-------------------------------------------------------------*/

#include "pfupdate_fsz_real.h"
#ifndef _PFUDATE_FSZ_REAL_SRC
#define _PFUDATE_FSZ_REAL_SRC

void UpdateMAll_fsz_real(int a, int s, const int *idx, const int *spin,
                       int start, int end) {
  ApplyRowUpdate_real(a, s, -1, 0, 0, 0, idx, spin, start, end);
}

#endif
