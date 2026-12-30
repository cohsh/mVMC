/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Compare every legal one-electron move on a five-site ring with a full recount. */
#include <stdio.h>
#include <string.h>

#include "../src/mVMC/projection.c"

enum { sites = 5, orbitals = 2 * sites, counts = 2 + 3 + 2 + 2 * 6 + 10,
       sparseCounts = 3 * projectionWordBits + 3 };

static void configure_ring(void) {
  static int gutz[sites], charge[sites][sites], spin[sites][sites];
  static int *charge_rows[sites], *spin_rows[sites];
  static int pairs[2][2 * sites], all[4 * sites];
  static int *dh2[] = {pairs[0], pairs[1]}, *dh4[] = {all};
  Nsite = sites;
  NProj = counts;
  NGutzwillerIdx = 2;
  NJastrowIdx = 3;
  NSpinJastrowIdx = 2;
  NDoublonHolon2siteIdx = 2;
  NDoublonHolon4siteIdx = 1;
  GutzwillerIdx = gutz;
  JastrowIdx = charge_rows;
  SpinJastrowIdx = spin_rows;
  DoublonHolon2siteIdx = dh2;
  DoublonHolon4siteIdx = dh4;
  for (int i = 0; i < sites; ++i) {
    /* Several pairs contribute to the same parameter. */
    gutz[i] = i % 2;
    charge_rows[i] = charge[i];
    spin_rows[i] = spin[i];
    for (int j = i + 1; j < sites; ++j) {
      charge[i][j] = (i + j) % 3;
      spin[i][j] = (j - i) % 2;
    }
    for (int d = 1; d <= NDoublonHolon2siteIdx; ++d) {
      pairs[d - 1][2 * i] = (i + sites - d) % sites;
      pairs[d - 1][2 * i + 1] = (i + d) % sites;
    }
    for (int k = 0; k < 4; ++k) all[4 * i + k] = (i + k + 1) % sites;
  }
}

static int check_move(int mask, int from, int to, const int *num, const int *before,
                      const double *field) {
  const int i = from % sites, j = to % sites;
  const int s = from / sites, t = to / sites;
  int expected[sparseCounts], result[sparseCounts];
  MakeProjCnt(expected, num);
  if (field) {
    unsigned changed[4];
    memset(changed, 0xff, sizeof(changed));
    memset(result, 0x55, sizeof(result));
    updateProjection(i, j, s, t, result, before, num, changed);
    for (int p = 0; p < NProj; ++p) {
      const int touched = (changed[p / projectionWordBits] >> (p % projectionWordBits)) & 1u;
      if ((touched ? result[p] : before[p]) != expected[p]) {
        fprintf(stderr, "mask=%x move=%d->%d sparse count[%d] mismatch\n", mask, from, to, p);
        return 1;
      }
    }
    const double reference = LogProjRatio(expected, before);
    const double actual = projectionExponent(result, before, changed);
    const double ratio = ProjRatio(expected, before);
    if (memcmp(&actual, &reference, sizeof(actual)) != 0 ||
        projectionRatio(result, before, changed) != ratio) {
      fprintf(stderr, "mask=%x move=%d->%d log ratio %a expected %a\n",
              mask, from, to, actual, reference);
      return 1;
    }
    const double fromField = projectionFieldRatio(field, i, j, s, num);
    if (!(fabs(fromField - ratio) <= 64 * DBL_EPSILON * ratio)) {
      fprintf(stderr, "mask=%x move=%d->%d field ratio %a expected %a\n",
              mask, from, to, fromField, ratio);
      return 1;
    }
    int accepted[sparseCounts];
    memcpy(accepted, before, sizeof(accepted));
    commitProjection(accepted, result, changed);
    if (memcmp(accepted, expected, sizeof(accepted)) != 0) return 1;
    return 0;
  }
  for (int fsz = (s != t); fsz <= 1; ++fsz) {
    for (int inplace = 0; inplace <= 1; ++inplace) {
      const int *old = inplace ? result : before;
      if (inplace) memcpy(result, before, NProj * sizeof(*result));
      else memset(result, 0x55, sizeof(result));
      if (fsz) UpdateProjCnt_fsz(i, j, s, t, result, old, num);
      else UpdateProjCnt(i, j, s, result, old, num);
      for (int k = 0; k < NProj; ++k) {
        if (result[k] == expected[k]) continue;
        fprintf(stderr, "mask=%x move=%d->%d fsz=%d inplace=%d count[%d]=%d expected=%d\n",
                mask, from, to, fsz, inplace, k, result[k], expected[k]);
        return 1;
      }
    }
  }
  return 0;
}

