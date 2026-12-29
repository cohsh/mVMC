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
 * calculate physical quantities
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#ifndef _SRC_VMCCAL
#define _SRC_VMCCAL

#include "finite_complex.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "vmccal.h"
#include "mvmc_options.h"
#include "matrix.h"
#include "calham_real.h"
#include "calham.h"
#include "lslocgrn_real.c"
#include "lslocgrn.c"
#include "lslocgrn_heisenberg.c"
#include "calgrn.c"
#include "physcal_lanczos2.h"
#include "near_zero_guide.h"
#include "lslocgrn_bf.h"
#include "lslocgrn_bf_fsz.h"
#include "lslocgrn_fsz.h"
#include "rbm.h"
#include "slater.h"
#include "work_loop.h"

//#define _DEBUG_VMCCAL
//#define _DEBUG_VMCCAL_DETAIL

void clearPhysQuantity();

void calculateOptTransDiff(double complex *srOptO, const double complex ipAll);
void calculateOO(double complex *srOptOO, double complex *srOptHO, const double complex *srOptO,
                 const double  w, const double complex e, const int srOptSize);
void calculateOO_real(double *srOptOO, double *srOptHO, const double *srOptO,
                 const double w, const double e, const int srOptSize);
static void calculateStoredOO(int start, int count);

void calculateQQQQ_real(double *qqqq, const double *lslq, const double w, const int nLSHam);

void calculateQQQQ(double complex *qqqq, const double complex*lslq, const double w, const int nLSHam);

static void RecordPowerLanczosSupportLSLQSample(
    const double *lslqReal, const double complex *lslqComplex,
    double weight, int parentRank, int sample, MPI_Comm comm) {
  Lanczos2SolveStatus status;
  const size_t offset =
      (size_t)sample * POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH;
  if(AllComplexFlag == 0) {
    const double power[LANCZOS2_POWER_COUNT] = {
        lslqReal[0],lslqReal[1],lslqReal[3],0.0};
    status = RecordPowerLanczosSupportSampleReal(
        PowerLanczosSupportSampleData + offset,power,3,weight);
  }else{
    const double complex power[LANCZOS2_POWER_COUNT] = {
        lslqComplex[0],lslqComplex[1],lslqComplex[3],0.0};
    status = RecordPowerLanczosSupportSampleComplex(
        PowerLanczosSupportSampleData + offset,power,3,weight);
  }
  if(status != LANCZOS2_SOLVE_OK) {
    fprintf(stderr,
            "Error: power-Lanczos support sample failure on rank %d, "
            "sample %d: %s.\n",
            parentRank,sample,Lanczos2SolveError(status));
    MPI_Abort(comm,EXIT_FAILURE);
  }
}

/* Each rank visits its assigned interval in order. Only a complete SR
 * contribution advances next. A skipped sample leaves a gap even if the
 * corresponding column still contains finite data from an earlier step. */
typedef struct {
  int rank, parentRank, parentSize;
  int start, end, next;
  int require_complete;
  const char *error;
#ifdef MVMC_ENABLE_FAULT_INJECTION
  int target;
  char fault[24];
#endif
} MeasurementBatch;

static MeasurementBatch beginMeasurement(MPI_Comm parent, MPI_Comm child,
                                         BFNBodyOracle *oracle) {
  MeasurementBatch batch = {0};
  MPI_Comm_rank(child, &batch.rank);
  MPI_Comm_size(parent, &batch.parentSize);
  MPI_Comm_rank(parent, &batch.parentRank);
  if (oracle && BFNBodyOracleOpen(oracle, batch.parentRank, batch.parentSize,
                                 iFlgOrbitalGeneral != 0) != 0) {
    fprintf(stderr, "Error: failed to initialize %s N-body configuration "
            "oracle on parent rank %d.\n",
            iFlgOrbitalGeneral ? "BF-FSZ" : "BackFlow", batch.parentRank);
    MPI_Abort(parent, EXIT_FAILURE);
  }
  batch.start = sampleStorage.start;
  batch.end = sampleStorage.end;
  StartTimer(24);
  clearPhysQuantity();
  StopTimer(24);
  batch.next = batch.start;
  /* Guided and legacy Lanczos estimators have their own support audits. */
  batch.require_complete = RequireCompleteMeasurement();
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (batch.require_complete) {
    static int step = 0;
    const char *spec = getenv("MVMC_MEASUREMENT_FAULT");
    int targetStep, targetRank;
    if (!spec || sscanf(spec, "%23[a-z_]:%d:%d:%d", batch.fault,
                       &targetStep, &targetRank, &batch.target) != 4 ||
        targetStep != step || (targetRank >= 0 && targetRank != batch.parentRank))
      batch.fault[0] = '\0';
    ++step;
  }
#endif
  return batch;
}

typedef struct {
  int *idx, *cfg, *num, *proj, *spin, *bf;
  double complex *rbm;
  const double *reuse;
  int current;
} MeasurementSample;

static MeasurementSample measurementSample(int index) {
  const size_t sample = configurationSlot(index);
  MeasurementSample s = {0};
  s.idx = EleIdx + sample * NsizeMax;
  s.cfg = EleCfg + sample * Nsite2;
  s.num = EleNum + sample * Nsite2;
  if (NProj) s.proj = EleProjCnt + sample * NProj;
  if (iFlgOrbitalGeneral) s.spin = EleSpn + sample * NsizeMax;
  if (NProjBF) s.bf = EleProjBFCnt + sample * 16 * Nsite * Nrange;
  if (FlagRBM) s.rbm = RBMCnt + sample * (NRBM_PhysLayerIdx + Nneuron);
  return s;
}

static int useRealSRInverse(void) {
  /* Optimized translations also read the complex Pfaffian array. */
  return ordinaryRealCanonical(0) && !FlagOptTrans;
}

#ifdef MVMC_CUDA
static void beginPairTile(PairTile *tile, const MeasurementBatch *batch) {
  tile->end = tile->used = 0;
  /* Dimensions, projection weights and sample layout are fixed across
   * bins. A failed device remains disabled for the rest of the run. */
  if (tile->capacity) return;
  int worldSize;
  MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
  /* An explicit CPU determinant request takes precedence, so a declined
   * device result can always fall back to the full skew factorization. */
  const int directSR = useRealSRInverse() && mvmcPairReductionAllowed(NVMCCalMode, NSRCG) &&
                       finiteRealArray(QPFullWeight, NQPFull);
  if (worldSize != 1 || batch->parentSize != 1 || sampleStorage.stream ||
      !(useRealDirectGreen() || directSR) ||
      mvmcOptionEnabled("MVMC_PAIR_DETERMINANT") || Ne <= 0 || Ne > Nsite ||
      Nsize != 2LL * Ne || NQPFull <= 0 || batch->end <= batch->start) return;
  const size_t limit = (16u << 20) / sizeof(double) / Ne / Ne;
  tile->capacity = (int)(limit < PairTileLimit ? limit : PairTileLimit) / NQPFull;
  if (tile->capacity > batch->end - batch->start) tile->capacity = batch->end - batch->start;
  if (!tile->capacity) return;
  tile->rowMap = malloc((size_t)Nsize * sizeof(int));
  if (tile->rowMap) tile->lu = cudaLUCreate(Ne, tile->capacity * NQPFull);
}

static int usePairTile(PairTile *tile, int sample, int end) {
  if (!tile->lu) return 0;
  if (sample >= tile->end) {
    tile->first = sample;
    tile->end = end - sample < tile->capacity ? end : sample + tile->capacity;
    int count = 0;
    for (int j = sample; j < tile->end; ++j) {
      const int *idx = measurementSample(j).idx;
      int ok = packPairRange(tile->lu, tile->norm, count, idx, 0, NQPFull, tile->rowMap);
      tile->slot[j - sample] = ok ? count : -1;
      if (ok) count += NQPFull;
    }
    if (count && !cudaLUSolve(tile->lu, count)) {
      cudaLUDestroy(tile->lu);
      tile->lu = NULL;
      return 0;
    }
  }
  const int slot = tile->slot[sample - tile->first];
  double worst;
  if (slot < 0 || !unpackPairRange(tile->lu, tile->norm, slot, NQPFull, &worst) ||
      !PairProjectionResolved(QPFullWeight, PfM_real, NQPFull, worst)) return 0;
  ++tile->used;
  return 1;
}
#endif

/* Check the updated sampler without changing its inverse, weights or
 * refresh schedule. A small inverse residual cannot certify a Pfaffian
 * sign. Factor the occupied matrix separately for that check. */
