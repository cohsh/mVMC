#include <complex.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _mpi_use
#include <mpi.h>
#endif

extern int omp_get_thread_num(void);
extern int omp_get_max_threads(void);

#include "global.h"
#include "canonical_config.h"
#include "SFMT.h"
#include "hopping_draw.h"
#include "chain_proposal.h"
#include "canonical_math.h"

#include "../src/mVMC/initial_sample.c"

#define SITE_MAX 64
#define SEED_COUNT 200

static int failures = 0;

#define CHECK(condition, ...)                                                  \
  do {                                                                         \
    if (!(condition)) {                                                        \
      fprintf(stderr, "InitialSample_Unit FAIL: ");                          \
      fprintf(stderr, __VA_ARGS__);                                            \
      fprintf(stderr, "\n");                                                   \
      failures++;                                                              \
    }                                                                          \
  } while (0)

static int locSpn[SITE_MAX];

/* Sites 0, 2, 4, ... have a local spin, up to nLoc of them. */
static void setup(const int nsite, const int nLoc, const int ne,
                  const int twoSz) {
  int ri, count = 0;
  Nsite = nsite;
  Nsite2 = 2 * nsite;
  Ne = ne;
  Nsize = 2 * ne;
  TwoSz = twoSz;
  LocSpn = locSpn;
  for (ri = 0; ri < nsite; ri++) {
    locSpn[ri] = (ri % 2 == 0 && count < nLoc) ? 1 : 0;
    count += locSpn[ri];
  }
}

static int up_total(const int fsz) {
  return fsz ? Ne + ((TwoSz == -1) ? 0 : TwoSz / 2) : Ne;
}

/* The local spins as they were placed before the fix */
static void legacy(const int fsz, int *eleIdx, int *eleCfg, int *eleSpn) {
  int ri, mi, si, msi, rsi;
  for (msi = 0; msi < Nsize; msi++) eleIdx[msi] = -1;
  for (rsi = 0; rsi < Nsite2; rsi++) eleCfg[rsi] = -1;
  if (fsz) {
    for (msi = 0; msi < Nsize; msi++) {
      eleSpn[msi] = (msi < up_total(fsz)) ? 0 : 1;
    }
  }
  for (ri = 0; ri < Nsite; ri++) {
    if (LocSpn[ri] == 1) {
      if (fsz) {
        do {
          msi = gen_rand32() % Nsize;
          si = eleSpn[msi];
        } while (eleIdx[msi] != -1);
        eleCfg[ri + si * Nsite] = msi;
        eleIdx[msi] = ri;
      } else {
        do {
          mi = gen_rand32() % Ne;
          si = (genrand_real2() < 0.5) ? 0 : 1;
        } while (eleIdx[mi + si * Ne] != -1);
        eleCfg[ri + si * Nsite] = mi;
        eleIdx[mi + si * Ne] = ri;
      }
    }
  }
}

/* Number of the electrons of spin si which are not placed yet */
static int rest(const int fsz, const int *eleIdx, const int si) {
  const int nUp = up_total(fsz);
  int msi, count = 0;
  for (msi = 0; msi < Nsize; msi++) {
    if (eleIdx[msi] == -1 && ((msi < nUp) ? 0 : 1) == si) count++;
  }
  return count;
}

static int fits(const int fsz, const int *eleIdx) {
  int ri, nFree = 0;
  for (ri = 0; ri < Nsite; ri++) {
    if (LocSpn[ri] != 1) nFree++;
  }
  return rest(fsz, eleIdx, 0) <= nFree && rest(fsz, eleIdx, 1) <= nFree;
}

/* Every local spin has one electron, the other sites have none, and eleIdx
   and eleCfg agree with each other. */
