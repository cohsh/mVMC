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
 * Stochastic Reconfiguration method
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/

// #define _DEBUG_STCOPT

#include <float.h>
#include "stcopt.h"
#include "gc_size.h"
#include "stcopt_cg_layout.h"

/* OO and HO form one contiguous reduction, followed by a native O vector.
 * The derivative kernels also need 2*SROptSize complex entries for a real
 * wave function. Only that linear scratch vector is separate in this case. */
typedef struct {
  int rows;
  int moments;
  size_t elements;
} SRLayout;

static inline int SRRows(void) {
  /* ReadDef bounds 2*(NPara+1) before setting SROptSize. */
  return AllComplexFlag == 0 ? SROptSize : 2*SROptSize;
}

enum { SR_DEFAULT, SR_AUTO, SR_SAMPLE, SR_DIRECT, SR_AUTO_DIRECT };
static int srChoice;

static int SRRequestedSolver(void) {
  const char *mode = getenv("MVMC_SR_SOLVER");
  if (!mode || !*mode || !strcmp(mode, "cg")) return SR_DEFAULT;
  if (!strcmp(mode, "auto")) return SR_AUTO;
  if (!strcmp(mode, "auto-direct")) return SR_AUTO_DIRECT;
  if (!strcmp(mode, "sample")) return SR_SAMPLE;
  if (!strcmp(mode, "direct")) return SR_DIRECT;
  return -1;
}

static int SRGramSupported(void) {
  return !FlagGrandCanonical && NSplitSize == 1;
}

static int SRGramColumns(int ranks) {
  const int parts = AllComplexFlag ? 2 : 1;
  return NVMCSample > 0 && NVMCSample <= INT_MAX / ranks / parts
      ? NVMCSample * ranks * parts : 0;
}

/* Screen both the storage decision and the actual active map. The
 * factor needs a square buffer per rank. The measured columns are local. */
static const char *SRGramRestriction(int n, int ranks, int sample, int automatic, int limit) {
  const int m = SRGramColumns(ranks);
  const int order = sample ? m : n, inner = sample ? n : m;
  if (!SRGramSupported()) return "unsupported";
  if (order < 1 || order > inner || (automatic && order > inner / 2)) return "dimensions";
  if (ranks > 1) {
    const int block = SRGramBlock(n, ranks);
    const int local = SRGramColumns(1);
    if ((long long)order * order + (sample ? m : 0) > INT_MAX ||
        (sample && (long long)block * local > INT_MAX))
      return "dimensions";
    if (automatic && (long long)order * order > (long long)n * local) return "cost";
  }
  if (automatic && NSRCG && !SRAutoGramFits(order, inner, sample, limit, ranks)) return "cost";
  return NULL;
}

static int SRPositiveShift(void) {
  return isfinite(DSROptStaDel) && DSROptStaDel > 0.0;
}

/* Decide the storage layout once, before allocating any moment buffers.
 * The parent communicator owns the reduction, even for split sampling. */
static int srCompactDirect;
static const char *srDirectReason;

static const char *SRDirectRestriction(int size) {
  if (reweight || SRFlag) return "unsupported";
  if (NStoreO != 1) return "storage";
  /* The conventional diagonal is variance * (1 + shift). A shift
   * rounded away in this sum cannot regularize the direct system. */
  if (!SRPositiveShift() || 1.0 + DSROptStaDel == 1.0) return "shift";
  return SRGramRestriction(SRRows() - (AllComplexFlag ? 2 : 1), size, 1, 1, 0);
}

static void SRConfigureStorage(MPI_Comm comm) {
  int size;
  MPI_Comm_size(comm, &size);
  /* All ranks must agree on the layout before the first reduction. */
  srChoice = SRRequestedSolver();
  if (size > 1) MPI_Bcast(&srChoice, 1, MPI_INT, 0, comm);
  const int requested = !NSRCG && (srChoice == SR_AUTO_DIRECT || srChoice == SR_AUTO);
  srDirectReason = requested ? SRDirectRestriction(size) : NULL;
  srCompactDirect = requested && !srDirectReason;
}

