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

/* A null local-spin table denotes a purely itinerant system. The
 * occupied array can then contain absolute spin-major orbitals. */
static DRAW_FN inline int drawSingleHop(SFMTBlock *blocks, int *cursor, int sites, int ne,
    const int *occupied, const int *cfg, const int *local, int *row, int *dest,
    int bounded) {
  int spin;
  do {
    /* A speculative draw cannot refill the stream. The caller may
     * have to return to a word in the current block after acceptance. */
    if (bounded && *cursor > SFMT_WORDS - 2) return -1;
    const int particle = hopWord(blocks, cursor) % ne;
    spin = sfmtReal(hopWord(blocks, cursor)) < 0.5 ? 0 : 1;
    *row = particle + spin*ne;
  } while (local && local[occupied[*row]] == 1);
  const long long limit = (long long)sites * sites;
  long long attempts = 0;
  int site;
  do {
    if (bounded && *cursor == SFMT_WORDS) return -1;
    site = hopWord(blocks, cursor) % sites;
    *dest = site + spin*sites;
    if (attempts++ > limit) return 0;
  } while (cfg[*dest] != -1 || (local && local[site] == 1));
  return 1;
}

#undef DRAW_FN
#endif
