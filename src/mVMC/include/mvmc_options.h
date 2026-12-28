/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_OPTIONS_H
#define MVMC_OPTIONS_H

#include <stdlib.h>
#include <string.h>

static inline int mvmcOptionOrDefault(const char *name, int fallback) {
  const char *value = getenv(name);
  return value ? strcmp(value, "1") == 0 : fallback;
}

static inline int mvmcOptionEnabled(const char *name) {
  return mvmcOptionOrDefault(name, 0);
}

/* A bound on the occupied matrix cannot bound the effect of roundoff
 * on a truncated CG iteration. All stored-column solvers can fall back
 * to CG after sampling, so keep the original factorization throughout. */
static inline int mvmcPairReductionAllowed(int mode, int stored) {
  return mode == 1 || (mode == 0 && !stored);
}

#endif
