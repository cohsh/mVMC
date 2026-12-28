/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/

#ifndef MVMC_SRCG_LAYOUT_H
#define MVMC_SRCG_LAYOUT_H

#include "include/gc_size.h"

/* At these dimensions the real matrix occupies at least 4 MiB.
 * The CG cache target admits only the minimum panel width. */
static inline int SRCGLargeProduct(int active, int samples) {
  return active >= 4096 && samples >= 128 && samples % 8 == 0;
}

/* Offsets in doubles. Each BLAS dimension fits in int, but a column
 * offset or the total number of elements may exceed INT_MAX. */
typedef struct {
  size_t g, diagonal, mean, real, imag, yReal, yImag, partialSum, q, d, r, count;
} SRCGLayout;

static inline SRCGLayout SRCGWorkspaceLayout(size_t active, size_t samples,
                                            int complex_mode) {
  SRCGLayout l;
  const size_t matrix = GCCheckedMulSize(active, samples);
  l.g = active;  /* The update occupies the first active entries. */
  l.diagonal = GCCheckedAddSize(l.g, active);
  l.mean = GCCheckedAddSize(l.diagonal, active);
  l.real = GCCheckedAddSize(l.mean, active);
  l.imag = GCCheckedAddSize(l.real, matrix);
  l.yReal = GCCheckedAddSize(l.imag, complex_mode ? matrix : 0);
  l.yImag = GCCheckedAddSize(l.yReal, samples);
  l.partialSum = GCCheckedAddSize(l.yImag, complex_mode ? samples : 0);
  l.q = GCCheckedAddSize(l.partialSum, active);
  l.d = GCCheckedAddSize(l.q, active);
  l.r = GCCheckedAddSize(l.d, active);
  l.count = GCCheckedAddSize(l.r, active);
  return l;
}

/* Bound automatic selection by both storage and arithmetic. The order is
 * the smaller dimension, so the square factor may use at most half as
 * many entries as the columns. Keep the original CG iteration guard.
 * Estimate dense work in floating-point operations, not elapsed time.
 * Convert dimensions before products, which can exceed even SIZE_MAX. */
static inline int SRAutoGramFits(int order, int inner, int sample, int limit) {
  if (order < 1 || order > inner / 2 || order / 2 >= limit) return 0;
  const double q = order, k = inner;
  const double matvec = 4.0 * q * k;  /* two rectangular matrix-vector products */
  const double triangle = q * (q + 1.0) * k;
  const double factorSolve = q * q * (q / 3.0 + 2.0);
  /* Center and scale the columns, then check the original residual.
   * Woodbury also projects the RHS and applies the correction. */
  const double dense = triangle + factorSolve + (sample ? 3.0 : 2.0) * matvec;
  return dense < matvec * limit;
}

#endif
