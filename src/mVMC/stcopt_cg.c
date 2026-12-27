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

#include "stcopt_cg_layout.h"

typedef struct {
  size_t count;
  double *x, *g, *diagonal, *mean, *real, *imag, *yReal, *yImag, *partialSum, *q, *d, *r;
} SRCGWorkspace;

static SRCGWorkspace SRCGAllocate(int active, int complex_mode) {
  const SRCGLayout l = SRCGWorkspaceLayout(active, NVMCSample, complex_mode);
  /* The reusable scratch API accepts int lengths. Keep its usual lifetime
   * for small solves and own any larger matrix for this solve alone. */
  double *storage;
  if (l.count <= INT_MAX) {
    const int count = GCCheckedSizeToInt(l.count, "SR-CG workspace");
    RequestWorkSpaceDouble(count);
    storage = GetWorkSpaceDouble(count);
  } else {
    storage = GCCheckedMalloc(GCCheckedMulSize(l.count, sizeof(*storage)),
                              "large SR-CG workspace");
  }
  return (SRCGWorkspace){
      .count = l.count, .x = storage, .g = storage + l.g,
      .diagonal = storage + l.diagonal, .mean = storage + l.mean,
      .real = storage + l.real, .imag = complex_mode ? storage + l.imag : NULL,
      .yReal = storage + l.yReal, .yImag = complex_mode ? storage + l.yImag : NULL,
      .partialSum = storage + l.partialSum, .q = storage + l.q,
      .d = storage + l.d, .r = storage + l.r};
}

static void SRCGRelease(const SRCGWorkspace *work) {
  if (work->count <= INT_MAX) ReleaseWorkSpaceDouble();
  else free(work->x);
}

static double SRCGQuotient(double numerator, double denominator) {
  if (!isfinite(numerator) || !isfinite(denominator) || fabs(denominator) < 1.0e-20)
    return NAN;
  return numerator / denominator;
}

static void SRCGPrecondition(int n, const double *diagonal,
                             const double *residual, double *out) {
  const double scale = 1.0 + DSROptStaDel;
  const double epsilon = 1.0e-12;
#pragma omp parallel for
  for (int i = 0; i < n; ++i) {
    double d = scale * diagonal[i];
    if (!isfinite(d) || fabs(d) < epsilon)
      d = d < 0.0 ? -epsilon : epsilon;
    out[i] = residual[i] / d;
  }
}

// #define _DEBUG_STCOPT_CG
// #define _DEBUG_STCOPT_CG_PRINT_SMAT

inline double xdot(const int n, const double * const p, const double * const q) {
  int i;
  double z=0;
  #pragma loop noalias
  for(i=0;i<n;i++) {
    z += p[i]*q[i];
  }
  return z;
}

inline double get_absmax(int idx_start, int idx_end, const double * const p) {
  int pi;
  if (idx_end <= idx_start) return 0.0;
  double absval_max=fabs(p[idx_start]);

  #pragma loop noalias
  for (  pi=idx_start+1; pi < idx_end; pi ++ ) {
    if ( absval_max < fabs(p[pi]) ) absval_max = fabs(p[pi]) ;
  }
  return absval_max;
}

extern inline double xdot(const int n, const double * const p, const double * const q);
extern inline double get_absmax(int idx_start, int idx_end, const double * const p);

#define MVMC_SRCG_REAL
#include "stcopt_cg_impl.c"
#undef MVMC_SRCG_REAL
#include "stcopt_cg_impl.c"

int StochasticOptCG(MPI_Comm comm)
{
  int ret=0;
  if(AllComplexFlag==0){
    if(RescaleSmat) Rescale4SRCG_real(comm);
    ret = StochasticOptCG_real(comm);
  }else{
    if(RescaleSmat) Rescale4SRCG_fcmp(comm);
    ret = StochasticOptCG_fcmp(comm);
  }
  return ret;
}
