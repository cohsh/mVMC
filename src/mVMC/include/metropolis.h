#ifndef MVMC_METROPOLIS_H
#define MVMC_METROPOLIS_H

#include "finite_complex.h"

typedef struct {
  long double log_ratio;
  int valid;
  int accepted;
} MVMCMetropolisDecision;

/* The caller supplies one draw per proposal, including deterministic decisions.
 * proposal_ratio is q(reverse)/q(forward). Only the amplitude is squared.
 * Keep invalid inputs distinct from an exactly zero candidate amplitude. */
static inline MVMCMetropolisDecision MetropolisLogDecision(
    double complex old_log, double complex new_log,
    double complex log_projection_ratio, double proposal_ratio, double draw) {
  MVMCMetropolisDecision result = {NAN, 0, 0};
  if (!finite_complex(old_log) || !isfinite(cimag(new_log)) ||
      !finite_complex(log_projection_ratio) || !isfinite(proposal_ratio) ||
      proposal_ratio <= 0.0 || !isfinite(draw) || draw < 0.0 || draw >= 1.0)
    return result;
  if (creal(new_log) == -INFINITY) {
    result.log_ratio = -INFINITY;
    result.valid = 1;
    return result;
  }
  if (!isfinite(creal(new_log))) return result;

  result.log_ratio = 2.0L * ((long double)creal(log_projection_ratio) +
                            (long double)creal(new_log) -
                            (long double)creal(old_log));
  if (proposal_ratio != 1.0) result.log_ratio += logl((long double)proposal_ratio);
  if (isnan(result.log_ratio)) return result;
  result.valid = 1;
  /* Finite input logs represent a positive ratio even if it underflows
   * in linear space. A zero draw must therefore accept that ratio. */
  result.accepted = result.log_ratio >= 0.0L || draw == 0.0 ||
                    logl((long double)draw) < result.log_ratio;
  return result;
}

/* Canonical moves have symmetric proposals and reject invalid inputs. */
static inline int MetropolisAccept(double complex old_log, double complex new_log,
                                   double complex log_projection_ratio, double draw) {
  return MetropolisLogDecision(old_log, new_log, log_projection_ratio, 1.0, draw).accepted;
}

#endif
