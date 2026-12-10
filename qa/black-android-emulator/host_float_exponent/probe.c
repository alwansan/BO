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
struct fixture {double x;float xf;int e,ef;};
static const struct fixture fixtures[CASES]={
 {1.0,1.0f,0,0},{-0.75,-0.75f,-1,-1},{3.0,3.0f,1,1},
 {-7.0,-7.0f,2,2},{DBL_MIN,FLT_MIN,-1022,-126},
 {-0x1.8p1023,-0x1.8p127f,1023,127}
};
static int (*volatile lab_ilogb64)(double)=ilogb;
static int (*volatile lab_ilogb32)(float)=ilogbf;
static double (*volatile lab_logb64)(double)=logb;
static float (*volatile lab_logb32)(float)=logbf;
struct role {int index;pthread_t self;int f[PHASES][CASES];int integer[PHASES][CASES][2];uint64_t bits[PHASES][CASES][2];int calls[2][2],exact,normal,consistency,negative,edge,reversed,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_float_exponent_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static int reference(uint64_t x,int m){
 unsigned field=(unsigned)(m==0?(x>>52)&UINT64_C(0x7ff):(x>>23)&UINT64_C(0xff));
 ck(field>0&&field<(m==0?2047u:255u),"normal reference admission");
 return (int)field-(m==0?1023:127);
}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];if(g){cs[i].x=-cs[i].x;cs[i].xf=-cs[i].xf;}}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m){
    int e=m==0?q->e:q->ef;double x=m==0?q->x:q->xf;uint64_t xb=m==0?db(q->x):fb(q->xf);
    ck(isnormal(x)&&reference(xb,m)==e,"normal fixture");++p->normal;
    for(int op=0;op<2;++op){
     struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
     if(op==0){int got=m==0?lab_ilogb64(q->x):lab_ilogb32(q->xf);ck(got==e,"integer exponent");p->integer[g][i][m]=got;}
     else{uint64_t got=m==0?db(lab_logb64(q->x)):fb(lab_logb32(q->xf));uint64_t expected=m==0?db((double)e):fb((float)e);ck(got==expected,"floating exponent");p->bits[g][i][m]=got;
      ck(got==(m==0?db((double)p->integer[g][i][m]):fb((float)p->integer[g][i][m])),"API agreement");++p->consistency;}
     ++p->calls[m][op];++p->exact;if(x<0)++p->negative;if(f>=4)++p->edge;
     if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&(op==0?p->integer[0][previous][m]==p->integer[g][i][m]:p->bits[0][previous][m]==p->bits[g][i][m]),"sign reversal");++p->reversed;}
     ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
     for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
     ++p->peers;
    }
   }
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"identity");++p->identities;}
 }
}
static void *worker(void *arg){role_run(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 printf("\"%s%sRows\":[",observed?"observed":"expected",kind?"Exponent":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");for(int i=0;i<CASES;++i){
  if(i)putchar(',');
  int f=choose(r,g,i);
  if(!kind){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  putchar('[');
  for(int m=0;m<2;++m){
   if(m)putchar(',');
   int e=m==0?fixtures[f].e:fixtures[f].ef;
   int integer=observed?roles[r].integer[g][i][m]:e;
   uint64_t bits=observed?roles[r].bits[g][i][m]:m==0?db((double)e):fb((float)e);
   printf("[%d,\"%0*" PRIx64 "\"]",integer,m==0?16:8,bits);
  }putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *q=&fixtures[f];
  ck(reference(db(q->x),0)==q->e&&reference(db(-q->x),0)==q->e,"double reference");++n;
  ck(reference(fb(q->xf),1)==q->ef&&reference(fb(-q->xf),1)==q->ef,"float reference");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatExponentExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"expectedIlogb\":36,\"expectedIlogbf\":36,\"expectedLogb\":36,\"expectedLogbf\":36,\"expectedExact\":144,\"expectedNormal\":72,\"expectedConsistency\":72,\"expectedNegative\":72,\"expectedEdge\":48,\"expectedReversed\":72,\"expectedInputs\":144,\"expectedPeers\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2][2]={{0}},ex=0,no=0,co=0,ne=0,ed=0,re=0,in=0,pe=0,wa=0,se=0,id=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)for(int op=0;op<2;++op)calls[m][op]+=p->calls[m][op];ex+=p->exact;no+=p->normal;co+=p->consistency;ne+=p->negative;ed+=p->edge;re+=p->reversed;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;}
 ck(calls[0][0]==36&&calls[0][1]==36&&calls[1][0]==36&&calls[1][1]==36&&ex==144&&no==72&&co==72&&ne==72&&ed==48&&re==72&&in==144&&pe==144&&wa==12&&se==4&&id==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_exponent\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"ilogb\":%d,\"ilogbf\":%d,\"logb\":%d,\"logbf\":%d,\"exact\":%d,\"normal\":%d,\"consistency\":%d,\"negative\":%d,\"edge\":%d,\"reversed\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls[0][0],calls[1][0],calls[0][1],calls[1][1],ex,no,co,ne,ed,re,in,pe,wa,se,id);
 puts("\"hostFloatExponentVerified\":true,\"binaryRepresentationVerified\":true,\"exactExponentVerified\":true,\"integerFloatAgreementVerified\":true,\"normalExponentEdgesVerified\":true,\"signReversalVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatExponentExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"zeroTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_exponent_oracle_pass\"}");
 return 0;
}
