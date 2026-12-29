/*
mVMC - A numerical solver package for a wide range of quantum lattice models based on many-variable Variational Monte Carlo method
Copyright (C) 2016 The University of Tokyo, All rights reserved.

This program is developed based on the mVMC-mini program
(https://github.com/fiber-miniapp/mVMC-mini)
which follows "The BSD 3-Clause License".

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details. 

You should have received a copy of the GNU General Public License 
along with this program. If not, see http://www.gnu.org/licenses/. 
*/
/*-------------------------------------------------------------
 * Variational Monte Carlo
 * calculate Hamiltonian
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include <limits.h>
#include "calham.h"
#include "canonical_config.h"
#include "gc_size.h"
#include "hamiltonian_diagonal.h"
#include "mvmc_options.h"
#include "projection.h"

#pragma once

double complex CalculateHamiltonian1(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt);
double complex CalculateHamiltonian2(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt);

double CalculateDoubleOccupation(int *eleIdx, const int *eleCfg,
                                 int *eleNum, const int *eleProjCnt) {
  const int *n0 = eleNum;
  const int *n1 = eleNum + Nsite;
  double db=0.0;
  int ri;

#pragma omp master
  {StartTimer(70);}

  /* CoulombIntra */
#pragma omp parallel for private(ri) reduction(+:db)
  for(ri=0;ri<Nsite;ri++) {
    db += (double)(n0[ri] * n1[ri]);
  }

#pragma omp master
  {StopTimer(70);}

  return db;
}

typedef enum {
  FIXED_SZ_REAL,
  FIXED_SZ_COMPLEX,
  FIXED_SZ_TRANSFER_ONLY,
  FIXED_SZ_PAIR_ONLY
} FixedSzHamiltonianMode;

#ifdef MVMC_CUDA_HOPS
#include "hop_batch.h"

/* Prepare only genuine, sector-preserving transfers. The ordinary Green
 * function still owns occupations, correlations and cancellation repair. */
static const HopBatch *prepareTransfers(HopBatch *b, const int *idx,
                                        const int *cfg, const int *num) {
  if (!b->phase) return NULL;
  if (!b->target) {
    ++b->skipped;
    return NULL;
  }
  for (int q = 0; q < NQPFull; ++q) {
    if (!isnormal(PfM_real[q])) {
      ++b->skipped;
      return NULL;
    }
  }
  int count = 0;
  for (int k = 0; k < NTransfer; ++k) {
    const HamiltonianTransfer hop = hamiltonianTransfer(k);
    const int dest = hop.ri + hop.t * Nsite, from = hop.rj + hop.t * Nsite;
    b->slot[k] = -1;
    if (num[dest] || !num[from] ||
        !IsSectorPreserved_1hopPre(hop.ri, hop.rj, hop.t, num)) continue;
    b->slot[k] = count;
    b->target[count++] = (HopTarget){cfg[from] + hop.t * Ne, dest};
  }
  if (!count) {
    ++b->skipped;
    return NULL;
  }
  return applyHops(b, idx, count) ? b : NULL;
}

#else
typedef struct HopBatch HopBatch;
#endif

typedef struct {
  FixedSzHamiltonianMode mode;
  double complex ip;
  const int *eleIdx, *eleCfg, *eleProjCnt;
  const double complex *rbmCnt;
  const double *field;
  int maskWords, rbmSize, bufferSize, nBodyOrder;
  double *terms;
  const HopBatch *products;
} FixedSzHamiltonianInput;

static inline void selectTransfer(ProjectionTransfer *transfer, const HopBatch *b, int k) {
#ifdef MVMC_CUDA_HOPS
  transfer->ratios = b && b->slot[k] >= 0 ? b->result + (size_t)b->slot[k] * NQPFull : NULL;
#else
  (void)transfer; (void)b; (void)k;
#endif
}

/* Each worker owns its configuration, proposed counts and change mask.
 * Accumulate directly onto the diagonal in the original transfer order. */
static inline double complex hamiltonianTransferSum(
    double complex energy, const FixedSzHamiltonianInput *input, int threaded,
    int *eleIdx, int *eleNum, int *projCntNew, double complex *rbmCntNew,
    double *buffer, double complex *zbuffer) {
  ProjectionTransfer transfer = {
      .field = input->field,
      .changed = input->maskWords ? (unsigned *)GetWorkSpaceThreadInt(input->maskWords) : NULL};
  MVMC_HAMILTONIAN_TERMS(threaded, NTransfer, "omp for schedule(dynamic) nowait",
    const HamiltonianTransfer hop = hamiltonianTransfer(idx);
    selectTransfer(&transfer, input->products, idx);
    const double complex value = fixedSzGreenShort(
        (FixedSzHop){hop.ri, hop.rj, hop.t}, NULL, input->ip, eleIdx, input->eleCfg,
        eleNum, input->eleProjCnt, projCntNew, input->rbmCnt, rbmCntNew,
        buffer, zbuffer, NULL, &transfer);
    const double complex term = buffer ? creal(ParaTransfer[idx]) * creal(value) : ParaTransfer[idx] * value;
    if (input->terms) input->terms[idx] = creal(term);
    else energy -= term;
  );
  return energy;
}

