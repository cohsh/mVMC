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
#include <fenv.h>
#include <float.h>
#include <limits.h>
#include <string.h>

#include "canonical_math.h"

enum { projectionWordBits = CHAR_BIT * sizeof(unsigned) };

static inline int projectionWords(void) {
  return NProj / projectionWordBits + (NProj % projectionWordBits != 0);
}

/* Projection coefficients enter the amplitude through their real parts. */
static inline double projectionParameter(int p) {
  return creal(Proj[p]);
}

/* For a spin-preserving hop, each active channel contributes two rows
 * and an endpoint correction. Include both on-site terms. Either the
 * grouped count sum or the field contraction has absolute term sum at
 * most k*peak and at most k rounding steps along a term's path. Keep
 * their combined absolute log-ratio error below 1e-11 even in cancellation,
 * with ample exponent range for exp. Otherwise retain the count order. */
static inline int projectionFieldSize(double peak, const double *charge) {
  const int channels = (NJastrowIdx != 0) + (NSpinJastrowIdx != 0);
  if (!channels || Nsite <= 0 || Nsite > INT_MAX / channels) return 0;
  const int size = channels * Nsite;
  const double k = 2.0 * size + 2.0;
  const double limit = fmin(1e-11 / (2.0 * DBL_EPSILON * k), 0.5 * log(DBL_MAX));
  if (!isfinite(peak) || peak < 0) return 0;
  if (peak <= limit/k) return size;
  if (!charge || NSpinJastrowIdx || !NJastrowIdx) return 0;

  /* A single large on-site parameter need not bound every pair.
   * Charges are -1, 0 or 1. Bound each of the two fields by the largest
   * absolute row sum, then allow the endpoint and both on-site terms.
   * Round the bound outwards, retaining the same error and range tests. */
  double largest = 0.0;
  for (int i = 0; i < Nsite; ++i) {
    double row = 0.0;
    for (int j = 0; j < Nsite; ++j)
      row = nextafter(row + fabs(charge[(size_t)i*Nsite+j]), INFINITY);
    if (!isfinite(row)) return 0;
    largest = fmax(largest, row);
  }
  const double bound = nextafter(2.0*largest + nextafter(3.0*peak, INFINITY), INFINITY);
  return bound <= limit ? size : 0;
}

/* One transfer touches at most two pairs per other site and Jastrow
 * channel. Reserve the mask for large, weakly shared parameter tables.
 * Shell factors require a full recount. Even an unchanged count must
 * contribute 0 * Inf or 0 * NaN in the presence of nonfinite parameters. */
static inline int projectionTransferPlan(int *fieldSize) {
  if (fieldSize) *fieldSize = 0;
  if (NDoublonHolon2siteIdx || NDoublonHolon4siteIdx ||
      NProj <= 4LL * Nsite || fegetround() != FE_TONEAREST) return 0;
  double peak = 0.0;
  for (int p = 0; p < NProj; ++p) {
    const double value = projectionParameter(p);
    if (!isfinite(value)) return 0;
    if (fieldSize && fabs(value) > peak) peak = fabs(value);
  }
  if (fieldSize) *fieldSize = projectionFieldSize(peak, NULL);
  return projectionWords();
}

static inline int projectionTransferWords(void) {
  return projectionTransferPlan(NULL);
}

/* Called only for nonzero words. */
static inline int firstProjectionBit(unsigned word) {
#if defined(__GNUC__) || defined(__clang__)
  return __builtin_ctz(word);
#else
  int index = 0;
  while ((word & 1u) == 0) {
    word >>= 1;
    ++index;
  }
  return index;
#endif
}

static inline double addProjectionTerm(double value, int p, const int *counts,
                                       const int *previous) {
  const int delta = counts[p] - (previous ? previous[p] : 0);
  return value + projectionParameter(p) * (double)delta;
}

/* Read or commit only initialized scratch entries. Shared indices occur
 * once, in dense summation order. Commit only after final acceptance. */
