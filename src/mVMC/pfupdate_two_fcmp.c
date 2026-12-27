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
 * fast Pfaffian update for two-electron hopping
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "pfupdate_two_fcmp.h"
#ifndef _SRC_PFUPDATE_TWO_FCMP
#define _SRC_PFUPDATE_TWO_FCMP

void updateMAllTwo_child_fcmp(const int ma, const int s, const int mb, const int t,
                         const int raOld, const int rbOld,
                         const int *eleIdx, const int qpStart, const int qpEnd, const int qpidx,
                         double complex *vecP, double complex *vecQ, double complex *vecS, double complex *vecT);

/* Update PfM and InvM. The ma-th electron with spin s hops from raOld to site ra=eleIdx[msa],
   and then the mb-th electron with spin t hops from rbOld to site rb=eleIdx[msb] */
void UpdateMAllTwo_fcmp(const int ma, const int s, const int mb, const int t,
                   const int raOld, const int rbOld,
                   const int *eleIdx, const int qpStart, const int qpEnd) {
  const int qpNum = qpEnd-qpStart;
  int qpidx;
  double complex *vec1,*vec2,*vec3,*vec4;

  RequestWorkSpaceThreadComplex(4*Nsize);

#pragma omp parallel default(shared) private(vec1,vec2,vec3,vec4,qpidx)
  {
    vec1 = GetWorkSpaceThreadComplex(Nsize);
    vec2 = GetWorkSpaceThreadComplex(Nsize);
    vec3 = GetWorkSpaceThreadComplex(Nsize);
    vec4 = GetWorkSpaceThreadComplex(Nsize);
   
    #pragma omp for
    #pragma loop nounroll
    for(qpidx=0;qpidx<qpNum;qpidx++) {
      updateMAllTwo_child_fcmp(ma, s, mb, t, raOld, rbOld, eleIdx, qpStart, qpEnd, qpidx,
                          vec1, vec2, vec3, vec4);
    }
  }

  ReleaseWorkSpaceThreadComplex();
  return;
}

