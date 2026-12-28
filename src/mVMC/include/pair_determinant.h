/* Included once per scalar type by backflow_stable.c. */
#include <limits.h>
#if MVMC_PAIR_REAL
#define PAIR_VALUE double
#define PAIR_NAME(name) name##_real
#define PAIR_EVALUATE BFStableEvaluate_real_workspace
#define PAIR_WORKSPACE BFStableWorkspaceReal
#define PAIR_GETRF M_DGETRF
#define PAIR_GETRI M_DGETRI
#define PAIR_FINITE isfinite
#define PAIR_MAGNITUDE fabs
#define PAIR_SCALE scalbn
#else
#define PAIR_VALUE double complex
#define PAIR_NAME(name) name##_fcmp
#define PAIR_EVALUATE BFStableEvaluate_fcmp_workspace
#define PAIR_WORKSPACE BFStableWorkspaceFcmp
#define PAIR_GETRF M_ZGETRF
#define PAIR_GETRI M_ZGETRI
#define PAIR_FINITE finite_complex
#define PAIR_MAGNITUDE maxComplexComponent
#define PAIR_SCALE scaleComplex
#endif

static inline int PAIR_NAME(BFStableBuild)(const PAIR_VALUE *slater, const int *eleIdx,
    int globalQp, int n, const int *msa, const PAIR_VALUE *vec, PAIR_VALUE *f,
    int *rowMap) {
  if(!slater || !eleIdx || !f || !rowMap
     || Nsize <= 0 || Ne <= 0 || Nsize != 2LL*Ne
     || Nsite <= 0 || Nsite2 != 2LL*Nsite || globalQp < 0 || globalQp >= NQPFull
     || n < 0 || n > Nsize || (n && (!msa || !vec))) return BF_PF_INVALID_ARGUMENT;
  for(int i=0;i<Nsize;i++) {
    if(eleIdx[i] < 0 || eleIdx[i] >= Nsite) return BF_PF_INVALID_ARGUMENT;
    rowMap[i]=-1;
  }
  for(int k=0;k<n;k++) {
    if(msa[k]<0 || msa[k]>=Nsize || rowMap[msa[k]]!=-1)
      return BF_PF_INVALID_ARGUMENT;
    rowMap[msa[k]]=k;
  }
  const PAIR_VALUE *slt=slater+(size_t)globalQp*Nsite2*Nsite2;
  int status=BF_PF_OK;
  /* Preserve the exact zero-block contract even though only F is factored. */
  for(int spin=0;spin<2;spin++) for(int i=1;i<Ne;i++) for(int j=0;j<i;j++) {
      const int ii=spin*Ne+i, jj=spin*Ne+j;
      /* Unchanged entries use the base configuration; changed rows already
       * contain the candidate entries, including intersections of two rows. */
      PAIR_VALUE value;
      if(rowMap[ii]>=0) value=vec[(size_t)rowMap[ii]*Nsize+jj];
      else if(rowMap[jj]>=0) value=-vec[(size_t)rowMap[jj]*Nsize+ii];
      else value=slt[(size_t)(eleIdx[ii]+spin*Nsite)*Nsite2+eleIdx[jj]+spin*Nsite];
      if(!PAIR_FINITE(value)) status=BF_PF_NONFINITE;
      if(value!=0.0) status=BF_PF_INVALID_ARGUMENT;
  }
  for(int j=0;j<Ne;j++) for(int i=0;i<Ne;i++) {
    const int down=Ne+j, up=i;
    PAIR_VALUE value;
    if(rowMap[down]>=0) value=vec[(size_t)rowMap[down]*Nsize+up];
    else if(rowMap[up]>=0) value=-vec[(size_t)rowMap[up]*Nsize+down];
    else value=slt[(size_t)(eleIdx[down]+Nsite)*Nsite2+eleIdx[up]];
    if(!PAIR_FINITE(value)) status=BF_PF_NONFINITE;
    f[(size_t)j*Ne+i]=-value; /* column-major F from A=[0 F;-F^T 0] */
  }
  return status;
}

