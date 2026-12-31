/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_OBSERVABLE_H
#define MVMC_CHAIN_OBSERVABLE_H

/* The model supplies spin-preserving hops and products of number
 * operators in absolute, spin-major orbitals. No label is reordered. */
static CHAIN_FN inline int chainDensity(const int *cfg, int first, int second) {
  return cfg[first] >= 0 && cfg[second] >= 0;
}

static CHAIN_FN inline int chainAllowed(const int *cfg, ChainHop hop) {
  return cfg[hop.from] >= 0 && (hop.from == hop.dest || cfg[hop.dest] < 0);
}

static CHAIN_FN inline int chainSublattice(int site, int side) {
  return ((site/side + site%side) & 1) ? -1 : 1;
}

/* Both counts are integers, so any order of the sites is exact. */
static CHAIN_FN inline ChainSquare chainSquareVisit(const ChainModel *m, const int *cfg) {
  ChainSquare value = {0, 0};
  for (int up = CHAIN_LANE; up - CHAIN_LANE < m->sites; up += CHAIN_WIDTH) {
    const int down = up + m->sites, live = up < m->sites;
    const int spin = live ? chainSublattice(up, m->squareSide)*((cfg[up] >= 0) - (cfg[down] >= 0)) : 0;
    value.doubles += CHAIN_COUNT(live && chainDensity(cfg, up, down));
    value.staggered += CHAIN_COUNT(spin > 0) - CHAIN_COUNT(spin < 0);
  }
  return value;
}

/* Condition on an unordered pair of configurations connected by one
 * transfer. For signed amplitude ratio r, b = r^2 / (1 + r^2) is the
 * conditional probability of the other configuration. Unit hopping
 * magnitude makes the square of the kinetic term equal to r^2. */
static CHAIN_FN inline double chainOtherWeight(double term) {
  const double t = fabs(term);
  const double small = t > 1.0 ? 1.0/t : t;
  const double square = small*small;
  return (t > 1.0 ? 1.0 : square) / (1.0 + square);
}

typedef struct { ChainHop hop; double term; } ChainEdge;
static CHAIN_FN inline ChainEdge chainEdge(const ChainModel *m, const double *terms, int k) {
  const ChainEdge edge = {m->hop[k], terms[k]};
  return edge;
}

/* Each component has zero expectation at a fixed state. Sum over a fixed
 * list of reciprocal edges, including all multiplicities. Never divide by
 * the configuration-dependent number of allowed transfers. The last
 * component is the local value of the commutator of the Hamiltonian with
 * the double occupancy: every transfer term times the change of the
 * count. The commutator is antisymmetric and has no expectation in a
 * real state. */
static CHAIN_FN inline void chainControlEdge(const ChainModel *m, const int *cfg,
                                             ChainEdge edge, int moment, double *sums) {
  const int sites = m->sites, from = edge.hop.from, dest = edge.hop.dest;
  if (from == dest || !chainAllowed(cfg, edge.hop)) return;
  const int spin = from < sites ? 1 : -1;
  const int i = from % sites, j = dest % sites;
  const int dm = spin*(chainSublattice(j, m->squareSide) - chainSublattice(i, m->squareSide));
  const int dd = (cfg[dest + spin*sites] >= 0) - (cfg[from + spin*sites] >= 0);
  const double term = edge.term, b = chainOtherWeight(term);
  sums[ChainKineticControl] += term*(2.0*b - 1.0);
  sums[ChainChargeControl] += b*dd;
  sums[ChainCurrentControl] += term*dd;
  /* The squared moment changes by an exact integer. */
  sums[ChainSpinControl] += b*((2*moment + dm)*dm);
}

/* The energy and every control keep one partial sum per group of terms.
 * Use the same ordered groups on both backends. */
