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
 {3,-1,3,-1},{-4,-2,-4,-2},{2,2,2,2},
 {0.0,0.0,0.0f,0.0f},{-0.0,-0.0,-0.0f,-0.0f},
 {0x1p-500,0x1p500,0x1p-60f,0x1p60f}
};
static const uint64_t expected64[CASES][2]={
 {UINT64_C(0xbff0000000000000),UINT64_C(0x4008000000000000)},
 {UINT64_C(0xc010000000000000),UINT64_C(0xc000000000000000)},
 {UINT64_C(0x4000000000000000),UINT64_C(0x4000000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x0000000000000000)},
 {UINT64_C(0x8000000000000000),UINT64_C(0x8000000000000000)},
 {UINT64_C(0x20b0000000000000),UINT64_C(0x5f30000000000000)}
};
static const uint32_t expected32[CASES][2]={
 {UINT32_C(0xbf800000),UINT32_C(0x40400000)},
 {UINT32_C(0xc0800000),UINT32_C(0xc0000000)},
 {UINT32_C(0x40000000),UINT32_C(0x40000000)},
 {UINT32_C(0x00000000),UINT32_C(0x00000000)},
 {UINT32_C(0x80000000),UINT32_C(0x80000000)},
 {UINT32_C(0x21800000),UINT32_C(0x5d800000)}
};
static double (*volatile lab_min64)(double,double)=fmin;
static float (*volatile lab_min32)(float,float)=fminf;
static double (*volatile lab_max64)(double,double)=fmax;
static float (*volatile lab_max32)(float,float)=fmaxf;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t got[PHASES][CASES][2][2];int calls[2][2],exact,selected,bounds,equal,unequal,zero,negzero,swapped,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_float_extrema_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static double ref(double x,double y,int op){return op?(x>=y?x:y):(x<=y?x:y);}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m)for(int op=0;op<2;++op){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
    uint64_t xb,yb,got,expect;double x,y,z;
    if(m==0){x=g?q->y:q->x;y=g?q->x:q->y;xb=db(x);yb=db(y);z=op?lab_max64(x,y):lab_min64(x,y);got=db(z);expect=expected64[f][op];ck(got==db(ref(x,y,op)),"double reference");}
    else{float xf=g?q->yf:q->xf,yf=g?q->xf:q->yf,zf=op?lab_max32(xf,yf):lab_min32(xf,yf);x=xf;y=yf;z=zf;xb=fb(xf);yb=fb(yf);got=fb(zf);expect=expected32[f][op];ck(got==fb((float)ref(x,y,op)),"float reference");}
    ++p->calls[m][op];p->got[g][i][m][op]=got;
    ck(got==expect,"exact");++p->exact;
    ck(got==xb||got==yb,"selected operand");++p->selected;
    ck(isfinite(z)&&(op?(z>=x&&z>=y):(z<=x&&z<=y)),"bound");++p->bounds;
    if(x==y)++p->equal;else ++p->unequal;
    if(z==0.0){++p->zero;if(signbit(z))++p->negzero;}
    if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&p->got[0][previous][m][op]==got,"reversed pair");++p->swapped;}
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
  putchar('[');
  for(int m=0;m<2;++m){if(m)putchar(',');putchar('[');for(int op=0;op<2;++op){uint64_t v=observed?roles[r].got[g][i][m][op]:m==0?expected64[f][op]:expected32[f][op];printf("%s\"%0*" PRIx64 "\"",op?",":"",m==0?16:8,v);}putchar(']');}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *v=&fixtures[f];
  for(int op=0;op<2;++op){ck(db(ref(v->x,v->y,op))==expected64[f][op]&&db(ref(v->y,v->x,op))==expected64[f][op]&&fb((float)ref(v->xf,v->yf,op))==expected32[f][op]&&fb((float)ref(v->yf,v->xf,op))==expected32[f][op],"ordered reference");++n;}
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatExtremaExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedFmin\":36,\"expectedFminf\":36,\"expectedFmax\":36,\"expectedFmaxf\":36,\"expectedExact\":144,\"expectedSelected\":144,\"expectedBounds\":144,\"expectedEqual\":72,\"expectedUnequal\":72,\"expectedZero\":48,\"expectedNegativeZero\":24,\"expectedSwapped\":72,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][2]={{0}},ex=0,sel=0,bo=0,eq=0,un=0,ze=0,nz=0,sw=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<2;++op)calls[m][op]+=p->calls[m][op];ex+=p->exact;sel+=p->selected;bo+=p->bounds;eq+=p->equal;un+=p->unequal;ze+=p->zero;nz+=p->negzero;sw+=p->swapped;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0][0]==36&&calls[0][1]==36&&calls[1][0]==36&&calls[1][1]==36&&ex==144&&sel==144&&bo==144&&eq==72&&un==72&&ze==48&&nz==24&&sw==72&&in==144&&pe==144&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_extrema\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"fmin\":%d,\"fminf\":%d,\"fmax\":%d,\"fmaxf\":%d,\"exact\":%d,\"selected\":%d,\"bounds\":%d,\"equal\":%d,\"unequal\":%d,\"zero\":%d,\"negativeZero\":%d,\"swapped\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0][0],calls[1][0],calls[0][1],calls[1][1],ex,sel,bo,eq,un,ze,nz,sw,in,pe,wa,se,id);
 puts("\"hostFloatExtremaVerified\":true,\"binaryRepresentationVerified\":true,\"exactOperandSelectionVerified\":true,\"numericBoundsVerified\":true,\"reversedPairsVerified\":true,\"sameSignZeroVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatExtremaExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"mixedSignZeroTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_extrema_oracle_pass\"}");
 return 0;
}
