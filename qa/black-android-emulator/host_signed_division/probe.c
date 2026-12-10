#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, FAMILIES=3 };
struct sample { int n,d,q,r; long long wn,wd,wq,wr; };
static const struct sample fixtures[CASES]={
 {17,5,3,2,4294967311LL,5,858993462LL,1},
 {-17,5,-3,-2,-4294967311LL,5,-858993462LL,-1},
 {17,-5,-3,2,4294967311LL,-5,-858993462LL,1},
 {-17,-5,3,-2,-4294967311LL,-5,858993462LL,-1},
 {0,7,0,0,0,7,0,0},
 {-21,7,-3,0,-4294967320LL,8,-536870915LL,0}
};
static div_t (*volatile divide_int)(int,int)=div;
static ldiv_t (*volatile divide_long)(long,long)=ldiv;
static lldiv_t (*volatile divide_ll)(long long,long long)=lldiv;
struct role { int index; pthread_t self; int fixture[PHASES][CASES]; long long result[PHASES][CASES][FAMILIES][2];
 int calls,fields,identities_checked,remainder_checks,input_checks,waits,serial,worker_identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_signed_division_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static int remainder_ok(long long n,long long d,long long r){return llabs(r)<llabs(d)&&(r==0||((r<0)==(n<0)));}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void verify_result(struct role *p,int g,int i,int family,long long n,long long d,long long q,long long r,long long expected_q,long long expected_r){
 ck(q==expected_q&&r==expected_r,"exact_quotient_remainder");p->fields+=2;
 ck(q*d+r==n,"division_identity");++p->identities_checked;
 ck(remainder_ok(n,d,r),"remainder_sign_and_bound");++p->remainder_checks;
 p->result[g][i][family][0]=q;p->result[g][i][family][1]=r;++p->calls;
}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct sample input[CASES],saved[CASES];
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->fixture[g][i]=f;memcpy(&input[i],&fixtures[f],sizeof input[i]);}
  memcpy(saved,input,sizeof input);rendezvous(p);
  for(int i=0;i<CASES;++i){
   const struct sample *v=&input[i];
   div_t x=divide_int(v->n,v->d);
   verify_result(p,g,i,0,v->n,v->d,x.quot,x.rem,v->q,v->r);
   ldiv_t y=divide_long((long)v->wn,(long)v->wd);
   verify_result(p,g,i,1,v->wn,v->wd,y.quot,y.rem,v->wq,v->wr);
   lldiv_t z=divide_ll(v->wn,v->wd);
   verify_result(p,g,i,2,v->wn,v->wd,z.quot,z.rem,v->wq,v->wr);
   ck(memcmp(input,saved,sizeof input)==0,"owned_inputs_preserved");++p->input_checks;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->worker_identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int values){
 printf("\"%s%sRows\":[",observed?"observed":"expected",values?"Result":"Fixture");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int i=0;i<CASES;++i){if(i)putchar(',');int f=choose(r,g,i);
    if(!values){printf("%d",observed?roles[r].fixture[g][i]:f);continue;}
    const struct sample *v=&fixtures[f];putchar('[');
    for(int k=0;k<FAMILIES;++k){
     long long q=observed?roles[r].result[g][i][k][0]:(k==0?v->q:v->wq);
     long long rem=observed?roles[r].result[g][i][k][1]:(k==0?v->r:v->wr);
     printf("%s[%lld,%lld]",k?",":"",q,rem);
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int n=0;
 #define REF(x) do{ck((x),"reference");++n;}while(0)
 for(int i=0;i<CASES;++i){
  const struct sample *v=&fixtures[i];
  REF(v->d!=0&&v->n/v->d==v->q&&v->n%v->d==v->r&&v->q*v->d+v->r==v->n&&remainder_ok(v->n,v->d,v->r));
  REF(v->wd!=0&&v->wn/v->wd==v->wq&&v->wn%v->wd==v->wr&&v->wq*v->wd+v->wr==v->wn&&remainder_ok(v->wn,v->wd,v->wr));
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostSignedDivisionExecuted\":false,",n);
 rows(0,0);rows(0,1);
 puts("\"expectedCalls\":108,\"expectedFieldChecks\":216,\"expectedDivisionIdentityChecks\":108,\"expectedRemainderChecks\":108,\"expectedInputChecks\":36,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedWorkerIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0&&sizeof(int)==4&&sizeof(long)==8&&sizeof(long long)==8&&LONG_MAX>=4294967320LL,"host_scope");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=1;r<ROLES;++r)ck(pthread_join(ids[r-1],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int calls=0,fields=0,identities=0,remainders=0,inputs=0,waits=0,serial=0,worker_ids=0;
 for(int r=0;r<ROLES;++r){const struct role *p=&roles[r];calls+=p->calls;fields+=p->fields;identities+=p->identities_checked;remainders+=p->remainder_checks;inputs+=p->input_checks;waits+=p->waits;serial+=p->serial;worker_ids+=p->worker_identities;}
 ck(calls==108&&fields==216&&identities==108&&remainders==108&&inputs==36&&waits==12&&serial==4&&worker_ids==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_signed_division\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 rows(1,0);putchar('\n');rows(1,1);putchar('\n');
 printf("\"calls\":%d,\"fieldChecks\":%d,\"divisionIdentityChecks\":%d,\"remainderChecks\":%d,\"inputChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"workerIdentities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",calls,fields,identities,remainders,inputs,waits,serial,worker_ids);
 puts("\"hostSignedDivisionVerified\":true,\"signedQuotientRemainderVerified\":true,\"wideNumeratorVerified\":true,\"zeroAndExactDivisionVerified\":true,\"ownedInputsPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidSignedDivisionExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"zeroDivisorTested\":false,\"signedOverflowTested\":false,\"invalidInputsTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_signed_division_oracle_pass\"}\n");
 return 0;
}
