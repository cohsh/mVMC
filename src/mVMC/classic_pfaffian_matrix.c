/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/

#include "classic_pfaffian_matrix.h"

#include <limits.h>
#include <stddef.h>

/* A null spin array denotes the spin-major layout used by the classic
 * state and Krylov evaluators. The FSZ sampler supplies explicit spins. */
static int orbital(int i, int sites, int half, const int *idx, const int *spin) {
  return idx[i] + sites * (spin ? spin[i] : i >= half);
}

MVMCPfaffianStatus mvmc_build_projection_matrix(
    int nsite, int nsize, const int *idx, const int *spin,
    const double *slater, double *matrix,
    const double complex *zslater, double complex *zmatrix) {
  if (nsite <= 0 || nsite > INT_MAX / 2 || nsize <= 0 ||
      nsize % 2 || nsize / 2 > nsite || !idx ||
      !((slater && matrix && !zslater && !zmatrix) ||
        (zslater && zmatrix && !slater && !matrix)))
    return MVMC_PFAFFIAN_STATUS_INVALID_ARGUMENT;

  for (int i = 0; i < nsize; ++i) {
    if (idx[i] < 0 || idx[i] >= nsite ||
        (spin && spin[i] != 0 && spin[i] != 1))
      return MVMC_PFAFFIAN_STATUS_INVALID_ARGUMENT;
  }
  const int half = nsize / 2;
  for (int col = 0; col < nsize; ++col) {
    const size_t base = (size_t)orbital(col, nsite, half, idx, spin) * (2 * nsite);
    for (int row = 0; row < nsize; ++row) {
      const size_t input = base + orbital(row, nsite, half, idx, spin);
      const size_t output = (size_t)col * nsize + row;
      if (matrix) matrix[output] = -slater[input];
      else zmatrix[output] = -zslater[input];
    }
  }
  return MVMC_PFAFFIAN_STATUS_OK;
}

MVMCPfaffianStatus mvmc_classic_pfaffian_build_real_matrix(
    const double *slater, int nsite, int nsize, const int *ele_idx,
    double *matrix) {
  return mvmc_build_projection_matrix(nsite, nsize, ele_idx, NULL,
                                      slater, matrix, NULL, NULL);
}

MVMCPfaffianStatus mvmc_classic_pfaffian_build_complex_matrix(
    const double complex *slater, int nsite, int nsize,
    const int *ele_idx, double complex *matrix) {
  return mvmc_build_projection_matrix(nsite, nsize, ele_idx, NULL,
                                      NULL, NULL, slater, matrix);
}
