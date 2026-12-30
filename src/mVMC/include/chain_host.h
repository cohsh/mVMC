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

static void chainOperators(ChainModel *m) {
  memcpy(m->slater, SlaterElm_real, orbitalEntries()*sizeof(double));
  memset(m->onsite, 0, (size_t)Nsite*sizeof(double));
  for (int k = 0; k < NCoulombIntra; ++k)
    m->onsite[chainOrbital(CoulombIntra[k], 0)] += ParaCoulombIntra[k];
  for (int k = 0; k < m->nt+m->ng; ++k) {
    const int *op = k < m->nt ? Transfer[k] : CisAjsIdx[k-m->nt];
    if (op[1] != op[3]) chainError("requires spin-conserving hops");
    m->hop[k] = (ChainHop){chainOrbital(op[2], op[3]), chainOrbital(op[0], op[1])};
    if (k < m->nt) m->hopping[k] = creal(ParaTransfer[k]);
  }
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
  double peak = 0;
  for (int i = 0; i < NProj; ++i) {
    const double v = projectionParameter(i);
    if (!isfinite(v)) chainError("nonfinite correlation");
    m->correlation[i] = v;
    peak = fmax(peak, fabs(v));
  }
  if (m->nj && !projectionFieldSize(peak)) chainError("correlation field exceeds its error bound");
  for (int i = 0; i < Nsite; ++i) {
    if (m->nj) m->coupling[(size_t)i*Nsite+i] = 0;
    if (m->ngutz) {
      const int g = GutzwillerIdx[i];
      if (g < 0 || g >= m->ngutz) chainError("invalid Gutzwiller index");
      m->gutz[i] = g;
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
        m->coupling[pos] = m->correlation[m->ngutz + p];
      }
      if (m->rows) {
        const int p = OrbitalIdx[i][j], sign = OrbitalSgn[i][j];
        if (p < 0 || p >= NSlater || (sign != 1 && sign != -1))
          chainError("invalid signed orbital map");
        m->orbital[pos] = (p + 1) * sign;
      }
    }
  }
}

static void initializeChains(ChainModel *m, MPI_Comm comm) {
  for (int c = 0; c < m->count; ++c) {
    /* The first stream is already positioned by the usual input reader. */
    if (c) {
      init_gen_rand((uint32_t)RndSeed + c);
      initializeRealSlater(NULL);
    }
    CanonicalProposal state = PartitionProjections(comm, 1);
    StartCanonicalChain(&state);
    FreeCanonicalBlocks(&state);
    for (int i = 0; i < Nsize; ++i)
      m->occupied[(size_t)c*Nsize+i] = mvmc_occupied_orbital(i, Nsite, Ne, TmpEleIdx, NULL);
    sfmtExport(m->streams + c);
  }
}

static int hostChainBatch(ChainModel *m) {
  int success = 1;
#pragma omp parallel for reduction(&:success)
  for (int c = 0; c < m->count; ++c) {
    ChainStep state;
    success &= runChain(m, c, &state, NULL);
  }
  if (success && m->rows) {
    const size_t elements = (size_t)m->rows*(m->rows+1);
#pragma omp parallel for
    for (size_t k = 0; k < elements; ++k)
      m->moments[k] = chainMoment(m->rows, m->samples, m->columns, m->energy, k);
  }
  return success;
}