static inline double visitProjectionChanges(const int *counts, const int *previous,
                                             const unsigned *changed, int *commit) {
  double value = 0.0;
  const int words = projectionWords();
  for (int w = 0; w < words; ++w) {
    for (unsigned bits = changed[w]; bits; bits &= bits - 1) {
      const int p = w * projectionWordBits + firstProjectionBit(bits);
      if (commit) commit[p] = counts[p];
      else value = addProjectionTerm(value, p, counts, previous);
    }
  }
  return value;
}

static inline void commitProjection(int *current, const int *counts, const unsigned *changed) {
  if (changed) visitProjectionChanges(counts, NULL, changed, current);
  else if (NProj) memcpy(current, counts, (size_t)NProj * sizeof(*current));
}

static inline double projectionExponent(const int *counts, const int *previous,
                                        const unsigned *changed) {
  if (changed) return visitProjectionChanges(counts, previous, changed, NULL);
  double value = 0.0;
  for (int p = 0; p < NProj; ++p)
    value = addProjectionTerm(value, p, counts, previous);
  return value;
}

inline double LogProjVal(const int *counts) {
  return projectionExponent(counts, NULL, NULL);
}

inline double LogProjRatio(const int *counts, const int *previous) {
  return projectionExponent(counts, previous, NULL);
}

static inline double projectionRatio(const int *counts, const int *previous,
                                     const unsigned *changed) {
  return exp(projectionExponent(counts, previous, changed));
}

