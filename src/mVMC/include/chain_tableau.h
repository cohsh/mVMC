/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_TABLEAU_H
#define MVMC_CHAIN_TABLEAU_H

#include <stdint.h>
#include "chain_batch.h"
#include "cuda_hops.h"
#include "pair_arithmetic.h"

/* The amplitudes of opposite-spin pairs define a linear map y = phi x from
 * the down sites to the up sites. Exchange one y with one x for every pair
 * of electrons. The map then gives the values on the empty up sites and the
 * occupied down sites in terms of the occupied up sites and the empty down
 * sites. With F the block of phi on the occupied sites its entries are
 *
 *                    occupied up      empty down
 *   empty up         phi F^-1         phi - phi F^-1 phi
 *   occupied down    F^-1             -F^-1 phi
 *
 * Every amplitude ratio of a single hop is one entry, with the opposite sign
 * for a down electron. A hop exchanges the site of a row with the site of a
 * column, exactly as the insertion of a pair does. An empty up site and an
 * occupied down site hold a row, every other orbital holds a column.
 *
 * The exchange with pivot v = T_pq replaces T by
 *   T_ij - (T_iq + d_ip) (T_pj - d_qj) / v.
 * Keep up to ChainDelay of these products and add them together. Every
 * reader includes the products that are still pending, in their order, so
 * the result depends neither on the number of lanes nor on the time of
 * the addition. */
typedef struct {
  double *base, *left, *right;
  int extent, pending;
} ChainTableau;

typedef struct { double value; int index; } ChainPeak;

/* The largest value over all lanes, known to each of them. Equal values
 * keep the smallest index. */
static CHAIN_FN inline ChainPeak chainPeak(double value, int index) {
#ifdef __CUDACC__
  __shared__ ChainPeak warps[32];
  for (int d = warpSize/2; d; d /= 2) {
    const double v = __shfl_down_sync(0xffffffffu, value, d);
    const int k = __shfl_down_sync(0xffffffffu, index, d);
    if (v > value || (v == value && k < index)) {
      value = v;
      index = k;
    }
  }
  if (CHAIN_LANE % warpSize == 0) {
    warps[CHAIN_LANE / warpSize].value = value;
    warps[CHAIN_LANE / warpSize].index = index;
  }
  CHAIN_SYNC();
  value = warps[0].value;
  index = warps[0].index;
  for (int w = 1; w < CHAIN_WIDTH / warpSize; ++w)
    if (warps[w].value > value || (warps[w].value == value && warps[w].index < index)) {
      value = warps[w].value;
      index = warps[w].index;
    }
  CHAIN_SYNC();
#endif
  const ChainPeak peak = {value, index};
  return peak;
}

/* Add the pending products to an entry that has been read already. */
static CHAIN_FN inline double chainOwed(const ChainTableau *t, int row, int col, double value) {
  const size_t n = t->extent;
  CHAIN_ORDERED(double, term, l, 0, t->pending, 1, t->left[l*n+row] * t->right[l*n+col], value += term);
  return value;
}

static CHAIN_FN inline double chainEntry(const ChainTableau *t, int row, int col) {
  return chainOwed(t, row, col, t->base[(size_t)row*t->extent + col]);
}

/* Add up to ChainDelay products of a column vector and a row vector to an
 * n by n array. The caller synchronizes before and after. */
