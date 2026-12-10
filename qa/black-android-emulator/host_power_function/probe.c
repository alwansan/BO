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

enum { ROLES=3, PHASES=2, CASES=8, ULP_LIMIT=2 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/64 required");
struct fixture {double base,exponent,result;};
static const struct fixture fixtures[CASES]={
 {1.5,3,3.375},{-2,3,-8},{-2,4,16},{4,-2,0.0625},
 {-0.0,3,-0.0},{16,0.5,4},{-3,0,1},{0.0,2,0.0}
};
static double (*volatile lab_pow64)(double,double)=pow;
static float (*volatile lab_pow32)(float,float)=powf;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t bits[PHASES][CASES][2],ulp[PHASES][CASES][2];int calls[2],bounded,normal,zero,negzero,negativebase,negativeout,reciprocal,fractional,zeroexp,repeat,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_power_function_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static uint64_t step_distance(uint64_t a,uint64_t b){return a>=b?a-b:b-a;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static double integer_reference(double base,int exponent){
 ck(exponent>=-4&&exponent<=4&&(exponent>=0||base!=0),"reference domain");
 double z=1;int n=exponent<0?-exponent:exponent;
 for(int i=0;i<n;++i)z*=base;
 return exponent<0?1.0/z:z;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
    double z;uint64_t got,want;
    if(m==0){z=lab_pow64(q->base,q->exponent);got=db(z);want=db(q->result);}
    else{float v=lab_pow32((float)q->base,(float)q->exponent);z=v;got=fb(v);want=fb((float)q->result);}
    ++p->calls[m];
    ck(isfinite(z)&&(signbit(z)!=0)==(signbit(q->result)!=0),"finite result sign");
    uint64_t distance=step_distance(got,want);
    if(q->result==0){ck(got==want,"exact signed zero");++p->zero;if(signbit(z))++p->negzero;}
    else{ck(isnormal(z)&&distance<=ULP_LIMIT,"normal result within two ULP");++p->normal;}
    ++p->bounded;p->bits[g][i][m]=got;p->ulp[g][i][m]=distance;
    if(signbit(q->base))++p->negativebase;
    if(signbit(z))++p->negativeout;
    if(q->exponent<0)++p->reciprocal;
    if(q->exponent==0.5)++p->fractional;
    if(q->exponent==0)++p->zeroexp;
    if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&p->bits[0][previous][m]==got&&p->ulp[0][previous][m]==distance,"reordered context");++p->repeat;}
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
 const char *name=kind==0?"Fixture":kind==1?"Bit":"Ulp";
 printf("\"%s%sRows\":[",observed?"observed":"expected",name);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");for(int i=0;i<CASES;++i){
  if(i)putchar(',');
  int f=choose(r,g,i);
  if(kind==0){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  putchar('[');
  for(int m=0;m<2;++m){
   if(m)putchar(',');
   if(kind==1){uint64_t v=observed?roles[r].bits[g][i][m]:m==0?db(fixtures[f].result):fb((float)fixtures[f].result);printf("\"%0*" PRIx64 "\"",m==0?16:8,v);}
   else printf("%" PRIu64,roles[r].ulp[g][i][m]);
  }putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){
  const struct fixture *q=&fixtures[f];double v;
  if(q->exponent==0.5){ck(q->base>0&&q->result>0&&q->result*q->result==q->base,"positive square root identity");v=q->result;}
  else{ck((double)(int)q->exponent==q->exponent,"integer exponent");v=integer_reference(q->base,(int)q->exponent);}
  ck(db(v)==db(q->result),"double reference");++n;
  ck((double)(float)q->base==q->base&&(double)(float)q->exponent==q->exponent&&fb((float)v)==fb((float)q->result),"float reference");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostPowerFunctionExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"ulpLimit\":2,\"expectedPow\":48,\"expectedPowf\":48,\"expectedBounded\":96,\"expectedNormal\":72,\"expectedZero\":24,\"expectedNegativeZero\":12,\"expectedNegativeBase\":48,\"expectedNegativeOut\":24,\"expectedReciprocal\":12,\"expectedFractional\":12,\"expectedZeroExp\":12,\"expectedRepeat\":48,\"expectedInputs\":96,\"expectedPeers\":96,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2]={0},bo=0,no=0,ze=0,nz=0,nb=0,nt=0,rec=0,fr=0,zx=0,re=0,in=0,pe=0,wa=0,se=0,id=0;uint64_t maxulp=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)calls[m]+=p->calls[m];bo+=p->bounded;no+=p->normal;ze+=p->zero;nz+=p->negzero;nb+=p->negativebase;nt+=p->negativeout;rec+=p->reciprocal;fr+=p->fractional;zx+=p->zeroexp;re+=p->repeat;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;
  for(int g=0;g<PHASES;++g)for(int k=0;k<CASES;++k)for(int m=0;m<2;++m)if(p->ulp[g][k][m]>maxulp)maxulp=p->ulp[g][k][m];}
 ck(calls[0]==48&&calls[1]==48&&bo==96&&no==72&&ze==24&&nz==12&&nb==48&&nt==24&&rec==12&&fr==12&&zx==12&&re==48&&in==96&&pe==96&&wa==12&&se==4&&id==2&&maxulp<=ULP_LIMIT,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_power_function\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"ulpLimit\":%d,\"maxUlp\":%" PRIu64 ",\"pow\":%d,\"powf\":%d,\"bounded\":%d,\"normal\":%d,\"zero\":%d,\"negativeZero\":%d,\"negativeBase\":%d,\"negativeOut\":%d,\"reciprocal\":%d,\"fractional\":%d,\"zeroExp\":%d,\"repeat\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",ULP_LIMIT,maxulp,calls[0],calls[1],bo,no,ze,nz,nb,nt,rec,fr,zx,re,in,pe,wa,se,id);
 puts("\"hostPowerFunctionVerified\":true,\"binaryRepresentationVerified\":true,\"boundedFinitePowersVerified\":true,\"negativeBaseIntegerParityVerified\":true,\"signedZeroVerified\":true,\"reciprocalAndSquareRootVerified\":true,\"zeroExponentVerified\":true,\"reorderedContextsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidPowerFunctionExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"negativeBaseNonintegerTested\":false,\"zeroBaseNonpositiveExponentTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_power_function_oracle_pass\"}");
 return 0;
}