static int checkedSamplerInverse(const int *idx, double *output, double *weights,
                                 double *matrix, int *pivots) {
  const int n = Nsize;
  const double one = 1, zero = 0, minus = -1, tolerance = 1e-12;
  const size_t square = (size_t)n * n;
  double *work = matrix + square;
  double worst = 1;
  for (int q = 0; q < NQPFull; ++q) {
    const double *inverse = InvM_real + q * square;
    double *candidate = output + q * square;
    if (!buildComponent(idx, NULL, q, matrix, NULL) ||
        !usableRealInverse(n, PfM_real[q], squareOneNorm(matrix, n), inverse, &worst)) return 0;
    /* A is column major. X is row major. If needed, refine a private
     * copy once with X' = X - X(AX-I) and check the new residual. */
    for (int pass = 0; ; ++pass) {
      M_DGEMM("N", "T", &n, &n, &n, &one, matrix, &n, inverse, &n, &zero, work, &n);
      for (int i = 0; i < n; ++i) work[(size_t)i * n + i] -= 1.0;
      const double error = squareOneNorm(work, n);
      if (error > sqrt(DBL_EPSILON)) return 0;
      if (!pass) memcpy(candidate, inverse, square * sizeof(*inverse));
      if (error <= tolerance) break;
      if (pass) return 0;
      M_DGEMM("T", "N", &n, &n, &n, &minus, work, &n, inverse, &n, &one, candidate, &n);
      inverse = candidate;
    }
    int info = 0, count = n * n;
    double pf;
    M_DSKPFA("U", "P", &n, matrix, &n, &pf, pivots, work, &count, &info);
    if (info || !isnormal(pf) || fabs(pf - PfM_real[q]) > tolerance * fabs(pf)) return 0;
    weights[q] = pf;
  }
  return PairProjectionResolved(QPFullWeight, weights, NQPFull, worst);
}

/* Preserve particle order as well as occupations. A permutation can change
 * the Pfaffian sign and the order of floating-point operations. */
static int sameFixedSzState(const MeasurementSample *a, const MeasurementSample *b) {
  return memcmp(a->idx, b->idx, (size_t)Nsize * sizeof(int)) == 0 &&
         memcmp(a->cfg, b->cfg, (size_t)Nsite2 * sizeof(int)) == 0 &&
         memcmp(a->num, b->num, (size_t)Nsite2 * sizeof(int)) == 0 &&
         (NProj == 0 || memcmp(a->proj, b->proj, (size_t)NProj * sizeof(int)) == 0);
}

enum { SR_HISTORY = 8 };
typedef struct {
  double complex ip, energy;
} SRVisit;

static int measurementHistory(const MeasurementBatch *batch) {
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (batch->fault[0]) return 0;
#endif
  /* Dynamic OpenMP reductions can give a different local energy on each
   * visit. Keep this path restricted to serial, ordinary real SR. */
  if (!batch->require_complete || !ordinarySerialCanonical(batch->parentSize, 0)) return 0;
  if (!mvmcOptionOrDefault("MVMC_REUSE_MEASUREMENT", 1)) return 0;
  /* Streaming retains only the previous configuration. Without stored
   * columns only the preceding derivative is available. */
  return sampleStorage.stream || !(NSRCG || NStoreO) ? 1 : SR_HISTORY;
}

#ifdef MVMC_ENABLE_FAULT_INJECTION
static int measurementFault(const MeasurementBatch *batch, int sample, const char *kind) {
  return batch->fault[0] && (batch->target < 0 || sample == batch->target)
         && !strcmp(batch->fault, kind);
}
#endif

static double measurementWeight(int sample, double complex ip, double projection,
                                const double complex *rbm) {
  if (reweight != 1) return 1.0;
  double logWeight = 2.0 * (log(cabs(ip)) + projection);
  if (rbm) logWeight += 2.0 * creal(LogWeightRBM(rbm));
  return exp(logWeight - logSqPfFullSlater[configurationSlot(sample)]);
}

static void accumulateLocalVector(double weight) {
  if (AllComplexFlag == 0)
    calculateQQQQ_real(QQQQ_real, LSLQ_real, weight, NLSHam);
  else
    calculateQQQQ(QQQQ, LSLQ, weight, NLSHam);
}

/* Project the requested one- and two-body observables in the same order
 * for real and complex first-step Lanczos vectors. */
static void accumulateLanczosGreen(const MeasurementSample *sample, double w,
                                   double complex energy, double complex ip) {
  const int real = AllComplexFlag == 0;
  const int pairs = NLSHam * NLSHam;
  if (real)
    LSLocalCisAjs_real(creal(energy), creal(ip), sample->idx, sample->cfg,
                       sample->num, sample->proj);
  else
    LSLocalCisAjs(energy, ip, sample->idx, sample->cfg, sample->num,
                  sample->proj, sample->rbm);

  /* A one-body observable contracts with the local Lanczos vector.
   * A two-body product instead uses the two indicated one-body rows. */
  for (int twoBody = 0; twoBody <= 1; ++twoBody) {
    const int count = twoBody ? NCisAjsCktAlt : NCisAjs;
    const int stride = twoBody ? NCisAjs : NLSHam;
    double *outReal = twoBody ? QCisAjsCktAltQ_real : QCisAjsQ_real;
    double complex *outComplex = twoBody ? QCisAjsCktAltQ : QCisAjsQ;
    const double *rightReal = twoBody ? LSLCisAjs_real : LSLQ_real;
    const double complex *rightComplex = twoBody ? LSLCisAjs : LSLQ;
#pragma omp parallel for
    for (int i = 0; i < pairs * count; ++i) {
      const int pair = i / count, idx = i % count;
      const int *indices = twoBody ? CisAjsCktAltIdx[idx] : NULL;
      const int l = (pair / NLSHam) * NCisAjs + (twoBody ? indices[0] : idx);
      const int r = (pair % NLSHam) * stride + (twoBody ? indices[1] : 0);
      if (real) outReal[i] += w * LSLCisAjs_real[l] * rightReal[r];
      else outComplex[i] += w * conj(LSLCisAjs[l]) * rightComplex[r];
    }
  }

  for (int i = 0; i < pairs * NCisAjsCktAltDC; ++i) {
    const int idx = i % NCisAjsCktAltDC;
    const int pair = i / NCisAjsCktAltDC;
    const int r = (pair % NLSHam) * NLSHam;
    const int *op = CisAjsCktAltDCIdx[idx];
    if (real) {
      const double x = pair / NLSHam
          ? calHCACA_real(op[0], op[2], op[4], op[6], op[1], op[5],
                          creal(energy), creal(ip), sample->idx, sample->cfg,
                          sample->num, sample->proj)
          : creal(LocalCisAjsCktAltDC[idx]);
      QCisAjsCktAltQDC_real[i] += w * LSLQ_real[r] * x;
    } else {
      const double complex x = pair / NLSHam
          ? calHCACA(op[0], op[2], op[4], op[6], op[1], op[5],
                     energy, ip, sample->idx, sample->cfg, sample->num,
                     sample->proj, sample->rbm)
          : LocalCisAjsCktAltDC[idx];
      QCisAjsCktAltQDC[i] += w * LSLQ[r] * x;
    }
  }
}

static void copySlaterElmBFToReal(void) {
  const size_t count = (size_t)NQPFull * Nsite2 * Nsite2;
#pragma omp parallel for
  for (size_t i = 0; i < count; ++i)
    SlaterElmBF_real[i] = creal(SlaterElmBF[i]);
}

static int rebuildBackFlow(const int *idx, int start, int end) {
  if (AllComplexFlag != 0) return CalculateMAll_BF_fcmp(idx, start, end);
  copySlaterElmBFToReal();
  return CalculateMAll_BF_real(idx, start, end);
}

static double complex measuredOverlap(int real, int start, int end) {
  return real ? CalculateIP_real(PfM_real, start, end, MPI_COMM_SELF)
              : CalculateIP_fcmp(PfM, start, end, MPI_COMM_SELF);
}

static size_t realInverseEntries(void) {
  return (size_t)NQPFull * ((size_t)Nsize * Nsize + 1);
}

static void publishRealInverse(void) {
  const size_t count = realInverseEntries();
#pragma omp parallel for
  for (size_t i = 0; i < count; ++i) InvM[i] = InvM_real[i];
}

/* Rebuild every projection of a canonical sample before publishing the
 * real inverse to callers of the complex derivative and Green routines. */
static int measuredAmplitude(MeasurementBatch *batch, int sample,
                             const MeasurementSample *s, double complex *ip) {
  const int real = AllComplexFlag == 0 && !(s->spin && s->bf);
  int info;
  if (s->current) {
    info = 0;
  } else if (s->bf && s->spin) {
    info = CalculateMAll_BF_fsz(s->idx, s->spin, 0, NQPFull);
  } else if (s->bf) {
    info = rebuildBackFlow(s->idx, 0, NQPFull);
  } else if (s->spin) {
    info = real ? CalculateMAll_fsz_real(s->idx, s->spin, 0, NQPFull)
                : CalculateMAll_fsz(s->idx, s->spin, 0, NQPFull);
  } else {
    info = RebuildFixedSz(s->idx, 0, NQPFull, real);
  }
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (measurementFault(batch, sample, "rebuild")) info = 1;
#endif
  if (info == 0 && real && !useRealDirectGreen() && !useRealSRInverse()) publishRealInverse();
  StopTimer(40);
  if (info != 0) {
    if (batch->require_complete && sample == batch->next)
      batch->error = "matrix rebuild failed";
    if (FlagLanczosGuide) {
      NearZeroGuideStat[NZG_NUMERIC_SKIPPED] += 1.0;
    } else {
      if (!s->spin) SamplerRepairMeasureFactorFailure(sample, info);
      if (s->spin || !Sr.logging)
        fprintf(stderr, "warning: %s rank:%d sample:%d info:%d (CalculateMAll)\n",
                s->spin && s->bf ? "VMC_BF_MainCal_fsz" : "VMCMainCal",
                batch->rank, sample, info);
    }
    return 0;
  }
  *ip = measuredOverlap(real, 0, NQPFull);
  if (!batch->require_complete) return 1;
  if (sample != batch->next) return 0;
  /* The sum over projections is the denominator of a log derivative. */
  if (!finite_complex(*ip) || *ip == 0.0) {
    batch->error = "zero or nonfinite sampled amplitude";
    return 0;
  }
  return 1;
}

