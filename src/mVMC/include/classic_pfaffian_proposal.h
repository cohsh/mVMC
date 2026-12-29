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
#include "classic_pfaffian_matrix.h"
#include "finite_complex.h"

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

/* Rank-two Pfaffian ratio. The direct and batched contractions must
 * use the same row convention and the same sign for the cross term. */
static inline PF_VALUE PF_PATH(ClassicPairRatio)(
    PF_VALUE ab, PF_VALUE ba, PF_VALUE bilinear,
    PF_VALUE pa, PF_VALUE pb, PF_VALUE qa, PF_VALUE qb) {
  return ab*ba + ab*bilinear + pa*qb - pb*qa;
}

/* idx already contains all moves. A zero component has no inverse and may
 * become nonzero at the destination. Rebuild only that component, retaining
 * the fast ratios for the regular terms of the same projected state. */
static inline PF_VALUE PF_PATH(ProposalForRows)(
    int local, int global, const int *idx, const int *spin,
    int n, const int *rows, PF_VALUE *vec, PF_VALUE *second, double *rwork) {
  const PF_VALUE pf = PF_PATH(PfM)[local];
  if (pf == 0.0) return ClassicProposalPfaffian(idx, spin, global, MVMC_PROPOSAL_REAL);
  const PF_VALUE *slater = PF_PATH(SlaterElm) + (size_t)global*Nsite2*Nsite2;
  const PF_VALUE *inv = PF_PATH(InvM) + (size_t)local*Nsize*Nsize;
  const int a = rows[0];
  const PF_VALUE *inv_a = inv + (size_t)a*Nsize;
  if (n == 1 || (n == 2 && a == rows[1])) {
    const int site = mvmc_occupied_orbital(a, Nsite, Ne, idx, spin);
    const PF_VALUE *v = slater + (size_t)site*Nsite2;
    PF_VALUE ratio = 0.0;
    /* Preserve the two contiguous spin runs of the fixed-Sz reduction. */
    if (spin) {
#pragma omp simd reduction(+:ratio)
      for (int j = 0; j < Nsize; ++j)
        ratio += inv_a[j] * v[mvmc_occupied_orbital(j, Nsite, Ne, idx, spin)];
    } else {
#pragma omp simd reduction(+:ratio)
      for (int j = 0; j < Ne; ++j) ratio += inv_a[j] * v[idx[j]];
#pragma omp simd reduction(+:ratio)
      for (int j = Ne; j < Nsize; ++j) ratio += inv_a[j] * v[idx[j]+Nsite];
    }
    return -ratio*pf;
  }

  for (int k = 0; k < n; ++k) {
    const int site = mvmc_occupied_orbital(rows[k], Nsite, Ne, idx, spin);
    const PF_VALUE *v = slater + (size_t)site*Nsite2;
    PF_VALUE *target = k == 1 && second ? second : vec + (size_t)k*Nsize;
#pragma omp simd
    for (int i = 0; i < Nsize; ++i) target[i] = v[mvmc_occupied_orbital(i, Nsite, Ne, idx, spin)];
  }
  if (n > 2) return PF_PATH(ClassicManyRowRatio)(n, rows, inv, vec, rwork)*pf;

  const int b = rows[1];
  const PF_VALUE *inv_b = inv + (size_t)b*Nsize;
  const PF_VALUE *vec_b = second ? second : vec + Nsize;
  PF_VALUE pa = 0.0, pb = 0.0, qa = 0.0, qb = 0.0;
#pragma omp simd reduction(+:pa,pb,qa,qb)
  for (int i = 0; i < Nsize; ++i) {
    pa += inv_a[i]*vec[i];
    pb += inv_b[i]*vec[i];
    qa += inv_a[i]*vec_b[i];
    qb += inv_b[i]*vec_b[i];
  }
  const PF_VALUE bMa = PF_PATH(InverseBilinear)(inv, vec_b, vec);
  return PF_PATH(ClassicPairRatio)(inv_a[b], vec_b[a], bMa, pa, pb, qa, qb)*pf;
}

static inline PF_VALUE PF_PATH(ClassicProposalComponent)(
    int local, int global, const int *idx, int n, const int *rows,
    PF_VALUE *vec, double *rwork) {
  return PF_PATH(ProposalForRows)(local, global, idx, NULL, n, rows, vec, NULL, rwork);
}

