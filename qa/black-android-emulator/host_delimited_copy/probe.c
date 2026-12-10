#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, CAP=6, SLOTS=8 };
struct fixture { unsigned char src[CAP]; int needle; size_t bound,copied; int offset; };
static const struct fixture fixtures[CASES]={
 {{0x41,0x7c,0x42,0x7c,0,0xff},0x17c,6,2,2},
 {{0,0x41,0,0xff,0x7c,0x42},0,6,1,1},
 {{0x41,0,0x42,0xff,0x43,0x44},0xff,4,4,4},
 {{0x41,0,0x42,0x43,0x7c,0x44},0x7c,4,4,-1},
 {{0x7c,0,0x41,0x42,0x43,0xff},0x7c,0,0,-1},
 {{0x41,0,0x42,0x43,0x44,0xff},0x7c,6,6,-1}
};
static void *(*volatile copy_until)(void *,const void *,int,size_t)=memccpy;
struct context { unsigned char src[SLOTS],dst[SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],offset[PHASES][CASES];
 unsigned char result[PHASES][CASES][SLOTS];
 int calls,found,absent,offsets,fields,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_delimited_copy_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static unsigned char expected_byte(const struct fixture *f,size_t slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 size_t k=slot-1;
 return k<f->copied?f->src[k]:0x55;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;
   memset(c[i].src,0x77,SLOTS);memcpy(c[i].src+1,fixtures[f].src,CAP);
   memset(c[i].dst,0x55,SLOTS);c[i].dst[0]=c[i].dst[SLOTS-1]=0x77;
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k,f=p->fixture[g][i];const struct fixture *v=&fixtures[f];
   struct context saved[CASES];memcpy(saved,c,sizeof saved);
   unsigned char *dst=c[i].dst+1,*src=c[i].src+1;
   void *ret=copy_until(dst,src,v->needle,v->bound);++p->calls;
   void *want=v->offset<0?NULL:dst+v->offset;
   ck(ret==want,"exact_return_pointer");++p->offsets;
   if(ret==NULL){++p->absent;p->offset[g][i]=-1;}
   else{++p->found;p->offset[g][i]=(int)((unsigned char *)ret-dst);}
   for(size_t j=0;j<SLOTS;++j){
    unsigned char got=c[i].dst[j];ck(got==expected_byte(v,j),"exact_guarded_destination");
    p->result[g][i][j]=got;++p->fields;
   }
   ck(memcmp(c[i].src,saved[i].src,SLOTS)==0,"source_preserved");++p->inputs;
   for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_context_preserved");
   ++p->peers;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Fixture","Offset","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    if(kind==1){printf("%d",observed?roles[r].offset[g][i]:v->offset);continue;}
    putchar('[');
    for(size_t j=0;j<SLOTS;++j)printf("%s%u",j?",":"",(unsigned)(observed?roles[r].result[g][i][j]:expected_byte(v,j)));
    putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];size_t j=0;int off=-1;
  for(;j<v->bound;++j)if(v->src[j]==(unsigned char)v->needle){++j;off=(int)j;break;}
  REF(v->bound<=CAP&&j==v->copied&&off==v->offset);
  unsigned char dest[SLOTS];memset(dest,0x55,sizeof dest);dest[0]=dest[SLOTS-1]=0x77;
  for(size_t k=0;k<j;++k)dest[k+1]=v->src[k];
  int ok=1;for(size_t k=0;k<SLOTS;++k)if(dest[k]!=expected_byte(v,k))ok=0;
  REF(ok);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostDelimitedCopyExecuted\":false,",assertions);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedCalls\":36,\"expectedFound\":18,\"expectedAbsent\":18,\"expectedOffsetChecks\":36,\"expectedFieldChecks\":288,\"expectedInputChecks\":36,\"expectedPeerChecks\":36,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls=0,found=0,absent=0,offsets=0,fields=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];calls+=p->calls;found+=p->found;absent+=p->absent;offsets+=p->offsets;fields+=p->fields;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(calls==36&&found==18&&absent==18&&offsets==36&&fields==288&&inputs==36&&peers==36&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_delimited_copy\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"calls\":%d,\"found\":%d,\"absent\":%d,\"offsetChecks\":%d,\"fieldChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls,found,absent,offsets,fields,inputs,peers,waits,serial,identities);
 puts("\"hostDelimitedCopyVerified\":true,\"firstMatchStopVerified\":true,\"unsignedNeedleConversionVerified\":true,\"embeddedZeroVerified\":true,\"boundEdgeVerified\":true,\"zeroBoundVerified\":true,\"absentMatchVerified\":true,\"guardedTailVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidDelimitedCopyExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"overlappingCopyTested\":false,\"insufficientDestinationTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_delimited_copy_oracle_pass\"}\n");
 return 0;
}
