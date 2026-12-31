/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CHAIN_HOST_H
#define MVMC_CHAIN_HOST_H
#include "chain_step.h"

static void chainError(const char *reason) {
  fprintf(stderr, "Error: MVMC_CHAINS %s. No partial ensemble will be used.\n", reason);
  MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
}

static int chainOrbital(int site, int spin) {
  if (site < 0 || site >= Nsite || (spin != 0 && spin != 1))
    chainError("invalid site or spin");
  return site + spin*Nsite;
}

static int chainNumber(const int *row) {
  if (row[0] != row[2] || row[1] != row[3]) chainError("requires density products");
  return chainOrbital(row[0], row[1]);
}

/* Orbitals shared by up-spin sites must be accumulated by the same
 * warp. Use the least site as the representative of each component. */
static int chainRoot(int *group, int i) {
  while (group[i] != i) {
    group[i] = group[group[i]];
    i = group[i];
  }
  return i;
}

/* A sign changes the derivative, but not the destination slot. Establish
 * the strongest race-free layout from the actual map once per run. */
static int chainOrbitalSchedule(const ChainModel *m) {
  int *seen = calloc((size_t)NSlater, sizeof(*seen));
  if (!seen) return ChainSerial;
  int *group = m->group;
  int order = ChainUnique;
  for (int i = 0; i < m->sites && order != ChainSerial; ++i) {
    group[i] = i;
    for (int j = 0; j < m->sites; ++j) {
      const int k = abs(m->orbital[(size_t)i*m->sites+j]) - 1;
      if (seen[k] == i+1) {
        order = ChainSerial;
        break;
      }
      if (seen[k]) {
        order = ChainRowUnique;
        const int a = chainRoot(group, i), b = chainRoot(group, seen[k]-1);
        if (a != b) group[a > b ? a : b] = a < b ? a : b;
      }
      seen[k] = i+1;
    }
  }
  if (order == ChainRowUnique) {
    /* Parents have smaller indices, so their final labels are ready. */
    int groups = 0;
    for (int i = 0; i < m->sites; ++i)
      group[i] = group[i] == i ? groups++ : group[group[i]];
  }
  free(seen);
  return order;
}

static int chainCompareTransferKeys(const void *left, const void *right) {
  const uint64_t a = *(const uint64_t *)left, b = *(const uint64_t *)right;
  return (a > b) - (a < b);
}

/* Each signed edge needs its own reverse, even when opposite signs
 * cancel in the Hamiltonian. Borrow the first walker's term workspace
 * before sampling so the physical operator order stays unchanged. */
static void chainCheckControlTransfers(const ChainModel *m) {
  uint64_t *keys = (uint64_t *)(void *)m->terms;
  size_t count = 0;
  for (int k = 0; k < m->nt; ++k) {
    const ChainHop h = m->hop[k];
    if (h.from == h.dest) continue;
    if (fabs(m->hopping[k]) != 1.0)
      chainError("controls require unit-magnitude off-diagonal transfers");
    const int reverse = h.from > h.dest;
    const int lo = reverse ? h.dest : h.from, hi = reverse ? h.from : h.dest;
    /* chainBind already checked storage for the larger Slater table. */
    const size_t pair = chainGreenIndex(m->sites, lo, hi);
    keys[count++] = 4*pair + 2*(m->hopping[k] < 0) + reverse;
  }
  qsort(keys, count, sizeof(*keys), chainCompareTransferKeys);
  for (size_t k = 0; k < count;) {
    const uint64_t group = keys[k] >> 1;
    int balance = 0;
    do {
      balance += (keys[k++] & 1u) ? -1 : 1;
    } while (k < count && (keys[k] >> 1) == group);
    if (balance) chainError("controls require matching reverse transfers for each sign");
  }
}

/* A state of fixed spins uses only the amplitudes between opposite spins.
 * Check the complete antisymmetric table once per parameter set. */
static void chainPairing(ChainModel *m) {
  const size_t sites = m->sites, width = 2*sites;
  for (size_t i = 0; i < sites; ++i)
    for (size_t j = 0; j < sites; ++j) {
      const double value = SlaterElm_real[i*width + sites+j];
      if (!isfinite(value) || SlaterElm_real[(sites+j)*width + i] != -value ||
          SlaterElm_real[i*width + j] != 0.0 || SlaterElm_real[(sites+i)*width + sites+j] != 0.0)
        chainError("requires finite antisymmetric pairs of opposite spins");
      m->pairing[i*sites+j] = value;
    }
}

