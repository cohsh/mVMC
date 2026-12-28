/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/

#ifndef MVMC_GC_MEASURE_WORKSPACE_H
#define MVMC_GC_MEASURE_WORKSPACE_H

#include "gc_size.h"
#include "global.h"
#include "locgrn_gc.h"
#include "workspace.h"

/* Both GC measurements apply strings of up to maxN one-body operators. */
typedef struct {
  int maxN, small, twiceMax, vec;
} GCMeasurePlan;

static inline GCMeasurePlan requestGCMeasureWorkspace(int order) {
  const int maxN = order > 2 ? order : 2;
  const size_t maxNSize = (size_t)maxN;
  const size_t twiceMax = GCCheckedMulSize(2, (size_t)maxN);
  const size_t small = GCCheckedMulSize(twiceMax, twiceMax);
  const size_t vec =
      GCCheckedMulSize(maxNSize, (size_t)NsizeMax);
  size_t ints = (size_t)NsizeMax;
  size_t complexes = (size_t)NQPFull;
  ints = GCCheckedAddSize(ints,
                          GCCheckedMulSize(2, (size_t)Nsite2));
  ints = GCCheckedAddSize(ints, (size_t)NProj);
  ints = GCCheckedAddSize(ints, GCCheckedMulSize(5, (size_t)maxN));
  complexes = GCCheckedAddSize(
      complexes,
      GCCheckedMulSize(GCCheckedAddSize(maxNSize, 1),
                       (size_t)NsizeMax));
  complexes = GCCheckedAddSize(complexes, GCCheckedMulSize(2, small));
  GCMeasurePlan plan = {
      maxN, GCCheckedSizeToInt(small, "GC measurement small matrix"),
      GCCheckedSizeToInt(twiceMax, "GC measurement Pfaffian integer work"),
      GCCheckedSizeToInt(vec, "GC measurement vector workspace")};
  RequestWorkSpaceThreadInt(GCCheckedSizeToInt(ints, "GC measurement integer workspace"));
  RequestWorkSpaceThreadComplex(GCCheckedSizeToInt(complexes, "GC measurement complex workspace"));
  RequestWorkSpaceThreadDouble(plan.small);
  return plan;
}

static inline GCGreenScratch gcMeasureWorker(GCMeasurePlan plan,
    const int *eleIdx, const int *eleCfg, const int *eleNum,
    int **idxCopy, int **cfgCopy, int **numCopy) {
  int *myEleIdx = *idxCopy = GetWorkSpaceThreadInt(NsizeMax);
  int *myEleCfg = *cfgCopy = GetWorkSpaceThreadInt(Nsite2);
  int *myEleNum = *numCopy = GetWorkSpaceThreadInt(Nsite2);
  GCGreenScratch scratch;
  scratch.maxN = plan.maxN;
  scratch.pfLWork = plan.small;
  scratch.projCntNew = GetWorkSpaceThreadInt(NProj);
  scratch.rsi = GetWorkSpaceThreadInt(plan.maxN);
  scratch.rsj = GetWorkSpaceThreadInt(plan.maxN);
  scratch.msa = GetWorkSpaceThreadInt(plan.maxN);
  scratch.pfIWork = GetWorkSpaceThreadInt(plan.twiceMax);
  scratch.pfMNew = GetWorkSpaceThreadComplex(NQPFull);
  scratch.vec = GetWorkSpaceThreadComplex(plan.vec);
  scratch.w = GetWorkSpaceThreadComplex(NsizeMax);
  scratch.smallMat = GetWorkSpaceThreadComplex(plan.small);
  scratch.pfWork = GetWorkSpaceThreadComplex(plan.small);
  scratch.pfRWork = GetWorkSpaceThreadDouble(plan.small);
  for (int idx = 0; idx < NsizeMax; idx++) myEleIdx[idx] = eleIdx[idx];
  for (int idx = 0; idx < Nsite2; idx++) {
    myEleCfg[idx] = eleCfg[idx];
    myEleNum[idx] = eleNum[idx];
  }
  return scratch;
}

static inline void releaseGCMeasureWorkspace(void) {
  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadComplex();
  ReleaseWorkSpaceThreadDouble();
}
#endif
