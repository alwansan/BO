#define _GNU_SOURCE
#include <pthread.h>
#include <locale.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, FORMATS=2, FIXTURES=3, FIELDS=6, TEXT=19, CAP=20, BUF=24 };
static const char *formats[FORMATS]={"%Y-%m-%dT%H:%M:%S","%d/%m/%Y %H:%M:%S"};
static const char *inputs[FIXTURES][FORMATS]={
 {"2000-02-29T03:04:05#","29/02/2000 03:04:05#"},
 {"2038-01-19T03:14:07#","19/01/2038 03:14:07#"},
 {"1969-12-31T23:59:58#","31/12/1969 23:59:58#"}
};
static const int fields[FIXTURES][FIELDS]={{2000,2,29,3,4,5},{2038,1,19,3,14,7},{1969,12,31,23,59,58}};
struct lab_calendar_role {
 int index; pthread_t self;
 int chosen[PHASES][FORMATS],civil[PHASES][FORMATS][FIELDS],ends[PHASES][FORMATS];
 char output[PHASES][FORMATS][CAP];
 int locales,parses,formats,field_checks,end_checks,format_checks,input_checks,guard_checks,preservation_checks,frees,waits,serial,identities;
};
static struct lab_calendar_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_calendar_text_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int d){return (r+g+d)%FIXTURES;}
static void rendezvous(struct lab_calendar_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_calendar_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  locale_t loc=newlocale(LC_TIME_MASK,"C",(locale_t)0);
  ck(loc!=(locale_t)0,"time_locale");++p->locales;
  char in[FORMATS][BUF],saved[FORMATS][BUF],out[FORMATS][BUF],prior[BUF];
  memset(in,0x5a,sizeof in);memset(out,0x5a,sizeof out);
  for(int d=0;d<FORMATS;++d){
   int f=choose(p->index,g,d);p->chosen[g][d]=f;
   ck(strlen(inputs[f][d])==TEXT+1,"fixture_length");
   memcpy(in[d]+1,inputs[f][d],TEXT+2);
  }
  memcpy(saved,in,sizeof in);
  rendezvous(p);
  for(int d=0;d<FORMATS;++d){
   int f=p->chosen[g][d];
   struct tm parsed={0};parsed.tm_isdst=-1;
   char *end=strptime_l(in[d]+1,formats[d],&parsed,loc);++p->parses;
   ck(end==in[d]+1+TEXT&&*end=='#'&&end[1]=='\0',"exact_end");++p->end_checks;
   p->ends[g][d]=(int)(end-(in[d]+1));
   int actual[FIELDS]={parsed.tm_year+1900,parsed.tm_mon+1,parsed.tm_mday,parsed.tm_hour,parsed.tm_min,parsed.tm_sec};
   for(int k=0;k<FIELDS;++k){
    ck(actual[k]==fields[f][k],"civil_field");++p->field_checks;p->civil[g][d][k]=actual[k];
   }
   size_t len=strftime_l(out[d]+1,CAP,formats[d],&parsed,loc);++p->formats;
   ck(len==TEXT&&memcmp(out[d]+1,inputs[f][d],TEXT)==0&&out[d][CAP]=='\0',"exact_format");++p->format_checks;
   ck(out[d][0]==0x5a&&out[d][CAP+1]==0x5a&&out[d][CAP+2]==0x5a&&out[d][CAP+3]==0x5a,"output_guard");++p->guard_checks;
   ck(memcmp(in[d],saved[d],BUF)==0,"input_preserved");++p->input_checks;
   memcpy(p->output[g][d],out[d]+1,CAP);
   if(d==0)memcpy(prior,out[0],BUF);
   else{ck(memcmp(prior,out[0],BUF)==0,"prior_format_preserved");++p->preservation_checks;}
  }
  rendezvous(p);
  ck(memcmp(in,saved,sizeof in)==0,"all_inputs_preserved");++p->preservation_checks;
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
  freelocale(loc);++p->frees;
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 const char *names[]={"Fixture","Civil","End","Text"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[type]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int d=0;d<FORMATS;++d){
    int f=choose(r,g,d);if(d)putchar(',');
    if(type==0)printf("%d",observed?roles[r].chosen[g][d]:f);
    else if(type==1){
     putchar('[');for(int k=0;k<FIELDS;++k)printf("%s%d",k?",":"",observed?roles[r].civil[g][d][k]:fields[f][k]);putchar(']');
    }else if(type==2)printf("%d",observed?roles[r].ends[g][d]:TEXT);
    else printf("\"%.*s\"",TEXT,observed?roles[r].output[g][d]:inputs[f][d]);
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
 REF(fields[0][0]==2000&&fields[0][1]==2&&fields[0][2]==29);
 REF(fields[1][0]==2038&&fields[1][1]==1&&fields[1][2]==19);
 REF(fields[2][0]==1969&&fields[2][1]==12&&fields[2][2]==31);
 REF(fields[0][3]==3&&fields[0][4]==4&&fields[0][5]==5);
 REF(fields[1][3]==3&&fields[1][4]==14&&fields[1][5]==7);
 REF(fields[2][3]==23&&fields[2][4]==59&&fields[2][5]==58);
 REF(strlen(inputs[0][0])==TEXT+1&&strlen(inputs[0][1])==TEXT+1);
 REF(strlen(inputs[1][0])==TEXT+1&&strlen(inputs[1][1])==TEXT+1);
 REF(strlen(inputs[2][0])==TEXT+1&&strlen(inputs[2][1])==TEXT+1);
 REF(choose(0,0,0)==0&&choose(2,1,1)==1);
 REF(ROLES*PHASES*FORMATS==12&&ROLES*PHASES*FORMATS*FIELDS==72);
 REF(CAP==TEXT+1&&BUF==CAP+4&&ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostCalendarTextExecuted\":false,",n);
 for(int t=0;t<4;++t)print_rows(0,t);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedLocales\":6,\"expectedParses\":12,\"expectedFormats\":12,\"expectedFieldChecks\":72,\"expectedEndChecks\":12,\"expectedFormatChecks\":12,\"expectedInputChecks\":12,\"expectedGuardChecks\":12,\"expectedPreservationChecks\":12,\"expectedFrees\":6,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_calendar_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_calendar_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(locales);ADD(parses);ADD(formats);ADD(field_checks);ADD(end_checks);ADD(format_checks);ADD(input_checks);ADD(guard_checks);ADD(preservation_checks);ADD(frees);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.locales==6&&t.frees==6&&t.parses==12&&t.formats==12&&t.field_checks==72&&t.end_checks==12&&t.format_checks==12&&t.input_checks==12&&t.guard_checks==12&&t.preservation_checks==12,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_calendar_text\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 for(int f=0;f<4;++f){print_rows(1,f);putchar('\n');}
 printf("\"creates\":%d,\"joins\":%d,\"locales\":%d,\"parses\":%d,\"formats\":%d,\"fieldChecks\":%d,\"endChecks\":%d,\"formatChecks\":%d,\"inputChecks\":%d,\"guardChecks\":%d,\"preservationChecks\":%d,\"frees\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.locales,t.parses,t.formats,t.field_checks,t.end_checks,t.format_checks,t.input_checks,t.guard_checks,t.preservation_checks,t.frees,t.waits,t.serial,t.identities,destroys);
 puts("\"hostCalendarTextVerified\":true,\"ownedTimeLocalesVerified\":true,\"civilFieldsVerified\":true,\"unconsumedDelimiterVerified\":true,\"exactFormatVerified\":true,\"ownedInputsPreserved\":true,\"priorOutputPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidCalendarTextExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidDateTested\":false,\"shortBufferTested\":false,\"nonCLocaleTested\":false,\"globalLocaleMutationUsed\":false,\"timezoneMutationUsed\":false,\"epochConversionUsed\":false,\"currentClockRead\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_calendar_text_oracle_pass\"\n}");
 return 0;
}
