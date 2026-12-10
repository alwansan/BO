#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, BUF=16, FIELDS=3 };
struct fixture { const char *text,*accept,*reject; int accept_span,reject_span,first; };
static const struct fixture fixtures[CASES]={
 {"abcabZ9","abc","Z9",5,5,5},
 {"1234xy7","0123456789","xy",4,4,4},
 {"ZZabc","abc","ZZ",0,0,0},
 {"aaaa","a","z",4,4,-1},
 {"","abc","abc",0,0,-1},
 {"hello","","",0,5,-1}
};
static size_t (*volatile accept_span_fn)(const char *,const char *)=strspn;
static size_t (*volatile reject_span_fn)(const char *,const char *)=strcspn;
static char *(*volatile first_fn)(const char *,const char *)=strpbrk;
struct owned_case { char text[BUF],accept[BUF],reject[BUF]; };
struct lab_span_role {
 int index; pthread_t self;
 int order[PHASES][CASES],values[PHASES][CASES][FIELDS];
 int accept_calls,reject_calls,first_calls,accept_checks,reject_checks,first_checks,found,absent,input_checks,peer_checks,preservation_checks,waits,serial,identities;
};
static struct lab_span_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_string_span_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int j){return (r+2*g+(g==0?j:CASES-1-j))%CASES;}
static int contains(const char *set,char x){
 for(int i=0;set[i];++i)if(set[i]==x)return 1;
 return 0;
}
static int reference_span(const char *text,const char *set,int accepting){
 int i=0;
 while(text[i]&&contains(set,text[i])==accepting)++i;
 return i;
}
static void seed_text(char dst[BUF],const char *src){
 size_t n=strlen(src);ck(n+2<BUF,"fixture_length");
 memset(dst,0x5a,BUF);memcpy(dst+1,src,n+1);
}
static void seed(struct owned_case *dst,int f){
 memset(dst,0x5a,sizeof *dst);
 seed_text(dst->text,fixtures[f].text);
 seed_text(dst->accept,fixtures[f].accept);
 seed_text(dst->reject,fixtures[f].reject);
}
static void rendezvous(struct lab_span_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_span_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct owned_case in[CASES],saved[CASES];
  for(int j=0;j<CASES;++j){
   int f=choose(p->index,g,j);p->order[g][j]=f;seed(&in[j],f);
  }
  memcpy(saved,in,sizeof in);
  rendezvous(p);
  for(int j=0;j<CASES;++j){
   int f=p->order[g][j];const struct fixture *expected=&fixtures[f];
   char *text=in[j].text+1,*accept=in[j].accept+1,*reject=in[j].reject+1;
   size_t a=accept_span_fn(text,accept);++p->accept_calls;
   ck(a==(size_t)expected->accept_span,"accept_span");++p->accept_checks;
   size_t b=reject_span_fn(text,reject);++p->reject_calls;
   ck(b==(size_t)expected->reject_span,"reject_span");++p->reject_checks;
   char *first=first_fn(text,reject);++p->first_calls;
   ck(first==(expected->first<0?NULL:text+expected->first),"first_match");++p->first_checks;
   if(first){ck(first==text+b,"span_match_agreement");++p->found;}
   else{ck(b==strlen(text),"absent_span_agreement");++p->absent;}
   p->values[g][j][0]=(int)a;p->values[g][j][1]=(int)b;p->values[g][j][2]=first?(int)(first-text):-1;
   ck(memcmp(&in[j],&saved[j],sizeof in[j])==0,"guarded_inputs_preserved");++p->input_checks;
   for(int k=0;k<CASES;++k)if(k!=j)ck(memcmp(&in[k],&saved[k],sizeof in[k])==0,"peer_case_preserved");
   ++p->peer_checks;
  }
  rendezvous(p);
  ck(memcmp(in,saved,sizeof in)==0,"all_inputs_preserved");++p->preservation_checks;
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 printf("\"%s%sRows\":[",observed?"observed":"expected",type?"Value":"Order");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int j=0;j<CASES;++j){
    int f=choose(r,g,j);if(j)putchar(',');
    if(!type)printf("%d",observed?roles[r].order[g][j]:f);
    else{
     int v[FIELDS]={fixtures[f].accept_span,fixtures[f].reject_span,fixtures[f].first};
     putchar('[');
     for(int k=0;k<FIELDS;++k)printf("%s%d",k?",":"",observed?roles[r].values[g][j][k]:v[k]);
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
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];
  REF(reference_span(v->text,v->accept,1)==v->accept_span);
  int b=reference_span(v->text,v->reject,0);
  REF(b==v->reject_span&&(v->text[b]?b:-1)==v->first);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostStringSpanExecuted\":false,",n);
 print_rows(0,0);print_rows(0,1);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedAcceptCalls\":36,\"expectedRejectCalls\":36,\"expectedFirstCalls\":36,\"expectedAcceptChecks\":36,\"expectedRejectChecks\":36,\"expectedFirstChecks\":36,\"expectedFound\":18,\"expectedAbsent\":18,\"expectedInputChecks\":36,\"expectedPeerChecks\":36,\"expectedPreservationChecks\":6,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;
 ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
 pthread_t ids[ROLES-1];int creates=0,joins=0,destroys=0;
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
 ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
 struct lab_span_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_span_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(accept_calls);ADD(reject_calls);ADD(first_calls);ADD(accept_checks);ADD(reject_checks);ADD(first_checks);ADD(found);ADD(absent);ADD(input_checks);ADD(peer_checks);ADD(preservation_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.accept_calls==36&&t.reject_calls==36&&t.first_calls==36&&t.accept_checks==36&&t.reject_checks==36&&t.first_checks==36&&t.found==18&&t.absent==18&&t.input_checks==36&&t.peer_checks==36&&t.preservation_checks==6,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_string_span\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
 printf("\"creates\":%d,\"joins\":%d,\"acceptCalls\":%d,\"rejectCalls\":%d,\"firstCalls\":%d,\"acceptChecks\":%d,\"rejectChecks\":%d,\"firstChecks\":%d,\"found\":%d,\"absent\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.accept_calls,t.reject_calls,t.first_calls,t.accept_checks,t.reject_checks,t.first_checks,t.found,t.absent,t.input_checks,t.peer_checks,t.preservation_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostStringSpanVerified\":true,\"acceptSpanVerified\":true,\"rejectSpanVerified\":true,\"firstMatchVerified\":true,\"normalAbsenceVerified\":true,\"emptyTextAndSetsVerified\":true,\"spanMatchAgreementVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidStringSpanExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointerTested\":false,\"unterminatedStringTested\":false,\"nonAsciiInputTested\":false,\"sharedBufferMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_string_span_oracle_pass\"\n}");
 return 0;
}
