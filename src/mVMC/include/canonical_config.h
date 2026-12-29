/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Electron configuration update from vmcmake.c.
 * Copyright (C) 2016 The University of Tokyo, All rights reserved. */
#ifndef MVMC_CANONICAL_CONFIG_H
#define MVMC_CANONICAL_CONFIG_H

#include "global.h"

static inline int ordinaryCanonical(int mode) {
  return NVMCCalMode == mode &&
         !FlagGrandCanonical && !iFlgOrbitalGeneral &&
         !NProjBF && !FlagRBM && !NLanczosMode && !FlagLanczosGuide && !reweight;
}

static inline int ordinaryRealCanonical(int mode) {
  return !AllComplexFlag && ordinaryCanonical(mode);
}

static inline int ordinarySerialCanonical(int parentSize, int mode) {
  return parentSize == 1 && NThread == 1 && ordinaryRealCanonical(mode);
}

/* The mi-th electron with spin s hops to site rj */
static inline void updateEleConfig(int mi, int ri, int rj, int s,
                     int *eleIdx, int *eleCfg, int *eleNum) {
  eleIdx[mi+s*Ne] = rj;
  eleCfg[ri+s*Nsite] = -1;
  eleCfg[rj+s*Nsite] = mi;
  eleNum[ri+s*Nsite] = 0;
  eleNum[rj+s*Nsite] = 1;
  return;
}

/* Half filling gives equally many empty and doubly occupied sites.
 * Pair them in site order before moving either spin. The reverse move
 * then restores even the electron labels, without sorting the singles.
 * The caller supplies Nsite entries and checks the sector first. */
static inline int chargePairs(int *sites, const int *num) {
  int doubles = 0, holes = 0;
  for (int r = 0; r < Nsite; ++r) {
    const int n = num[r] + num[r + Nsite];
    if (n == 2) sites[doubles++] = r;
    if (n == 0) sites[Ne + holes++] = r;
  }
  return doubles;
}

static inline void transferPairs(int count, const int *source, const int *target,
                                 int *idx, int *cfg, int *num) {
  for (int k = 0; k < count; ++k) {
    const int from = source[k], to = target[k];
    for (int spin = 0; spin < 2; ++spin)
      updateEleConfig(cfg[from + spin*Nsite], from, to, spin, idx, cfg, num);
  }
}

#endif
