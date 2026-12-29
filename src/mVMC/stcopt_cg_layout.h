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
#include "include/mvmc_options.h"

/* A different grouping of the sample sum can change the CG stopping
 * iteration even when the final residual is small. Preserve the full
 * BLAS product unless a single-rank experiment explicitly requests panels.
 * Independent residuals and diagnostic products always use full width. */
static inline int SRCGProductWidth(int active, int samples, int ranks, int allowPanels) {
  if (!allowPanels || ranks != 1 || active <= 0 || !mvmcOptionEnabled("MVMC_CG_PANELS"))
    return samples;
  int width = (256 * 1024 / sizeof(double)) / active;
  width = width < 8 ? 8 : width - width % 8;
  return width < samples ? width : samples;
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

static inline int SRGramBlock(int active, int ranks) {
  return active / ranks + (active % ranks != 0);
}

/* Estimate the busiest rank, including one full factorization on the
 * root. Compare flops and collective payloads separately. These budgets
 * use the CG iteration cap and do not predict time to convergence. */
static inline int SRAutoGramFits(int order, int inner, int sample, int limit, int ranks) {
  if (order < 1 || order > inner / 2 || order / 2 >= limit || ranks < 1) return 0;
  const int active = sample ? inner : order;
  const int columns = sample ? order : inner;
  if (columns % ranks != 0) return 0;
  const double q = order, local = columns / ranks;
  const double k = sample ? SRGramBlock(active, ranks) : local;
  const double matvec = 4.0 * active * local;
  const double triangle = q * (q + 1.0) * k;
  const double factorSolve = q * q * (q / 3.0 + 2.0);
  /* Two passes for packing and verification. Woodbury also projects
   * the RHS and corrects the solution over each block of active rows. */
  const double dense = triangle + factorSolve + 2.0 * matvec + (sample ? 4.0 * q * k : 0.0);
  if (dense >= matvec * limit) return 0;
  if (ranks == 1) return 1;
  /* Count doubles per collective, including a full residual check.
   * Sample space also exchanges columns, reduces B^T h and gathers x. */
  const double product = 2.0 * active;
  const double exchange = sample ? k * local * (ranks - 1) + q + active : 0.0;
  return q * q + q + exchange + product < product * limit;
}

#endif