static void chainOperators(ChainModel *m) {
  chainPairing(m);
  memset(m->onsite, 0, (size_t)Nsite*sizeof(double));
  for (int k = 0; k < NCoulombIntra; ++k)
    m->onsite[chainOrbital(CoulombIntra[k], 0)] += ParaCoulombIntra[k];
  m->fullGreen = m->ng == 2LL*m->sites*m->sites;
  for (int k = 0; k < m->nt+m->ng; ++k) {
    const int *op = k < m->nt ? Transfer[k] : CisAjsIdx[k-m->nt];
    if (op[1] != op[3]) chainError("requires spin-conserving hops");
    m->hop[k] = (ChainHop){chainOrbital(op[2], op[3]), chainOrbital(op[0], op[1])};
    if (k < m->nt) m->hopping[k] = creal(ParaTransfer[k]);
    else if (m->fullGreen && chainGreenIndex(m->sites, m->hop[k].from, m->hop[k].dest)
                              != (size_t)(k - m->nt)) m->fullGreen = 0;
  }
  if (m->useControls == 1) chainCheckControlTransfers(m);
  for (int k = 0; k < m->nd; ++k) {
    const int *a, *b;
    if (k < NCisAjsCktAltDC) {
      a = CisAjsCktAltDCIdx[k];
      b = a + 4;
    } else {
      const int j = k - NCisAjsCktAltDC;
      if (NBodyGN[j] != 2) chainError("requires two density factors");
      a = NBodyGIdx[NBodyGOffset[j]];
      b = NBodyGIdx[NBodyGOffset[j]+1];
    }
    m->density[k] = (ChainDensity){chainNumber(a), chainNumber(b)};
  }
  /* Borrow the first tableau for the couplings until the input is admitted. */
  double *charge = m->tableau;
  double peak = 0;
  for (int i = 0; i < NProj; ++i) {
    const double v = projectionParameter(i);
    if (!isfinite(v)) chainError("nonfinite correlation");
    m->correlation[i] = v;
    peak = fmax(peak, fabs(v));
  }
  for (int i = 0; i < Nsite; ++i) {
    if (m->nj) charge[(size_t)i*Nsite+i] = 0;
    if (m->ngutz) {
      const int g = GutzwillerIdx[i];
      if (g < 0 || g >= m->ngutz) chainError("invalid Gutzwiller index");
      m->gutz[i] = g;
      m->doublon[i] = m->correlation[g];
    }
    if (m->rows && (QPTrans[0][i] != i || QPOptTrans[0][i] != i ||
                    QPTransSgn[0][i] != 1 || QPOptTransSgn[0][i] != 1))
      chainError("direct SR requires the identity translation");
    for (int j = 0; j < Nsite; ++j) {
      const size_t pos = (size_t)i*Nsite+j;
      if (m->nj && i != j) {
        const int p = pairIndex(JastrowIdx, i, j);
        if (p < 0 || p >= m->nj) chainError("invalid Jastrow index");
        if (m->rows) m->jastrow[pos] = p;
        charge[pos] = m->correlation[m->ngutz + p];
      }
      if (m->rows) {
        const int p = OrbitalIdx[i][j], sign = OrbitalSgn[i][j];
        if (p < 0 || p >= NSlater || (sign != 1 && sign != -1))
          chainError("invalid signed orbital map");
        m->orbital[pos] = (p + 1) * sign;
      }
    }
  }
  if (m->nj) {
    if (!projectionFieldSize(peak, charge)) chainError("correlation field exceeds its error bound");
    /* The admitted sums lie far inside the range of the integers. */
    for (size_t k = 0; k < (size_t)Nsite*Nsite; ++k) m->coupling[k] = llrint(charge[k] / DBL_EPSILON);
  }
  if (m->rows && !m->orbitalSchedule) m->orbitalSchedule = chainOrbitalSchedule(m);
}

/* Every further chain starts like a separate solver invocation. */
static void chainSeed(int c) {
  init_gen_rand((uint32_t)RndSeed + c);
  initializeRealSlater(NULL);
}

