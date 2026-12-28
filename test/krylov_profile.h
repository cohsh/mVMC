/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/

#ifndef MVMC_TEST_KRYLOV_PROFILE_H
#define MVMC_TEST_KRYLOV_PROFILE_H

/* Keep the reference and bounded engines on identical measurement fixtures. */
#include "classic_krylov_model.h"
#include "krylov_checked.h"
#include "krylov_world.h"

#include <complex.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

/* Keep the four adjacent depth slots in each driver in their original order. */
#define PROFILE_DEPTH_SLOTS(name) name##_0, name##_1, name##_2, name##_3

enum {
  PROFILE_SCHEMA_VERSION = 1,
  PROFILE_MAX_SITE_COUNT = 16,
  PROFILE_DEPTH_COUNT = MVMC_KRYLOV_MAX_ORDER + 1
};

typedef struct {
  MVMCClassicKrylovRawModel raw;
  MVMCClassicKrylovTransfer *transfers;
  MVMCClassicKrylovSiteCoupling *intra;
  MVMCClassicKrylovPairCoupling inter[2];
  MVMCClassicKrylovPairCoupling hund[2];
} ProfileModel;

static int collective_all_ready(int local_ready) {
#ifdef _mpi_use
  int global_ready = 0;
  if (MPI_Allreduce(&local_ready, &global_ready, 1, MPI_INT, MPI_MIN,
                    MPI_COMM_WORLD) != MPI_SUCCESS) {
    return 0;
  }
  return global_ready;
#else
  return local_ready;
#endif
}

static uint64_t resident_set_bytes(void) {
  struct rusage usage;
  long peak = getrusage(RUSAGE_SELF, &usage) == 0 ? usage.ru_maxrss : 0;
#ifdef __linux__
  /* Some kernels report zero for small processes even when the process
   * high-water mark is available. Never substitute an instantaneous RSS. */
  if (peak <= 0) {
    FILE *status = fopen("/proc/self/status", "r");
    if (status) {
      char line[128], unit[8];
      long value;
      while (fgets(line, sizeof(line), status)) {
        if (sscanf(line, "VmHWM: %ld %7s", &value, unit) == 2 &&
            strcmp(unit, "kB") == 0 && value > 0) {
          peak = value;
          break;
        }
      }
      fclose(status);
    }
  }
#endif
  if (peak <= 0) return 0;
#if defined(__APPLE__)
  return (uint64_t)peak;
#else
  if ((uint64_t)peak > UINT64_MAX / UINT64_C(1024)) return UINT64_MAX;
  return (uint64_t)peak * UINT64_C(1024);
#endif
}

static int parse_int(const char *text, int minimum, int maximum, int *value) {
  char *end = NULL;
  long parsed;
  if (text == NULL || value == NULL || *text == '\0') return 0;
  errno = 0;
  parsed = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || parsed < minimum ||
      parsed > maximum) {
    return 0;
  }
  *value = (int)parsed;
  return 1;
}

static int popcount_u32(unsigned int value) {
  int count = 0;
  while (value != 0U) {
    value &= value - 1U;
    ++count;
  }
  return count;
}

static size_t fixed_masks(int site_count, unsigned int **masks) {
  const unsigned int end = 1U << site_count;
  const int electron_count = site_count / 2;
  unsigned int *created;
  unsigned int mask;
  size_t count = 0;
  size_t cursor = 0;

  if (masks == NULL) return 0;
  *masks = NULL;
  for (mask = 0; mask < end; ++mask) {
    if (popcount_u32(mask) == electron_count) ++count;
  }
  created = (unsigned int *)malloc(count * sizeof(*created));
  if (created == NULL) return 0;
  for (mask = 0; mask < end; ++mask) {
    if (popcount_u32(mask) == electron_count) created[cursor++] = mask;
  }
  *masks = created;
  return count;
}

