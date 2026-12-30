/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_SR_H
#define MVMC_CHAIN_SR_H

/* The caller supplies an unrotated, nonsingular, fixed-spin state and a
 * checked signed one-based orbital map. In contractSlaterComponent's
 * row-major convention, the projection weight and Pfaffian cancel against
 * the overlap. Only the up-down block contributes to d log Pf / d F.
 * Multiple site pairs can share a parameter. Keep the original electron
 * order and a single writer for this chain's zero-initialized column. */
static CHAIN_FN inline void chainDerivative(const ChainModel *m, const int *occupied,
                                           const double *inverse,
                                           double *slaterDerivative) {
  CHAIN_SYNC();
  const int n = m->n, pairs = n / 2;
  int first = 0, stride = 1, lane = 0, width = 1;
#ifdef __CUDACC__
  if (m->orbitalSchedule != ChainSerial) {
    width = warpSize;
    lane = CHAIN_LANE % width;
    if (m->orbitalSchedule == ChainUnique) {
      first = CHAIN_LANE / width;
      stride = CHAIN_WIDTH / width;
    }
  }
#endif
  if (CHAIN_LANE < width * stride) {
    for (int i = first; i < pairs; i += stride) {
      const int *map = m->orbital + (size_t)occupied[i] * m->sites;
      for (int j = pairs + lane; j < n; j += width) {
        const int key = map[occupied[j] - m->sites];
        const double entry = inverse[(size_t)i*n + j];
        slaterDerivative[(key > 0 ? key : -key) - 1] += key > 0 ? -entry : entry;
      }
#ifdef __CUDACC__
      /* The next up-spin electron may share a slot with this one. */
      if (m->orbitalSchedule == ChainRowUnique) __syncwarp();
#endif
    }
  }
  CHAIN_SYNC();
}

/* The last vector is HO. Compact storage needs only O0*Oi and Oi*Oi
 * before it. Stored dense SR forms OO with the existing matrix product.
 * Every chain visit has unit weight. Normalize once in SRReduceMoments. */
static CHAIN_FN inline double chainMoment(const ChainModel *m, size_t element) {
  const size_t rows = m->rows, i = element % rows;
  const int ho = element >= (size_t)m->momentCount - rows;
  const size_t j = m->compact && element >= rows ? i : element / rows;
  double sum = 0.0;
  for (int s = 0; s < m->samples; ++s) {
    const double *o = m->columns + (size_t)s * rows;
    const double right = ho ? m->energy[s] : o[j];
#ifdef __CUDA_ARCH__
    sum = __dadd_rn(sum, __dmul_rn(o[i], right));
#else
    const volatile double term = o[i] * right;
    sum += term;
#endif
  }
  return sum;
}

#endif