static void check_valid(const char *name, const int seed, const int fsz,
                        const int *eleIdx, const int *eleCfg,
                        const int *eleSpn) {
  const int nUp = up_total(fsz);
  int ri, si, msi, placed = 0;
  for (ri = 0; ri < Nsite; ri++) {
    const int up = eleCfg[ri];
    const int down = eleCfg[ri + Nsite];
    if (LocSpn[ri] == 1) {
      CHECK((up == -1) != (down == -1),
            "%s seed %d: site %d has %s", name, seed, ri,
            (up == -1) ? "no electron" : "two electrons");
    } else {
      CHECK(up == -1 && down == -1,
            "%s seed %d: site %d without local spin is occupied", name, seed,
            ri);
    }
    for (si = 0; si < 2; si++) {
      const int label = eleCfg[ri + si * Nsite];
      if (label == -1) continue;
      msi = fsz ? label : label + si * Ne;
      CHECK(label >= 0 && msi < Nsize && eleIdx[msi] == ri,
            "%s seed %d: eleCfg and eleIdx disagree at site %d", name, seed,
            ri);
      CHECK(((msi < nUp) ? 0 : 1) == si,
            "%s seed %d: electron %d has the wrong spin", name, seed, msi);
      placed++;
    }
  }
  for (msi = 0; msi < Nsize; msi++) {
    if (eleIdx[msi] != -1) placed--;
    if (fsz) {
      CHECK(eleSpn[msi] == ((msi < nUp) ? 0 : 1),
            "%s seed %d: eleSpn[%d] is wrong", name, seed, msi);
    }
  }
  CHECK(placed == 0, "%s seed %d: eleIdx has electrons which eleCfg has not",
        name, seed);
  CHECK(fits(fsz, eleIdx),
        "%s seed %d: %d up and %d down itinerant electrons do not fit", name,
        seed, rest(fsz, eleIdx, 0), rest(fsz, eleIdx, 1));
}

/* Returns the number of seeds with which the draw before the fix did not
   fit, i.e. with which vmc.out did not end. */
static int test_case(const char *name, const int fsz, const int nTryMax) {
  int seed, status, nNotFit = 0;
  for (seed = 1; seed <= SEED_COUNT; seed++) {
    int oldIdx[2 * SITE_MAX], oldCfg[2 * SITE_MAX], oldSpn[2 * SITE_MAX];
    int newIdx[2 * SITE_MAX], newCfg[2 * SITE_MAX], newSpn[2 * SITE_MAX];
    uint32_t oldNext, newNext;

    init_gen_rand(seed);
    legacy(fsz, oldIdx, oldCfg, oldSpn);
    oldNext = gen_rand32();

    init_gen_rand(seed);
    status = InitialSamplePlaceLocalSpinTry(newIdx, newCfg,
                                            fsz ? newSpn : NULL, nTryMax);
    newNext = gen_rand32();

    CHECK(status == 0, "%s seed %d: status %d", name, seed, status);
    if (status != 0) continue;
    check_valid(name, seed, fsz, newIdx, newCfg, newSpn);

    if (!fits(fsz, oldIdx)) {
      nNotFit++;
    } else if (nTryMax > 0) {
      /* nothing changes if the draw before the fix fits */
      CHECK(memcmp(oldIdx, newIdx, sizeof(int) * Nsize) == 0 &&
                memcmp(oldCfg, newCfg, sizeof(int) * Nsite2) == 0 &&
                (!fsz || memcmp(oldSpn, newSpn, sizeof(int) * Nsize) == 0),
            "%s seed %d: the sample differs from that before the fix", name,
            seed);
      CHECK(oldNext == newNext,
            "%s seed %d: random numbers are consumed differently", name,
            seed);
    }
  }
  return nNotFit;
}

static void test_unchanged(void) {
  /* Kondo chain, 4 local spins and 4 conduction sites, half filling and
     below: the draw always fits */
  setup(8, 4, 4, 0);
  CHECK(test_case("half_filling", 0, 100) == 0, "half_filling: no fit");
  CHECK(test_case("half_filling_fsz", 1, 100) == 0, "half_filling_fsz: no fit");
  setup(8, 4, 3, 0);
  CHECK(test_case("below_half_filling", 0, 100) == 0,
        "below_half_filling: no fit");
  /* Heisenberg chain */
  setup(8, 8, 4, 0);
  CHECK(test_case("spin", 0, 100) == 0, "spin: no fit");
  CHECK(test_case("spin_fsz", 1, 100) == 0, "spin_fsz: no fit");
  setup(8, 8, 4, -1);
  CHECK(test_case("spin_fsz_sz_free", 1, 100) == 0, "spin_fsz_sz_free: no fit");
  /* Hubbard chain: no local spin, no random number is used */
  setup(6, 0, 3, 0);
  CHECK(test_case("hubbard", 0, 100) == 0, "hubbard: no fit");
  CHECK(test_case("hubbard_fsz", 1, 100) == 0, "hubbard_fsz: no fit");
}

