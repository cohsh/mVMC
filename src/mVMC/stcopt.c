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
 * Stochastic Reconfiguration method
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/

// #define _DEBUG_STCOPT

#include "stcopt.h"
#include "gc_size.h"

/* OO and HO form one contiguous reduction, followed by a native O vector.
 * The derivative kernels also need 2*SROptSize complex entries for a real
 * wave function. Only that linear scratch vector is separate in this case. */
typedef struct {
  int rows;
  int moments;
  size_t elements;
} SRLayout;

static inline int SRRows(void) {
  /* ReadDef bounds 2*(NPara+1) before setting SROptSize. */
  return AllComplexFlag == 0 ? SROptSize : 2*SROptSize;
}

static SRLayout SRBufferLayout(void) {
  SRLayout layout;
  layout.rows = SRRows();
  const size_t rows = (size_t)layout.rows;
  const size_t overlap = GCCheckedMulSize(rows, NSRCG == 0 ? rows : 2);
  /* Both the workspace and the MPI reduction accept an int count. */
  layout.moments = GCCheckedSizeToInt(GCCheckedAddSize(overlap, rows),
                                      "SR moments");
  layout.elements = GCCheckedAddSize((size_t)layout.moments, rows);
  return layout;
}

/* Direct SR retains the interleaved parameter slots used by OptFlag and
 * SRinfo. An imaginary slot of a real wave function is a virtual zero. */
static inline int SRDirectRow(int slot) {
  if (AllComplexFlag != 0) return slot + 2;
  return slot % 2 == 0 ? slot / 2 + 1 : -1;
}

static inline double SRDirectMoment(size_t index) {
  return AllComplexFlag == 0 ? SROptOO_real[index] : creal(SROptOO[index]);
}

static inline double SRDirectCovariance(int pi, int pj) {
  const int i = SRDirectRow(pi), j = SRDirectRow(pj);
  if (i < 0 || j < 0) return 0.0;
  return SRDirectMoment((size_t)i * SRRows() + j)
       - SRDirectMoment(i) * SRDirectMoment(j);
}

static inline double SRDirectMatrix(int pi, int pj) {
  const double value = SRDirectCovariance(pi, pj);
  return pi == pj ? value * (1.0 + DSROptStaDel) : value;
}

static inline double SRDirectEnergyMoment(int row) {
  return AllComplexFlag == 0 ? SROptHO_real[row] : creal(SROptHO[row]);
}

static inline double SRDirectRHS(int pi, double scale) {
  const int i = SRDirectRow(pi);
  if (i < 0) return 0.0;
  return scale * 2.0 * (SRDirectEnergyMoment(i)
                       - SRDirectEnergyMoment(0) * SRDirectMoment(i));
}

int StochasticOpt(MPI_Comm comm) {
  const int nPara=NPara;
  double *r; /* the parameter change */
  int nSmat;
  int smatToParaIdx[2*NPara];//TBC

  int cutNum=0,optNum=0;
  double sDiag,sDiagMax,sDiagMin;
  double diagCutThreshold;

  int si; /* index for matrix S */
  int pi; /* index for variational parameters */

  double rmax;
  int simax;
  int info=0;

  double complex *para=Para;

  int rank,size;
  MPI_Comm_rank(comm,&rank);
  MPI_Comm_size(comm,&size);

  r = GCCheckedMalloc(GCCheckedMulSize(2*(size_t)SROptSize, sizeof(*r)),
                      "direct SR update");
  r[0] = 0.0;

  StartTimer(50);
  #pragma omp parallel for default(shared) private(pi)
  #pragma loop noalias
  for(pi=0;pi<2*nPara;pi++) {
    r[pi] = SRDirectCovariance(pi, pi);
#ifdef _DEBUG_STCOPT
  fprintf(stderr, "DEBUG in %s (%d): r[%d] = %lf\n", __FILE__, __LINE__, pi, r[pi]);
#endif
  }

// search for max and min
  sDiag = r[0];
  sDiagMax=sDiag; sDiagMin=sDiag;
  for(pi=0;pi<2*nPara;pi++) {
    sDiag = r[pi];
    if(sDiag>sDiagMax) sDiagMax=sDiag;
    if(sDiag<sDiagMin) sDiagMin=sDiag;
  }

// threshold
// optNum = number of parameters 
// cutNum: number of paramers that are cut
  diagCutThreshold = sDiagMax*DSROptRedCut;
  si = 0;
  for(pi=0;pi<2*nPara;pi++) {
    //printf("DEBUG: nPara=%d pi=%d OptFlag=%d r=%lf\n",nPara,pi,OptFlag[pi],r[pi]);
    if(OptFlag[pi]!=1) { /* fixed by OptFlag */
      optNum++;
      continue; //skip sDiag
    }
// s:this part will be skipped if OptFlag[pi]!=1
    sDiag = r[pi];
    if(sDiag < diagCutThreshold) { /* fixed by diagCut */
      cutNum++;
    } else { /* optimized */
      smatToParaIdx[si] = pi; // si -> restricted parameters , pi -> full paramer 0 <-> 2*NPara
      si += 1;
    }
// e
  }
  nSmat = si;
  for(si=nSmat;si<2*nPara;si++) {
    smatToParaIdx[si] = -1; // parameters that will not be optimized
  }

#ifdef _DEBUG_STCOPT
  printf("DEBUG in %s (%d): diagCutThreshold = %lg\n", __FILE__, __LINE__, diagCutThreshold);
  printf("DEBUG in %s (%d): optNum, cutNum, nSmat, 2*nPara == %d, %d, %d, %d\n", __FILE__, __LINE__, optNum, cutNum, nSmat, 2*nPara);
#endif

  StopTimer(50);
  StartTimer(51);


  //printf("DEBUG: nSmat=%d \n",nSmat);
  /* calculate r[i]: global vector [nSmat] */
  info = stcOptMain(r, nSmat, smatToParaIdx, comm);

  StopTimer(51);
  StartTimer(52);

  /*** print zqp_SRinfo.dat ***/
  if(rank==0) {
    if(info!=0) fprintf(stderr, "StcOpt: DPOSV info=%d\n",info);
    rmax = r[0]; simax=0;;
    for(si=0;si<nSmat;si++) {
      if(fabs(rmax) < fabs(r[si])) {
        rmax = r[si]; simax=si;
      }
    }

    fprintf(FileSRinfo, "%5d %5d %5d %5d % .5e % .5e % .5e %5d\n",NPara,nSmat,optNum,cutNum,
            sDiagMax,sDiagMin,rmax,smatToParaIdx[simax]);
  }

  /*** check inf and nan ***/
  if(rank==0) {
    for(si=0;si<nSmat;si++) {
      if( !isfinite(r[si]) ) {
        fprintf(stderr, "StcOpt: r[%d]=%.10lf\n",si,r[si]);
        info = 1;
        break;
      }
    }
  }
  MPI_Bcast(&info, 1, MPI_INT, 0, comm);

  /* update variational parameters */
  if(info==0 && rank==0) {
    //#pragma omp parallel for default(shared) private(si,pi)
    #pragma loop noalias
    #pragma loop norecurrence para
    for(si=0;si<nSmat;si++) {
      pi = smatToParaIdx[si];
      if(pi%2==0){
        para[pi/2]     += r[si];  // real
      }else{
        para[(pi-1)/2] += r[si]*I; // imag
      }
    }
  }

  free(r);

  StopTimer(52);
  return info;
}
