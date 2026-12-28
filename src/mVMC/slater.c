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
 * slater elements
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include <complex.h>
#include "./include/global.h"
#include "./include/slater.h"
#include "./include/work_loop.h"
#include "./include/gc_spin_support.h"
#include "./include/gc_component.h"
#include "./include/gc_size.h"
#include "./include/matrix_gc.h"
#include "./include/workspace.h"

#pragma once
void UpdateSlaterElm_fcmp() {
  int ri,ori,tri,sgni,rsi0,rsi1;
  int rj,orj,trj,sgnj,rsj0,rsj1;
  int qpidx,mpidx,spidx,optidx;
  double cs,cc,ss;
  double complex slt_ij,slt_ji;
  int *xqp, *xqpSgn, *xqpOpt, *xqpOptSgn;
  double complex *sltE,*sltE_i0,*sltE_i1;

  GCSpinTriplet = 0;
  GCSpinSinglet = 0;
  if (FlagGrandCanonical && !iFlgOrbitalGeneral && NSPGaussLeg > 1) {
    GCSpinTriplet = GCSpinPureTriplet(Nsite, NSlater, OrbitalIdx,
                                    OrbitalSgn, Slater);
    if (NSPStot > 0)
      GCSpinSinglet = GCSpinPureSinglet(Nsite, NSlater, OrbitalIdx,
                                        OrbitalSgn, Slater);
  }

  #pragma omp parallel for default(shared)        \
    private(qpidx,optidx,mpidx,spidx,                      \
            xqpOpt,xqpOptSgn,xqp,xqpSgn,cs,cc,ss,sltE,     \
            ri,ori,tri,sgni,rsi0,rsi1,sltE_i0,sltE_i1,      \
            rj,orj,trj,sgnj,rsj0,rsj1,slt_ij,slt_ji)
  #pragma loop noalias
  for(qpidx=0;qpidx<NQPFull;qpidx++) {
    // qpidx  = optidx*NQPFix+NSPGaussLeg*mpidx+spidx 
    // NQPFix = NSPGaussLeg*NMPTrans
    optidx    = qpidx / NQPFix;                // optidx -> optrans projection (will not be used ?)
    mpidx     = (qpidx%NQPFix) / NSPGaussLeg;  // mpidx  -> momentum projection
    spidx     = qpidx % NSPGaussLeg;           // spidx  -> spin     projection

    xqpOpt    = QPOptTrans[optidx];    //
    xqpOptSgn = QPOptTransSgn[optidx]; //
    xqp       = QPTrans[mpidx];        //QPTrans[i][j]: i # of trans. op.,j origin of trans. op. 
    xqpSgn    = QPTransSgn[mpidx];
    cs        = SPGLCosSin[spidx];
    cc        = SPGLCosCos[spidx];
    ss        = SPGLSinSin[spidx];
    
    sltE      = SlaterElm + qpidx*Nsite2*Nsite2;
    
    for(ri=0;ri<Nsite;ri++) {
      ori     = xqpOpt[ri];           // ri (OptTrans) -> ori (Trans)-> tri
      tri     = xqp[ori];
      sgni    = xqpSgn[ori]*xqpOptSgn[ri];
      rsi0    = ri;
      rsi1    = ri+Nsite;
      sltE_i0 = sltE + rsi0*Nsite2;
      sltE_i1 = sltE + rsi1*Nsite2;
      
      for(rj=0;rj<Nsite;rj++) {
        orj = xqpOpt[rj];
        trj = xqp[orj];
        sgnj = xqpSgn[orj]*xqpOptSgn[rj];
        rsj0 = rj;
        rsj1 = rj+Nsite;
        
        slt_ij = Slater[ OrbitalIdx[tri][trj] ] * (double)(OrbitalSgn[tri][trj]*sgni*sgnj);
        slt_ji = Slater[ OrbitalIdx[trj][tri] ] * (double)(OrbitalSgn[trj][tri]*sgni*sgnj);
        
        sltE_i0[rsj0] = -(slt_ij - slt_ji)*cs;   // up   - up
        sltE_i0[rsj1] =   slt_ij*cc + slt_ji*ss; // up   - down
        sltE_i1[rsj0] = -slt_ij*ss - slt_ji*cc;  // down - up
        sltE_i1[rsj1] =  (slt_ij - slt_ji)*cs;   // down - down 
      }
    }
  }

  return;
}

