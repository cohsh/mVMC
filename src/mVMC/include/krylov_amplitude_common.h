/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#ifndef MVMC_KRYLOV_AMPLITUDE_COMMON_H
#define MVMC_KRYLOV_AMPLITUDE_COMMON_H

#include "absolute_pfaffian.h"
#include "krylov_fock_reference.h"

static inline uint64_t hash_bytes(uint64_t hash, const void *data,
                           size_t byte_count) {
  const unsigned char *bytes = (const unsigned char *)data;
  size_t index;
  for (index = 0; index < byte_count; ++index) {
    hash ^= (uint64_t)bytes[index];
    hash *= UINT64_C(1099511628211);
  }
  return hash;
}

static inline MVMCKrylovStatus map_pfaffian_status(MVMCPfaffianStatus status) {
  switch (status) {
    case MVMC_PFAFFIAN_STATUS_OK:
      return MVMC_KRYLOV_STATUS_OK;
    case MVMC_PFAFFIAN_STATUS_ALLOCATION_FAILURE:
      return MVMC_KRYLOV_STATUS_ALLOCATION_FAILURE;
    case MVMC_PFAFFIAN_STATUS_INVALID_ARGUMENT:
      return MVMC_KRYLOV_STATUS_INVALID_ARGUMENT;
    case MVMC_PFAFFIAN_STATUS_UNSUPPORTED_FP_MODE:
    case MVMC_PFAFFIAN_STATUS_FACTORIZATION_FAILURE:
      return MVMC_KRYLOV_STATUS_AMPLITUDE_FAILURE;
  }
  return MVMC_KRYLOV_STATUS_AMPLITUDE_FAILURE;
}

#endif