static CHAIN_FN inline void chainApply(double *base, const double *left, const double *right,
                                       size_t n, int count) {
#ifdef __CUDACC__
  /* Neighboring lanes hold neighboring columns. A lane keeps the factors
   * of its column and a group of rows in registers. */
  const int rows = n, span = rows < CHAIN_WIDTH ? rows : CHAIN_WIDTH;
  const int team = CHAIN_LANE / span, teams = CHAIN_WIDTH / span;
  if (team >= teams) return;
  for (int j = CHAIN_LANE % span; j < rows; j += span) {
    CudaGroup<double, ChainDelay> factors;
    factors.each(0, 0, count, 1, [&](int l, double &factor) { factor = right[l*n + j]; });
    for (int first = team; first < rows; first += CudaBurst*teams) {
      CudaGroup<double, CudaBurst> values;
      values.each(first, first, rows, teams, [&](int i, double &value) { value = base[i*n + j]; });
      factors.drain(0, count, 1, [&](int l, double factor) {
        values.each(first, first, rows, teams, [&](int i, double &value) { value += left[l*n + i] * factor; });
      });
      values.drain(first, rows, teams, [&](int i, double value) { base[i*n + j] = value; });
    }
  }
#else
  for (size_t i = 0; i < n; ++i) {
    double *line = base + i*n;
    for (int l = 0; l < count; ++l) {
      const double a = left[l*n + i], *b = right + l*n;
#pragma omp simd
      for (size_t j = 0; j < n; ++j) line[j] += a * b[j];
    }
  }
#endif
}

static CHAIN_FN inline void chainSettle(ChainTableau *t) {
  CHAIN_SYNC();
  chainApply(t->base, t->left, t->right, t->extent, t->pending);
  t->pending = 0;
  CHAIN_SYNC();
}

/* Write the current values of a column and of a row to the next pair of
 * vectors. A negative index skips that part. */
static CHAIN_FN inline void chainFactors(const ChainTableau *t, int row, int col) {
  const size_t n = t->extent;
  double *down = t->left + t->pending*n, *across = t->right + t->pending*n;
#ifdef __CUDACC__
  for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
    CudaPair value = {0.0, 0.0};
    if (col >= 0) value.first = t->base[i*n + col];
    if (row >= 0) value.second = t->base[(size_t)row*n + i];
    CHAIN_ORDERED(CudaPair, term, l, 0, t->pending, 1,
                  (CudaPair{col < 0 ? 0.0 : t->left[l*n+i] * t->right[l*n+col],
                            row < 0 ? 0.0 : t->left[l*n+row] * t->right[l*n+i]}),
                  { if (col >= 0) value.first += term.first; if (row >= 0) value.second += term.second; });
    if (col >= 0) down[i] = value.first;
    if (row >= 0) across[i] = value.second;
  }
#else
  if (col >= 0) {
    for (size_t i = 0; i < n; ++i) down[i] = t->base[i*n + col];
    for (int l = 0; l < t->pending; ++l) {
      const double *a = t->left + l*n, b = t->right[l*n + col];
#pragma omp simd
      for (size_t i = 0; i < n; ++i) down[i] += a[i] * b;
    }
  }
  if (row >= 0) {
    memcpy(across, t->base + (size_t)row*n, n*sizeof(double));
    for (int l = 0; l < t->pending; ++l) {
      const double a = t->left[l*n + row], *b = t->right + l*n;
#pragma omp simd
      for (size_t i = 0; i < n; ++i) across[i] += a * b[i];
    }
  }
#endif
}

/* Exchange the sites of a row and a column whose current values are in the
 * next pair of vectors. The tableau keeps its old value on failure. */
static CHAIN_FN inline int chainExchange(ChainTableau *t, int row, int col) {
  const int n = t->extent;
  double *down = t->left + (size_t)t->pending*n, *across = t->right + (size_t)t->pending*n;
  CHAIN_SYNC();
  const double pivot = down[row];
  int valid = isfinite(pivot) && fabs(pivot) >= DBL_MIN;
  CHAIN_SYNC();
  if (CHAIN_LANE == row % CHAIN_WIDTH) down[row] += 1.0;
  if (CHAIN_LANE == col % CHAIN_WIDTH) across[col] -= 1.0;
  for (int i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
    across[i] = -across[i] / pivot;
    valid &= isfinite(down[i]) && isfinite(across[i]);
  }
  if (!CHAIN_ALL(valid)) return 0;
  if (++t->pending == ChainDelay) chainSettle(t);
  return 1;
}