static int check_ring(int sparse) {
  int num[orbitals], before[sparseCounts];
  double field[orbitals];
  int fieldSize = 0;
  if (sparse && (projectionTransferPlan(&fieldSize) != 4 ||
      fieldSize != sites * ((NJastrowIdx != 0) + (NSpinJastrowIdx != 0)))) return 1;
  for (int mask = 0; mask < (1 << orbitals); ++mask) {
    for (int i = 0; i < orbitals; ++i) num[i] = (mask >> i) & 1;
    MakeProjCnt(before, num);
    if (fieldSize) projectJastrow(NULL, field, num);
    for (int from = 0; from < orbitals; ++from) {
      if (!num[from]) continue;
      num[from] = 0;
      for (int to = 0; to < orbitals; ++to) {
        if (num[to] || (sparse && (from == to || from / sites != to / sites))) continue;
        num[to] = 1;
        if (check_move(mask, from, to, num, before, fieldSize ? field : NULL)) return 1;
        num[to] = 0;
      }
      num[from] = 1;
    }
  }
  return 0;
}

int main(void) {
  configure_ring();
  /* Independent check for shared doublon-holon counting. In D D H H up,
     each species sees counts {0,1} at distance one and {1,2} at distance two.
     The two shells interleave by bin. The four-site count is always two. */
  const int sample[orbitals] = {1, 1, 0, 0, 1, 1, 1, 0, 0, 0};
  const int known[counts] = {1, 1, -2, 0, 0, 0, 0,
                             1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1,
                             0, 0, 0, 0, 2, 2, 0, 0, 0, 0};
  int before[sparseCounts];
  MakeProjCnt(before, sample);
  if (memcmp(before, known, sizeof(known)) != 0) {
    fprintf(stderr, "Incorrect counts for the reference ring\n");
    return 1;
  }
  int fieldSize = -1;
  if (projectionTransferPlan(&fieldSize) || fieldSize || check_ring(0)) return 1;

  /* Nonmonotonic shared classes straddle a word boundary and leave a
   * whole word untouched. Spin factors occupy the partial final word. */
  static double complex coefficients[sparseCounts];
  Proj = coefficients;
  NDoublonHolon2siteIdx = NDoublonHolon4siteIdx = 0;
  NProj = NGutzwillerIdx + NJastrowIdx + NSpinJastrowIdx;
  if (projectionTransferPlan(&fieldSize) || fieldSize) return 1;
  NProj = sparseCounts;
  NJastrowIdx = NProj - NGutzwillerIdx - NSpinJastrowIdx;
  const int index[] = {projectionWordBits, projectionWordBits - 1, 2 * projectionWordBits - 1};
  for (int i = 0; i < sites; ++i)
    for (int j = i + 1; j < sites; ++j)
      JastrowIdx[i][j] = index[JastrowIdx[i][j]] - NGutzwillerIdx;
  for (int p = 0; p < NProj; ++p) Proj[p] = 0.1 * (p % 11 - 5) + 0.03 * I;
  if (projectionTransferWords() != 4 || check_ring(1)) return 1;

  /* Exercise each field independently, including a spin field at offset zero. */
  NSpinJastrowIdx = 0;
  NJastrowIdx = NProj - NGutzwillerIdx;
  if (check_ring(1)) return 1;
  /* A sparse charge table and a dense table can have the same peak
   * but different worst-case errors. Include both endpoints. */
  double charge[sites*sites] = {0};
  charge[1] = charge[sites] = 40.0;
  if (projectionFieldSize(40.0, NULL) ||
      projectionFieldSize(40.0, charge) != sites) return 1;
  for (int i = 0; i < sites*sites; ++i)
    charge[i] = i % (sites+1) ? 40.0 : 0.0;
  if (projectionFieldSize(40.0, charge) || projectionFieldSize(INFINITY, charge)) return 1;
  NGutzwillerIdx = NJastrowIdx = 0;
  NSpinJastrowIdx = NProj;
  if (check_ring(1)) return 1;

  /* An unsafe finite coefficient still permits the ordered mask path. */
  Proj[0] = DBL_MAX;
  if (projectionTransferPlan(&fieldSize) != 4 || fieldSize) return 1;
  Proj[0] = 0.1;
#ifdef FE_DOWNWARD
  if (fesetround(FE_DOWNWARD) == 0) {
    if (projectionTransferPlan(&fieldSize) || fieldSize || fesetround(FE_TONEAREST)) return 1;
  }
#endif
  MakeProjCnt(before, sample);
  const double invalid[] = {NAN, INFINITY, -INFINITY};
  for (int k = 0; k < 3; ++k) {
    Proj[2 * projectionWordBits] = invalid[k];
    if (projectionTransferPlan(&fieldSize) || fieldSize || !isnan(ProjRatio(before, before))) {
      fprintf(stderr, "An unchanged nonfinite coefficient was skipped\n");
      return 1;
    }
  }
  return 0;
}
