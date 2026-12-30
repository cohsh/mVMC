/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_PROPOSAL_H
#define MVMC_CHAIN_PROPOSAL_H
#include "chain_batch.h"
#include "uniform_word.h"

/* Each draw selects a state-independent transposition of two spin
 * orbitals. The same draw reverses a successful move, even with directed
 * or repeated edges. Null draws consume the same words as active ones. */
#ifdef __CUDACC__
__device__
#endif
static inline int chainMixedHop(const ChainModel *m, const int *cfg,
    uint32_t branch, uint32_t a, uint32_t b, int *row, int *dest) {
  *row = *dest = 0;
  int i, j;
  if ((branch & 15u) < (uint32_t)m->localParts) {
    if (a < uniformWordThreshold(m->nt)) return 0;
    const ChainHop edge = m->hop[a % m->nt];
    i = edge.from;
    j = edge.dest;
  } else {
    const uint32_t low = uniformWordThreshold(m->sites);
    if (a < low || b < low) return 0;
    const int offset = (branch >> 31) * m->sites;
    i = offset + a % m->sites;
    j = offset + b % m->sites;
  }
  if ((cfg[i] < 0) == (cfg[j] < 0)) return 0;
  *row = cfg[i] < 0 ? cfg[j] : cfg[i];
  *dest = cfg[i] < 0 ? i : j;
  return 1;
}
#endif
