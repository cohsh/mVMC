/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CANONICAL_MATH_H
#define MVMC_CANONICAL_MATH_H
#include <float.h>
#include <math.h>
#ifdef __CUDACC__
#define MVMC_SCALAR __host__ __device__
#else
#define MVMC_SCALAR
#endif

MVMC_SCALAR static inline int chainRegular(double old, double next) {
  return isfinite(next) && next > sqrt(DBL_EPSILON) * old;
}

MVMC_SCALAR static inline double chargeFieldChange(double from, double to, double pair) {
  return to - from - pair;
}

MVMC_SCALAR static inline double gutzExponent(int removed, int added, double from, double to) {
  return removed * from + added * to;
}

MVMC_SCALAR static inline long double metropolisLog(double value) {
#ifdef __CUDA_ARCH__
  return log(value);
#else
  return logl((long double)value);
#endif
}

typedef struct {
  long double log_ratio;
  int valid;
  int accepted;
} MVMCMetropolisDecision;

/* The caller supplies one draw per proposal, including deterministic decisions.
 * proposal_ratio is q(reverse)/q(forward). Only the amplitude is squared.
 * Keep invalid inputs distinct from an exactly zero candidate amplitude. */
MVMC_SCALAR static inline MVMCMetropolisDecision realMetropolisDecision(
    double old_log, double new_log,
    double log_projection_ratio, double proposal_ratio, double draw) {
  MVMCMetropolisDecision result = {NAN, 0, 0};
  if (!isfinite(old_log) ||
      !isfinite(log_projection_ratio) || !isfinite(proposal_ratio) ||
      proposal_ratio <= 0.0 || !isfinite(draw) || draw < 0.0 || draw >= 1.0)
    return result;
  if (new_log == -INFINITY) {
    result.log_ratio = -INFINITY;
    result.valid = 1;
    return result;
  }
  if (!isfinite(new_log)) return result;

  result.log_ratio = 2.0L * ((long double)log_projection_ratio +
                            (long double)new_log -
                            (long double)old_log);
  if (proposal_ratio != 1.0) result.log_ratio += metropolisLog(proposal_ratio);
  if (isnan(result.log_ratio)) return result;
  result.valid = 1;
  /* Finite input logs represent a positive ratio even if it underflows
   * in linear space. A zero draw must therefore accept that ratio. */
  result.accepted = result.log_ratio >= 0.0L || draw == 0.0 ||
                    metropolisLog(draw) < result.log_ratio;
  return result;
}

#undef MVMC_SCALAR
#endif