static void measureDerivatives(const MeasurementSample *s, double complex ip,
                               int ncur) {
  SROptO[0] = 1.0;
  SROptO[1] = 0.0;
  for (int i = 0; i < NProj; ++i) {
    SROptO[2 * (i + 1)] = s->proj[i];
    SROptO[2 * (i + 1) + 1] = 0.0;
  }
  double complex *block = SROptO + 2 * (1 + NProj);
  if (s->rbm) {
    RBMDiff(block, s->rbm, s->num);
    block += 2 * NRBM;
  }
  if (s->bf) {
    if (s->spin)
      BackFlowDiff_fsz(block, ip, s->idx, s->spin, s->num, s->bf);
    else
      BackFlowDiff_fcmp(block, ip, s->idx, s->num, s->proj, s->bf);
    block += 2 * NProjBF;
  }
  StartTimer(42);
  if (FlagGrandCanonical)
    SlaterElmDiffGC_fcmp(block, ip, s->idx, ncur);
  else if (s->bf && s->spin)
    SlaterElmBFDiff_fsz(block, ip, s->idx, s->spin, s->num, s->bf);
  else if (s->bf)
    SlaterElmBFDiff_fcmp(block, ip, s->idx, s->num, s->cfg, s->proj, s->bf);
  else if (s->spin)
    SlaterElmDiff_fsz(block, ip, s->idx, s->spin);
  else if (useRealSRInverse())
    contractProjectedSlater(block, ip, s->idx, Nsize, 0, InvM_real);
  else
    SlaterElmDiff_fcmp(block, ip, s->idx);
  StopTimer(42);
  if (FlagOptTrans > 0) calculateOptTransDiff(block + 2 * NSlater, ip);
}

static void accumulateMeasurement(MeasurementBatch *batch, int sample,
                                  const MeasurementSample *s, double complex ip,
                                  double w, double complex e) {
  Wc += w;
  Etot += w * e;
  Etot2 += w * conj(e) * e;
  if (sample != batch->next) return;
  if (NVMCCalMode != 0) {
    ++batch->next;
    return;
  }
  const int real = AllComplexFlag == 0;
  const int rows = SRRows();
  if (!s->reuse)
    measureDerivatives(s, ip, FlagGrandCanonical ? EleNumSample[sample] : Nsize);
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (measurementFault(batch, sample, "skip")) return;
  if (measurementFault(batch, sample, "derivative")) SROptO[0] = NAN;
#endif
  for (int i = 0; i < rows; ++i) {
    const double complex value = s->reuse ? s->reuse[i] :
                                 real ? creal(SROptO[2*i]) : SROptO[i];
    if (!finite_complex(value)) {
      batch->error = "nonfinite logarithmic derivative";
      return;
    }
    if (real) SROptO_real[i] = creal(value);
  }

  StartTimer(43);
  if (NSRCG == 0 && NStoreO == 0) {
    if (real)
      calculateOO_real(SROptOO_real, SROptHO_real, SROptO_real, w, creal(e), rows);
    else
      calculateOO(SROptOO, SROptHO, SROptO, w, e, SROptSize);
  } else {
    const size_t offset = sampleSlot(sample) * rows;
    const double sqrtw = sqrt(w);
    const double complex we = w * e;
    MVMC_WORK_LOOP(NThread > 1, i, rows, "omp parallel for",
      if (real) {
        SROptO_Store_real[offset+i] = sqrtw * SROptO_real[i];
        SROptHO_real[i] += creal(we) * SROptO_real[i];
      } else {
        SROptO_Store[offset+i] = sqrtw * SROptO[i];
        SROptHO[i] += we * SROptO[i];
      }
    );
  }
  StopTimer(43);
  ++batch->next;
}

static void finishMeasurement(const MeasurementBatch *batch, MPI_Comm parent) {
  if (!batch->require_complete) return;
  const int incomplete = batch->next != batch->end;
  int failed;
  /* Never put a collective in the sample loop. The split may assign zero
   * samples to a rank, and another chain may encounter a numerical error. */
  MPI_Allreduce(&incomplete, &failed, 1, MPI_INT, MPI_MAX, parent);
  if (failed) {
    if (incomplete) {
      fprintf(stderr, "Error: invalid %s measurement on parent rank %d at "
              "sample %d: %s. Discarding the incomplete batch.\n",
              NVMCCalMode == 0 ? "SR" : "observable", batch->parentRank,
              batch->next, batch->error ? batch->error : "missing contribution");
    }
    BFAbortAfterDiagnostic(parent);
  }
  if (NVMCCalMode != 0) return;
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (measurementFault(batch, -1, "zero_total")) Wc = 0.0;
#endif
  if ((NSRCG != 0 || NStoreO != 0) && batch->start < batch->end) {
    StartTimer(45);
    calculateStoredOO(batch->start, batch->end - batch->start);
    StopTimer(45);
  }
}

static FILE *openLanczosDump(const MeasurementBatch *batch, MPI_Comm parent,
                             const char *label, const char *defaultPath) {
  const char *value = getenv("MVMC_LANCZOS_ORACLE_DUMP");
  if (!value || !*value || !strcmp(value, "0")) return NULL;
  const char *base = !strcmp(value, "1") ? defaultPath : value;
  char path[1024];
  int length;
  if (batch->parentSize > 1)
    length = snprintf(path, sizeof(path), "%s.rank%0*d", base, 4, batch->parentRank);
  else
    length = snprintf(path, sizeof(path), "%s", base);
  if (length < 0 || (size_t)length >= sizeof(path)) {
    fprintf(stderr, "Error: %s Lanczos oracle dump path is too long on rank %d.\n",
            label, batch->parentRank);
    MPI_Abort(parent, EXIT_FAILURE);
  }
  FILE *output = fopen(path, "w");
  if (!output) {
    fprintf(stderr, "Error: failed to open %s Lanczos oracle dump '%s' on rank %d.\n",
            label, path, batch->parentRank);
    MPI_Abort(parent, EXIT_FAILURE);
  }
  return output;
}

static void dumpLocalVector(FILE *output, int sample, const int *num,
                            double w, double ratio, int floored) {
  if (!output) return;
  fprintf(output, "sample %d occ", sample);
  for (int i = 0; i < Nsite2; ++i) fprintf(output, " %d", num[i]);
  fprintf(output, " lslq");
  for (int i = 0; i < NLSHam * NLSHam; ++i) {
    const double complex x = AllComplexFlag ? LSLQ[i] : LSLQ_real[i];
    fprintf(output, " %.17e %.17e", creal(x), cimag(x));
  }
  if (FlagLanczosGuide)
    fprintf(output, " guide %.17e %.17e %d", w, ratio, floored);
  fprintf(output, "\n");
}

/* FSZ and BackFlow share the first-step rejection and support contract.
 * The three local-vector kernels retain their own scratch layouts. */
typedef struct {
  union {
    LSLanczosBFScratch bf;
    LSLanczosFSZScratch fsz;
    LSLanczosBFFSZScratch bfFsz;
  } scratch;
  const char *label;
  FILE *dump;
  long inject;
  long long checked, rejected;
  int warnings;
} LanczosMeasurement;

static void beginLocalVectors(LanczosMeasurement *ls, const MeasurementBatch *batch,
                              MPI_Comm parent) {
  if (NVMCCalMode != 1 || NLanczosMode != 1) return;
  const long rank = LSLanczosTestNonfiniteIndex("MVMC_LANCZOS_TEST_NONFINITE_PARENT_RANK");
  ls->inject = LSLanczosTestNonfiniteIndex("MVMC_LANCZOS_TEST_NONFINITE_SAMPLE");
  if (ls->inject == -2 || rank == -2 || rank >= batch->parentSize) {
    if (batch->parentRank == 0)
      fprintf(stderr, "%s", ls->inject == -2
          ? "Error: MVMC_LANCZOS_TEST_NONFINITE_SAMPLE must be a non-negative integer.\n"
          : "Error: MVMC_LANCZOS_TEST_NONFINITE_PARENT_RANK must identify a parent communicator rank.\n");
    BFAbortAfterDiagnostic(MPI_COMM_SELF);
  }
  if (rank >= 0 && rank != batch->parentRank) ls->inject = -1;
  int status;
  const char *path;
  if (!iFlgOrbitalGeneral) {
    ls->label = "BackFlow";
    path = "lanczos_oracle_bf.dat";
    status = LSLanczosBFScratchInit(&ls->scratch.bf, AllComplexFlag == 0);
  } else if (NProjBF) {
    ls->label = "BF-FSZ";
    path = "lanczos_oracle_bf_fsz.dat";
    status = LSLanczosBFFSZScratchInit(&ls->scratch.bfFsz);
  } else {
    ls->label = "FSZ";
    path = "lanczos_oracle_fsz.dat";
    status = LSLanczosFSZScratchInit(&ls->scratch.fsz, AllComplexFlag == 0);
  }
  if (status != 0) {
    fprintf(stderr, "Error: failed to allocate %s Lanczos scratch.\n", ls->label);
    MPI_Abort(parent, EXIT_FAILURE);
  }
  ls->dump = openLanczosDump(batch, parent, ls->label, path);
}