static void test_above_half_filling(void) {
  /* These are the inputs with which vmc.out did not end for some seeds. */
  setup(8, 4, 5, 0); /* Ncond = 6 */
  CHECK(test_case("ncond6", 0, 100) > 0, "ncond6: the draw always fits");
  CHECK(test_case("ncond6_fsz", 1, 100) > 0,
        "ncond6_fsz: the draw always fits");
  setup(8, 4, 6, 0); /* Ncond = 8, the conduction band is full */
  CHECK(test_case("ncond8", 0, 100) > 0, "ncond8: the draw always fits");
  CHECK(test_case("ncond8_fsz", 1, 100) > 0,
        "ncond8_fsz: the draw always fits");
  setup(8, 4, 6, 4); /* all the local spins must be up */
  CHECK(test_case("ncond8_fsz_2sz4", 1, 100) > 0,
        "ncond8_fsz_2sz4: the draw always fits");
}

static void test_restricted_draw(void) {
  /* nTryMax = 0: the local spins are placed with the restricted number of
     up spins from the beginning */
  setup(8, 4, 5, 0);
  test_case("restricted_ncond6", 0, 0);
  test_case("restricted_ncond6_fsz", 1, 0);
  setup(8, 4, 6, 0);
  test_case("restricted_ncond8", 0, 0);
  test_case("restricted_ncond8_fsz", 1, 0);
  setup(8, 4, 6, 4);
  test_case("restricted_ncond8_fsz_2sz4", 1, 0);
  setup(8, 8, 4, 0);
  test_case("restricted_spin", 0, 0);
  setup(6, 0, 3, 0);
  test_case("restricted_hubbard", 0, 0);
  /* 24 local spins which must be up altogether: the draw at random fits
     with the probability C(48,24)/C(72,24) = 2e-6, so that the restricted
     draw is used after 100 draws */
  setup(48, 24, 36, 24);
  CHECK(test_case("large_fsz", 1, 100) == SEED_COUNT,
        "large_fsz: the draw at random fits");
}

static void test_no_fit(void) {
  int eleIdx[2 * SITE_MAX], eleCfg[2 * SITE_MAX], eleSpn[2 * SITE_MAX];
  /* Ncond = Nsite with local spins on all the sites */
  setup(4, 4, 4, 0);
  CHECK(InitialSamplePlaceLocalSpin(eleIdx, eleCfg, NULL) == 1,
        "spin with Ncond = Nsite is accepted");
  CHECK(InitialSamplePlaceLocalSpin(eleIdx, eleCfg, eleSpn) == 1,
        "spin with Ncond = Nsite is accepted (FSZ)");
  /* more electrons than twice the sites */
  setup(6, 0, 7, 0);
  CHECK(InitialSamplePlaceLocalSpin(eleIdx, eleCfg, NULL) == 1,
        "Ne > Nsite is accepted");
  /* 8 up electrons in 6 sites */
  setup(6, 0, 5, 6);
  CHECK(InitialSamplePlaceLocalSpin(eleIdx, eleCfg, eleSpn) == 1,
        "Ne + Sz > Nsite is accepted (FSZ)");
  /* the conduction band is full and the local spins are not */
  setup(8, 4, 6, 6);
  CHECK(InitialSamplePlaceLocalSpin(eleIdx, eleCfg, eleSpn) == 1,
        "2Sz > NLocalSpin with the full conduction band is accepted (FSZ)");
}

/* Exhaust all 400 pairs of three-particle spin sectors. Assign the two
 * spins opposite label orders to detect unintended relabeling. */
