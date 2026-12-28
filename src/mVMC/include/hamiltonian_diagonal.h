/*
mVMC - A numerical solver package for a wide range of quantum lattice models
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.
*/
#ifndef MVMC_HAMILTONIAN_DIAGONAL_H
#define MVMC_HAMILTONIAN_DIAGONAL_H

#include "global.h"
#include "workspace.h"
#include "backflow_nbody.h"

/* Hops mutate the worker's private configuration. Spin and inverse site
 * maps are needed only by the paths that update them explicitly. */
static inline void hamiltonianCopyState(int *myEleIdx, const int *eleIdx,
                                        int *myEleNum, const int *eleNum,
                                        int *myEleSpn, const int *eleSpn,
                                        int *myEleCfg, const int *eleCfg) {
  #pragma loop noalias
  for (int idx=0;idx<Nsize;idx++) myEleIdx[idx] = eleIdx[idx];
  if (myEleSpn) {
    #pragma loop noalias
    for (int idx=0;idx<Nsize;idx++) myEleSpn[idx] = eleSpn[idx];
  }
  #pragma loop noalias
  for (int idx=0;idx<Nsite2;idx++) myEleNum[idx] = eleNum[idx];
  if (myEleCfg) {
    #pragma loop noalias
    for (int idx=0;idx<Nsite2;idx++) myEleCfg[idx] = eleCfg[idx];
  }
}

/* Bind the common prefix of each non-BackFlow worker's integer buffer. */
static inline void hamiltonianThreadState(const int *eleIdx, const int *eleNum, const int *eleSpn,
                                          int **idx, int **num, int **spn, int **proj) {
  *idx = GetWorkSpaceThreadInt(Nsize);
  if (spn) *spn = GetWorkSpaceThreadInt(Nsize);
  *num = GetWorkSpaceThreadInt(Nsite2);
  *proj = GetWorkSpaceThreadInt(NProj);
  hamiltonianCopyState(*idx, eleIdx, *num, eleNum, spn ? *spn : NULL, eleSpn, NULL, NULL);
}

typedef struct {
  int ri, s, rj, t;
} HamiltonianTransfer;

static inline HamiltonianTransfer hamiltonianTransfer(int idx) {
  const int *row = Transfer[idx];
  return (HamiltonianTransfer){row[0], row[1], row[2], row[3]};
}

static inline int hamiltonianNBodyIndices(int idx, int *rsi, int *rsj) {
  const int count = NBodyInterAllN[idx], offset = NBodyInterAllOffset[idx];
  for (int k = 0; k < count; ++k) {
    const int *row = NBodyInterAllIdx[offset+k];
    rsi[k] = row[0] + row[1]*Nsite;
    rsj[k] = row[2] + row[3]*Nsite;
  }
  return count;
}

static inline void releaseComplexHamiltonian(int needRealWork) {
  ReleaseWorkSpaceThreadInt();
  ReleaseWorkSpaceThreadComplex();
  if (needRealWork) ReleaseWorkSpaceThreadDouble();
}

static inline int addBFNBodyEnergy(double complex *energy, int idx, const BFNBodyResult *result) {
  if (result->status != BF_NBODY_OK && result->status != BF_NBODY_PHYSICAL_ZERO) return 0;
  *energy += ParaNBodyInterAll[idx] * result->value;
  return 1;
}

typedef struct {
  int *rsi, *rsj;
  double *work;
} HamiltonianNBodyWork;

static inline HamiltonianNBodyWork hamiltonianNBodyWork(int maxOrder, int needRealWork) {
  HamiltonianNBodyWork w;
  w.rsi = GetWorkSpaceThreadInt(maxOrder);
  w.rsj = GetWorkSpaceThreadInt(maxOrder);
  w.work = needRealWork ? GetWorkSpaceThreadDouble(LapackLWork) : NULL;
  return w;
}

