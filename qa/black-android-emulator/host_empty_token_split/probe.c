#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, CAP=9, SLOTS=11, DELIMS=5, TOKENS=4, OPS=5 };
struct fixture { const char *text,*delim; int len,offset[TOKENS],length[TOKENS]; };
static const struct fixture fixtures[CASES]={
 {",a,,b",",",5,{0,1,3,4},{0,1,0,1}},
 {"a:b;c:",":;",6,{0,2,4,6},{1,1,1,0}},
 {"|||","|",3,{0,1,2,3},{0,0,0,0}},
 {"xy/z//","/",6,{0,3,5,6},{2,1,0,0}},
 {"p q\t r"," \t",6,{0,2,4,5},{1,1,0,1}},
 {"aa::bb;",":;",7,{0,3,4,7},{2,0,2,0}}
};
static char *(*volatile split)(char **,const char *)=strsep;
struct context { char buf[SLOTS],delim[DELIMS]; char *cursor; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],offset[PHASES][CASES][OPS],length[PHASES][CASES][OPS],cursor[PHASES][CASES][OPS];
 unsigned char final[PHASES][CASES][SLOTS];
 int calls,tokens,empty,exhausted,offsets,lengths,cursors,fields,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_empty_token_split_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static unsigned char expected_byte(const struct fixture *f,int op,int slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 int k=slot-1;
 if(k>f->len)return 0x55;
 if(k==f->len)return 0;
 for(int j=0;j<op&&j<TOKENS-1;++j)if(k==f->offset[j]+f->length[j])return 0;
 return (unsigned char)f->text[k];
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;const struct fixture *v=&fixtures[f];
   memset(c[i].buf,0x55,SLOTS);c[i].buf[0]=c[i].buf[SLOTS-1]=0x77;
   memcpy(c[i].buf+1,v->text,(size_t)v->len+1);c[i].cursor=c[i].buf+1;
   memset(c[i].delim,0x66,DELIMS);memcpy(c[i].delim+1,v->delim,strlen(v->delim)+1);
  }
  rendezvous(p);
  for(int op=0;op<OPS;++op)for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   struct context saved[CASES];memcpy(saved,c,sizeof saved);
   char *start=c[i].buf+1;
   char *got=split(&c[i].cursor,c[i].delim+1);++p->calls;
   char *want=op<TOKENS?start+v->offset[op]:NULL;
   char *next=op<TOKENS-1?start+v->offset[op+1]:NULL;
   ck(got==want,"exact_token_pointer");++p->offsets;
   ck(c[i].cursor==next,"exact_next_cursor");++p->cursors;
   p->offset[g][i][op]=got?(int)(got-start):-1;
   p->cursor[g][i][op]=c[i].cursor?(int)(c[i].cursor-start):-1;
   if(op<TOKENS){
    int len=v->length[op];
    ck(memcmp(got,v->text+v->offset[op],(size_t)len)==0&&got[len]=='\0',"exact_token");++p->lengths;
    p->length[g][i][op]=len;++p->tokens;if(!len)++p->empty;
   }else{ck(got==NULL,"exhausted");p->length[g][i][op]=-1;++p->exhausted;}
   for(int j=0;j<SLOTS;++j){unsigned char b=(unsigned char)c[i].buf[j];ck(b==expected_byte(v,op+1,j),"exact_guarded_buffer");++p->fields;if(op==OPS-1)p->final[g][i][j]=b;}
   ck(memcmp(c[i].delim,saved[i].delim,DELIMS)==0,"delimiter_preserved");++p->inputs;
   for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&c[j],&saved[j],sizeof c[j])==0,"peer_context_preserved");
   ++p->peers;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Fixture","Offset","Length","Cursor","Final"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    int count=kind==4?SLOTS:OPS;
    for(int j=0;j<count;++j){
     int x;
     if(kind==1)x=observed?roles[r].offset[g][i][j]:j<TOKENS?v->offset[j]:-1;
     else if(kind==2)x=observed?roles[r].length[g][i][j]:j<TOKENS?v->length[j]:-1;
     else if(kind==3)x=observed?roles[r].cursor[g][i][j]:j<TOKENS-1?v->offset[j+1]:-1;
     else x=observed?roles[r].final[g][i][j]:expected_byte(v,OPS,j);
     printf("%s%d",j?",":"",x);
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int assertions=0,empty=0;
 #define REF(x) do{ck((x),"reference");++assertions;}while(0)
 for(int f=0;f<CASES;++f){
  const struct fixture *v=&fixtures[f];int starts[TOKENS]={0},lens[TOKENS]={0},count=0,start=0;
  unsigned char buf[SLOTS];memset(buf,0x55,sizeof buf);buf[0]=buf[SLOTS-1]=0x77;memcpy(buf+1,v->text,(size_t)v->len+1);
  for(int j=0;j<=v->len;++j)if(j==v->len||strchr(v->delim,v->text[j])!=NULL){
   ck(count<TOKENS,"fixture_token_count");starts[count]=start;lens[count]=j-start;++count;buf[j+1]=0;start=j+1;
  }
  REF(count==TOKENS&&v->len==(int)strlen(v->text)&&v->len<CAP&&memcmp(starts,v->offset,sizeof starts)==0&&memcmp(lens,v->length,sizeof lens)==0);
  int ok=1;for(int j=0;j<SLOTS;++j)if(buf[j]!=expected_byte(v,OPS,j))ok=0;
  for(int j=0;j<TOKENS;++j)if(!lens[j])++empty;
  REF(ok);
 }
 #undef REF
 ck(empty==12,"empty_fixture_count");
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostEmptyTokenSplitExecuted\":false,",assertions);
 for(int k=0;k<5;++k)rows(0,k);
 puts("\"expectedCalls\":180,\"expectedTokens\":144,\"expectedEmpty\":72,\"expectedExhausted\":36,\"expectedOffsetChecks\":180,\"expectedLengthChecks\":144,\"expectedCursorChecks\":180,\"expectedFieldChecks\":1980,\"expectedInputChecks\":180,\"expectedPeerChecks\":180,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls=0,tokens=0,empty=0,exhausted=0,offsets=0,lengths=0,cursors=0,fields=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];calls+=p->calls;tokens+=p->tokens;empty+=p->empty;exhausted+=p->exhausted;offsets+=p->offsets;lengths+=p->lengths;cursors+=p->cursors;fields+=p->fields;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(calls==180&&tokens==144&&empty==72&&exhausted==36&&offsets==180&&lengths==144&&cursors==180&&fields==1980&&inputs==180&&peers==180&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_empty_token_split\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<5;++k){rows(1,k);putchar('\n');}
 printf("\"calls\":%d,\"tokens\":%d,\"empty\":%d,\"exhausted\":%d,\"offsetChecks\":%d,\"lengthChecks\":%d,\"cursorChecks\":%d,\"fieldChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls,tokens,empty,exhausted,offsets,lengths,cursors,fields,inputs,peers,waits,serial,identities);
 puts("\"hostEmptyTokenSplitVerified\":true,\"leadingEmptyVerified\":true,\"trailingEmptyVerified\":true,\"adjacentDelimiterVerified\":true,\"multipleDelimiterSetVerified\":true,\"cursorAndExhaustionVerified\":true,\"exactGuardedMutationVerified\":true,\"ownedDelimitersPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidEmptyTokenSplitExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointersTested\":false,\"unterminatedInputTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_empty_token_split_oracle_pass\"}\n");
 return 0;
}