static int measureLocalVector(LanczosMeasurement *ls, const MeasurementBatch *batch,
                              MPI_Comm parent, int sample, const MeasurementSample *s,
                              double complex e, double complex ip, double w) {
  if (!ls->label) return 1;
  const int real = AllComplexFlag == 0;
  int status;
  ++ls->checked;
  StartTimer(43);
  if (s->bf && s->spin) {
    LSLanczosBFFSZScratch *scratch = &ls->scratch.bfFsz;
    status = real
        ? LSLocalQBF_fsz_real(e, ip, s->idx, s->cfg, s->num, s->proj, s->spin,
                              s->bf, scratch, LSLQ_real)
        : LSLocalQBF_fsz(e, ip, s->idx, s->cfg, s->num, s->proj, s->spin,
                         s->bf, scratch, LSLQ);
    if (status == LSLANCZOS_REAL_GATE_FAILURE) {
      fprintf(stderr, "Error: BF-FSZ real Lanczos vector has a significant imaginary "
              "component rank:%d sample:%d index:%d value:(%.17e,%.17e) "
              "tolerance:%.17e.\n", batch->rank, sample, scratch->realGateIndex,
              creal(scratch->realGateValue), cimag(scratch->realGateValue),
              scratch->realGateTolerance);
      MPI_Abort(parent, EXIT_FAILURE);
    }
  } else {
    /* These kernels differ in the extra configuration array and scratch
     * type. Keep their real/complex argument convention in one place. */
#define LOCAL_VECTOR(kernel, extra, scratch)                                  \
    (real ? kernel##_real(creal(e), creal(ip), s->idx, s->cfg, s->num,       \
                          s->proj, extra, scratch, LSLQ_real)                 \
          : kernel(e, ip, s->idx, s->cfg, s->num, s->proj, extra, scratch, LSLQ))
    status = s->spin
        ? LOCAL_VECTOR(LSLocalQ_fsz, s->spin, &ls->scratch.fsz)
        : LOCAL_VECTOR(LSLocalQBF, s->bf, &ls->scratch.bf);
#undef LOCAL_VECTOR
  }
  StopTimer(43);
  int rejection = 0;
  if (status == LSLANCZOS_NUMERIC_REJECT) {
    rejection = 1;
  } else if (status != LSLANCZOS_OK) {
    fprintf(stderr, "Error: %s Lanczos state or contract failure rank:%d "
            "sample:%d status:%d.\n", ls->label, batch->rank, sample, status);
    MPI_Abort(parent, EXIT_FAILURE);
  } else {
    if (sample == ls->inject) {
      if (real) LSLQ_real[3] = NAN;
      else LSLQ[3] = NAN;
    }
    for (int i = 0; i < NLSHam * NLSHam; ++i) {
      const double complex x = real ? LSLQ_real[i] : LSLQ[i];
      if (!finite_complex(x)) {
        rejection = 2;
        break;
      }
    }
  }
  if (rejection) {
    ++ls->rejected;
    if (!s->spin) SamplerRepairMeasureLanczosReject(sample, w, creal(e), rejection);
    if (ls->warnings < 3) {
      fprintf(stderr, "warning: %s Lanczos rejected %s rank:%d sample:%d.\n",
              ls->label, rejection == 1 ? "numerical candidate rebuild"
                                        : "non-finite local vector",
              batch->rank, sample);
      ++ls->warnings;
    }
    return 0;
  }
  RecordPowerLanczosSupportLSLQSample(LSLQ_real, LSLQ, w, batch->parentRank, sample, parent);
  dumpLocalVector(ls->dump, sample, s->num, w, 0.0, 0);
  return 1;
}

static void finishLocalVectors(LanczosMeasurement *ls, const MeasurementBatch *batch,
                               MPI_Comm parent) {
  if (!ls->label) return;
  const char *label = iFlgOrbitalGeneral ? "FSZ" : "BackFlow";
  long long local[2] = {ls->checked, ls->rejected}, total[2];
  MPI_Allreduce(local, total, 2, MPI_LONG_LONG, MPI_SUM, parent);
  if (total[0] <= 0) {
    if (batch->parentRank == 0)
      fprintf(stderr, "Error: %s Lanczos checked zero samples.\n", label);
    BFAbortAfterDiagnostic(parent);
  }
  if (total[1] > total[0] / 100) {
    if (batch->parentRank == 0)
      fprintf(stderr, "Error: %s Lanczos rejected %lld/%lld samples (>1%%); "
              "biased output will not be written.\n", label, total[1], total[0]);
    BFAbortAfterDiagnostic(parent);
  }
  if (total[1] > 0 && batch->parentRank == 0)
    fprintf(stderr, "warning: %s Lanczos rejected %lld/%lld samples due to "
            "non-finite local vectors or numerical candidate rebuild failures.\n",
            label, total[1], total[0]);
  if (ls->dump) fclose(ls->dump);
  if (!iFlgOrbitalGeneral) LSLanczosBFScratchFree(&ls->scratch.bf);
  else if (NProjBF) LSLanczosBFFSZScratchFree(&ls->scratch.bfFsz);
  else LSLanczosFSZScratchFree(&ls->scratch.fsz);
}

typedef struct {
  int enabled;
  int *discrete;
  double *matrixReal;
  double complex *matrixComplex;
  size_t discreteCount;
  size_t matrixCount;
} Lanczos2StateSnapshot;

static int Lanczos2StateSnapshotInit(Lanczos2StateSnapshot *snapshot) {
  const char *value = getenv("MVMC_LANCZOS2_STATE_CHECK");
  size_t matrixStride;
  size_t matrixSize;
  memset(snapshot, 0, sizeof(*snapshot));
  if (value == NULL || value[0] == '\0' || strcmp(value, "0") == 0) {
    return 0;
  }
  snapshot->enabled = 1;
  if (Nsize < 0 || Nsite2 < 0 || NProj < 0 || NQPFull < 0 ||
      (size_t)Nsite2 >
          (SIZE_MAX - (size_t)Nsize - (size_t)NProj) / 2) {
    return -1;
  }
  snapshot->discreteCount =
      (size_t)Nsize + 2 * (size_t)Nsite2 + (size_t)NProj;
  if (Nsize != 0 &&
      (size_t)Nsize > SIZE_MAX / (size_t)Nsize) return -1;
  matrixStride = (size_t)Nsize * (size_t)Nsize + 1;
  if (matrixStride != 0 &&
      (size_t)NQPFull > SIZE_MAX / matrixStride) return -1;
  snapshot->matrixCount = (size_t)NQPFull * matrixStride;
  if (snapshot->discreteCount > SIZE_MAX / sizeof(*snapshot->discrete)) {
    return -1;
  }
  snapshot->discrete =
      (int *)malloc(snapshot->discreteCount * sizeof(*snapshot->discrete));
  matrixSize = AllComplexFlag == 0 ? sizeof(*snapshot->matrixReal)
                                   : sizeof(*snapshot->matrixComplex);
  if (snapshot->matrixCount > SIZE_MAX / matrixSize) return -1;
  if (AllComplexFlag == 0) {
    snapshot->matrixReal =
        (double *)malloc(snapshot->matrixCount * matrixSize);
  } else {
    snapshot->matrixComplex =
        (double complex *)malloc(snapshot->matrixCount * matrixSize);
  }
  if (snapshot->discrete == NULL ||
      (AllComplexFlag == 0 && snapshot->matrixReal == NULL) ||
      (AllComplexFlag != 0 && snapshot->matrixComplex == NULL)) {
    free(snapshot->discrete);
    free(snapshot->matrixReal);
    free(snapshot->matrixComplex);
    memset(snapshot, 0, sizeof(*snapshot));
    return -1;
  }
  return 0;
}

static void Lanczos2StateSnapshotCapture(
    Lanczos2StateSnapshot *snapshot, const int *eleIdx, const int *eleCfg,
    const int *eleNum, const int *eleProjCnt) {
  int *destination;
  if (!snapshot->enabled) return;
  destination = snapshot->discrete;
  memcpy(destination, eleIdx, (size_t)Nsize * sizeof(*destination));
  destination += Nsize;
  memcpy(destination, eleCfg, (size_t)Nsite2 * sizeof(*destination));
  destination += Nsite2;
  memcpy(destination, eleNum, (size_t)Nsite2 * sizeof(*destination));
  destination += Nsite2;
  if (NProj > 0) {
    memcpy(destination, eleProjCnt, (size_t)NProj * sizeof(*destination));
  }
  if (AllComplexFlag == 0) {
    memcpy(snapshot->matrixReal, InvM_real,
           snapshot->matrixCount * sizeof(*snapshot->matrixReal));
  } else {
    memcpy(snapshot->matrixComplex, InvM,
           snapshot->matrixCount * sizeof(*snapshot->matrixComplex));
  }
}

