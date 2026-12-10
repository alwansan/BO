#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, MODES=2, CAP=16, SLOTS=18, SOURCE=10 };
struct fixture { const char *text; int precision,value; unsigned hex; size_t bound; const char *expected; };
static const struct fixture fixtures[CASES]={
 {"alpha",3,7,10,0,"alp:+7:0A"},
 {"beta",2,-5,255,1,"be:-5:FF"},
 {"",0,0,0,5,":+0:00"},
 {"xy",2,12,16,10,"xy:+12:10"},
 {"zebra",4,-42,171,16,"zebr:-42:AB"},
 {"k",1,100,1,9,"k:+100:01"}
};
static const char format[]="%.*s:%+d:%02X";
static int (*volatile direct_format)(char *,size_t,const char *,...)=snprintf;
static int (*volatile list_format)(char *,size_t,const char *,va_list)=vsnprintf;
struct context { char src[SOURCE]; unsigned char dst[MODES][SLOTS]; };
struct role { int index; pthread_t self; int fixture[PHASES][CASES],result[PHASES][CASES][MODES];
 unsigned char bytes[PHASES][CASES][MODES][SLOTS];
 int direct,variadic,returns,fields,zero,one,truncated,exact,room,terminators,inputs,peers,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_bounded_format_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static int via_list(char *dst,size_t n,const char *fmt,...){
 va_list ap;va_start(ap,fmt);int rc=list_format(dst,n,fmt,ap);va_end(ap);return rc;
}
static unsigned char expected_byte(const struct fixture *v,size_t slot){
 if(slot==0||slot==SLOTS-1)return 0x77;
 size_t i=slot-1,len=strlen(v->expected);
 if(v->bound==0)return 0x55;
 size_t written=len<v->bound-1?len:v->bound-1;
 if(i<written)return (unsigned char)v->expected[i];
 if(i==written)return 0;
 return 0x55;
}
static void reference_text(const struct fixture *v,char out[CAP]){
 const char hex[]="0123456789ABCDEF";char decimal[10];size_t pos=0,n=0;
 for(int i=0;i<v->precision&&v->text[i];++i)out[pos++]=v->text[i];
 out[pos++]=':';out[pos++]=v->value<0?'-':'+';
 unsigned magnitude=(unsigned)(v->value<0?-v->value:v->value);
 do{decimal[n++]=(char)('0'+magnitude%10);magnitude/=10;}while(magnitude);
 while(n)out[pos++]=decimal[--n];
 out[pos++]=':';out[pos++]=hex[(v->hex>>4)&15];out[pos++]=hex[v->hex&15];out[pos]='\0';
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
   for(int m=0;m<MODES;++m){memset(c[i].dst[m],0x55,SLOTS);c[i].dst[m][0]=c[i].dst[m][SLOTS-1]=0x77;}
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k;const struct fixture *v=&fixtures[p->fixture[g][i]];
   for(int m=0;m<MODES;++m){
    struct context saved[CASES];memcpy(saved,c,sizeof saved);
    char *dst=(char *)(c[i].dst[m]+1);const char *src=c[i].src+1;int rc;
    if(m==0){rc=direct_format(dst,v->bound,format,v->precision,src,v->value,v->hex);++p->direct;}
    else{rc=via_list(dst,v->bound,format,v->precision,src,v->value,v->hex);++p->variadic;}
    size_t len=strlen(v->expected);
    ck(rc==(int)len,"exact_untruncated_return");++p->returns;p->result[g][i][m]=rc;
    if(v->bound==0)++p->zero;
    else{
     size_t written=len<v->bound-1?len:v->bound-1;
     ck(dst[written]=='\0',"bounded_termination");++p->terminators;
     if(v->bound==1)++p->one;
     else if(v->bound<=len)++p->truncated;
     else if(v->bound==len+1)++p->exact;
     else ++p->room;
    }
    for(size_t j=0;j<SLOTS;++j){unsigned char got=c[i].dst[m][j];ck(got==expected_byte(v,j),"exact_guarded_destination");p->bytes[g][i][m][j]=got;++p->fields;}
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
 const char *names[]={"Fixture","Return","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);const struct fixture *v=&fixtures[f];
    if(kind==0){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    putchar('[');
    for(int m=0;m<MODES;++m){if(m)putchar(',');
     if(kind==1){printf("%d",observed?roles[r].result[g][i][m]:(int)strlen(v->expected));continue;}
     putchar('[');
     for(size_t j=0;j<SLOTS;++j)printf("%s%u",j?",":"",(unsigned)(observed?roles[r].bytes[g][i][m][j]:expected_byte(v,j)));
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
  const struct fixture *v=&fixtures[f];char text[CAP];
  ck(v->precision>=0&&v->precision<=5&&v->value>=-1000&&v->value<=1000&&v->hex<=255&&v->bound<=CAP,"fixture_bounds");
  reference_text(v,text);
  REF(strcmp(text,v->expected)==0&&strlen(text)<CAP);
  unsigned char dest[SLOTS];memset(dest,0x55,sizeof dest);dest[0]=dest[SLOTS-1]=0x77;
  if(v->bound){size_t len=strlen(text),written=len<v->bound-1?len:v->bound-1;memcpy(dest+1,text,written);dest[written+1]=0;}
  int ok=1;for(size_t j=0;j<SLOTS;++j)if(dest[j]!=expected_byte(v,j))ok=0;
  REF(ok);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostBoundedFormatExecuted\":false,",assertions);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedDirect\":36,\"expectedVariadic\":36,\"expectedReturnChecks\":72,\"expectedFieldChecks\":1296,\"expectedZeroCapacity\":12,\"expectedOneCapacity\":12,\"expectedTruncated\":24,\"expectedExactCapacity\":12,\"expectedSpareCapacity\":12,\"expectedTerminatorChecks\":60,\"expectedInputChecks\":72,\"expectedPeerChecks\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int direct=0,variadic=0,returns=0,fields=0,zero=0,one=0,truncated=0,exact=0,room=0,terminators=0,inputs=0,peers=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];direct+=p->direct;variadic+=p->variadic;returns+=p->returns;fields+=p->fields;zero+=p->zero;one+=p->one;truncated+=p->truncated;exact+=p->exact;room+=p->room;terminators+=p->terminators;inputs+=p->inputs;peers+=p->peers;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(direct==36&&variadic==36&&returns==72&&fields==1296&&zero==12&&one==12&&truncated==24&&exact==12&&room==12&&terminators==60&&inputs==72&&peers==72&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_bounded_format\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"direct\":%d,\"variadic\":%d,\"returnChecks\":%d,\"fieldChecks\":%d,\"zeroCapacity\":%d,\"oneCapacity\":%d,\"truncated\":%d,\"exactCapacity\":%d,\"spareCapacity\":%d,\"terminatorChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",direct,variadic,returns,fields,zero,one,truncated,exact,room,terminators,inputs,peers,waits,serial,identities);
 puts("\"hostBoundedFormatVerified\":true,\"untruncatedReturnVerified\":true,\"precisionAndNumericFormattingVerified\":true,\"zeroAndOneCapacityVerified\":true,\"truncationAndTerminationVerified\":true,\"exactAndSpareCapacityVerified\":true,\"guardedTailVerified\":true,\"ownedSourcesPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidBoundedFormatExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidFormatTested\":false,\"invalidPointersTested\":false,\"overlappingInputOutputTested\":false,\"localeMutationTested\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_bounded_format_oracle_pass\"}\n");
 return 0;
}
