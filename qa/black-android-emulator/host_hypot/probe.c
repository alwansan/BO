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
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/64 host required");
struct fixture { double x,y,expect; float fx,fy,fexpect; int a,b,h; };
static const struct fixture fixtures[CASES]={
 {3,4,5,3,4,5,3,4,5},
 {-5,12,13,-5,12,13,-5,12,13},
 {-0.0,-0.0,0.0,-0.0f,-0.0f,0.0f,0,0,0},
 {0,-7,7,0,-7,7,0,-7,7},
 {3*0x1p600,4*0x1p600,5*0x1p600,3*0x1p70f,4*0x1p70f,5*0x1p70f,3,4,5},
 {-3*0x1p-600,4*0x1p-600,5*0x1p-600,-3*0x1p-80f,4*0x1p-80f,5*0x1p-80f,-3,4,5}
};
static double (*volatile normd)(double,double)=hypot;
static float (*volatile normf)(float,float)=hypotf;
struct pair {double x,y;float fx,fy;};
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t got[PHASES][CASES][2][2];int d,fcount,exact,nonnegative,swap,input,peer,large,small,zero,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_hypot_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void sync_role(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct pair pairs[CASES];memset(pairs,0,sizeof pairs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;const struct fixture *v=&fixtures[f];pairs[i].x=v->x;pairs[i].y=v->y;pairs[i].fx=v->fx;pairs[i].fy=v->fy;}
  sync_role(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *v=&fixtures[f];
   for(int mode=0;mode<2;++mode){
    for(int order=0;order<2;++order){
     struct pair saved[CASES];memcpy(saved,pairs,sizeof saved);uint64_t got;
     if(mode==0){double z=order?normd(pairs[i].y,pairs[i].x):normd(pairs[i].x,pairs[i].y);++p->d;got=db(z);ck(got==db(v->expect),"double exact");ck(isfinite(z)&&!signbit(z),"double finite nonnegative");}
     else{float z=order?normf(pairs[i].fy,pairs[i].fx):normf(pairs[i].fx,pairs[i].fy);++p->fcount;got=fb(z);ck(got==fb(v->fexpect),"float exact");ck(isfinite(z)&&!signbit(z),"float finite nonnegative");}
     p->got[g][i][mode][order]=got;++p->exact;++p->nonnegative;
     if(order){ck(got==p->got[g][i][mode][0],"swap");++p->swap;}
     if(f==4)++p->large;
     if(f==5)++p->small;
     if(f==2)++p->zero;
     ck(memcmp(&pairs[i],&saved[i],sizeof pairs[i])==0,"input preserved");++p->input;
     for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&pairs[j],&saved[j],sizeof pairs[j])==0,"peer preserved");
     ++p->peer;
    }
   }
  }
  sync_role(p);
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
  for(int m=0;m<2;++m){if(m)putchar(',');putchar('[');for(int o=0;o<2;++o){uint64_t v=observed?roles[r].got[g][i][m][o]:m==0?db(fixtures[f].expect):fb(fixtures[f].fexpect);printf("%s\"%0*" PRIx64 "\"",o?",":"",m==0?16:8,v);}putchar(']');}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static int selftest(void){
 int n=0;representation();
 for(int f=0;f<CASES;++f){const struct fixture *v=&fixtures[f];ck(v->a*v->a+v->b*v->b==v->h*v->h,"integer triangle");
  double ds=f==4?0x1p600:f==5?0x1p-600:1;float fs=f==4?0x1p70f:f==5?0x1p-80f:1;
  ck(v->x/ds==v->a&&v->y/ds==v->b&&v->expect/ds==v->h&&!signbit(v->expect),"double reference");++n;
  ck(v->fx/fs==v->a&&v->fy/fs==v->b&&v->fexpect/fs==v->h&&!signbit(v->fexpect),"float reference");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostHypotExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedDoubles\":72,\"expectedFloats\":72,\"expectedExact\":144,\"expectedNonnegative\":144,\"expectedSwap\":72,\"expectedInput\":144,\"expectedPeer\":144,\"expectedLarge\":24,\"expectedSmall\":24,\"expectedPositiveZero\":24,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int d=0,f=0,ex=0,nn=0,sw=0,in=0,pe=0,lg=0,sm=0,ze=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];d+=p->d;f+=p->fcount;ex+=p->exact;nn+=p->nonnegative;sw+=p->swap;in+=p->input;pe+=p->peer;lg+=p->large;sm+=p->small;ze+=p->zero;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(d==72&&f==72&&ex==144&&nn==144&&sw==72&&in==144&&pe==144&&lg==24&&sm==24&&ze==24&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_hypot\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"doubles\":%d,\"floats\":%d,\"exact\":%d,\"nonnegative\":%d,\"swap\":%d,\"input\":%d,\"peer\":%d,\"large\":%d,\"small\":%d,\"positiveZero\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",d,f,ex,nn,sw,in,pe,lg,sm,ze,wa,se,id);
 puts("\"hostHypotVerified\":true,\"binaryRepresentationVerified\":true,\"exactFiniteNormVerified\":true,\"argumentSwapVerified\":true,\"scaledNormalResultVerified\":true,\"positiveZeroVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidHypotExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalInputTested\":false,\"overflowResultTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_hypot_oracle_pass\"}");
 return 0;
}
