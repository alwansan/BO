#define _GNU_SOURCE
#include <pthread.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, BUF=40, SCALE=16 };
struct lab_float_fixture { const char *text; int scaled,end,negative; };
/* Each number is exactly representable. Last character is an ordinary delimiter. */
static const struct lab_float_fixture cases[CASES]={
 {"  +12.5;",200,7,0},
 {"-0.125!",-2,6,1},
 {"0x1.8p+3,",192,8,0},
 {"-0x1.4p-2|",-5,9,1},
 {"-0.0?",0,4,1},
 {"2.5e2/",4000,5,0}
};
struct lab_float_role {
 int index; pthread_t self;
 int order[PHASES][CASES],scaled[PHASES][CASES],ends[PHASES][CASES],negative[PHASES][CASES];
 int locales,parses,value_checks,end_checks,sign_checks,input_checks,preservation_checks,frees,waits,serial,identities;
};
static struct lab_float_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_float_parse_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int j){return (r+2*g+(g==0?j:CASES-1-j))%CASES;}
static void rendezvous(struct lab_float_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_float_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  char input[CASES][BUF],saved[CASES][BUF];
  locale_t loc=newlocale(LC_NUMERIC_MASK,"C",(locale_t)0);
  ck(loc!=(locale_t)0,"numeric_locale");++p->locales;
  for(int k=0;k<CASES;++k){
   ck(strlen(cases[k].text)<BUF,"fixture_length");
   memset(input[k],0x5a,BUF);strcpy(input[k],cases[k].text);
  }
  memcpy(saved,input,sizeof input);
  rendezvous(p);
  for(int j=0;j<CASES;++j){
   int k=choose(p->index,g,j);const struct lab_float_fixture *f=&cases[k];
   char *end=NULL;double v=strtod_l(input[k],&end,loc);++p->parses;
   ck(v==(double)f->scaled/SCALE,"exact_dyadic_value");++p->value_checks;
   int neg=signbit(v)?1:0;ck(neg==f->negative,"sign_including_negative_zero");++p->sign_checks;
   ck(end==input[k]+f->end&&*end==f->text[f->end]&&end[1]=='\0',"end_pointer_and_delimiter");++p->end_checks;
   ck(memcmp(input[k],saved[k],BUF)==0,"input_unchanged");++p->input_checks;
   p->order[g][j]=k;p->scaled[g][j]=(int)(v*SCALE);
   p->ends[g][j]=(int)(end-input[k]);p->negative[g][j]=neg;
  }
  rendezvous(p);
  for(int k=0;k<CASES;++k){ck(memcmp(input[k],saved[k],BUF)==0,"all_owned_inputs_preserved");++p->preservation_checks;}
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
  freelocale(loc);++p->frees;
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int field){
 const char *names[]={"Order","ScaledValue","End","Negative"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[field]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int j=0;j<CASES;++j){
    int k=choose(r,g,j),v;
    if(observed){const struct lab_float_role *p=&roles[r];v=field==0?p->order[g][j]:field==1?p->scaled[g][j]:field==2?p->ends[g][j]:p->negative[g][j];}
    else v=field==0?k:field==1?cases[k].scaled:field==2?cases[k].end:cases[k].negative;
    printf("%s%d",j?",":"",v);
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
 REF(cases[0].scaled==200&&cases[0].end==7&&cases[0].negative==0);
 REF(cases[1].scaled==-2&&cases[1].end==6&&cases[1].negative==1);
 REF(cases[2].scaled==192&&cases[2].end==8&&cases[2].negative==0);
 REF(cases[3].scaled==-5&&cases[3].end==9&&cases[3].negative==1);
 REF(cases[4].scaled==0&&cases[4].end==4&&cases[4].negative==1);
 REF(cases[5].scaled==4000&&cases[5].end==5&&cases[5].negative==0);
 REF(strlen(cases[0].text)==8&&strlen(cases[1].text)==7);
 REF(strlen(cases[2].text)==9&&strlen(cases[3].text)==10);
 REF(strlen(cases[4].text)==5&&strlen(cases[5].text)==6);
 REF(choose(0,0,0)==0&&choose(0,1,0)==1&&choose(0,1,5)==2);
 REF(ROLES*PHASES*CASES==36&&ROLES*PHASES==6);
 REF(ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatParseExecuted\":false,",n);
 for(int f=0;f<4;++f)print_rows(0,f);
 puts("\"scale\":16,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedLocales\":6,\"expectedParses\":36,\"expectedValueChecks\":36,\"expectedEndChecks\":36,\"expectedSignChecks\":36,\"expectedInputChecks\":36,\"expectedPreservationChecks\":36,\"expectedFrees\":6,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_float_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_float_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(locales);ADD(parses);ADD(value_checks);ADD(end_checks);ADD(sign_checks);ADD(input_checks);ADD(preservation_checks);ADD(frees);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.locales==6&&t.frees==6&&t.parses==36&&t.value_checks==36&&t.end_checks==36&&t.sign_checks==36&&t.input_checks==36&&t.preservation_checks==36,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_parse\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 for(int f=0;f<4;++f){print_rows(1,f);putchar('\n');}
 printf("\"scale\":16,\"creates\":%d,\"joins\":%d,\"locales\":%d,\"parses\":%d,\"valueChecks\":%d,\"endChecks\":%d,\"signChecks\":%d,\"inputChecks\":%d,\"preservationChecks\":%d,\"frees\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.locales,t.parses,t.value_checks,t.end_checks,t.sign_checks,t.input_checks,t.preservation_checks,t.frees,t.waits,t.serial,t.identities,destroys);
 puts("\"hostFloatParseVerified\":true,\"ownedNumericLocalesVerified\":true,\"decimalAndHexVerified\":true,\"exactValuesVerified\":true,\"endPointersVerified\":true,\"signedZeroVerified\":true,\"ownedInputsPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatParseExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidInputTested\":false,\"rangeErrorsTested\":false,\"inexactRoundingTested\":false,\"nonCLocaleTested\":false,\"globalLocaleMutationUsed\":false,\"floatingEnvironmentChanged\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_parse_oracle_pass\"\n}");
 return 0;
}
