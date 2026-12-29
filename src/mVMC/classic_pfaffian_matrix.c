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

MVMCPfaffianStatus mvmc_gather_projection_matrix(
    int nsite, int nsize, const int *idx, const int *spin,
    const double *slater, double *matrix,
    const double complex *zslater, double complex *zmatrix, int *upper_orbitals) {
  if (nsite <= 0 || nsite > INT_MAX / 2 || nsize <= 0 ||
      nsize % 2 || nsize / 2 > nsite || !idx ||
      !((slater && matrix && !zslater && !zmatrix) ||
        (zslater && zmatrix && !slater && !matrix)))
    return MVMC_PFAFFIAN_STATUS_INVALID_ARGUMENT;

  const int half = nsize / 2;
  for (int i = 0; i < nsize; ++i) {
    if (idx[i] < 0 || idx[i] >= nsite ||
        (spin && spin[i] != 0 && spin[i] != 1))
      return MVMC_PFAFFIAN_STATUS_INVALID_ARGUMENT;
    if (upper_orbitals)
      upper_orbitals[i] = mvmc_occupied_orbital(i, nsite, half, idx, spin);
  }
  for (int col = 0; col < nsize; ++col) {
    const int orbital = upper_orbitals ? upper_orbitals[col]
        : mvmc_occupied_orbital(col, nsite, half, idx, spin);
    const size_t base = (size_t)orbital * (2 * nsite);
    const int rows = upper_orbitals ? col + 1 : nsize;
    for (int row = 0; row < rows; ++row) {
      const size_t input = base + (upper_orbitals ? upper_orbitals[row]
          : mvmc_occupied_orbital(row, nsite, half, idx, spin));
      const size_t output = (size_t)col * nsize + row;
      if (matrix) matrix[output] = -slater[input];
      else zmatrix[output] = -zslater[input];
    }
  }
  return MVMC_PFAFFIAN_STATUS_OK;
}

MVMCPfaffianStatus mvmc_build_projection_matrix(
    int nsite, int nsize, const int *idx, const int *spin,
    const double *slater, double *matrix,
    const double complex *zslater, double complex *zmatrix) {
  return mvmc_gather_projection_matrix(nsite, nsize, idx, spin,
                                       slater, matrix, zslater, zmatrix, NULL);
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