static void chainKeepStart(ChainModel *m, int c) {
  for (int i = 0; i < Nsize; ++i)
    m->occupied[(size_t)c*Nsize+i] = mvmc_occupied_orbital(i, Nsite, Ne, TmpEleIdx, NULL);
  sfmtExport(m->streams + c);
}

/* Draw until a configuration has an amplitude. */
static void chainSearchStart(ChainModel *m, int c, MPI_Comm comm) {
  CanonicalProposal state = PartitionProjections(comm, 1);
  StartCanonicalChain(&state);
  FreeCanonicalBlocks(&state);
  chainKeepStart(m, c);
}

/* The first draw has an amplitude in almost every chain. Factorize these
 * draws together and leave only the others to the serial search, which
 * repeats the draw. The usual input reader has already positioned the
 * first stream. */
static void initializeChains(ChainModel *m, MPI_Comm comm) {
  chainSearchStart(m, 0, comm);
  for (int c = 1; c < m->count; ++c) {
    chainSeed(c);
    DrawInitialConfiguration(TmpEleIdx, TmpEleCfg, TmpEleNum, TmpEleProjCnt);
    chainKeepStart(m, c);
  }
#pragma omp parallel for schedule(dynamic)
  for (int c = 1; c < m->count; ++c) {
    const size_t offset = (size_t)c*m->n;
    double pf, *inverse = chainFullInverse(m, m->occupied + offset, m->order + offset, &pf);
    m->result[c].complete = inverse != NULL;
    free(inverse);
  }
  for (int c = 1; c < m->count; ++c) {
    if (m->result[c].complete) continue;
    chainSeed(c);
    chainSearchStart(m, c, comm);
  }
}

static int chainPrepareStart(const ChainModel *m, int id, double *pf) {
  const size_t offset = (size_t)id*m->n;
  ChainTableau t;
  chainOpen(m, id, chainVectors(m, id), ChainDelay, &t);
  return chainFullRebuild(m, m->occupied + offset, &t, m->slots + 2*(size_t)id*m->sites,
                          m->order + offset, pf);
}

/* Run the listed walkers from their checkpoints. No list means the first ones. */
static int hostWalkers(const ChainModel *m, const int *list, int count) {
  int success = 1;
#pragma omp parallel for reduction(&:success)
  for (int k = 0; k < count; ++k) {
    const int c = list ? list[k] : k;
    ChainStep state;
    success &= runChain(m, c, &state, chainVectors(m, c), ChainDelay, 0.0);
  }
  return success;
}

static int hostChainBatch(ChainModel *m) {
  const size_t elements = chainReductionSize(m);
  if (!hostWalkers(m, NULL, m->count)) return 0;
#pragma omp parallel for
  for (size_t k = 0; k < elements; ++k) chainReduce(m, k);
  return 1;
}

