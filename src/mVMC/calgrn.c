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
 * Cauculate Green Functions
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "calgrn.h"
#include "canonical_config.h"
#include "finite_complex.h"
#ifndef _CALGRN_SRC
#define _CALGRN_SRC

/* An operator acting between fixed-Sz configurations must preserve Sz
 * and the occupation of every localized spin. Check the entire product:
 * a single factor of an exchange need not satisfy either constraint. */
static int DirectGreenAllowed(const int *row, int pairs) {
  int spinChange = 0;
  for (int k = 0; k < pairs; ++k)
    spinChange += row[4*k+1] - row[4*k+3];
  if (spinChange != 0) return 0;
  if (NLocSpn == 0 || NLanczosMode != 0) return 1;
  for (int j = 0; j < 2*pairs; ++j) {
    const int site = row[2*j];
    if (LocSpn[site]) {
      int change = 0;
      for (int k = 0; k < pairs; ++k)
        change += (row[4*k] == site) - (row[4*k+2] == site);
      if (change != 0) return 0;
    }
  }
  return 1;
}

/* A real wave function may still use complex projection weights. Only
 * bypass the complex inverse when every consumer uses real proposals. */
static int useRealDirectGreen(void) {
  return ordinaryRealCanonical(1) && finiteRealArray(QPFullWeight, NQPFull);
}

