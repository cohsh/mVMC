/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_UNIFORM_WORD_H
#define MVMC_UNIFORM_WORD_H
#include <stdint.h>

/* For a positive bound, removing this many low words leaves an
 * integer number of complete residue cycles. */
#ifdef __CUDACC__
__host__ __device__
#endif
static inline uint32_t uniformWordThreshold(uint32_t bound) {
  return (uint32_t)(0U - bound) % bound;
}
#endif
