/* SPDX-License-Identifier: GPL-3.0-or-later
 * Arithmetic shared by LAPACK, batched LU and the resident chain solver.
 * The real instance is available without the host-only BackFlow headers.
 * The complex pass in pair_determinant.h supplies the other scalar type. */
#include <limits.h>
#if defined(MVMC_PAIR_REAL) && !MVMC_PAIR_REAL
#define PAIR_ARITH(name) name##_fcmp
#define PAIR_SCALAR double complex
#define PAIR_IS_FINITE finite_complex
#define PAIR_MAGNITUDE maxComplexComponent
#define PAIR_SCALE scaleComplex
#define PAIR_TARGET
#elif !defined(MVMC_PAIR_ARITHMETIC_H)
#define MVMC_PAIR_ARITHMETIC_H
#include <float.h>
#include <math.h>
#include <stddef.h>

#define PAIR_ARITH(name) name##_real
#define PAIR_SCALAR double
#define PAIR_IS_FINITE isfinite
#define PAIR_MAGNITUDE fabs
#define PAIR_SCALE scalbn
#ifdef __CUDACC__
#include "cuda_burst.h"
#define PAIR_TARGET __host__ __device__
#else
#define PAIR_TARGET
#endif

static PAIR_TARGET inline double pairColumnSum(const double *column, int n) {
  double sum = 0;
#ifdef __CUDA_ARCH__
  cudaBurst(0, n, 1, [&](int i) { return fabs(column[i]); }, [&](int, double value) { sum += value; });
#else
  for (int i = 0; i < n; ++i) sum += fabs(column[i]);
#endif
  return isfinite(sum) ? sum : INFINITY;
}

static PAIR_TARGET inline int pairInverseResolved(double pf, double condition) {
  return isfinite(pf) && fabs(pf) >= DBL_MIN &&
         condition > 0 && condition < 1 / sqrt(DBL_EPSILON);
}
#endif

#ifdef PAIR_ARITH
/* Keep both operands of a product in the ordinary binary64 range.
 * A subnormal intermediate can lose digits even if the determinant and
 * the condition number are both unexceptional. Only rescale extremes. */
static PAIR_TARGET inline PAIR_SCALAR PAIR_ARITH(pairMantissa)(PAIR_SCALAR z, long long *power) {
  const double m=PAIR_MAGNITUDE(z);
  if((m>=ldexp(1.0,-500) && m<=ldexp(1.0,500)) || m==0 || !isfinite(m)) return z;
  const int shift=ilogb(m);
  *power+=shift;
  return PAIR_SCALE(z,-shift);
}

/* The Pfaffian of [0 F; -F^T 0] is the determinant of F times this sign.
 * Multiply it by one pivot at a time and collect the scales separately. */
static PAIR_TARGET inline double PAIR_ARITH(pairPfSign)(int block) {
  return ((block&3)==2 || (block&3)==3) ? -1.0 : 1.0;
}

static PAIR_TARGET inline PAIR_SCALAR PAIR_ARITH(pairPfStep)(PAIR_SCALAR value, PAIR_SCALAR pivot,
                                                             int interchanged, long long *power) {
  if(interchanged) value=-value;
  pivot=PAIR_ARITH(pairMantissa)(pivot,power);
  return PAIR_ARITH(pairMantissa)(value,power)*pivot;
}

static PAIR_TARGET inline PAIR_SCALAR PAIR_ARITH(pairPfScale)(PAIR_SCALAR value, long long power) {
  if(!power || !PAIR_IS_FINITE(value) || value==0) return value;
  if(power>INT_MAX) return NAN;
  if(power<INT_MIN) return 0;
  return PAIR_SCALE(value,(int)power);
}

/* The pivot sequence uses LAPACK's one-based row indices. */
static PAIR_TARGET inline PAIR_SCALAR PAIR_ARITH(BFStablePf)(const PAIR_SCALAR *lu, const int *pivot, int block) {
  PAIR_SCALAR value=PAIR_ARITH(pairPfSign)(block);
  long long power=0;
  for(int i=0;i<block;i++)
    value=PAIR_ARITH(pairPfStep)(value,lu[(size_t)i*block+i],pivot[i]!=i+1,&power);
  return PAIR_ARITH(pairPfScale)(value,power);
}

/* Expand column-major F^-1 into the two opposite-spin blocks of
 * the row-major skew inverse. The same-spin blocks are zero. */
static PAIR_TARGET inline void PAIR_ARITH(pairInverseEntry)(
    PAIR_SCALAR *inverse, int block, int i, int j, PAIR_SCALAR value) {
  const size_t dim = 2 * (size_t)block;
  inverse[(block+i)*dim+j] = value;
  inverse[j*dim+block+i] = -value;
}

#undef PAIR_TARGET
#undef PAIR_SCALE
#undef PAIR_MAGNITUDE
#undef PAIR_IS_FINITE
#undef PAIR_ARITH
#undef PAIR_SCALAR
#endif
