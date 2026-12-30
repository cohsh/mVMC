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
 * make sample
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#include "vmcmake_real.h"
#ifndef _SRC_VMCMAKE_REAL
#define _SRC_VMCMAKE_REAL

#include "global.h"
#include "metropolis.h"
#include "slater.h"
#include "matrix.h"
#include "pfupdate_real.h"
#include "qp_real.h"
#include "splitloop.h"
#include "vmcmake.h"
#include "rbm.h"
#include "near_zero_guide.h"

#ifdef _pf_block_update
// Block-update extension.
#include "../pfupdates/pf_interface.h"
#endif

/* Log of the square-root sampling weight without the correlation factor:
 * log|<phi|L|x>| in the legacy path, or
 * log max(|P|, sqrt(eps) A) with the near-zero guide. */
static double logSamplingWeightPf_real(double *const pfM, const int qpStart,
                                       const int qpEnd, MPI_Comm comm) {
  if (FlagLanczosGuide) {
    NearZeroGuide guide;
    if (NearZeroGuideEvaluate(QPFullWeight, pfM, qpStart, qpEnd,
                              LanczosGuideSqrtEps, comm, &guide) != 0) {
      fprintf(stderr,
              "Error: near-zero guide evaluation failed in "
              "VMCMakeSample_real.\n");
      MPI_Abort(comm, EXIT_FAILURE);
    }
    return guide.log_guide;
  }
  return CalculateLogIP_real(pfM, qpStart, qpEnd, comm);
}

/* Fixed-Sz sampling shares one sequence of proposals, acceptance decisions
 * and rollbacks for real and complex orbitals. Only the real Lanczos path
 * uses a guide or post-acceptance repair. */
static double complex CanonicalLog(const CanonicalProposal *p, int candidate) {
  return p->real_mode
      ? logSamplingWeightPf_real(candidate ? p->pf_real : PfM_real,
                                  p->start, p->end, p->comm)
      : CalculateLogIP_fcmp(candidate ? p->pf_complex : PfM,
                            p->start, p->end, p->comm);
}

static void CanonicalFailure(const char *stage) {
  fprintf(stderr, "Error: invalid canonical amplitude during %s.\n", stage);
  MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
}

static void FreeCanonicalBlocks(CanonicalProposal *p) {
#ifdef _pf_block_update
  if (p->updator) {
    ReleaseSamplerBlocks(p->end - p->start, p->real_mode, p->updator);
    free(p->updator);
    p->updator = NULL;
  }
#else
  (void)p;
#endif
}

/* This operation is local, even when a rank owns only zero components.
 * Never pass a singular inverse to the delayed update backend. */
static int RebuildCanonicalMatrices(CanonicalProposal *p) {
#ifdef MVMC_CUDA_HOPS
  cudaHopsInvalidate(p->hops.gpu);
#endif
  FreeCanonicalBlocks(p);
  const int info = RebuildFixedSz(TmpEleIdx, p->start, p->end, p->real_mode);
  if (info) return info;
  p->fresh = 1;
  p->singular = 0;
  for (int q = 0; q < p->end - p->start; ++q)
    p->singular |= (p->real_mode ? PfM_real[q] : PfM[q]) == 0;
#ifdef _pf_block_update
  /* Selective repair replaces individual inverses after acceptance.
   * A delayed update would still refer to the previous factorization. */
  if (!Sr.enabled && !p->singular && p->end > p->start) {
    p->updator = AllocateSamplerBlocks(p->end - p->start, p->real_mode, 0);
    InitSamplerBlocks(p->start, p->end, p->real_mode, TmpEleSpn, p->updator, 1);
  }
#endif
  return 0;
}

