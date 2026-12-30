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

static DRAW_FN inline uint32_t hopWord(SFMTStream *stream) {
#ifndef __CUDACC__
  if (!stream) return gen_rand32();
#endif
  return sfmtNext(stream);
}

/* A null local-spin table denotes a purely itinerant system. The
 * occupied array can then contain absolute spin-major orbitals. */
static DRAW_FN inline int drawSingleHop(SFMTStream *stream, int sites, int ne,
    const int *occupied, const int *cfg, const int *local, int *row, int *dest) {
  int spin;
  do {
    const int particle = hopWord(stream) % ne;
    spin = sfmtReal(hopWord(stream)) < 0.5 ? 0 : 1;
    *row = particle + spin*ne;
  } while (local && local[occupied[*row]] == 1);
  const long long limit = (long long)sites * sites;
  long long attempts = 0;
  int site;
  do {
    site = hopWord(stream) % sites;
    *dest = site + spin*sites;
    if (attempts++ > limit) return 0;
  } while (cfg[*dest] != -1 || (local && local[site] == 1));
  return 1;
}

#undef DRAW_FN
#endif
