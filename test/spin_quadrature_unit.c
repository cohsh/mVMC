/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include "spin_quadrature.h"
#include "../src/mVMC/gauleg.c"
#include "../src/mVMC/legendrepoly.c"

/* Independent power moments of the signed measure used by the solver. */
static long double moment(int n, const double *grid, int degree, int spin) {
  long double sum = 0;
  for (int i = 0; i < n; ++i) {
    const long double x = cosl(grid[i]);
    sum += grid[n+i] * powl(x, degree) * LegendrePoly(x, spin);
  }
  return sum;
}

int main(void) {
  const int cases[][4] = {{8,4,0,3}, {12,6,2,5}, {32,18,0,10},
                          {19,7,3,6}, {10,4,4,5}, {32,19,1,11}};
  if (spinRuleOrder(1,4,0) || spinRuleOrder(3,4,0) ||
      spinRuleOrder(8,4,5) || spinRuleOrder(8,4,-1) ||
      spinRuleOrder(8,1,0) || spinRuleOrder(8,INT_MAX,1)) return 1;
  for (size_t i = 0; i < sizeof(cases)/sizeof(*cases); ++i) {
    const int n = cases[i][0], p = cases[i][1], spin = cases[i][2];
    const int k = spinRuleOrder(n, p, spin);
    double original[64], error;
    if (k != cases[i][3]) return 2;
    SpinIntegrationGrid(n, original, original+n);
    double *grid = compressedSpinRule(n, k, &error);
    if (!grid) return 3;
    for (int j = 0; j < k; ++j)
      if (!(grid[k+j] > 0 && grid[j] > 0 && grid[j] < M_PI)) return 4;
    for (int d = 0; d <= p; ++d) {
      long double diff = moment(n, original, d, spin) - moment(k, grid, d, spin);
      if (!(fabsl(diff) < 6e-14L)) return 5;
    }
    printf("n=%d pairs=%d S=%d k=%d error=%.17g\n", n, p, spin, k, error);
    free(grid);
  }
  return 0;
}
