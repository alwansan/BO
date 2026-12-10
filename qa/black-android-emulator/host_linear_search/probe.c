#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, TABLES=2, OPS=8, CAP=5, SLOTS=7 };
struct item { int key,payload; };
struct table { struct item slot[SLOTS]; size_t count; };
static const int want_offset[OPS]={1,-1,3,1,4,3,4,-1};
static const int want_count[OPS]={3,3,4,4,5,5,5,5};
struct lab_linear_role {
 int index; pthread_t self;
 int offsets[PHASES][TABLES][OPS],counts[PHASES][TABLES][OPS];
 struct item final[PHASES][TABLES][SLOTS];
 int finds,searches,inserts,duplicates,found,absent,return_checks,count_checks,field_checks,guard_checks,peer_checks,request_checks,waits,serial,identities;
};
static struct lab_linear_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_linear_search_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int cmp(const void *a,const void *b){
 const struct item *x=a,*y=b;return (x->key>y->key)-(x->key<y->key);
}
static int base(int r,int g,int b){return 1000+100*r+20*g+10*b;}
static int first_key(int b){return b==0?20:40;}
static int second_key(int b){return b==0?40:20;}
static int inserting(int op){return op==2||op==3||op==4||op==5;}
static struct item request(int r,int g,int b,int op){
 const int keys[OPS]={30,first_key(b),first_key(b),30,second_key(b),first_key(b),second_key(b),60};
 int payload=op==2?base(r,g,b)+4:op==4?base(r,g,b)+5:-100-op;
 return (struct item){keys[op],payload};
}
static void seed(struct table *t,int r,int g,int b){
 int v=base(r,g,b);
 t->count=3;
 t->slot[0]=(struct item){-900,v-1};
 t->slot[1]=(struct item){10,v+1};
 t->slot[2]=(struct item){30,v+2};
 t->slot[3]=(struct item){50,v+3};
 t->slot[4]=(struct item){-700,v-4};
 t->slot[5]=(struct item){-701,v-5};
 t->slot[6]=(struct item){-901,v-2};
}
static int same(struct item a,struct item b){return a.key==b.key&&a.payload==b.payload;}
static int same_table(const struct table *a,const struct table *b){
 if(a->count!=b->count)return 0;
 for(int i=0;i<SLOTS;++i)if(!same(a->slot[i],b->slot[i]))return 0;
 return 1;
}
/* Model uses fixed expected append slots, not target API or comparator. */
static void expected_after(struct table *t,int r,int g,int b,int op){
 if(op==2)t->slot[4]=(struct item){first_key(b),base(r,g,b)+4};
 if(op==4)t->slot[5]=(struct item){second_key(b),base(r,g,b)+5};
 t->count=(size_t)want_count[op];
}
static void rendezvous(struct lab_linear_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_linear_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct table actual[TABLES],expected[TABLES];
  for(int b=0;b<TABLES;++b){seed(&actual[b],p->index,g,b);seed(&expected[b],p->index,g,b);}
  rendezvous(p);
  for(int op=0;op<OPS;++op)for(int b=0;b<TABLES;++b){
   struct table *a=&actual[b],peer=actual[1-b];
   struct item q=request(p->index,g,b,op),saved=q;
   struct item *ret;
   ck(a->count<=CAP,"valid_count");
   if(inserting(op)){
    if(op==2||op==4)ck(a->count<CAP,"available_append_capacity");
    ret=lsearch(&q,a->slot+1,&a->count,sizeof q,cmp);++p->searches;
    if(op==2||op==4)++p->inserts;else ++p->duplicates;
   }else{
    ret=lfind(&q,a->slot+1,&a->count,sizeof q,cmp);++p->finds;
    if(ret)++p->found;else ++p->absent;
   }
   int want=want_offset[op];
   ck(ret==(want<0?NULL:a->slot+1+want),"exact_return_slot");++p->return_checks;
   ck(a->count==(size_t)want_count[op],"exact_count");++p->count_checks;
   expected_after(&expected[b],p->index,g,b,op);
   for(int i=0;i<SLOTS;++i){
    ck(a->slot[i].key==expected[b].slot[i].key,"key_preserved");++p->field_checks;
    ck(a->slot[i].payload==expected[b].slot[i].payload,"payload_preserved");++p->field_checks;
   }
   ck(same(a->slot[0],expected[b].slot[0])&&same(a->slot[6],expected[b].slot[6]),"guards");++p->guard_checks;
   ck(same(q,saved),"request_preserved");++p->request_checks;
   ck(same_table(&actual[1-b],&peer),"other_table_preserved");++p->peer_checks;
   p->offsets[g][b][op]=ret?(int)(ret-(a->slot+1)):-1;
   p->counts[g][b][op]=(int)a->count;
  }
  for(int b=0;b<TABLES;++b)for(int i=0;i<SLOTS;++i)p->final[g][b][i]=actual[b].slot[i];
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 const char *names[]={"Offset","Count","Final"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[type]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int b=0;b<TABLES;++b){
    printf("%s[",b?",":"");
    if(type==2){
     struct table t;seed(&t,r,g,b);
     for(int op=0;op<OPS;++op)expected_after(&t,r,g,b,op);
     for(int i=0;i<SLOTS;++i){
      struct item v=observed?roles[r].final[g][b][i]:t.slot[i];
      printf("%s[%d,%d]",i?",":"",v.key,v.payload);
     }
    }else for(int op=0;op<OPS;++op){
     int v=type==0?(observed?roles[r].offsets[g][b][op]:want_offset[op]):(observed?roles[r].counts[g][b][op]:want_count[op]);
     printf("%s%d",op?",":"",v);
    }
    putchar(']');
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
 for(int op=0;op<OPS;++op){
  int count=3+(op>=2)+(op>=4);
  int offset=op==1||op==7?-1:op==0||op==3?1:op==2||op==5?3:4;
  REF(want_count[op]==count&&want_offset[op]==offset);
 }
 REF(first_key(0)==20&&second_key(0)==40&&first_key(1)==40&&second_key(1)==20);
 REF(request(0,0,0,2).payload==1004&&request(2,1,1,4).payload==1235);
 REF(ROLES*PHASES*TABLES*OPS==96&&ROLES*PHASES*TABLES*2==24);
 REF(ROLES*PHASES*TABLES*OPS*SLOTS*2==1344&&ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostLinearSearchExecuted\":false,",n);
 for(int t=0;t<3;++t)print_rows(0,t);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedFinds\":48,\"expectedSearches\":48,\"expectedInserts\":24,\"expectedDuplicates\":24,\"expectedFound\":24,\"expectedAbsent\":24,\"expectedReturnChecks\":96,\"expectedCountChecks\":96,\"expectedFieldChecks\":1344,\"expectedGuardChecks\":96,\"expectedPeerChecks\":96,\"expectedRequestChecks\":96,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_linear_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_linear_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(finds);ADD(searches);ADD(inserts);ADD(duplicates);ADD(found);ADD(absent);ADD(return_checks);ADD(count_checks);ADD(field_checks);ADD(guard_checks);ADD(peer_checks);ADD(request_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.finds==48&&t.searches==48&&t.inserts==24&&t.duplicates==24&&t.found==24&&t.absent==24&&t.return_checks==96&&t.count_checks==96&&t.field_checks==1344&&t.guard_checks==96&&t.peer_checks==96&&t.request_checks==96,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_linear_search\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 for(int f=0;f<3;++f){print_rows(1,f);putchar('\n');}
 printf("\"creates\":%d,\"joins\":%d,\"finds\":%d,\"searches\":%d,\"inserts\":%d,\"duplicates\":%d,\"found\":%d,\"absent\":%d,\"returnChecks\":%d,\"countChecks\":%d,\"fieldChecks\":%d,\"guardChecks\":%d,\"peerChecks\":%d,\"requestChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.finds,t.searches,t.inserts,t.duplicates,t.found,t.absent,t.return_checks,t.count_checks,t.field_checks,t.guard_checks,t.peer_checks,t.request_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostLinearSearchVerified\":true,\"presentAndAbsentFindVerified\":true,\"appendOrderVerified\":true,\"duplicatePayloadPreserved\":true,\"exactCountsAndSlotsVerified\":true,\"ownedRequestsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidLinearSearchExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointerTested\":false,\"insufficientCapacityTested\":false,\"sharedTableMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_linear_search_oracle_pass\"\n}");
 return 0;
}
