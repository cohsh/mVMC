#ifndef MVMC_SAMPLER_BLOCK_H
#define MVMC_SAMPLER_BLOCK_H

#include <stdlib.h>

/* The real FSZ sampler uses fixed widths. Other samplers accept an
 * environment override. Only paths 0 and 4 exclusively push one column.
 * An exchange, a pair spin flip or a doublon hop needs two free columns
 * together, even immediately after a flush. */
static inline int SamplerBlockSize(int path, int real_mode, int fsz,
                                   int previous, const char *override) {
  const int default_size = path == 0 ? (real_mode && !fsz ? 2 : 4) : 20;
  if (real_mode && fsz) return default_size;
  const long requested = override ? strtol(override, NULL, 10) : previous;
  if (requested < 1 || requested > 100) return default_size;
  if (requested == 1 && path != 0 && path != 4) return 2;
  return (int)requested;
}

#endif
