/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#ifndef MVMC_COMPENSATED_SUM_H
#define MVMC_COMPENSATED_SUM_H

#include <math.h>
#include <stddef.h>

/* A complex accumulator can defer its finite check until both real
 * components have been updated. */
static inline int mvmcCompensatedStep(double value, double *sum,
                                      double *correction, int defer_check) {
  const double updated = *sum + value;
  if (!defer_check && !isfinite(updated)) return 0;
  if (fabs(*sum) >= fabs(value)) {
    *correction += (*sum - updated) + value;
  } else {
    *correction += (value - updated) + *sum;
  }
  if (!defer_check && !isfinite(*correction)) return 0;
  *sum = updated;
  return 1;
}

/* Neumaier summation. Start both components at zero and use sum + correction
 * after the last addition. Discard the accumulator on failure. */
static inline int mvmcCompensatedAdd(double value, double *sum, double *correction) {
  if (sum == NULL || correction == NULL || !isfinite(value)) return 0;
  return mvmcCompensatedStep(value, sum, correction, 0);
}

#endif
