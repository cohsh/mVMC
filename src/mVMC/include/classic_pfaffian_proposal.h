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

/* Proposal and inverse kernels instantiated by pfupdate.c and pfupdate_real.c.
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
  if (NThread == 1 || end - start <= 1) {
    PF_PATH(CalculateNewPfM)(ma, s, out, idx, start, end);
    return;
  }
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
  if (end == start) return;
  PF_WORK(RequestWorkSpaceThread)(2*Nsize);
  if (NThread == 1 || end - start == 1) {
    PF_TWO(CalculateNewPfMTwo)(ma, s, mb, t, out, idx, start, end,
                              PF_WORK(GetWorkSpaceThread)(2*Nsize));
  } else {
    const int rows[] = {ma + s*Ne, mb + t*Ne};
#pragma omp parallel
    {
      PF_VALUE *vec = PF_WORK(GetWorkSpaceThread)(2*Nsize);
#pragma omp for
      for (int q = 0; q < end-start; ++q)
        out[q] = PF_PATH(ClassicProposalComponent)(q, start+q, idx, 2, rows, vec, NULL);
    }
  }
  PF_WORK(ReleaseWorkSpaceThread)();
}

/* The accepted state uses the same skew updates for both scalar types.
 * Only regular endpoints reach these inverse kernels in ordinary VMC. */
void PF_PATH(updateMAll_child)(const int ma, const int s, const int *eleIdx,
                      const int qpStart, const int qpEnd, const int qpidx,
                      PF_VALUE *vec1, PF_VALUE *vec2) {
  #pragma procedure serial
  (void)qpEnd;
  const int msa = ma+s*Ne;
  const int rsa = eleIdx[msa] + s*Nsite;
  const int nsize = Nsize; /* optimization for Kei */

  int msi,msj,rsj;

  const PF_VALUE *sltE_a; /* update elements of msa-th row */
  PF_VALUE sltE_aj;
  PF_VALUE *invM;
  PF_VALUE *invM_i,*invM_j,*invM_a;

  PF_VALUE vec1_i,vec2_i;
  PF_VALUE invVec1_a;
  PF_VALUE tmp;

  sltE_a = PF_PATH(SlaterElm) + (size_t)(qpidx+qpStart)*Nsite2*Nsite2 + rsa*Nsite2;

  invM = PF_PATH(InvM) + (size_t)qpidx*Nsize*Nsize;
  invM_a = invM + msa*Nsize;

  #pragma omp simd
  for(msi=0;msi<nsize;msi++) vec1[msi] = 0.0;

  /* Calculate vec1[i] = sum_j invM[i][j] sltE[a][j] */
  /* Note that invM[i][j] = -invM[j][i] */
  #pragma loop noalias
  for(msj=0;msj<nsize;msj++) {
    rsj = eleIdx[msj] + (msj/Ne)*Nsite;
    sltE_aj = sltE_a[rsj];
    invM_j = invM + msj*Nsize;

    #pragma omp simd
    for(msi=0;msi<nsize;msi++) {
      vec1[msi] += -invM_j[msi] * sltE_aj;
    }
  }

  /* Update Pfaffian */
  tmp = vec1[msa];
  PF_PATH(PfM)[qpidx] *= -tmp;
  invVec1_a = -1.0/tmp;

  /* Scale the inverse row by the reciprocal update ratio. */
  #pragma loop noalias
  #pragma omp simd
  for(msi=0;msi<nsize;msi++) {
    vec2[msi] = invM_a[msi] * invVec1_a;
  }

  /* Update the inverse. */
  #pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    invM_i = invM + msi*Nsize;
    vec1_i = vec1[msi];
    vec2_i = vec2[msi];

    #pragma omp simd
    for(msj=0;msj<nsize;msj++) {
      invM_i[msj] += vec1_i * vec2[msj] - vec1[msj] * vec2_i;
    }

    invM_i[msa] -= vec2_i;
  }

  #pragma loop noalias
  #pragma omp simd
  for(msj=0;msj<nsize;msj++) {
    invM_a[msj] += vec2[msj];
  }

  return;
}

