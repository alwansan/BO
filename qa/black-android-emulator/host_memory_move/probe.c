#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, BUFFERS=2, STEPS=3, N=26 };
struct move_case { int src,dst,len; };
static const struct move_case cases[STEPS]={{3,7,12},{7,2,12},{6,10,0}};
/* A volatile function pointer forces a call through the libc memmove symbol. */
static void *(*volatile move_bytes)(void *,const void *,size_t)=memmove;
struct lab_move_role {
 int index; pthread_t self;
 unsigned char observed[PHASES][BUFFERS][STEPS][N];
 int calls,return_checks,byte_checks,guard_checks,peer_checks,zero_checks,right_calls,left_calls,waits,serial,identities;
};
static struct lab_move_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_memory_move_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int b,int s){return s==2?2:(b+s)%2;}
static void seed(unsigned char a[N],int r,int g,int b){
 a[0]=0xa5;a[N-1]=0x5a;
 for(int i=1;i<N-1;++i)a[i]=(unsigned char)((31*r+47*g+61*b+7*i)%256);
}
static void reference_step(unsigned char a[N],struct move_case m){
 unsigned char before[N];
 for(int i=0;i<N;++i)before[i]=a[i];
 for(int i=0;i<N;++i)
  a[i]=(i>=m.dst&&i<m.dst+m.len)?before[m.src+i-m.dst]:before[i];
}
static void rendezvous(struct lab_move_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_move_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  unsigned char actual[BUFFERS][N],expect[BUFFERS][N];
  for(int b=0;b<BUFFERS;++b){seed(actual[b],p->index,g,b);seed(expect[b],p->index,g,b);}
  rendezvous(p);
  for(int s=0;s<STEPS;++s)for(int b=0;b<BUFFERS;++b){
   struct move_case m=cases[choose(b,s)];
   unsigned char before[N],peer[N];
   for(int i=0;i<N;++i){before[i]=actual[b][i];peer[i]=actual[1-b][i];}
   void *ret=move_bytes(actual[b]+m.dst,actual[b]+m.src,(size_t)m.len);++p->calls;
   ck(ret==actual[b]+m.dst,"return_destination");++p->return_checks;
   reference_step(expect[b],m);
   for(int i=0;i<N;++i){
    ck(actual[b][i]==expect[b][i],"whole_buffer");++p->byte_checks;
    p->observed[g][b][s][i]=actual[b][i];
   }
   ck(actual[b][0]==0xa5&&actual[b][N-1]==0x5a,"guards");++p->guard_checks;
   ck(memcmp(actual[1-b],peer,N)==0,"peer_preserved");++p->peer_checks;
   if(m.len==0){ck(memcmp(actual[b],before,N)==0,"zero_no_change");++p->zero_checks;}
   else if(m.dst>m.src)++p->right_calls;
   else ++p->left_calls;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed){
 printf("\"%sBufferRows\":[",observed?"observed":"expected");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int b=0;b<BUFFERS;++b){
    unsigned char a[N];seed(a,r,g,b);printf("%s[",b?",":"");
    for(int s=0;s<STEPS;++s){
     if(!observed)reference_step(a,cases[choose(b,s)]);
     printf("%s[",s?",":"");
     for(int i=0;i<N;++i)printf("%s%u",i?",":"",(unsigned)(observed?roles[r].observed[g][b][s][i]:a[i]));
     putchar(']');
    }
    putchar(']');
   }
   putchar(']');
  }
  putchar(']');
 }
 printf("],");
}
static int selftest(void){
 int n=0;unsigned char a[N],original[N];
 seed(a,0,0,0);seed(original,0,0,0);
 #define REF(x) do{ck((x),"reference");++n;}while(0)
 REF(cases[0].src<cases[0].dst&&cases[0].dst<cases[0].src+cases[0].len);
 REF(cases[1].dst<cases[1].src&&cases[1].src<cases[1].dst+cases[1].len);
 REF(cases[2].len==0&&cases[2].src>0&&cases[2].dst<N-1);
 REF(choose(0,0)==0&&choose(0,1)==1&&choose(0,2)==2);
 REF(choose(1,0)==1&&choose(1,1)==0&&choose(1,2)==2);
 REF(a[0]==0xa5&&a[25]==0x5a&&a[3]==21);
 reference_step(a,cases[0]);
 REF(a[7]==21&&a[18]==98&&a[19]==original[19]);
 REF(a[2]==original[2]&&a[6]==original[6]&&a[25]==0x5a);
 reference_step(a,cases[1]);
 REF(a[2]==21&&a[13]==98&&a[14]==70);
 for(int i=0;i<N;++i)original[i]=a[i];
 reference_step(a,cases[2]);
 REF(memcmp(a,original,N)==0);
 REF(ROLES*PHASES*BUFFERS*STEPS==36&&ROLES*PHASES*BUFFERS==12);
 REF(ROLES*PHASES*BUFFERS*STEPS*N==936&&ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostMemoryMoveExecuted\":false,",n);
 print_rows(0);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedCalls\":36,\"expectedReturnChecks\":36,\"expectedByteChecks\":936,\"expectedGuardChecks\":36,\"expectedPeerChecks\":36,\"expectedZeroChecks\":12,\"expectedRightCalls\":12,\"expectedLeftCalls\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;
 ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
 pthread_t ids[ROLES-1];int creates=0,joins=0,destroys=0;
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
 ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
 struct lab_move_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_move_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(calls);ADD(return_checks);ADD(byte_checks);ADD(guard_checks);ADD(peer_checks);ADD(zero_checks);ADD(right_calls);ADD(left_calls);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.calls==36&&t.return_checks==36&&t.byte_checks==936&&t.guard_checks==36&&t.peer_checks==36&&t.zero_checks==12&&t.right_calls==12&&t.left_calls==12,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_memory_move\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1);putchar('\n');
 printf("\"creates\":%d,\"joins\":%d,\"calls\":%d,\"returnChecks\":%d,\"byteChecks\":%d,\"guardChecks\":%d,\"peerChecks\":%d,\"zeroChecks\":%d,\"rightCalls\":%d,\"leftCalls\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.calls,t.return_checks,t.byte_checks,t.guard_checks,t.peer_checks,t.zero_checks,t.right_calls,t.left_calls,t.waits,t.serial,t.identities,destroys);
 puts("\"hostMemoryMoveVerified\":true,\"rightOverlapVerified\":true,\"leftOverlapVerified\":true,\"zeroLengthVerified\":true,\"wholeBufferVerified\":true,\"destinationReturnVerified\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidMemoryMoveExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointerTested\":false,\"outOfBoundsTested\":false,\"sharedBufferMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_memory_move_oracle_pass\"\n}");
 return 0;
}