static void StartCanonicalChain(CanonicalProposal *p) {
#ifdef _pf_block_update
  for (int m = 0; m < Nsize; ++m) TmpEleSpn[m] = m >= Ne;
#endif
  for (int attempt = 0; attempt < 100; ++attempt) {
    if (BurnFlag)
      copyFromBurnSample(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt);
    else
      DrawInitialConfiguration(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt);
    const int failed = RebuildCanonicalMatrices(p) != 0;
    int any = failed;
    if (p->size > 1) MPI_Allreduce(&failed, &any, 1, MPI_INT, MPI_MAX, p->comm);
    if (any && RequireCompleteMeasurement()) CanonicalFailure("initial factorization");
    if (!any) {
      p->log_ip = CanonicalLog(p, 0);
      if (finite_complex(p->log_ip)) {
        if (FlagRBM) MakeRBMCnt(TmpRBMCnt, TmpEleNum);
        return;
      }
      /* A projected node carries no probability. A numerical error must
       * never be turned into an implicit restriction of the support. */
      if (creal(p->log_ip) != -INFINITY || !isfinite(cimag(p->log_ip)))
        CanonicalFailure("initial projection");
    }
    BurnFlag = 0;
  }
  CanonicalFailure("initialization after 100 attempts");
}

typedef struct {
  int count, particle[2], spin[2], from[2], to[2];
} CanonicalMove;

/* Use the same two-row update for exchanges and doublon hops. */
static int DrawCanonicalMove(CanonicalMove *move, UpdateType type) {
  int reject = 0;
  int *m = move->particle, *s = move->spin;
  int *from = move->from, *to = move->to;
  if (type == HOPPING || type == SPINHOPPING) {
    move->count = 1;
    (type == HOPPING ? makeCandidate_hopping : makeCandidate_spin_hopping)(
        m, from, to, s, &reject, TmpEleIdx, TmpEleCfg);
  } else if (type == EXCHANGE) {
    move->count = 2;
    makeCandidate_exchange(m, from, to, s, &reject, TmpEleIdx, TmpEleCfg, TmpEleNum);
    if (!reject) {
      s[1] = 1 - s[0];
      from[1] = to[0];
      to[1] = from[0];
      m[1] = TmpEleCfg[from[1] + s[1]*Nsite];
    }
  } else if (type == PAIRHOPPING) {
    move->count = 2;
    makeCandidate_pairhopping(m, m + 1, from, to, &reject, TmpEleIdx, TmpEleCfg);
    if (!reject) {
      s[0] = 0;
      s[1] = 1;
      from[1] = from[0];
      to[1] = to[0];
    }
  } else {
    return 0;
  }
  Counter[2*(move->count-1)]++;
  return !reject;
}

static void ProposeCanonicalMove(CanonicalProposal *p, const CanonicalMove *move) {
  const int *m = move->particle, *s = move->spin;
#ifdef _pf_block_update
  if (p->updator) {
    PushSamplerBlocks(p, m[0] + s[0]*Ne, move->count == 2 ? m[1] + s[1]*Ne : -1);
    return;
  }
#endif
  const int start = p->start, end = p->end;
  if (move->count == 1) {
    if (p->real_mode)
      CalculateNewPfM2_real(m[0], s[0], p->pf_real, TmpEleIdx, start, end);
    else
      CalculateNewPfM2(m[0], s[0], p->pf_complex, TmpEleIdx, start, end);
  } else if (p->real_mode) {
    CalculateNewPfMTwo2_real(m[0], s[0], m[1], s[1], p->pf_real, TmpEleIdx, start, end);
  } else {
    CalculateNewPfMTwo2_fcmp(m[0], s[0], m[1], s[1], p->pf_complex, TmpEleIdx, start, end);
  }
}

