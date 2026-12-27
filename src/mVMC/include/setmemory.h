#ifndef _SETMEMORY
#define _SETMEMORY

#include "mvmc_mpi.h"

void SetMemoryDef();
void FreeMemoryDef();
void SetMemory(MPI_Comm comm, int rank, int size);
void FreeMemory();

#endif
