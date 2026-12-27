/* Read one ordered scalar series and expose the solver's Geyer estimate. */
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "krylov_streaming_statistics.h"

int main(int argc, char **argv) {
  char *end, extra;
  MVMCKrylovTauIntResult result;
  if (argc != 2) {
    fprintf(stderr, "Usage: mvmc_series COUNT < values.txt\n");
    return EXIT_FAILURE;
  }
  errno = 0;
  const uintmax_t count = strtoumax(argv[1], &end, 10);
  if (argv[1][0] < '1' || argv[1][0] > '9' || errno || *end ||
      count == 0 || count > SIZE_MAX / sizeof(double)) {
    fprintf(stderr, "Invalid sample count.\n");
    return EXIT_FAILURE;
  }
  double *values = malloc((size_t)count * sizeof(*values));
  if (!values) {
    fprintf(stderr, "Cannot allocate the input series.\n");
    return EXIT_FAILURE;
  }
  size_t used = 0;
  while (used < count && scanf("%lf", &values[used]) == 1) ++used;
  if (used != count || scanf(" %c", &extra) != EOF || ferror(stdin)) {
    fprintf(stderr, "Expected exactly %zu scalar observations.\n", (size_t)count);
    free(values);
    return EXIT_FAILURE;
  }
  const MVMCKrylovStatus status =
      mvmc_krylov_tau_int_geyer_initial_positive(values, used, &result);
  free(values);
  if (status != MVMC_KRYLOV_STATUS_OK || !result.valid) {
    fprintf(stderr, "Geyer estimation failed with status %d.\n", (int)status);
    return EXIT_FAILURE;
  }
  printf("{\"n\":%zu,\"mean\":%.17g,\"variance\":%.17g,"
         "\"g\":%.17g,\"positive_pairs\":%zu}\n",
         result.sample_count, result.mean, result.variance,
         result.tau_int, result.positive_pair_count);
  return EXIT_SUCCESS;
}
