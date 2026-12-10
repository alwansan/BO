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
struct fixture {int e,ef;double power;float powerf;};
static const struct fixture fixtures[CASES]={
 {-1022,-126,0x1p-1022,0x1p-126f},{-31,-31,0x1p-31,0x1p-31f},{-1,-1,0x1p-1,0x1p-1f},
 {0,0,1.0,1.0f},{7,7,0x1p7,0x1p7f},{1023,127,0x1p1023,0x1p127f}
};
static double (*volatile lab_exp2_64)(double)=exp2;
static float (*volatile lab_exp2_32)(float)=exp2f;
static double (*volatile lab_log2_64)(double)=log2;
static float (*volatile lab_log2_32)(float)=log2f;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t bits[PHASES][CASES][2][2];int calls[2][2],exact,normal,roundtrip,edges,positive,negative,zero,repeat,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_binary_log_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static uint64_t power_bits(int e,int m){
 ck(e>=(m==0?-1022:-126)&&e<=(m==0?1023:127),"normal exponent admission");
 return (uint64_t)(e+(m==0?1023:127))<<(m==0?52:23);
}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void preserved(struct role *p,const struct fixture cs[CASES],const struct fixture saved[CASES],int i){
 ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
 for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
 ++p->peers;
}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
    int e=m==0?q->e:q->ef;uint64_t x,y;double power;
    if(m==0){double z=lab_exp2_64((double)e);x=db(z);power=z;}
    else{float z=lab_exp2_32((float)e);x=fb(z);power=z;}
    ++p->calls[m][0];ck(x==power_bits(e,m)&&x==(m==0?db(q->power):fb(q->powerf)),"exact power");++p->exact;
    ck(isnormal(power)&&power>0,"positive normal power");++p->normal;
    preserved(p,cs,saved,i);
    memcpy(saved,cs,sizeof saved);
    if(m==0)y=db(lab_log2_64(power));
    else y=fb(lab_log2_32((float)power));
    ++p->calls[m][1];ck(y==(m==0?db((double)e):fb((float)e)),"exact roundtrip exponent");++p->exact;++p->roundtrip;
    p->bits[g][i][m][0]=x;p->bits[g][i][m][1]=y;
    if(f==0||f==5)++p->edges;
    if(e>0)++p->positive;else if(e<0)++p->negative;else{ck(y==0,"positive zero exponent");++p->zero;}
    if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&p->bits[0][previous][m][0]==x&&p->bits[0][previous][m][1]==y,"reordered context");++p->repeat;}
    preserved(p,cs,saved,i);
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
  for(int m=0;m<2;++m){if(m)putchar(',');int e=m==0?fixtures[f].e:fixtures[f].ef;uint64_t x=observed?roles[r].bits[g][i][m][0]:power_bits(e,m),y=observed?roles[r].bits[g][i][m][1]:m==0?db((double)e):fb((float)e);printf("[\"%0*" PRIx64 "\",\"%0*" PRIx64 "\"]",m==0?16:8,x,m==0?16:8,y);}
  putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *q=&fixtures[f];
  ck(db(q->power)==power_bits(q->e,0),"double reference");++n;
  ck(fb(q->powerf)==power_bits(q->ef,1),"float reference");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostBinaryLogExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedExp2\":36,\"expectedExp2f\":36,\"expectedLog2\":36,\"expectedLog2f\":36,\"expectedExact\":144,\"expectedNormal\":72,\"expectedRoundtrip\":72,\"expectedEdges\":24,\"expectedPositive\":24,\"expectedNegative\":36,\"expectedZero\":12,\"expectedRepeat\":36,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][2]={{0}},ex=0,no=0,rt=0,ed=0,po=0,ne=0,ze=0,re=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<2;++op)calls[m][op]+=p->calls[m][op];ex+=p->exact;no+=p->normal;rt+=p->roundtrip;ed+=p->edges;po+=p->positive;ne+=p->negative;ze+=p->zero;re+=p->repeat;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0][0]==36&&calls[1][0]==36&&calls[0][1]==36&&calls[1][1]==36&&ex==144&&no==72&&rt==72&&ed==24&&po==24&&ne==36&&ze==12&&re==36&&in==144&&pe==144&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_binary_log\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"exp2\":%d,\"exp2f\":%d,\"log2\":%d,\"log2f\":%d,\"exact\":%d,\"normal\":%d,\"roundtrip\":%d,\"edges\":%d,\"positive\":%d,\"negative\":%d,\"zero\":%d,\"repeat\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0][0],calls[1][0],calls[0][1],calls[1][1],ex,no,rt,ed,po,ne,ze,re,in,pe,wa,se,id);
 puts("\"hostBinaryLogVerified\":true,\"binaryRepresentationVerified\":true,\"exactNormalPowersVerified\":true,\"exactRoundtripVerified\":true,\"normalExponentEdgesVerified\":true,\"reorderedContextsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidBinaryLogExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nonintegerExponentTested\":false,\"nonPowerOfTwoLogInputTested\":false,\"nonpositiveLogInputTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_binary_log_oracle_pass\"}");
 return 0;
}
