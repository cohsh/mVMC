/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_OBSERVABLE_H
#define MVMC_CHAIN_OBSERVABLE_H

/* The model supplies spin-preserving hops and products of number
 * operators in absolute, spin-major orbitals. No label is reordered. */
static CHAIN_FN inline int chainDensity(const int *cfg, int first, int second) {
  return cfg[first] >= 0 && cfg[second] >= 0;
}

/* The same matrix element enters kinetic energy and one-body output.
 * A small proposed Pfaffian needs the host's direct evaluation, even
 * when the corresponding move would never be accepted by the sampler. */
static CHAIN_FN inline double chainOneBody(const ChainModel *m, const int *cfg,
    const int *occupied, const double *inverse, double pf, const double *field, ChainHop hop) {
  const int row = cfg[hop.from];
  if (hop.from == hop.dest) return row >= 0;
  if (row < 0 || cfg[hop.dest] >= 0) return 0.0;
  if (row >= m->n || occupied[row] != hop.from) return NAN;
  const double next = chainProposedPf(m, occupied, inverse, pf, row, hop.dest, NULL);
  if (!isfinite(next)) return NAN;
  const double exponent = chainExponent(m, cfg, hop.from, hop.dest, field);
  return isfinite(exponent) ? exp(exponent) * next / pf : NAN;
}

/* One block owns a sample. Independent terms may run in any order,
 * but the energy is accumulated in the original serial order. */
static CHAIN_FN inline int chainObserve(const ChainModel *m, const int *cfg,
    const int *occupied, const double *inverse, double pf, double *field, double *terms,
    double *green, double *energy) {
  if (!isfinite(pf) || pf == 0.0) return 0;
  int valid = 1;
  if (field) {
    for (int i = CHAIN_LANE; i < m->sites; i += CHAIN_WIDTH)
      field[i] = chainField(m, cfg, i);
    CHAIN_SYNC();
  }
  const size_t transfers = m->nt;
  for (size_t i = CHAIN_LANE; i < transfers + m->ng; i += CHAIN_WIDTH) {
    const double value = chainOneBody(m, cfg, occupied, inverse, pf, field, m->hop[i]);
    valid = valid && isfinite(value);
    if (i < transfers) terms[i] = m->hopping[i] * value;
    else green[i - transfers] += value;
  }
  for (size_t i = CHAIN_LANE; i < (size_t)m->nd; i += CHAIN_WIDTH) {
    const ChainDensity pair = m->density[i];
    green[(size_t)m->ng + i] += chainDensity(cfg, pair.first, pair.second);
  }
  CHAIN_SYNC();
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
