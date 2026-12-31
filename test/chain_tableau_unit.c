/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Compare the tableau and the charge fields of a walker with determinants
 * and plain sums, after a rebuild and along a sequence of accepted hops. */
#include <complex.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SFMT.h"

/* The full solver stays out of reach. Every state here is regular. */
static const int LapackLWork = 1;
static int unexpected;
#define ClassicProposalPfaffian(...) (++unexpected, NAN)
#define rebuildProjection(...) (++unexpected, 1)
#include "chain_step.h"

enum { MaxSites = 18, MaxPairs = 9 };
static int failures;
#define CHECK(x, ...) do { if (!(x)) { ++failures; fprintf(stderr, "line %d: ", __LINE__); \
  fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static uint64_t seed = 88172645463325252ull;
static double uniform(void) {
  seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
  return (double)(seed >> 11) * 0x1p-53;
}

/* Determinant of the pair amplitudes between the listed sites. */
static long double determinant(const ChainModel *m, const int *occupied) {
  const int pairs = m->n/2;
  long double a[MaxPairs][MaxPairs], value = 1;
  for (int i = 0; i < pairs; ++i)
    for (int j = 0; j < pairs; ++j) a[i][j] = m->pairing[occupied[i]*m->sites + occupied[pairs+j] - m->sites];
  for (int k = 0; k < pairs; ++k) {
    int best = k;
    for (int i = k+1; i < pairs; ++i) if (fabsl(a[i][k]) > fabsl(a[best][k])) best = i;
    if (a[best][k] == 0) return 0;
    if (best != k) value = -value;
    for (int j = 0; j < pairs; ++j) {
      const long double t = a[k][j];
      a[k][j] = a[best][j];
      a[best][j] = t;
    }
    value *= a[k][k];
    for (int i = k+1; i < pairs; ++i) {
      const long double f = a[i][k]/a[k][k];
      for (int j = k; j < pairs; ++j) a[i][j] -= f*a[k][j];
    }
  }
  return value;
}

/* The Pfaffian of [0 F; -F^T 0]. */
static long double pfaffian(const ChainModel *m, const int *occupied) {
  const int pairs = m->n/2;
  return pairs*(pairs-1)/2 % 2 ? -determinant(m, occupied) : determinant(m, occupied);
}

typedef struct {
  ChainModel model;
  double pairing[MaxSites*MaxSites], charge[MaxSites*MaxSites], doublon[MaxSites];
  int64_t coupling[MaxSites*MaxSites], field[MaxSites];
  double base[MaxSites*MaxSites], vectors[2*ChainDelay*MaxSites], scratch[MaxPairs*(MaxPairs + 1)];
  int occupied[2*MaxPairs], cfg[2*MaxSites], slots[2*MaxSites], order[MaxPairs];
  ChainTableau tableau;
} Walker;

/* The vectors hold a limited number of delayed products. */
static void bindVectors(Walker *w, int limit) {
  const int sites = w->model.sites;
  w->tableau = (ChainTableau){w->base, w->vectors, w->vectors + limit*sites, sites, 0, limit};
}

static void prepare(Walker *w, int sites, int pairs) {
  memset(w, 0, sizeof(*w));
  ChainModel *m = &w->model;
  m->n = 2*pairs; m->sites = sites; m->ngutz = 1; m->nj = 1;
  m->pairing = w->pairing; m->coupling = w->coupling; m->doublon = w->doublon;
  for (int i = 0; i < sites; ++i) {
    w->doublon[i] = -0.7*uniform();
    for (int j = 0; j < sites; ++j) {
      w->pairing[i*sites + j] = uniform() - 0.5 + (i == j);
      if (j < i) w->charge[i*sites + j] = w->charge[j*sites + i] = 0.4*(uniform() - 0.5);
    }
  }
  for (int k = 0; k < sites*sites; ++k) w->coupling[k] = llrint(w->charge[k]/DBL_EPSILON);
  for (int s = 0; s < 2; ++s) {
    int list[MaxSites];
    for (int i = 0; i < sites; ++i) list[i] = i;
    for (int i = 0; i < pairs; ++i) {
      const int j = i + (int)((sites-i)*uniform()), site = list[j];
      list[j] = list[i];
      w->occupied[s*pairs + i] = site + s*sites;
    }
  }
  for (int i = 0; i < 2*sites; ++i) w->cfg[i] = -1;
  for (int i = 0; i < 2*pairs; ++i) w->cfg[w->occupied[i]] = i;
  bindVectors(w, ChainDelay);
}

/* The exponent of the charge factor before and after a hop. */
static double chargeSum(const Walker *w, const int *cfg) {
  const int sites = w->model.sites;
  double sum = 0;
  for (int i = 0; i < sites; ++i) {
    const int q = chainCharge(cfg, sites, i);
    if (cfg[i] >= 0 && cfg[i+sites] >= 0) sum += w->doublon[i];
    for (int j = 0; j < i; ++j) sum += w->charge[i*sites + j]*q*chainCharge(cfg, sites, j);
  }
  return sum;
}

