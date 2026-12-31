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

/* Each component has zero expectation at a fixed state. Sum over a fixed
 * list of reciprocal edges, including all multiplicities. Never divide by
 * the configuration-dependent number of allowed transfers. The last
 * component is the local value of the commutator of the Hamiltonian with
 * the double occupancy: every transfer term times the change of the
 * count. The commutator is antisymmetric and has no expectation in a
 * real state. */
static CHAIN_FN inline void chainControlEdge(const ChainModel *m, const int *cfg, ChainHop hop,
                                             double term, int moment, double *sums) {
  const int sites = m->sites, from = hop.from, dest = hop.dest;
  if (from == dest || !chainAllowed(cfg, hop)) return;
  const int spin = from < sites ? 1 : -1;
  const int i = from % sites, j = dest % sites;
  const int dm = spin*(chainSublattice(j, m->squareSide) - chainSublattice(i, m->squareSide));
  const int dd = (cfg[dest + spin*sites] >= 0) - (cfg[from + spin*sites] >= 0);
  const double b = chainOtherWeight(term);
  sums[ChainKineticControl] += term*(2.0*b - 1.0);
  sums[ChainChargeControl] += b*dd;
  sums[ChainCurrentControl] += term*dd;
  /* The squared moment changes by an exact integer. */
  sums[ChainSpinControl] += b*((2*moment + dm)*dm);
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

/* Position of a requested one-body operator among all of them. */
static CHAIN_FN inline int chainOutputSlot(const ChainModel *m, const int *occupied,
                                           const unsigned short *holes, int k) {
#ifdef __CUDACC__
  if (holes) return (int)chainGreenSlot(m, occupied, holes, k);
#else
  (void)m; (void)occupied; (void)holes;
#endif
  return k;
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

/* The state of one walker during an observation. */
typedef struct {
  const int *cfg, *occupied, *slots;
  const ChainTableau *t;
  const double *field;
  double pf, *terms, *green, *work;
  int *order;
  ChainRepair *repair;
  int moment;
} ChainView;

/* Transfers of the Hamiltonian precede the requested operators. */
static CHAIN_FN inline int chainRepairTerm(const ChainModel *m, const ChainView *v, int label) {
  const ChainHop hop = m->hop[label];
  const HopTarget move = {v->cfg[hop.from], hop.dest};
  if (!chainRepairValue(m, v->occupied, move, v->work, v->order, v->repair)) return 0;
  if (CHAIN_LANE) return 1;
  const double pair = chainLink(m, v->slots, v->t, hop).pair;
  const double value = chainOneBody(m, v->cfg, v->field, hop, v->repair->pf / v->pf, pair);
  if (!isfinite(value)) return 0;
  if (label < m->nt) v->terms[label] = m->hopping[label] * value;
  else v->green[label - m->nt] += value;
  return 1;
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

/* The energy and every control add their terms in ordered groups. A lane
 * evaluates one group and keeps its sums. After a repair it reads the
 * terms of the same group again. */
enum { ChainSums = 1 + ChainControlCount };
typedef struct { ChainLink link; double amplitude; } ChainTransfer;
static CHAIN_FN inline ChainTransfer chainTransfer(const ChainModel *m, const ChainView *v,
                                                   ChainHop hop, int k, int stored) {
  if (stored) {
    const ChainTransfer edge = {{v->terms[k], 0.0}, 1.0};
    return edge;
  }
  const ChainTransfer edge = {chainLink(m, v->slots, v->t, hop), m->hopping[k]};
  return edge;
}

static CHAIN_FN inline int chainGroup(const ChainModel *m, const ChainView *v, int g, int stored,
                                      double *sums) {
  const int *cfg = v->cfg;
  int valid = 1;
  for (int c = 0; c < ChainSums; ++c) sums[c] = 0.0;
  CHAIN_ORDERED(double, onsite, i, g, m->nu, ChainGroups, m->onsite[i],
                if (chainDensity(cfg, i, i + m->sites)) sums[0] += onsite);
  CHAIN_RELAYED(ChainHop, hop, ChainTransfer, edge, k, g, m->nt, ChainGroups, m->hop[k],
                chainTransfer(m, v, hop, k, stored), {
    double term = edge.link.entry;
    if (!stored) {
      term = edge.amplitude * chainTerm(m, cfg, v->slots, v->t, v->field, hop, edge.link);
      if (isfinite(term)) v->terms[k] = term;
      else {
        valid &= chainIrregular(m, v, k);
        term = v->terms[k];
      }
    }
    sums[0] -= term;
    if (m->useControls) chainControlEdge(m, cfg, hop, term, v->moment, sums + 1);
  });
  return valid;
}

#ifdef __CUDACC__
enum { ChainOwnGroups = 1 };
#else
enum { ChainOwnGroups = ChainGroups };
#endif
static CHAIN_FN inline int chainGroups(const ChainModel *m, const ChainView *v, int stored,
                                       double (*sums)[ChainSums]) {
#ifdef __CUDACC__
  return chainGroup(m, v, CHAIN_LANE, stored, sums[0]);
#else
  int valid = 1;
  for (int g = 0; g < ChainGroups; ++g) valid &= chainGroup(m, v, g, stored, sums[g]);
  return valid;
#endif
}

/* Add the groups in a fixed binary tree. Lane c receives total c. */
static CHAIN_FN inline double chainTotal(double (*sums)[ChainSums], int c) {
#ifdef __CUDACC__
  __shared__ double parts[ChainSums][ChainGroups/32];
  const int groups = ChainGroups/32;
  for (int k = 0; k < ChainSums; ++k) {
    double value = sums[0][k];
    for (int d = 1; d < warpSize; d *= 2) {
      const double other = __shfl_down_sync(0xffffffffu, value, d);
      if (CHAIN_LANE % (2*d) == 0) value += other;
    }
    if (CHAIN_LANE % warpSize == 0) parts[k][CHAIN_LANE / warpSize] = value;
  }
  CHAIN_SYNC();
  if (c >= ChainSums) return 0.0;
#define CHAIN_PART(g) parts[c][g]
#else
  const int groups = ChainGroups;
#define CHAIN_PART(g) sums[g][c]
#endif
  for (int d = 1; d < groups; d *= 2)
    for (int g = 0; g < groups; g += 2*d) CHAIN_PART(g) += CHAIN_PART(g + d);
  return CHAIN_PART(0);
#undef CHAIN_PART
}

typedef struct { ChainLink link; double sum; } ChainOutput;
static CHAIN_FN inline ChainOutput chainOutput(const ChainModel *m, const ChainView *v,
                                               const unsigned short *holes, ChainHop hop, int k) {
  const ChainOutput out = {chainLink(m, v->slots, v->t, hop),
                           v->green[chainOutputSlot(m, v->occupied, holes, k)]};
  return out;
}

/* Every requested one-body operator has one writer and any order. */
static CHAIN_FN inline int chainOutputs(const ChainModel *m, const ChainView *v) {
  const int *cfg = v->cfg, *occupied = v->occupied;
  int valid = 1, entries = m->ng;
  const unsigned short *holes = NULL;
#ifdef __CUDACC__
  __shared__ unsigned short vacant[ChainPackLimit];
  if (m->fullGreen && 2*m->sites <= ChainPackLimit) {
    const int count = chainPack(m, cfg, vacant, ChainHoles);
    if (count != 2*m->sites - m->n) return 0;
    entries = m->n + count*(m->n/2);
    holes = vacant;
  }
#endif
  CHAIN_RELAYED(ChainHop, hop, ChainOutput, out, k, CHAIN_LANE, entries, CHAIN_WIDTH,
                m->hop[m->nt + chainOutputSlot(m, occupied, holes, k)],
                chainOutput(m, v, holes, hop, k), {
    const int slot = chainOutputSlot(m, occupied, holes, k);
    const double value = chainTerm(m, cfg, v->slots, v->t, v->field, hop, out.link);
    if (isfinite(value)) v->green[slot] = out.sum + value;
    else valid &= chainIrregular(m, v, m->nt + slot);
  });
  return valid;
}

/* One block owns a sample. Without a new state the visit repeats the
 * values of the previous one. The first visit of a bin always evaluates. */
static CHAIN_FN inline int chainObserve(const ChainModel *m, ChainView *v, size_t index, int changed) {
  if (!isfinite(v->pf) || v->pf == 0.0) return 0;
  double sums[ChainOwnGroups][ChainSums];
  int valid = 1;
#ifdef __CUDACC__
  if (!CHAIN_LANE) v->repair->pending = 0;
#endif
  if (changed && m->squareSide) {
    const ChainSquare square = chainSquareVisit(m, v->cfg);
    v->moment = square.staggered;
    if (!CHAIN_LANE) m->squareTrace[index] = square;
  }
  CHAIN_SYNC();
  if (changed) valid = chainGroups(m, v, 0, sums);
  if (m->ng) valid &= chainOutputs(m, v);
  CHAIN_SYNC();
#ifdef __CUDACC__
  /* Repair only the affected labels. They have distinct output slots,
   * so arrival order never changes a sum. */
  const int pending = v->repair->pending;
  CHAIN_SYNC();
  if (pending > (int)(sizeof(v->repair->label)/sizeof(int))) return 0;
  for (int k = 0; k < pending; ++k)
    if (!CHAIN_ALL(chainRepairTerm(m, v, v->repair->label[k]))) return 0;
  if (pending && changed) chainGroups(m, v, 1, sums);
#endif
  if (!CHAIN_ALL(valid)) return 0;
  ChainControl *controls = m->controls + index;
  if (!changed) {
    if (CHAIN_LANE) return 1;
    m->energy[index] = m->energy[index-1];
    if (m->useControls) *controls = controls[-1];
    if (m->squareSide) m->squareTrace[index] = m->squareTrace[index-1];
    return 1;
  }
  for (int c = CHAIN_LANE; c < CHAIN_WIDTH || c < (m->useControls ? ChainSums : 1); c += CHAIN_WIDTH) {
    const double total = chainTotal(sums, c);
    if (c == 0) {
      m->energy[index] = total;
      valid = isfinite(total);
    } else if (m->useControls && c < ChainSums)
      controls->values[c-1] = total/(c-1 == ChainSpinControl ? 4.0*m->sites*m->sites : (double)m->sites);
  }
  return CHAIN_ALL(valid);
}

/* A product of number operators is zero or one. Mark the occupied orbitals
 * of each visit with one bit and count the common bits of a full word. The
 * sums are integers, so this grouping never changes them. */
static CHAIN_FN inline int chainPopulation(uint64_t bits) {
#ifdef __CUDA_ARCH__
  return __popcll(bits);
#else
  return __builtin_popcountll(bits);
#endif
}

static CHAIN_FN inline void chainDensities(const ChainModel *m, const int *cfg, uint64_t *marks,
                                           int visit, int last, double *green) {
  if (!m->nd) return;
  const int bit = visit % ChainMarks;
  for (int i = CHAIN_LANE; i < 2*m->sites; i += CHAIN_WIDTH) {
    const uint64_t mark = (uint64_t)(cfg[i] >= 0) << bit;
    marks[i] = bit ? marks[i] | mark : mark;
  }
  if (bit + 1 < ChainMarks && !last) return;
  CHAIN_SYNC();
  CHAIN_RELAYED(ChainDensity, pair, double, sum, i, CHAIN_LANE, m->nd, CHAIN_WIDTH, m->density[i], green[i],
                green[i] = sum + chainPopulation(marks[pair.first] & marks[pair.second]));
  CHAIN_SYNC();
}

#endif
