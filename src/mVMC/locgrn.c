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
 * local Green Functions
 *-------------------------------------------------------------
 * by Satoshi Morita
 *-------------------------------------------------------------*/
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include "locgrn.h"
#include "locgrn_real.h"
#include "nbody_operator.h"
#include "qp_real.h"
#include "projection.h"
#include "rbm.h"
#include "pfupdate.h"
#include "pfupdate_two_fcmp.h"
#include "qp.h"
#include "sector_projection.h"
#include "fixed_green_products.h"

typedef struct {
  NBodyOccupationCheck occupation;
  const FixedGreenProducts *products;
} FixedSzObservation;

typedef struct {
  int create, destroy, spin;
} FixedSzHop;

/* Valid orbital labels occupy exactly two spin-major runs. Contractions
 * between spin-preserving hops leave the two ends in the same run. */
static inline FixedSzHop fixedSzUnpack(int to, int from) {
  const int spin = from >= Nsite;
  const int offset = spin ? Nsite : 0;
  return (FixedSzHop){to - offset, from - offset, spin};
}

/* Reduce the ordered operator before constructing any proposed matrix.
 * A surviving product visits each source and destination at most once.
 * Both arithmetic modes use the original electron order for the Pfaffian. */
static double complex fixedSzGreenHops(
    int n, const int *to, const int *from, int *rows, double complex ip,
    int *idx, const int *cfg, int *num, const int *proj, int *nextProj,
    const double complex *rbm, double complex *nextRbm,
    double *buffer, double complex *zbuffer, double *rwork, const ProjectionTransfer *transfer,
    const FixedGreenProducts *products) {
  for (int k = 0; k < n; ++k) {
    const int electron = cfg[from[k]];
    if (electron < 0 || electron >= Ne) return NAN;
    const FixedSzHop hop = fixedSzUnpack(to[k], from[k]);
    rows[k] = electron + hop.spin * Ne;
    if (idx[rows[k]] != hop.destroy) return NAN;
    if (n == 1 && !IsSectorPreserved_1hopPre(hop.create, hop.destroy, hop.spin, num))
      return 0.0;
  }
  const int useRBM = buffer ? rbm != NULL : FlagRBM;
  if (useRBM && (!rbm || !nextRbm)) return NAN;
  if (n != 1) transfer = NULL;
  if (n != 2 || !products || !products->table) products = NULL;
  /* Exchanging opposite spins leaves every charge and double occupancy
   * unchanged. Spin-dependent correlators still need both updates. */
  const int invariant = products && products->chargeOnly &&
      to[0] % Nsite == from[1] % Nsite && to[1] % Nsite == from[0] % Nsite;
  unsigned *changed = transfer ? transfer->changed : NULL;
  const double *field = transfer ? transfer->field : NULL;
  double fieldRatio = 0.0;

  /* Apply the rightmost operator first, retaining the incremental updates
   * for one and two hops. Longer products need only the final counts. */
  for (int k = n - 1; k >= 0; --k) {
    const FixedSzHop hop = fixedSzUnpack(to[k], from[k]);
    idx[rows[k]] = hop.create;
    num[from[k]] = 0;
    num[to[k]] = 1;
    if (n <= 2 && !invariant) {
      if (field)
        fieldRatio = projectionFieldRatio(field, hop.destroy, hop.create, hop.spin, num);
      else
        updateProjection(hop.destroy, hop.create, hop.spin, hop.spin, nextProj,
                         k == n - 1 ? proj : nextProj, num, changed);
      if (useRBM)
        UpdateRBMCnt(hop.destroy, hop.create, hop.spin, nextRbm, k == n - 1 ? rbm : nextRbm, num);
    }
  }

  double complex value = 0.0;
  if (n == 1 || IsSectorStateAllowed(num)) {
    int pair[2];
    const int *order = rows;
    if (n == 2) {
      /* Keep the original row order of the rank-two ratio. */
      pair[0] = rows[1];
      pair[1] = rows[0];
      order = pair;
    } else if (n > 2) {
      MakeProjCnt(nextProj, num);
      if (useRBM) MakeRBMCnt(nextRbm, num);
    }
    const double projection = invariant ? 1.0 : field ? fieldRatio : projectionRatio(nextProj, proj, changed);
    if (buffer) {
      double ratio = projection;
      if (useRBM) ratio *= creal(RBMRatio(nextRbm, rbm));
      if (n == 1) {
        /* Select the serial rank-one kernel once per transfer. The
         * Hamiltonian already distributes operators across workers. */
#ifdef MVMC_CUDA_HOPS
        if (transfer && transfer->ratios) {
          for (int q = 0; q < NQPFull; ++q)
            buffer[q] = transfer->ratios[q] * PfM_real[q];
        } else
#endif
          ProposeRows_real(order[0], -1, idx, NULL, 0, NQPFull, buffer, NULL, 0);
      } else {
        for (int q = 0; q < NQPFull; ++q) {
          if (products && fixedGreenPair(products, q, order, to, from, buffer + q)) continue;
          buffer[q] = ClassicProposalComponent_real(
              q, q, idx, n, order, buffer + NQPFull, NULL);
        }
      }
      CheckClassicTransition(idx, 0, NQPFull, buffer, NULL);
      value = ratio * CalculateIP_real(buffer, 0, NQPFull, MPI_COMM_SELF) / creal(ip);
    } else {
      double complex ratio = projection;
      if (useRBM) ratio *= RBMRatio(nextRbm, rbm);
      for (int q = 0; q < NQPFull; ++q)
        zbuffer[q] = ClassicProposalComponent(
            q, q, idx, n, order, zbuffer + NQPFull, rwork);
      CheckClassicTransition(idx, 0, NQPFull, NULL, zbuffer);
      value = conj(ratio * CalculateIP_fcmp(zbuffer, 0, NQPFull, MPI_COMM_SELF) / ip);
    }
  }
  /* Also restore on a forbidden final sector or a failed factorization. */
  for (int k = 0; k < n; ++k) {
    idx[rows[k]] = fixedSzUnpack(to[k], from[k]).destroy;
    num[from[k]] = 1;
    num[to[k]] = 0;
  }
  return value;
}

