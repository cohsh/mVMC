/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_PROPOSAL_H
#define MVMC_CHAIN_PROPOSAL_H
#include "chain_batch.h"
#include "uniform_word.h"

/* Each draw selects a state-independent transposition of two spin
 * orbitals. The same draw reverses a successful move, even with directed
 * or repeated edges. Null draws consume the same words as active ones and
 * return the same orbital twice. */
#ifdef __CUDACC__
__device__
#endif
static inline ChainHop chainMixedPair(const ChainModel *m, uint32_t branch, uint32_t a, uint32_t b) {
  ChainHop pair = {0, 0};
  if ((branch & 15u) < (uint32_t)m->localParts) {
    if (a >= uniformWordThreshold(m->nt)) pair = m->hop[a % m->nt];
    return pair;
  }
  const uint32_t low = uniformWordThreshold(m->sites);
  if (a < low || b < low) return pair;
  const int offset = (branch >> 31) * m->sites;
  pair.from = offset + a % m->sites;
  pair.dest = offset + b % m->sites;
  return pair;
}

/* Only a pair with a single electron can move it. */
#ifdef __CUDACC__
__device__
#endif
static inline int chainOrient(const int *cfg, ChainHop pair, ChainHop *hop) {
  const int first = cfg[pair.from] >= 0, second = cfg[pair.dest] >= 0;
  hop->from = second ? pair.dest : pair.from;
  hop->dest = second ? pair.from : pair.dest;
  return first != second;
}
#endif