/* Every allowed hop of the current state. Return one with a safe ratio. */
static ChainHop inspect(Walker *w, double *selected) {
  const ChainModel *m = &w->model;
  const long double current = determinant(m, w->occupied);
  const double weight = chargeSum(w, w->cfg);
  ChainHop choice = {0, 0};
  int candidates = 0;
  for (int k = 0; k < m->n; ++k) {
    const int from = w->occupied[k], first = k < m->n/2 ? 0 : m->sites;
    for (int dest = first; dest < first + m->sites; ++dest) {
      const ChainHop hop = {from, dest};
      if (w->cfg[dest] >= 0) continue;
      const ChainLink link = chainLink(m, w->slots, &w->tableau, hop);
      const double ratio = chainRatio(m, w->slots, &w->tableau, hop, link.entry);
      const double exponent = chainExponent(m, w->cfg, from, dest, m->doublon, w->field, link.pair);
      w->occupied[k] = dest;
      w->cfg[from] = -1;
      w->cfg[dest] = k;
      const double exact = (double)(determinant(m, w->occupied)/current), change = chargeSum(w, w->cfg) - weight;
      w->occupied[k] = from;
      w->cfg[from] = k;
      w->cfg[dest] = -1;
      CHECK(fabs(ratio - exact) <= 1e-9*(1 + fabs(exact)), "ratio %d -> %d: %.17g, determinant %.17g",
            from, dest, ratio, exact);
      CHECK(fabs(exponent - change) <= 1e-13*(1 + fabs(weight)), "exponent %d -> %d: %.17g, sum %.17g",
            from, dest, exponent, change);
      if (fabs(exact) > 0.2 && uniform()*++candidates < 1) {
        choice = hop;
        *selected = ratio;
      }
    }
  }
  return choice;
}

static void compareEntries(const ChainTableau *a, const ChainTableau *b) {
  for (int i = 0; i < a->extent; ++i)
    for (int j = 0; j < a->extent; ++j) {
      const double x = chainEntry(a, i, j), y = chainEntry(b, i, j);
      CHECK(!memcmp(&x, &y, sizeof(x)), "time of the addition changes entry %d, %d", i, j);
    }
}

static void walk(int sites, int pairs, int limit) {
  static Walker w, early;
  double pf = 0, same = 0;
  do prepare(&w, sites, pairs); while (fabsl(determinant(&w.model, w.occupied)) < 1e-3L);
  /* Another walker adds its products sooner. */
  early = w;
  bindVectors(&early, limit);
  CHECK(chainRefresh(&w.model, w.occupied, &w.tableau, w.slots, w.order, w.scratch, &pf) &&
        chainRefresh(&w.model, w.occupied, &early.tableau, early.slots, early.order, early.scratch, &same) &&
        pf == same, "%d pairs: rebuild", pairs);
  CHECK(fabsl(pf - pfaffian(&w.model, w.occupied)) <= 1e-10L*fabs(pf), "%d pairs: Pfaffian %.17g", pairs, pf);
  compareEntries(&w.tableau, &early.tableau);
  chainFields(&w.model, w.cfg, w.field);
  for (int step = 0; step < 3*ChainDelay + 5; ++step) {
    double ratio = 0;
    const ChainHop hop = inspect(&w, &ratio);
    if (hop.from == hop.dest) break;
    const ChainPlace place = chainPlace(w.slots, sites, hop.from, hop.dest);
    const ChainShift shift = {w.field, w.coupling + hop.from % sites*sites, w.coupling + hop.dest % sites*sites};
    const ChainShift unused = {NULL, NULL, NULL};
    CHECK(chainExchange(&w.tableau, place.row, place.col, place.sign*ratio, shift) &&
          chainExchange(&early.tableau, place.row, place.col, place.sign*ratio, unused), "exchange");
    compareEntries(&w.tableau, &early.tableau);
    const int label = w.cfg[hop.from], slot = w.slots[hop.from];
    w.slots[hop.from] = w.slots[hop.dest];
    w.slots[hop.dest] = slot;
    w.occupied[label] = hop.dest;
    w.cfg[hop.from] = -1;
    w.cfg[hop.dest] = label;
    chainFields(&w.model, w.cfg, early.field);
    CHECK(!memcmp(w.field, early.field, sites*sizeof(int64_t)), "charge fields drift");
  }
}

int main(void) {
  static const int layouts[][2] = {{2, 1}, {4, 2}, {5, 2}, {7, 3}, {9, 4}, {12, 6}, {16, 8}, {18, 9}, {18, 3}};
  for (size_t k = 0; k < sizeof(layouts)/sizeof(layouts[0]); ++k)
    for (int limit = 1; limit <= 7; limit += 2) walk(layouts[k][0], layouts[k][1], limit);
  /* A singular block has no tableau. */
  static Walker w;
  double pf = 42;
  prepare(&w, 6, 2);
  for (int j = 0; j < 6; ++j) w.pairing[w.occupied[1]*6 + j] = 2*w.pairing[w.occupied[0]*6 + j];
  CHECK(!chainRefresh(&w.model, w.occupied, &w.tableau, w.slots, w.order, w.scratch, &pf) && pf == 42,
        "a singular state must be declined");
  CHECK(!unexpected, "%d calls of the full solver", unexpected);
  if (!failures) puts("PASS");
  return failures != 0;
}
