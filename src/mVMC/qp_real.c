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
 * Quantum Projection
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "qp_real.h"

#ifndef _SRC_QP_REAL
#define _SRC_QP_REAL

/* Calculate logarithm of inner product <phi|L|x> */
double CalculateLogIP_real(double* const pfM, const int qpStart, const int qpEnd, MPI_Comm comm) {
  return creal(clog(CalculateIP_real(pfM, qpStart, qpEnd, comm)));
}

/* Calculate inner product <phi|L|x> */
double  CalculateIP_real(double* const pfM, const int qpStart, const int qpEnd, MPI_Comm comm) {
  double ip = 0.0;
  for (int q = 0; q < qpEnd - qpStart; ++q)
    ip += creal(QPFullWeight[qpStart+q]) * pfM[q];
  reduceProjection(&ip, MPI_DOUBLE, comm);
  return ip;
}
#endif