void updateMAllTwo_child_fcmp(const int ma, const int s, const int mb, const int t,
                         const int raOld, const int rbOld,
                         const int *eleIdx, const int qpStart, const int qpEnd, const int qpidx,
                         double complex *vecP, double complex *vecQ, double complex *vecS, double complex *vecT) {
  #pragma procedure serial
  const int msa = ma+s*Ne;
  const int msb = mb+t*Ne;
  const int rsa = eleIdx[msa] + s*Nsite;
  const int rsb = eleIdx[msb] + t*Nsite;
  const int rsaOld = raOld + s*Nsite;
  const int rsbOld = rbOld + t*Nsite;
  const int nsize = Nsize;

  const double complex *sltE = SlaterElm + (qpidx+qpStart)*Nsite2*Nsite2;;
  const double complex *sltE_a = sltE + rsa*Nsite2; /* update elements of msa-th row */
  const double complex *sltE_b = sltE + rsb*Nsite2; /* update elements of msb-th row */
  const double complex mOld_ab = sltE[rsaOld*Nsite2 + rsbOld];

  double complex *invM = InvM + qpidx*Nsize*Nsize;
  double complex *invM_a = invM + msa*Nsize;
  double complex *invM_b = invM + msb*Nsize;
  double complex *invM_i;
  double complex invM_ab = invM_a[msb];

  double complex ratio,det,invDet,bMa;
  double complex a,b,c,d,e,f;
  double complex p_i,p_j,q_i,q_j,s_i,s_j,t_i,t_j;
  double complex p_sum,q_sum;

  int msi,msj;
  int rsi;

  /* initialize vecP[i], vecQ[i] */
  /* vecS[i], vecT[i] are temporally used as
     vecS[i] = sltE[a][j], vecT[i] = sltE[b][j]. */
  #pragma loop noalias
  #pragma omp simd private(rsi)
  for(msi=0;msi<nsize;msi++) {
    vecP[msi]=0.0;
    vecQ[msi]=0.0;
    rsi = eleIdx[msi] + (msi/Ne)*Nsite;
    vecS[msi]=sltE_a[rsi];
    vecT[msi]=sltE_b[rsi];
  }
  /* Set vecS[b] = mOld_ab, which is (a,b)-elements of the old M. */
  vecS[msb] = mOld_ab;

  /* Calculate vecP[i], vecQ[i] */
  /* vecP[i]= sum_j invM[i][j]*sltE[a][j] */
  /* vecQ[i]= sum_j invM[i][j]*sltE[b][j] */
  /* vecP/vecQ are pre-zeroed above; assign the scalar reductions directly. */
  #pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    invM_i = invM + msi*Nsize;
    p_sum = 0.0;
    q_sum = 0.0;
    #pragma omp simd reduction(+:p_sum,q_sum)
    for(msj=0;msj<nsize;msj++) {
      p_sum += invM_i[msj]*vecS[msj];
      q_sum += invM_i[msj]*vecT[msj];
    }
    vecP[msi] = p_sum;
    vecQ[msi] = q_sum;
  }

  /* Update Paffian */
  bMa = 0.0;
  #pragma loop noalias
  #pragma omp simd reduction(+:bMa)
  for(msi=0;msi<nsize;msi++) {
    bMa += vecT[msi] * vecP[msi];
  }
  ratio = invM_ab*vecT[msa] + invM_ab*bMa
        + vecP[msa]*vecQ[msb] - vecP[msb]*vecQ[msa];
  PfM[qpidx] *= ratio;

  /* Set coefficients */
  a = -vecP[msa];
  b = vecP[msb];
  c = vecQ[msa];
  d = -vecQ[msb];
  e = -bMa - vecT[msa];
  f = invM_a[msb];

  det = a*d - b*c - e*f;
  invDet = 1.0/det;

  /* Calculate vecS[i], vecT[i] */
  /* vecS[i]= invM[a][i]/D, vecT[i]= invM[b][i]/D */
  #pragma loop noalias
  #pragma omp simd
  for(msi=0;msi<nsize;msi++) {
    vecS[msi] = invDet * invM_a[msi];
    vecT[msi] = invDet * invM_b[msi];
  }  

  /* Update InvM */
  #pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    invM_i = invM + msi*Nsize;
    p_i = vecP[msi];
    q_i = vecQ[msi];
    s_i = vecS[msi];
    t_i = vecT[msi];

    #pragma omp simd private(p_j,q_j,s_j,t_j)
    for(msj=0;msj<nsize;msj++) {
      p_j = vecP[msj];
      q_j = vecQ[msj];
      s_j = vecS[msj];
      t_j = vecT[msj];

      invM_i[msj] += a*(q_i * t_j - q_j * t_i)
        + b*(q_i * s_j - q_j * s_i)
        + c*(p_i * t_j - p_j * t_i)
        + d*(p_i * s_j - p_j * s_i)
        + e*det*(s_i * t_j - s_j * t_i)
        + f*invDet*(p_i * q_j - q_i * p_j);
    }
    invM_i[msa] += -c*t_i -d*s_i - f*invDet*q_i;
    invM_i[msb] += -a*t_i -b*s_i + f*invDet*p_i;
  }

  #pragma loop noalias
  #pragma omp simd private(p_j,q_j,s_j,t_j)
  for(msj=0;msj<nsize;msj++) {
    p_j = vecP[msj];
    q_j = vecQ[msj];
    s_j = vecS[msj];
    t_j = vecT[msj];

    invM_a[msj] += c*t_j + d*s_j + f*invDet*q_j;
    invM_b[msj] += a*t_j + b*s_j - f*invDet*p_j;
  }

  invM_a[msb] += f*invDet;
  invM_b[msa] -= f*invDet;

  return;
}

//e comp
#endif
