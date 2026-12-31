/* Exercise the production matrix wrappers. The spies delegate to the actual
 * PFAPACK/ltl2inv routines except in explicitly labelled error-contract tests.
 * Serial and OpenMP runs share the same two-component fixtures. */
#include <complex.h>
#include <float.h>
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _mpi_use
#include <mpi.h>
#else
typedef int MPI_Comm;
#endif
#include "global.h"
#include "blas_externs.h"

static int fault, inversions, last_info, failures, cases, rank_id, rank_count=1;
static int pair_lus;
static int snapshot, small;
static double max_residual, max_scaled_skew, max_cofactor_error;
static void spy_dgetrf(const int *m,const int *n,double *a,const int *ld,int *p,int *info) {
  M_DGETRF(m,n,a,ld,p,info);
  if (*m==Ne && *n==Ne && *ld==Ne) {
#pragma omp atomic update
    ++pair_lus;
  }
}
static void spy_dsktrf(const char *u,const char *m,const int *n,double *a,
    const int *lda,int *p,double *w,const int *lw,int *info) {
  M_DSKTRF(u,m,n,a,lda,p,w,lw,info);
#pragma omp atomic write
  last_info=*info;
  if(fault==1) *info=-4;
  if(fault>=2 && fault<=4) { *info=2; a[*lda]=fault==2?0:fault==3?NAN:INFINITY; }
}
static void spy_zsktrf(const char *u,const char *m,const int *n,double complex *a,
    const int *lda,int *p,double complex *w,const int *lw,int *info) {
  M_ZSKTRF(u,m,n,a,lda,p,w,lw,info);
#pragma omp atomic write
  last_info=*info;
  if(fault==1) *info=-4;
  if(fault>=2 && fault<=4) { *info=2; a[*lda]=fault==2?0:fault==3?NAN:INFINITY; }
  if(fault==8) {
    double parts[2]={1,NAN}; *info=2; memcpy(&a[*lda],parts,sizeof(parts));
  }
}
static void spy_inv_d(int n,double *a,int ld,int *p,double *v,double *w,int lw) {
#pragma omp atomic update
  ++inversions;
  utu2inv_d(n,a,ld,p,v,w,lw);
  if(fault==5) a[0]=INFINITY;
}
static void spy_inv_z(int n,double complex *a,int ld,int *p,double complex *v,double complex *w,int lw) {
#pragma omp atomic update
  ++inversions;
  utu2inv_z(n,a,ld,p,v,w,lw);
  if(fault==5) a[0]=INFINITY;
}
static void spy_pf_d(int n,double *a,int ld,int *p,double *pf) {
  utu2pfa_d(n,a,ld,p,pf); if(fault==6) *pf=INFINITY;
}
static void spy_pf_z(int n,double complex *a,int ld,int *p,double complex *pf) {
  utu2pfa_z(n,a,ld,p,pf);
  if(fault==6) *pf=INFINITY;
  if(fault==7) *pf=DBL_MAX+I*DBL_MAX;
}
#undef M_DSKTRF
#undef M_ZSKTRF
#undef M_DGETRF
#define M_DGETRF spy_dgetrf
#define M_DSKTRF spy_dsktrf
#define M_ZSKTRF spy_zsktrf
#define utu2inv_d spy_inv_d
#define utu2inv_z spy_inv_z
#define utu2pfa_d spy_pf_d
#define utu2pfa_z spy_pf_z
#include "../src/mVMC/matrix.c"
#include "canonical_math.h"
#include "chain_lanes.h"
#include "chain_tableau.h"

#define CHECK(x,msg) do { if(!(x)) { \
  fprintf(stderr,"rank=%d n=%d fault=%d: %s (line %d)\n",rank_id,Nsize,fault,msg,__LINE__); ++failures; } } while(0)