/* The caller has already moved both site and spin labels. A repeated
 * electron only changes one row. Operators supply private scratch, while
 * a parallel sampler borrows one buffer per worker. */
static void PF_PATH(ProposeRows)(int a, int b, const int *idx, const int *spin,
    int start, int end, PF_VALUE *out, PF_VALUE *scratch, int threaded) {
  if (start == end) return;
  const int rows[] = {a, b};
  const int n = b < 0 || a == b ? 1 : 2;
  const int length = n == 2 ? 2*Nsize : 0;
  if (threaded && length) PF_WORK(RequestWorkSpaceThread)(length);
  if (!threaded || NThread == 1 || end - start == 1) {
    if (threaded && length) scratch = PF_WORK(GetWorkSpaceThread)(length);
    for (int q = 0; q < end-start; ++q)
      out[q] = PF_PATH(ProposalForRows)(q, start+q, idx, spin, n, rows, scratch, NULL, NULL);
  } else {
#pragma omp parallel
    {
      PF_VALUE *vec = length ? PF_WORK(GetWorkSpaceThread)(length) : NULL;
#pragma omp for
      for (int q = 0; q < end-start; ++q)
        out[q] = PF_PATH(ProposalForRows)(q, start+q, idx, spin, n, rows, vec, NULL, NULL);
    }
  }
  if (threaded && length) PF_WORK(ReleaseWorkSpaceThread)();
}

/* The legacy serial and parallel entry points differ only in scheduling.
 * With explicit spins the particle index already identifies the full row. */
#define MVMC_ONE_ROW(name, explicit_name, threaded) \
  void PF_PATH(name)(int m, int s, PF_VALUE *out, const int *idx, int lo, int hi) { \
    PF_PATH(ProposeRows)(m+s*Ne, -1, idx, NULL, lo, hi, out, NULL, threaded); \
  } \
  void PF_PATH(explicit_name)(int m, int s, PF_VALUE *out, const int *idx, \
                               const int *spin, int lo, int hi) { \
    (void)s; \
    PF_PATH(ProposeRows)(m, -1, idx, spin, lo, hi, out, NULL, threaded); \
  }

MVMC_ONE_ROW(CalculateNewPfM, CalculateNewPfM_fsz, 0)
MVMC_ONE_ROW(CalculateNewPfM2, CalculateNewPfM2_fsz, 1)
#undef MVMC_ONE_ROW

void PF_TWO(CalculateNewPfMTwo)(int ma, int s, int mb, int t, PF_VALUE *out,
                                 const int *idx, int start, int end, PF_VALUE *vec) {
  PF_PATH(ProposeRows)(ma+s*Ne, mb+t*Ne, idx, NULL, start, end, out, vec, 0);
}

void PF_TWO(CalculateNewPfMTwo2)(int ma, int s, int mb, int t, PF_VALUE *out,
                                  const int *idx, int start, int end) {
  PF_PATH(ProposeRows)(ma+s*Ne, mb+t*Ne, idx, NULL, start, end, out, NULL, 1);
}

void PF_PATH(CalculateNewPfMTwo_fsz)(int a, int s, int b, int t, PF_VALUE *out,
    const int *idx, const int *spin, int start, int end, PF_VALUE *vec) {
  (void)s; (void)t;
  PF_PATH(ProposeRows)(a, b, idx, spin, start, end, out, vec, 0);
}

void PF_PATH(CalculateNewPfMTwo2_fsz)(int a, int s, int b, int t, PF_VALUE *out,
    const int *idx, const int *spin, int start, int end) {
  (void)s; (void)t;
  PF_PATH(ProposeRows)(a, b, idx, spin, start, end, out, NULL, 1);
}

void PF_PATH(calculateNewPfMTwo_child_fsz)(int a, int s, int b, int t, PF_VALUE *out,
    const int *idx, const int *spin, int start, int end, int q,
    PF_VALUE *v, PF_VALUE *w) {
  (void)s; (void)t; (void)end;
  const int rows[] = {a, b};
  out[q] = PF_PATH(ProposalForRows)(q, start+q, idx, spin, 2, rows, v, w, NULL);
}

/* Keep each partial sum in a register across adjacent inverse rows.
 * Only independent output columns may be reordered. */
