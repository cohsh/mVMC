/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_OPTIONS_H
#define MVMC_OPTIONS_H

#include <stdlib.h>
#include <string.h>

static inline int mvmcOptionEnabled(const char *name) {
  const char *value = getenv(name);
  return value != NULL && strcmp(value, "1") == 0;
}

#endif