static void *allocate(size_t n,size_t s) {
  void *p=calloc(n,s); if(!p) {fprintf(stderr,"allocation failed\n");exit(2);} return p;
}
static double complex direct_pf(const double complex *a,int n);
static double complex minor_pf(const double complex *a,int n,int p,int q) {
  double complex sub[64];
  int k=0;
  for(int i=0;i<n;i++) if(i!=p && i!=q)
    for(int j=0;j<n;j++) if(j!=p && j!=q) sub[k++]=a[i*n+j];
  return direct_pf(sub,n-2);
}
static double complex direct_pf(const double complex *a,int n) {
  if(n==0) return 1;
  double complex sum=0;
  for(int j=1;j<n;j++) sum+=(j%2?1:-1)*a[j]*minor_pf(a,n,0,j);
  return sum;
}
/* Independent inverse from Pfaffian cofactors. Remove the common scale
 * before forming minors so the denominator cannot underflow in this test. */
static void reference_inverse(const double complex *a,int n,double scale,
                              double complex *inverse) {
  double complex unit[64];
  for(int k=0;k<n*n;k++)
    unit[k]=creal(a[k])/scale+I*(cimag(a[k])/scale);
  const double complex pf=direct_pf(unit,n);
  for(int i=0;i<n;i++) {
    inverse[i*n+i]=0;
    for(int j=i+1;j<n;j++) {
      inverse[i*n+j]=((i+j)%2?-1:1)*minor_pf(unit,n,i,j)/pf;
      inverse[j*n+i]=-inverse[i*n+j];
    }
  }
}
enum { PAIR_BLOCK=9, DENSE_SMALL };
/* Analytic block/tridiagonal Pfaffians, with an optional odd permutation. */
static double complex make_matrix(double complex *a,int n,int kind,int cx,double scale,double complex phase) {
  double complex expected=1;
  if(kind==DENSE_SMALL) {
    for (int j=1; j<n; ++j) for (int i=0; i<j; ++i) {
      double value = scale * (((31*i + 7*j + 13*i*j) % 37) - 18) / 17.0;
      a[i*n+j] = value;
      a[j*n+i] = -value;
    }
    return direct_pf(a,n);
  }
  if(kind==PAIR_BLOCK) {
    /* Cyclically permute a triangular F to force nontrivial LU pivots. */
    const int b=n/2;
    for(int i=0;i<b;i++) {
      const int row=(i+1)%b, col=b+i;
      a[row*n+col]=1.5+i;
      a[col*n+row]=-a[row*n+col];
      if(i) { a[row*n+col-1]=0.125; a[(col-1)*n+row]=-0.125; }
      expected*=a[row*n+col];
    }
    return (b*(b-1)/2+b-1)%2 ? -expected : expected;
  }
  for(int i=0;i<n;i+=2) {
    double complex v=scale*(1.5+(i/2)%3)*phase;
    if(kind==3 && i==0) v=0;
    if(kind==4 && i==2*(n/4)) v=0;
    if(kind==5 && i==n-2) v=0;
    if(kind==6) v=0;
    a[i*n+i+1]=v; a[(i+1)*n+i]=-v; expected*=v;
  }
  if(kind==1) for(int i=1;i<n-1;i+=2) {
    double complex v=scale*(cx?0.125+0.0625*I:0.125);
    a[i*n+i+1]=v; a[(i+1)*n+i]=-v;
  }
  if(kind==2) {
    double complex *copy=allocate(n*n,sizeof(*copy));memcpy(copy,a,n*n*sizeof(*a));
    for(int i=0;i<n;i++) for(int j=0;j<n;j++) a[i*n+j]=copy[((i+1)%n)*n+(j+1)%n];
    expected=-expected; free(copy);
  }
  return expected;
}
static int rebuild(int cx,int fsz,int *idx,int *spn,int start,int end) {
  return cx ? (fsz?CalculateMAll_fsz(idx,spn,start,end):CalculateMAll_fcmp(idx,start,end))
            : (fsz?CalculateMAll_fsz_real(idx,spn,start,end):CalculateMAll_real(idx,start,end));
}
#ifdef MVMC_CUDA
static int cuda_pair_rebuild(const int *idx,int start,int count) {
  CudaLU *lu=cudaLUCreate(Ne,count);
  if(!lu) return 0;
  int *rowMap=allocate(Nsize,sizeof(*rowMap));
  double *norm=allocate(count,sizeof(*norm));
  double worst;
  int ok=packPairRange(lu,norm,0,idx,start,count,rowMap) && cudaLUSolve(lu,count)
         && unpackPairRange(lu,norm,0,count,&worst) && worst>1.0;
  /* The largest entry of column one is in row two in both projections. */
  for(int q=0;q<count && ok;q++) ok=lu->pivot[q*Ne]==2;
  free(norm);
  free(rowMap);
  cudaLUDestroy(lu);
  return ok;
}
#endif
static void pair_fallback_checks(const int *idx,int start,int end,int stride) {
  double *s=SlaterElm_real+start*stride;
  /* The other projection must still use the reduced kernel. */
  for(int spin=0;spin<2;spin++) {
    const int i=idx[spin*Ne]+spin*Nsite, j=idx[spin*Ne+1]+spin*Nsite;
    s[i*Nsite2+j]=0x1p-60;
    s[j*Nsite2+i]=-0x1p-60;
    inversions=pair_lus=0;
    CHECK(RebuildCanonicalRange(idx,start,end,1)==0,"nonzero same-spin entry");
    CHECK(inversions==1 && pair_lus==1,"no tolerance for same-spin entries");
    s[i*Nsite2+j]=s[j*Nsite2+i]=0;
  }
  /* One ill-conditioned invertible pair and one exact zero. */
  const int j=idx[Ne]+Nsite;
  for(int k=0;k<Ne;k++) {
    s[idx[k]*Nsite2+j]*=0x1p-42;
    s[j*Nsite2+idx[k]]*=0x1p-42;
  }
  memset(s+stride,0,stride*sizeof(*s));
  inversions=pair_lus=0;
  CHECK(RebuildCanonicalRange(idx,start,end,1)==0,"canonical singular recovery");
  CHECK(inversions==1 && pair_lus==2,"guarded fallback and singular factor");
  CHECK(isnormal(PfM_real[0]) && PfM_real[1]==0,"finite and zero weights stay distinct");
  for(int k=Nsize*Nsize;k<2*Nsize*Nsize;k++)
    CHECK(InvM_real[k]==0,"zero component clears the previous inverse");
}
static void check_projections(const double complex *a,int n,int kind,int cx,int fsz,int start,
                              double scale,double complex expected,const double complex *reference) {
  const int nsq=n*n;
  for(int qp=0;qp<2;qp++) {
    double complex pf=cx?PfM[qp]:PfM_real[qp];
    double qpScale=1+0.125*(start+qp);
    double complex qpExpected=expected*pow(qpScale,n/2);
    if(fault==7) CHECK(creal(pf)==DBL_MAX && cimag(pf)==DBL_MAX,"finite components whose sum overflows");
    else CHECK(cabs(pf-qpExpected)<=1e-10*fmax(DBL_MIN,cabs(qpExpected)),"Pfaffian sign/phase/value");
    double residual=0,skew=0;
    for(int i=0;i<n;i++) for(int j=0;j<n;j++) {
      double complex left=0,right=0;
      for(int k=0;k<n;k++) {
        left+=qpScale*a[i*n+k]*(cx?InvM[qp*nsq+k*n+j]:InvM_real[qp*nsq+k*n+j]);
        right+=(cx?InvM[qp*nsq+i*n+k]:InvM_real[qp*nsq+i*n+k])*qpScale*a[k*n+j];
      }
      CHECK(isfinite(creal(left)) && isfinite(cimag(left)) &&
            isfinite(creal(right)) && isfinite(cimag(right)),"finite matrix products");
      residual=fmax(residual,fmax(cabs(left-(i==j)),cabs(right-(i==j))));
      double complex v=cx?InvM[qp*nsq+i*n+j]:InvM_real[qp*nsq+i*n+j];
      double complex t=cx?InvM[qp*nsq+j*n+i]:InvM_real[qp*nsq+j*n+i];
      CHECK(isfinite(creal(v)) && isfinite(cimag(v)),"finite inverse");
      if(n<=8) {
        double error=cabs(v*scale*qpScale-reference[i*n+j]);
        max_cofactor_error=fmax(max_cofactor_error,error);
        CHECK(error<=64*DBL_EPSILON,"scaled inverse matches independent Pfaffian cofactors");
      }
      skew=fmax(skew,cabs(v+t));
    }
    max_residual=fmax(max_residual,residual);
    max_scaled_skew=fmax(max_scaled_skew,skew*scale);
    CHECK(residual<1e-10,"left/right inverse with mVMC row-major sign");
    /* Coupled rows evaluate opposite entries in different orders.
     * Their roundoff scales as 1/scale. Keep the absolute check for
     * independent pairs, which need only a single reciprocal. */
    CHECK(skew<(kind==1?64*DBL_EPSILON/scale:1e-10),"skew inverse");
    if(snapshot) {
      printf("n%d cx%d fsz%d qp%d pf=%a,%a",n,cx,fsz,qp,creal(pf),cimag(pf));
      for(int i=0;i<nsq;i++) {
        double complex v=cx?InvM[qp*nsq+i]:InvM_real[qp*nsq+i];
        printf(" %a,%a",creal(v),cimag(v));
      }
      puts("");
    }
  }
}
static void run_case_phase(int n,int kind,int cx,int fsz,double scale,int expect_ok,double complex phase) {
  const int start=2+2*rank_id, end=start+2, nsq=n*n;
  int *idx=allocate(n,sizeof(*idx)), *spn=allocate(n,sizeof(*spn));
  double complex *a=allocate(nsq,sizeof(*a));
  Nsize=n;Ne=n/2;Nsite=n+1;Nsite2=2*Nsite;NQPFull=2+2*rank_count;
  LapackLWork=n*n+64*n;
  const int stride=Nsite2*Nsite2;
  SlaterElm=allocate((size_t)NQPFull*stride,sizeof(*SlaterElm));
  SlaterElm_real=allocate((size_t)NQPFull*stride,sizeof(*SlaterElm_real));
  InvM=allocate(3*nsq,sizeof(*InvM));InvM_real=allocate(3*nsq,sizeof(*InvM_real));
  PfM=allocate(3,sizeof(*PfM));PfM_real=allocate(3,sizeof(*PfM_real));
  for(int i=0;i<n;i++) {idx[i]=(i+1)%Nsite;spn[i]=fsz?i%2:i/Ne;}
  double complex expected=make_matrix(a,n,kind==7 || kind==8 ? 0 : kind,cx,scale,phase);
  if(n<=8 && fabs(scale)<1e10) {
    double complex oracle=direct_pf(a,n);
    CHECK(cabs(oracle-expected)<=1e-12*fmax(1,cabs(expected)),"independent Pfaffian oracle");
  }
  for(int qp=0;qp<NQPFull;qp++) for(int i=0;i<n;i++) for(int j=0;j<n;j++) {
    int off=qp*stride+(idx[i]+spn[i]*Nsite)*Nsite2+idx[j]+spn[j]*Nsite;
    double complex value=(1+0.125*qp)*a[i*n+j];
    if(((kind==7 && qp==start) || (kind==8 && qp==start+1)) &&
       ((i==0 && j==1) || (i==1 && j==0))) value=0;
    SlaterElm[off]=value;SlaterElm_real[off]=creal(value);
  }
  for(int i=0;i<3;i++) PfM[i]=PfM_real[i]=1234567;
  for(int i=0;i<3*nsq;i++) InvM[i]=InvM_real[i]=7654321;
  if(kind==PAIR_BLOCK) {
    CHECK(unsetenv("MVMC_PAIR_DETERMINANT")==0,"clear pair option");
    inversions=pair_lus=0;
    CHECK(RebuildCanonicalRange(idx,start,end,1)==0,"default canonical rebuild");
    CHECK(inversions==2 && pair_lus==0,"full skew by default");
    CHECK(setenv("MVMC_PAIR_DETERMINANT","1",1)==0,"enable pair option");
    NSRCG=1;
    inversions=pair_lus=0;
    CHECK(RebuildCanonicalRange(idx,start,end,1)==0,"stored-column SR rebuild");
    CHECK(inversions==2 && pair_lus==0,"stored SR retains the full skew path");
    NVMCCalMode=1;
    inversions=pair_lus=0;
    CHECK(RebuildCanonicalRange(idx,start,end,1)==0,"fixed-state pair rebuild");
    CHECK(pair_lus==2,"fixed-state measurements remain eligible");
    NVMCCalMode=NSRCG=0;
  }
  inversions=pair_lus=last_info=0;
  int status=kind==PAIR_BLOCK ? RebuildCanonicalRange(idx,start,end,1)
                              : rebuild(cx,fsz,idx,spn,start,end);
  if(n==6 && !small && !fault && (kind==0 || kind==3 || kind==4 || kind==5))
    CHECK(last_info==(kind==5?5:4),"U-order hidden singular INFO vector");
  ++cases;
  if (expect_ok && status != 0)
    fprintf(stderr, "unexpected rebuild status=%d rank=%d n=%d kind=%d "
            "complex=%d fsz=%d scale=%g phase=(%g,%g) info=%d\n",
            status, rank_id, n, kind, cx, fsz, scale, creal(phase), cimag(phase), last_info);
  if(expect_ok) {
    CHECK(status==0,"nonsingular wrapper succeeds");
    if(kind==PAIR_BLOCK)
      CHECK(inversions==0 && pair_lus==2,"both projections use half-size LU");
    else if (small)
      CHECK(inversions==0,"both small matrices use the pivot transform");
    else CHECK(inversions==2,"both rank-local QPs inverted");
    double complex reference[64]={0};
    if(n<=8) reference_inverse(a,n,scale,reference);
    if(status==0) check_projections(a,n,kind,cx,fsz,start,scale,expected,reference);
#ifdef MVMC_CUDA
    if(kind==PAIR_BLOCK && mvmcOptionEnabled("MVMC_CUDA_BATCH")) {
      const int ok=cuda_pair_rebuild(idx,start,end-start);
      CHECK(ok,"CUDA pair LU and pivot exchange");
      if(ok) {
        check_projections(a,n,kind,cx,fsz,start,scale,expected,reference);
        if(rank_id==0) fprintf(stderr,"CUDA pair LU: Ne=%d projections=%d\n",Ne,end-start);
      }
    }
#endif
    if(kind==1 && !small && !fault) CHECK(last_info==0,"normal-path fixture has INFO=0");
  } else {
    CHECK(fault==1?status==-4:status>0,"failure status is preserved or positive");
    if(kind==8) {
      double complex first=cx?PfM[0]:PfM_real[0];
      double complex firstExpected=expected*pow(1+0.125*start,n/2);
      CHECK(cabs(first-firstExpected)<=1e-10*fmax(DBL_MIN,cabs(firstExpected)),"regular QP before singular QP");
      CHECK(PfM[1]==1234567 && PfM_real[1]==1234567,"failed QP does not publish Pfaffian");
      CHECK(inversions==1,"only the regular QP is inverted");
    } else CHECK(PfM[0]==1234567 && PfM_real[0]==1234567,"failure does not publish Pfaffian");
    if(kind==7 && NThread>1) {
      /* Static scheduling gives the regular second QP its own worker. */
      CHECK(inversions==1, "only the regular second component is inverted");
    } else if(kind!=8 && fault!=5 && scale!=1e-310)
      CHECK(inversions==0,"invalid factors/Pf do not reach inverse");
  }
  if(kind==PAIR_BLOCK) {
    pair_fallback_checks(idx,start,end,stride);
    CHECK(unsetenv("MVMC_PAIR_DETERMINANT")==0,"restore pair option");
  }
  CHECK(PfM[2]==1234567 && PfM_real[2]==1234567,"QP output boundary");
  for(int i=2*nsq;i<3*nsq;i++) CHECK(InvM[i]==7654321 && InvM_real[i]==7654321,"inverse output boundary");
  CHECK(rebuild(cx,fsz,idx,spn,start,start)==0,"empty QP slice succeeds");
  free(a);free(idx);free(spn);free(SlaterElm);free(SlaterElm_real);free(InvM);free(InvM_real);free(PfM);free(PfM_real);
}
static void run_case(int n,int kind,int cx,int fsz,double scale,int expect_ok) {
  run_case_phase(n,kind,cx,fsz,scale,expect_ok,cx?1+0.25*I:1);
}
static void check_value_only(void) {
  CHECK(orderedChargeExp(-746.0)==0.0 && isinf(orderedChargeExp(710.0)),
        "outside the binary64 exponent range");
  for (int k = -1021; k <= 1023; ++k) {
    const double edge = (k + 0.5)*log(2.0);
    const double points[] = {nextafter(edge,-INFINITY), edge, nextafter(edge,INFINITY),
                             k*log(2.0), k*0.413};
    for (size_t j = 0; j < sizeof(points)/sizeof(points[0]); ++j) {
      const double x = points[j];
      const long double ref = expl((long double)x);
      CHECK(fabsl(orderedChargeExp(x)-ref) <= 2*DBL_EPSILON*ref, "ordered charge exponential");
    }
  }
  /* One hop is accepted below its squared weight and rejected at a tie. */
  const double ratios[] = {-1.0, 0x1p-20, 0.93, -1e-9, 2.5e8}, exponents[] = {-30.25, -0.7, 0.0, 1.3, 21.0};
  for (int k = 0; k < 25; ++k) {
    const double ratio = ratios[k%5], x = exponents[k/5];
    const long double weight = expl(2*(x + logl(fabsl((long double)ratio))));
    for (int side = -1; side <= 1; side += 2) {
      const double draw = (double)(weight * (1 + side*1e-12L));
      if (draw < 1) CHECK(hopAccepted(ratio, x, draw) == (side < 0), "decision next to a tie");
    }
    CHECK(hopAccepted(ratio, x, 0.0) && (weight < 1 || hopAccepted(ratio, x, 1 - DBL_EPSILON/2)),
          "smallest and largest draw");
  }
  CHECK(!hopAccepted(-0.5, 0.0, 0.25) && hopAccepted(-0.5, 0.0, nextafter(0.25, 0.0)), "tie");
  CHECK(!hopAccepted(0.0, 1.0, 0.0) && hopAccepted(1e-300, -700.0, 0.0) &&
        !hopAccepted(1e-300, -700.0, 0x1p-53), "node and underflow");
  /* The signed Pfaffian of [0 F; -F^T 0] for two pairs is -det(F).
   * Distinguish an intrinsically small column from unresolved rank. */
  const int occupied[4] = {0, 1, 2, 3};
  const HopTarget none = {-1, 0};
  double f[4] = {1, 0, 0, 0x1p-45}, base[4] = {0}, vectors[4*ChainDelay], scratch[6], pf = 0;
  ChainTableau t = {base, vectors, vectors + 2*ChainDelay, 2, 0, ChainDelay};
  int order[2];
  const ChainModel m = {.n = 4, .sites = 2, .pairing = f};
  CHECK(chainDirectValue(&m, occupied, none, &t, scratch, order, &pf) && pf == -f[3],
        "small but resolved column");
  f[1] = f[2] = 1;
  f[3] = 1 + DBL_EPSILON;
  pf = 42;
  CHECK(!chainDirectValue(&m, occupied, none, &t, scratch, order, &pf) && pf == 42,
        "unresolved nonzero pivot must request host recovery");
  f[3] = 1 + 0x1p-30;
  CHECK(chainDirectValue(&m, occupied, none, &t, scratch, order, &pf) && pf == -0x1p-30,
        "small resolved determinant");
}