static int Lanczos2StateSnapshotMatches(
    const Lanczos2StateSnapshot *snapshot, const MeasurementSample *sample) {
  if (!snapshot->enabled) return 1;
  MeasurementSample saved = {0};
  saved.idx = snapshot->discrete;
  saved.cfg = saved.idx + Nsize;
  saved.num = saved.cfg + Nsite2;
  saved.proj = saved.num + Nsite2;
  if (!sameFixedSzState(&saved, sample)) return 0;
  if (AllComplexFlag == 0) {
    return memcmp(snapshot->matrixReal, InvM_real,
                  snapshot->matrixCount *
                      sizeof(*snapshot->matrixReal)) == 0;
  }
  return memcmp(snapshot->matrixComplex, InvM,
                snapshot->matrixCount *
                    sizeof(*snapshot->matrixComplex)) == 0;
}

static void Lanczos2StateSnapshotFree(Lanczos2StateSnapshot *snapshot) {
  free(snapshot->discrete);
  free(snapshot->matrixReal);
  free(snapshot->matrixComplex);
  memset(snapshot, 0, sizeof(*snapshot));
}

void VMCMainCal(MPI_Comm comm_parent, MPI_Comm comm) {
  double complex e = NAN, ip = NAN;
  double x,w;
  double guideRatio = 0.0;
  int guideFloored = 0;

  const int qpStart=0;
  const int qpEnd=NQPFull;
  int i, sample;
  FILE *lanczosOracleDump = NULL;
  Lanczos2StateSnapshot lanczos2StateSnapshot;
  Lanczos2HeisenbergScratch lanczos2HeisenbergScratch;
#ifdef MVMC_ENABLE_FAULT_INJECTION
  int lanczos2InjectNonfinite = 0;
  int lanczos2CalHCAGuardAudit = 0;
#endif
  MeasurementBatch batch = beginMeasurement(comm_parent, comm, NULL);
#ifdef MVMC_CUDA_HOPS
  HopBatch transferBatch = beginHops(0, batch.parentSize == 1);
#endif
#ifdef MVMC_CUDA
  PairTile *tile = &sampleStorage.pairs;
  const int cudaRequested = mvmcOptionEnabled("MVMC_CUDA_BATCH");
  if (cudaRequested) beginPairTile(tile, &batch);
#endif
  const int rank = batch.rank;
  const int history = measurementHistory(&batch);
  SRVisit visits[SR_HISTORY];
  int reused = 0, shared = 0, previousScratch = 0;
  CanonicalChain chain;
  double *const sampler = InvM_real;
  double *scratch = NULL;
  const int check = sampleStorage.stream && NVMCCalMode == 1 && checkedFixedStream() &&
                    Nsize > 0 && Nsize <= INT_MAX / Nsize && NQPFull > 0;
  int checked = 0;
  int *pivots = check ? malloc((size_t)Nsize * sizeof(*pivots)) : NULL;
  double *product = pivots ? malloc(GCCheckedMulSize((size_t)Nsize * Nsize,
                                                     2 * sizeof(*product))) : NULL;
  const size_t matrixEntries = sampleStorage.stream ? (size_t)(PfM_real - sampler) : 0;

  memset(&lanczos2StateSnapshot, 0, sizeof(lanczos2StateSnapshot));
  memset(&lanczos2HeisenbergScratch, 0, sizeof(lanczos2HeisenbergScratch));
#ifdef MVMC_ENABLE_FAULT_INJECTION
  /*
   * Test-only hook for exercising the collective non-finite failure path.
   * Production builds (Testing=OFF) do not compile this mutation.
   */
  {
    const char *injectValue =
        getenv("MVMC_LANCZOS2_TEST_NONFINITE_SAMPLE");
    lanczos2InjectNonfinite =
        injectValue != NULL && injectValue[0] != '\0' &&
        strcmp(injectValue, "0") != 0;
  }
  {
    const char *auditValue =
        getenv("MVMC_LANCZOS2_TEST_CALHCA_GUARD_AUDIT");
    lanczos2CalHCAGuardAudit =
        auditValue != NULL && auditValue[0] != '\0' &&
        strcmp(auditValue, "0") != 0;
    if(lanczos2CalHCAGuardAudit &&
       (batch.parentSize != 1 || NVMCCalMode != 1 || NLanczosMode <= 0 ||
        NLanczosStep != 2 || NQPFull <= 1)) {
      fprintf(stderr,
              "Error: Lanczos2 calHCA guard audit requires single-rank "
              "step=2 physical calculation with NQPFull>1.\n");
      MPI_Abort(comm_parent, EXIT_FAILURE);
    }
    Lanczos2CalHCAGuardAuditRealDirectCount = 0;
    Lanczos2CalHCAGuardAuditRealZeroComponentCount = 0;
    Lanczos2CalHCAGuardAuditComplexDirectCount = 0;
    Lanczos2CalHCAGuardAuditComplexZeroComponentCount = 0;
    Lanczos2CalHCAGuardAuditRealEnabled = lanczos2CalHCAGuardAudit;
    Lanczos2CalHCAGuardAuditComplexEnabled = lanczos2CalHCAGuardAudit;
  }
#endif
  if(NVMCCalMode == 1 && NLanczosMode > 0 && NLanczosStep == 2 &&
     Lanczos2StateSnapshotInit(&lanczos2StateSnapshot) != 0) {
    fprintf(stderr,
            "Error: failed to allocate Lanczos2 state snapshot on rank %d.\n",
            batch.parentRank);
    MPI_Abort(comm_parent, EXIT_FAILURE);
  }
  if(NVMCCalMode == 1 && NLanczosMode > 0 && NLanczosStep == 2 &&
     NExUpdatePath == 2 &&
     Lanczos2HeisenbergScratchInit(
         &lanczos2HeisenbergScratch, AllComplexFlag != 0) != 0) {
    fprintf(stderr,
            "Error: failed to allocate Lanczos2 Heisenberg scratch "
            "on rank %d.\n",
            batch.parentRank);
    MPI_Abort(comm_parent, EXIT_FAILURE);
  }
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if(lanczos2HeisenbergScratch.auditEnabled) {
    if(batch.parentSize != 1 || NVMCCalMode != 1 || NLanczosMode != 1 ||
       NLanczosStep != 2 || NExUpdatePath != 2 || NQPFull != 1 ||
       NExchangeCoupling <= 0) {
      fprintf(stderr,
              "Error: Lanczos2 Heisenberg audit requires a single-rank "
              "pure-spin Exchange calculation with NQPFull=1.\n");
      MPI_Abort(comm_parent, EXIT_FAILURE);
    }
    Lanczos2HeisenbergZeroOverlapAuditRealCount = 0;
    Lanczos2HeisenbergZeroOverlapAuditComplexCount = 0;
    Lanczos2HeisenbergZeroOverlapAuditRealEnabled =
        AllComplexFlag == 0;
    Lanczos2HeisenbergZeroOverlapAuditComplexEnabled =
        AllComplexFlag != 0;
  }
#endif

  if (NVMCCalMode == 1 && NLanczosMode > 0)
    lanczosOracleDump = openLanczosDump(&batch, comm_parent, "non-FSZ",
                                        "lanczos_oracle_nonfsz.dat");

  for (sample = batch.start; sample < batch.end; ++sample) {
    if (sampleStorage.stream) {
      StopTimer(4);
      StartTimer(3);
      bindRealInverse(sampler, matrixEntries);
      if (sample == batch.start) beginCanonicalChain(&chain, comm, 1);
      nextCanonicalSample(&chain, sample);
      StopTimer(3);
      StartTimer(4);
    }
    MeasurementSample s = measurementSample(sample);
    if(FlagLanczosGuide) NearZeroGuideStat[NZG_SAMPLES] += 1.0;

    /* The contiguous prefix contains only completed visits at unit weight.
     * Thus stored sqrt(w)*O columns are the unscaled derivatives. Keep the
     * original order, finite checks and a separate contribution per visit. */
    if (history && sample == batch.next) {
      for (int lag = 1; lag <= history && lag <= sample - batch.start; ++lag) {
        const int source = sample - lag;
        const MeasurementSample previous = measurementSample(source);
        if (!sameFixedSzState(&previous, &s)) continue;
        ip = visits[source % SR_HISTORY].ip;
        e = visits[source % SR_HISTORY].energy;
        s.reuse = lag == 1 ? SROptO_real : SROptO_Store_real + sampleSlot(source)*SRRows();
        break;
      }
    }
    if (s.reuse) {
      ++reused;
    } else {
      StartTimer(40);
      if (sampleStorage.stream) {
        /* The measurement buffer never aliases the chain. Prefer an
         * exact previous visit before testing a low-rank update. */
        if (chain.state.fresh) {
          s.current = 1;
          ++shared;
          previousScratch = 0;
        } else {
          if (!scratch)
            scratch = GCCheckedMalloc(GCCheckedMulSize(realInverseEntries(), sizeof(double)),
                                      "measurement inverse");
          /* The sampler never writes this buffer. Repeated fixed-state
           * visits still contribute separately to every Green function. */
          if (previousScratch && sample == batch.next) {
            const MeasurementSample previous = measurementSample(sample - 1);
            if (sameFixedSzState(&previous, &s)) {
              s.current = 1;
              ++reused;
            }
          }
          if (!s.current && product && !chain.state.singular &&
              checkedSamplerInverse(s.idx, scratch, scratch + matrixEntries, product, pivots)) {
            s.current = 1;
            ++checked;
          }
          bindRealInverse(scratch, matrixEntries);
          previousScratch = 0;
        }
      }
#ifdef MVMC_CUDA
      if (cudaRequested && tile->lu) s.current = usePairTile(tile, sample, batch.end);
#endif
      if (!measuredAmplitude(&batch, sample, &s, &ip)) continue;
      previousScratch = NVMCCalMode == 1 && scratch && InvM_real == scratch;
    }

#ifdef _DEBUG_VMCCAL
    printf("  Debug: sample=%d: LogProjVal \n",sample);
#endif
    x = LogProjVal(s.proj);
    if (Sr.logging)
      SamplerRepairMeasure(log(cabs(ip)), x, logSqPfFullSlater[configurationSlot(sample)]);
    /* calculate reweight */
    if(FlagLanczosGuide) {
      NearZeroGuide guide;
      if(NearZeroGuideEvaluate(QPFullWeight, PfM_real, qpStart, qpEnd,
                               LanczosGuideSqrtEps, MPI_COMM_SELF,
                               &guide) != 0) {
        fprintf(stderr,
                "Error: near-zero guide evaluation failed in VMCMainCal.\n");
        MPI_Abort(comm_parent, EXIT_FAILURE);
      }
      NearZeroGuideStat[NZG_FLOORED] += (double)guide.floored;
      if(guide.abs_ip == 0.0) {
        NearZeroGuideStat[NZG_EXACT_ZERO] += 1.0;
        NearZeroGuideStat[NZG_MIN_W] = 0.0;
        continue;
      }
      w = NearZeroGuideWeight(guide.log_abs_ip, x,
                              logSqPfFullSlater[configurationSlot(sample)]);
      guideRatio = guide.abs_sum / guide.abs_ip;
      guideFloored = guide.floored;
    } else {
      w = measurementWeight(sample, ip, x, s.rbm);
    }

#ifdef _DEBUG_VMCCAL
    printf("  Debug: sample=%d: isfinite \n",sample);
#endif
    if(!isfinite(w) || (FlagLanczosGuide && w == 0.0)) {
      if(FlagLanczosGuide) {
        NearZeroGuideStat[NZG_NUMERIC_SKIPPED] += 1.0;
      } else {
        SamplerRepairMeasureFinish(sample, w, NAN, 1);
        if (!Sr.logging) fprintf(stderr,"warning: VMCMainCal rank:%d sample:%d w=%e\n",rank,sample,w);
      }
      continue;
    }
    if(FlagLanczosGuide) {
      NearZeroGuideStat[NZG_SUM_W] += w;
      NearZeroGuideStat[NZG_SUM_W2] += w * w;
      if(w < NearZeroGuideStat[NZG_MIN_W])
        NearZeroGuideStat[NZG_MIN_W] = w;
      if(guideRatio > NearZeroGuideStat[NZG_MAX_RATIO])
        NearZeroGuideStat[NZG_MAX_RATIO] = guideRatio;
    }

#ifdef MVMC_CUDA_HOPS
    if (s.reuse || AllComplexFlag) ++transferBatch.skipped;
#endif
    if (!s.reuse) {
      StartTimer(41);
#ifdef _DEBUG_VMCCAL
      printf("  Debug: sample=%d: calculateHam \n",sample);
#endif
      if(AllComplexFlag==0){
#ifdef _DEBUG_VMCCAL
        printf("  Debug: sample=%d: calculateHam_real \n",sample);
#endif
        const HopBatch *products = NULL;
#ifdef MVMC_CUDA_HOPS
        products = prepareTransfers(&transferBatch, s.idx, s.cfg, s.num);
#endif
        e = creal(fixedSzHamiltonian(FIXED_SZ_REAL, creal(ip), s.idx, s.cfg, s.num,
                                     s.proj, s.rbm, products));
      }else{
#ifdef _DEBUG_VMCCAL
        printf("  Debug: sample=%d: calculateHam_cmp \n",sample);
#endif
        e = CalculateHamiltonian(ip,s.idx,s.cfg,s.num,s.proj,s.rbm);
      }
      StopTimer(41);
    }

#ifdef _DEBUG_VMCCAL
    printf("  Debug: sample=%d: e = %lf %lf \n",sample, creal(e), cimag(e));
#endif
    if( !finite_complex(e) ) {
      if(FlagLanczosGuide) {
        NearZeroGuideStat[NZG_NUMERIC_SKIPPED] += 1.0;
      } else {
        SamplerRepairMeasureFinish(sample, w, creal(e), 2);
        if (!Sr.logging) fprintf(stderr,"warning: VMCMainCal rank:%d sample:%d e=%e\n",rank,sample,creal(e)); //TBC
      }
      continue;
    }

    SamplerRepairMeasureFinish(sample, w, creal(e), 0);
    if (NVMCCalMode == 1) {
      StartTimer(42);
      /* Calculate Green Function */
#ifdef _DEBUG_VMCCAL
      fprintf(stdout, "Debug: Start: CalcGreenFunc\n");
#endif
#ifdef MVMC_ENABLE_FAULT_INJECTION
      if (NCisAjs && measurementFault(&batch, sample, "green"))
        PhysCisAjs[0] = NAN;
#endif
      const int valid = CalculateGreenFunc(w,ip,s.idx,s.cfg,s.num,s.proj,s.rbm);
      StopTimer(42);
      if (batch.require_complete && !valid) {
        batch.error = "nonfinite Green function";
        continue;
      }
    }
    accumulateMeasurement(&batch, sample, &s, ip, w, e);
    if (history && batch.next == sample + 1)
      visits[sample % SR_HISTORY] = (SRVisit){ip, e};
    if (NVMCCalMode == 1) {
      if(NLanczosMode>0){
#ifdef _DEBUG_VMCCAL
  fprintf(stdout, "Debug: Start: Lanczos\n");
#endif
        if(NLanczosStep==1){
        // ignoring Lanczos: to be added
        /* Calculate local QQQQ */
        StartTimer(43);
        if(AllComplexFlag==0) {
          LSLocalQ_real(creal(e),creal(ip),s.idx,s.cfg,s.num,s.proj, LSLQ_real);
          if(FlagLanczosGuide) {
            int guideLslqFinite = 1;
            for(i=0; i<NLSHam*NLSHam; i++) {
              if(!isfinite(LSLQ_real[i])) {
                guideLslqFinite = 0;
                break;
              }
            }
            if(!guideLslqFinite) {
              NearZeroGuideStat[NZG_NUMERIC_SKIPPED] += 1.0;
              StopTimer(43);
              continue;
            }
          }
        } else {
          LSLocalQ(e, ip, s.idx, s.cfg, s.num, s.proj, s.rbm, LSLQ);
        }
        RecordPowerLanczosSupportLSLQSample(
            LSLQ_real, LSLQ, w, batch.parentRank, sample, comm_parent);
        accumulateLocalVector(w);
        dumpLocalVector(lanczosOracleDump, sample, s.num, w, guideRatio, guideFloored);
        StopTimer(43);

        // LanczosGreen
        if(NLanczosMode>1){
          // Calculate local QcisAjsQ
          StartTimer(44);
          accumulateLanczosGreen(&s, w, e, ip);
          StopTimer(44);
        }
        }else{
          Lanczos2SolveStatus lanczos2Status;
          StartTimer(95);
          Lanczos2StateSnapshotCapture(
              &lanczos2StateSnapshot,s.idx,s.cfg,s.num,s.proj);
          const int real = AllComplexFlag == 0;
          lanczos2Status = LANCZOS2_SOLVE_OK;
          if (NExUpdatePath == 2) {
            int info = real
                ? CalculateLS2HeisenbergLocalPowerReal(
                      creal(e), creal(ip), s.idx, s.cfg, s.num, s.proj,
                      &lanczos2HeisenbergScratch, LS2LocalPower_real)
                : CalculateLS2HeisenbergLocalPowerComplex(
                      e, ip, s.idx, s.cfg, s.num, s.proj, s.rbm,
                      &lanczos2HeisenbergScratch, LS2LocalPower);
            if (info != 0) lanczos2Status = LANCZOS2_SOLVE_INVALID_ARGUMENT;
          } else if (real) {
            CalculateLS2LocalPower_real(creal(e), creal(ip), s.idx, s.cfg,
                                        s.num, s.proj, LS2LocalPower_real);
          } else {
            CalculateLS2LocalPower(e, ip, s.idx, s.cfg, s.num, s.proj, s.rbm, LS2LocalPower);
          }
#ifdef MVMC_ENABLE_FAULT_INJECTION
          if (lanczos2InjectNonfinite && batch.parentRank == 0 && sample == batch.start) {
            if (real) LS2LocalPower_real[LANCZOS2_POWER_COUNT-1] = NAN;
            else LS2LocalPower[LANCZOS2_POWER_COUNT-1] = NAN;
          }
#endif
          if (lanczos2Status == LANCZOS2_SOLVE_OK) {
            for (i = 0; i < LANCZOS2_POWER_COUNT; ++i) {
              const double complex value = real ? LS2LocalPower_real[i] : LS2LocalPower[i];
              if (!finite_complex(value)) {
                lanczos2Status = LANCZOS2_SOLVE_NONFINITE_MOMENT;
                break;
              }
            }
          }
          if (lanczos2Status == LANCZOS2_SOLVE_OK) {
            const size_t offset = (size_t)sample * LANCZOS2_POWER_COUNT;
            if (real)
              memcpy(LS2SamplePower_real + offset, LS2LocalPower_real,
                     LANCZOS2_POWER_COUNT * sizeof(double));
            else
              memcpy(LS2SamplePower + offset, LS2LocalPower,
                     LANCZOS2_POWER_COUNT * sizeof(double complex));
          }
          if(!Lanczos2StateSnapshotMatches(&lanczos2StateSnapshot, &s)) {
            fprintf(stderr,
                    "Error: Lanczos2 state restoration failure on rank %d, "
                    "sample %d.\n",
                    batch.parentRank,sample);
            MPI_Abort(comm_parent,EXIT_FAILURE);
          }
          if(lanczos2Status != LANCZOS2_SOLVE_OK) {
            fprintf(stderr,
                    "Error: Lanczos2 local power failure on rank %d, "
                    "sample %d, stage accumulation: %s.\n",
                    batch.parentRank,sample,Lanczos2SolveError(lanczos2Status));
            MPI_Abort(comm_parent,EXIT_FAILURE);
          }
          LS2SampleWeight[sample] = w;
          LS2SampleValid[sample] = 1;
          if(AllComplexFlag==0) {
            lanczos2Status = RecordPowerLanczosSupportSampleReal(
                PowerLanczosSupportSampleData +
                    (size_t)sample *
                    POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH,
                LS2LocalPower_real,LANCZOS2_POWER_COUNT,w);
          }else{
            lanczos2Status = RecordPowerLanczosSupportSampleComplex(
                PowerLanczosSupportSampleData +
                    (size_t)sample *
                    POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH,
                LS2LocalPower,LANCZOS2_POWER_COUNT,w);
          }
          if(lanczos2Status != LANCZOS2_SOLVE_OK) {
            fprintf(stderr,
                    "Error: power-Lanczos support sample failure on rank %d, "
                    "sample %d: %s.\n",
                    batch.parentRank,sample,Lanczos2SolveError(lanczos2Status));
            MPI_Abort(comm_parent,EXIT_FAILURE);
          }
          if(lanczosOracleDump != NULL) {
            fprintf(lanczosOracleDump, "sample %d occ", sample);
            for(i=0; i<Nsite2; i++) {
              fprintf(lanczosOracleDump, " %d", s.num[i]);
            }
            fprintf(lanczosOracleDump, " ls2power");
            if(AllComplexFlag == 0) {
              for(i=0; i<LANCZOS2_POWER_COUNT; i++) {
                fprintf(lanczosOracleDump, " %.17e %.17e",
                        LS2LocalPower_real[i],0.0);
              }
            }else{
              for(i=0; i<LANCZOS2_POWER_COUNT; i++) {
                fprintf(lanczosOracleDump, " %.17e %.17e",
                        creal(LS2LocalPower[i]),cimag(LS2LocalPower[i]));
              }
            }
            fprintf(lanczosOracleDump, "\n");
          }
          StopTimer(95);
        }
      }
    }
  } /* end of for(sample) */

  /* Keep the summary of this bin even if the support check stops the run. */
  SamplerRepairCloseBin();

#ifdef MVMC_ENABLE_FAULT_INJECTION
  if(lanczos2CalHCAGuardAudit) {
    const long long directCount =
        AllComplexFlag == 0
            ? Lanczos2CalHCAGuardAuditRealDirectCount
            : Lanczos2CalHCAGuardAuditComplexDirectCount;
    const long long zeroComponentCount =
        AllComplexFlag == 0
            ? Lanczos2CalHCAGuardAuditRealZeroComponentCount
            : Lanczos2CalHCAGuardAuditComplexZeroComponentCount;
    if(directCount <= 0 || zeroComponentCount <= 0) {
      fprintf(stderr,
              "Error: Lanczos2 calHCA guard audit did not exercise a direct "
              "multi-QP zero-component branch "
              "(direct=%lld, zero_component=%lld).\n",
              directCount,zeroComponentCount);
      MPI_Abort(comm_parent, EXIT_FAILURE);
    }
    printf("Lanczos2 calHCA guard audit: %s direct=%lld "
           "zero_component=%lld\n",
           AllComplexFlag == 0 ? "real" : "complex",
           directCount,zeroComponentCount);
  }
#endif

#ifdef MVMC_ENABLE_FAULT_INJECTION
  if(lanczos2HeisenbergScratch.auditEnabled) {
    const long long zeroOverlapCount =
        AllComplexFlag == 0
            ? Lanczos2HeisenbergZeroOverlapAuditRealCount
            : Lanczos2HeisenbergZeroOverlapAuditComplexCount;
    if(lanczos2HeisenbergScratch.auditedSamples <= 0 ||
       zeroOverlapCount <= 0) {
      fprintf(stderr,
              "Error: Lanczos2 Heisenberg audit did not exercise all "
              "required paths (samples=%lld, zero_overlap=%lld).\n",
              lanczos2HeisenbergScratch.auditedSamples,zeroOverlapCount);
      MPI_Abort(comm_parent, EXIT_FAILURE);
    }
    printf("Lanczos2 Heisenberg audit: %s samples=%lld "
           "zero_overlap=%lld green2=%lld green4=%lld green6=%lld\n",
           AllComplexFlag == 0 ? "real" : "complex",
           lanczos2HeisenbergScratch.auditedSamples,zeroOverlapCount,
           lanczos2HeisenbergScratch.greenCalls[0],
           lanczos2HeisenbergScratch.greenCalls[1],
           lanczos2HeisenbergScratch.greenCalls[2]);
  }
#endif

  if(lanczosOracleDump != NULL) fclose(lanczosOracleDump);
  Lanczos2StateSnapshotFree(&lanczos2StateSnapshot);
  Lanczos2HeisenbergScratchFree(&lanczos2HeisenbergScratch);

  if (sampleStorage.stream) {
    StopTimer(4);
    StartTimer(3);
    bindRealInverse(sampler, matrixEntries);
    finishCanonicalChain(&chain);
    free(product);
    free(pivots);
    free(scratch);
    StopTimer(3);
    StartTimer(4);
  }
#ifdef MVMC_CUDA_HOPS
  endHops(&transferBatch);
#endif
  finishMeasurement(&batch, comm_parent);
  const int count = batch.end - batch.start;
#ifdef MVMC_CUDA
  if (cudaRequested) {
    fprintf(stderr, "MVMC_CUDA_BATCH samples=%d accelerated=%d fallback=%d\n",
            count, tile->used, count - tile->used);
  }
#endif
  if (check) {
    printf("MVMC_STREAM_CHECKED samples=%d reused=%d shared=%d checked=%d rebuilt=%d\n",
           count, reused, shared, checked, count - reused - shared - checked);
  } else if (sampleStorage.stream) {
    printf("%s samples=%d reused=%d shared=%d rebuilt=%d\n",
           NVMCCalMode == 0 ? "MVMC_STREAM_SR" : "MVMC_STREAM_FIXED",
           count, reused, shared, count - reused - shared);
  } else if (history && mvmcOptionEnabled("MVMC_REUSE_MEASUREMENT")) {
    printf("MVMC_REUSE_MEASUREMENT samples=%d reused=%d rebuilt=%d\n",
           count, reused, count - reused);
  }
  return;
}