static CHAIN_FN inline int chainVisitSums(const ChainModel *m, const int *cfg,
    const double *terms, double *partial, size_t index, int moment, int changed) {
  ChainControl *out = m->controls + index;
  if (!changed) {
    /* The same bin and the same accepted state. */
    if (!CHAIN_LANE) {
      m->energy[index] = m->energy[index-1];
      if (m->useControls) *out = out[-1];
    }
    return 1;
  }
  for (int g = CHAIN_LANE; g < ChainGroups; g += CHAIN_WIDTH) {
    double energy = 0.0, sums[ChainControlCount] = {0};
    CHAIN_ORDERED(double, term, i, g, m->nu, ChainGroups,
                  m->onsite[i] * chainDensity(cfg, i, i + m->sites), energy += term);
    CHAIN_ORDERED(ChainEdge, edge, k, g, m->nt, ChainGroups, chainEdge(m, terms, k), {
      energy -= edge.term;
      if (m->useControls) chainControlEdge(m, cfg, edge, moment, sums);
    });
    partial[g] = energy;
    for (int c = 0; c < ChainControlCount; ++c) partial[(c+1)*ChainGroups+g] = sums[c];
  }
  CHAIN_SYNC();
  int valid = 1;
  for (int c = CHAIN_LANE; c <= (m->useControls ? ChainControlCount : 0); c += CHAIN_WIDTH) {
    double sum = 0.0;
    CHAIN_ORDERED(double, value, g, 0, ChainGroups, 1, partial[c*ChainGroups+g], sum += value);
    if (c) out->values[c-1] = sum/(c-1 == ChainSpinControl ? 4.0*m->sites*m->sites : (double)m->sites);
    else {
      m->energy[index] = sum;
      valid = isfinite(sum);
    }
  }
  return CHAIN_ALL(valid);
}

/* Expert rows (destination site, spin, source site, spin). Only use
 * this index after checking every requested label against its position. */
static CHAIN_FN inline size_t chainGreenIndex(int sites, int from, int dest) {
  const int spin = dest >= sites;
  return (2*(size_t)(dest - spin*sites) + spin)*sites + (from - spin*sites);
}

#ifdef __CUDACC__
/* Each occupied orbital contributes its diagonal. Neighboring lanes share
 * the site that holds a row of the tableau. Omitted entries add exactly
 * zero to this visit. */
static CHAIN_FN inline size_t chainGreenSlot(const ChainModel *m, const int *occupied,
                                             const unsigned short *vacant, size_t t) {
  const int n = m->n, half = n/2, empty = m->sites - half;
  if (t < (size_t)n) return chainGreenIndex(m->sites, occupied[t], occupied[t]);
  t -= n;
  const size_t up = (size_t)empty*half;
  if (t < up) return chainGreenIndex(m->sites, occupied[t % half], vacant[t / half]);
  t -= up;
  return chainGreenIndex(m->sites, occupied[half + t / empty], vacant[empty + t % empty]);
}
#endif

/* Requested operators follow the transfers of the Hamiltonian. */
static CHAIN_FN inline int chainLabel(const ChainModel *m, const int *occupied,
                                      const unsigned short *holes, int transfers, int k) {
  if (k < transfers) return k;
#ifdef __CUDACC__
  if (holes) return m->nt + (int)chainGreenSlot(m, occupied, holes, k - transfers);
#else
  (void)occupied; (void)holes;
#endif
  return m->nt + k - transfers;
}

/* The same matrix element enters kinetic energy and one-body output. */
static CHAIN_FN inline double chainOneBody(const ChainModel *m, const int *cfg,
    const double *field, ChainHop hop, double ratio, double pair) {
  const double exponent = chainExponent(m, cfg, hop.from, hop.dest, field, pair);
  if (!isfinite(exponent) || !isfinite(ratio)) return NAN;
  /* A local-energy rounding difference feeds every later SR step.
   * Keep the same factor on both backends for all training modes. */
  return (m->rows ? orderedChargeExp(exponent) : exp(exponent)) * ratio;
}

/* A ratio close to zero needs direct evaluation, even when the
 * corresponding move would never be accepted by the sampler. */
static CHAIN_FN inline double chainTerm(const ChainModel *m, const int *cfg, const int *slots,
    const ChainTableau *t, const double *field, ChainHop hop, ChainLink link) {
  if (!chainAllowed(cfg, hop)) return 0.0;
  if (hop.from == hop.dest) return 1.0;
  const double ratio = chainRatio(m, slots, t, hop, link.entry);
  return chainRegular(1.0, fabs(ratio)) ? chainOneBody(m, cfg, field, hop, ratio, link.pair) : NAN;
}

