/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_CUDA_SR_H
#define MVMC_CUDA_SR_H

#include <stddef.h>

/* One solve owns the packed columns and keeps the original host copy
 * intact for verification and a possible CPU restart. */
typedef struct {
  struct CudaSRStorage *device;
  size_t matrix_bytes, workspace_bytes;
  unsigned long long products;
  int failed, ordered;
} CudaSR;

/* Initialize a zeroed workspace. The two real blocks of a complex
 * derivative must be contiguous, as in SRCGWorkspaceLayout. */
int cudaSRCreate(CudaSR *sr, int n, int samples, int parts, const double *columns);
void cudaSRDestroy(CudaSR *sr);

/* Process the components in order, copying x on the first component
 * and returning the accumulated vector on the last. Discard on failure. */
int cudaSRComponent(CudaSR *sr, int part, const double *x, double *z);

/* Form the upper triangle of B^T B from n-by-m column-major B. The
 * separate m-by-m output is valid only on success. The reported device
 * buffer size excludes the CUDA context and library storage. */
int cudaSRGram(int n, int m, const double *b, double *gram, size_t *workspace_bytes);

#endif