/* Keep both operands of a product in the ordinary binary64 range.
 * A subnormal intermediate can lose digits even if the determinant and
 * the condition number are both unexceptional. Only rescale extremes. */
static inline PAIR_VALUE PAIR_NAME(pairMantissa)(PAIR_VALUE z, long long *power) {
  const double m=PAIR_MAGNITUDE(z);
  if((m>=0x1p-500 && m<=0x1p500) || m==0 || !isfinite(m)) return z;
  const int shift=ilogb(m);
  *power+=shift;
  return PAIR_SCALE(z,-shift);
}

/* The pivot sequence uses LAPACK's one-based row indices. */
static inline PAIR_VALUE PAIR_NAME(BFStablePf)(const PAIR_VALUE *lu, const int *pivot, int block) {
  PAIR_VALUE value=((block&3)==2 || (block&3)==3) ? -1.0 : 1.0;
  long long power=0;
  for(int i=0;i<block;i++) {
    if(pivot[i]!=i+1) value=-value;
    const PAIR_VALUE diag=PAIR_NAME(pairMantissa)(lu[(size_t)i*block+i],&power);
    value=PAIR_NAME(pairMantissa)(value,&power)*diag;
  }
  if(!power || !PAIR_FINITE(value) || value==0) return value;
  if(power>INT_MAX) return NAN;
  if(power<INT_MIN) return 0;
  return PAIR_SCALE(value,(int)power);
}

static inline int PAIR_NAME(BFStableExpand)(const PAIR_VALUE *f, PAIR_VALUE *inverse, int block) {
  const int dim=2*block;
  int status=BF_PF_OK;
  memset(inverse,0,(size_t)dim*dim*sizeof(*inverse));
  for(int j=0;j<block;j++) for(int i=0;i<block;i++) {
    const PAIR_VALUE value=f[(size_t)j*block+i];
    if(!PAIR_FINITE(value)) status=BF_PF_NONFINITE;
    inverse[(size_t)(block+i)*dim+j]=value;
    inverse[(size_t)j*dim+block+i]=-value;
  }
  return status;
}

static inline int PAIR_NAME(BFStableFactor)(PAIR_VALUE *f, PAIR_VALUE *pf, PAIR_VALUE *inverse,
    int *pivot, PAIR_VALUE *work, int lwork, int globalQp, int stage) {
  int block=Ne, info=0, status=BF_PF_OK;
  PAIR_GETRF(&block,&block,f,&block,pivot,&info);
  if(info<0) status=BFStatusFromLapack(info);
  if(status==BF_PF_OK && info>0) *pf=0.0;
  if(status==BF_PF_OK && info==0) *pf=PAIR_NAME(BFStablePf)(f,pivot,block);
  if(stage) {
    const int pfInfo=BFInjectNumericalInfo(stage,globalQp,0);
    if(pfInfo) status=BFStatusFromLapack(pfInfo);
    if(BFInjectNumericalNan(stage,globalQp)) *pf=NAN;
  }
  if(status==BF_PF_OK && !PAIR_FINITE(*pf)) status=BF_PF_NONFINITE;
  if(status==BF_PF_OK && inverse) {
    /* A singular F still represents a valid zero Pfaffian, but it cannot
     * supply the inverse required by a committed state. */
    if(stage==BF_FAIL_ACCEPT_PF) info=BFInjectNumericalInfo(BF_FAIL_ACCEPT_LU,globalQp,info);
    status=BFStatusFromLapack(info);
    if(status==BF_PF_OK) {
      PAIR_GETRI(&block,f,&block,pivot,work,&lwork,&info);
      if(stage==BF_FAIL_ACCEPT_PF) info=BFInjectNumericalInfo(BF_FAIL_ACCEPT_INVERSE,globalQp,info);
      status=BFStatusFromLapack(info);
    }
    if(status==BF_PF_OK) status=PAIR_NAME(BFStableExpand)(f,inverse,block);
  }
  return status;
}