static void commitChains(const ChainModel *m, const char *backend) {
  clearPhysQuantity();
  const int series = m->samples/m->count;
  int accepted = 0;
  size_t refreshes = 0, direct = 0, bounded = 0;
  for (int c = 0; c < m->count; ++c) {
    const ChainResult r = m->result[c];
    if (r.complete != 1 || r.accepted < 0 || r.accepted > (series + m->warmup)*m->interval)
      chainError("incomplete sampling");
    accepted += r.accepted;
    refreshes += r.refreshes;
    direct += r.direct;
    bounded += r.bounded;
  }
  for (int i = 0; i < Counter_max; ++i) Counter[i] = 0;
  Counter[0] = (series + m->warmup)*m->interval*m->count;
  Counter[1] = accepted;
  for (int i = 0; i < m->samples; ++i) {
    const double energy = m->energy[i];
    if (!isfinite(energy)) chainError("nonfinite local energy");
    Wc += 1;
    Etot += energy;
    Etot2 += energy*energy;
    if (!finite_complex(Etot) || !finite_complex(Etot2)) chainError("energy sum overflow");
  }
  /* WeightAverageGreenFunc normalizes the merged sums exactly once. */
  for (int k = 0; k < m->ng+m->nd; ++k) {
    if (!isfinite(m->green[k])) chainError("nonfinite Green function sum");
    double complex *sum = k < m->ng ? &PhysCisAjs[k] :
        k - m->ng < NCisAjsCktAltDC ? &PhysCisAjsCktAltDC[k-m->ng] :
                                      &PhysNBodyG[k-m->ng-NCisAjsCktAltDC];
    *sum = m->green[k];
  }
  if (m->rows) {
    const int dense = m->stored && !m->compact;
    double *target = dense ? SROptHO_real : SROptOO_real;
    for (int k = 0; k < m->momentCount; ++k) {
      if (!isfinite(m->moments[k])) chainError("nonfinite SR moment");
      target[k] = m->moments[k];
    }
    if (dense) SRStoredProduct(0, m->samples);
  }
  const int gpu = strcmp(backend, "cuda") == 0;
  fprintf(stderr, "MVMC_CHAINS backend=%s chains=%d samples=%d warmup=%d proposals=%d "
          "accepted=%d refreshes=%zu green=%d sr_rows=%d h2d=%zu d2h=%zu "
          "host_starts=%d ordered=%d deferred=%d replayed=%d\n",
          backend, m->count, m->samples, m->warmup, Counter[0], accepted, refreshes,
          m->ng+m->nd, m->rows, gpu ? m->uploaded : 0,
          gpu ? m->downloaded + chainColumnTransfer(m) : 0, gpu ? m->recovered : 0,
          m->ordered, gpu && m->deferred, gpu ? m->replayed : 0);
  if (gpu) fprintf(stderr, "MVMC_CHAIN_DIRECT values=%zu\n", direct);
  if (bounded) fprintf(stderr, "MVMC_CHAIN_BOUND rejections=%zu\n", bounded);
  if (m->localParts >= 0)
    fprintf(stderr, "MVMC_CHAIN_MIX local_parts=%d attempts=%d\n", m->localParts, m->interval);
  static const char *const names[ChainControlCount] = {"kinetic", "charge", "spin", "current"};
  if (m->useControls) {
    /* One line of sums per walker lets an estimator fit its coefficients
     * on the measured walkers without a trace. Add the visits in order
     * and form each mean from the walker sums, so that a reader of the
     * log can reproduce every digit. */
    double means[ChainControlCount] = {0};
    for (int c = 0; c < m->count; ++c) {
      const size_t first = (size_t)c*series;
      double energy = 0, sums[ChainControlCount] = {0};
      long long doubles = 0, moment = 0;
      for (int i = 0; i < series; ++i) {
        const long long staggered = m->squareTrace[first+i].staggered;
        energy += m->energy[first+i];
        doubles += m->squareTrace[first+i].doubles;
        moment += staggered*staggered;
        for (int k = 0; k < ChainControlCount; ++k) sums[k] += m->controls[first+i].values[k];
      }
      fprintf(stderr, "MVMC_WALKER chain=%d seed=%d accepted=%d doubles=%lld staggered2=%lld energy=%.17g",
              c, RndSeed+c, m->result[c].accepted, doubles, moment, energy);
      for (int k = 0; k < ChainControlCount; ++k) {
        fprintf(stderr, " %s=%.17g", names[k], sums[k]);
        means[k] += sums[k];
      }
      fputc('\n', stderr);
    }
    fprintf(stderr, "MVMC_CONTROL_MEAN samples=%d", m->samples);
    for (int k = 0; k < ChainControlCount; ++k) {
      if (!isfinite(means[k])) chainError("nonfinite control variate");
      fprintf(stderr, " %s=%.17g", names[k], means[k]/m->samples);
    }
    fputc('\n', stderr);
  }
  if (mvmcOptionEnabled("MVMC_CHAIN_TRACE")) {
    for (int c = 0; c < m->count; ++c) {
      fprintf(stderr, "MVMC_SERIES chain=%d seed=%d accepted=%d energy=",
              c, RndSeed+c, m->result[c].accepted);
      for (int i = 0; i < series; ++i)
        fprintf(stderr, "%s%.17g", i ? "," : "", m->energy[(size_t)c*series+i]);
      fputc('\n', stderr);
      if (m->squareSide) {
        const ChainSquare *visits = m->squareTrace + (size_t)c*series;
        fprintf(stderr, "MVMC_SQUARE chain=%d seed=%d side=%d electrons=%d doubles=",
                c, RndSeed+c, m->squareSide, m->n);
        for (int i = 0; i < series; ++i)
          fprintf(stderr, "%s%d", i ? "," : "", visits[i].doubles);
        fputs(" staggered=", stderr);
        for (int i = 0; i < series; ++i)
          fprintf(stderr, "%s%d", i ? "," : "", visits[i].staggered);
        fputc('\n', stderr);
      }
      if (m->useControls) {
        const ChainControl *visits = m->controls + (size_t)c*series;
        fprintf(stderr, "MVMC_CONTROL chain=%d seed=%d", c, RndSeed+c);
        for (int k = 0; k < ChainControlCount; ++k) {
          fprintf(stderr, " %s=", names[k]);
          for (int i = 0; i < series; ++i)
            fprintf(stderr, "%s%.17g", i ? "," : "", visits[i].values[k]);
        }
        fputc('\n', stderr);
      }
    }
  }
}

