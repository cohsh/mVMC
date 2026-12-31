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

typedef struct { double first, second; } ChainPair;

/* Factors of one entry of product l. */
static CHAIN_FN inline ChainPair chainFactors(const ChainTableau *t, int l, int row, int col) {
  const ChainPair factors = {t->left[(size_t)l*t->extent + row], t->right[(size_t)l*t->extent + col]};
  return factors;
}

/* Add the pending products to an entry that has been read already. */
static CHAIN_FN inline double chainOwed(const ChainTableau *t, int row, int col, double value) {
  CHAIN_ORDERED(ChainPair, term, l, 0, t->pending, 1, chainFactors(t, l, row, col),
                value = chainFused(term.first, term.second, value));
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
  cudaOuter(base, left, right, n, count, [](double a, double b, double sum) { return chainFused(a, b, sum); });
#else
  for (size_t i = 0; i < n; ++i) {
    double *line = base + i*n;
    for (int l = 0; l < count; ++l) {
      const double a = left[l*n + i], *b = right + l*n;
#pragma omp simd
      for (size_t j = 0; j < n; ++j) line[j] = chainFused(a, b[j], line[j]);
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

/* Position of the entry that gives the ratio of one hop. */
typedef struct { int row, col; double sign; } ChainPlace;
static CHAIN_FN inline ChainPlace chainPlace(const int *slots, int sites, int from, int dest) {
  const int up = dest < sites;
  const ChainPlace place = {slots[up ? dest : from], slots[up ? from : dest], up ? 1.0 : -1.0};
  return place;
}

/* A hop subtracts the couplings of the site that it leaves from the charge
 * fields and adds those of its destination. A null field stays unused. */
typedef struct { double *field; const double *removed, *added; } ChainShift;

/* Finish the row vector of product k. It holds the values of its row before
 * all pending products. The products up to k follow in their order. */
static CHAIN_FN inline void chainRowVector(const ChainTableau *t, int k, int row, int col, double pivot) {
  const size_t n = t->extent;
  double *across = t->right + k*n;
#ifdef __CUDACC__
  for (int j = CHAIN_LANE; j < (int)n; j += CHAIN_WIDTH) {
    double value = across[j];
    CHAIN_ORDERED(ChainPair, term, l, 0, k, 1, chainFactors(t, l, row, j),
                  value = chainFused(term.first, term.second, value));
    across[j] = -(j == col ? value - 1.0 : value) / pivot;
  }
#else
  for (int l = 0; l < k; ++l) {
    const double a = t->left[l*n + row], *b = t->right + l*n;
#pragma omp simd
    for (size_t j = 0; j < n; ++j) across[j] = chainFused(a, b[j], across[j]);
  }
  across[col] -= 1.0;
#pragma omp simd
  for (size_t j = 0; j < n; ++j) across[j] = -across[j] / pivot;
#endif
}

/* Exchange the sites of a row and a column. The caller knows the current
 * value of their entry. The tableau keeps its old value on failure. A block
 * reads the couplings for its fields together with the tableau. */
static CHAIN_FN inline int chainExchange(ChainTableau *t, int row, int col, double pivot, ChainShift shift) {
  const size_t n = t->extent, k = t->pending;
  double *down = t->left + k*n, *across = t->right + k*n;
  if (!isfinite(pivot) || fabs(pivot) < DBL_MIN) return 0;
#ifdef __CUDACC__
  for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
    const ChainPair entry = {t->base[i*n + col], t->base[row*n + i]};
    ChainPair change = {0.0, 0.0};
    if (shift.field) {
      change.first = shift.removed[i];
      change.second = shift.added[i];
    }
    down[i] = chainOwed(t, i, col, entry.first);
    across[i] = entry.second;
    if (shift.field) shift.field[i] = shift.field[i] - change.first + change.second;
  }
#else
  for (size_t i = 0; shift.field && i < n; ++i) shift.field[i] = shift.field[i] - shift.removed[i] + shift.added[i];
  for (size_t i = 0; i < n; ++i) down[i] = t->base[i*n + col];
  for (size_t l = 0; l < k; ++l) {
    const double *a = t->left + l*n, b = t->right[l*n + col];
#pragma omp simd
    for (size_t i = 0; i < n; ++i) down[i] = chainFused(a[i], b, down[i]);
  }
  memcpy(across, t->base + row*n, n*sizeof(double));
#endif
  chainRowVector(t, k, row, col, pivot);
  int valid = 1;
  for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
    if (i == (size_t)row) down[i] += 1.0;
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
 * columns by electron. Only lane zero returns the value.
 *
 * The next ChainDelay columns stay in the column vectors until each has its
 * turn, and every exchange reaches those that still wait. The rows follow
 * together, since each lane can finish its own columns without the others. */
static CHAIN_FN inline int chainEliminate(ChainTableau *t, int pairs, const int *up, const int *down,
                                          int offset, int *order, const double *scale, double *pf) {
  CHAIN_SHARED double pivots[ChainDelay], ratios[ChainDelay];
  CHAIN_SHARED int rows[ChainDelay];
  const size_t n = t->extent;
  double *left = t->left, *right = t->right;
  double value = pairPfSign_real(pairs);
  long long power = 0;
  for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) order[a] = a;
  for (int first = 0; first < pairs; first += ChainDelay) {
    const int count = pairs - first < ChainDelay ? pairs - first : ChainDelay;
    const int *site = down ? down + first : NULL;
#define CHAIN_COLUMN(k) (site ? site[k] - offset : first + (k))
    CHAIN_SYNC();
    for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH)
      CHAIN_ORDERED(double, entry, k, 0, count, 1, t->base[i*n + CHAIN_COLUMN(k)], left[k*n + i] = entry);
    for (int k = 0; k < count; ++k) {
      double *column = left + k*n, peak = -1.0;
      int place = pairs;
      CHAIN_SYNC();
      for (int r = first + k + CHAIN_LANE; r < pairs; r += CHAIN_WIDTH) {
        const double size = fabs(column[up ? up[order[r]] : order[r]]);
        if (size > peak) {
          peak = size;
          place = r;
        }
      }
      const ChainPeak best = chainPeak(peak, place);
      if (!(best.value > 0.0) || best.index >= pairs) return 0;
      if (scale && !(best.value > (pairs*DBL_EPSILON) * scale[first+k])) return 0;
      const int a = order[best.index], row = up ? up[a] : a;
      const double pivot = column[row];
      if (!isfinite(pivot) || fabs(pivot) < DBL_MIN) return 0;
      for (int j = k + 1 + CHAIN_LANE; j < count; j += CHAIN_WIDTH) ratios[j] = -left[j*n + row] / pivot;
      CHAIN_SYNC();
      if (CHAIN_LANE == 0) {
        order[best.index] = order[first+k];
        order[first+k] = a;
        rows[k] = row;
        pivots[k] = pivot;
        value = pairPfStep_real(value, pivot, best.index != first+k, &power);
      }
      if (CHAIN_LANE == row % CHAIN_WIDTH) column[row] += 1.0;
#ifdef __CUDACC__
      for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) {
        const double factor = column[i];
        CHAIN_ORDERED(ChainPair, term, j, k+1, count, 1, (ChainPair{left[j*n + i], ratios[j]}),
                      left[j*n + i] = chainFused(factor, term.second, term.first));
      }
#else
      for (int j = k+1; j < count; ++j) {
        double *other = left + j*n;
#pragma omp simd
        for (size_t i = 0; i < n; ++i) other[i] = chainFused(column[i], ratios[j], other[i]);
      }
#endif
    }
    CHAIN_SYNC();
    for (size_t j = CHAIN_LANE; j < n; j += CHAIN_WIDTH)
      CHAIN_ORDERED(double, entry, k, 0, count, 1, t->base[rows[k]*n + j], right[k*n + j] = entry);
    int valid = 1;
    for (int k = 0; k < count; ++k) {
      chainRowVector(t, k, rows[k], CHAIN_COLUMN(k), pivots[k]);
      for (size_t i = CHAIN_LANE; i < n; i += CHAIN_WIDTH) valid &= isfinite(left[k*n + i]) && isfinite(right[k*n + i]);
    }
    if (!CHAIN_ALL(valid)) return 0;
    t->pending = count;
    chainSettle(t);
#undef CHAIN_COLUMN
  }
  if (CHAIN_LANE == 0) *pf = pairPfScale_real(value, power);
  CHAIN_SYNC();
  return 1;
}