static void CommitCanonicalMove(CanonicalProposal *p, const CanonicalMove *move,
                                 int refresh) {
#ifdef MVMC_CUDA_HOPS
  if (p->hops.phase && (refresh || move->count != 1 || !p->hops.target))
    ++p->hops.skipped;
#endif
  if (refresh) {
    if (RebuildCanonicalMatrices(p)) CanonicalFailure("accepted transition");
    return;
  }
  p->fresh = 0;
#ifdef _pf_block_update
  if (p->updator) {
    CommitSamplerBlocks(p);
    return;
  }
#endif
  const int *m = move->particle, *s = move->spin;
#ifdef MVMC_CUDA_HOPS
  if (move->count == 1 && p->hops.target) {
    HopBatch *work = &p->hops;
    const int row = m[0] + s[0] * Ne, site = TmpEleIdx[row] + s[0] * Nsite;
    work->target[0] = (HopTarget){row, site};
    if (applyHops(work, TmpEleIdx, 1)) {
      /* The ratio used for acceptance is not a substitute for the pivot
       * of the inverse product. Commit through the original skew update. */
      for (int q = 0; q < NQPFull; ++q)
        UpdateSingleRow_real(row, site, TmpEleIdx, NULL, q, q,
                             work->result + (size_t)q * Nsize, work->scaled, 1);
      return;
    }
  }
  /* Two-row changes and unsuccessful offloads use the host update. */
  cudaHopsInvalidate(p->hops.gpu);
#endif
  if (move->count == 1)
    (p->real_mode ? UpdateMAll_real : UpdateMAll)(
        m[0], s[0], TmpEleIdx, p->start, p->end);
  else
    (p->real_mode ? UpdateMAllTwo_real : UpdateMAllTwo_fcmp)(
        m[0], s[0], m[1], s[1], move->from[0], move->from[1],
        TmpEleIdx, p->start, p->end);
}

static void AttemptCanonicalMove(CanonicalProposal *p, UpdateType type,
                                 int out, int in, int *accepted) {
  CanonicalMove move;
  StartTimer(31);
  const int valid = DrawCanonicalMove(&move, type);
  if (!valid) {
    StopTimer(31);
    return;
  }
  const int rows = move.count;
  unsigned *changed = rows == 1 ? p->changed : NULL;
  const int timer = rows == 1 ? 60 : 65;
  TimerStart[timer] = advanceTimer(31, 31 + rows);
  for (int i = 0; i < rows; ++i) {
    const int from = move.from[i], to = move.to[i], spin = move.spin[i];
    updateEleConfig(move.particle[i], from, to, spin, TmpEleIdx, TmpEleCfg, TmpEleNum);
    updateProjection(from, to, spin, spin, p->projection,
                     i ? p->projection : TmpEleProjCnt, TmpEleNum, changed);
    if (FlagRBM)
      UpdateRBMCnt(from, to, spin, p->rbm, i ? p->rbm : TmpRBMCnt, TmpEleNum);
  }
  advanceTimer(timer, timer + 1);
  ProposeCanonicalMove(p, &move);
  const int refresh = CheckClassicTransition(TmpEleIdx, p->start, p->end,
      p->real_mode ? p->pf_real : NULL, p->real_mode ? NULL : p->pf_complex);
  advanceTimer(timer + 1, timer + 2);
  double complex next = CanonicalLog(p, 1);
  StopTimer(timer + 2);
  if (RequireCompleteMeasurement() &&
      ((!isfinite(creal(next)) && creal(next) != -INFINITY) || !isfinite(cimag(next))))
    CanonicalFailure("proposal");
  double complex ratio = projectionExponent(p->projection, TmpEleProjCnt, changed);
  if (FlagRBM) {
    /* The RBM reduction may round differently across OpenMP teams.
     * Use one value for the whole chain, preserving one draw per rank. */
    if (p->rank == 0) ratio += LogRBMRatio(p->rbm, TmpRBMCnt);
    if (p->size > 1) MPI_Bcast(&ratio, 1, MPI_DOUBLE_COMPLEX, 0, p->comm);
  }
  if (RequireCompleteMeasurement() && !finite_complex(ratio))
    CanonicalFailure("correlation ratio");
  const double draw = genrand_real2();
  int accept = p->real_mode && type != PAIRHOPPING
      ? SamplerRepairProposal(out, in, rows, creal(p->log_ip), creal(next), creal(ratio), draw)
      : MetropolisAccept(p->log_ip, next, ratio, draw);
  if (!accept) {
#ifdef _pf_block_update
    if (p->updator) PopSamplerBlocks(p, rows);
#endif
    for (int i = rows - 1; i >= 0; --i)
      revertEleConfig(move.particle[i], move.from[i], move.to[i], move.spin[i],
                      TmpEleIdx, TmpEleCfg, TmpEleNum);
  } else {
    if (Sr.enabled) SamplerRepairAcceptPre(p->pf_real);
    StartTimer(timer + 3);
    CommitCanonicalMove(p, &move, refresh);
    StopTimer(timer + 3);
    ++*accepted;
    if (Sr.enabled && SamplerRepairAcceptPost(TmpEleIdx, p->start, p->end)) {
      next = CanonicalLog(p, 0);
      if (!finite_complex(next)) {
        double new_log = creal(next), old_log = creal(p->log_ip);
        accept = SamplerRepairResolveAccepted(TmpEleIdx, TmpEleCfg, TmpEleNum,
            move.particle[0], rows == 2 ? move.particle[1] : -1, move.from[0],
            move.to[0], move.spin[0], rows, p->start, p->end, p->comm, &new_log, &old_log);
        p->log_ip = old_log;
        next = new_log;
        *accepted = 0;
      }
    }
    if (accept) {
      commitProjection(TmpEleProjCnt, p->projection, changed);
      if (FlagRBM)
        for (int i = 0; i < NRBM_PhysLayerIdx + Nneuron; ++i) TmpRBMCnt[i] = p->rbm[i];
      p->log_ip = next;
      if (Sr.logging) Sr.accepts++;
      Counter[2*rows-1]++;
    }
  }
  StopTimer(31 + rows);
}

