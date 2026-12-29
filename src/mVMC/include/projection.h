#ifndef _PROJECTION_
#define _PROJECTION_

/* A transfer can borrow an immutable field for the original configuration
 * or mark changed counts in private scratch. Null pointers select dense counts. */
typedef struct {
  const double *field;
  unsigned *changed;
#ifdef MVMC_CUDA_HOPS
  const double *ratios;
#endif
} ProjectionTransfer;

extern inline double LogProjVal(const int *projCnt);
extern inline double LogProjRatio(const int *projCntNew, const int *projCntOld);
extern inline double ProjRatio(const int *projCntNew, const int *projCntOld);
void MakeProjCnt(int *projCnt, const int *eleNum);
void UpdateProjCnt(const int ri, const int rj, const int s,
				   int *projCntNew, const int *projCntOld,
				   const int *eleNum);
void UpdateProjCnt_fsz(int ri, int rj, int s, int t, int *projCntNew,
                       const int *projCntOld, const int *eleNum);

void MakeProjBFCnt(int *projCnt, const int *eleNum);

#endif