static int SRCompactMoments(void) {
  return NSRCG || srCompactDirect;
}

static SRLayout SRBufferLayout(void) {
  SRLayout layout;
  layout.rows = SRRows();
  const size_t rows = (size_t)layout.rows;
  const size_t overlap = GCCheckedMulSize(rows, SRCompactMoments() ? 2 : rows);
  /* Both the workspace and the MPI reduction accept an int count. */
  layout.moments = GCCheckedSizeToInt(GCCheckedAddSize(overlap, rows),
                                      "SR moments");
  layout.elements = GCCheckedAddSize((size_t)layout.moments, rows);
  return layout;
}

/* Direct SR retains the interleaved parameter slots used by OptFlag and
 * SRinfo. An imaginary slot of a real wave function is a virtual zero. */
static inline int SRDirectRow(int slot) {
  if (AllComplexFlag != 0) return slot + 2;
  return slot % 2 == 0 ? slot / 2 + 1 : -1;
}

static inline double SRDirectMoment(size_t index) {
  return AllComplexFlag == 0 ? SROptOO_real[index] : creal(SROptOO[index]);
}

static inline double SRStoredVariance(int row) {
  const double mean = SRDirectMoment(row);
  return SRDirectMoment(SRRows() + (size_t)row) - mean * mean;
}

static inline double SRDirectCovariance(int pi, int pj) {
  const int i = SRDirectRow(pi), j = SRDirectRow(pj);
  if (i < 0 || j < 0) return 0.0;
  return SRDirectMoment((size_t)i * SRRows() + j)
       - SRDirectMoment(i) * SRDirectMoment(j);
}

static inline double SRDirectMatrix(int pi, int pj) {
  const double value = SRDirectCovariance(pi, pj);
  return pi == pj ? value * (1.0 + DSROptStaDel) : value;
}

static inline double SRDirectEnergyMoment(int row) {
  return AllComplexFlag == 0 ? SROptHO_real[row] : creal(SROptHO[row]);
}

static inline double SRDirectRHS(int pi, double scale) {
  const int i = SRDirectRow(pi);
  if (i < 0) return 0.0;
  return scale * 2.0 * (SRDirectEnergyMoment(i)
                       - SRDirectEnergyMoment(0) * SRDirectMoment(i));
}

/* Both the conventional local solve and the smaller Gram system use
 * the upper triangle and overwrite their sole right-hand side. */
static int SRSolvePositive(int order, double *matrix, double *rhs) {
  const int one = 1;
  int info;
  M_DPOSV("U", &order, &one, matrix, &order, rhs, &order, &info);
  return info;
}

/* Only real CG packs its parameter map. Every other solver uses the
 * interleaved real and imaginary slots of OptFlag, even for real states. */
typedef struct {
  int count, fixed, cut, stride;
  double maximum, minimum;
  int *slots;
} SRActiveSet;

static double SRThreshold(const SRActiveSet *set) {
  return set->maximum * DSROptRedCut;
}

static SRActiveSet SRSelectParameters(const double *diagonal, int stride) {
  SRActiveSet set = {.stride = stride};
  const int slots = 2 * NPara / stride;
  set.slots = GCCheckedMalloc(GCCheckedMulSize(slots, sizeof(*set.slots)), "SR slots");
  if (diagonal && slots) {
    set.minimum = set.maximum = diagonal[0];
    for (int i = 1; i < slots; ++i) {
      if (diagonal[i] > set.maximum) set.maximum = diagonal[i];
      if (diagonal[i] < set.minimum) set.minimum = diagonal[i];
    }
  }
  const double threshold = SRThreshold(&set);
  for (int i = 0; i < slots; ++i) {
    if (OptFlag[i * stride] != 1) ++set.fixed;
    else if (diagonal && diagonal[i] < threshold) ++set.cut;
    else set.slots[set.count++] = i;
  }
  return set;
}

