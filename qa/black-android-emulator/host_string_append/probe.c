#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, STAGES=2, CAP=12, SLOTS=14, SOURCE=8 };
struct fixture { const char *prefix,*source; size_t bound; const char *full,*limited; };
static const struct fixture fixtures[CASES]={
 {"","abc",0,"abc",""},
 {"ab","",3,"ab","ab"},
 {"p","xyz",2,"pxyz","pxy"},
 {"head","tail",4,"headtail","headtail"},
 {"x","yz",5,"xyz","xyz"},
 {"long","abcd",1,"longabcd","longa"}
};
static const char suffix[]="!";
static char *(*volatile append_full)(char *,const char *)=strcat;
static char *(*volatile append_limited)(char *,const char *,size_t)=strncat;
struct context { char src[SOURCE]; unsigned char dst[MODES][SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],length[PHASES][CASES][MODES][STAGES];
 unsigned char bytes[PHASES][CASES][MODES][STAGES][SLOTS];
 int full,limited,returns,lengths,fields,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_string_append_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static const char *first_text(const struct fixture *v,int m){return m?v->limited:v->full;}
static size_t expected_length(const struct fixture *v,int m,int stage){return strlen(first_text(v,m))+(size_t)stage;}
static unsigned char expected_byte(const struct fixture *v,int m,int stage,size_t slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 const char *t=first_text(v,m);size_t j=slot-1,n=strlen(t);
 if(j<n)return (unsigned char)t[j];
 if(stage&&j==n)return '!';
 if(j==n+(size_t)stage)return 0;
 return 0x55;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;const struct fixture *v=&fixtures[f];
   memset(c[i].src,0x66,SOURCE);c[i].src[0]=c[i].src[SOURCE-1]=0x77;
   memcpy(c[i].src+1,v->source,strlen(v->source)+1);
   for(int m=0;m<MODES;++m){memset(c[i].dst[m],0x55,SLOTS);c[i].dst[m][0]=c[i].dst[m][SLOTS-1]=0x77;memcpy(c[i].dst[m]+1,v->prefix,strlen(v->prefix)+1);}
  }
  rendezvous(p);
  for(int stage=0;stage<STAGES;++stage)for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   for(int m=0;m<MODES;++m){
    struct context saved[CASES];memcpy(saved,c,sizeof saved);
    char *dst=(char *)(c[i].dst[m]+1);const char *src=stage?suffix:c[i].src+1;
    char *ret;
    if(m==0){ret=append_full(dst,src);++p->full;}
    else{ret=append_limited(dst,src,stage?1:v->bound);++p->limited;}
    ck(ret==dst,"exact_return");++p->returns;
    size_t len=expected_length(v,m,stage);
    ck(strnlen(dst,CAP)==len,"exact_length");++p->lengths;p->length[g][i][m][stage]=(int)len;
    for(size_t j=0;j<SLOTS;++j){unsigned char got=c[i].dst[m][j];ck(got==expected_byte(v,m,stage,j),"exact_guarded_destination");p->bytes[g][i][m][stage][j]=got;++p->fields;}
    ck(memcmp(c[i].src,saved[i].src,SOURCE)==0,"source_preserved");++p->inputs;
    ck(memcmp(c[i].dst[1-m],saved[i].dst[1-m],SLOTS)==0,"other_destination_preserved");
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_context_preserved");
    ++p->peers;
   }
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Fixture","Length","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m){if(m)putchar(',');putchar('[');
     for(int stage=0;stage<STAGES;++stage){if(stage)putchar(',');
      if(kind==1){printf("%d",observed?roles[r].length[g][i][m][stage]:(int)expected_length(v,m,stage));continue;}
      putchar('[');
      for(size_t j=0;j<SLOTS;++j)printf("%s%u",j?",":"",(unsigned)(observed?roles[r].bytes[g][i][m][stage][j]:expected_byte(v,m,stage,j)));
      putchar(']');
     }putchar(']');
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];size_t p=strlen(v->prefix),s=strlen(v->source);
  REF(s+1<=SOURCE-2&&p+s+2<=CAP&&v->bound<=CAP);
  int ok=1;
  for(int m=0;m<MODES;++m){
   size_t copied=m&&v->bound<s?v->bound:s;
   unsigned char out[SLOTS];memset(out,0x55,sizeof out);out[0]=out[SLOTS-1]=0x77;
   memcpy(out+1,v->prefix,p);memcpy(out+1+p,v->source,copied);out[1+p+copied]=0;
   for(int stage=0;stage<STAGES;++stage){
    if(stage){out[1+p+copied]='!';out[2+p+copied]=0;}
    if(expected_length(v,m,stage)!=p+copied+(size_t)stage)ok=0;
    for(size_t j=0;j<SLOTS;++j)if(out[j]!=expected_byte(v,m,stage,j))ok=0;
   }
  }
  REF(ok);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostStringAppendExecuted\":false,",assertions);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedFull\":72,\"expectedLimited\":72,\"expectedReturnChecks\":144,\"expectedLengthChecks\":144,\"expectedFieldChecks\":2016,\"expectedInputChecks\":144,\"expectedPeerChecks\":144,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int full=0,limited=0,returns=0,lengths=0,fields=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];full+=p->full;limited+=p->limited;returns+=p->returns;lengths+=p->lengths;fields+=p->fields;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(full==72&&limited==72&&returns==144&&lengths==144&&fields==2016&&inputs==144&&peers==144&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_string_append\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"full\":%d,\"limited\":%d,\"returnChecks\":%d,\"lengthChecks\":%d,\"fieldChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",full,limited,returns,lengths,fields,inputs,peers,waits,serial,identities);
 puts("\"hostStringAppendVerified\":true,\"existingPrefixPreserved\":true,\"emptySourceAndDestinationVerified\":true,\"zeroAndPartialBoundVerified\":true,\"exactAndLargerBoundVerified\":true,\"sequentialAppendVerified\":true,\"exactReturnAndTerminationVerified\":true,\"guardedTailVerified\":true,\"ownedSourcesPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidStringAppendExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"unterminatedInputTested\":false,\"insufficientDestinationTested\":false,\"overlappingCopyTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_string_append_oracle_pass\"}\n");
 return 0;
}
