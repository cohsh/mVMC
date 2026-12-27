/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#ifndef MVMC_KRYLOV_TIMING_H
#define MVMC_KRYLOV_TIMING_H

#include <time.h>

static inline double wall_seconds(void) {
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return -1.0;
  return (double)now.tv_sec + 1.0e-9 * (double)now.tv_nsec;
}

static inline double elapsed_seconds(double start) {
  const double end = wall_seconds();
  return start >= 0.0 && end >= start ? end - start : 0.0;
}

#endif