/* An interval is the only point at which measurement may inspect the
 * chain. Preserve the proposal sequence and refresh counter across visits. */
typedef struct {
  CanonicalProposal state;
  int warmup, accepted;
  int *sites, attempts, inversions;
} CanonicalChain;

static void refreshCanonicalChain(CanonicalChain *chain, int out, int in) {
  CanonicalProposal *p = &chain->state;
  const double before = creal(p->log_ip);
  if (RebuildCanonicalMatrices(p)) CanonicalFailure("chain rebuild");
  p->log_ip = CanonicalLog(p, 0);
  if (Sr.enabled) {
    SamplerRepairCurrent(out, in, 0, before, creal(p->log_ip), "check-after-full-recompute");
    SamplerRepairRequireCurrent(creal(p->log_ip), 0, "abort-full-recompute");
    SamplerRepairRecompute();
  }
  if (!finite_complex(p->log_ip)) CanonicalFailure("chain projection");
  chain->accepted = 0;
}

/* Evaluate both ends by the same direct factorization. A rejected
 * proposal must leave the sampler's inverse and pending updates intact. */
static double complex directChargeLog(CanonicalProposal *p) {
  for (int q = p->start; q < p->end; ++q)
    p->pf_real[q - p->start] = creal(ClassicProposalPfaffian(TmpEleIdx, NULL, q, 1));
  return CanonicalLog(p, 1);
}

static void attemptChargeInversion(CanonicalChain *chain, int out) {
  CanonicalProposal *p = &chain->state;
  int *doubles = chain->sites, *holes = doubles + Ne;
  const int count = chargePairs(doubles, TmpEleNum);
  if (!count) return;
  const double complex old = directChargeLog(p);
  transferPairs(count, doubles, holes, TmpEleIdx, TmpEleCfg, TmpEleNum);
  ++chain->attempts;
  MakeProjCnt(p->projection, TmpEleNum);
  const double complex next = directChargeLog(p);
  const MVMCMetropolisDecision decision = MetropolisLogDecision(
      old, next, LogProjRatio(p->projection, TmpEleProjCnt), 1.0, genrand_real2());
  if (!decision.valid) CanonicalFailure("charge inversion");
  if (decision.accepted) {
    commitProjection(TmpEleProjCnt, p->projection, NULL);
    refreshCanonicalChain(chain, out, -1);
    ++chain->inversions;
  } else {
    transferPairs(count, holes, doubles, TmpEleIdx, TmpEleCfg, TmpEleNum);
  }
}

