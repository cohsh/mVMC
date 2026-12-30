/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_OBSERVABLE_H
#define MVMC_CHAIN_OBSERVABLE_H

/* The model supplies spin-preserving hops and products of number
 * operators in absolute, spin-major orbitals. No label is reordered. */
static CHAIN_FN inline int chainDensity(const int *cfg, int first, int second) {
  return cfg[first] >= 0 && cfg[second] >= 0;
}

/* The same matrix element enters kinetic energy and one-body output.
 * A small proposed Pfaffian needs direct evaluation, even
 * when the corresponding move would never be accepted by the sampler. */
static CHAIN_FN inline double chainOneBody(const ChainModel *m, const int *cfg,
    const int *occupied, const double *inverse, double pf, const double *field, ChainHop hop,
    const double *repaired, const double *tile) {
  const int row = cfg[hop.from];
  if (hop.from == hop.dest) return row >= 0;
  if (row < 0 || cfg[hop.dest] >= 0) return 0.0;
  if (row >= m->n || occupied[row] != hop.from) return NAN;
  const double next = repaired ? *repaired :
      chainProposedPf(m, occupied, inverse, pf, row, hop.dest, NULL, tile);
  if (!isfinite(next)) return NAN;
  const double exponent = chainExponent(m, cfg, hop.from, hop.dest, field);
  return isfinite(exponent) ? exp(exponent) * next / pf : NAN;
}

static CHAIN_FN inline void chainRecord(const ChainModel *m, size_t i,
    double value, double *terms, double *green) {
  if (i < (size_t)m->nt) terms[i] = m->hopping[i] * value;
  else green[i - m->nt] += value;
}

/* One block owns a sample. Independent terms may run in any order,
 * but the energy is accumulated in the original serial order. */
static CHAIN_FN inline int chainObserve(const ChainModel *m, const int *cfg,
    int *occupied, const double *inverse, double pf, double *field, double *terms,
    double *green, double *energy, ChainRepair *repair, double *scratch, int *pivots, double *tile) {
  if (!isfinite(pf) || pf == 0.0) return 0;
  int valid = 1;
  if (tile) {
    /* Warp lanes reading different source rows at the same electron
     * index now access adjacent words. Preserve each orientation. */
    const int half = m->n/2;
    for (size_t t = CHAIN_LANE; t < (size_t)m->n*half; t += CHAIN_WIDTH) {
      const int row = t % m->n, j = t / m->n;
      const size_t base = (size_t)row*m->n + (row < half ? half : 0);
      tile[t] = inverse[base+j];
    }
    CHAIN_SYNC();
  }
  if (field) {
    for (int i = CHAIN_LANE; i < m->sites; i += CHAIN_WIDTH)
      field[i] = chainField(m, cfg, i);
    CHAIN_SYNC();
  }
#ifdef __CUDACC__
  if (!CHAIN_LANE) repair->pending = 0;
  CHAIN_SYNC();
#else
  (void)repair; (void)scratch; (void)pivots;
#endif
  const size_t transfers = m->nt;
  for (size_t i = CHAIN_LANE; i < transfers + m->ng; i += CHAIN_WIDTH) {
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
  if (CHAIN_LANE == 0) {
    double sum = 0.0;
    for (int i = 0; i < m->nu; ++i)
      sum += m->onsite[i] * chainDensity(cfg, i, i + m->sites);
    for (size_t i = 0; i < transfers; ++i) sum -= terms[i];
    *energy = sum;
    valid = valid && isfinite(sum);
  }
  return CHAIN_ALL(valid);
}

#endif
