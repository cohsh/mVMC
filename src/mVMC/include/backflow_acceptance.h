#ifndef MVMC_BACKFLOW_ACCEPTANCE_H
#define MVMC_BACKFLOW_ACCEPTANCE_H
#include "metropolis.h"

/* Returns validity separately from the physical accept/reject decision.
 * A checked zero candidate is represented by newLog == -INFINITY. */
static inline int BFLogAcceptance(double projection, double newLog, double oldLog,
    double u, int *accept) {
  const MVMCMetropolisDecision decision =
      MetropolisLogDecision(oldLog, newLog, projection, 1.0, u);
  *accept = decision.accepted;
  return decision.valid;
}
#endif
