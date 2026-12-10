#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <limits.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=3 };
_Static_assert(CHAR_BIT==8&&sizeof(int)==4&&sizeof(long)==8&&sizeof(long long)==8,"LP64 host required");
_Static_assert(INT_MIN==-2147483647-1&&LONG_MIN==-LONG_MAX-1&&LLONG_MIN==-LLONG_MAX-1,"signed limits");
struct input { int narrow; long wide; long long wider; };
struct fixture { struct input in; int pos[MODES]; };
static const struct fixture fixtures[CASES]={
 {{0,0L,0LL},{0,0,0}},
 {{1,1L,1LL},{1,1,1}},
 {{40,(1L<<40)+(1L<<35),(1LL<<55)+(1LL<<42)},{4,36,43}},
 {{INT_MIN,LONG_MIN,LLONG_MIN},{32,64,64}},
 {{-2,-8L,-16LL},{2,4,5}},
 {{0x40000100,1L<<32,1LL<<62},{9,33,63}}
};
static int (*volatile find_int)(int)=ffs;
static int (*volatile find_long)(long)=ffsl;
static int (*volatile find_ll)(long long)=ffsll;
struct role { int index; pthread_t self; int fixture[PHASES][CASES],positions[PHASES][CASES][MODES];
 int calls,checks,zero,negative,wide,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_first_set_bit_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static unsigned long long bits(const struct input *in,int m){
 if(m==0)return (unsigned int)in->narrow;
 if(m==1)return (unsigned long)in->wide;
 return (unsigned long long)in->wider;
}
static int reference(unsigned long long u){
 if(u==0)return 0;
 int p=1;
 while(u%2ULL==0){u/=2ULL;++p;}
 return p;
}
static int valid_position(unsigned long long u,int p,int width){
 if(u==0)return p==0;
 if(p<1||p>width)return 0;
 unsigned long long bit=1ULL<<(p-1);
 return (u&bit)!=0&&(u&(bit-1ULL))==0;
}
static int negative_input(const struct input *in,int m){
 return m==0?in->narrow<0:m==1?in->wide<0:in->wider<0;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct input in[CASES];memset(in,0,sizeof in);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;
   in[i].narrow=fixtures[f].in.narrow;in[i].wide=fixtures[f].in.wide;in[i].wider=fixtures[f].in.wider;
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k,f=p->fixture[g][i];
   struct input saved[CASES];memcpy(saved,in,sizeof saved);
   int result[MODES]={find_int(in[i].narrow),find_long(in[i].wide),find_ll(in[i].wider)};
   for(int m=0;m<MODES;++m){
    unsigned long long u=bits(&in[i],m);int got=result[m];
    ++p->calls;
    ck(got==fixtures[f].pos[m]&&valid_position(u,got,m==0?32:64),"exact_first_set_bit");++p->checks;
    p->positions[g][i][m]=got;
    if(u==0)++p->zero;
    if(negative_input(&in[i],m))++p->negative;
    if(got>32)++p->wide;
   }
   ck(memcmp(&in[i],&saved[i],sizeof in[i])==0,"input_preserved");++p->inputs;
   for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&in[j],&saved[j],sizeof in[j])==0,"peer_preserved");
   ++p->peers;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 printf("\"%s%sRows\":[",observed?"observed":"expected",kind?"Position":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    if(!kind){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m)printf("%s%d",m?",":"",observed?roles[r].positions[g][i][m]:fixtures[f].pos[m]);
    putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0,zero=0,negative=0,wide=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  int positions_ok=1,bounds_ok=1;
  for(int m=0;m<MODES;++m){
   unsigned long long u=bits(&fixtures[f].in,m);int p=fixtures[f].pos[m];
   if(reference(u)!=p)positions_ok=0;
   if(!valid_position(u,p,m==0?32:64))bounds_ok=0;
   if(u==0)++zero;
   if(negative_input(&fixtures[f].in,m))++negative;
   if(p>32)++wide;
  }
  REF(positions_ok);REF(bounds_ok);
 }
 #undef REF
 ck(zero==3&&negative==6&&wide==6,"fixture_counts");
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFirstSetBitExecuted\":false,",assertions);
 for(int k=0;k<2;++k)rows(0,k);
 puts("\"expectedCalls\":108,\"expectedPositionChecks\":108,\"expectedZeroCases\":18,\"expectedNegativeCases\":36,\"expectedWidePositions\":36,\"expectedInputChecks\":36,\"expectedPeerChecks\":36,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host_scope");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r)ck(pthread_join(ids[r],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int calls=0,checks=0,zero=0,negative=0,wide=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];calls+=p->calls;checks+=p->checks;zero+=p->zero;negative+=p->negative;wide+=p->wide;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(calls==108&&checks==108&&zero==18&&negative==36&&wide==36&&inputs==36&&peers==36&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_first_set_bit\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"intBits\":32,\"longBits\":64,\"longLongBits\":64,\n",run,sha);
 for(int k=0;k<2;++k){rows(1,k);putchar('\n');}
 printf("\"calls\":%d,\"positionChecks\":%d,\"zeroCases\":%d,\"negativeCases\":%d,\"widePositions\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls,checks,zero,negative,wide,inputs,peers,waits,serial,identities);
 puts("\"hostFirstSetBitVerified\":true,\"zeroConventionVerified\":true,\"oneBasedPositionVerified\":true,\"negativeAndMinimumVerified\":true,\"widePositionVerified\":true,\"leastBitVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFirstSetBitExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidInputsTested\":false,\"signedOverflowTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_first_set_bit_oracle_pass\"}\n");
 return 0;
}