/* Exchange the down site of every pair with an occupied up site. Search
 * the remaining electrons for the largest pivot and keep the order of the
 * interchanges, so that the signed product of the pivots is the Pfaffian of
 * the electrons in their original order. Null tables number the rows and
 * columns by electron. Only lane zero returns the value. */
static CHAIN_FN inline int chainEliminate(ChainTableau *t, int pairs, const int *up, const int *down,
                                          int offset, int *order, const double *scale, double *pf) {
  double value = pairPfSign_real(pairs);
  long long power = 0;
  for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) order[a] = a;
  CHAIN_SYNC();
  for (int k = 0; k < pairs; ++k) {
    const int col = down ? down[k] - offset : k;
    const double *column = t->left + (size_t)t->pending*t->extent;
    chainFactors(t, -1, col);
    CHAIN_SYNC();
    double peak = -1.0;
    int place = pairs;
    for (int r = k + CHAIN_LANE; r < pairs; r += CHAIN_WIDTH) {
      const double size = fabs(column[up ? up[order[r]] : order[r]]);
      if (size > peak) {
        peak = size;
        place = r;
      }
    }
    const ChainPeak best = chainPeak(peak, place);
    if (!(best.value > 0.0) || best.index >= pairs) return 0;
    if (scale && !(best.value > (pairs*DBL_EPSILON) * scale[k])) return 0;
    const int a = order[best.index], row = up ? up[a] : a;
    CHAIN_SYNC();
    if (CHAIN_LANE == 0) {
      order[best.index] = order[k];
      order[k] = a;
      value = pairPfStep_real(value, column[row], best.index != k, &power);
    }
    chainFactors(t, row, -1);
    if (!chainExchange(t, row, col)) return 0;
  }
  if (CHAIN_LANE == 0) *pf = pairPfScale_real(value, power);
  CHAIN_SYNC();
  return 1;
}

/* Check the one-norm of F X - I and the condition of F, where X is the
 * inverse held by a settled tableau. The idle vectors stage both factors. */
static CHAIN_FN inline int chainResolved(const ChainModel *m, const int *occupied, const int *slots,
                                         const ChainTableau *t, double *scratch, double pf) {
  const int pairs = m->n/2, sites = m->sites;
  double *error = scratch, *sums = scratch + (size_t)pairs*pairs;
  for (int k = CHAIN_LANE; k < pairs*pairs; k += CHAIN_WIDTH) error[k] = k % (pairs+1) ? 0.0 : -1.0;
  for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) sums[a] = 0.0;
  double norm = 0.0, inverse = 0.0, residual = 0.0;
  for (int first = 0; first < pairs; first += ChainDelay) {
    const int count = pairs - first < ChainDelay ? pairs - first : ChainDelay;
    CHAIN_SYNC();
    for (int k = CHAIN_LANE; k < count*pairs; k += CHAIN_WIDTH) {
      const int up = occupied[k % pairs], down = occupied[pairs + first + k/pairs] - sites;
      t->left[k] = t->base[(size_t)slots[sites+down]*sites + slots[up]];
      t->right[k] = m->pairing[(size_t)up*sites + down];
    }
    CHAIN_SYNC();
    for (int l = CHAIN_LANE; l < count; l += CHAIN_WIDTH)
      norm = fmax(norm, pairColumnSum(t->right + (size_t)l*pairs, pairs));
    for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) {
      double sum = sums[a];
      for (int l = 0; l < count; ++l) sum += fabs(t->left[(size_t)l*pairs + a]);
      sums[a] = isfinite(sum) ? sum : INFINITY;
    }
    chainApply(error, t->left, t->right, pairs, count);
  }
  CHAIN_SYNC();
  for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) {
    residual = fmax(residual, pairColumnSum(error + (size_t)a*pairs, pairs));
    inverse = fmax(inverse, sums[a]);
  }
  residual = chainPeak(residual, 0).value;
  norm = chainPeak(norm, 0).value;
  inverse = chainPeak(inverse, 0).value;
  return CHAIN_ALL(residual <= sqrt(DBL_EPSILON) &&
                   (CHAIN_LANE || pairInverseResolved(pf, norm * inverse)));
}