void clearPhysQuantity(){
  int i,n;
  double complex *vec;
  double  *vec_real;
//[s] MERGE BY TM
  Wc = Etot = Etot2 = Sztot=Sztot2 =0.0;//fsz
  if(FlagLanczosGuide) NearZeroGuideStatReset(NearZeroGuideStat);
  Ntot = Ntot2 = 0.0;
  //Wc = Etot = Etot2 = 0.0;
  Dbtot = Dbtot2 = 0.0;
//[e] MERGE BY TM
  if(NVMCCalMode==0) {
    const SRLayout layout = SRBufferLayout();
    if (AllComplexFlag == 0) {
#pragma omp parallel for
      for (size_t k = 0; k < layout.elements; ++k) SROptOO_real[k] = 0.0;
      for (int k = 0; k < 2*layout.rows; ++k) SROptO[k] = 0.0;
    } else {
#pragma omp parallel for
      for (size_t k = 0; k < layout.elements; ++k) SROptOO[k] = 0.0;
    }
  } else if(NVMCCalMode==1) {
    /* CisAjs, CisAjsCktAlt, CisAjsCktAltDC */
    //n = NCisAjs+NCisAjsCktAlt+NCisAjsCktAltDC;
    n = NCisAjs+NCisAjsCktAlt+NCisAjsCktAltDC + NTwist;
    vec = PhysCisAjs;
#pragma omp parallel for default(shared) private(i)
    for(i=0;i<n;i++) vec[i] = 0.0+0.0*I;

    vec = PhysNBodyG;
#pragma omp parallel for default(shared) private(i)
    for(i=0;i<NNBodyG;i++) vec[i] = 0.0+0.0*I;

    if (NAnomalousG > 0) {
#pragma omp parallel for default(shared) private(i)
      for(i=0;i<NAnomalousG;i++) PhysAnomalousG[i] = 0.0+0.0*I;
    }

    if(NLanczosMode>0 && NLanczosStep==1) {
      /* QQQQ, LSLQ */
        //[TODO]: Check the value n
      n = NLSHam*NLSHam*NLSHam*NLSHam + NLSHam*NLSHam;
      vec = QQQQ;
#pragma omp parallel for default(shared) private(i)
      for(i=0;i<n;i++) vec[i] = 0.0+0.0*I;

      n = NLSHam*NLSHam*NLSHam*NLSHam + NLSHam*NLSHam;
      vec_real = QQQQ_real;
#pragma omp parallel for default(shared) private(i)
      for(i=0;i<n;i++) vec_real[i] = 0.0;

      if(NLanczosMode>1) {
        /* QCisAjsQ, QCisAjsCktAltQ, LSLCisAjs */
        //[TODO]: Check the value n
        n = NLSHam*NLSHam*NCisAjs + NLSHam*NLSHam*(NCisAjsCktAltDC+NCisAjsCktAlt)
          + NLSHam*NCisAjs;
        vec = QCisAjsQ;
#pragma omp parallel for default(shared) private(i)
        for(i=0;i<n;i++) vec[i] = 0.0+0.0*I;

        n = NLSHam*NLSHam*NCisAjs + NLSHam*NLSHam*(NCisAjsCktAltDC+NCisAjsCktAlt)
          + NLSHam*NCisAjs;
        vec_real = QCisAjsQ_real;
#pragma omp parallel for default(shared) private(i)
        for(i=0;i<n;i++) vec_real[i] = 0.0;
      }
    }
    if(NLanczosMode>0 && NLanczosStep==2) {
      if(AllComplexFlag==0) {
        for(i=0;i<LANCZOS2_MOMENT_COUNT+LANCZOS2_POWER_COUNT;i++) {
          LS2Moment_real[i] = 0.0;
        }
        for(i=0;i<NVMCSample*LANCZOS2_POWER_COUNT;i++) {
          LS2SamplePower_real[i] = 0.0;
        }
      }else{
        for(i=0;i<LANCZOS2_MOMENT_COUNT+LANCZOS2_POWER_COUNT;i++) {
          LS2Moment[i] = 0.0;
        }
        for(i=0;i<NVMCSample*LANCZOS2_POWER_COUNT;i++) {
          LS2SamplePower[i] = 0.0;
        }
      }
      for(i=0;i<NVMCSample;i++) {
        LS2SampleWeight[i] = 0.0;
        LS2SampleValid[i] = 0;
      }
      LS2MomentBasisShift = 0.0;
    }
    if(NLanczosMode>0) {
      for(i=0;
          i<PowerLanczosSupportSampleCapacity *
                POWER_LANCZOS_SUPPORT_SAMPLE_WIDTH;
          i++) {
        PowerLanczosSupportSampleData[i] = 0.0;
      }
    }
  }
  return;
}