#define MVMC_HAMILTONIAN_FINISH(total, energy, green, w, ...) do { \
    _Pragma("omp for schedule(dynamic) nowait")                         \
    for (int idx = 0; idx < NNBodyInterAll; ++idx) {                    \
      const int count = hamiltonianNBodyIndices(idx, w.rsi, w.rsj);      \
      const double complex value = green(count, w.rsi, w.rsj, __VA_ARGS__, w.work); \
      energy += ParaNBodyInterAll[idx] * value;                         \
    }                                                                   \
    _Pragma("omp master")                                               \
    { StopTimer(72); }                                                  \
    total += energy;                                                    \
  } while (0)

/* Let the caller handle failures according to its serial or team policy. */
#define MVMC_BF_NBODY_TERM(result, idx, scratch, green, ...) do {                  \
    scratch.termIndex = idx;                                                      \
    const int count = hamiltonianNBodyIndices(idx, scratch.inputRsi, scratch.inputRsj); \
    result = green(count, scratch.inputRsi, scratch.inputRsj, __VA_ARGS__, &scratch); \
  } while (0)

/* Keep the exchange temporary in the precision of the original path.
 * Its two Green functions must be evaluated in sequence. */
#define MVMC_HAMILTONIAN_PAIRS(threaded, energy, scalar, green, ...) do { \
    MVMC_HAMILTONIAN_TERMS(threaded, NPairHopping, "omp for schedule(dynamic) nowait", \
      const int i = PairHopping[idx][0], j = PairHopping[idx][1];        \
      energy += ParaPairHopping[idx] * green(i,j,i,j,0,1,__VA_ARGS__);   \
    );                                                                   \
    MVMC_HAMILTONIAN_TERMS(threaded, NExchangeCoupling, "omp for schedule(dynamic) nowait", \
      const int i = ExchangeCoupling[idx][0], j = ExchangeCoupling[idx][1]; \
      scalar exchange = green(i,j,j,i,0,1,__VA_ARGS__);                  \
      exchange += green(i,j,j,i,1,0,__VA_ARGS__);                        \
      energy += ParaExchangeCoupling[idx] * exchange;                     \
    );                                                                   \
  } while (0)

#define MVMC_FIXED_INTERALL(threaded, energy, green, ...) \
  MVMC_HAMILTONIAN_TERMS(threaded, NInterAll, "omp for schedule(dynamic) nowait", \
    const int *r = InterAll[idx]; \
    energy += ParaInterAll[idx] * green(r[0],r[2],r[4],r[6],r[3],r[7],__VA_ARGS__); \
  )

#define MVMC_FIXED_TWO_BODY(energy, scalar, green, ...) do {                 \
    MVMC_HAMILTONIAN_PAIRS(1, energy, scalar, green, __VA_ARGS__);           \
    MVMC_FIXED_INTERALL(1, energy, green, __VA_ARGS__);                      \
  } while (0)

/* The spin-changing case requires the second spin index. Keep the
 * accumulator and Green function return type of the calling path. */
#define MVMC_FSZ_ENERGY(energy, scalar, num, same, flip, pair, spinPair, ...) do { \
    energy = hamiltonianStart(num, 1, 0);                              \
    _Pragma("omp for schedule(dynamic) nowait")                        \
    for (int idx = 0; idx < NTransfer; ++idx) {                        \
      const HamiltonianTransfer h = hamiltonianTransfer(idx);          \
      if (h.s == h.t) {                                               \
        energy -= ParaTransfer[idx] * same(h.ri,h.rj,h.s,__VA_ARGS__); \
      } else {                                                         \
        energy -= ParaTransfer[idx] * flip(h.ri,h.rj,h.s,h.t,__VA_ARGS__); \
      }                                                                \
    }                                                                  \
    _Pragma("omp master")                                              \
    { StopTimer(71); StartTimer(72); }                                 \
    MVMC_HAMILTONIAN_PAIRS(1, energy, scalar, pair, __VA_ARGS__);      \
    _Pragma("omp for schedule(dynamic) nowait")                        \
    for (int idx = 0; idx < NInterAll; ++idx) {                        \
      const int *r = InterAll[idx];                                    \
      if (r[1] == r[3] && r[5] == r[7]) {                              \
        energy += ParaInterAll[idx] * pair(r[0],r[2],r[4],r[6],r[1],r[5],__VA_ARGS__); \
      } else {                                                         \
        energy += ParaInterAll[idx] * spinPair(r[0],r[2],r[4],r[6],r[1],r[3],r[5],r[7],__VA_ARGS__); \
      }                                                                \
    }                                                                  \
  } while (0)