void PF_TWO(updateMAllTwo_child)(const int ma, const int s, const int mb, const int t,
                         const int raOld, const int rbOld,
                         const int *eleIdx, const int qpStart, const int qpEnd, const int qpidx,
                         PF_VALUE *vecP, PF_VALUE *vecQ, PF_VALUE *vecS, PF_VALUE *vecT) {
  (void)qpEnd;
  #pragma procedure serial
  const int msa = ma+s*Ne;
  const int msb = mb+t*Ne;
  const int rsa = eleIdx[msa] + s*Nsite;
  const int rsb = eleIdx[msb] + t*Nsite;
  const int rsaOld = raOld + s*Nsite;
  const int rsbOld = rbOld + t*Nsite;
  const int nsize = Nsize;

  const PF_VALUE *sltE = PF_PATH(SlaterElm) + (size_t)(qpidx+qpStart)*Nsite2*Nsite2;
  const PF_VALUE *sltE_a = sltE + rsa*Nsite2; /* update elements of msa-th row */
  const PF_VALUE *sltE_b = sltE + rsb*Nsite2; /* update elements of msb-th row */
  const PF_VALUE mOld_ab = sltE[rsaOld*Nsite2 + rsbOld];

  PF_VALUE *invM = PF_PATH(InvM) + (size_t)qpidx*Nsize*Nsize;
  PF_VALUE *invM_a = invM + msa*Nsize;
  PF_VALUE *invM_b = invM + msb*Nsize;
  PF_VALUE *invM_i;
  PF_VALUE invM_ab = invM_a[msb];

  PF_VALUE ratio,det,invDet,bMa;
  PF_VALUE a,b,c,d,e,f;
  PF_VALUE p_i,p_j,q_i,q_j,s_i,s_j,t_i,t_j;
  PF_VALUE p_sum,q_sum;

  int msi,msj;
  int rsi;

  /* Temporarily use the two scratch vectors as
     vecS[i] = sltE[a][j], vecT[i] = sltE[b][j]. */
  #pragma loop noalias
  #pragma omp simd private(rsi)
  for(msi=0;msi<nsize;msi++) {
    rsi = eleIdx[msi] + (msi/Ne)*Nsite;
    vecS[msi]=sltE_a[rsi];
    vecT[msi]=sltE_b[rsi];
  }
  /* Preserve the original matrix entry at the row intersection. */
  vecS[msb] = mOld_ab;

  /* Calculate vecP[i], vecQ[i] */
  /* vecP[i]= sum_j invM[i][j]*sltE[a][j] */
  /* vecQ[i]= sum_j invM[i][j]*sltE[b][j] */
  #pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    invM_i = invM + msi*Nsize;
    p_sum = 0.0;
    q_sum = 0.0;
    #pragma omp simd reduction(+:p_sum,q_sum)
    for(msj=0;msj<nsize;msj++) {
      p_sum += invM_i[msj]*vecS[msj];
      q_sum += invM_i[msj]*vecT[msj];
    }
    vecP[msi] = p_sum;
    vecQ[msi] = q_sum;
  }

  /* Update the Pfaffian. */
  bMa = 0.0;
  #pragma loop noalias
  #pragma omp simd reduction(+:bMa)
  for(msi=0;msi<nsize;msi++) {
    bMa += vecT[msi] * vecP[msi];
  }
  ratio = invM_ab*vecT[msa] + invM_ab*bMa
        + vecP[msa]*vecQ[msb] - vecP[msb]*vecQ[msa];
  PF_PATH(PfM)[qpidx] *= ratio;

  /* Set coefficients */
  a = -vecP[msa];
  b = vecP[msb];
  c = vecQ[msa];
  d = -vecQ[msb];
  e = -bMa - vecT[msa];
  f = invM_a[msb];

  det = a*d - b*c - e*f;
  invDet = 1.0/det;

  /* Calculate vecS[i], vecT[i] */
  /* vecS[i]= invM[a][i]/D, vecT[i]= invM[b][i]/D */
  #pragma loop noalias
  #pragma omp simd
  for(msi=0;msi<nsize;msi++) {
    vecS[msi] = invDet * invM_a[msi];
    vecT[msi] = invDet * invM_b[msi];
  }

  /* Update the inverse. */
  #pragma loop noalias
  for(msi=0;msi<nsize;msi++) {
    invM_i = invM + msi*Nsize;
    p_i = vecP[msi];
    q_i = vecQ[msi];
    s_i = vecS[msi];
    t_i = vecT[msi];

    #pragma omp simd private(p_j,q_j,s_j,t_j)
    for(msj=0;msj<nsize;msj++) {
      p_j = vecP[msj];
      q_j = vecQ[msj];
      s_j = vecS[msj];
      t_j = vecT[msj];

      invM_i[msj] += a*(q_i * t_j - q_j * t_i)
        + b*(q_i * s_j - q_j * s_i)
        + c*(p_i * t_j - p_j * t_i)
        + d*(p_i * s_j - p_j * s_i)
        + e*det*(s_i * t_j - s_j * t_i)
        + f*invDet*(p_i * q_j - q_i * p_j);
    }
    invM_i[msa] += -c*t_i -d*s_i - f*invDet*q_i;
    invM_i[msb] += -a*t_i -b*s_i + f*invDet*p_i;
  }

  #pragma loop noalias
  #pragma omp simd private(p_j,q_j,s_j,t_j)
  for(msj=0;msj<nsize;msj++) {
    p_j = vecP[msj];
    q_j = vecQ[msj];
    s_j = vecS[msj];
    t_j = vecT[msj];

    invM_a[msj] += c*t_j + d*s_j + f*invDet*q_j;
    invM_b[msj] += a*t_j + b*s_j - f*invDet*p_j;
  }

  invM_a[msb] += f*invDet;
  invM_b[msa] -= f*invDet;

  return;
}