void calculateOptTransDiff(double complex *srOptO, const double complex ipAll) {
  int i,j;
  double complex ip;
  double complex *pfM;

  for(i=0;i<NQPOptTrans;++i) {
    ip = 0.0;
    pfM = PfM + i*NQPFix;
    for(j=0;j<NQPFix;++j) {
      ip += QPFixWeight[j] * pfM[j];
    }
    /* SROptO holds (O, i O) per parameter, as in SlaterElmDiff_fcmp. */
    srOptO[2*i]   = ip/ipAll;
    srOptO[2*i+1] = I*ip/ipAll;
  }

  return;
}

/* The leading row is sqrt(w) because O_0 = 1. It supplies the
 * second factor needed for the mean, while the diagonal already uses
 * the square of the stored column. Keep sample order in both reductions. */
static void calculateStoredOO(int start, int count) {
  const int real = AllComplexFlag == 0;
  const int rows = SRRows();
  const size_t offset = sampleSlot(start) * rows;
  if (!SRCompactMoments()) {
    SRStoredProduct(offset, count);
    return;
  }
  /* clearPhysQuantity has already reset the means and diagonal. */
  for (int j = 0; j < count; ++j) {
    const size_t column = offset + (size_t)j * rows;
    const double sqrtw = reweight == 1 || srCompactDirect
        ? (real ? SROptO_Store_real[column] : creal(SROptO_Store[column])) : 1.0;
#pragma omp parallel for
    for (int i = 0; i < rows; ++i) {
      if (real) {
        const double o = SROptO_Store_real[column+i];
        SROptOO_real[i] += sqrtw * o;
        SROptOO_real[rows+i] += o * o;
      } else {
        const double complex o = SROptO_Store[column+i];
        SROptOO[i] += sqrtw * o;
        SROptOO[rows+i] += creal(o) * creal(o) + cimag(o) * cimag(o);
      }
    }
  }
}

