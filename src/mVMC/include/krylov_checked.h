/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#ifndef MVMC_KRYLOV_CHECKED_H
#define MVMC_KRYLOV_CHECKED_H

#include <stddef.h>
#include <stdint.h>

static inline int checked_add_size(size_t lhs, size_t rhs, size_t *result) {
  if (result == NULL || lhs > SIZE_MAX - rhs) return 0;
  *result = lhs + rhs;
  return 1;
}

static inline int checked_multiply_size(size_t lhs, size_t rhs, size_t *result) {
  if (result == NULL || (lhs != 0 && rhs > SIZE_MAX / lhs)) return 0;
  *result = lhs * rhs;
  return 1;
}

static inline int reserve_aligned(size_t *offset, size_t count, size_t item_size,
                           size_t alignment, size_t *start) {
  size_t aligned;
  size_t bytes;
  if (offset == NULL || start == NULL || alignment == 0 ||
      (alignment & (alignment - 1)) != 0 ||
      *offset > SIZE_MAX - (alignment - 1)) {
    return 0;
  }
  aligned = (*offset + alignment - 1) & ~(alignment - 1);
  if (!checked_multiply_size(count, item_size, &bytes) ||
      !checked_add_size(aligned, bytes, offset)) {
    return 0;
  }
  *start = aligned;
  return 1;
}

static inline int increment_u64(uint64_t *value) {
  if (value == NULL || *value == UINT64_MAX) return 0;
  ++(*value);
  return 1;
}

static inline int add_u64(uint64_t *value, uint64_t increment) {
  if (value == NULL || increment > UINT64_MAX - *value) return 0;
  *value += increment;
  return 1;
}

static inline uint64_t popcount_word(uint64_t value) {
  uint64_t count = 0;
  while (value != 0) {
    value &= value - 1;
    ++count;
  }
  return count;
}

static inline int configuration_bit(const uint64_t *words, size_t orbital) {
  return (int)((words[orbital / 64] >> (orbital % 64)) & UINT64_C(1));
}

#endif
