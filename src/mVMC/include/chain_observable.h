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

/* The update vector is idle between measurement and the next proposal.
 * Each control keeps one partial sum per group. Use the same ordered
 * groups on both backends. */
static CHAIN_FN inline void chainControlVisit(const ChainModel *m, const int *cfg,
    const double *terms, double *partial, size_t index, int moment, int changed) {
  ChainControl *out = m->controls + index;
  if (!changed) {
    if (!CHAIN_LANE) *out = out[-1];
    return;
  }
  const int groups = m->n >= 16 ? 64 : m->n*m->n/4;
  for (int g = CHAIN_LANE; g < groups; g += CHAIN_WIDTH) {
    double sums[ChainControlCount] = {0};
    CHAIN_ORDERED(ChainEdge, edge, k, g, m->nt, groups, chainEdge(m, terms, k),
                  chainControlEdge(m, cfg, edge, moment, sums));
    for (int c = 0; c < ChainControlCount; ++c) partial[c*groups+g] = sums[c];
  }
  CHAIN_SYNC();
  for (int c = CHAIN_LANE; c < ChainControlCount; c += CHAIN_WIDTH) {
    double sum = 0;
    CHAIN_ORDERED(double, value, g, 0, groups, 1, partial[c*groups+g], sum += value);
    out->values[c] = sum/(c == ChainSpinControl ? 4.0*m->sites*m->sites : (double)m->sites);
  }
  CHAIN_SYNC();
}

/* Expert rows (destination site, spin, source site, spin). Only use
 * this index after checking every requested label against its position. */
static CHAIN_FN inline size_t chainGreenIndex(int sites, int from, int dest) {
  const int spin = dest >= sites;
  return (2*(size_t)(dest - spin*sites) + spin)*sites + (from - spin*sites);
}

#ifdef __CUDACC__
/* Pack transfer, hole or charged-site labels in ascending index
 * order. Distinct transfer labels can refer to the same matrix element. */
enum { ChainTransfers, ChainHoles, ChainCharges, ChainTransferLimit = 2048 };
static CHAIN_FN inline int chainPack(const ChainModel *m, const int *cfg,
                                     unsigned short *labels, int kind) {
  __shared__ unsigned int masks[ChainTransferLimit / 32];
  __shared__ int offsets[ChainTransferLimit / 32 + 1];
  const int lane = CHAIN_LANE % warpSize;
  const int length = kind == ChainHoles ? 2*m->sites : kind == ChainCharges ? m->sites : m->nt;
  const int groups = (length + warpSize - 1) / warpSize;
  for (int g = CHAIN_LANE / warpSize; g < groups; g += CHAIN_WIDTH / warpSize) {
    const int i = g * warpSize + lane;
    const int keep = i < length && (kind == ChainHoles ? cfg[i] < 0 :
        kind == ChainCharges ? chainCharge(cfg, m->sites, i) != 0 : chainAllowed(cfg, m->hop[i]));
    const unsigned int live = __ballot_sync(0xffffffffu, keep);
    if (lane == 0) masks[g] = live;
  }
  CHAIN_SYNC();
  if (CHAIN_LANE == 0) {
    int total = 0;
    for (int g = 0; g < groups; ++g) {
      offsets[g] = total;
      total += __popc(masks[g]);
    }
    offsets[groups] = total;
  }
  CHAIN_SYNC();
  const int packed = offsets[groups];
  for (int i = CHAIN_LANE; i < length; i += CHAIN_WIDTH) {
    const int group = i / warpSize;
    const unsigned int mask = masks[group], bit = 1u << lane;
    if (mask & bit) labels[offsets[group] + __popc(mask & (bit-1))] = (unsigned short)i;
  }
  CHAIN_SYNC();
  return packed;
}

/* Each occupied orbital contributes its diagonal. For off-diagonal
 * entries, neighboring lanes share a destination and read consecutive
 * inverse rows. Omitted entries add exactly zero to this visit. */
static CHAIN_FN inline size_t chainGreenSlot(const ChainModel *m, const int *occupied,
                                             const unsigned short *vacant, size_t t) {
  const int n = m->n, half = n/2;
  if (t < (size_t)n) return chainGreenIndex(m->sites, occupied[t], occupied[t]);
  t -= n;
  const int dest = vacant[t / half];
  const int from = occupied[(dest >= m->sites ? half : 0) + t % half];
  return chainGreenIndex(m->sites, from, dest);
}
#endif

/* The same matrix element enters kinetic energy and one-body output.
 * A small proposed Pfaffian needs direct evaluation, even
 * when the corresponding move would never be accepted by the sampler. */
static CHAIN_FN inline double chainOneBody(const ChainModel *m, const int *cfg,
    const int *occupied, const double *inverse, double pf, const double *field, ChainHop hop,
    const double *repaired, const double *tile) {
  const int row = cfg[hop.from];
  if (!chainAllowed(cfg, hop)) return 0.0;
  if (hop.from == hop.dest) return 1.0;
  if (row >= m->n || occupied[row] != hop.from) return NAN;
  const double next = repaired ? *repaired :
      chainProposedPf(m, occupied, inverse, pf, row, hop.dest, NULL, tile, NULL);
  if (!isfinite(next)) return NAN;
  const double exponent = chainExponent(m, cfg, hop.from, hop.dest, field);
  if (!isfinite(exponent)) return NAN;
  /* A local-energy rounding difference feeds every later SR step.
   * Keep the same factor on both backends for all training modes. */
  const double ratio = m->rows ? orderedChargeExp(exponent) : exp(exponent);
  return ratio * next / pf;
}