static void test_charge_inversion(void) {
  setup(6, 0, 3, 0);
  int visited = 0;
  for (unsigned mask = 0; mask < 1u << 12; ++mask) {
    int idx[6], cfg[12], num[12], sites[6], count[2] = {0, 0};
    for (int k = 0; k < Nsite2; ++k) {
      num[k] = (mask >> k) & 1u;
      count[k / Nsite] += num[k];
    }
    if (count[0] != Ne || count[1] != Ne) continue;
    ++visited;
    for (int k = 0; k < Nsite2; ++k) {
      const int spin = k / Nsite;
      cfg[k] = -1;
      if (!num[k]) continue;
      const int m = --count[spin];
      cfg[k] = spin ? m : Ne - 1 - m;
      idx[cfg[k] + spin*Ne] = k % Nsite;
    }
    int before[6];
    memcpy(before, idx, sizeof idx);
    for (int pass = 0; pass < 2; ++pass) {
      const int pairs = chargePairs(sites, num);
      transferPairs(pairs, sites, sites + Ne, idx, cfg, num);
      for (int k = 0; k < Nsite2; ++k) {
        const int other = (k + Nsite) % Nsite2;
        const int expected = pass ? (mask >> k) & 1u : 1 - ((mask >> other) & 1u);
        CHECK(num[k] == expected, "charge mismatch for mask %u", mask);
        CHECK(expected ? cfg[k] >= 0 && cfg[k] < Ne &&
              idx[cfg[k] + (k / Nsite)*Ne] == k % Nsite : cfg[k] == -1,
              "label mismatch for mask %u", mask);
      }
    }
    CHECK(!memcmp(before, idx, sizeof idx), "non-involutive move for mask %u", mask);
  }
  CHECK(visited == 400, "incomplete charge enumeration");
}

/* The bulk API uses the array recurrence. Check state export before,
 * during and at the end of a scalar refill, then cross several more. */
static void test_random_stream(void) {
  static _Alignas(16) uint32_t expected[8 * SFMT_WORDS];
  const int offsets[] = {0, 1, SFMT_WORDS - 1, SFMT_WORDS, SFMT_WORDS + 1};
  for (unsigned seed = 11; seed <= 14; ++seed) {
    init_gen_rand(seed);
    fill_array32(expected, 8 * SFMT_WORDS);
    for (size_t i = 0; i < sizeof(offsets)/sizeof(*offsets); ++i) {
      init_gen_rand(seed);
      for (int j = 0; j < offsets[i]; ++j) (void)gen_rand32();
      SFMTStream stream;
      sfmtExport(&stream);
      for (int j = offsets[i]; j < 8 * SFMT_WORDS; ++j) {
        if (sfmtNext(&stream) != expected[j] || gen_rand32() != expected[j]) {
          CHECK(0, "stream mismatch at seed %u, offset %d, word %d", seed, offsets[i], j);
          return;
        }
      }
    }
  }
}

/* A sector is indexed by the position of the lone particle (ne=1) or
 * hole (ne=2) for each spin. The down-spin graph has an isolated site.
 * Count the proposal kernel independently of any wave function. */
