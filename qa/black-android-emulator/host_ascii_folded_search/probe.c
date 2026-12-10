#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <locale.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, SLOTS=10, OPS=3 };
struct fixture { const char *left,*right; size_t bound; int result[OPS]; };
static const struct fixture fixtures[CASES]={
 {"AbC","aBc",3,{0,0,0}},
 {"Alpha","pH",0,{-1,0,2}},
 {"AbD","aBc",2,{1,0,-1}},
 {"aBc","ABCD",4,{-1,-1,-1}},
 {"zzABab","aB",1,{1,1,2}},
 {"abc","",2,{1,1,0}}
};
static int (*volatile compare_full)(const char *,const char *)=strcasecmp;
static int (*volatile compare_bound)(const char *,const char *,size_t)=strncasecmp;
static char *(*volatile find_folded)(const char *,const char *)=strcasestr;
struct context { char left[SLOTS],right[SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],result[PHASES][CASES][OPS];
 int full,bounded,searches,signs,offsets,found,absent,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_ascii_folded_search_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static int sign(int value){return (value>0)-(value<0);}
static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+('a'-'A')):c;}
static int reference_compare(const char *l,const char *r,size_t n){
 for(size_t j=0;j<n;++j){
  unsigned char a=fold((unsigned char)l[j]),b=fold((unsigned char)r[j]);
  if(a!=b)return a<b?-1:1;
  if(a==0)return 0;
 }
 return 0;
}
static int reference_search(const char *l,const char *r){
 size_t a=strlen(l),b=strlen(r);
 if(b>a)return -1;
 for(size_t j=0;j<=a-b;++j)if(reference_compare(l+j,r,b)==0)return (int)j;
 return -1;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;const struct fixture *v=&fixtures[f];
   memset(c[i].left,0x55,SLOTS);memset(c[i].right,0x66,SLOTS);
   c[i].left[0]=c[i].left[SLOTS-1]=0x77;c[i].right[0]=c[i].right[SLOTS-1]=0x77;
   memcpy(c[i].left+1,v->left,strlen(v->left)+1);memcpy(c[i].right+1,v->right,strlen(v->right)+1);
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   struct context saved[CASES];memcpy(saved,c,sizeof saved);
   const char *l=c[i].left+1,*r=c[i].right+1;
   int full=sign(compare_full(l,r));++p->full;
   int bounded=sign(compare_bound(l,r,v->bound));++p->bounded;
   ck(full==v->result[0]&&bounded==v->result[1],"exact_signs");p->signs+=2;
   p->result[g][i][0]=full;p->result[g][i][1]=bounded;
   char *ret=find_folded(l,r);++p->searches;
   const char *expected=v->result[2]<0?NULL:l+v->result[2];
   ck(ret==expected,"exact_first_match");++p->offsets;
   if(ret){++p->found;p->result[g][i][2]=(int)(ret-l);}
   else{++p->absent;p->result[g][i][2]=-1;}
   ck(memcmp(&c[i],&saved[i],sizeof c[i])==0,"guarded_inputs_preserved");++p->inputs;
   for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_preserved");
   ++p->peers;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 printf("\"%s%sRows\":[",observed?"observed":"expected",kind?"Result":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    if(!kind){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<OPS;++m)printf("%s%d",m?",":"",observed?roles[r].result[g][i][m]:fixtures[f].result[m]);
    putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0,found=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];
  REF(strlen(v->left)+1<=SLOTS-2&&strlen(v->right)+1<=SLOTS-2&&v->bound<=SLOTS-2&&reference_compare(v->left,v->right,SLOTS)==v->result[0]&&reference_compare(v->left,v->right,v->bound)==v->result[1]);
  int result=reference_search(v->left,v->right);REF(result==v->result[2]);
  if(result>=0)++found;
 }
 #undef REF
 ck(found==4,"fixture_count");
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostAsciiFoldedSearchExecuted\":false,",assertions);
 for(int k=0;k<2;++k)rows(0,k);
 puts("\"expectedFull\":36,\"expectedBounded\":36,\"expectedSearches\":36,\"expectedSignChecks\":72,\"expectedOffsetChecks\":36,\"expectedFound\":24,\"expectedAbsent\":12,\"expectedInputChecks\":36,\"expectedPeerChecks\":36,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host_scope");
 const char *ctype=setlocale(LC_CTYPE,NULL);ck(ctype!=NULL&&strcmp(ctype,"C")==0,"initial_C_locale");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r)ck(pthread_join(ids[r],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int full=0,bounded=0,searches=0,signs=0,offsets=0,found=0,absent=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];full+=p->full;bounded+=p->bounded;searches+=p->searches;signs+=p->signs;offsets+=p->offsets;found+=p->found;absent+=p->absent;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(full==36&&bounded==36&&searches==36&&signs==72&&offsets==36&&found==24&&absent==12&&inputs==36&&peers==36&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_ascii_folded_search\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"initialCtypeLocale\":\"C\",\n",run,sha);
 for(int k=0;k<2;++k){rows(1,k);putchar('\n');}
 printf("\"full\":%d,\"bounded\":%d,\"searches\":%d,\"signChecks\":%d,\"offsetChecks\":%d,\"found\":%d,\"absent\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",full,bounded,searches,signs,offsets,found,absent,inputs,peers,waits,serial,identities);
 puts("\"hostAsciiFoldedSearchVerified\":true,\"asciiCaseEqualityVerified\":true,\"boundedAndZeroComparisonVerified\":true,\"numericSignVerified\":true,\"firstMatchAndEmptyNeedleVerified\":true,\"ordinaryAbsentVerified\":true,\"guardedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidAsciiFoldedSearchExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"unterminatedInputTested\":false,\"localeMutationTested\":false,\"unicodeFoldingTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_ascii_folded_search_oracle_pass\"}\n");
 return 0;
}
