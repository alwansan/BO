#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, SOURCE=24, SLOTS=6, VALUES=4 };
struct fixture { const char *text,*token; int value; unsigned hex; int consumed; };
static const struct fixture fixtures[CASES]={
 {"abc:+7:0A tail","abc",7,10,9},
 {"a:-5:FF!","a",-5,255,7},
 {"xy:0:0?","xy",0,0,6},
 {"bcd:12:123","bcd",12,18,9},
 {"z: -42:aB","z",-42,171,9},
 {"k: +100:01#","k",100,1,10}
};
static const char format[]="%3[abcdefghijklmnopqrstuvwxyz]:%d:%2x%n";
static int (*volatile direct_scan)(const char *,const char *,...)=sscanf;
static int (*volatile list_scan)(const char *,const char *,va_list)=vsscanf;
struct output { unsigned char token[SLOTS]; int value; unsigned hex; int consumed; };
struct context { char src[SOURCE]; struct output dst[MODES]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],values[PHASES][CASES][MODES][VALUES];
 unsigned char bytes[PHASES][CASES][MODES][SLOTS];
 int direct,variadic,returns,numeric,consumed,fields,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_bounded_scan_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static int via_list(const char *src,const char *fmt,...){
 va_list ap;va_start(ap,fmt);int rc=list_scan(src,fmt,ap);va_end(ap);return rc;
}
static unsigned char expected_byte(const struct fixture *v,size_t slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 size_t j=slot-1,len=strlen(v->token);
 return j<len?(unsigned char)v->token[j]:j==len?0:0x55;
}
static int expected_value(const struct fixture *v,int k){return k==0?3:k==1?v->value:k==2?(int)v->hex:v->consumed;}
static int hex_digit(unsigned char c){
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='f')return c-'a'+10;
 if(c>='A'&&c<='F')return c-'A'+10;
 return -1;
}
static int reference(const struct fixture *v){
 const char *p=v->text;size_t n=0;int value=0,sign=1,nd=0,nh=0;unsigned hex=0;
 while(n<3&&*p>='a'&&*p<='z'){if(*p!=v->token[n])return 0;++p;++n;}
 if(n==0||v->token[n]!=0||*p++!=':')return 0;
 while(*p==' ')++p;
 if(*p=='+'||*p=='-'){if(*p=='-')sign=-1;++p;}
 while(*p>='0'&&*p<='9'){value=value*10+(*p++-'0');++nd;}
 if(!nd||*p++!=':')return 0;
 for(;nh<2;++nh){int d=hex_digit((unsigned char)*p);if(d<0)break;hex=hex*16+(unsigned)d;++p;}
 return nh>0&&value*sign==v->value&&hex==v->hex&&p-v->text==v->consumed;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct context c[CASES];memset(c,0,sizeof c);
  for(int i=0;i<CASES;++i){
   int f=choose(p->index,g,i);p->fixture[g][i]=f;
   memset(c[i].src,0x66,SOURCE);c[i].src[0]=c[i].src[SOURCE-1]=0x77;
   memcpy(c[i].src+1,fixtures[f].text,strlen(fixtures[f].text)+1);
   for(int m=0;m<MODES;++m){
    struct output *o=&c[i].dst[m];
    memset(o->token,0x55,SLOTS);o->token[0]=o->token[SLOTS-1]=0x77;
    o->value=-999;o->hex=999;o->consumed=-1;
   }
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   for(int m=0;m<MODES;++m){
    struct context saved[CASES];memcpy(saved,c,sizeof saved);
    struct output *o=&c[i].dst[m];const char *src=c[i].src+1;char *token=(char *)o->token+1;int rc;
    if(m==0){rc=direct_scan(src,format,token,&o->value,&o->hex,&o->consumed);++p->direct;}
    else{rc=via_list(src,format,token,&o->value,&o->hex,&o->consumed);++p->variadic;}
    ck(rc==3,"assignment_count_excludes_n");++p->returns;
    ck(o->value==v->value&&o->hex==v->hex,"exact_numeric_values");p->numeric+=2;
    ck(o->consumed==v->consumed,"exact_consumed_count");++p->consumed;
    p->values[g][i][m][0]=rc;p->values[g][i][m][1]=o->value;p->values[g][i][m][2]=(int)o->hex;p->values[g][i][m][3]=o->consumed;
    for(size_t j=0;j<SLOTS;++j){unsigned char got=o->token[j];ck(got==expected_byte(v,j),"exact_guarded_token");p->bytes[g][i][m][j]=got;++p->fields;}
    ck(memcmp(c[i].src,saved[i].src,SOURCE)==0,"source_preserved");++p->inputs;
    ck(memcmp(&c[i].dst[1-m],&saved[i].dst[1-m],sizeof c[i].dst[1-m])==0,"other_destination_preserved");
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
 const char *names[]={"Fixture","Value","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m){if(m)putchar(',');
     putchar('[');
     for(int j=0;j<(kind==1?VALUES:SLOTS);++j){
      int x=kind==1?(observed?roles[r].values[g][i][m][j]:expected_value(v,j)):(observed?roles[r].bytes[g][i][m][j]:expected_byte(v,(size_t)j));
      printf("%s%d",j?",":"",x);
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
  const struct fixture *v=&fixtures[f];
  REF(strlen(v->text)+1<=SOURCE-2&&strlen(v->token)<=3&&reference(v));
  unsigned char out[SLOTS];memset(out,0x55,sizeof out);out[0]=out[SLOTS-1]=0x77;
  memcpy(out+1,v->token,strlen(v->token)+1);
  int ok=1;for(size_t j=0;j<SLOTS;++j)if(out[j]!=expected_byte(v,j))ok=0;
  REF(ok);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostBoundedScanExecuted\":false,",assertions);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedDirect\":36,\"expectedVariadic\":36,\"expectedReturnChecks\":72,\"expectedNumericChecks\":144,\"expectedConsumedChecks\":72,\"expectedFieldChecks\":432,\"expectedInputChecks\":72,\"expectedPeerChecks\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int direct=0,variadic=0,returns=0,numeric=0,consumed=0,fields=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];direct+=p->direct;variadic+=p->variadic;returns+=p->returns;numeric+=p->numeric;consumed+=p->consumed;fields+=p->fields;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(direct==36&&variadic==36&&returns==72&&numeric==144&&consumed==72&&fields==432&&inputs==72&&peers==72&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_bounded_scan\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"direct\":%d,\"variadic\":%d,\"returnChecks\":%d,\"numericChecks\":%d,\"consumedChecks\":%d,\"fieldChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",direct,variadic,returns,numeric,consumed,fields,inputs,peers,waits,serial,identities);
 puts("\"hostBoundedScanVerified\":true,\"boundedScansetVerified\":true,\"signedDecimalAndHexVerified\":true,\"assignmentCountExcludesNVerified\":true,\"exactConsumedCountVerified\":true,\"guardedTokenVerified\":true,\"ownedSourcesPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidBoundedScanExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidFormatTested\":false,\"invalidPointersTested\":false,\"conversionFailureTested\":false,\"numericOverflowTested\":false,\"localeMutationTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_bounded_scan_oracle_pass\"}\n");
 return 0;
}