static void test_mixed_hops(int ne, int parts) {
  ChainHop edges[] = {{0,1}, {0,1}, {4,5}, {1,2}, {4,5}, {3,3}};
  const int multiplicity[2][3][3] = {
      {{0,2,0}, {2,0,1}, {0,1,0}}, {{0,0,0}, {0,0,2}, {0,2,0}}};
  ChainModel m = {.n = 2*ne, .sites = 3, .nt = 6, .hop = edges, .localParts = parts};
  int q[9][9] = {{0}};
  for (int x = 0; x < 9; ++x) {
    const int pos[2] = {x%3, x/3};
    int cfg[6], occupied[4];
    for (int s = 0; s < 2; ++s) {
      int label = (s+1)*ne;
      for (int i = 0; i < 3; ++i) {
        const int k = 3*s+i;
        cfg[k] = -1;
        if ((i == pos[s]) == (ne == 1)) {
          cfg[k] = --label;
          occupied[label] = k;
        }
      }
    }
    /* Include all rejected low words (four for six edges, one for three
     * sites), then complete residue cycles. UINT32_MAX represents the
     * same residues as 9 and 3 respectively. */
    for (uint32_t t = 0; t < 32; ++t) {
      const uint32_t branch = (t & 15u) | ((t >> 4) << 31);
      for (uint32_t i = 0; i < 10; ++i) {
        for (uint32_t j = 0; j < 4; ++j) {
          ChainHop hop;
          int y = x;
          const ChainHop pair = chainMixedPair(&m, branch, i == 9 ? UINT32_MAX : i, j == 3 ? UINT32_MAX : j);
          const int move = chainOrient(cfg, pair, &hop), row = cfg[hop.from], dest = hop.dest;
          if (move) {
            if (move != 1 || row < 0 || row >= m.n || dest < 0 || dest >= 6 ||
                cfg[dest] != -1 || dest/3 != row/ne) {
              CHECK(0, "invalid mixed hop ne=%d parts=%d state=%d", ne, parts, x);
              return;
            }
            const int spin = row/ne;
            const int next = (ne == 1 ? dest : occupied[row]) % 3;
            y += (next-pos[spin]) * (spin ? 3 : 1);
          }
          ++q[x][y];
        }
      }
    }
  }
  /* The independent reference has pairing matrix 2I + J (J all ones)
   * and amplitude factor 1/2 per doublon. The equal-position and unequal
   * minors have magnitudes 3 and 1 for a single pair, 8 and 2 for two.
   * Equal positions give one extra doublon in either sector. Thus the
   * relative squared weights are (ne+2)^2 and 4. Integrating over wx
   * midpoint draws counts each accepted unit of stationary mass once. */
  int balance[9] = {0};
  for (int x = 0; x < 9; ++x) {
    const int equal = x%3 == x/3;
    const int wx = equal ? (ne+2)*(ne+2) : 4;
    for (int y = 0; y < 9; ++y) {
      const int mid = y%3 + 3*(x/3);
      CHECK(q[x][y] == q[y][x], "asymmetric proposal %d -> %d, parts=%d", x, y, parts);
      CHECK(q[x][mid] && q[mid][y], "unreachable %d -> %d, parts=%d", x, y, parts);
      if (x == y) continue;
      /* A global pair has two orders and three copies of its first
       * residue. A local edge ignores the spin bit and all four b words. */
      const int spin = x/3 != y/3;
      const int copies = spin ? multiplicity[1][x/3][y/3] : multiplicity[0][x%3][y%3];
      const int expected = spin && x%3 != y%3 ? 0 : 6*(16-parts) + 8*parts*copies;
      CHECK(q[x][y] == expected, "mixed hop ne=%d parts=%d %d -> %d: %d vs %d",
            ne, parts, x, y, q[x][y], expected);
      if (!q[x][y]) continue;
      const int next = y%3 == y/3;
      const double change = gutzExponent(-equal, next, -log(2.0), -log(2.0));
      const double before = equal ? ne+2.0 : 1.0, after = next ? ne+2.0 : 1.0;
      int accepted = 0;
      for (int k = 0; k < wx; ++k) {
        const double draw = (k+0.5)/wx;
        const MVMCMetropolisDecision decision = realMetropolisDecision(log(before), log(after), change, 1.0, draw);
        CHECK(decision.valid && decision.accepted == hopAccepted(after/before, change, draw),
              "Metropolis decision %d -> %d", x, y);
        accepted += decision.accepted;
      }
      CHECK(accepted == (equal && next ? wx : 4), "wrong stationary flow %d -> %d", x, y);
      balance[x] -= q[x][y]*accepted;
      balance[y] += q[x][y]*accepted;
    }
  }
  for (int x = 0; x < 9; ++x)
    CHECK(!balance[x], "stationarity failed ne=%d parts=%d state=%d", ne, parts, x);
}

int main(void) {
  const uint32_t sizes[] = {1, 2, 3, 8, 31, 63, 99, 256, 257, 65537, INT32_MAX};
  for (size_t i = 0; i < sizeof(sizes)/sizeof(*sizes); ++i) {
    const uint32_t d = sizes[i], factor = UINT32_MAX / d;
    const uint32_t words[] = {0, 1, d-1, d, d+1, factor*d-1, factor*d, UINT32_MAX};
    for (size_t k = 0; k < sizeof(words)/sizeof(*words); ++k)
      CHECK(hopRemainder(words[k], d, factor) == words[k] % d, "hop remainder");
  }
  test_random_stream();
  for (int ne = 1; ne <= 2; ++ne)
    for (int parts = 0; parts < 16; ++parts) test_mixed_hops(ne, parts);
  test_charge_inversion();
  test_unchanged();
  test_above_half_filling();
  test_restricted_draw();
  test_no_fit();
  if (failures != 0) {
    fprintf(stderr, "InitialSample_Unit: %d failure(s)\n", failures);
    return EXIT_FAILURE;
  }
  printf("InitialSample_Unit: PASS\n");
  return EXIT_SUCCESS;
}
