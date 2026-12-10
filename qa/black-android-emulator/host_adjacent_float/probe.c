#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <inttypes.h>
#include <math.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, STEPS=2 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/binary64 host required");
struct fixture { double from,to; uint64_t d[STEPS]; uint32_t f[STEPS]; };
static const struct fixture fixtures[CASES]={
 {1.0,2.0,{UINT64_C(0x3ff0000000000001),UINT64_C(0x3ff0000000000002)},{UINT32_C(0x3f800001),UINT32_C(0x3f800002)}},
 {1.0,0.0,{UINT64_C(0x3fefffffffffffff),UINT64_C(0x3feffffffffffffe)},{UINT32_C(0x3f7fffff),UINT32_C(0x3f7ffffe)}},
 {-1.0,-2.0,{UINT64_C(0xbff0000000000001),UINT64_C(0xbff0000000000002)},{UINT32_C(0xbf800001),UINT32_C(0xbf800002)}},
 {-1.0,0.0,{UINT64_C(0xbfefffffffffffff),UINT64_C(0xbfeffffffffffffe)},{UINT32_C(0xbf7fffff),UINT32_C(0xbf7ffffe)}},
 {1.5,1.5,{UINT64_C(0x3ff8000000000000),UINT64_C(0x3ff8000000000000)},{UINT32_C(0x3fc00000),UINT32_C(0x3fc00000)}},
 {0.0,-0.0,{UINT64_C(0x8000000000000000),UINT64_C(0x8000000000000000)},{UINT32_C(0x80000000),UINT32_C(0x80000000)}}
};
static double (*volatile advance_double)(double,double)=nextafter;
static float (*volatile advance_float)(float,float)=nextafterf;
struct context { double dc,dt; float fc,ft; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES];
 uint64_t result[PHASES][CASES][MODES][STEPS];
 int doubles,floats,bits,directions,up,down,equal,negative_zero,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_adjacent_float_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static uint64_t dbits(double x){uint64_t u;memcpy(&u,&x,sizeof u);return u;}
