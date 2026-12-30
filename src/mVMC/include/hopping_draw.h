/* SPDX-License-Identifier: GPL-3.0-or-later
 * Canonical hopping proposal from vmcmake.c.
 * Copyright (C) 2016 The University of Tokyo, All rights reserved. */
#ifndef MVMC_HOPPING_DRAW_H
#define MVMC_HOPPING_DRAW_H
#include "../../sfmt/SFMT-stream.h"
#ifdef __CUDACC__
#define DRAW_FN __device__
#else
#define DRAW_FN
#endif

static DRAW_FN inline uint32_t hopWord(SFMTBlock *blocks, int *cursor) {
#ifndef __CUDACC__
  if (!blocks) return gen_rand32();
#endif
  return sfmtTake(blocks, cursor);
}

/* For d > 0, UINT32_MAX/d differs from 2^32/d by at most one.
 * Multiplication by a 32-bit draw then underestimates the integer
 * quotient by at most one, including d = 1 and powers of two. */
#ifdef __CUDACC__
__host__ __device__
#endif
static inline uint32_t hopRemainder(uint32_t word, uint32_t d, uint32_t multiplier) {
  if (!multiplier) return word % d;
#ifdef __CUDA_ARCH__
  const uint32_t q = __umulhi(word, multiplier);
#else
  const uint32_t q = (uint32_t)(((uint64_t)word*multiplier) >> 32);
#endif
  const uint32_t r = word - q*d;
  return r >= d ? r-d : r;
}

/* A null local-spin table denotes a purely itinerant system. The
 * occupied array can then contain absolute spin-major orbitals. */
static DRAW_FN inline int drawSingleHop(SFMTBlock *blocks, int *cursor, int sites, int ne,
    const int *occupied, const int *cfg, const int *local, int *row, int *dest,
    int bounded, uint32_t electronFactor, uint32_t siteFactor) {
  int spin;
  do {
    /* A speculative draw cannot refill the stream. The caller may
     * have to return to a word in the current block after acceptance. */
    if (bounded && *cursor > SFMT_WORDS - 2) return -1;
    const int particle = hopRemainder(hopWord(blocks, cursor), ne, electronFactor);
    spin = sfmtReal(hopWord(blocks, cursor)) < 0.5 ? 0 : 1;
    *row = particle + spin*ne;
  } while (local && local[occupied[*row]] == 1);
  const long long limit = (long long)sites * sites;
  long long attempts = 0;
  int site;
  do {
    if (bounded && *cursor == SFMT_WORDS) return -1;
    site = hopRemainder(hopWord(blocks, cursor), sites, siteFactor);
    *dest = site + spin*sites;
    if (attempts++ > limit) return 0;
  } while (cfg[*dest] != -1 || (local && local[site] == 1));
  return 1;
}

#undef DRAW_FN
#endif