static void advanceCanonicalChain(CanonicalChain *chain, int out) {
  FOR_EACH_PROPOSAL(in) {
    AttemptCanonicalMove(&chain->state, getUpdateType(NExUpdatePath), out, in, &chain->accepted);
    if (chain->accepted > Nsite) {
      StartTimer(34);
      refreshCanonicalChain(chain, out, in);
      StopTimer(34);
    }
  }
  /* A state-independent mixture with the identity avoids forcing
   * alternation when both configurations have identical weight. */
  if (chain->sites && genrand_real2() < 0.5) attemptChargeInversion(chain, out);
}

static void beginCanonicalChain(CanonicalChain *chain, MPI_Comm comm, int real_mode) {
  CanonicalProposal *p = &chain->state;
  *p = PartitionProjections(comm, real_mode);
  chain->attempts = chain->inversions = 0;
  chain->sites = sampleStorage.invert
      ? GCCheckedMalloc(GCCheckedMulSize(Nsite, sizeof(int)), "charge inversion") : NULL;
  const int count = p->end - p->start;
  if (real_mode)
    p->pf_real = GCCheckedMalloc(GCCheckedMulSize(count, sizeof(*p->pf_real)), "real proposal");
  else
    p->pf_complex = GCCheckedMalloc(GCCheckedMulSize(count, sizeof(*p->pf_complex)), "proposal");
  p->projection = GCCheckedMalloc(GCCheckedMulSize(NProj, sizeof(int)), "proposal counts");
  const int words = projectionTransferWords();
  if (words)
    p->changed = GCCheckedMalloc(GCCheckedMulSize(words, sizeof(*p->changed)), "proposal mask");
  if (FlagRBM)
    p->rbm = GCCheckedMalloc(GCCheckedMulSize(NRBM_PhysLayerIdx + Nneuron, sizeof(*p->rbm)),
                             "proposal RBM");
  StartTimer(30);
  StartCanonicalChain(p);
#ifdef MVMC_CUDA_HOPS
  int eligible = real_mode && p->size == 1 && p->start == 0 && p->end == NQPFull && !Sr.enabled;
#ifdef _pf_block_update
  eligible = 0;
#endif
  p->hops = beginHops(1, eligible);
#endif
  chain->warmup = BeginCanonicalIntervals() - NVMCSample;
  chain->accepted = 0;
  if (Sr.enabled) SamplerRepairRecompute();
  FOR_EACH_INTERVAL(out, chain->warmup) advanceCanonicalChain(chain, out);
}

static void nextCanonicalSample(CanonicalChain *chain, int sample) {
  advanceCanonicalChain(chain, chain->warmup + sample);
  saveCanonicalSample(sample, chain->state.log_ip);
}

static void finishCanonicalChain(CanonicalChain *chain) {
  copyToBurnSample(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt);
  if (FlagRBM) copyToBurnSampleRBM(TmpRBMCnt);
  BurnFlag = 1;
  FreeCanonicalBlocks(&chain->state);
#ifdef MVMC_CUDA_HOPS
  endHops(&chain->state.hops);
#endif
  free(chain->state.pf_real);
  free(chain->state.pf_complex);
  free(chain->state.projection);
  free(chain->state.changed);
  free(chain->state.rbm);
  if (chain->sites) {
    printf("MVMC_CHARGE_INVERSION attempts=%d accepted=%d\n", chain->attempts, chain->inversions);
    free(chain->sites);
  }
}

static void MakeCanonicalSample(MPI_Comm comm, int real_mode) {
  CanonicalChain chain;
  beginCanonicalChain(&chain, comm, real_mode);
  FOR_EACH_INTERVAL(sample, NVMCSample) nextCanonicalSample(&chain, sample);
  finishCanonicalChain(&chain);
}

void VMCMakeSample(MPI_Comm comm) { MakeCanonicalSample(comm, 0); }
void VMCMakeSample_real(MPI_Comm comm) { MakeCanonicalSample(comm, 1); }

#endif