/* Reduced moments and flags agree across the communicator. No rank should
 * enter LAPACK, ScaLAPACK or CG when the active system is empty. */
static int SRSkipEmpty(const SRActiveSet *set, int rank) {
  if (set->count) return 0;
  static int warned = 0;
  if (rank == 0 && !warned) {
    fprintf(stderr, "warning: %s has no active variational parameter "
            "(%d of %d parameter slots fixed by OptFlag, %d removed by "
            "DSROptRedCut); the parameter update is skipped.\n",
            NSRCG ? "SR-CG" : "Direct SR", set->fixed, set->fixed + set->cut, set->cut);
    warned = 1;
  }
  return 1;
}

static void SRWriteInfo(const SRActiveSet *set, const double *update, int info) {
  int largest = -1;
  double maximum = 0.0;
  for (int i = 0; i < set->count; ++i) {
    if (i == 0 || fabs(update[i]) > fabs(maximum)) {
      maximum = update[i];
      largest = set->slots[i];
    }
  }
  fprintf(FileSRinfo, "%5d %5d %5d %5d % .5e % .5e % .5e %5d",
          NPara, set->count, set->fixed, set->cut, set->maximum, set->minimum,
          maximum, largest);
  if (NSRCG) fprintf(FileSRinfo, " %d", info);
  fputc('\n', FileSRinfo);
}

/* A CG iteration count or fallback marker is diagnostic. LAPACK returns
 * a nonzero status on failure, which must reach the caller unchanged. */
static int SRRecordStep(const SRActiveSet *set, const double *update,
                        int info, int rank, MPI_Comm comm) {
  if (rank == 0) {
    if (!NSRCG && info) fprintf(stderr, "StcOpt: DPOSV info=%d\n", info);
    SRWriteInfo(set, update, info);
    if (NSRCG) info = 0;
    for (int i = 0; i < set->count; ++i) {
      if (!isfinite(update[i])) {
        fprintf(stderr, "StcOpt: r[%d]=%.10lf\n", i, update[i]);
        if (!info) info = 1;
        break;
      }
    }
  }
  MPI_Bcast(&info, 1, MPI_INT, 0, comm);
  if (info && NSRCG) {
    if (rank == 0)
      fprintf(stderr, "%s: SR-CG produced non-finite parameter updates. %s.\n",
              NSRCGAbortOnFail ? "error" : "warning",
              NSRCGAbortOnFail ? "Abort" : "Skip this parameter update");
    if (NSRCGAbortOnFail) MPI_Abort(comm, EXIT_FAILURE);
  }
  return info;
}

static void SRApplyStep(const SRActiveSet *set, const double *update,
                        int info, int rank) {
  if (!info && rank == 0) {
    /* Both coordinates of a complex parameter can be present. */
    for (int i = 0; i < set->count; ++i) {
      const int slot = set->slots[i] * set->stride;
      if (slot % 2) Para[slot / 2] += update[i] * I;
      else Para[slot / 2] += update[i];
    }
  }
  free(set->slots);
}

static int SRFinishStep(const SRActiveSet *set, const double *update,
                        int info, int rank, MPI_Comm comm) {
  info = SRRecordStep(set, update, info, rank, comm);
  SRApplyStep(set, update, info, rank);
  return info;
}

/* Build the same overlap for an ordinary direct solve and a retry. */
static void SRStoredProduct(size_t offset, int count) {
  const int rows = SRRows();
  if (AllComplexFlag) {
    const double complex one = 1.0, zero = 0.0;
    double complex *o = SROptO_Store + offset;
    M_ZGEMM("N", "C", &rows, &rows, &count, &one, o, &rows,
            o, &rows, &zero, SROptOO, &rows);
  } else {
    const double one = 1.0, zero = 0.0;
    double *o = SROptO_Store_real + offset;
    M_DGEMM("N", "T", &rows, &rows, &count, &one, o, &rows,
            o, &rows, &zero, SROptOO_real, &rows);
  }
}