static unsigned char *chainBuffer;
static ChainDevice chainDevice;
static ChainModel *chainPending;

#if defined(MVMC_CUDA_ORDERED)
/* During a direct parameter-space solve the output mirror owns the
 * new walker cursors. Keep the previous host snapshot until the active
 * matrix and the uncentered residual have both been consumed. */
static int chainParameterGram(const SRActiveSet *set, const double *mean,
                           double invNorm, const double *scale, double *gram) {
  ChainModel *m = chainPending;
  if (!m || !m->deferred) return 0;
  const int n = set->count;
  if (scale && n > 0 && n < m->rows) {
    int *slots = m->order;
    if (n <= (size_t)m->count * m->n) {
      int i = 0;
      for (; i < n; ++i) {
        slots[i] = SRDirectRow(set->slots[i]*set->stride);
        if (slots[i] < 1 || slots[i] >= m->rows) break;
      }
      if (i == n && cudaChainGram(&chainDevice, m->rows, m->samples, n, slots,
                                    mean, invNorm, scale, gram)) return 1;
    }
  }
  return 0;
}

/* Only accept a replay that restores the committed stream, labels
 * and every unnormalized moment. Padding and backend-specific work
 * counters are not part of the physical checkpoint. */
static int chainReplayMatches(const ChainModel *m) {
  const unsigned char *begin = chainBuffer + m->outputStart;
  const unsigned char *snapshot = chainDevice.out;
  const ChainResult *saved = (const ChainResult *)(snapshot +
      ((unsigned char *)m->result - begin));
  for (int c = 0; c < m->count; ++c) {
    if (saved[c].accepted != m->result[c].accepted ||
        saved[c].refreshes != m->result[c].refreshes) return 0;
  }
  const size_t start = (unsigned char *)m->energy - begin;
  return !memcmp(begin, snapshot, m->inputs - m->outputStart) &&
         !memcmp(begin + start, snapshot + start, m->outputEnd - m->outputStart - start);
}

static void chainEnsureColumns(void) {
  ChainModel *m = chainPending;
  if (!m || !m->deferred) return;
  int replay = 0;
#ifdef MVMC_ENABLE_FAULT_INJECTION
  replay = getenv("MVMC_TEST_CHAIN_SR_REPLAY") != NULL;
#endif
  if (replay || !cudaChainRestore(&chainDevice, m->columns, m->columnBytes)) {
    if (!hostChainBatch(m) || !chainReplayMatches(m))
      chainError("inconsistent SR column recovery");
    chainDevice.invalid = 1;
  }
  m->deferred = 0;
}

static int chainActiveProduct(const SRActiveSet *set, double *x, double *z) {
  ChainModel *m = chainPending;
  if (!m || !m->deferred) return 0;
  /* Inactive coordinates are zero. Apply the original full matrix,
   * independent of both the centered matrix and the Gram factor. */
  const size_t rows = m->rows;
  if (rows > m->work*m->count/2) return 0;
  double *in = m->scratch, *out = in + rows;
  memset(in, 0, rows*sizeof(double));
  for (int i = 0; i < set->count; ++i) in[m->order[i]] = x[i];
#ifdef MVMC_ENABLE_FAULT_INJECTION
  if (getenv("MVMC_TEST_CHAIN_SR_REPLAY")) return 0;
#endif
  if (!cudaChainProduct(&chainDevice, m->rows, m->samples, in, out)) return 0;
  chainDevice.checked = 1;
  for (int i = 0; i < set->count; ++i) z[i] = out[m->order[i]];
  return 1;
}
#endif

