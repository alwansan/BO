#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, CAP=8, SLOTS=10 };
struct fixture { const char *text; size_t len,bound; };
static const struct fixture fixtures[CASES]={
 {"",0,4},{"ab",2,0},{"abc",3,2},{"abcde",5,5},{"abcdefg",7,8},{"x",1,5}
};
static char *(*volatile copy_end)(char *,const char *)=stpcpy;
static char *(*volatile copy_bounded_end)(char *,const char *,size_t)=stpncpy;
struct context { char src[SLOTS],dst[MODES][SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],offset[PHASES][CASES][MODES];
 unsigned char result[PHASES][CASES][MODES][SLOTS];
 int copies,bounded,offset_checks,fields,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_string_copy_end_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static size_t expected_offset(const struct fixture *f,int mode){return mode&&f->bound<f->len?f->bound:f->len;}
static unsigned char expected_byte(const struct fixture *f,int mode,size_t slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 size_t k=slot-1;
 if(mode){if(k>=f->bound)return 0x55;return k<f->len?(unsigned char)f->text[k]:0;}
 if(k<f->len)return (unsigned char)f->text[k];
 return k==f->len?0:0x55;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;
   memset(c[i].src,0x66,SLOTS);c[i].src[0]=c[i].src[SLOTS-1]=0x77;
   memcpy(c[i].src+1,fixtures[f].text,fixtures[f].len+1);
   for(int m=0;m<MODES;++m){memset(c[i].dst[m],0x55,SLOTS);c[i].dst[m][0]=c[i].dst[m][SLOTS-1]=0x77;}
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k,f=p->fixture[g][i];const struct fixture *v=&fixtures[f];
   for(int m=0;m<MODES;++m){
    struct context saved[CASES];memcpy(saved,c,sizeof saved);
    char *dst=c[i].dst[m]+1,*src=c[i].src+1,*ret;
    if(m==0){ret=copy_end(dst,src);++p->copies;}
    else{ret=copy_bounded_end(dst,src,v->bound);++p->bounded;}
    ck(ret==dst+expected_offset(v,m),"exact_return_pointer");++p->offset_checks;
    p->offset[g][i][m]=(int)(ret-dst);
    for(size_t j=0;j<SLOTS;++j){
     unsigned char got=(unsigned char)c[i].dst[m][j];ck(got==expected_byte(v,m,j),"exact_guarded_destination");
     p->result[g][i][m][j]=got;++p->fields;
    }
    ck(memcmp(c[i].src,saved[i].src,SLOTS)==0,"source_preserved");++p->inputs;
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
 const char *names[]={"Fixture","Offset","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');const struct fixture *v=&fixtures[f];
    for(int m=0;m<MODES;++m){if(m)putchar(',');
     if(kind==1){printf("%d",observed?roles[r].offset[g][i][m]:(int)expected_offset(v,m));continue;}
     putchar('[');
     for(size_t j=0;j<SLOTS;++j)printf("%s%u",j?",":"",(unsigned)(observed?roles[r].result[g][i][m][j]:expected_byte(v,m,j)));
     putchar(']');
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];size_t len=0;while(v->text[len])++len;
  REF(len==v->len&&len<CAP&&v->bound<=CAP&&expected_offset(v,0)==len&&expected_byte(v,0,len+1)==0);
  size_t copied=0;while(copied<v->bound&&v->text[copied])++copied;
  int ok=expected_offset(v,1)==copied;
  for(size_t j=0;j<CAP;++j){unsigned char x=j>=v->bound?0x55:j<copied?(unsigned char)v->text[j]:0;if(expected_byte(v,1,j+1)!=x)ok=0;}
  REF(ok&&expected_byte(v,1,0)==0x77&&expected_byte(v,1,SLOTS-1)==0x77);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostStringCopyEndExecuted\":false,",assertions);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedCopies\":36,\"expectedBounded\":36,\"expectedOffsetChecks\":72,\"expectedFieldChecks\":720,\"expectedInputChecks\":72,\"expectedPeerChecks\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int copies=0,bounded=0,offsets=0,fields=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];copies+=p->copies;bounded+=p->bounded;offsets+=p->offset_checks;fields+=p->fields;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(copies==36&&bounded==36&&offsets==72&&fields==720&&inputs==72&&peers==72&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_string_copy_end\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"copies\":%d,\"bounded\":%d,\"offsetChecks\":%d,\"fieldChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",copies,bounded,offsets,fields,inputs,peers,waits,serial,identities);
 puts("\"hostStringCopyEndVerified\":true,\"returnOffsetVerified\":true,\"boundedTruncationVerified\":true,\"zeroBoundVerified\":true,\"zeroPaddingVerified\":true,\"exactBoundVerified\":true,\"guardedTailVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidStringCopyEndExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"overlappingCopyTested\":false,\"insufficientDestinationTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_string_copy_end_oracle_pass\"}\n");
 return 0;
}