/* Solve one configuration from the pair amplitudes. Failure requests the
 * full host treatment, never a zero weight. */
static CHAIN_FN inline int chainRefresh(const ChainModel *m, const int *occupied, ChainTableau *t,
                                        int *slots, int *order, double *scratch, double *pf) {
  const int pairs = m->n/2, sites = m->sites;
  t->pending = 0;
  double *base = t->base;
#ifdef __CUDACC__
  const double *source = m->pairing;
  cudaBlock(sites, 0, sites, [&](int j, int i) { return source[(size_t)i*sites + j]; },
            [&](int j, int i, double value) { base[(size_t)i*sites + j] = value; });
#else
  memcpy(base, m->pairing, (size_t)sites*sites*sizeof(double));
#endif
  CHAIN_SYNC();
  double value = 0.0;
  if (!chainEliminate(t, pairs, occupied, occupied + pairs, sites, order, NULL, &value)) return 0;
  chainSettle(t);
  for (int i = CHAIN_LANE; i < 2*sites; i += CHAIN_WIDTH) slots[i] = i % sites;
  CHAIN_SYNC();
  /* Each pair of a pivot now holds the slots of the other one. */
  for (int k = CHAIN_LANE; k < pairs; k += CHAIN_WIDTH) {
    const int up = occupied[order[k]], down = occupied[pairs+k];
    slots[up] = down - sites;
    slots[down] = up;
  }
  CHAIN_SYNC();
  if (!chainResolved(m, occupied, slots, t, scratch, value)) return 0;
  if (CHAIN_LANE == 0) *pf = value;
  CHAIN_SYNC();
  return 1;
}

/* Evaluate the signed Pfaffian after a hop without using the tableau. A
 * nonzero pivot left by cancellation need not resolve a rank. Refer
 * pivots within roundoff of the input column scale to the full host
 * factorization. A uniformly small column is admissible. */
static CHAIN_FN inline int chainDirectValue(const ChainModel *m, const int *occupied, HopTarget move,
                                            double *scratch, int *order, double *pf) {
  const int pairs = m->n/2, sites = m->sites;
  const size_t square = (size_t)pairs*pairs, vectors = (size_t)ChainDelay*pairs;
  ChainTableau t = {scratch, scratch + square, scratch + square + vectors, pairs, 0};
  double *scale = t.right + vectors, value = 0.0;
  CHAIN_SYNC();
  for (int k = CHAIN_LANE; k < pairs*pairs; k += CHAIN_WIDTH) {
    const int a = k / pairs, b = k % pairs;
    const int up = a == move.row ? move.dest : occupied[a];
    const int down = pairs + b == move.row ? move.dest : occupied[pairs+b];
    t.base[k] = m->pairing[(size_t)up*sites + down - sites];
  }
  CHAIN_SYNC();
  for (int b = CHAIN_LANE; b < pairs; b += CHAIN_WIDTH) {
    double sum = 0.0;
    CHAIN_ORDERED(double, term, a, 0, pairs, 1, fabs(t.base[(size_t)a*pairs + b]), sum += term);
    scale[b] = sum;
  }
  CHAIN_SYNC();
  if (!chainEliminate(&t, pairs, NULL, NULL, 0, order, scale, &value)) return 0;
  if (CHAIN_LANE == 0) *pf = value;
  CHAIN_SYNC();
  return isfinite(*pf) && fabs(*pf) >= DBL_MIN;
}

/* Position of the entry that gives the ratio of one hop. */
typedef struct { int row, col; double sign; } ChainPlace;
static CHAIN_FN inline ChainPlace chainPlace(const int *slots, int sites, int from, int dest) {
  const int up = dest < sites;
  const ChainPlace place = {slots[up ? dest : from], slots[up ? from : dest], up ? 1.0 : -1.0};
  return place;
}
#endif