void calculateOO(double complex *srOptOO, double complex *srOptHO, const double complex *srOptO,
                 const double w, const double complex e, const int srOptSize){
  int i,j;
  double complex tmp;
  #pragma omp parallel for default(shared) private(j,tmp)
  //    private(i,j,tmp,srOptOO)
#pragma loop noalias
  for(j=0;j<2*srOptSize;j++) {
    tmp                            = w * srOptO[j];
    srOptOO[0*(2*srOptSize)+j]    += tmp;      // update O
    srOptOO[1*(2*srOptSize)+j]    += 0.0;      // update
    srOptHO[j]                    += e * tmp;  // update HO
  }

  #pragma omp parallel for default(shared) private(i,j,tmp)
#pragma loop noalias
  for(i=2;i<2*srOptSize;i++) {
    tmp            = w * srOptO[i];
    for(j=0;j<2*srOptSize;j++) {
      srOptOO[i*(2*srOptSize)+j] += w*(srOptO[j])*conj(srOptO[i]); // TBC
      //srOptOO[j+i*(2*srOptSize)] += w*(srOptO[j])*(srOptO[i]); // TBC
    }
  }

  return;
}

void calculateOO_real(double *srOptOO, double *srOptHO, const double *srOptO,
                 const double w, const double e, const int srOptSize) {
  double we=w*e;
  int m,n,incx,incy,lda;
  m=n=lda=srOptSize;
  incx=incy=1;

  /* OO[i][j] += w*O[i]*O[j] */
  M_DGER(&m, &n, &w, srOptO, &incx, srOptO, &incy, srOptOO, &lda);

  /* HO[i] += w*e*O[i] */
  M_DAXPY(&n, &we, srOptO, &incx, srOptHO, &incy);

  return;
}

void calculateQQQQ_real(double *qqqq, const double *lslq, const double w, const int nLSHam) {
  const int n=nLSHam*nLSHam*nLSHam*nLSHam;
  int rq,rp,ri,rj;
  int i,tmp;

  /* QQQQ[rq][rp][ri][rj] += w * LSLQ[rq][ri] * LSLQ[rp][rj] */
# pragma omp parallel for default(shared) private(i,tmp,rq,rp,ri,rj)
  for(i=0;i<n;++i) {
    rj = i%nLSHam;   tmp=i/nLSHam;
    ri = tmp%nLSHam; tmp=tmp/nLSHam;
    rp = tmp%nLSHam; tmp=tmp/nLSHam;
    rq = tmp%nLSHam;

    qqqq[i] += w * lslq[rq*nLSHam+ri] * lslq[rp*nLSHam+rj];
  }

  return;
}


void calculateQQQQ(double complex *qqqq, const double complex*lslq, const double w, const int nLSHam) {
  const int n=nLSHam*nLSHam*nLSHam*nLSHam;
  int rq,rp,ri,rj;
  int i,tmp;

  /* QQQQ[rq][rp][ri][rj] += w * LSLQ[rq][ri] * LSLQ[rp][rj] */
  # pragma omp parallel for default(shared) private(i,tmp,rq,rp,ri,rj)
  for(i=0;i<n;++i) {
    rj = i%nLSHam;   tmp=i/nLSHam;
    ri = tmp%nLSHam; tmp=tmp/nLSHam;
    rp = tmp%nLSHam; tmp=tmp/nLSHam;
    rq = tmp%nLSHam;

    qqqq[i] += w * conj(lslq[rq*nLSHam+ri]) * lslq[rp*nLSHam+rj];
   //fprintf(stdout, "Debug: qqqq[%d]= %lf, %lf \n", i, creal(qqqq[i]),cimag(qqqq[i]));
  }

  return;
}
#endif
