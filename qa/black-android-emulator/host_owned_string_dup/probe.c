#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, CAP=8, SLOTS=10 };
struct fixture { const char *text; size_t len,bound,limited; };
static const struct fixture fixtures[CASES]={
 {"",0,4,0},{"ab",2,0,0},{"abc",3,2,2},{"abcde",5,5,5},{"abcdefg",7,8,7},{"x",1,5,1}
};
static char *(*volatile dup_full)(const char *)=strdup;
static char *(*volatile dup_bound)(const char *,size_t)=strndup;
struct context { char src[SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],length[PHASES][CASES][MODES];
 int initial[PHASES][CASES][MODES][CAP],final[PHASES][CASES][MODES][CAP];
 int copies,bounded,allocations,frees,nonalias,lengths,initial_fields,final_fields,mutations,mutation_peer_checks,source_checks,peer_checks,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_owned_string_dup_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static size_t expected_length(const struct fixture *v,int m){return m?v->limited:v->len;}
static int expected_byte(const struct fixture *v,int m,size_t j,int changed){
 size_t len=expected_length(v,m);
 if(j>len)return -1;
 if(j==len)return 0;
 if(changed&&j==0)return m?'?':'!';
 return (unsigned char)v->text[j];
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void check_copy(const struct fixture *v,int m,const char *copy,int changed){
 for(size_t j=0;j<=expected_length(v,m);++j)ck((unsigned char)copy[j]==expected_byte(v,m,j,changed),"exact_copy");
}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;const struct fixture *v=&fixtures[f];
   memset(c[i].src,0x55,SLOTS);c[i].src[0]=c[i].src[SLOTS-1]=0x77;
   memcpy(c[i].src+1,v->text,v->len+1);
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   struct context saved[CASES];memcpy(saved,c,sizeof saved);
   char *src=c[i].src+1;
   char *copies[MODES]={dup_full(src),dup_bound(src,v->bound)};
   ++p->copies;++p->bounded;
   ck(copies[0]!=NULL&&copies[1]!=NULL,"allocation");p->allocations+=2;
   ck(copies[0]!=copies[1]&&copies[0]!=src&&copies[1]!=src,"independent_live_allocations");++p->nonalias;
   for(int m=0;m<MODES;++m){
    size_t len=expected_length(v,m);
    ck(strnlen(copies[m],len+1)==len,"exact_length");++p->lengths;p->length[g][i][m]=(int)len;
    for(size_t j=0;j<CAP;++j){
     if(j>len){p->initial[g][i][m][j]=-1;continue;}
     int got=(unsigned char)copies[m][j];ck(got==expected_byte(v,m,j,0),"initial_byte");
     p->initial[g][i][m][j]=got;++p->initial_fields;
    }
   }
   for(int m=0;m<MODES;++m){
    if(expected_length(v,m)>0){copies[m][0]=m?'?':'!';++p->mutations;}
    check_copy(v,1-m,copies[1-m],m==1);++p->mutation_peer_checks;
    ck(memcmp(c[i].src,saved[i].src,SLOTS)==0,"source_after_mutation");++p->source_checks;
   }
   for(int m=0;m<MODES;++m){
    size_t len=expected_length(v,m);
    for(size_t j=0;j<CAP;++j){
     if(j>len){p->final[g][i][m][j]=-1;continue;}
     int got=(unsigned char)copies[m][j];ck(got==expected_byte(v,m,j,1),"final_byte");
     p->final[g][i][m][j]=got;++p->final_fields;
    }
   }
   free(copies[0]);free(copies[1]);p->frees+=2;
   for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_context_preserved");
   ++p->peer_checks;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Fixture","Length","Initial","Final"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m){if(m)putchar(',');
     if(kind==1){printf("%d",observed?roles[r].length[g][i][m]:(int)expected_length(v,m));continue;}
     putchar('[');
     for(size_t j=0;j<CAP;++j){
      int x=observed?(kind==2?roles[r].initial[g][i][m][j]:roles[r].final[g][i][m][j]):expected_byte(v,m,j,kind==3);
      printf("%s%d",j?",":"",x);
     }putchar(']');
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0,fields=0,mutations=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];size_t len=0,limited=0;
  while(v->text[len])++len;
  while(limited<v->bound&&v->text[limited])++limited;
  REF(len==v->len&&limited==v->limited&&len<CAP&&v->bound<=CAP);
  int ok=1;
  for(int m=0;m<MODES;++m){
   size_t count=m?limited:len;fields+=(int)count+1;if(count)++mutations;
   for(size_t j=0;j<CAP;++j){
    int before=j>count?-1:j==count?0:(unsigned char)v->text[j];
    int after=(j==0&&count)?(m?'?':'!'):before;
    if(expected_byte(v,m,j,0)!=before||expected_byte(v,m,j,1)!=after)ok=0;
   }
  }
  REF(ok);
 }
 #undef REF
 ck(fields==45&&mutations==9,"fixture_counts");
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostOwnedStringDupExecuted\":false,",assertions);
 for(int k=0;k<4;++k)rows(0,k);
 puts("\"expectedCopies\":36,\"expectedBounded\":36,\"expectedAllocations\":72,\"expectedFrees\":72,\"expectedNonaliasChecks\":36,\"expectedLengthChecks\":72,\"expectedInitialFields\":270,\"expectedFinalFields\":270,\"expectedMutations\":54,\"expectedMutationPeerChecks\":72,\"expectedSourceChecks\":72,\"expectedPeerChecks\":36,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int copies=0,bounded=0,allocations=0,frees=0,nonalias=0,lengths=0,initial=0,final=0,mutations=0,mutation_peers=0,sources=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];copies+=p->copies;bounded+=p->bounded;allocations+=p->allocations;frees+=p->frees;nonalias+=p->nonalias;lengths+=p->lengths;initial+=p->initial_fields;final+=p->final_fields;mutations+=p->mutations;mutation_peers+=p->mutation_peer_checks;sources+=p->source_checks;peers+=p->peer_checks;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(copies==36&&bounded==36&&allocations==72&&frees==72&&nonalias==36&&lengths==72&&initial==270&&final==270&&mutations==54&&mutation_peers==72&&sources==72&&peers==36&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_string_dup\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<4;++k){rows(1,k);putchar('\n');}
 printf("\"copies\":%d,\"bounded\":%d,\"allocations\":%d,\"frees\":%d,\"nonaliasChecks\":%d,\"lengthChecks\":%d,\"initialFields\":%d,\"finalFields\":%d,\"mutations\":%d,\"mutationPeerChecks\":%d,\"sourceChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",copies,bounded,allocations,frees,nonalias,lengths,initial,final,mutations,mutation_peers,sources,peers,waits,serial,identities);
 puts("\"hostOwnedStringDupVerified\":true,\"exactLengthAndTerminationVerified\":true,\"zeroBoundVerified\":true,\"boundedTruncationVerified\":true,\"independentLiveAllocationsVerified\":true,\"mutationIsolationVerified\":true,\"guardedSourcesPreserved\":true,\"ownedPeerPreserved\":true,\"allOwnedAllocationsRetired\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidOwnedStringDupExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"unterminatedInputTested\":false,\"allocationFailureInjected\":false,\"allocatorCapacityInspected\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_owned_string_dup_oracle_pass\"}\n");
 return 0;
}
