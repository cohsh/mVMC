#ifndef MVMC_FINITE_COMPLEX_H
#define MVMC_FINITE_COMPLEX_H

#include <complex.h>
#include <math.h>

/* Check components separately. Their sum can overflow for finite inputs. */
static inline int finite_complex(double complex value) {
  return isfinite(creal(value)) && isfinite(cimag(value));
}

static inline int exact_complex_zero(double complex value) {
  return creal(value) == 0.0 && cimag(value) == 0.0;
}

#endif
