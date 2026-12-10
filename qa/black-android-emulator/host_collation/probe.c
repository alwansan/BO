#define _GNU_SOURCE
#include <pthread.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, BUF=12 };
static const char *fixtures[CASES]={"","A-2","A-10","A","a","a0"};
static const int ranks[CASES]={0,3,2,1,4,5};
static size_t (*volatile transform)(char *,const char *,size_t,locale_t)=strxfrm_l;
static int (*volatile collate)(const char *,const char *,locale_t)=strcoll_l;
struct lab_collation_role {
 int index; pthread_t self;
 int order[PHASES][CASES],length[PHASES][CASES];
 int signs[PHASES][CASES][CASES],key_signs[PHASES][CASES][CASES];
 char keys[PHASES][CASES][BUF];
 int locales,frees,queries,transforms,length_checks,key_checks,guard_checks,collations,key_comparisons,sign_checks,input_checks,preservation_checks,waits,serial,identities;
};
static struct lab_collation_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_collation_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int sign_of(int x){return (x>0)-(x<0);}
static int choose(int r,int g,int j){return (r+2*g+(g==0?j:CASES-1-j))%CASES;}
static int ref_compare(const char *a,const char *b){
 while(*a&&*a==*b){++a;++b;}
 return sign_of((unsigned char)*a-(unsigned char)*b);
}
static void rendezvous(struct lab_collation_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_collation_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  locale_t loc=newlocale(LC_COLLATE_MASK,"C",(locale_t)0);
  ck(loc!=(locale_t)0,"owned_c_locale");++p->locales;
  char in[CASES][BUF],saved[CASES][BUF],key[CASES][BUF],key_saved[CASES][BUF];
  memset(in,0x5a,sizeof in);memset(key,0x5a,sizeof key);
  for(int j=0;j<CASES;++j){
   int f=choose(p->index,g,j);p->order[g][j]=f;
   size_t len=strlen(fixtures[f]);ck(len+2<BUF,"fixture_length");
   memcpy(in[j]+1,fixtures[f],len+1);
  }
  memcpy(saved,in,sizeof in);
  rendezvous(p);
  for(int j=0;j<CASES;++j){
   int f=p->order[g][j];size_t len=strlen(fixtures[f]);
   char query[BUF],qsave[BUF];memset(query,0x5a,sizeof query);memcpy(qsave,query,sizeof query);
   size_t need=transform(query+1,in[j]+1,0,loc);++p->queries;
   ck(need==len,"zero_capacity_length");++p->length_checks;
   ck(memcmp(query,qsave,sizeof query)==0,"zero_capacity_unchanged");++p->guard_checks;
   size_t got=transform(key[j]+1,in[j]+1,need+1,loc);++p->transforms;
   ck(got==need,"exact_capacity_length");++p->length_checks;
   ck(memcmp(key[j]+1,fixtures[f],len+1)==0,"exact_c_locale_key");++p->key_checks;
   ck(key[j][0]==0x5a,"left_guard");
   for(size_t i=len+2;i<BUF;++i)ck(key[j][i]==0x5a,"right_guard");
   ++p->guard_checks;
   ck(memcmp(in[j],saved[j],BUF)==0,"source_preserved");++p->input_checks;
   p->length[g][j]=(int)got;memcpy(p->keys[g][j],key[j]+1,len+1);
  }
  memcpy(key_saved,key,sizeof key);
  for(int j=0;j<CASES;++j)for(int k=0;k<CASES;++k){
   int f=p->order[g][j],h=p->order[g][k],want=sign_of(ranks[f]-ranks[h]);
   int a=sign_of(collate(in[j]+1,in[k]+1,loc));++p->collations;
   int b=sign_of(strcmp(key[j]+1,key[k]+1));++p->key_comparisons;
   ck(a==want&&b==want&&a==b,"pairwise_order");++p->sign_checks;
   p->signs[g][j][k]=a;p->key_signs[g][j][k]=b;
  }
  rendezvous(p);
  ck(memcmp(in,saved,sizeof in)==0,"all_sources_preserved");++p->preservation_checks;
  ck(memcmp(key,key_saved,sizeof key)==0,"all_keys_preserved");++p->preservation_checks;
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
  freelocale(loc);++p->frees;
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 const char *names[]={"Order","Length","Key","Collation","KeyComparison"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[type]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int j=0;j<CASES;++j){
    int f=choose(r,g,j);if(j)putchar(',');
    if(type==0)printf("%d",observed?roles[r].order[g][j]:f);
    else if(type==1)printf("%d",observed?roles[r].length[g][j]:(int)strlen(fixtures[f]));
    else if(type==2)printf("\"%s\"",observed?roles[r].keys[g][j]:fixtures[f]);
    else{
     putchar('[');
     for(int k=0;k<CASES;++k){
      int v=observed?(type==3?roles[r].signs[g][j][k]:roles[r].key_signs[g][j][k]):sign_of(ranks[f]-ranks[choose(r,g,k)]);
      printf("%s%d",k?",":"",v);
     }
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
  int ok=1;for(int k=0;k<CASES;++k)if(ref_compare(fixtures[f],fixtures[k])!=sign_of(ranks[f]-ranks[k]))ok=0;
  REF(ok);
 }
 REF(strlen(fixtures[0])==0&&strlen(fixtures[2])==4);
 REF(ref_compare("A","A-10")==-1);
 REF(ref_compare("A-10","A-2")==-1);
 REF(ref_compare("A","a")==-1&&ref_compare("a","a0")==-1);
 REF(choose(0,0,0)==0&&choose(0,1,0)==1&&choose(0,1,5)==2);
 REF(ROLES*PHASES*CASES==36&&ROLES*PHASES*CASES*CASES==216&&ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostCollationExecuted\":false,",n);
 for(int t=0;t<5;++t)print_rows(0,t);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedLocales\":6,\"expectedFrees\":6,\"expectedQueries\":36,\"expectedTransforms\":36,\"expectedLengthChecks\":72,\"expectedKeyChecks\":36,\"expectedGuardChecks\":72,\"expectedCollations\":216,\"expectedKeyComparisons\":216,\"expectedSignChecks\":216,\"expectedInputChecks\":36,\"expectedPreservationChecks\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_collation_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_collation_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(locales);ADD(frees);ADD(queries);ADD(transforms);ADD(length_checks);ADD(key_checks);ADD(guard_checks);ADD(collations);ADD(key_comparisons);ADD(sign_checks);ADD(input_checks);ADD(preservation_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.locales==6&&t.frees==6&&t.queries==36&&t.transforms==36&&t.length_checks==72&&t.key_checks==36&&t.guard_checks==72&&t.collations==216&&t.key_comparisons==216&&t.sign_checks==216&&t.input_checks==36&&t.preservation_checks==12,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_collation\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 for(int t0=0;t0<5;++t0){print_rows(1,t0);putchar('\n');}
 printf("\"creates\":%d,\"joins\":%d,\"locales\":%d,\"frees\":%d,\"queries\":%d,\"transforms\":%d,\"lengthChecks\":%d,\"keyChecks\":%d,\"guardChecks\":%d,\"collations\":%d,\"keyComparisons\":%d,\"signChecks\":%d,\"inputChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.locales,t.frees,t.queries,t.transforms,t.length_checks,t.key_checks,t.guard_checks,t.collations,t.key_comparisons,t.sign_checks,t.input_checks,t.preservation_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostCollationVerified\":true,\"ownedLocalesVerified\":true,\"zeroCapacityLengthVerified\":true,\"exactCapacityKeysVerified\":true,\"pairwiseOrderingVerified\":true,\"keyOrderingEquivalentVerified\":true,\"ownedInputsPreserved\":true,\"ownedKeysPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidCollationExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nonCLocaleTested\":false,\"invalidPointerTested\":false,\"shortNonzeroCapacityTested\":false,\"globalLocaleMutationUsed\":false,\"sharedBufferMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_collation_oracle_pass\"\n}");
 return 0;
}
