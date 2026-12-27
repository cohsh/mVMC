/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/

#include <complex.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/gc_antiparallel.h"
#include "include/global.h"
#include "include/locgrn_gc.h"
#include "include/matrix_gc.h"
#include "include/projection.h"
#include "include/qp.h"
#include "include/slater.h"
#include "include/vmccal.h"

#ifndef _SRC_VMCCAL_GC
#define _SRC_VMCCAL_GC

static void GCMeasurementAbort(const char *what, const int rank,
                               const int sample, MPI_Comm comm) {
  fprintf(stderr, "Error: GC measurement rank:%d sample:%d %s.\n", rank,
          sample, what);
  MPI_Abort(comm, EXIT_FAILURE);
}

#ifdef MVMC_ENABLE_FAULT_INJECTION
static int GCMeasureFaultActive(const char *kind, const int sample,
                                const int ncur) {
  const char *spec = getenv("MVMC_GC_FAULT_MEASURE");
  char name[32];
  int target = -1;
  int targetRank = -1;
  int worldRank = 0;
  if (spec == NULL || *spec == '\0') return 0;
  if (sscanf(spec, "%31[a-z_]:%d:rank=%d", name, &target, &targetRank) < 2)
    return 0;
  MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);
  if (strcmp(name, kind) != 0 || target != sample ||
      (targetRank >= 0 && targetRank != worldRank))
    return 0;
  fprintf(stderr,
          "GC fault injected: kind=%s world_rank=%d sample=%d ncur=%d\n",
          kind, worldRank, sample, ncur);
  fflush(stderr);
  return 1;
}
#endif

void VMCMainCalGC(MPI_Comm comm_parent, MPI_Comm comm) {
  int sample;
  double w = 0.0;
  double complex e = 0.0;
  const int anti = GCAntiEnabled(FlagGrandCanonical, iFlgOrbitalGeneral);
  MeasurementBatch batch = beginMeasurement(comm_parent, comm, NULL);
  const int rank = batch.rank;
  for (sample = batch.start; sample < batch.end; ++sample) {
    const int ncur = EleNumSample[sample];
    MeasurementSample s = measurementSample(sample);
    double complex ip;
    double x;
    double sz;
    int info;
#ifdef MVMC_ENABLE_FAULT_INJECTION
    const int injectRebuild =
        GCMeasureFaultActive("rebuild_nonfinite", sample, ncur);
#endif

    if (anti && !GCAntiValidateConfig(s.idx, s.cfg, s.num, Nsite, ncur)) {
      GCMeasurementAbort("is not a consistent Sz=0 configuration", rank,
                         sample, comm);
    }
#ifdef MVMC_ENABLE_FAULT_INJECTION
    if (injectRebuild && ncur >= 2) {
      SlaterElm[(size_t)s.idx[0] * (size_t)Nsite2 +
                (size_t)s.idx[1]] = NAN;
      SlaterElm[(size_t)s.idx[1] * (size_t)Nsite2 +
                (size_t)s.idx[0]] = NAN;
    }
#endif
    StartTimer(40);
    info = CalculateMAllGC_fcmp(ncur, s.idx, 0, NQPFull);
    StopTimer(40);
    if (info != GC_MALL_OK) {
      GCMeasurementAbort("failed the matrix rebuild", rank, sample, comm);
    }
#ifdef MVMC_ENABLE_FAULT_INJECTION
    if (injectRebuild && ncur < 2) PfM[0] = NAN;
    if (GCMeasureFaultActive("zero_ip", sample, ncur)) {
      int qp;
      for (qp = 0; qp < NQPFull; qp++) PfM[qp] = 0.0;
    }
#endif
    ip = CalculateIPGC_fcmp(PfM, ncur, s.num, 0, NQPFull, MPI_COMM_SELF);
    if (!finite_complex(ip) || cabs(ip) == 0.0) {
      GCMeasurementAbort("has a zero or nonfinite amplitude", rank, sample,
                         comm);
    }
    x = LogProjVal(s.proj);
    w = measurementWeight(sample, ip, x, NULL);
    if (!isfinite(w)) {
      GCMeasurementAbort("has a nonfinite reweight factor", rank, sample,
                         comm);
    }

    StartTimer(41);
    e = CalculateHamiltonianGC(ip, ncur, s.idx, s.cfg, s.num,
                               s.proj);
    sz = CalculateSzGC(s.num);
    StopTimer(41);
    if (!finite_complex(e)) {
      GCMeasurementAbort("has a nonfinite local energy", rank, sample,
                         comm);
    }

    accumulateMeasurement(&batch, sample, &s, ip, w, e);
    Sztot += w * sz;
    Sztot2 += w * sz * sz;
    Ntot += w * (double)ncur;
    Ntot2 += w * (double)ncur * (double)ncur;

    if (NVMCCalMode == 1) {
      StartTimer(42);
      CalculateGreenFuncGC(w, ip, ncur, s.idx, s.cfg, s.num,
                           s.proj);
      StopTimer(42);
    }
  }

  finishMeasurement(&batch, comm_parent);
}

#endif