static inline int PAIR_EVALUATE(const PAIR_VALUE *slater,
    const int *eleIdx, int globalQp, int n, const int *msa,
    const PAIR_VALUE *vec, PAIR_VALUE *pf, PAIR_VALUE *inverse, int stage,
    PAIR_WORKSPACE *scratch) {
  if(!scratch || !scratch->factor || !scratch->iwork || !pf
     || (inverse && (!scratch->work || scratch->lwork<Ne)))
    return BF_PF_INVALID_ARGUMENT;
  int status=PAIR_NAME(BFStableBuild)(slater,eleIdx,globalQp,n,msa,vec,
      scratch->factor,scratch->iwork);
  if(status==BF_PF_OK) status=PAIR_NAME(BFStableFactor)(scratch->factor,pf,inverse,
      scratch->iwork,scratch->work,scratch->lwork,globalQp,stage);
  return status;
}

static inline int PAIR_NAME(BFStableEvaluate)(const PAIR_VALUE *slater, const int *eleIdx,
    int globalQp, int n, const int *msa, const PAIR_VALUE *vec,
    PAIR_VALUE *pf, PAIR_VALUE *inverse, int stage) {
  if(Nsize<=0 || Ne<=0 || LapackLWork<Nsize || !pf
     || (size_t)Ne>SIZE_MAX/(size_t)Ne/sizeof(PAIR_VALUE)
     || (size_t)LapackLWork>SIZE_MAX/sizeof(PAIR_VALUE)) return BF_PF_INVALID_ARGUMENT;
  PAIR_VALUE *a=malloc((size_t)Ne*Ne*sizeof(*a));
  PAIR_VALUE *work=malloc((size_t)LapackLWork*sizeof(*work));
  int *pivot=malloc((size_t)Nsize*sizeof(*pivot));

  PAIR_WORKSPACE scratch={a,work,pivot,LapackLWork};
  const int status=a && work && pivot
      ? PAIR_EVALUATE(slater,eleIdx,globalQp,n,msa,vec,
          pf,inverse,stage,&scratch)
      : BF_PF_INVALID_ARGUMENT;
  free(a); free(work); free(pivot);
  return status;
}

static inline int PAIR_NAME(BFStableRange)(const PAIR_VALUE *slater, const int *eleIdx,
    int qpStart, int qpEnd, PAIR_VALUE *pfMOut, PAIR_VALUE *invMOut, size_t invMQpStride,
    PAIR_VALUE *bufM, int *iwork, PAIR_VALUE *work, int lwork) {
  if(qpStart<0 || qpEnd<qpStart || qpEnd>NQPFull) return BF_PF_INVALID_ARGUMENT;
  if(qpStart==qpEnd) return BF_PF_OK;
  if(Nsize<=0 || !pfMOut || !invMOut || !bufM || !iwork || !work
     || lwork<Nsize || invMQpStride<(size_t)Nsize*Nsize
     || invMQpStride>(size_t)PTRDIFF_MAX/sizeof(*invMOut)/(size_t)(qpEnd-qpStart))
    return BF_PF_INVALID_ARGUMENT;
  PAIR_WORKSPACE scratch={bufM,work,iwork,lwork};
  for(int q=qpStart;q<qpEnd;q++) {
    const int status=PAIR_EVALUATE(slater,eleIdx,q,0,NULL,NULL,
        pfMOut+(q-qpStart),invMOut+(size_t)(q-qpStart)*invMQpStride,0,&scratch);
    if(status!=BF_PF_OK) return status;
  }
  return BF_PF_OK;
}

#undef PAIR_SCALE
#undef PAIR_MAGNITUDE
#undef PAIR_FINITE
#undef PAIR_GETRI
#undef PAIR_GETRF
#undef PAIR_WORKSPACE
#undef PAIR_EVALUATE
#undef PAIR_NAME
#undef PAIR_VALUE
