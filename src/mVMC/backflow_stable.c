/* Occupied opposite-spin pair matrix, shared by canonical rebuilds
 * and non-FSZ BackFlow (NSPGaussLeg == 1). In BackFlow,
 * the multi-row ratio formula subtracts O(||A^-1||) terms even for a
 * no-op; its error can grow as eps*kappa(A)^2. Evaluate the occupied
 * Pfaffian directly instead. Keep the row-local Slater construction.
 * A = [0 F; -F^T 0], A^-1 = [0 -F^-T; F^-1 0]. Invert F once and
 * mirror it to preserve skew symmetry. Pf(A) = (-1)^(Ne*(Ne-1)/2) det F.
 * The lower Slater triangle is authoritative, as in the full Pfaffian
 * evaluation with UPLO='U' and column-major -Slater^T. No conjugation.
 * All workspaces are local to the caller.
 */
#ifndef MVMC_OCCUPIED_PAIR_FACTORIZATION
#define MVMC_OCCUPIED_PAIR_FACTORIZATION
#include "include/backflow_stable.h"
#include "include/finite_complex.h"

enum { BF_FAIL_PROPOSAL=1, BF_FAIL_ACCEPT_LU, BF_FAIL_ACCEPT_INVERSE,
       BF_FAIL_ACCEPT_PF, BF_FAIL_FULL_PF, BF_FAIL_FULL_INVERSE, BF_FAIL_PERIODIC };
#ifdef MVMC_ENABLE_FAULT_INJECTION
static unsigned BFFailureMask, BFFailureNegativeMask, BFFailureNanMask, BFFailureConsumed;
static int BFFailureForceAccept;
static int BFInjectNumericalInfo(int stage, int globalQp, int info) {
  const unsigned bit=1u<<stage;
  if(globalQp != 0 || !(BFFailureMask & bit) || (BFFailureConsumed & bit)
      || (BFFailureNanMask & bit)) return info;
  BFFailureConsumed |= bit;
  return BFFailureNegativeMask & bit ? -4 : 1;
}
static int BFInjectNumericalNan(int stage, int globalQp) {
  const unsigned bit=1u<<stage;
  if(globalQp != 0 || !(BFFailureNanMask & bit) || (BFFailureConsumed & bit)) return 0;
  BFFailureConsumed |= bit;
  return 1;
}
#else
#define BFInjectNumericalInfo(stage,globalQp,info) (info)
#define BFInjectNumericalNan(stage,globalQp) 0
#endif

/* A normalized status is safe to aggregate with MPI_MAX; raw LAPACK info is
 * signed and must never be used as a collective severity. */
static int BFStatusFromLapack(int info) {
  return info < 0 ? BF_PF_INVALID_ARGUMENT : (info > 0 ? BF_PF_LAPACK_FAILURE : BF_PF_OK);
}

#define MVMC_PAIR_REAL 1
#include "include/pair_determinant.h"
#undef MVMC_PAIR_REAL

#define MVMC_PAIR_REAL 0
#include "include/pair_determinant.h"
#undef MVMC_PAIR_REAL

#endif