static CHAIN_FN inline void chainRecord(const ChainModel *m, int label, double value,
                                        double *terms, double *green) {
  if (label < m->nt) terms[label] = m->hopping[label] * value;
  else green[label - m->nt] += value;
}

/* The state of one walker during an observation. */
typedef struct {
  const int *cfg, *occupied, *slots;
  const ChainTableau *t;
  const double *field;
  double pf, *terms, *green, *work;
  int *order;
  ChainRepair *repair;
} ChainView;

static CHAIN_FN inline int chainRepairTerm(const ChainModel *m, const ChainView *v, int label) {
  const ChainHop hop = m->hop[label];
  const HopTarget move = {v->cfg[hop.from], hop.dest};
  if (!chainRepairValue(m, v->occupied, move, v->work, v->order, v->repair)) return 0;
  if (CHAIN_LANE) return 1;
  const double pair = chainLink(m, v->slots, v->t, hop).pair;
  const double value = chainOneBody(m, v->cfg, v->field, hop, v->repair->pf / v->pf, pair);
  if (isfinite(value)) chainRecord(m, label, value, v->terms, v->green);
  return isfinite(value);
}

/* The block collects the labels that need repair. A host worker evaluates
 * each of them at once. */
static CHAIN_FN inline int chainIrregular(const ChainModel *m, const ChainView *v, int label) {
#ifdef __CUDACC__
  (void)m;
  const int slot = atomicAdd(&v->repair->pending, 1);
  if (slot < (int)(sizeof(v->repair->label)/sizeof(int))) v->repair->label[slot] = label;
  return 1;
#else
  return chainRepairTerm(m, v, label);
#endif
}

/* One block owns a sample. Evaluate every transfer and every requested
 * one-body operator in any order, one writer each. */
static CHAIN_FN inline int chainObserve(const ChainModel *m, const ChainView *v, int changed) {
  const int *cfg = v->cfg, *occupied = v->occupied, *slots = v->slots;
  const ChainTableau *t = v->t;
  if (!isfinite(v->pf) || v->pf == 0.0) return 0;
  int valid = 1;
  const int transfers = changed ? m->nt : 0;
  int entries = m->ng;
  const unsigned short *holes = NULL;
#ifdef __CUDACC__
  __shared__ unsigned short vacant[ChainPackLimit];
  if (m->fullGreen && 2*m->sites <= ChainPackLimit) {
    const int count = chainPack(m, cfg, vacant, ChainHoles);
    if (count != 2*m->sites - m->n) return 0;
    entries = m->n + count*(m->n/2);
    holes = vacant;
  }
  if (!CHAIN_LANE) v->repair->pending = 0;
  CHAIN_SYNC();
#endif
  CHAIN_RELAYED(ChainHop, hop, ChainLink, link, k, CHAIN_LANE, transfers + entries, CHAIN_WIDTH,
                m->hop[chainLabel(m, occupied, holes, transfers, k)], chainLink(m, slots, t, hop), {
    const int label = chainLabel(m, occupied, holes, transfers, k);
    const double value = chainTerm(m, cfg, slots, t, v->field, hop, link);
    if (isfinite(value)) chainRecord(m, label, value, v->terms, v->green);
    else valid &= chainIrregular(m, v, label);
  });
  for (size_t i = CHAIN_LANE; i < (size_t)m->nd; i += CHAIN_WIDTH) {
    const ChainDensity pair = m->density[i];
    v->green[(size_t)m->ng + i] += chainDensity(cfg, pair.first, pair.second);
  }
  CHAIN_SYNC();
#ifdef __CUDACC__
  /* Repair only the affected labels. They have distinct output slots,
   * so arrival order never changes the Hamiltonian summation order. */
  const int pending = v->repair->pending;
  CHAIN_SYNC();
  if (pending > (int)(sizeof(v->repair->label)/sizeof(int))) return 0;
  for (int k = 0; k < pending; ++k)
    if (!CHAIN_ALL(chainRepairTerm(m, v, v->repair->label[k]))) return 0;
#endif
  return CHAIN_ALL(valid);
}

#endif
