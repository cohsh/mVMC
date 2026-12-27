/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/

#include <complex.h>

#include "include/slater.h"

#ifndef _SRC_SLATER_GC
#define _SRC_SLATER_GC

void SlaterElmDiffGC_fcmp(double complex *srOptO, const double complex ip,
                          const int *eleIdx, const int ncur) {
  ProjectedSlaterDiff(srOptO, ip, eleIdx, ncur, 1);
}

#endif