static uint32_t fbits(float x){uint32_t u;memcpy(&u,&x,sizeof u);return u;}
static double dvalue(uint64_t u){double x;memcpy(&x,&u,sizeof x);return x;}
static float fvalue(uint32_t u){float x;memcpy(&x,&u,sizeof x);return x;}
static uint64_t dref(double x,double y){
 if(x==y)return dbits(y);
 uint64_t u=dbits(x);
 return (x>0)==(x<y)?u+UINT64_C(1):u-UINT64_C(1);
}
static uint32_t fref(float x,float y){
 if(x==y)return fbits(y);
 uint32_t u=fbits(x);
 return (x>0)==(x<y)?u+UINT32_C(1):u-UINT32_C(1);
}
static void direction(struct role *p,double before,double target,double after){
 if(before<target){ck(after>before&&after<=target,"toward_up");++p->up;}
 else if(before>target){ck(after<before&&after>=target,"toward_down");++p->down;}
 else{ck(after==target&&signbit(after)==signbit(target),"equal_target");++p->equal;}
 ++p->directions;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;const struct fixture *v=&fixtures[f];
   c[i].dc=v->from;c[i].dt=v->to;c[i].fc=(float)v->from;c[i].ft=(float)v->to;
  }
  rendezvous(p);
  for(int step=0;step<STEPS;++step)for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   for(int m=0;m<MODES;++m){
    struct context saved[CASES];memcpy(saved,c,sizeof saved);uint64_t got;
    if(m==0){
     double before=c[i].dc;double after=advance_double(before,c[i].dt);++p->doubles;
     got=dbits(after);ck(got==v->d[step]&&got==dref(before,c[i].dt),"exact_double_bits");direction(p,before,c[i].dt,after);c[i].dc=after;
     if(got==UINT64_C(0x8000000000000000))++p->negative_zero;
     ck(fbits(c[i].fc)==fbits(saved[i].fc),"other_float_preserved");
    }else{
     float before=c[i].fc;float after=advance_float(before,c[i].ft);++p->floats;
     got=fbits(after);ck(got==v->f[step]&&got==fref(before,c[i].ft),"exact_float_bits");direction(p,before,c[i].ft,after);c[i].fc=after;
     if(got==UINT32_C(0x80000000))++p->negative_zero;
     ck(dbits(c[i].dc)==dbits(saved[i].dc),"other_double_preserved");
    }
    ++p->bits;p->result[g][i][m][step]=got;
    ck(dbits(c[i].dt)==dbits(saved[i].dt)&&fbits(c[i].ft)==fbits(saved[i].ft),"targets_preserved");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_preserved");
    ++p->peers;
   }
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 printf("\"%s%sRows\":[",observed?"observed":"expected",kind?"Bit":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    if(!kind){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m){if(m)putchar(',');putchar('[');
     for(int step=0;step<STEPS;++step){
      uint64_t u=observed?roles[r].result[g][i][m][step]:m==0?fixtures[f].d[step]:fixtures[f].f[step];
      printf("%s\"%0*" PRIx64 "\"",step?",":"",m==0?16:8,u);
     }putchar(']');
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0;
 ck(dbits(1.0)==UINT64_C(0x3ff0000000000000)&&fbits(1.0f)==UINT32_C(0x3f800000)&&dbits(-0.0)==UINT64_C(0x8000000000000000)&&fbits(-0.0f)==UINT32_C(0x80000000),"representation");
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];double d=v->from;float q=(float)v->from;int dok=1,fok=1;
  for(int step=0;step<STEPS;++step){
   uint64_t du=dref(d,v->to);uint32_t fu=fref(q,(float)v->to);
   if(du!=v->d[step])dok=0;
   if(fu!=v->f[step])fok=0;
   d=dvalue(du);q=fvalue(fu);
  }
  REF(dok);REF(fok);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostAdjacentFloatExecuted\":false,",assertions);
 for(int k=0;k<2;++k)rows(0,k);
 puts("\"expectedDoubles\":72,\"expectedFloats\":72,\"expectedBitChecks\":144,\"expectedDirectionChecks\":144,\"expectedUp\":48,\"expectedDown\":48,\"expectedEqual\":48,\"expectedNegativeZero\":24,\"expectedInputChecks\":144,\"expectedPeerChecks\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host_scope");
 ck(dbits(1.0)==UINT64_C(0x3ff0000000000000)&&fbits(1.0f)==UINT32_C(0x3f800000)&&dbits(-0.0)==UINT64_C(0x8000000000000000)&&fbits(-0.0f)==UINT32_C(0x80000000),"representation");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r)ck(pthread_join(ids[r],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int doubles=0,floats=0,bits=0,directions=0,up=0,down=0,equal=0,negative_zero=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];doubles+=p->doubles;floats+=p->floats;bits+=p->bits;directions+=p->directions;up+=p->up;down+=p->down;equal+=p->equal;negative_zero+=p->negative_zero;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(doubles==72&&floats==72&&bits==144&&directions==144&&up==48&&down==48&&equal==48&&negative_zero==24&&inputs==144&&peers==144&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_adjacent_float\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha);
 for(int k=0;k<2;++k){rows(1,k);putchar('\n');}
 printf("\"doubles\":%d,\"floats\":%d,\"bitChecks\":%d,\"directionChecks\":%d,\"up\":%d,\"down\":%d,\"equal\":%d,\"negativeZero\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",doubles,floats,bits,directions,up,down,equal,negative_zero,inputs,peers,waits,serial,identities);
 puts("\"hostAdjacentFloatVerified\":true,\"binaryRepresentationVerified\":true,\"exactAdjacentBitsVerified\":true,\"twoStepContinuityVerified\":true,\"numericDirectionVerified\":true,\"equalTargetAndNegativeZeroVerified\":true,\"ownedTargetsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidAdjacentFloatExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_adjacent_float_oracle_pass\"}\n");
 return 0;
}