static inline void PF_PATH(AccumulateRows)(int width, size_t n, int first,
    const int *idx, const int *spin, const PF_VALUE *v,
    const PF_VALUE *inverse, PF_VALUE *product) {
  PF_VALUE entry[4];
  for (int r = 0; r < width; ++r)
    entry[r] = v[mvmc_occupied_orbital(first+r, Nsite, Ne, idx, spin)];
  const PF_VALUE *line = inverse + (size_t)first*n;
#pragma omp simd
  for (size_t i = 0; i < n; ++i) {
    PF_VALUE sum = product[i];
    for (int r = 0; r < width; ++r) sum -= line[r*n+i] * entry[r];
    product[i] = sum;
  }
}

/* The accepted state uses the same skew updates for both scalar types.
 * Only regular endpoints reach these inverse kernels in ordinary VMC. */
static void PF_PATH(UpdateSingleRow)(int row, int site, const int *idx,
    const int *spin, int global, int local, PF_VALUE *product, PF_VALUE *scaled, int prepared) {
  const size_t n = (size_t)Nsize;
  const PF_VALUE *v = PF_PATH(SlaterElm) +
      ((size_t)global*Nsite2 + site)*Nsite2;
  PF_VALUE *inverse = PF_PATH(InvM) + (size_t)local*n*n;
  PF_VALUE *pivot = inverse + (size_t)row*n;

  /* A fixed-spin hop may have an exactly zero same-spin Slater block.
   * Check the destination row itself. A zero times a nonfinite inverse
   * entry must still propagate through the ordinary product. */
  const int same = row < Ne ? 0 : Ne, opposite = Ne - same;
  int paired = !spin && Nsize == 2LL*Ne;
  for (int j = same; paired && j < same + Ne; ++j)
    paired = v[mvmc_occupied_orbital(j, Nsite, Ne, idx, NULL)] == 0.0;
  if (paired) {
    const PF_VALUE *skip = inverse + (size_t)same*n;
    int invalid = 0;
#pragma omp simd reduction(|:invalid)
    for (size_t i = 0; i < (size_t)Ne*n; ++i) invalid |= !finite_complex(skip[i]);
    paired = !invalid;
  }

  if (!prepared) {
    for (size_t i = 0; i < n; ++i) product[i] = 0;
    /* Form the matrix-vector product by rows using skew symmetry. */
    const int end = paired ? opposite + Ne : Nsize;
    int first = paired ? opposite : 0;
    for (; end-first >= 4; first += 4)
      PF_PATH(AccumulateRows)(4, n, first, idx, spin, v, inverse, product);
    for (; first < end; ++first)
      PF_PATH(AccumulateRows)(1, n, first, idx, spin, v, inverse, product);
  }
  const PF_VALUE ratio = -product[row];
  PF_PATH(PfM)[local] *= ratio;
  const PF_VALUE reciprocal = 1.0 / ratio;
  for (size_t i = 0; i < n; ++i) scaled[i] = pivot[i] * reciprocal;

  /* The inverse can retain roundoff from earlier updates. Only disjoint
   * finite vectors reduce the skew correction to one outer product and
   * its negative transpose. Preserve each block's existing entries. */
  for (int k = 0; paired && k < Ne; ++k)
    paired = product[opposite+k] == 0.0 && scaled[same+k] == 0.0 &&
             finite_complex(product[same+k]) && finite_complex(scaled[opposite+k]);
  if (paired) {
    for (int i = same; i < same + Ne; ++i) {
      PF_VALUE *line = inverse + (size_t)i*n;
#pragma omp simd
      for (int j = opposite; j < opposite + Ne; ++j) {
        const PF_VALUE delta = product[i] * scaled[j];
        line[j] += delta;
        inverse[(size_t)j*n+i] -= delta;
      }
    }
  } else {
    for (size_t i = 0; i < n; ++i) {
      PF_VALUE *line = inverse + i*n;
      const PF_VALUE a = product[i], b = scaled[i];
#pragma omp simd
      for (size_t j = 0; j < n; ++j)
        line[j] += a * scaled[j] - product[j] * b;
    }
  }
  for (size_t i = 0; i < n; ++i) inverse[i*n+row] -= scaled[i];
  for (size_t j = 0; j < n; ++j) pivot[j] += scaled[j];
}

void PF_PATH(updateMAll_child)(int ma, int s, const int *idx, int start,
                               int end, int q, PF_VALUE *first, PF_VALUE *second) {
  (void)end;
  const int row = ma + s*Ne;
  PF_PATH(UpdateSingleRow)(row, idx[row] + s*Nsite, idx, NULL,
                            start + q, q, first, second, 0);
}

