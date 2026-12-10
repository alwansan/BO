#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CONTEXTS=2, FIXTURES=3, N=12, M=3, OPS=5 };
static const unsigned char hay[FIXTURES][N]={
 {9,1,0,1,0,1,7,1,0,1,8,6},
 {4,8,3,0,3,0,3,5,3,0,3,0},
 {5,0,5,0,5,9,2,5,0,5,6,7}
};
static const unsigned char needles[FIXTURES][M]={{1,0,1},{3,0,3},{5,0,5}};
static const unsigned char missing[M]={0xfe,0xfd,0xfc};
static const int expected[FIXTURES][OPS]={{1,3,-1,2,8},{2,4,-1,3,11},{0,2,-1,1,8}};
static void *(*volatile find_mem)(const void *,size_t,const void *,size_t)=memmem;
static void *(*volatile find_char)(const void *,int,size_t)=memchr;
static void *(*volatile find_last)(const void *,int,size_t)=memrchr;
struct lab_buffers { unsigned char h[N+2],n[M+2],absent[M+2]; };
struct lab_search_role {
 int index; pthread_t self;
 int fixture[PHASES][CONTEXTS],offsets[PHASES][CONTEXTS][OPS];
 int mem_calls,char_calls,hits,misses,offset_checks,input_checks,peer_checks,waits,serial,identities;
};
static struct lab_search_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_memory_search_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int b){return (r+g+b)%FIXTURES;}
static int ref_find(const unsigned char *h,int start,const unsigned char *n){
 for(int i=start;i<=N-M;++i){
  int match=1;for(int j=0;j<M;++j)if(h[i+j]!=n[j])match=0;
  if(match)return i;
 }
 return -1;
}
static int ref_zero(const unsigned char *h,int reverse){
 for(int i=0;i<N;++i){int k=reverse?N-1-i:i;if(h[k]==0)return k;}
 return -1;
}
static void seed(struct lab_buffers *v,int f){
 memset(v,0xa5,sizeof *v);
 memcpy(v->h+1,hay[f],N);memcpy(v->n+1,needles[f],M);memcpy(v->absent+1,missing,M);
}
static void rendezvous(struct lab_search_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_search_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct lab_buffers v[CONTEXTS],saved[CONTEXTS];
  for(int b=0;b<CONTEXTS;++b){int f=choose(p->index,g,b);p->fixture[g][b]=f;seed(&v[b],f);}
  memcpy(saved,v,sizeof v);
  rendezvous(p);
  for(int op=0;op<OPS;++op)for(int b=0;b<CONTEXTS;++b){
   int f=p->fixture[g][b];unsigned char *h=v[b].h+1,*n=v[b].n+1,*ret;
   if(op==0){ret=find_mem(h,N,n,M);++p->mem_calls;}
   else if(op==1){
    int start=p->offsets[g][b][0]+1;
    ck(start>=1&&start<=N-M,"valid_continuation");
    ret=find_mem(h+start,(size_t)(N-start),n,M);++p->mem_calls;
   }else if(op==2){ret=find_mem(h,N,v[b].absent+1,M);++p->mem_calls;}
   else if(op==3){ret=find_char(h,0,N);++p->char_calls;}
   else{ret=find_last(h,0,N);++p->char_calls;}
   int want=expected[f][op];
   ck(ret==(want<0?NULL:h+want),"exact_search_result");++p->offset_checks;
   p->offsets[g][b][op]=ret?(int)(ret-h):-1;
   if(ret)++p->hits;else ++p->misses;
   ck(memcmp(&v[b],&saved[b],sizeof v[b])==0,"guarded_inputs_unchanged");++p->input_checks;
   ck(memcmp(&v[1-b],&saved[1-b],sizeof v[b])==0,"peer_unchanged");++p->peer_checks;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int offsets){
 printf("\"%s%sRows\":[",observed?"observed":"expected",offsets?"Offset":"Fixture");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int b=0;b<CONTEXTS;++b){
    int f=choose(r,g,b);if(b)putchar(',');
    if(!offsets)printf("%d",observed?roles[r].fixture[g][b]:f);
    else{
     putchar('[');
     for(int k=0;k<OPS;++k)printf("%s%d",k?",":"",observed?roles[r].offsets[g][b][k]:expected[f][k]);
     putchar(']');
    }
   }
   putchar(']');
  }
  putchar(']');
 }
 printf("],");
}
static int selftest(void){
 int n=0;
 #define REF(x) do{ck((x),"reference");++n;}while(0)
 for(int f=0;f<FIXTURES;++f){
  int first=ref_find(hay[f],0,needles[f]);
  REF(first==expected[f][0]&&ref_find(hay[f],first+1,needles[f])==expected[f][1]);
  REF(ref_find(hay[f],0,missing)==-1&&expected[f][2]==-1);
  REF(ref_zero(hay[f],0)==expected[f][3]&&ref_zero(hay[f],1)==expected[f][4]);
 }
 REF(choose(0,0,0)==0&&choose(2,1,1)==1);
 REF(ROLES*PHASES*CONTEXTS*OPS==60&&ROLES*PHASES*CONTEXTS==12);
 REF(ROLES*PHASES*2==12&&OPS==5);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostMemorySearchExecuted\":false,",n);
 print_rows(0,0);print_rows(0,1);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedMemCalls\":36,\"expectedCharCalls\":24,\"expectedHits\":48,\"expectedMisses\":12,\"expectedOffsetChecks\":60,\"expectedInputChecks\":60,\"expectedPeerChecks\":60,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_search_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_search_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(mem_calls);ADD(char_calls);ADD(hits);ADD(misses);ADD(offset_checks);ADD(input_checks);ADD(peer_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.mem_calls==36&&t.char_calls==24&&t.hits==48&&t.misses==12&&t.offset_checks==60&&t.input_checks==60&&t.peer_checks==60,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_memory_search\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
 printf("\"creates\":%d,\"joins\":%d,\"memCalls\":%d,\"charCalls\":%d,\"hits\":%d,\"misses\":%d,\"offsetChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.mem_calls,t.char_calls,t.hits,t.misses,t.offset_checks,t.input_checks,t.peer_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostMemorySearchVerified\":true,\"binaryZeroVerified\":true,\"overlappingMatchesVerified\":true,\"normalAbsentPatternVerified\":true,\"firstLastByteVerified\":true,\"exactOffsetsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidMemorySearchExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointerTested\":false,\"outOfBoundsTested\":false,\"emptyNeedleTested\":false,\"sharedBufferMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_memory_search_oracle_pass\"\n}");
 return 0;
}
