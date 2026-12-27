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
 * Stochastic Reconfiguration method by DPOSV
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "stcopt_dposv.h"
#ifndef _SRC_STCOPT_DPOSV
#define _SRC_STCOPT_DPOSV

/* calculate the parameter change r[nSmat] from SOpt.*/
int stcOptMain(double *g, const int nSmat, const int * const smatToParaIdx, MPI_Comm comm)
{
  /* for DPOSV */
  char uplo;
  int n,nrhs,lds,ldg,info;
  double *S;
  StartTimer(53);

  const size_t count = GCCheckedMulSize((size_t)nSmat, (size_t)nSmat);
  S = GCCheckedMalloc(GCCheckedMulSize(count, sizeof(*S)), "direct SR matrix");
  stcOptInit(S, g, nSmat, smatToParaIdx);

  uplo='U'; n=nSmat; nrhs=1; lds=n; ldg=n;
  M_DPOSV(&uplo, &n, &nrhs, S, &lds, g, &ldg, &info);

  free(S);
  StopTimer(53);
  return info;
}

/* calculate and store S and g in the equation to be solved, Sx=g */
void stcOptInit(double *const S, double *const g, const int nSmat, const int *const smatToParaIdx) {
  for (int si = 0; si < nSmat; ++si) {
    const int pi = smatToParaIdx[si];
    for (int sj = 0; sj < nSmat; ++sj)
      S[si + (size_t)nSmat*sj] = SRDirectMatrix(pi, smatToParaIdx[sj]);
    g[si] = SRDirectRHS(pi, -DSROptStepDt);
  }
}

#endif
