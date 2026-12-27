/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

Based on the mVMC-mini program (https://github.com/fiber-miniapp/mVMC-mini)
under the BSD 3-Clause License. Original update kernels by Satoshi Morita.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/

/* Instantiated once for each scalar type by pfupdate.c and pfupdate_real.c.
 * The sampler partitions projections across ranks and OpenMP threads.
 * Green functions partition operators across threads and use serial proposals. */
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include "matrix.h"

#if MVMC_PROPOSAL_REAL
#define PF_VALUE double
#define PF_PATH(name) name##_real
#define PF_TWO(name) name##_real
#define PF_WORK(name) name##Double
#else
#define PF_VALUE double complex
#define PF_PATH(name) name
#define PF_TWO(name) name##_fcmp
#define PF_WORK(name) name##Complex
#endif

static inline PF_VALUE PF_PATH(InverseBilinear)(
    const PF_VALUE *inv, const PF_VALUE *v, const PF_VALUE *u) {
  PF_VALUE value = 0.0;
  for (int i = 0; i < Nsize; ++i) {
    const PF_VALUE *row = inv + (size_t)i*Nsize;
    PF_VALUE inner = 0.0;
#pragma omp simd reduction(+:inner)
    for (int j = 0; j < Nsize; ++j) inner += row[j]*u[j];
    value += v[i]*inner;
  }
  return value;
}

/* Ratio for more than two distinct rows, with the upper triangle of the
 * reduced skew matrix written in row-major order. */
static PF_VALUE PF_PATH(ClassicManyRowRatio)(
    const int n, const int *rows, const PF_VALUE *inv, const PF_VALUE *vec,
    double *rwork) {
  if (n > INT_MAX / 2 || 2*n > INT_MAX / (2*n)) return NAN;
  const int dim = 2*n, lwork = dim*dim;
  /* Bound per-thread stack space independently of the operator order. */
  enum { small = 8 };
  PF_VALUE local[2 * small * small], pfaff;
  int pivots[small], info = 0;
  PF_VALUE *mat = local;
  int *iwork = pivots;
  if (dim > small) {
    if ((size_t)lwork > SIZE_MAX / sizeof(*mat) / 2) return NAN;
    mat = malloc(2 * sizeof(*mat) * (size_t)lwork);
    iwork = malloc(sizeof(*iwork) * (size_t)dim);
    if (!mat || !iwork) {
      free(mat);
      free(iwork);
      return NAN;
    }
  }
  PF_VALUE *work = mat + lwork;

  for (int k = 0; k < n; ++k) {
    const PF_VALUE *v = vec + (size_t)k*Nsize;
    const PF_VALUE *row = inv + (size_t)rows[k]*Nsize;
    for (int l = k+1; l < n; ++l) {
      const PF_VALUE *u = vec + (size_t)l*Nsize;
      mat[k*dim+l] = PF_PATH(InverseBilinear)(inv, v, u) + v[rows[l]];
      mat[(n+k)*dim+n+l] = row[rows[l]];
    }
    for (int l = 0; l < n; ++l) {
      const PF_VALUE *a = inv + (size_t)rows[l]*Nsize;
      PF_VALUE value = 0.0;
      for (int i = 0; i < Nsize; ++i) value += v[i]*a[i];
      mat[k*dim+n+l] = value;
    }
  }
  for (int k = 0; k < dim; ++k) {
    for (int l = 0; l < k; ++l) mat[k*dim+l] = -mat[l*dim+k];
    mat[k*dim+k] = 0.0;
  }
#if MVMC_PROPOSAL_REAL
  (void)rwork;
  M_DSKPFA("U", "P", &dim, mat, &dim, &pfaff, iwork, work, &lwork, &info);
#else
  M_ZSKPFA("U", "P", &dim, mat, &dim, &pfaff, iwork, work, &lwork, rwork, &info);
#endif
  if (mat != local) {
    free(iwork);
    free(mat);
  }
  if (info != 0) return NAN;
  return (n*(n-1)/2) % 2 ? -pfaff : pfaff;
}

/* idx already contains all moves. A zero component has no inverse and may
 * become nonzero at the destination. Rebuild only that component, retaining
 * the fast ratios for the regular terms of the same projected state. */
static inline PF_VALUE PF_PATH(ClassicProposalComponent)(
    int local, int global, const int *idx, int n, const int *rows,
    PF_VALUE *vec, double *rwork) {
  const PF_VALUE pf = PF_PATH(PfM)[local];
  if (pf == 0.0) return ClassicProposalPfaffian(idx, global, MVMC_PROPOSAL_REAL);
  const PF_VALUE *slater = PF_PATH(SlaterElm) + (size_t)global*Nsite2*Nsite2;
  const PF_VALUE *inv = PF_PATH(InvM) + (size_t)local*Nsize*Nsize;
  const int a = rows[0];
  const PF_VALUE *inv_a = inv + (size_t)a*Nsize;
  if (n == 1 || (n == 2 && a == rows[1])) {
    const int site = idx[a] + (a/Ne)*Nsite;
    const PF_VALUE *v = slater + (size_t)site*Nsite2;
    PF_VALUE ratio = 0.0;
#pragma omp simd reduction(+:ratio)
    for (int j = 0; j < Ne; ++j) ratio += inv_a[j] * v[idx[j]];
#pragma omp simd reduction(+:ratio)
    for (int j = Ne; j < Nsize; ++j) ratio += inv_a[j] * v[idx[j]+Nsite];
    return -ratio*pf;
  }

  for (int k = 0; k < n; ++k) {
    const int site = idx[rows[k]] + (rows[k]/Ne)*Nsite;
    const PF_VALUE *v = slater + (size_t)site*Nsite2;
    PF_VALUE *target = vec + (size_t)k*Nsize;
#pragma omp simd
    for (int i = 0; i < Nsize; ++i) target[i] = v[idx[i] + (i/Ne)*Nsite];
  }
  if (n > 2) return PF_PATH(ClassicManyRowRatio)(n, rows, inv, vec, rwork)*pf;

  const int b = rows[1];
  const PF_VALUE *inv_b = inv + (size_t)b*Nsize;
  const PF_VALUE *vec_b = vec + Nsize;
  PF_VALUE pa = 0.0, pb = 0.0, qa = 0.0, qb = 0.0;
#pragma omp simd reduction(+:pa,pb,qa,qb)
  for (int i = 0; i < Nsize; ++i) {
    pa += inv_a[i]*vec[i];
    pb += inv_b[i]*vec[i];
    qa += inv_a[i]*vec_b[i];
    qb += inv_b[i]*vec_b[i];
  }
  const PF_VALUE bMa = PF_PATH(InverseBilinear)(inv, vec_b, vec);
  return (inv_a[b]*vec_b[a] + inv_a[b]*bMa + pa*qb - pb*qa)*pf;
}

void PF_PATH(CalculateNewPfM)(int ma, int s, PF_VALUE *out, const int *idx,
                              int start, int end) {
  const int row = ma + s*Ne;
  for (int q = start; q < end; ++q)
    out[q-start] = PF_PATH(ClassicProposalComponent)(q-start, q, idx, 1, &row, NULL, NULL);
}

void PF_PATH(CalculateNewPfM2)(int ma, int s, PF_VALUE *out, const int *idx,
                               int start, int end) {
  const int row = ma + s*Ne;
#pragma omp parallel for
  for (int q = 0; q < end-start; ++q)
    out[q] = PF_PATH(ClassicProposalComponent)(q, start+q, idx, 1, &row, NULL, NULL);
}

void PF_TWO(CalculateNewPfMTwo)(int ma, int s, int mb, int t, PF_VALUE *out,
                                 const int *idx, int start, int end, PF_VALUE *vec) {
  const int rows[] = {ma + s*Ne, mb + t*Ne};
  for (int q = 0; q < end-start; ++q)
    out[q] = PF_PATH(ClassicProposalComponent)(q, start+q, idx, 2, rows, vec, NULL);
}

void PF_TWO(CalculateNewPfMTwo2)(int ma, int s, int mb, int t, PF_VALUE *out,
                                  const int *idx, int start, int end) {
  const int rows[] = {ma + s*Ne, mb + t*Ne};
  PF_WORK(RequestWorkSpaceThread)(2*Nsize);
#pragma omp parallel
  {
    PF_VALUE *vec = PF_WORK(GetWorkSpaceThread)(2*Nsize);
#pragma omp for
    for (int q = 0; q < end-start; ++q)
      out[q] = PF_PATH(ClassicProposalComponent)(q, start+q, idx, 2, rows, vec, NULL);
  }
  PF_WORK(ReleaseWorkSpaceThread)();
}

#undef PF_VALUE
#undef PF_PATH
#undef PF_TWO
#undef PF_WORK