static int initialize_model(ProfileModel *fixture, int site_count) {
  const int transfer_count = 4 * site_count + 1;
  int cursor = 0;
  int bond;
  int spin;

  if (fixture == NULL) return 0;
  memset(fixture, 0, sizeof(*fixture));
  fixture->transfers = (MVMCClassicKrylovTransfer *)calloc(
      (size_t)transfer_count, sizeof(*fixture->transfers));
  fixture->intra = (MVMCClassicKrylovSiteCoupling *)calloc(
      (size_t)site_count, sizeof(*fixture->intra));
  if (fixture->transfers == NULL || fixture->intra == NULL) return 0;

  for (bond = 0; bond < site_count; ++bond) {
    const int left = bond;
    const int right = (bond + 1) % site_count;
    const double hopping = 0.75 + 0.015625 * (double)(bond % 5);
    for (spin = 0; spin < 2; ++spin) {
      fixture->transfers[cursor++] =
          (MVMCClassicKrylovTransfer){left, spin, right, spin, hopping};
      fixture->transfers[cursor++] =
          (MVMCClassicKrylovTransfer){right, spin, left, spin, hopping};
    }
  }
  fixture->transfers[cursor++] =
      (MVMCClassicKrylovTransfer){1, 0, 1, 0, 0.21875};
  if (cursor != transfer_count) return 0;
  for (bond = 0; bond < site_count; ++bond) {
    const double coefficient =
        (bond & 1) ? -0.0625 * (double)(1 + bond % 3)
                   : 0.09375 * (double)(1 + bond % 3);
    fixture->intra[bond] =
        (MVMCClassicKrylovSiteCoupling){bond, coefficient};
  }
  fixture->inter[0] =
      (MVMCClassicKrylovPairCoupling){0, site_count / 2, 0.078125};
  fixture->inter[1] = (MVMCClassicKrylovPairCoupling){
      1, (1 + site_count / 2) % site_count, -0.046875};
  fixture->hund[0] =
      (MVMCClassicKrylovPairCoupling){0, 1, 0.0546875};
  fixture->hund[1] = (MVMCClassicKrylovPairCoupling){
      site_count / 2, site_count / 2 + 1, -0.0390625};

  fixture->raw.site_count = site_count;
  fixture->raw.up_electron_count = site_count / 2;
  fixture->raw.down_electron_count = site_count / 2;
  fixture->raw.transfer_count = transfer_count;
  fixture->raw.transfers = fixture->transfers;
  fixture->raw.coulomb_intra_count = site_count;
  fixture->raw.coulomb_intra = fixture->intra;
  fixture->raw.coulomb_inter_count = 2;
  fixture->raw.coulomb_inter = fixture->inter;
  fixture->raw.hund_count = 2;
  fixture->raw.hund = fixture->hund;
  return 1;
}

static void destroy_model(ProfileModel *fixture) {
  if (fixture == NULL) return;
  free(fixture->intra);
  free(fixture->transfers);
  memset(fixture, 0, sizeof(*fixture));
}

static int initialize_slater(int site_count, int qp_total, double **slater,
                             double complex **weights) {
  const size_t dimension = (size_t)2 * (size_t)site_count;
  const size_t matrix_count = dimension * dimension;
  double *created_slater;
  double complex *created_weights;
  int qp;
  int up;
  int down;

  if (slater == NULL || weights == NULL) return 0;
  *slater = NULL;
  *weights = NULL;
  created_slater =
      (double *)calloc((size_t)qp_total * matrix_count, sizeof(double));
  created_weights =
      (double complex *)calloc((size_t)qp_total, sizeof(double complex));
  if (created_slater == NULL || created_weights == NULL) {
    free(created_weights);
    free(created_slater);
    return 0;
  }
  for (qp = 0; qp < qp_total; ++qp) {
    static const double weight_values[4] = {1.0, 0.5, -0.25, 0.125};
    created_weights[qp] = weight_values[qp];
    for (up = 0; up < site_count; ++up) {
      for (down = 0; down < site_count; ++down) {
        const size_t base = (size_t)qp * matrix_count;
        const size_t up_orbital = (size_t)up;
        const size_t down_orbital = (size_t)site_count + (size_t)down;
        const double value =
            sin(0.31 * (double)(qp + 1) * (double)(up + 1) +
                0.17 * (double)(down + 1)) +
            0.5 * cos(0.11 * (double)(qp + 2) * (double)(up + 1) *
                      (double)(down + 1)) +
            (up == down ? 0.25 : 0.0);
        created_slater[base + down_orbital * dimension + up_orbital] =
            -value;
        created_slater[base + up_orbital * dimension + down_orbital] =
            value;
      }
    }
  }
  *slater = created_slater;
  *weights = created_weights;
  return 1;
}

#endif
