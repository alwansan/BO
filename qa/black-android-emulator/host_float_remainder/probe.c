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
struct fixture {int x2,y2;double trunc,nearest;};
static const struct fixture fixtures[CASES]={
 {10,4,1,1},{14,4,1,-1},{-14,4,-1,1},{14,-4,1,-1},{-8,4,-0.0,-0.0},{11,4,1.5,-0.5}
};
static double (*volatile truncd)(double,double)=fmod;
static float (*volatile truncf)(float,float)=fmodf;
static double (*volatile neard)(double,double)=remainder;
static float (*volatile nearf)(float,float)=remainderf;
struct context {double x,y;float fx,fy;};
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t result[PHASES][CASES][2][2];int calls[2][2],exact,bounds,signs,ties,differences,zero,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_float_remainder_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static double reference(const struct fixture *v,int near){
 int x=abs(v->x2),y=abs(v->y2),q=x/y,r=x-q*y;
 if(near&&(2*r>y||(2*r==y&&q%2!=0)))r-=y;
 double z=r*0.5;
 return v->x2<0?-z:z;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);const struct fixture *v=&fixtures[f];p->f[g][i]=f;cs[i].x=v->x2*0.5;cs[i].y=v->y2*0.5;cs[i].fx=v->x2*0.5f;cs[i].fy=v->y2*0.5f;}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *v=&fixtures[f];const struct context *q=&cs[i];
   for(int m=0;m<2;++m)for(int op=0;op<2;++op){
    struct context saved[CASES];memcpy(saved,cs,sizeof saved);uint64_t got;double z,expected=op?v->nearest:v->trunc;
    if(m==0){z=op?neard(q->x,q->y):truncd(q->x,q->y);got=db(z);ck(got==db(expected),"double exact");}
    else{float zf=op?nearf(q->fx,q->fy):truncf(q->fx,q->fy);got=fb(zf);z=zf;ck(got==fb((float)expected),"float exact");}
    ++p->calls[m][op];p->result[g][i][m][op]=got;++p->exact;
    ck(isfinite(z)&&(op?fabs(z)<=fabs(q->y)*0.5:fabs(z)<fabs(q->y)),"bounds");++p->bounds;
    if(!op||z==0.0){ck((signbit(z)!=0)==(signbit(q->x)!=0),"sign");++p->signs;}
    if(op&&f<4)++p->ties;
    if(f==4){ck(z==0.0&&signbit(z),"negative zero");++p->zero;}
    if(op){int diff=f==1||f==2||f==3||f==5;ck((got!=p->result[g][i][m][0])==diff,"distinction");if(diff)++p->differences;}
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
  for(int m=0;m<2;++m){if(m)putchar(',');putchar('[');for(int o=0;o<2;++o){double expected=o?fixtures[f].nearest:fixtures[f].trunc;uint64_t v=observed?roles[r].result[g][i][m][o]:m==0?db(expected):fb((float)expected);printf("%s\"%0*" PRIx64 "\"",o?",":"",m==0?16:8,v);}putchar(']');}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *v=&fixtures[f];
  for(int op=0;op<2;++op){double z=reference(v,op),expected=op?v->nearest:v->trunc;ck(db(z)==db(expected)&&fb((float)z)==fb((float)expected),"integer remainder reference");++n;}
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatRemainderExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedFmod\":36,\"expectedFmodf\":36,\"expectedRemainder\":36,\"expectedRemainderf\":36,\"expectedExact\":144,\"expectedBounds\":144,\"expectedSigns\":84,\"expectedTies\":48,\"expectedDifferences\":48,\"expectedNegativeZero\":24,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][2]={{0}},ex=0,bo=0,si=0,ti=0,di=0,ze=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<2;++op)calls[m][op]+=p->calls[m][op];ex+=p->exact;bo+=p->bounds;si+=p->signs;ti+=p->ties;di+=p->differences;ze+=p->zero;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0][0]==36&&calls[0][1]==36&&calls[1][0]==36&&calls[1][1]==36&&ex==144&&bo==144&&si==84&&ti==48&&di==48&&ze==24&&in==144&&pe==144&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_remainder\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"fmod\":%d,\"fmodf\":%d,\"remainder\":%d,\"remainderf\":%d,\"exact\":%d,\"bounds\":%d,\"signs\":%d,\"ties\":%d,\"differences\":%d,\"negativeZero\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0][0],calls[1][0],calls[0][1],calls[1][1],ex,bo,si,ti,di,ze,in,pe,wa,se,id);
 puts("\"hostFloatRemainderVerified\":true,\"binaryRepresentationVerified\":true,\"exactFiniteResultsVerified\":true,\"nearestEvenTiesVerified\":true,\"truncationDistinctionVerified\":true,\"signedZeroVerified\":true,\"resultBoundsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatRemainderExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"zeroDivisorTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_remainder_oracle_pass\"}");
 return 0;
}