int CalculateGreenFunc(const double w, const double complex ip, int *eleIdx, int *eleCfg,
                        int *eleNum, int *eleProjCnt, const double complex *rbmCnt) {

  int idx,idx0,idx1;
  int k, offset, nbody;
  int ri,rj,s,rk,rl,t;
  double complex tmp;
  int *myEleIdx, *myEleNum, *myProjCntNew, *myRsi, *myRsj;
  double complex *myBuffer;
  double complex *myRBMCntNew;
  double *myRWork;
  double two_pi = 2.0*acos(-1.0);
  int site_idx, spin_idx, rsi_idx, rsi;
  int x, y, z;
  double Wx, Wy, Wz;
  double weight;
  int maxNBodyG = (NBodyGMaxN > 2) ? NBodyGMaxN : 2;
  const int real = useRealDirectGreen();
  const int length = NQPFull + maxNBodyG*Nsize;
  const int needNBodyRWork = !real && NNBodyG > 0 && NBodyGMaxN > 2;
  int invalid = 0;
  const FixedGreenProducts products = prepareFixedGreenProducts(real, eleIdx, eleNum);

  RequestWorkSpaceThreadInt(Nsize+Nsite2+NProj+2*maxNBodyG);
  if (real) RequestWorkSpaceThreadDouble(length);
  else {
    RequestWorkSpaceThreadComplex(length + FlagRBM*NRBM_PhysLayerIdx+Nneuron);
    if (needNBodyRWork) RequestWorkSpaceThreadDouble(LapackLWork);
  }

#pragma omp parallel default(shared) reduction(|:invalid) \
  private(myRBMCntNew, myEleIdx,myEleNum,myProjCntNew,myRsi,myRsj,myBuffer,myRWork,idx)
  {
    /* A fresh copy per worker and sample. Only fixedSzGreenHops writes to
     * myEleNum after the copy, using 0 and 1 for both moves and restores. */
    FixedSzObservation observation = {.products = &products};
    myEleIdx = GetWorkSpaceThreadInt(Nsize);
    myEleNum = GetWorkSpaceThreadInt(Nsite2);
    myProjCntNew = GetWorkSpaceThreadInt(NProj);
    myRsi = GetWorkSpaceThreadInt(maxNBodyG);
    myRsj = GetWorkSpaceThreadInt(maxNBodyG);
    double *realBuffer = real ? GetWorkSpaceThreadDouble(length) : NULL;
    myBuffer = real ? NULL : GetWorkSpaceThreadComplex(length);
    myRBMCntNew = FlagRBM ? GetWorkSpaceThreadComplex(NRBM_PhysLayerIdx+Nneuron) : NULL;
    myRWork = needNBodyRWork ? GetWorkSpaceThreadDouble(LapackLWork) : NULL;

    #pragma loop noalias
    for(idx=0;idx<Nsize;idx++) myEleIdx[idx] = eleIdx[idx];
    #pragma loop noalias
    for(idx=0;idx<Nsite2;idx++) myEleNum[idx] = eleNum[idx];

    #pragma omp master
    {StartTimer(50);}

    #pragma omp for private(idx,ri,rj,s,tmp) schedule(dynamic) nowait
    for(idx=0;idx<NCisAjs;idx++) {
      if (!DirectGreenAllowed(CisAjsIdx[idx], 1)) {
        LocalCisAjs[idx] = 0.0;
        continue;
      }
      ri = CisAjsIdx[idx][0];
      rj = CisAjsIdx[idx][2];
      s  = CisAjsIdx[idx][3];
      tmp = fixedSzGreenShort((FixedSzHop){ri,rj,s},NULL,ip,myEleIdx,eleCfg,myEleNum,eleProjCnt,
                       myProjCntNew,rbmCnt,myRBMCntNew,realBuffer,myBuffer,&observation,NULL);
      LocalCisAjs[idx] = tmp;
    }
    #pragma omp master
    {StopTimer(50);StartTimer(51);}

    #pragma omp for private(idx,ri,rj,s,rk,rl,t,tmp) schedule(dynamic)
    for(idx=0;idx<NCisAjsCktAltDC;idx++) {
      const int *row = CisAjsCktAltDCIdx[idx];
      if (!DirectGreenAllowed(row, 2)) {
        LocalCisAjsCktAltDC[idx] = 0.0;
        continue;
      }
      ri = row[0];
      rj = row[2];
      s  = row[1];
      rk = row[4];
      rl = row[6];
      t  = row[5];

      /* Opposite spin flips give A+ B C+ D = delta(B,C) A+ D - A+ D C+ B.
       * For B=C combine both terms into A+ D (1 - n_B). */
      const int exchange = s != row[3];
      if (exchange && rj == rk) {
        tmp = myEleNum[rj+t*Nsite] ? 0.0 :
            fixedSzGreenShort((FixedSzHop){ri,rl,s},NULL,ip,myEleIdx,eleCfg,myEleNum,eleProjCnt,
                       myProjCntNew,rbmCnt,myRBMCntNew,realBuffer,myBuffer,&observation,NULL);
      } else {
        tmp = fixedSzGreenShort((FixedSzHop){ri,exchange ? rl : rj,s},
                                &(FixedSzHop){rk,exchange ? rj : rl,t},
                               ip,myEleIdx,eleCfg,myEleNum,eleProjCnt,
                               myProjCntNew,rbmCnt,myRBMCntNew,realBuffer,myBuffer,&observation,NULL);
        if (exchange) tmp = -tmp;
      }
      LocalCisAjsCktAltDC[idx] = tmp;
    }

    #pragma omp master
    {StopTimer(51);StartTimer(52);}

    #pragma omp for private(idx) nowait
    for(idx=0;idx<NCisAjs;idx++) {
      PhysCisAjs[idx] += w*LocalCisAjs[idx];
      invalid |= !finite_complex(PhysCisAjs[idx]);
    }

    #pragma omp for private(idx) nowait
    for (idx=0;idx<NCisAjsCktAltDC;idx++) {
      PhysCisAjsCktAltDC[idx] += w*LocalCisAjsCktAltDC[idx];
      invalid |= !finite_complex(PhysCisAjsCktAltDC[idx]);
    }

    #pragma omp master
    {StopTimer(52);StartTimer(53);}

    #pragma omp for private(idx,idx0,idx1) nowait
    for(idx=0;idx<NCisAjsCktAlt;idx++) {
      idx0 = CisAjsCktAltIdx[idx][0];
      idx1 = CisAjsCktAltIdx[idx][1];
      PhysCisAjsCktAlt[idx] += w*LocalCisAjs[idx0]*conj(LocalCisAjs[idx1]);// TBC conj ok?
      invalid |= !finite_complex(PhysCisAjsCktAlt[idx]);
    }

    #pragma omp master
    {StopTimer(53);StartTimer(54);}

    for(idx=0;idx<NTwist;idx++) {
      #pragma omp single
      weight = 0.0;
      #pragma omp for private(site_idx, ri, s, rsi, x,y,z, Wx, Wy,Wz,tmp) reduction(+:weight)
      for(site_idx=0;site_idx<2*Nsite;site_idx++) {
        ri  = TwistIdx[idx][2*site_idx];
        s   = TwistIdx[idx][2*site_idx+1];
        rsi = ri + s*Nsite;

        x = LatticeIdx[ri][0];
        y = LatticeIdx[ri][1];
        z = LatticeIdx[ri][2];

        Wx = ParaTwist[idx][3*site_idx + 0];
        Wy = ParaTwist[idx][3*site_idx + 1];
        Wz = ParaTwist[idx][3*site_idx + 2];
        tmp = x*Wx + y*Wy + z*Wz;

        weight += tmp*(double)myEleNum[rsi];
      }
      #pragma omp single
      {
        PhysTwist[idx] += w*cexp(I*two_pi*weight);
        invalid |= !finite_complex(PhysTwist[idx]);
      }
    }

    #pragma omp for private(idx,k,offset,nbody,tmp) schedule(dynamic)
    for(idx=0;idx<NNBodyG;idx++) {
      nbody = NBodyGN[idx];
      offset = NBodyGOffset[idx];
      /* The factors of one product occupy consecutive four-integer rows. */
      if (!DirectGreenAllowed(NBodyGIdx[offset], nbody)) continue;
      for(k=0;k<nbody;k++) {
        myRsi[k] = NBodyGIdx[offset+k][0] + NBodyGIdx[offset+k][1]*Nsite;
        myRsj[k] = NBodyGIdx[offset+k][2] + NBodyGIdx[offset+k][3]*Nsite;
      }
      tmp = fixedSzGreenTerm(nbody,myRsi,myRsj,ip,myEleIdx,eleCfg,myEleNum,
                             eleProjCnt,myProjCntNew,rbmCnt,myRBMCntNew,
                             realBuffer,myBuffer,myRWork,&observation,NULL);
      PhysNBodyG[idx] += w*tmp;
      invalid |= !finite_complex(PhysNBodyG[idx]);
    }

    #pragma omp master
    {StopTimer(54);}
  }

  free(products.table);
  free(products.column);
  ReleaseWorkSpaceThreadInt();
  if (!real) ReleaseWorkSpaceThreadComplex();
  if (real || needNBodyRWork) ReleaseWorkSpaceThreadDouble();
  return !invalid;
}



#endif