static CHAIN_FN inline void chainRecord(const ChainModel *m, size_t i,
    double value, double *terms, double *green) {
  if (i < (size_t)m->nt) terms[i] = m->hopping[i] * value;
  else green[i - m->nt] += value;
}

/* One block owns a sample. Independent terms may run in any order,
 * but the energy is accumulated in the original serial order. */
static CHAIN_FN inline int chainObserve(const ChainModel *m, const int *cfg,
    int *occupied, const double *inverse, double pf, const double *field, double *terms,
    double *green, double *energy, ChainRepair *repair, double *scratch, int *pivots, double *tile,
    int changed) {
  if (!isfinite(pf) || pf == 0.0) return 0;
  int valid = 1;
  if (tile) {
    /* Warp lanes reading different source rows at the same electron
     * index now access adjacent words. Preserve each orientation. */
    const int n = m->n, half = n/2;
    CHAIN_ORDERED(double, value, t, CHAIN_LANE, n*half, CHAIN_WIDTH,
                  inverse[(size_t)(t % n)*n + (t % n < half ? half : 0) + t/n], tile[t] = value);
    CHAIN_SYNC();
  }
  size_t transfers = changed ? (size_t)m->nt : 0;
  size_t entries = m->ng;
  const unsigned short *labels = NULL;
#ifdef __CUDACC__
  __shared__ unsigned short active[ChainTransferLimit], vacant[ChainTransferLimit];
  if (transfers && transfers <= ChainTransferLimit) {
    transfers = chainPack(m, cfg, active, ChainTransfers);
    labels = active;
  }
  const int packed = m->fullGreen && m->sites <= ChainTransferLimit/2;
  if (packed) {
    const int holes = chainPack(m, cfg, vacant, ChainHoles);
    if (holes != 2*m->sites - m->n) return 0;
    entries = m->n + (size_t)holes*(m->n/2);
  }
  if (!CHAIN_LANE) repair->pending = 0;
  CHAIN_SYNC();
#else
  (void)repair; (void)scratch; (void)pivots;
#endif
  for (size_t t = CHAIN_LANE; t < transfers + entries; t += CHAIN_WIDTH) {
    size_t i;
    if (t < transfers) i = labels ? labels[t] : t;
    else {
      size_t slot = t - transfers;
#ifdef __CUDACC__
      if (packed) slot = chainGreenSlot(m, occupied, vacant, slot);
#endif
      i = m->nt + slot;
    }
    const double value = chainOneBody(m, cfg, occupied, inverse, pf, field, m->hop[i], NULL, tile);
#ifdef __CUDACC__
    if (!isfinite(value)) {
      const int slot = atomicAdd(&repair->pending, 1);
      if (slot < (int)(sizeof(repair->label)/sizeof(int))) repair->label[slot] = (int)i;
      continue;
    }
#endif
    valid = valid && isfinite(value);
    chainRecord(m, i, value, terms, green);
  }
  for (size_t i = CHAIN_LANE; i < (size_t)m->nd; i += CHAIN_WIDTH) {
    const ChainDensity pair = m->density[i];
    green[(size_t)m->ng + i] += chainDensity(cfg, pair.first, pair.second);
  }
  CHAIN_SYNC();
#ifdef __CUDACC__
  /* Repair only the affected labels. They have distinct output slots,
   * so arrival order never changes the Hamiltonian summation order. */
  if (repair->pending > (int)(sizeof(repair->label)/sizeof(int))) return 0;
  for (int k = 0; k < repair->pending; ++k) {
    const int i = repair->label[k];
    const ChainHop hop = m->hop[i];
    const int row = cfg[hop.from];
    if (row < 0 || row >= m->n || occupied[row] != hop.from) return 0;
    if (!chainDirectValue(m, occupied, row, hop.dest, scratch, pivots, repair)) return 0;
    if (!CHAIN_LANE) {
      const double value = chainOneBody(m, cfg, occupied, inverse, pf, field, hop, &repair->pf, tile);
      valid &= isfinite(value);
      chainRecord(m, i, value, terms, green);
    }
    CHAIN_SYNC();
  }
#endif
  if (CHAIN_LANE == 0 && changed) {
    double sum = 0.0;
    CHAIN_ORDERED(double, term, i, 0, m->nu, 1,
                  m->onsite[i] * chainDensity(cfg, i, i + m->sites), sum += term);
    CHAIN_ORDERED(double, term, t, 0, (int)transfers, 1, terms[labels ? labels[t] : t], sum -= term);
    *energy = sum;
    valid = valid && isfinite(sum);
  } else if (CHAIN_LANE == 0) {
    /* Same bin, same accepted state and inverse. Green functions still
     * contribute once for every retained visit. */
    *energy = energy[-1];
  }
  return CHAIN_ALL(valid);
}

#endif