static void commitChains(const ChainModel *m, const char *backend) {
  clearPhysQuantity();
  const int series = m->samples/m->count;
  int accepted = 0;
  size_t refreshes = 0, direct = 0;
  for (int c = 0; c < m->count; ++c) {
    const ChainResult r = m->result[c];
    if (!r.complete || r.accepted < 0 || r.accepted > (series + m->warmup)*m->interval)
      chainError("incomplete sampling");
    accepted += r.accepted;
    refreshes += r.refreshes;
    direct += r.direct;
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
  /* Merge unnormalized sums in stream order. The existing reduction
   * applies the weight of all retained visits exactly once. */
  for (int c = 0; c < m->count; ++c) {
    const double *g = m->green + (size_t)c*(m->ng+m->nd);
    for (int k = 0; k < m->ng+m->nd; ++k) {
      if (!isfinite(g[k])) chainError("nonfinite Green function");
      double complex *sum = k < m->ng ? &PhysCisAjs[k] :
          k - m->ng < NCisAjsCktAltDC ? &PhysCisAjsCktAltDC[k-m->ng] :
                                        &PhysNBodyG[k-m->ng-NCisAjsCktAltDC];
      *sum += g[k];
      if (!finite_complex(*sum)) chainError("Green function sum overflow");
    }
  }
  if (m->rows) {
    const int elements = SRBufferLayout().moments;
    for (int k = 0; k < elements; ++k) {
      if (!isfinite(m->moments[k])) chainError("nonfinite SR moment");
      SROptOO_real[k] = m->moments[k];
    }
  }
  const int gpu = strcmp(backend, "cuda") == 0;
  fprintf(stderr, "MVMC_CHAINS backend=%s chains=%d samples=%d warmup=%d proposals=%d "
          "accepted=%d refreshes=%zu green=%d sr_rows=%d h2d=%zu d2h=%zu\n",
          backend, m->count, m->samples, m->warmup, Counter[0], accepted, refreshes,
          m->ng+m->nd, m->rows, gpu ? m->inputs : 0, gpu ? m->outputEnd-m->outputStart : 0);
  if (gpu) fprintf(stderr, "MVMC_CHAIN_DIRECT values=%zu\n", direct);
  if (mvmcOptionEnabled("MVMC_CHAIN_TRACE")) {
    for (int c = 0; c < m->count; ++c) {
      fprintf(stderr, "MVMC_SERIES chain=%d seed=%d accepted=%d energy=",
              c, RndSeed+c, m->result[c].accepted);
      for (int i = 0; i < series; ++i)
        fprintf(stderr, "%s%.17g", i ? "," : "", m->energy[(size_t)c*series+i]);
      fputc('\n', stderr);
    }
  }
}

/* Bins and SR iterations retain particle labels and the complete SFMT
 * cursor. Refresh the inverse from the current orbitals at every boundary. */
static void sampleChainBatch(MPI_Comm comm, int step, const char *request) {
  static unsigned char *buffer;
  int world;
  MPI_Comm_size(MPI_COMM_WORLD, &world);
  char *end;
  const long count = strtol(request, &end, 10);
  const int sr = NVMCCalMode == 0;
  const int warmup = (int)(SamplingIntervals(step != 0) - NVMCSample);
  const long long interval = ProposalsPerInterval();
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
      (sr && (NSRCG || NStoreO || SRCompactMoments() || NPara != NProj + NSlater)) ||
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
  ChainModel m = {0};
  m.n = Nsize; m.sites = Nsite; m.ngutz = NGutzwillerIdx; m.nj = NJastrowIdx;
  m.nt = NTransfer; m.nu = Nsite;
  m.ng = sr ? 0 : NCisAjs; m.nd = sr ? 0 : (int)nd;
  m.rows = sr ? SRRows() : 0;
  m.samples = NVMCSample; m.count = (int)count;
  m.interval = (int)interval; m.warmup = warmup;
  if (!chainBind(&m, NULL)) chainError("workspace overflow");
  if (!step) buffer = calloc(1, m.bytes);
  if (!buffer || !chainBind(&m, buffer)) chainError("workspace unavailable");
  chainOperators(&m);
  if (!step) initializeChains(&m, comm);
  const int device = gpu && cudaChainBatch(&m, buffer);
  if (!device && !hostChainBatch(&m)) chainError("unresolved configuration");
  StopTimer(3);
  StartTimer(4);
  commitChains(&m, device ? "cuda" : gpu ? "fallback" : "cpu");
  if (step+1 == (sr ? NSROptItrStep : NDataQtySmp)) {
    free(buffer);
    buffer = NULL;
  }
  StopTimer(4);
}
#endif
