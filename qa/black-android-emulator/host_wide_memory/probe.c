#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CONTEXTS=2, N=6, SLOTS=8, SEARCHES=4, COMPARES=4 };
static const wchar_t fixtures[2][N]={
 {0x141,0,0x41,0x1f642,0x141,0x400},
 {0x242,0,0x42,0x20ac,0x242,0x800}
};
static wchar_t *(*volatile copy_wide)(wchar_t *,const wchar_t *,size_t)=wmemcpy;
static wchar_t *(*volatile search_wide)(const wchar_t *,wchar_t,size_t)=wmemchr;
static int (*volatile compare_wide)(const wchar_t *,const wchar_t *,size_t)=wmemcmp;
static const int search_expected[SEARCHES]={0,4,1,-1};
static const int compare_expected[COMPARES]={0,0,-1,1};
struct context { wchar_t src[SLOTS],dst[SLOTS],alt[SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CONTEXTS],offset[PHASES][CONTEXTS][SEARCHES],sign[PHASES][CONTEXTS][COMPARES];
 wchar_t copied[PHASES][CONTEXTS][N]; int copies,searches,compares,fields,return_checks,offset_checks,sign_checks,guards,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_wide_memory_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int b){return (r+g+b)%2;}
static int sign_of(int x){return (x>0)-(x<0);}
static int guards_ok(const struct context *c){return c->src[0]==0x7777&&c->src[SLOTS-1]==0x7777&&c->dst[0]==0x7777&&c->dst[SLOTS-1]==0x7777&&c->alt[0]==0x7777&&c->alt[SLOTS-1]==0x7777;}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context contexts[CONTEXTS];memset(contexts,0,sizeof contexts);
  for(int b=0;b<CONTEXTS;++b){
   int f=choose(p->index,g,b);p->fixture[g][b]=f;
   struct context *c=&contexts[b];
   for(int j=0;j<SLOTS;++j)c->src[j]=c->dst[j]=c->alt[j]=0x7777;
   for(int j=0;j<N;++j){c->src[j+1]=fixtures[f][j];c->alt[j+1]=fixtures[f][j];c->dst[j+1]=0x5555;}
   c->alt[3]=fixtures[f][0];
  }
  rendezvous(p);
  for(int k=0;k<CONTEXTS;++k){
   int b=(k+g)%CONTEXTS,f=p->fixture[g][b];
   struct context *c=&contexts[b],saved,peer;
   memcpy(&saved,c,sizeof saved);memcpy(&peer,&contexts[1-b],sizeof peer);
   wchar_t *dst=c->dst+1,*src=c->src+1,*alt=c->alt+1;
   ck(copy_wide(dst,src,N)==dst,"copy_return");++p->copies;++p->return_checks;
   for(int j=0;j<N;++j){ck(dst[j]==fixtures[f][j],"exact_wide_copy");p->copied[g][b][j]=dst[j];++p->fields;}
   const wchar_t needles[SEARCHES]={fixtures[f][0],fixtures[f][0],0,fixtures[f][0]+0x200};
   for(int j=0;j<SEARCHES;++j){
    int start=j==1?1:0;wchar_t *hit=search_wide(dst+start,needles[j],(size_t)(N-start));++p->searches;
    int want=search_expected[j];ck(hit==(want<0?NULL:dst+want),"exact_search_pointer");++p->offset_checks;
    p->offset[g][b][j]=hit==NULL?-1:(int)(hit-dst);
   }
   const wchar_t *left[COMPARES]={dst,dst,dst,alt},*right[COMPARES]={src,alt,alt,dst};
   const size_t counts[COMPARES]={N,2,N,N};
   for(int j=0;j<COMPARES;++j){
    int s=sign_of(compare_wide(left[j],right[j],counts[j]));++p->compares;
    ck(s==compare_expected[j],"numeric_wide_order");++p->sign_checks;p->sign[g][b][j]=s;
   }
   ck(guards_ok(c),"guards");++p->guards;
   ck(memcmp(c->src,saved.src,sizeof c->src)==0&&memcmp(c->alt,saved.alt,sizeof c->alt)==0,"inputs");++p->inputs;
   ck(memcmp(&contexts[1-b],&peer,sizeof peer)==0,"peer");++p->peers;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Fixture","Copy","Offset","Sign"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int b=0;b<CONTEXTS;++b){if(b)putchar(',');int f=choose(r,g,b);
    if(kind==0){printf("%d",observed?roles[r].fixture[g][b]:f);continue;}
    putchar('[');int count=kind==1?N:kind==2?SEARCHES:COMPARES;
    for(int j=0;j<count;++j){
     int v=kind==1?(int)(observed?roles[r].copied[g][b][j]:fixtures[f][j]):kind==2?(observed?roles[r].offset[g][b][j]:search_expected[j]):(observed?roles[r].sign[g][b][j]:compare_expected[j]);
     printf("%s%d",j?",":"",v);
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<2;++f){
  const wchar_t *v=fixtures[f];int found[SEARCHES]={-1,-1,-1,-1};
  const wchar_t needle[SEARCHES]={v[0],v[0],0,v[0]+0x200};
  for(int k=0;k<SEARCHES;++k)for(int j=k==1?1:0;j<N;++j)if(v[j]==needle[k]){found[k]=j;break;}
  for(int k=0;k<SEARCHES;++k)REF(found[k]==search_expected[k]);
  REF(v[0]>v[2]&&v[1]==0&&v[0]%256==v[2]%256);
  REF(v[3]>255&&compare_expected[0]==0&&compare_expected[1]==0&&compare_expected[2]==-1&&compare_expected[3]==1);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostWideMemoryExecuted\":false,",assertions);
 for(int k=0;k<4;++k)rows(0,k);
 puts("\"expectedCopies\":12,\"expectedSearches\":48,\"expectedCompares\":48,\"expectedFieldChecks\":72,\"expectedReturnChecks\":12,\"expectedOffsetChecks\":48,\"expectedSignChecks\":48,\"expectedGuardChecks\":12,\"expectedInputChecks\":12,\"expectedPeerChecks\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0&&sizeof(wchar_t)==4,"host_scope");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=1;r<ROLES;++r)ck(pthread_join(ids[r-1],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int copies=0,searches=0,compares=0,fields=0,returns=0,offsets=0,signs=0,guards=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];copies+=p->copies;searches+=p->searches;compares+=p->compares;fields+=p->fields;returns+=p->return_checks;offsets+=p->offset_checks;signs+=p->sign_checks;guards+=p->guards;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(copies==12&&searches==48&&compares==48&&fields==72&&returns==12&&offsets==48&&signs==48&&guards==12&&inputs==12&&peers==12&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_wide_memory\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<4;++k){rows(1,k);putchar('\n');}
 printf("\"copies\":%d,\"searches\":%d,\"compares\":%d,\"fieldChecks\":%d,\"returnChecks\":%d,\"offsetChecks\":%d,\"signChecks\":%d,\"guardChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",copies,searches,compares,fields,returns,offsets,signs,guards,inputs,peers,waits,serial,identities);
 puts("\"hostWideMemoryVerified\":true,\"embeddedZeroVerified\":true,\"wideValuesVerified\":true,\"sameLowByteDistinctVerified\":true,\"boundedSearchVerified\":true,\"numericWideOrderVerified\":true,\"guardedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidWideMemoryExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"overlappingCopyTested\":false,\"localeMutationTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_wide_memory_oracle_pass\"}\n");
 return 0;
}
