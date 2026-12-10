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
enum { ROLES=3, PHASES=2, CASES=8, OPS=3, ULP_LIMIT=2 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128&&LDBL_MANT_DIG>=64,"binary32/64 and extended reference required");
struct fixture {double d;float f;};
static const struct fixture fixtures[CASES]={
 {0.5,0.5f},{-0.5,-0.5f},{0x1p-60,0x1p-30f},{-0x1p-60,-0x1p-30f},{0.0,0.0f},{-0.0,-0.0f},{1.0,1.0f},{-1.0,-1.0f}
};
static const uint64_t expected64[CASES][OPS]={
 {UINT64_C(0x3fe0c152382d7366),UINT64_C(0x3ff0c152382d7366),UINT64_C(0x3fddac670561bb4f)},
 {UINT64_C(0xbfe0c152382d7366),UINT64_C(0x4000c152382d7366),UINT64_C(0xbfddac670561bb4f)},
 {UINT64_C(0x3c30000000000000),UINT64_C(0x3ff921fb54442d18),UINT64_C(0x3c30000000000000)},
 {UINT64_C(0xbc30000000000000),UINT64_C(0x3ff921fb54442d18),UINT64_C(0xbc30000000000000)},
 {UINT64_C(0x0000000000000000),UINT64_C(0x3ff921fb54442d18),UINT64_C(0x0000000000000000)},
 {UINT64_C(0x8000000000000000),UINT64_C(0x3ff921fb54442d18),UINT64_C(0x8000000000000000)},
 {UINT64_C(0x3ff921fb54442d18),UINT64_C(0x0000000000000000),UINT64_C(0x3fe921fb54442d18)},
 {UINT64_C(0xbff921fb54442d18),UINT64_C(0x400921fb54442d18),UINT64_C(0xbfe921fb54442d18)}
};
static const uint32_t expected32[CASES][OPS]={
 {UINT32_C(0x3f060a92),UINT32_C(0x3f860a92),UINT32_C(0x3eed6338)},
 {UINT32_C(0xbf060a92),UINT32_C(0x40060a92),UINT32_C(0xbeed6338)},
 {UINT32_C(0x30800000),UINT32_C(0x3fc90fdb),UINT32_C(0x30800000)},
 {UINT32_C(0xb0800000),UINT32_C(0x3fc90fdb),UINT32_C(0xb0800000)},
 {UINT32_C(0x00000000),UINT32_C(0x3fc90fdb),UINT32_C(0x00000000)},
 {UINT32_C(0x80000000),UINT32_C(0x3fc90fdb),UINT32_C(0x80000000)},
 {UINT32_C(0x3fc90fdb),UINT32_C(0x00000000),UINT32_C(0x3f490fdb)},
 {UINT32_C(0xbfc90fdb),UINT32_C(0x40490fdb),UINT32_C(0xbf490fdb)}
};
static double (*volatile lab_inv64[OPS])(double)={asin,acos,atan};
static float (*volatile lab_inv32[OPS])(float)={asinf,acosf,atanf};
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t bits[PHASES][CASES][2][OPS],ulp[PHASES][CASES][2][OPS];int calls[2][OPS],bounded,normal,zero,negzero,tiny,moderate,endpoint,negative,repeat,symmetry,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_inverse_trig_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static uint64_t steps(uint64_t a,uint64_t b){return a>=b?a-b:b-a;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static long double atan_series(long double x){
 long double t=x,s=x;for(int n=1;n<=200;++n){t=-t*x*x;s+=t/(2*n+1);}return s;
}
static long double pi_reference(void){return 16*atan_series(1.0L/5)-4*atan_series(1.0L/239);}
static long double series_reference(long double x,int op){
 const long double pi=pi_reference();
 if(x==0)return op==1?pi/2:x;
 if(x==1)return op==0?pi/2:op==1?0.0L:pi/4;
 if(x==-1)return op==0?-pi/2:op==1?pi:-pi/4;
 if(op==2)return atan_series(x);
 long double t=x,s=x;
 for(int n=1;n<=200;++n){long double k=2*n-1;t=t*x*x*k*k/((2*n)*(2*n+1));s+=t;}
 return op==0?s:pi/2-s;
}
static long double decode(uint64_t u,int m){
 if(m==0){double v;memcpy(&v,&u,sizeof v);return v;}
 uint32_t w=(uint32_t)u;float v;memcpy(&v,&w,sizeof v);return v;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m)for(int op=0;op<OPS;++op){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);double z,x=m==0?q->d:q->f;uint64_t got,want;
    if(m==0){z=lab_inv64[op](q->d);got=db(z);want=expected64[f][op];}
    else{float v=lab_inv32[op](q->f);z=v;got=fb(v);want=expected32[f][op];}
    ++p->calls[m][op];ck(isfinite(z)&&(signbit(z)!=0)==(op!=1&&signbit(x)!=0),"finite result sign");
    uint64_t d=steps(got,want);
    if((x==0&&op!=1)||(x==1&&op==1)){ck(got==want,"exact signed zero");++p->zero;if(signbit(z))++p->negzero;}
    else{ck(isnormal(z)&&d<=ULP_LIMIT,"bounded normal result");++p->normal;}
    if(op==0)ck(fabs(z)<=1.5707964,"asin selected domain range");
    if(op==1)ck(z>=0.0&&z<=3.1415928,"acos selected domain range");
    if(op==2)ck(fabs(z)<=0.7853982,"atan selected domain range");
    ++p->bounded;p->bits[g][i][m][op]=got;p->ulp[g][i][m][op]=d;
    if(f<2)++p->moderate;
    if(f>=6)++p->endpoint;
    if(f==2||f==3){ck(z!=0,"tiny result not cancelled");++p->tiny;}
    if(signbit(z))++p->negative;
    if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&p->bits[0][previous][m][op]==got&&p->ulp[0][previous][m][op]==d,"reordered context");++p->repeat;}
    ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
    ++p->peers;
   }
  }
  for(int i=0;i<CASES;++i){
   int f=p->f[g][i],j=(i+(f%2?CASES-1:1))%CASES;
   ck(p->f[g][j]==(f^1),"opposite fixture");
   for(int m=0;m<2;++m)for(int op=0;op<OPS;++op){
    uint64_t flip=m==0?UINT64_C(0x8000000000000000):UINT64_C(0x80000000);
    if(op==1){long double sum=decode(p->bits[g][i][m][op],m)+decode(p->bits[g][j][m][op],m);
     ck(fabsl(sum-pi_reference())<=8*(m==0?DBL_EPSILON:FLT_EPSILON),"acos complement");}
    else ck((p->bits[g][i][m][op]^flip)==p->bits[g][j][m][op],"odd symmetry");
    ++p->symmetry;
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
  if(!kind){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  putchar('[');
  for(int m=0;m<2;++m){if(m)putchar(',');putchar('[');
   for(int op=0;op<OPS;++op){if(op)putchar(',');if(kind==1){uint64_t v=observed?roles[r].bits[g][i][m][op]:m==0?expected64[f][op]:expected32[f][op];printf("\"%0*" PRIx64 "\"",m==0?16:8,v);}else printf("%" PRIu64,roles[r].ulp[g][i][m][op]);}
   putchar(']');}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f)for(int op=0;op<OPS;++op){
  ck(db((double)series_reference(fixtures[f].d,op))==expected64[f][op],"extended double series");++n;
  ck(fb((float)series_reference(fixtures[f].f,op))==expected32[f][op],"extended float series");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostInverseTrigExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"ulpLimit\":2,\"expectedAsin\":48,\"expectedAsinf\":48,\"expectedAcos\":48,\"expectedAcosf\":48,\"expectedAtan\":48,\"expectedAtanf\":48,\"expectedBounded\":288,\"expectedNormal\":228,\"expectedZero\":60,\"expectedNegativeZero\":24,\"expectedTiny\":72,\"expectedModerate\":72,\"expectedEndpoint\":72,\"expectedNegative\":96,\"expectedRepeat\":144,\"expectedSymmetry\":288,\"expectedInputs\":288,\"expectedPeers\":288,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][OPS]={{0}},bo=0,no=0,ze=0,nz=0,ti=0,mo=0,en=0,ne=0,re=0,sy=0,in=0,pe=0,wa=0,se=0,id=0;uint64_t maxulp=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<OPS;++op)calls[m][op]+=p->calls[m][op];bo+=p->bounded;no+=p->normal;ze+=p->zero;nz+=p->negzero;ti+=p->tiny;mo+=p->moderate;en+=p->endpoint;ne+=p->negative;re+=p->repeat;sy+=p->symmetry;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;
  for(int g=0;g<PHASES;++g)for(int k=0;k<CASES;++k)for(int m=0;m<2;++m)for(int op=0;op<OPS;++op)if(p->ulp[g][k][m][op]>maxulp)maxulp=p->ulp[g][k][m][op];}
 for(int m=0;m<2;++m)for(int op=0;op<OPS;++op)ck(calls[m][op]==48,"API call count");
 ck(bo==288&&no==228&&ze==60&&nz==24&&ti==72&&mo==72&&en==72&&ne==96&&re==144&&sy==288&&in==288&&pe==288&&wa==12&&se==4&&id==2&&maxulp<=ULP_LIMIT,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_inverse_trig\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"ulpLimit\":%d,\"maxUlp\":%" PRIu64 ",\"asin\":%d,\"asinf\":%d,\"acos\":%d,\"acosf\":%d,\"atan\":%d,\"atanf\":%d,\"bounded\":%d,\"normal\":%d,\"zero\":%d,\"negativeZero\":%d,\"tiny\":%d,\"moderate\":%d,\"endpoint\":%d,\"negative\":%d,\"repeat\":%d,\"symmetry\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",ULP_LIMIT,maxulp,calls[0][0],calls[1][0],calls[0][1],calls[1][1],calls[0][2],calls[1][2],bo,no,ze,nz,ti,mo,en,ne,re,sy,in,pe,wa,se,id);
 puts("\"hostInverseTrigVerified\":true,\"binaryRepresentationVerified\":true,\"boundedFiniteResultsVerified\":true,\"tinyNonzeroResultsVerified\":true,\"signedZeroVerified\":true,\"oddAndComplementVerified\":true,\"inverseTrigBoundsVerified\":true,\"reorderedContextsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidInverseTrigExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"outOfDomainTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_inverse_trig_oracle_pass\"}");
 return 0;
}