void PF_PATH(updateMAll_child_fsz)(int row, int s, const int *idx, const int *spin,
                                   int start, int end, int q,
                                   PF_VALUE *first, PF_VALUE *second) {
  (void)end;
  PF_PATH(UpdateSingleRow)(row, idx[row] + s*Nsite, idx, spin,
                            start + q, q, first, second, 0);
}

static void PF_PATH(UpdateTwoRows)(int msa, int s, int msb, int t,
    int rsaOld, int rsbOld, const int *eleIdx, const int *spin, int global, int qpidx,
    PF_VALUE *vecP, PF_VALUE *vecQ, PF_VALUE *vecS, PF_VALUE *vecT) {
  const int rsa = eleIdx[msa] + s*Nsite;
  const int rsb = eleIdx[msb] + t*Nsite;
  const int nsize = Nsize;

  const PF_VALUE *sltE = PF_PATH(SlaterElm) + (size_t)global*Nsite2*Nsite2;
  const PF_VALUE *sltE_a = sltE + (size_t)rsa*Nsite2; /* update elements of msa-th row */
  const PF_VALUE *sltE_b = sltE + (size_t)rsb*Nsite2; /* update elements of msb-th row */
  const PF_VALUE mOld_ab = sltE[(size_t)rsaOld*Nsite2 + rsbOld];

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
    rsi = mvmc_occupied_orbital(msi, Nsite, Ne, eleIdx, spin);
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

void PF_PATH(updateMAllTwo_child_fsz)(int a, int s, int b, int t,
    int ri, int si, int rj, int sj, const int *idx, const int *spin,
    int start, int end, int q, PF_VALUE *p, PF_VALUE *u, PF_VALUE *v, PF_VALUE *w) {
  (void)end;
  PF_PATH(UpdateTwoRows)(a, s, b, t, ri + si*Nsite, rj + sj*Nsite,
                         idx, spin, start + q, q, p, u, v, w);
}

static inline void PF_PATH(CommitComponent)(
    int a, int s, int b, int t, int oldA, int oldB,
    const int *idx, const int *spin, int start, int q, PF_VALUE *v) {
  if (b < 0)
    PF_PATH(UpdateSingleRow)(a, idx[a] + s*Nsite, idx, spin, start + q, q, v, v + Nsize, 0);
  else
    PF_PATH(UpdateTwoRows)(a, s, b, t, oldA, oldB, idx, spin, start + q, q,
                           v, v + Nsize, v + 2*Nsize, v + 3*Nsize);
}

/* Each worker reuses its own two or four vectors for the whole slice.
 * A single worker needs no OpenMP team for independent projections. */
static void PF_PATH(ApplyRowUpdate)(
    int ma, int s, int mb, int t, int oldA, int oldB,
    const int *idx, const int *spin, int start, int end) {
  if (end == start) return;
  const int two = mb >= 0;
  const int length = (two ? 4 : 2) * Nsize;
  PF_WORK(RequestWorkSpaceThread)(length);
  if (NThread == 1 || end - start == 1) {
    PF_VALUE *v = PF_WORK(GetWorkSpaceThread)(length);
    for (int q = 0; q < end-start; ++q)
      PF_PATH(CommitComponent)(ma, s, mb, t, oldA, oldB, idx, spin, start, q, v);
  } else {
#pragma omp parallel
    {
      PF_VALUE *v = PF_WORK(GetWorkSpaceThread)(length);
#pragma omp for
      for (int q = 0; q < end-start; ++q)
        PF_PATH(CommitComponent)(ma, s, mb, t, oldA, oldB, idx, spin, start, q, v);
    }
  }
  PF_WORK(ReleaseWorkSpaceThread)();
}

static void PF_PATH(ApplyClassicUpdate)(int ma, int s, int mb, int t,
    int oldA, int oldB, const int *idx, int start, int end) {
  PF_PATH(ApplyRowUpdate)(ma + s*Ne, s, mb < 0 ? -1 : mb + t*Ne, t,
      oldA + s*Nsite, oldB + t*Nsite, idx, NULL, start, end);
}

#undef PF_VALUE
#undef PF_PATH
#undef PF_TWO
#undef PF_WORK