static void SRReduceMoments(size_t count, MPI_Comm comm);
static const char *SRTryDirectSample(const SRActiveSet *set, double *update, MPI_Comm comm);

static SRActiveSet SRSelectDirect(double *diagonal, int compact) {
  StartTimer(50);
#pragma omp parallel for
  for (int pi = 0; pi < 2*NPara; ++pi) {
    const int row = SRDirectRow(pi);
    diagonal[pi] = compact ? (row < 0 ? 0.0 : SRStoredVariance(row))
                           : SRDirectCovariance(pi, pi);
  }
  const SRActiveSet set = SRSelectParameters(diagonal, 1);
  StopTimer(50);
  return set;
}

/* Scalar sums and DGEMM need not round alike. Allow for errors in both
 * the selected variance and the maximum that sets the cutoff. A virtual
 * imaginary slot has no stored column and must never reach the packer. */
static int SRUncertainSelection(const SRActiveSet *set, const double *diagonal, int samples) {
  const double threshold = SRThreshold(set);
  double largest = 0.0;
  for (int row = 1; row < SRRows(); ++row)
    largest = fmax(largest, SRDirectMoment((size_t)SRRows() + row));
  const double margin = 16.0 * DBL_EPSILON * samples * largest
                        * (1.0 + fabs(DSROptRedCut));
  if (!isfinite(threshold) || !isfinite(margin)) return 1;
  for (int pi = 0; pi < 2*NPara; ++pi) {
    if (OptFlag[pi] != 1) continue;
    if (fabs(diagonal[pi] - threshold) <= margin ||
        (SRDirectRow(pi) < 0 && threshold <= 0.0)) return 1;
  }
  return 0;
}

int StochasticOpt(MPI_Comm comm) {
  int rank;
  MPI_Comm_rank(comm, &rank);
  double *update = GCCheckedMalloc(GCCheckedMulSize(2*(size_t)SROptSize,
                                                   sizeof(*update)), "direct SR update");
  SRActiveSet set = SRSelectDirect(update, srCompactDirect);
  const char *reason = srDirectReason;
  int info = 0;
  if (srCompactDirect) {
    StartTimer(51);
    int size;
    MPI_Comm_size(comm, &size);
    reason = SRGramRestriction(set.count, size, 1, 1, 0);
    if (!reason && SRUncertainSelection(&set, update, SRGramColumns(size))) reason = "cutoff";
    if (!reason) reason = SRTryDirectSample(&set, update, comm);
    StopTimer(51);
  }
  if (!srCompactDirect || reason) {
    double *compact = SROptOO_real;
    double complex *zcompact = SROptOO;
    if (srCompactDirect) {
      /* Recreate just OO. HO is already normalized and remains in the
       * original allocation. No resampling or second parameter update. */
      free(set.slots);
      const int rows = SRRows();
      const size_t count = GCCheckedMulSize(rows, rows);
      const size_t width = AllComplexFlag ? sizeof(*SROptOO) : sizeof(*SROptOO_real);
      void *overlap = GCCheckedMalloc(GCCheckedMulSize(count, width), "direct SR retry");
      if (AllComplexFlag) SROptOO = overlap;
      else SROptOO_real = overlap;
      SRStoredProduct(0, NVMCSample);
      SRReduceMoments(count, comm);
      set = SRSelectDirect(update, 0);
    }
    if (reason && rank == 0)
      fprintf(stderr, "SR solver: direct active=%d samples=%d reason=%s\n",
              set.count, NVMCSample, reason);
    StartTimer(51);
    if (!SRSkipEmpty(&set, rank)) info = stcOptMain(update, set.count, set.slots, comm);
    StopTimer(51);
    if (srCompactDirect) {
      if (AllComplexFlag) free(SROptOO);
      else free(SROptOO_real);
      SROptOO = zcompact;
      SROptOO_real = compact;
    }
  }
  StartTimer(52);
  info = SRFinishStep(&set, update, info, rank, comm);
  free(update);
  StopTimer(52);
  return info;
}