/* Contract d Pf / d A with d A / d F. For the fixed-Sz inverse convention
 * the first factor is -Pf(A) A^{-1} in row-major order. A cofactor matrix
 * already contains this product, including its finite value at Pf(A) = 0. */
static inline void contractSlaterComponent(int qp, int count, int stride, int general,
                                    const int *spin, const int *mapped,
                                    const int *sign, const double complex *matrix,
                                    double complex scale, double complex *buffer,
                                    const double *realMatrix) {
  const int offset = (qp / NSPGaussLeg) * count;
  const int *site = mapped + offset;
  const int *phase = sign + offset;
  double complex *out = buffer + (size_t)qp * NSlater;
  double complex alpha[2][2] = {{scale, scale}, {scale, scale}};
  if (!general) {
    /* Coefficients of the direct F_ij term in UpdateSlaterElm_fcmp.
     * The transposed contribution cancels the 1/2 in d log Pf. */
    const int s = qp % NSPGaussLeg;
    alpha[0][0] = -scale * creal(SPGLCosSin[s]);
    alpha[0][1] =  scale * creal(SPGLCosCos[s]);
    alpha[1][0] = -scale * creal(SPGLSinSin[s]);
    alpha[1][1] =  scale * creal(SPGLCosSin[s]);
  }
  for (int i = 0; i < count; ++i) {
    const int *index = OrbitalIdx[site[i]];
    const int *orbitalSign = OrbitalSgn[site[i]];
    const size_t base = (size_t)i * stride;
    const double complex *coefficient = alpha[spin[i]];
    /* A canonical real inverse has two contiguous spin sectors. An
     * exactly zero rotation coefficient removes a whole block of terms. */
    const int first = realMatrix && coefficient[0] == 0.0 ? Ne : 0;
    const int end = realMatrix && coefficient[1] == 0.0 ? Ne : count;
    for (int j = first; j < end; ++j) {
      const int t = site[j];
      const double complex factor = coefficient[spin[j]];
      const double complex term = realMatrix
          ? realMatrix[base+j] * creal(factor) : matrix[base+j] * factor;
      out[index[t]] += term * (double)(phase[i] * phase[j] * orbitalSign[t]);
    }
  }
}

/* The real inverse belongs to a fixed-spin SR measurement. Keep the
 * signed cofactor and complex projection weights on their usual paths. */
static double complex slaterDerivativePf(int q, const double *realInverse) {
  return realInverse ? PfM_real[q] : PfM[q];
}