int main(int argc,char **argv) {
#ifdef _mpi_use
  MPI_Init(&argc,&argv);MPI_Comm_rank(MPI_COMM_WORLD,&rank_id);MPI_Comm_size(MPI_COMM_WORLD,&rank_count);
#endif
  CHECK(unsetenv("MVMC_SMALL_SKEW")==0,"start with the full factorization");
  snapshot=argc>1 && strcmp(argv[1],"--normal-snapshot")==0;
  NThread=argc>1 && !strcmp(argv[1],"--parallel") ? 2 : 1;
  omp_set_dynamic(0);
  omp_set_num_threads(NThread);
#pragma omp parallel
  {
#pragma omp single
    CHECK(omp_get_num_threads()==NThread, "requested OpenMP team size");
  }
  initializeWorkSpaceAll();
  if (!snapshot) check_value_only();
  const int sizes[]={2,4,6,8,130};
  for(int cx=0;cx<2;cx++) for(int fsz=0;fsz<2;fsz++) {
    for(size_t s=0;s<sizeof(sizes)/sizeof(sizes[0]);s++) {
      for(int kind=0;kind<9;kind++) if(!snapshot || kind==1)
        run_case(sizes[s],kind,cx,fsz,1,kind<3);
    }
    if(!snapshot) {
      run_case(4,0,cx,fsz,1e-12,1);
      /* The two-row case must also recover the tiny signed Pfaffian. */
      run_case(2,0,cx,fsz,1e-180,1);
      run_case(4,1,cx,fsz,1e-180,1);
      run_case(4,0,cx,fsz,1e-180,1); /* finite inverse; Pf underflow is not a new cutoff */
      run_case(4,0,cx,fsz,1e200,0); /* finite factors, nonfinite Pf */
      /* A nonzero pivot can have a nonfinite reciprocal with either
       * INFO=0 (two rows) or a zero separator (four rows). */
      run_case(2,0,cx,fsz,1e-310,0);
      run_case(4,0,cx,fsz,1e-310,0);
      for(fault=1;fault<=8;fault++) if(cx || (fault!=7 && fault!=8))
        run_case(4,0,cx,fsz,1,fault==7);
      fault=5; /* Inject a nonfinite inverse after a successful factorization. */
      run_case(4,1,cx,fsz,1,0);
      CHECK(last_info==0,"injected nonfinite inverse follows INFO=0");
      fault=0;
    }
  }
  if(!snapshot) {
    CHECK(setenv("MVMC_SMALL_SKEW","1",1)==0,"enable small skew pivots");
    small=1;
    for(int n=2;n<=8;n+=2)
      for(int kind=0;kind<3;kind++) run_case(n,kind,0,0,1,1);
    for(int n=4;n<=8;n+=2) run_case(n,DENSE_SMALL,0,0,1,1);
    small=0;
    NSRCG=1;
    run_case(8,1,0,0,1,1);
    NSRCG=0;
    run_case(8,3,0,0,1,0);
    run_case(4,0,0,0,1e-180,1); /* The product underflows before the inverse. */
    /* A finite, poorly conditioned block must reach the original solver
     * with its authoritative triangle and output slot intact. */
    double a[16] = {[4] = 0x1p-30, [14] = 1.0}, original[16], pf = 7.0;
    memcpy(original, a, sizeof(a));
    CHECK(!pivotSmallSkew(4, a, &pf) && pf == 7.0 && !memcmp(a, original, sizeof(a)),
          "ill-conditioned pivot fallback preserves the input and Pfaffian");
    CHECK(unsetenv("MVMC_SMALL_SKEW")==0,"clear small skew pivots");
    for(int n=4;n<=8;n+=2) run_case(n,PAIR_BLOCK,0,0,1,1);
    const double complex phases[]={1,I};
    const int kinds[]={0,3,4,5};
    /* A nonzero complex pivot may have either component zero. True zero pairs
     * must still be rejected at the beginning, middle, and end. */
    for(int fsz=0;fsz<2;fsz++) for(int phase=0;phase<2;phase++)
      for(size_t s=0;s<sizeof(sizes)/sizeof(sizes[0]);s++)
        for(size_t k=0;k<sizeof(kinds)/sizeof(kinds[0]);k++)
          run_case_phase(sizes[s],kinds[k],1,fsz,1,kinds[k]==0,phases[phase]);
  }
  FreeWorkSpaceAll();
  int total=failures;
#ifdef _mpi_use
  MPI_Allreduce(&failures,&total,1,MPI_INT,MPI_SUM,MPI_COMM_WORLD);
#endif
  if(rank_id==0) fprintf(stderr,"full skew recovery: cases/rank=%d ranks=%d failures=%d\n",cases,rank_count,total);
  if(rank_count==1 && !snapshot)
    fprintf(stderr,"maximum inverse residual=%g scaled skew=%g scaled cofactor error=%g\n",
            max_residual,max_scaled_skew,max_cofactor_error);
#ifdef _mpi_use
  MPI_Finalize();
#endif
  return total?1:0;
}