static void releaseChainBuffers(void) {
  if (!chainBuffer) return;
  chainPending = NULL;
  free(chainBuffer);
  chainBuffer = NULL;
  if (!cudaChainRelease(&chainDevice)) chainError("device workspace release failed");
}

static void finishChainSR(int last) {
  ChainModel *m = chainPending;
  if (!m) return;
  memcpy(chainBuffer + m->outputStart, chainDevice.out, m->inputs - m->outputStart);
  fprintf(stderr, "MVMC_CHAIN_SR resident=%d h2d=%zu d2h=%zu\n",
          m->deferred && chainDevice.checked, chainDevice.sent, chainDevice.returned);
  if (chainDevice.invalid && !cudaChainRelease(&chainDevice))
    chainError("device release after SR recovery failed");
  chainPending = NULL;
  if (last) releaseChainBuffers();
}

/* Bins and SR iterations retain particle labels and the complete SFMT
 * cursor. Rebuild the tableau from the current orbitals at every boundary. */
static void sampleChainBatch(MPI_Comm comm, int step, const char *request) {
  static ChainModel m;
  int world;
  MPI_Comm_size(MPI_COMM_WORLD, &world);
  char *end;
  const int sr = NVMCCalMode == 0;
  const int warmup = (int)(SamplingIntervals(step != 0) - NVMCSample);
  long long interval = ProposalsPerInterval();
  const char *parts = getenv("MVMC_CHAIN_LOCAL");
  const char *attempts = getenv("MVMC_CHAIN_ATTEMPTS");
  long local = -1;
  if (parts) {
    local = strtol(parts, &end, 10);
    if (end == parts || *end || local < 0 || local > 15 || (local && !NTransfer))
      chainError("MVMC_CHAIN_LOCAL requires 0 to 15 parts per 16 and edges for local moves");
  }
  if (attempts) {
    interval = strtol(attempts, &end, 10);
    if (!parts || end == attempts || *end || interval < 1 || interval > INT_MAX)
      chainError("MVMC_CHAIN_ATTEMPTS requires mixed proposals and a positive count");
  }
  const long count = strtol(request, &end, 10);
  if (count <= 0 || *end || count > NVMCSample || NVMCSample % count ||
      RndSeed < 0 || RndSeed > INT_MAX-(count-1) || warmup < 0 ||
      interval <= 0 || NVMCSample + count*warmup > INT_MAX/interval)
    chainError("requires a positive divisor of NVMCSample and representable counters");
  if (world != 1 || !ordinaryRealCanonical(NVMCCalMode) || NLocSpn || NExUpdatePath ||
      NQPFull != 1 || NSPGaussLeg != 1 || QPFullWeight[0] != 1.0 || FlagOptTrans ||
      Nsize != 2LL*Ne || Ne < 1 || Ne >= Nsite || sampleStorage.stream ||
      sampleStorage.invert || Sr.enabled || Sr.logging || FlagLsExplicit ||
      NProj != NGutzwillerIdx + NJastrowIdx || NSpinJastrowIdx ||
      NDoublonHolon2siteIdx || NDoublonHolon4siteIdx ||
      NCoulombInter || NHundCoupling || NPairHopping || NExchangeCoupling ||
      NInterAll || NNBodyInterAll || NAnomalousTerm || !finiteRealArray(ParaTransfer, NTransfer) ||
      (!sr && (NCisAjsCktAlt || NAnomalousG || NTwist)) ||
      (sr && NPara != NProj + NSlater) ||
      getenv("MVMC_CUDA_HOPS") || getenv("MVMC_CUDA_BATCH"))
    chainError("requires one real canonical hopping sector and supported operators");
#ifdef _pf_block_update
  chainError("requires immediate updates");
#endif
  const char *backend = getenv("MVMC_CHAIN_BACKEND");
  if (!backend) backend = "cuda";
  const int gpu = !strcmp(backend, "cuda");
  if (!gpu && strcmp(backend, "cpu")) chainError("unknown backend");
  const long long nd = (long long)NCisAjsCktAltDC + NNBodyG;
  if (!sr && (nd + NCisAjs > INT_MAX || (long long)NTransfer + NCisAjs > INT_MAX))
    chainError("operator count overflow");
  if (!step) {
    m = (ChainModel){0};
    m.n = Nsize; m.sites = Nsite; m.ngutz = NGutzwillerIdx; m.nj = NJastrowIdx;
    m.nt = NTransfer; m.nu = Nsite;
    m.ng = sr ? 0 : NCisAjs; m.nd = sr ? 0 : (int)nd;
    const int external = sr && (NSRCG || NStoreO);
    if (sr) {
      const SRLayout layout = SRBufferLayout();
      m.rows = layout.rows;
      m.stored = external;
      m.ordered = mvmcOptionEnabled("MVMC_SR_FIXED_SUM");
      m.compact = SRCompactMoments();
#ifndef _DEBUG_DUMP_SROPTO_STORE
      /* A dense direct step consumes only OO and HO. Returning the
       * complete overlap saves rows*(samples-rows) doubles when positive.
       * Compact solvers and their retries still need the individual columns. */
      if (gpu && !m.ordered && !NSRCG && !m.compact && NVMCSample > m.rows) m.stored = 0;
#endif
      m.momentCount = m.stored && !m.compact ? m.rows : layout.moments;
    }
    m.samples = NVMCSample; m.count = (int)count;
    m.interval = (int)interval;
    m.localParts = (int)local;
    const char *square = getenv("MVMC_CHAIN_SQUARE");
    m.useControls = mvmcOptionEnabled("MVMC_CHAIN_CONTROL");
    if (m.useControls && (!square || !m.nt))
      chainError("MVMC_CHAIN_CONTROL requires transfers and MVMC_CHAIN_SQUARE");
    if (square) {
      const long side = strtol(square, &end, 10);
      if (sr || !(m.useControls || mvmcOptionEnabled("MVMC_CHAIN_TRACE")) || *end || side < 2 ||
          side > Nsite || side % 2 || side*1LL*side != Nsite)
        chainError("MVMC_CHAIN_SQUARE requires a fixed state, traces or controls and an even square");
      m.squareSide = (int)side;
    }
    if (!chainBind(&m, NULL)) chainError("workspace overflow");
    chainBuffer = calloc(1, m.bytes - (external ? m.columnBytes : 0));
    if (!chainBuffer || !chainBind(&m, chainBuffer)) chainError("workspace unavailable");
    if (external) {
      if (!SROptO_Store_real) chainError("missing SR column storage");
      m.columns = SROptO_Store_real;
    }
  }
  m.warmup = warmup;
  if (!step || sr) chainOperators(&m);
  if (!step) initializeChains(&m, comm);
#if defined(MVMC_CUDA_ORDERED) && !defined(_DEBUG_DUMP_SROPTO_STORE) && !defined(_DEBUG_STCOPT_CG_PRINT_SMAT)
  m.deferred = gpu && m.compact && NSRCG && !RescaleSmat && srChoice == SR_DIRECT;
#endif
  int device = gpu && cudaChainBatch(&m, chainBuffer, &chainDevice, chainPrepareStart, hostWalkers);
#ifdef MVMC_ENABLE_FAULT_INJECTION
  /* Exercise rollback after the device has advanced every stream. */
  if (step == 1 && getenv("MVMC_TEST_HOP_FAILURE")) device = 0;
#endif
  if (device) {
    const size_t begin = m.deferred ? m.inputs : m.outputStart;
    memcpy(chainBuffer + begin, chainDevice.out + (begin-m.outputStart), m.outputEnd-begin);
    if (m.deferred) chainPending = &m;
  } else {
    /* A failed batch invalidates the device copy, including its cursors.
     * Replay every chain from the last committed host snapshot. */
    if (gpu) cudaChainRelease(&chainDevice);
    if (!hostChainBatch(&m)) chainError("unresolved configuration");
  }
  StopTimer(3);
  StartTimer(4);
  commitChains(&m, device ? "cuda" : gpu ? "fallback" : "cpu");
  if (!chainPending && step+1 == (sr ? NSROptItrStep : NDataQtySmp)) releaseChainBuffers();
  StopTimer(4);
}
#endif
