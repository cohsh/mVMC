/* Estimate one text series or independent rows of a headerless,
 * row-major matrix of native binary64 values. */
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "krylov_streaming_statistics.h"

static size_t positive_count(const char *text) {
  char *end;
  if (*text < '1' || *text > '9') return 0;
  errno = 0;
  const uintmax_t value = strtoumax(text, &end, 10);
  return errno || *end || value > SIZE_MAX ? 0 : (size_t)value;
}

static int read_series(double *values, size_t count, int binary, int last) {
  if (binary)
    return fread(values, sizeof(*values), count, stdin) == count &&
           (!last || getchar() == EOF) && !ferror(stdin);
  char extra;
  size_t used = 0;
  while (used < count && scanf("%lf", &values[used]) == 1) ++used;
  return used == count && scanf(" %c", &extra) == EOF && !ferror(stdin);
}

static int write_estimate(const double *values, size_t count) {
  MVMCKrylovTauIntResult result;
  const MVMCKrylovStatus status =
      mvmc_krylov_tau_int_geyer_initial_positive(values, count, &result);
  if (status != MVMC_KRYLOV_STATUS_OK || !result.valid) {
    fprintf(stderr, "Geyer estimation failed with status %d.\n", (int)status);
    return 0;
  }
  return printf("{\"n\":%zu,\"mean\":%.17g,\"variance\":%.17g,"
                "\"g\":%.17g,\"positive_pairs\":%zu}\n",
                result.sample_count, result.mean, result.variance,
                result.tau_int, result.positive_pair_count) >= 0;
}

int main(int argc, char **argv) {
  const int binary = argc == 4 && strcmp(argv[1], "--rows") == 0;
  if (!binary && argc != 2) {
    fprintf(stderr, "Usage: mvmc_series COUNT < values.txt\n"
                    "       mvmc_series --rows ROWS COUNT < values.bin\n");
    return EXIT_FAILURE;
  }
  const size_t rows = binary ? positive_count(argv[2]) : 1;
  const size_t count = positive_count(argv[argc-1]);
  if (!rows || !count || count > SIZE_MAX / sizeof(double) / rows) {
    fprintf(stderr, "Invalid sample count.\n");
    return EXIT_FAILURE;
  }
  if (binary && (sizeof(double) != 8 || FLT_RADIX != 2 || DBL_MANT_DIG != 53 ||
                 DBL_MIN_EXP != -1021 || DBL_MAX_EXP != 1024)) {
    fprintf(stderr, "Binary input requires native binary64 doubles.\n");
    return EXIT_FAILURE;
  }
#ifdef _WIN32
  if (binary && _setmode(_fileno(stdin), _O_BINARY) == -1) return EXIT_FAILURE;
#endif
  double *values = malloc(count * sizeof(*values));
  if (!values) {
    fprintf(stderr, "Cannot allocate the input series.\n");
    return EXIT_FAILURE;
  }
  int success = 1;
  for (size_t row = 0; row < rows && success; ++row) {
    if (!read_series(values, count, binary, row+1 == rows)) {
      if (binary) fprintf(stderr, "Expected exactly %zu rows of %zu binary64 values.\n", rows, count);
      else fprintf(stderr, "Expected exactly %zu scalar observations.\n", count);
      success = 0;
    } else {
      success = write_estimate(values, count);
    }
  }
  free(values);
  return success && fflush(stdout) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
