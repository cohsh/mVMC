#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gc_size.h"
#include "../src/mVMC/stcopt_cg_layout.h"

static int check_boundaries(void) {
  void *zeroAllocation;

  if (GCCheckedMulSize(0, SIZE_MAX) != 0) return 1;
  if (GCCheckedMulSize(1, SIZE_MAX) != SIZE_MAX) return 1;
  if (GCCheckedAddSize(SIZE_MAX - 1, 1) != SIZE_MAX) return 1;
  if (GCNonnegativeSize(0, "zero") != 0) return 1;
  if (GCNonnegativeSize(LONG_MAX, "long max") != (size_t)LONG_MAX) {
    return 1;
  }
  if (GCCheckedSizeToInt((size_t)INT_MAX, "int max") != INT_MAX) return 1;
  /* 7G workspace bound of the GC spin-projection input gate. */
  if (!GCProjectionWorkspaceFitsInt(1, 1)) return 1;
  if (!GCProjectionWorkspaceFitsInt(INT_MAX / 7, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(INT_MAX / 7 + 1, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(400000000, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(INT_MAX / 2, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(1073741824, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(INT_MAX, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(0, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(-1, 1)) return 1;
  if (GCProjectionWorkspaceFitsInt(INT_MIN, 1)) return 1;

  {
    const int translations[] = {1, 2, 4, 7, 1024, INT_MAX / 2, INT_MAX};
    size_t i;
    for (i = 0; i < sizeof translations / sizeof translations[0]; ++i) {
      const int r = translations[i];
      const int bound = (int)(INT_MAX / (2LL * r + 5));
      if (bound > 0 && !GCProjectionWorkspaceFitsInt(bound, r)) return 1;
      if (GCProjectionWorkspaceFitsInt(bound + 1, r)) return 1;
      if (GCProjectionWorkspaceFitsInt(INT_MAX, r)) return 1;
    }
    if (GCProjectionWorkspaceFitsInt(1, 0) ||
        GCProjectionWorkspaceFitsInt(1, -1) ||
        GCProjectionWorkspaceFitsInt(1, INT_MIN)) return 1;
  }

  /* Exercise large column offsets without allocating a sample matrix. */
  const SRCGLayout real = SRCGWorkspaceLayout(32768, 65536, 0);
  if (real.count != 2147811328ULL || real.r + 32768 != real.count ||
      real.yReal != real.imag || real.yImag != real.partialSum) return 1;
  const SRCGLayout cmp = SRCGWorkspaceLayout(16384, 65536, 1);
  if (cmp.count != 2147745792ULL || cmp.r + 16384 != cmp.count ||
      cmp.yReal - cmp.imag != 1073741824ULL ||
      cmp.partialSum - cmp.yImag != 65536) return 1;

  /* Real Gram storage ends immediately before the row scales. In
   * sample space the projected RHS must stay outside that interval. */
  const SRCGLayout sample = SRCGWorkspaceLayout(12, 6, 0);
  const SRCGLayout direct = SRCGWorkspaceLayout(6, 18, 0);
  if (sample.partialSum != sample.yReal + 6 || sample.partialSum + 36 != sample.r ||
      direct.yReal + 36 != direct.r) return 1;

  /* A 6 by 48 matrix fits either orientation. Four CG iterations pay
   * for a parameter solve but not the two additional Woodbury products. */
  if (!SRAutoGramFits(6, 48, 0, 4, 1) || SRAutoGramFits(6, 48, 1, 4, 1) ||
      !SRAutoGramFits(6, 48, 1, 5, 1)) return 1;
  if (SRAutoGramFits(0, 48, 1, 5, 1) || SRAutoGramFits(6, 11, 0, 100, 1) ||
      !SRAutoGramFits(6, 12, 0, 100, 1)) return 1;
  if (SRAutoGramFits(32, 1962, 1, 16, 1) || !SRAutoGramFits(32, 1962, 1, 2048, 1) ||
      !SRAutoGramFits(128, 6176, 1, 4096, 1) ||
      !SRAutoGramFits(INT_MAX / 2, INT_MAX, 1, INT_MAX, 1)) return 1;

  /* Splitting the samples halves the product budget but leaves the
   * root factorization intact. Communication can be limiting even
   * when the arithmetic fits: 6^2 + 6 + 2*6 exceeds 4*2*6. */
  if (SRAutoGramFits(6, 48, 0, 4, 2) || !SRAutoGramFits(6, 48, 0, 5, 2) ||
      SRAutoGramFits(6, 192, 0, 4, 2) || !SRAutoGramFits(6, 192, 0, 4, 1) ||
      SRAutoGramFits(6, 48, 1, 16, 4) || !SRAutoGramFits(6, 49, 1, 16, 2) ||
      SRGramBlock(INT_MAX, 2) != INT_MAX / 2 + 1) return 1;

  /* The 8 x 8 fixed-work SR-CG case previously split these 128 samples. */
  if (unsetenv("MVMC_CG_PANELS") || SRCGProductWidth(4170, 128, 1, 1) != 128 ||
      setenv("MVMC_CG_PANELS", "0", 1) || SRCGProductWidth(4170, 128, 1, 1) != 128 ||
      setenv("MVMC_CG_PANELS", "1", 1) || SRCGProductWidth(4170, 128, 1, 1) != 8 ||
      SRCGProductWidth(4170, 128, 1, 0) != 128 || SRCGProductWidth(4170, 128, 2, 1) != 128 ||
      SRCGProductWidth(2048, 129, 1, 1) != 16 || SRCGProductWidth(0, 128, 1, 1) != 128 ||
      SRCGProductWidth(INT_MAX, 3, 1, 1) != 3 || SRCGProductWidth(4096, 0, 1, 1) != 0 ||
      unsetenv("MVMC_CG_PANELS")) return 1;

  zeroAllocation = GCCheckedMalloc(0, "logical zero allocation");
  if (zeroAllocation == NULL) return 1;
  free(zeroAllocation);
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 1) return check_boundaries();
  if (strcmp(argv[1], "mul_overflow") == 0) {
    (void)GCCheckedMulSize(SIZE_MAX, 2);
  } else if (strcmp(argv[1], "add_overflow") == 0) {
    (void)GCCheckedAddSize(SIZE_MAX, 1);
  } else if (strcmp(argv[1], "negative") == 0) {
    (void)GCNonnegativeSize(-1, "negative test value");
  } else if (strcmp(argv[1], "int_overflow") == 0) {
    (void)GCCheckedSizeToInt((size_t)INT_MAX + 1, "int overflow");
  } else {
    fprintf(stderr, "unknown gc_size_unit mode: %s\n", argv[1]);
    return 2;
  }
  fprintf(stderr, "expected gc_size helper to terminate\n");
  return 1;
}