static inline void PF_PATH(CommitComponent)(
    int ma, int s, int mb, int t, int oldA, int oldB, const int *idx,
    int start, int end, int q, PF_VALUE *v) {
  if (mb < 0)
    PF_PATH(updateMAll_child)(ma, s, idx, start, end, q, v, v + Nsize);
  else
    PF_TWO(updateMAllTwo_child)(ma, s, mb, t, oldA, oldB, idx, start, end,
                                q, v, v + Nsize, v + 2*Nsize, v + 3*Nsize);
}

/* Each worker reuses its own two or four vectors for the whole slice.
 * A single worker needs no OpenMP team for independent projections. */
static void PF_PATH(ApplyClassicUpdate)(
    int ma, int s, int mb, int t, int oldA, int oldB,
    const int *idx, int start, int end) {
  if (end == start) return;
  const int two = mb >= 0;
  const int length = (two ? 4 : 2) * Nsize;
  PF_WORK(RequestWorkSpaceThread)(length);
  if (NThread == 1 || end - start == 1) {
    PF_VALUE *v = PF_WORK(GetWorkSpaceThread)(length);
    for (int q = 0; q < end-start; ++q)
      PF_PATH(CommitComponent)(ma, s, mb, t, oldA, oldB, idx, start, end, q, v);
  } else {
#pragma omp parallel
    {
      PF_VALUE *v = PF_WORK(GetWorkSpaceThread)(length);
#pragma omp for
      for (int q = 0; q < end-start; ++q)
        PF_PATH(CommitComponent)(ma, s, mb, t, oldA, oldB, idx, start, end, q, v);
    }
  }
  PF_WORK(ReleaseWorkSpaceThread)();
}

#undef PF_VALUE
#undef PF_PATH
#undef PF_TWO
#undef PF_WORK