static void contractProjectedSlater(double complex *srOptO, double complex ip,
                                const int *eleIdx, int count, int grandCanonical,
                                const double *realInverse) {
  const int general = grandCanonical && iFlgOrbitalGeneral;
  const int stride = grandCanonical ? NsizeMax : count;
  const int translations = NQPFull / NSPGaussLeg;
  const int mapSize = GCCheckedSizeToInt(GCCheckedMulSize(translations, count),
                                         "Slater translation map");
  const int intCount = GCCheckedSizeToInt(
      GCCheckedMulSize(2, GCCheckedAddSize(mapSize, count)), "Slater index workspace");
  const int bufferCount = GCCheckedSizeToInt(GCCheckedMulSize(NQPFull, NSlater),
                                             "Slater derivative buffer");
  const double complex invIP = 1.0 / ip;
  for (int k = 0; k < NSlater; ++k) {
    srOptO[2*k] = 0.0;
    srOptO[2*k+1] = 0.0;
  }
  if (!count || !NSlater) return;

  /* Translate each occupied spin-orbital once per spatial operation.
   * The map is shared by all spin angles and all derivative directions. */
  RequestWorkSpaceInt(intCount);
  int *spin = GetWorkSpaceInt(count);
  int *occupied = GetWorkSpaceInt(count);
  int *mapped = GetWorkSpaceInt(mapSize);
  int *sign = GetWorkSpaceInt(mapSize);
  for (int i = 0; i < count; ++i) {
    spin[i] = grandCanonical ? eleIdx[i] / Nsite : i >= Ne;
    occupied[i] = grandCanonical ? eleIdx[i] : eleIdx[i] + spin[i] * Nsite;
  }
  for (int t = 0; t < translations; ++t) {
    const int opt = t / NMPTrans;
    const int mp = t % NMPTrans;
    for (int i = 0; i < count; ++i) {
      const int r = occupied[i] - spin[i] * Nsite;
      const int x = QPOptTrans[opt][r];
      mapped[t * count + i] = QPTrans[mp][x] + (general ? spin[i] * Nsite : 0);
      sign[t * count + i] = QPOptTransSgn[opt][r] * QPTransSgn[mp][x];
    }
  }

  int needGradient = grandCanonical;
  for (int q = 0; q < NQPFull && !needGradient; ++q)
    needGradient = slaterDerivativePf(q, realInverse) == 0.0;
  const int gradientCount = needGradient ? GCCheckedSizeToInt(
      GCCheckedMulSize(count, stride), "Slater cofactor matrix") : 0;
  RequestWorkSpaceComplex(GCCheckedSizeToInt(
      GCCheckedAddSize(bufferCount, gradientCount), "Slater derivative workspace"));
  double complex *buffer = GetWorkSpaceComplex(bufferCount);
  for (int i = 0; i < bufferCount; ++i) buffer[i] = 0.0;

  if (!grandCanonical) {
    MVMC_WORK_LOOP(NThread > 1 && NQPFull > 1, q, NQPFull, "omp parallel for",
      const double complex pf = slaterDerivativePf(q, realInverse);
      if (pf == 0.0) continue;
      const size_t offset = (size_t)q * count * count;
      contractSlaterComponent(q, count, stride, general, spin, mapped, sign,
                              realInverse ? NULL : InvM + offset, -pf, buffer,
                              realInverse ? realInverse + offset : NULL);
    );
  }
  if (needGradient) {
    /* One matrix suffices. The cofactor expansion parallelizes over minors. */
    double complex *gradient = GetWorkSpaceComplex(gradientCount);
    for (int q = 0; q < NQPFull; ++q) {
      if (!grandCanonical && slaterDerivativePf(q, realInverse) != 0.0) continue;
      const int status = grandCanonical
          ? GCComponentGradient(q, q, count, occupied, gradient, GCComponentThreadCache())
          : SlaterComponentCofactors(q, count, occupied, gradient, stride, NULL);
      if (status != GC_MALL_OK) {
        fprintf(stderr, "Error: Slater derivative failed at qp=%d (status=%d).\n",
                q, status);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
      contractSlaterComponent(q, count, stride, general, spin, mapped, sign,
                              gradient, 1.0, buffer, NULL);
    }
  }

  /* Preserve projection order independently of the OpenMP schedule. */
  for (int q = 0; q < NQPFull; ++q) {
    const double complex *row = buffer + (size_t)q * NSlater;
    for (int k = 0; k < NSlater; ++k) {
      const double complex value = QPFullWeight[q] * row[k];
      srOptO[2*k] += value;
    }
  }
  for (int k = 0; k < NSlater; ++k) {
    /* The imaginary direction is a signed component swap. Rotate the
     * accumulated numerator once, before the original normalization. */
    srOptO[2*k+1] = srOptO[2*k] * I;
    srOptO[2*k] *= invIP;
    srOptO[2*k+1] *= invIP;
  }
  ReleaseWorkSpaceInt();
  ReleaseWorkSpaceComplex();
}

void ProjectedSlaterDiff(double complex *srOptO, double complex ip,
                         const int *eleIdx, int count, int grandCanonical) {
  contractProjectedSlater(srOptO, ip, eleIdx, count, grandCanonical, NULL);
}

void SlaterElmDiff_fcmp(double complex *srOptO, const double complex ip, int *eleIdx) {
  ProjectedSlaterDiff(srOptO, ip, eleIdx, Nsize, 0);
}