static double complex fixedSzHamiltonianWorker(const int *eleNum,
                                              const FixedSzHamiltonianInput *input,
                                              int threaded) {
  if (!input)
    return hamiltonianDiagonal(eleNum, threaded ? MVMC_DIAGONAL_BARRIER : MVMC_DIAGONAL_SERIAL, 0);

  const int master = !threaded || omp_get_thread_num() == 0;
  const int real = input->mode == FIXED_SZ_REAL;
  int *idxCopy, *numCopy, *nextProj;
  hamiltonianThreadState(input->eleIdx, eleNum, NULL, &idxCopy, &numCopy, NULL, &nextProj);
  double complex *nextRbm = input->rbmSize ? GetWorkSpaceThreadComplex(input->rbmSize) : NULL;
  double *buffer = real ? GetWorkSpaceThreadDouble(input->bufferSize) : NULL;
  double complex *zbuffer = real ? NULL : GetWorkSpaceThreadComplex(input->bufferSize);
  const double complex ip = input->ip;
  const int *cfg = input->eleCfg, *proj = input->eleProjCnt;
  const double complex *rbm = input->rbmCnt;
  double complex energy = 0.0;
  if (input->mode == FIXED_SZ_PAIR_ONLY) {
    /* Retain the real exchange temporary and real result of the Lanczos helper. */
    MVMC_FIXED_TWO_BODY_TERMS(threaded, energy, double, GreenFunc2,
        ip, idxCopy, cfg, numCopy, proj, nextProj, rbm, nextRbm, zbuffer);
    return creal(energy);
  }

  const int transferOnly = input->mode == FIXED_SZ_TRANSFER_ONLY || input->terms;
  if (!transferOnly) energy = hamiltonianStart(eleNum, threaded, real);
  energy = hamiltonianTransferSum(energy, input, threaded, idxCopy, numCopy,
                                  nextProj, nextRbm, buffer, zbuffer);
  if (transferOnly) return energy;

  if (master) {
    StopTimer(71);
    StartTimer(72);
  }
  if (real) {
    double value = creal(energy);
    MVMC_FIXED_TWO_BODY_TERMS(threaded, value, double, GreenFunc2_real,
        creal(ip), idxCopy, cfg, numCopy, proj, nextProj, rbm, nextRbm, buffer);
    energy = value;
  } else {
    MVMC_FIXED_TWO_BODY_TERMS(threaded, energy, double complex, GreenFunc2,
        ip, idxCopy, cfg, numCopy, proj, nextProj, rbm, nextRbm, zbuffer);
    if (input->nBodyOrder) {
      HamiltonianNBodyWork work = hamiltonianNBodyWork(input->nBodyOrder, input->nBodyOrder > 2);
      MVMC_HAMILTONIAN_NBODY(threaded, energy, GreenFuncN, work,
          ip, idxCopy, cfg, numCopy, proj, rbm, nextRbm, zbuffer, nextProj);
    }
  }
  if (master) StopTimer(72);
  return energy;
}

static double complex fixedSzHamiltonianSum(const int *eleNum,
                                           const FixedSzHamiltonianInput *input) {
  if (NThread == 1) return fixedSzHamiltonianWorker(eleNum, input, 0);
  double complex energy = 0.0;
  #pragma omp parallel default(shared) reduction(+:energy)
  {
    energy += fixedSzHamiltonianWorker(eleNum, input, 1);
  }
  return energy;
}