/* buffer or zbuffer holds NQPFull + n*Nsize scalars, nextProj holds NProj
 * integers. Keep short products on the stack without recursion or VLAs. */
static double complex fixedSzGreenTerm(
    int n, const int *rsi, const int *rsj, double complex ip,
    int *idx, const int *cfg, int *num, const int *proj, int *nextProj,
    const double complex *rbm, double complex *nextRbm,
    double *buffer, double complex *zbuffer, double *rwork,
    FixedSzObservation *observation, const ProjectionTransfer *transfer) {
  enum { inlineOrder = 8 };
  int local[3 * inlineOrder];
  if (n < 1 || !rsi || !rsj || !num || !cfg || !idx || (!buffer && !zbuffer) ||
      (size_t)n > SIZE_MAX / sizeof(int) / 3) return NAN;
  for (int k = 0; k < n; ++k) {
    if (rsi[k] < 0 || rsi[k] >= Nsite2 || rsj[k] < 0 || rsj[k] >= Nsite2)
      return NAN;
    if ((rsi[k] >= Nsite) != (rsj[k] >= Nsite)) return 0.0;
  }
  /* One-body and disjoint two-body estimators are hot paths. No operator
   * crosses an equal orbital here, so no anticommutator is needed. */
  if (n == 1 && rsi[0] == rsj[0]) return num[rsi[0]];
  if (n == 1 || (n == 2 && rsi[0] != rsj[0] && rsi[1] != rsj[1] &&
                 rsi[0] != rsi[1] && rsj[0] != rsj[1] &&
                 rsi[0] != rsj[1] && rsj[0] != rsi[1])) {
    for (int k = 0; k < n; ++k)
      if (num[rsi[k]] || !num[rsj[k]]) return 0.0;
    return fixedSzGreenHops(n, rsi, rsj, local, ip, idx, cfg, num, proj, nextProj,
                            rbm, nextRbm, buffer, zbuffer, rwork, transfer,
                            observation ? observation->products : NULL);
  }
  int *to = n <= inlineOrder ? local : malloc(3 * sizeof(int) * (size_t)n);
  if (!to) return NAN;
  int *from = to + n;
  int *rows = from + n;
  NBodyReduction reduced;
  double complex value = NAN;
  NBodyOccupationCheck *checked = observation ? &observation->occupation : NULL;
  if (ReduceNBodyTermImpl(n, rsi, rsj, num, Nsite2, to, from, n, &reduced, checked) == 0) {
    if (reduced.kind == NBODY_REDUCED_ZERO) value = 0.0;
    if (reduced.kind == NBODY_REDUCED_SCALAR) value = reduced.sign;
    if (reduced.kind == NBODY_REDUCED_HOPS)
      value = reduced.sign * fixedSzGreenHops(
          reduced.order, to, from, rows, ip, idx, cfg, num, proj, nextProj,
          rbm, nextRbm, buffer, zbuffer, rwork, NULL, NULL);
  }
  if (to != local) free(to);
  return value;
}