inline double ProjRatio(const int *counts, const int *previous) {
  return projectionRatio(counts, previous, NULL);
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

/* Visit each upper-triangular pair once, either binning its product or
 * distributing the two contributions to h = V x (zero diagonal). */
static inline void accumulateJastrow(int *counts, double *field, int offset,
                                     int **index, const int *up, const int *down, int spin) {
  if (field) memset(field, 0, (size_t)Nsite * sizeof(*field));
  for (int i = 0; i < Nsite; ++i) {
    const int xi = jastrowValue(up, down, i, spin);
    if (!field && !xi) continue;
    for (int j = i + 1; j < Nsite; ++j) {
      const int xj = jastrowValue(up, down, j, spin);
      const int p = offset + index[i][j];
      if (field) {
        const double v = projectionParameter(p);
        field[i] += v * xj;
        field[j] += v * xi;
      } else {
        counts[p] += xi * xj;
      }
    }
  }
}

static inline void projectJastrow(int *counts, double *field, const int *num) {
  if (NJastrowIdx) {
    accumulateJastrow(counts, field, NGutzwillerIdx, JastrowIdx, num, num + Nsite, 0);
    if (field) field += Nsite;
  }
  if (NSpinJastrowIdx)
    accumulateJastrow(counts, field, NGutzwillerIdx + NJastrowIdx,
                      SpinJastrowIdx, num, num + Nsite, 1);
}

void MakeProjCnt(int *counts, const int *eleNum) {
  if (!NProj) return;
  const int *up = eleNum, *down = eleNum + Nsite;
  const int spinStart = NGutzwillerIdx + NJastrowIdx;
  for (int p = 0; p < spinStart + NSpinJastrowIdx; ++p) counts[p] = 0;
  if (NGutzwillerIdx)
    for (int i = 0; i < Nsite; ++i)
      counts[GutzwillerIdx[i]] += up[i] * down[i];
  projectJastrow(counts, NULL, eleNum);
  if (NDoublonHolon2siteIdx || NDoublonHolon4siteIdx)
    countDoublonHolon(counts, up, down);
}

static inline int pairIndex(int **index, int i, int k) {
  return i < k ? index[i][k] : index[k][i];
}

typedef struct {
  int source, target;
} GutzwillerChange;

static inline GutzwillerChange gutzwillerChange(int i, int j, const int *up, const int *down) {
  return (GutzwillerChange){-(up[i] + down[i]), up[j] * down[j]};
}

/* The field belongs to the initial configuration. For a legal hop i -> j,
 * dx = sign * (e_j - e_i), so dx^T h + dx^T V dx / 2 contains -V_ij
 * once for each channel. On-site occupancies are read AFTER the hop. */
static inline double projectionFieldRatio(const double *field, int i, int j,
                                          int spin, const int *num) {
  double exponent = 0.0;
  if (NGutzwillerIdx) {
    const GutzwillerChange d = gutzwillerChange(i, j, num, num + Nsite);
    exponent = gutzExponent(d.source, d.target, projectionParameter(GutzwillerIdx[i]),
                            projectionParameter(GutzwillerIdx[j]));
  }
  if (NJastrowIdx) {
    exponent += chargeFieldChange(field[i], field[j],
        projectionParameter(NGutzwillerIdx + pairIndex(JastrowIdx, i, j)));
    field += Nsite;
  }
  if (NSpinJastrowIdx)
    exponent += (1 - 2 * spin) * (field[j] - field[i])
              - projectionParameter(NGutzwillerIdx + NJastrowIdx + pairIndex(SpinJastrowIdx, i, j));
  return exp(exponent);
}

typedef struct {
  int *counts;
  const int *previous;
  unsigned *changed;
} ProjectionUpdate;

/* A masked transfer uses private scratch. Only a first visit copies the
 * original count. Later visits accumulate into the same integer bin. */
static inline void addProjectionCount(ProjectionUpdate update, int p, int delta) {
  if (update.changed) {
    unsigned *word = update.changed + p / projectionWordBits;
    const unsigned bit = 1u << (p % projectionWordBits);
    if (!(*word & bit)) {
      *word |= bit;
      update.counts[p] = update.previous[p];
    }
  }
  update.counts[p] += delta;
}

/* x denotes the charge or magnetization AFTER the hop, d its change.
 * The endpoint pair changes by x_i*d_j + d_i*x_j - d_i*d_j. For an
 * on-site flip there is only one endpoint and no diagonal pair. */
static inline void updateJastrow(ProjectionUpdate update, int offset,
                                 int **index, const int *up,
                                 const int *down, int spin, int i, int j,
                                 int di, int dj) {
  if (i != j) {
    const int delta = dj * jastrowValue(up, down, i, spin)
                    + di * jastrowValue(up, down, j, spin) - di * dj;
    addProjectionCount(update, offset + pairIndex(index, i, j), delta);
  }
  for (int k = 0; k < Nsite; ++k) {
    const int x = jastrowValue(up, down, k, spin);
    if (!x || k == i || k == j) continue;
    addProjectionCount(update, offset + pairIndex(index, i, k), di * x);
    addProjectionCount(update, offset + pairIndex(index, j, k), dj * x);
  }
}

/* One hop (i,s) -> (j,t). Only a single hop may use a mask.
 * Successive hops use complete counts and may update in place. */
static inline void updateProjection(int i, int j, int s, int t, int *counts,
                                    const int *previous, const int *eleNum,
                                    unsigned *changed) {
  if (!NProj) return;
  const ProjectionUpdate update = {counts, previous, changed};
  const int *up = eleNum, *down = eleNum + Nsite;
  const int spinStart = NGutzwillerIdx + NJastrowIdx;
  const int copy = i == j ? NProj : spinStart + NSpinJastrowIdx;
  if (changed)
    memset(changed, 0, projectionWords() * sizeof(*changed));
  else if (counts != previous)
    for (int p = 0; p < copy; ++p) counts[p] = previous[p];
  if (i == j && s == t) return;
  if (NSpinJastrowIdx)
    updateJastrow(update, spinStart, SpinJastrowIdx, up, down, 1,
                  i, j, 2*s - 1, 1 - 2*t);
  if (i == j) return;
  if (NGutzwillerIdx) {
    const GutzwillerChange d = gutzwillerChange(i, j, up, down);
    addProjectionCount(update, GutzwillerIdx[i], d.source);
    addProjectionCount(update, GutzwillerIdx[j], d.target);
  }
  if (NJastrowIdx)
    updateJastrow(update, NGutzwillerIdx, JastrowIdx, up, down, 0, i, j, -1, 1);
  if (NDoublonHolon2siteIdx || NDoublonHolon4siteIdx)
    countDoublonHolon(counts, up, down);
}

void UpdateProjCnt_fsz(int i, int j, int s, int t, int *counts,
                       const int *previous, const int *eleNum) {
  updateProjection(i, j, s, t, counts, previous, eleNum, NULL);
}

void UpdateProjCnt(int i, int j, int s, int *counts, const int *previous,
                   const int *eleNum) {
  UpdateProjCnt_fsz(i, j, s, s, counts, previous, eleNum);
}