/* A serialized OpenMP region still dispatches work. Share each term
 * definition between a plain loop and a loop within an existing team. */
#define MVMC_HAMILTONIAN_TERMS(threaded, count, directive, ...) do { \
    if (threaded) {                                                  \
      _Pragma(directive)                                             \
      for (int idx = 0; idx < (count); ++idx) { __VA_ARGS__ }        \
    } else {                                                         \
      for (int idx = 0; idx < (count); ++idx) { __VA_ARGS__ }        \
    }                                                                \
  } while (0)

typedef enum {
  MVMC_DIAGONAL_SERIAL,
  MVMC_DIAGONAL_NOWAIT,
  MVMC_DIAGONAL_BARRIER
} HamiltonianDiagonalMode;

/* Lanczos and grand-canonical workers synchronize after each interaction. */
#define MVMC_DIAGONAL_TERMS(count, ...) do {                              \
    MVMC_HAMILTONIAN_TERMS(mode != MVMC_DIAGONAL_SERIAL, count,          \
                           "omp for nowait", __VA_ARGS__);                 \
    if (mode == MVMC_DIAGONAL_BARRIER) { _Pragma("omp barrier") }         \
  } while (0)

/* Number operators and all three couplings are real in every sector.
 * Return the worker's partial sum so subsequent terms keep accumulating
 * in order, with a single reduction at the caller's original boundary. */
static inline double hamiltonianDiagonal(const int *eleNum,
                                         HamiltonianDiagonalMode mode, int trace) {
  const int *n0 = eleNum;
  const int *n1 = eleNum + Nsite;
  double energy = 0.0;

#ifdef _DEBUG
  if (trace) printf("    Debug: CoulombIntra\n");
#else
  (void)trace;
#endif
  MVMC_DIAGONAL_TERMS(NCoulombIntra,
    const int ri = CoulombIntra[idx];
    energy += ParaCoulombIntra[idx] * n0[ri] * n1[ri];
  );

#ifdef _DEBUG
  if (trace) printf("    Debug: CoulombInter\n");
#endif
  MVMC_DIAGONAL_TERMS(NCoulombInter,
    const int ri = CoulombInter[idx][0];
    const int rj = CoulombInter[idx][1];
    energy += ParaCoulombInter[idx] * (n0[ri]+n1[ri]) * (n0[rj]+n1[rj]);
  );

#ifdef _DEBUG
  if (trace) printf("    Debug: HundCoupling\n");
#endif
  MVMC_DIAGONAL_TERMS(NHundCoupling,
    const int ri = HundCoupling[idx][0];
    const int rj = HundCoupling[idx][1];
    energy -= ParaHundCoupling[idx] * (n0[ri]*n0[rj] + n1[ri]*n1[rj]);
  );
  return energy;
}

#undef MVMC_DIAGONAL_TERMS

/* Canonical workers finish all private snapshots before timing the
 * diagonal and transfer terms. The timers belong to the primary thread. */
static inline double hamiltonianStart(const int *eleNum, int threaded, int trace) {
  if (threaded) {
    #pragma omp barrier
  }
  const int master = !threaded || omp_get_thread_num() == 0;
  if (master) StartTimer(70);
  const double energy = hamiltonianDiagonal(eleNum,
      threaded ? MVMC_DIAGONAL_NOWAIT : MVMC_DIAGONAL_SERIAL, trace && master);
  if (master) {
    StopTimer(70);
    StartTimer(71);
  }
  return energy;
}

#endif
