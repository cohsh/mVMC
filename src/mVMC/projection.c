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
 * Gutzwiller-Jastrow Projection and DH correlation factors
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "global.h"
#include "math.h"
#include "projection.h"

/* Projection coefficients enter the amplitude through their real parts. */
static inline double projectionExponent(const int *counts, const int *previous) {
  double value = 0.0;
  for (int p = 0; p < NProj; ++p) {
    const int delta = counts[p] - (previous ? previous[p] : 0);
    value += creal(Proj[p]) * (double)delta;
  }
  return value;
}

inline double LogProjVal(const int *counts) {
  return projectionExponent(counts, NULL);
}

inline double LogProjRatio(const int *counts, const int *previous) {
  return projectionExponent(counts, previous);
}

inline double ProjRatio(const int *counts, const int *previous) {
  return exp(LogProjRatio(counts, previous));
}

/* Each shell has two central occupations (holon, doublon) and z+1
 * possible counts of neighbours with the opposite occupation. */
static void countShell(int *counts, int groups, int **shell, int z,
                       const int *up, const int *down) {
  if (!groups) return;
  #pragma omp parallel for if(groups > 1) default(shared)
  for (int p = 0; p < groups; ++p) {
    for (int b = 0; b < 2 * (z + 1); ++b) counts[p + b * groups] = 0;
    for (int i = 0; i < Nsite; ++i) {
      const int occupation = up[i] + down[i];
      if (occupation == 1) continue;
      int opposite = 0;
      for (int k = 0; k < z; ++k) {
        const int j = shell[p][z*i + k];
        opposite += (up[j] + down[j] == 2 - occupation);
      }
      const int bin = occupation / 2 + 2 * opposite;
      ++counts[p + bin * groups];
    }
  }
}

static void countDoublonHolon(int *counts, const int *up, const int *down) {
  const int start = NGutzwillerIdx + NJastrowIdx + NSpinJastrowIdx;
  countShell(counts + start, NDoublonHolon2siteIdx, DoublonHolon2siteIdx, 2, up, down);
  countShell(counts + start + 6 * NDoublonHolon2siteIdx,
             NDoublonHolon4siteIdx, DoublonHolon4siteIdx, 4, up, down);
}

static inline int jastrowValue(const int *up, const int *down, int i, int spin) {
  return spin ? up[i] - down[i] : up[i] + down[i] - 1;
}

static inline void countJastrow(int *counts, int **index, const int *up,
                                const int *down, int spin) {
  for (int i = 0; i < Nsite; ++i) {
    const int xi = jastrowValue(up, down, i, spin);
    if (!xi) continue;
    for (int j = i + 1; j < Nsite; ++j)
      counts[index[i][j]] += xi * jastrowValue(up, down, j, spin);
  }
}

void MakeProjCnt(int *counts, const int *eleNum) {
  if (!NProj) return;
  const int *up = eleNum, *down = eleNum + Nsite;
  const int spinStart = NGutzwillerIdx + NJastrowIdx;
  for (int p = 0; p < spinStart + NSpinJastrowIdx; ++p) counts[p] = 0;
  if (NGutzwillerIdx)
    for (int i = 0; i < Nsite; ++i)
      counts[GutzwillerIdx[i]] += up[i] * down[i];
  if (NJastrowIdx)
    countJastrow(counts + NGutzwillerIdx, JastrowIdx, up, down, 0);
  if (NSpinJastrowIdx)
    countJastrow(counts + spinStart, SpinJastrowIdx, up, down, 1);
  if (NDoublonHolon2siteIdx || NDoublonHolon4siteIdx)
    countDoublonHolon(counts, up, down);
}

static inline int pairIndex(int **index, int i, int k) {
  return i < k ? index[i][k] : index[k][i];
}

/* x denotes the charge or magnetization AFTER the hop, d its change.
 * The endpoint pair changes by x_i*d_j + d_i*x_j - d_i*d_j. For an
 * on-site flip there is only one endpoint and no diagonal pair. */
static inline void updateJastrow(int *counts, int **index, const int *up,
                                 const int *down, int spin, int i, int j,
                                 int di, int dj) {
  if (i != j) {
    counts[pairIndex(index, i, j)] += dj * jastrowValue(up, down, i, spin)
                                    + di * jastrowValue(up, down, j, spin) - di * dj;
  }
  for (int k = 0; k < Nsite; ++k) {
    const int x = jastrowValue(up, down, k, spin);
    if (!x || k == i || k == j) continue;
    counts[pairIndex(index, i, k)] += di * x;
    counts[pairIndex(index, j, k)] += dj * x;
  }
}

/* One hop (i,s) -> (j,t). Successive hops may update counts in place. */
void UpdateProjCnt_fsz(int i, int j, int s, int t, int *counts,
                       const int *previous, const int *eleNum) {
  if (!NProj) return;
  const int *up = eleNum, *down = eleNum + Nsite;
  const int spinStart = NGutzwillerIdx + NJastrowIdx;
  const int copy = i == j ? NProj : spinStart + NSpinJastrowIdx;
  if (counts != previous)
    for (int p = 0; p < copy; ++p) counts[p] = previous[p];
  if (i == j && s == t) return;
  if (NSpinJastrowIdx)
    updateJastrow(counts + spinStart, SpinJastrowIdx, up, down, 1,
                  i, j, 2*s - 1, 1 - 2*t);
  if (i == j) return;
  if (NGutzwillerIdx) {
    counts[GutzwillerIdx[i]] -= up[i] + down[i];
    counts[GutzwillerIdx[j]] += up[j] * down[j];
  }
  if (NJastrowIdx)
    updateJastrow(counts + NGutzwillerIdx, JastrowIdx, up, down, 0, i, j, -1, 1);
  if (NDoublonHolon2siteIdx || NDoublonHolon4siteIdx)
    countDoublonHolon(counts, up, down);
}

void UpdateProjCnt(int i, int j, int s, int *counts, const int *previous,
                   const int *eleNum) {
  UpdateProjCnt_fsz(i, j, s, s, counts, previous, eleNum);
}
