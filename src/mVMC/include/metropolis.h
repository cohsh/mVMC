#ifndef MVMC_METROPOLIS_H
#define MVMC_METROPOLIS_H

#include "finite_complex.h"

#include "canonical_math.h"

static inline MVMCMetropolisDecision MetropolisLogDecision(
    double complex old_log, double complex new_log,
    double complex log_projection_ratio, double proposal_ratio, double draw) {
  if (!isfinite(cimag(old_log)) || !isfinite(cimag(new_log)) ||
      !isfinite(cimag(log_projection_ratio)))
    return (MVMCMetropolisDecision){NAN, 0, 0};
  return realMetropolisDecision(creal(old_log), creal(new_log),
                                creal(log_projection_ratio), proposal_ratio, draw);
}

/* Canonical moves have symmetric proposals and reject invalid inputs. */
static inline int MetropolisAccept(double complex old_log, double complex new_log,
                                   double complex log_projection_ratio, double draw) {
  return MetropolisLogDecision(old_log, new_log, log_projection_ratio, 1.0, draw).accepted;
}

#endif
