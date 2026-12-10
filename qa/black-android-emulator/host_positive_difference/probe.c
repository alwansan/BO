#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/64 required");
struct fixture {double x,y;float xf,yf;};
static const struct fixture fixtures[CASES]={
 {3,-1,3,-1},{-4,-2,-4,-2},{2,2,2,2},{0.0,-0.0,0.0f,-0.0f},
 {0x1p500,0x1.8p500,0x1p60f,0x1.8p60f},
 {0x1.8p-1021,0x1p-1021,0x1.8p-125f,0x1p-125f}
};
static const uint64_t expected64[CASES][PHASES]={
 {UINT64_C(0x4010000000000000),UINT64_C(0x0000000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x4000000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x0000000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x0000000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x5f20000000000000)},
 {UINT64_C(0x0010000000000000),UINT64_C(0x0000000000000000)}
};
static const uint32_t expected32[CASES][PHASES]={
 {UINT32_C(0x40800000),UINT32_C(0x00000000)},
 {UINT32_C(0x00000000),UINT32_C(0x40000000)},
 {UINT32_C(0x00000000),UINT32_C(0x00000000)},
 {UINT32_C(0x00000000),UINT32_C(0x00000000)},
 {UINT32_C(0x00000000),UINT32_C(0x5d000000)},
 {UINT32_C(0x00800000),UINT32_C(0x00000000)}
};
static double (*volatile lab_fdim64)(double,double)=fdim;
static float (*volatile lab_fdim32)(float,float)=fdimf;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t bits[PHASES][CASES][2];int calls[2],exact,positive,zero,nonnegative,scaled,equal,reversed,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_positive_difference_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static double from_db(uint64_t u){double v;memcpy(&v,&u,sizeof v);return v;}
static float from_fb(uint32_t u){float v;memcpy(&v,&u,sizeof v);return v;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static double model(double x,double y){return x>y?x-y:0.0;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];if(g){double x=cs[i].x;cs[i].x=cs[i].y;cs[i].y=x;float xf=cs[i].xf;cs[i].xf=cs[i].yf;cs[i].yf=xf;}}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
    double x=m==0?q->x:q->xf,y=m==0?q->y:q->yf,z;uint64_t got,expected;
    if(m==0){z=lab_fdim64(q->x,q->y);got=db(z);expected=expected64[f][g];ck(got==db(model(x,y)),"double reference");}
    else{float zf=lab_fdim32(q->xf,q->yf);z=zf;got=fb(zf);expected=expected32[f][g];ck(got==fb((float)model(x,y)),"float reference");}
    p->bits[g][i][m]=got;++p->calls[m];ck(got==expected,"exact bits");++p->exact;
    ck(isfinite(z)&&!signbit(z),"nonnegative");++p->nonnegative;
    if(x>y){ck(z>0&&isnormal(z),"positive normal difference");++p->positive;}else{ck(got==0,"positive zero");++p->zero;}
    if(f>=4)++p->scaled;
    if(x==y)++p->equal;
    if(g){int previous=(i+1)%CASES;uint64_t old=p->bits[0][previous][m];double before=m==0?from_db(old):from_fb((uint32_t)old);
     ck(p->f[0][previous]==f&&(got==0||old==0)&&before+z==(x>y?x-y:y-x),"reversed difference");++p->reversed;}
    ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
    ++p->peers;
   }
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"identity");++p->identities;}
 }
}
static void *worker(void *arg){role_run(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 printf("\"%s%sRows\":[",observed?"observed":"expected",kind?"Bit":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");for(int i=0;i<CASES;++i){
  if(i)putchar(',');
  int f=choose(r,g,i);
  if(!kind){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  uint64_t d=observed?roles[r].bits[g][i][0]:expected64[f][g];
  uint64_t s=observed?roles[r].bits[g][i][1]:expected32[f][g];
  printf("[\"%016" PRIx64 "\",\"%08" PRIx64 "\"]",d,s);
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *q=&fixtures[f];
  ck(db(model(q->x,q->y))==expected64[f][0]&&db(model(q->y,q->x))==expected64[f][1],"double reference");++n;
  ck(fb((float)model(q->xf,q->yf))==expected32[f][0]&&fb((float)model(q->yf,q->xf))==expected32[f][1],"float reference");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostPositiveDifferenceExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedFdim\":36,\"expectedFdimf\":36,\"expectedExact\":72,\"expectedPositive\":24,\"expectedZero\":48,\"expectedNonnegative\":72,\"expectedScaled\":24,\"expectedEqual\":24,\"expectedReversed\":36,\"expectedInputs\":72,\"expectedPeers\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host scope");representation();
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"CI provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier init");pthread_t ids[ROLES-1];
 for(int i=0;i<ROLES;++i)roles[i].index=i;
 for(int i=1;i<ROLES;++i)ck(pthread_create(&ids[i-1],NULL,worker,&roles[i])==0,"create");
 role_run(&roles[0],ids);
 for(int i=0;i<ROLES-1;++i)ck(pthread_join(ids[i],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int calls[2]={0},ex=0,po=0,ze=0,no=0,sc=0,eq=0,re=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)calls[m]+=p->calls[m];ex+=p->exact;po+=p->positive;ze+=p->zero;no+=p->nonnegative;sc+=p->scaled;eq+=p->equal;re+=p->reversed;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0]==36&&calls[1]==36&&ex==72&&po==24&&ze==48&&no==72&&sc==24&&eq==24&&re==36&&in==72&&pe==72&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_positive_difference\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"fdim\":%d,\"fdimf\":%d,\"exact\":%d,\"positive\":%d,\"zero\":%d,\"nonnegative\":%d,\"scaled\":%d,\"equal\":%d,\"reversed\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0],calls[1],ex,po,ze,no,sc,eq,re,in,pe,wa,se,id);
 puts("\"hostPositiveDifferenceVerified\":true,\"binaryRepresentationVerified\":true,\"exactDifferenceVerified\":true,\"positiveZeroVerified\":true,\"operandReversalVerified\":true,\"scaledNormalResultsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidPositiveDifferenceExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_positive_difference_oracle_pass\"}");
 return 0;
}