static double complex fixedSzHamiltonian(FixedSzHamiltonianMode mode, double complex ip,
                                        const int *eleIdx, const int *eleCfg,
                                        const int *eleNum, const int *eleProjCnt,
                                        const double complex *rbmCnt,
                                        const HopBatch *products) {
  const int real = mode == FIXED_SZ_REAL;
  const int nBody = mode == FIXED_SZ_COMPLEX && NNBodyInterAll > 0;
  const int order = mode == FIXED_SZ_TRANSFER_ONLY ? 0 :
      (nBody && NBodyInterAllMaxN > 2 ? NBodyInterAllMaxN : 2);
  const int nBodyOrder = nBody ? order : 0;
  const int useRbm = real ? rbmCnt != NULL : mode == FIXED_SZ_COMPLEX && FlagRBM;
  const int rbmSize = useRbm ? GCCheckedSizeToInt(
      GCCheckedAddSize(NRBM_PhysLayerIdx, Nneuron), "Hamiltonian RBM counts") : 0;
  const int bufferSize = GCCheckedSizeToInt(
      GCCheckedAddSize(NQPFull, GCCheckedMulSize(order, Nsize)), "Hamiltonian Green function");

  /* Reserve the optional mask only if the full integer workspace, including
   * both N-body index lists, fits the thread allocator. Dense updates remain
   * available for all inputs. Check the projector parameters once per state. */
  const int base = GCCheckedSizeToInt(
      GCCheckedAddSize(GCCheckedAddSize(Nsize, Nsite2),
                       GCCheckedAddSize(NProj, GCCheckedMulSize(2, nBodyOrder))),
      "Hamiltonian integer workspace");
  const int hasTransfers = mode != FIXED_SZ_PAIR_ONLY && NTransfer;
  const int tryField = hasTransfers && (real || mode == FIXED_SZ_COMPLEX) &&
      ordinaryCanonical(1) && !useRbm && WorkSpaceDoubleNow == WorkSpaceDouble &&
      mvmcOptionEnabled("MVMC_FIXED_FIELD");
  int fieldSize = 0;
  const int needed = hasTransfers ? projectionTransferPlan(tryField ? &fieldSize : NULL) : 0;
  /* Borrow the unoccupied serial workspace until all transfer workers join.
   * Each worker still has separate proposed counts for multi-hop terms. */
  double *field = NULL;
  if (fieldSize) {
    RequestWorkSpaceDouble(fieldSize);
    if (WorkSpaceDouble) {
      field = GetWorkSpaceDouble(fieldSize);
      projectJastrow(NULL, field, eleNum);
    }
  }
  const int maskWords = !field && needed <= INT_MAX - base ? needed : 0;
  const int complexSize = GCCheckedSizeToInt(
      GCCheckedAddSize(rbmSize, real ? 0 : bufferSize), "Hamiltonian complex workspace");
  const int realSize = real ? bufferSize : (nBodyOrder > 2 ? LapackLWork : 0);
  RequestWorkSpaceThreadInt(base + maskWords);
  if (realSize) RequestWorkSpaceThreadDouble(realSize);
  if (complexSize) RequestWorkSpaceThreadComplex(complexSize);

  FixedSzHamiltonianInput input = {
      mode, ip, eleIdx, eleCfg, eleProjCnt, rbmCnt, field, maskWords, rbmSize, bufferSize, nBodyOrder, NULL, products};
  /* A dynamically scheduled reduction can perturb the next SR state.
   * For real diagonal-plus-transfer Hamiltonians, let workers evaluate
   * distinct hops and add them to the serial diagonal in input order. */
  double complex energy;
  if (real && NThread > 1 && NVMCCalMode == 0 && NTransfer > 0 &&
      !NPairHopping && !NExchangeCoupling && !NInterAll && !NNBodyInterAll &&
      mvmcOptionEnabled("MVMC_SR_FIXED_SUM")) {
    input.terms = GCCheckedMalloc(GCCheckedMulSize(NTransfer, sizeof(*input.terms)),
                                  "SR transfer terms");
    energy = hamiltonianStart(eleNum, 0, 1);
    fixedSzHamiltonianSum(eleNum, &input);
    for (int i = 0; i < NTransfer; ++i) energy -= input.terms[i];
    StopTimer(71);
    free(input.terms);
  } else {
    energy = fixedSzHamiltonianSum(eleNum, &input);
  }

  ReleaseWorkSpaceThreadInt();
  if (realSize) ReleaseWorkSpaceThreadDouble();
  if (complexSize) ReleaseWorkSpaceThreadComplex();
  if (field) ReleaseWorkSpaceDouble();
  return energy;
}

double complex CalculateHamiltonian(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt, const double complex *rbmCnt) {
  return fixedSzHamiltonian(FIXED_SZ_COMPLEX, ip, eleIdx, eleCfg, eleNum, eleProjCnt, rbmCnt, NULL);
}

/* Lanczos also uses the diagonal, transfer and two-body contributions separately. */
double complex CalculateHamiltonian0(const int *eleNum) {
  return fixedSzHamiltonianSum(eleNum, NULL);
}

double complex CalculateHamiltonian1(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt) {
  return fixedSzHamiltonian(FIXED_SZ_TRANSFER_ONLY, ip, eleIdx, eleCfg, eleNum, eleProjCnt, NULL, NULL);
}

double complex CalculateHamiltonian2(const double complex ip, int *eleIdx, const int *eleCfg,
                             int *eleNum, const int *eleProjCnt) {
  return fixedSzHamiltonian(FIXED_SZ_PAIR_ONLY, ip, eleIdx, eleCfg, eleNum, eleProjCnt, NULL, NULL);
}
