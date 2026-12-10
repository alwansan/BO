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
#include <fenv.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/64 required");
struct fixture {double x,y,z,expect;float fx,fy,fz,fexpect;};
static const struct fixture fixtures[CASES]={
 {2,3,4,10,2,3,4,10},
 {-2,3,4,-2,-2,3,4,-2},
 {3,4,-12,0.0,3,4,-12,0.0f},
 {1+0x1p-27,1-0x1p-27,-1,-0x1p-54,1+0x1p-13f,1-0x1p-13f,-1,-0x1p-26f},
 {-1-0x1p-27,1-0x1p-27,1,0x1p-54,-1-0x1p-13f,1-0x1p-13f,1,0x1p-26f},
 {0,7,-3,-3,0,7,-3,-3}
};
static double (*volatile fused)(double,double,double)=fma;
static float (*volatile fusedf)(float,float,float)=fmaf;
struct context {double x,y,z;float fx,fy,fz;};
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t result[PHASES][CASES][2][2];int d,fc,exact,swap,cancel,zero,inputs,peers,waits,serial,identities,rounds;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_fused_multiply_add_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);const struct fixture *v=&fixtures[f];p->f[g][i]=f;cs[i].x=v->x;cs[i].y=v->y;cs[i].z=v->z;cs[i].fx=v->fx;cs[i].fy=v->fy;cs[i].fz=v->fz;}
  rendezvous(p);ck(fegetround()==FE_TONEAREST,"rounding admission");++p->rounds;
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *v=&fixtures[f];const struct context *q=&cs[i];
   for(int m=0;m<2;++m)for(int order=0;order<2;++order){
    struct context saved[CASES];memcpy(saved,cs,sizeof saved);uint64_t got;
    if(m==0){double z=order?fused(q->y,q->x,q->z):fused(q->x,q->y,q->z);++p->d;got=db(z);ck(isfinite(z)&&got==db(v->expect),"exact double");}
    else{float z=order?fusedf(q->fy,q->fx,q->fz):fusedf(q->fx,q->fy,q->fz);++p->fc;got=fb(z);ck(isfinite(z)&&got==fb(v->fexpect),"exact float");}
    p->result[g][i][m][order]=got;++p->exact;
    if(order){ck(got==p->result[g][i][m][0],"swap");++p->swap;}
    if(f==3||f==4)++p->cancel;
    if(f==2){ck(got==0,"positive zero");++p->zero;}
    ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
    ++p->peers;
   }
  }
  ck(fegetround()==FE_TONEAREST,"rounding retained");++p->rounds;
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker identity");++p->identities;}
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
  for(int m=0;m<2;++m){if(m)putchar(',');putchar('[');for(int o=0;o<2;++o){uint64_t v=observed?roles[r].result[g][i][m][o]:m==0?db(fixtures[f].expect):fb(fixtures[f].fexpect);printf("%s\"%0*" PRIx64 "\"",o?",":"",m==0?16:8,v);}putchar(']');}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *v=&fixtures[f];
  for(int m=0;m<2;++m){
   int64_t s=(f==3||f==4)?INT64_C(1)<<(m==0?27:13):1;
   int64_t a=(int64_t)((m==0?v->x:v->fx)*s),b=(int64_t)((m==0?v->y:v->fy)*s),c=(int64_t)(m==0?v->z:v->fz);
   ck((double)a/s==(m==0?v->x:v->fx)&&(double)b/s==(m==0?v->y:v->fy)&&(double)c==(m==0?v->z:v->fz),"integer inputs");
   int64_t exact=a*b+c*s*s;
   double z=(double)exact/(double)(s*s);
   ck(m==0?db(z)==db(v->expect):fb((float)z)==fb(v->fexpect),"integer fused reference");++n;
  }
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFusedMultiplyAddExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedDoubles\":72,\"expectedFloats\":72,\"expectedExact\":144,\"expectedSwap\":72,\"expectedCancellation\":48,\"expectedPositiveZero\":24,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedRounds\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int d=0,f=0,e=0,sw=0,ca=0,ze=0,in=0,pe=0,ro=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];d+=p->d;f+=p->fc;e+=p->exact;sw+=p->swap;ca+=p->cancel;ze+=p->zero;in+=p->inputs;pe+=p->peers;ro+=p->rounds;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(d==72&&f==72&&e==144&&sw==72&&ca==48&&ze==24&&in==144&&pe==144&&ro==12&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_fused_multiply_add\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"doubles\":%d,\"floats\":%d,\"exact\":%d,\"swap\":%d,\"cancellation\":%d,\"positiveZero\":%d,\"inputs\":%d,\"peers\":%d,\"rounds\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",d,f,e,sw,ca,ze,in,pe,ro,wa,se,id);
 puts("\"hostFusedMultiplyAddVerified\":true,\"binaryRepresentationVerified\":true,\"exactFiniteResultsVerified\":true,\"fusedCancellationVerified\":true,\"multiplicandSwapVerified\":true,\"positiveZeroVerified\":true,\"nearestRoundingRetained\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFusedMultiplyAddExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_fused_multiply_add_oracle_pass\"}");
 return 0;
}