static inline double complex fixedSzGreenShort(
    FixedSzHop first, const FixedSzHop *second, double complex ip,
    int *idx, const int *cfg, int *num, const int *proj, int *nextProj,
    const double complex *rbm, double complex *nextRbm,
    double *buffer, double complex *zbuffer, FixedSzObservation *observation,
    const ProjectionTransfer *transfer) {
  int to[2] = {first.create + first.spin * Nsite};
  int from[2] = {first.destroy + first.spin * Nsite};
  if (second) {
    to[1] = second->create + second->spin * Nsite;
    from[1] = second->destroy + second->spin * Nsite;
  }
  return fixedSzGreenTerm(second ? 2 : 1, to, from, ip, idx, cfg, num, proj, nextProj,
                              rbm, nextRbm, buffer, zbuffer, NULL, observation, transfer);
}

/* Keep the four public signatures and a single conversion to orbital
 * labels. The buffer type selects the existing proposal kernel. */
#define MVMC_ONE_HOP int ri, int rj, int s
#define MVMC_TWO_HOPS int ri, int rj, int rk, int rl, int s, int t
#define MVMC_SECOND_HOP (&(FixedSzHop){rk, rl, t})
#define MVMC_GREEN_SHORT(name, type, sites, second, realWork, complexWork) \
  type name(sites, type ip, int *idx, const int *cfg, int *num, const int *proj, \
            int *nextProj, const double complex *rbm, double complex *nextRbm, \
            type *work) { \
    return (type)fixedSzGreenShort((FixedSzHop){ri, rj, s}, second, ip, \
                                   idx, cfg, num, proj, nextProj, rbm, nextRbm, \
                                   realWork, complexWork, NULL, NULL); \
  }

MVMC_GREEN_SHORT(GreenFunc1, double complex, MVMC_ONE_HOP, NULL, NULL, work)
MVMC_GREEN_SHORT(GreenFunc2, double complex, MVMC_TWO_HOPS, MVMC_SECOND_HOP, NULL, work)
MVMC_GREEN_SHORT(GreenFunc1_real, double, MVMC_ONE_HOP, NULL, work, NULL)
MVMC_GREEN_SHORT(GreenFunc2_real, double, MVMC_TWO_HOPS, MVMC_SECOND_HOP, work, NULL)
#undef MVMC_GREEN_SHORT
#undef MVMC_SECOND_HOP
#undef MVMC_TWO_HOPS
#undef MVMC_ONE_HOP

double complex GreenFuncN(int n, int *rsi, int *rsj, double complex ip,
                          int *idx, const int *cfg, int *num, const int *proj,
                          const double complex *rbm, double complex *nextRbm,
                          double complex *buffer, int *nextProj, double *rwork) {
  return fixedSzGreenTerm(n, rsi, rsj, ip, idx, cfg, num, proj, nextProj,
                          rbm, nextRbm, NULL, buffer, rwork, NULL, NULL);
}