/* One entry of the inverse and of F for an up and a down electron. */
static CHAIN_FN inline ChainPair chainResidualTerm(const ChainModel *m, const int *occupied, const int *slots,
                                                   const ChainTableau *t, int a, int b) {
  const size_t sites = m->sites;
  const int up = occupied[a], down = occupied[m->n/2 + b];
  const ChainPair term = {t->base[slots[down]*sites + slots[up]], m->pairing[up*sites + down - m->sites]};
  return term;
}

/* Check the one-norm of F X - I and the condition of F, where X is the
 * inverse held by a settled tableau. The idle vectors stage both factors. */
static CHAIN_FN inline int chainResolved(const ChainModel *m, const int *occupied, const int *slots,
                                         const ChainTableau *t, double *scratch, double pf) {
  const int pairs = m->n/2;
  double *error = scratch, *sums = scratch + (size_t)pairs*pairs;
  for (int k = CHAIN_LANE; k < pairs*pairs; k += CHAIN_WIDTH) error[k] = k % (pairs+1) ? 0.0 : -1.0;
  for (int a = CHAIN_LANE; a < pairs; a += CHAIN_WIDTH) sums[a] = 0.0;
  double norm = 0.0, inverse = 0.0, residual = 0.0;
  for (int first = 0; first < pairs; first += ChainDelay) {
    const int count = pairs - first < ChainDelay ? pairs - first : ChainDelay;
    CHAIN_SYNC();
    CHAIN_ORDERED(ChainPair, term, k, CHAIN_LANE, count*pairs, CHAIN_WIDTH,
                  chainResidualTerm(m, occupied, slots, t, k % pairs, first + k/pairs), {
      t->left[k] = term.first;
      t->right[k] = term.second;
    });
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
#endif
