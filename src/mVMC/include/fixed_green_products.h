/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_FIXED_GREEN_PRODUCTS_H
#define MVMC_FIXED_GREEN_PRODUCTS_H

#include "blas_externs.h"
#include "finite_complex.h"
#include "mvmc_options.h"

/* A table lives for one configuration. Columns label unoccupied orbitals.
 * In column-major notation V contains the destination Slater vectors on
 * the ORIGINAL occupied list. Save P = X V, T = X^t V and B = V^t P.
 * Computing T explicitly avoids assuming bitwise antisymmetry of X.
 * The existing matrix and proposal code supplies X, the Pfaffian and
 * the fallback for a singular or poorly conditioned component. */
typedef struct {
  int holes, chargeOnly;
  int *column;
  double *table;
  size_t stride;
} FixedGreenProducts;

static FixedGreenProducts prepareFixedGreenProducts(int real, const int *idx, const int *num) {
  FixedGreenProducts result = {0};
  const int n = Nsize, m = Nsite2 - n;
  if (!real || n <= 0 || m < 2 || m > 2LL*n || NQPFull <= 0 ||
      NCisAjsCktAltDC < 4LL*n || !mvmcOptionEnabled("MVMC_GREEN_PRODUCTS")) return result;

  /* Each component needs two n by m panels and one m by m panel.
   * SetMemory already checked the larger NQPFull * Nsite2^2 array. */
  const size_t panel = (size_t)n*m;
  const size_t stride = 2*panel + (size_t)m*m;
  const size_t scratch = (size_t)n*(n > m ? n : m);
  int *column = malloc((size_t)Nsite2*sizeof(*column));
  double *table = malloc(stride*NQPFull*sizeof(*table));
  double *v = malloc(scratch*sizeof(*v));
  if (!column || !table || !v) goto unavailable;
  int holes = 0;
  for (int site = 0; site < Nsite2; ++site)
    column[site] = num[site] ? -1 : holes++;
  if (holes != m) goto unavailable;

  for (int q = 0; q < NQPFull; ++q) {
    double *p = table + q*stride;
    const double *inverse = InvM_real + (size_t)q*n*n;
    if (!PfM_real[q] || !buildComponent(idx, NULL, q, v, NULL) ||
        !usableRealInverse(n, PfM_real[q], squareOneNorm(v, n), inverse, NULL)) {
      p[0] = NAN;
      continue;
    }
    for (int site = 0; site < Nsite2; ++site) {
      if (column[site] < 0) continue;
      const double *row = SlaterElm_real + ((size_t)q*Nsite2+site)*Nsite2;
      double *target = v + (size_t)column[site]*n;
      for (int i = 0; i < n; ++i)
        target[i] = row[mvmc_occupied_orbital(i, Nsite, Ne, idx, NULL)];
    }
    const double one = 1.0, zero = 0.0;
    /* The inverse is stored by rows. */
    M_DGEMM("T", "N", &n, &m, &n, &one, inverse, &n, v, &n, &zero, p, &n);
    M_DGEMM("N", "N", &n, &m, &n, &one, inverse, &n, v, &n, &zero, p+panel, &n);
    M_DGEMM("T", "N", &m, &m, &n, &one, v, &n, p, &n, &zero, p+2*panel, &m);
  }
  free(v);
  result.holes = m;
  result.chargeOnly = NProj == NGutzwillerIdx + NJastrowIdx && finiteRealArray(Proj, NProj);
  result.column = column;
  result.table = table;
  result.stride = stride;
  return result;

unavailable:
  free(v);
  free(table);
  free(column);
  return result;
}

static inline int fixedGreenPair(const FixedGreenProducts *products, int q,
                                const int *order, const int *to, const int *from,
                                double *out) {
  const int n = Nsize, m = products->holes;
  const int a = order[0], b = order[1];
  const int x = products->column[to[1]], y = products->column[to[0]];
  const double *p = products->table + q*products->stride;
  if (x < 0 || y < 0 || !isfinite(p[0])) return 0;
  const double *px = p + (size_t)x*n, *py = p + (size_t)y*n;
  const double *ty = py + (size_t)n*m;
  const double *f = SlaterElm_real + (size_t)q*Nsite2*Nsite2;
  const double *u = f + (size_t)to[1]*Nsite2, *v = f + (size_t)to[0]*Nsite2;
  const double *xa = InvM_real + ((size_t)q*n+a)*n;
  const double *xb = InvM_real + ((size_t)q*n+b)*n;

  /* The direct proposal reads the final occupied list. Each destination
   * vector therefore changes at a and b only. For u' = u + du and
   * v' = v + dv, v'^t X u' = B_yx + (T_y)^t du + dv^t X u'. */
  const double ua = u[to[1]] - u[from[1]], ub = u[to[0]] - u[from[0]];
  const double va = v[to[1]] - v[from[1]], vb = v[to[0]] - v[from[0]];
  double updated[2][2];
  const double *panels[2] = {px, py}, *rows[2] = {xa, xb};
  const double delta[2][2] = {{ua, ub}, {va, vb}};
  for (int k = 0; k < 2; ++k)
    for (int i = 0; i < 2; ++i)
      updated[k][i] = panels[k][order[i]] + rows[i][a]*delta[k][0] + rows[i][b]*delta[k][1];
  const double pa = updated[0][0], pb = updated[0][1];
  const double qa = updated[1][0], qb = updated[1][1];
  const double bilinear = p[(size_t)m*(2*(size_t)n+x)+y] +
                          ty[a]*ua + ty[b]*ub + va*pa + vb*pb;
  const double ratio = ClassicPairRatio_real(xa[b], v[to[1]], bilinear, pa, pb, qa, qb);
  const double scale = fabs(xa[b])*(fabs(v[to[1]]) + fabs(bilinear)) +
                       fabs(pa*qb) + fabs(pb*qa);
  if (!isfinite(ratio) || !(fabs(ratio) > sqrt(DBL_EPSILON)*scale)) return 0;
  *out = ratio * PfM_real[q];
  return 1;
}
#endif
