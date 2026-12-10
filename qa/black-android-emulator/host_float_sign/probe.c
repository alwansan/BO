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
 {3,-1,3,-1},{-4,1,-4,1},{0.0,-0.0,0.0f,-0.0f},{-0.0,0.0,-0.0f,0.0f},
 {-0x1p500,-0.0,-0x1p60f,-0.0f},{0x1p-500,0.0,0x1p-60f,0.0f}
};
static const uint64_t expected64[CASES][2]={
 {UINT64_C(0xc008000000000000),UINT64_C(0x4008000000000000)},
 {UINT64_C(0x4010000000000000),UINT64_C(0x4010000000000000)},
 {UINT64_C(0x8000000000000000),0},{0,0},
 {UINT64_C(0xdf30000000000000),UINT64_C(0x5f30000000000000)},
 {UINT64_C(0x20b0000000000000),UINT64_C(0x20b0000000000000)}
};
static const uint32_t expected32[CASES][2]={
 {UINT32_C(0xc0400000),UINT32_C(0x40400000)},
 {UINT32_C(0x40800000),UINT32_C(0x40800000)},
 {UINT32_C(0x80000000),0},{0,0},
 {UINT32_C(0xdd800000),UINT32_C(0x5d800000)},
 {UINT32_C(0x21800000),UINT32_C(0x21800000)}
};
static double (*volatile lab_copy_sign64)(double,double)=copysign;
static float (*volatile lab_copy_sign32)(float,float)=copysignf;
static double (*volatile lab_abs64)(double)=fabs;
static float (*volatile lab_abs32)(float)=fabsf;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t got[PHASES][CASES][2][2];int calls[2][2],exact,magnitude,signs,zero,negzero,copyflip,absflip,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_float_sign_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static uint64_t mask(int m){return m==0?UINT64_C(0x8000000000000000):UINT64_C(0x80000000);}
static uint64_t reference(uint64_t x,uint64_t y,int m,int op){uint64_t s=mask(m);return (x&~s)|(op?0:y&s);}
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
    uint64_t x,y,got,expect,s=mask(m);
    if(m==0){x=db(q->x);y=db(q->y);double z=op?lab_abs64(q->x):lab_copy_sign64(q->x,q->y);got=db(z);expect=expected64[f][op];}
    else{x=fb(q->xf);y=fb(q->yf);float z=op?lab_abs32(q->xf):lab_copy_sign32(q->xf,q->yf);got=fb(z);expect=expected32[f][op];}
    ++p->calls[m][op];p->got[g][i][m][op]=got;
    ck(got==expect&&got==reference(x,y,m,op),"exact");++p->exact;
    ck((got&~s)==(x&~s),"magnitude");++p->magnitude;
    ck((got&s)==(op?0:y&s),"sign");++p->signs;
    if((got&~s)==0){++p->zero;if(got&s)++p->negzero;}
    if((got&s)!=(x&s)){if(op)++p->absflip;else ++p->copyflip;}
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
  for(int op=0;op<2;++op){ck(reference(db(v->x),db(v->y),0,op)==expected64[f][op]&&reference(fb(v->xf),fb(v->yf),1,op)==expected32[f][op],"bit-mask reference");++n;}
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatSignExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedCopysign\":36,\"expectedCopysignf\":36,\"expectedFabs\":36,\"expectedFabsf\":36,\"expectedExact\":144,\"expectedMagnitude\":144,\"expectedSigns\":144,\"expectedZero\":48,\"expectedNegativeZero\":12,\"expectedCopyFlip\":48,\"expectedAbsFlip\":36,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][2]={{0}},ex=0,ma=0,si=0,ze=0,nz=0,cf=0,af=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<2;++op)calls[m][op]+=p->calls[m][op];ex+=p->exact;ma+=p->magnitude;si+=p->signs;ze+=p->zero;nz+=p->negzero;cf+=p->copyflip;af+=p->absflip;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0][0]==36&&calls[0][1]==36&&calls[1][0]==36&&calls[1][1]==36&&ex==144&&ma==144&&si==144&&ze==48&&nz==12&&cf==48&&af==36&&in==144&&pe==144&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_sign\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"copysign\":%d,\"copysignf\":%d,\"fabs\":%d,\"fabsf\":%d,\"exact\":%d,\"magnitude\":%d,\"signs\":%d,\"zero\":%d,\"negativeZero\":%d,\"copyFlip\":%d,\"absFlip\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0][0],calls[1][0],calls[0][1],calls[1][1],ex,ma,si,ze,nz,cf,af,in,pe,wa,se,id);
 puts("\"hostFloatSignVerified\":true,\"binaryRepresentationVerified\":true,\"exactSignTransferVerified\":true,\"absoluteMagnitudeVerified\":true,\"signedZeroVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatSignExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_sign_oracle_pass\"}");
 return 0;
}
