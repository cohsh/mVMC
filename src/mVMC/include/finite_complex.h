#ifndef MVMC_FINITE_COMPLEX_H
#define MVMC_FINITE_COMPLEX_H

#include <complex.h>
#include <math.h>
#include <stddef.h>

/* Check components separately. Their sum can overflow for finite inputs. */
static inline int finite_complex(double complex value) {
  return isfinite(creal(value)) && isfinite(cimag(value));
}

static inline int finiteRealArray(const double complex *values, size_t count) {
  for (size_t i = 0; i < count; ++i)
    if (!isfinite(creal(values[i])) || cimag(values[i]) != 0.0) return 0;
  return 1;
}

static inline int exact_complex_zero(double complex value) {
  return creal(value) == 0.0 && cimag(value) == 0.0;
}

static inline double maxComplexComponent(double complex z) {
  return fmax(fabs(creal(z)), fabs(cimag(z)));
}

static inline double complex scaleComplex(double complex z, int exponent) {
  return scalbn(creal(z), exponent) + I * scalbn(cimag(z), exponent);
}

#endif
