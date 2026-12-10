#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { PHASES=3, STEPS=4, BLOCK=0, UNBLOCK=1, SET=2 };
typedef struct { unsigned op,bits; } Op;
static const unsigned parent_masks[PHASES]={1,2,3};
static const Op plan[PHASES][STEPS]={
    {{0,2},{1,1},{2,1},{2,2}},
    {{0,1},{1,2},{2,2},{2,1}},
    {{1,1},{1,2},{0,3},{2,0}},
};
static const unsigned expected[PHASES][STEPS+1]={
    {1,3,2,1,2},
    {2,3,1,2,1},
    {3,2,0,3,0},
};
typedef struct {
    unsigned phase,rows[STEPS+1],old[STEPS],queries,old_checks,identity,ok;
    sigset_t baseline;
    pthread_t parent;
} Work;
static int selected_bits(const sigset_t *s,unsigned *out){
    int a=sigismember(s,SIGUSR1),b=sigismember(s,SIGUSR2);
    if(a<0||b<0)return 0;
    *out=(unsigned)a|((unsigned)b<<1);return 1;
}
static int make_mask(const sigset_t *base,unsigned bits,sigset_t *out){
    *out=*base;
    if((bits&1?sigaddset(out,SIGUSR1):sigdelset(out,SIGUSR1))!=0)return 0;
    if((bits&2?sigaddset(out,SIGUSR2):sigdelset(out,SIGUSR2))!=0)return 0;
    return 1;
}
static int same_mask(const sigset_t *a,const sigset_t *b){
    for(int sig=1;sig<NSIG;sig++){
        int x=sigismember(a,sig),y=sigismember(b,sig);
        if(x!=y)return 0;
    }
    return 1;
}
static int read_mask(const sigset_t *base,unsigned bits,unsigned *observed){
    sigset_t actual,wanted;
    return make_mask(base,bits,&wanted)&&pthread_sigmask(SIG_SETMASK,NULL,&actual)==0&&
           same_mask(&actual,&wanted)&&selected_bits(&actual,observed)&&*observed==bits;
}
static int no_selected_pending(void){
    sigset_t s;unsigned bits=0;
    return sigpending(&s)==0&&selected_bits(&s,&bits)&&bits==0;
}
static void print_vector(const unsigned *x,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",x[i]);printf("]");
}
static void print_plan(void){
    printf("[");
    for(unsigned g=0;g<PHASES;g++){
        printf("%s[",g?",":"");
        for(unsigned i=0;i<STEPS;i++)printf("%s[%u,%u]",i?",":"",plan[g][i].op,plan[g][i].bits);
        printf("]");
    }
    printf("]");
}
static void print_expected(int old){
    printf("[");
    for(unsigned g=0;g<PHASES;g++){if(g)printf(",");print_vector(expected[g],old?STEPS:STEPS+1);}
    printf("]");
}
static void print_observed(const Work w[PHASES],int old){
    printf("[");
    for(unsigned g=0;g<PHASES;g++){if(g)printf(",");print_vector(old?w[g].old:w[g].rows,old?STEPS:STEPS+1);}
    printf("]");
}
static int fixture(void){
    unsigned assertions=0,counts[3]={0},final_diff=0;
    int valid=1,match=1;
    for(unsigned g=0;g<PHASES;g++){
        unsigned current=parent_masks[g];
        if(current!=expected[g][0])match=0;
        for(unsigned i=0;i<STEPS;i++){
            Op q=plan[g][i];if(q.op>SET||q.bits>3){valid=0;break;}
            counts[q.op]++;
            current=q.op==BLOCK?current|q.bits:q.op==UNBLOCK?current&~q.bits:q.bits;
            if(current!=expected[g][i+1])match=0;
        }
        final_diff+=(current!=parent_masks[g]);
    }
#define CHECK(c) do{if(!(c))return 1;assertions++;}while(0)
    CHECK(PHASES==3);
    CHECK(STEPS==4);
    CHECK(parent_masks[0]==1&&parent_masks[1]==2&&parent_masks[2]==3);
    CHECK(valid);
    CHECK(match);
    CHECK(final_diff==3);
    CHECK(counts[BLOCK]==3);
    CHECK(counts[UNBLOCK]==4);
    CHECK(counts[SET]==5);
    CHECK(PHASES*STEPS==12);
    CHECK(PHASES*(STEPS+1)==15);
    CHECK(PHASES*2+1==7);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostThreadSignalMasksExecuted\":false,\"expectedParentMasks\":",assertions);print_vector(parent_masks,PHASES);
    printf(",\"expectedPlan\":");print_plan();printf(",\"expectedRows\":");print_expected(0);printf(",\"expectedOldMasks\":");print_expected(1);
    printf(",\"expectedWorkerCreates\":3,\"expectedWorkerJoins\":3,\"expectedWorkerMutations\":12,\"expectedBlockCalls\":3,\"expectedUnblockCalls\":4,\"expectedSetCalls\":5,\"expectedWorkerQueries\":15,\"expectedWorkerOldMaskChecks\":12,\"expectedParentMutations\":4,\"expectedParentOldMaskChecks\":4,\"expectedParentQueries\":7,\"expectedInheritanceChecks\":3,\"expectedParentIsolationChecks\":3,\"expectedWorkerIdentityChecks\":3}\n");
    return 0;
}
static void *worker(void *arg){
    Work *w=arg;unsigned g=w->phase;
    if(pthread_equal(pthread_self(),w->parent)||!no_selected_pending())return w;
    w->identity=1;
    unsigned current=parent_masks[g];
    if(!read_mask(&w->baseline,current,&w->rows[0]))return w;
    w->queries++;
    for(unsigned i=0;i<STEPS;i++){
        Op q=plan[g][i];sigset_t argmask,old,wanted_old;
        if(!make_mask(&w->baseline,current,&wanted_old))return w;
        int how;
        if(q.op==SET){
            if(!make_mask(&w->baseline,q.bits,&argmask))return w;
            how=SIG_SETMASK;
        }else{
            if(sigemptyset(&argmask)!=0)return w;
            if(q.bits&1)if(sigaddset(&argmask,SIGUSR1)!=0)return w;
            if(q.bits&2)if(sigaddset(&argmask,SIGUSR2)!=0)return w;
            how=q.op==BLOCK?SIG_BLOCK:SIG_UNBLOCK;
        }
        if(!no_selected_pending()||pthread_sigmask(how,&argmask,&old)!=0||
           !same_mask(&old,&wanted_old)||!selected_bits(&old,&w->old[i])||w->old[i]!=current)return w;
        w->old_checks++;
        current=q.op==BLOCK?current|q.bits:q.op==UNBLOCK?current&~q.bits:q.bits;
        if(!read_mask(&w->baseline,current,&w->rows[i+1])||current!=expected[g][i+1])return w;
        w->queries++;
    }
    w->ok=1;return w;
}
static int safe_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage){
    printf("{\"hostThreadSignalMasksVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_thread_signal_masks_blocked\"}\n",stage);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*revision=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!safe_env(run,0)||!safe_env(revision,1))return fail("host_scope");
    sigset_t baseline,previous,old,actual,target;
    if(pthread_sigmask(SIG_SETMASK,NULL,&baseline)!=0||!no_selected_pending())return fail("initial_mask");
    previous=baseline;
    Work w[PHASES]={0};unsigned parent_before[PHASES]={0},parent_after[PHASES]={0};
    unsigned created=0,joined=0,parent_sets=0,parent_old=0,parent_queries=0,inheritance=0,isolation=0,worker_queries=0,worker_old=0,identity=0;
    const char *failure=NULL;
    for(unsigned g=0;g<PHASES;g++){
        unsigned bits=parent_masks[g];
        if(!make_mask(&baseline,bits,&target)||!no_selected_pending()||
           pthread_sigmask(SIG_SETMASK,&target,&old)!=0){failure="parent_set";break;}
        parent_sets++;
        if(!same_mask(&old,&previous)){failure="parent_old_mask";break;}parent_old++;
        previous=target;
        if(!read_mask(&baseline,bits,&parent_before[g])){failure="parent_before";break;}parent_queries++;
        w[g].phase=g;w[g].baseline=baseline;w[g].parent=pthread_self();
        pthread_t t;void *ret=NULL;
        if(pthread_create(&t,NULL,worker,&w[g])!=0){failure="worker_create";break;}created++;
        if(pthread_join(t,&ret)!=0)return fail("worker_join");
        joined++;
        if(ret!=&w[g]||!w[g].ok){failure="worker_result";break;}
        inheritance++;identity+=w[g].identity;worker_queries+=w[g].queries;worker_old+=w[g].old_checks;
        if(!read_mask(&baseline,bits,&parent_after[g])){failure="parent_after";break;}parent_queries++;
        if(parent_after[g]!=parent_before[g]||w[g].rows[STEPS]==bits){failure="parent_isolation";break;}isolation++;
    }
    if(!no_selected_pending()||pthread_sigmask(SIG_SETMASK,&baseline,&old)!=0)return fail("restore_mask");
    parent_sets++;
    if(!same_mask(&old,&previous))return fail("restore_old_mask");
    parent_old++;
    if(pthread_sigmask(SIG_SETMASK,NULL,&actual)!=0||!same_mask(&actual,&baseline))return fail("restore_readback");
    parent_queries++;
    if(failure)return fail(failure);
    if(created!=3||joined!=3||parent_sets!=4||parent_old!=4||parent_queries!=7||
       inheritance!=3||isolation!=3||worker_queries!=15||worker_old!=12||identity!=3)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_signal_masks\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedParentMasks\":");print_vector(parent_before,PHASES);
    printf(",\n\"observedParentAfterMasks\":");print_vector(parent_after,PHASES);
    printf(",\n\"observedPlan\":");print_plan();printf(",\n\"observedRows\":");print_observed(w,0);
    printf(",\n\"observedOldMasks\":");print_observed(w,1);printf(",\n");
    printf("\"workerCreates\":%u,\"workerJoins\":%u,\"workerMutations\":%u,\"blockCalls\":3,\"unblockCalls\":4,\"setCalls\":5,\"workerQueries\":%u,\"workerOldMaskChecks\":%u,\n",created,joined,worker_old,worker_queries,worker_old);
    printf("\"parentMutations\":%u,\"parentOldMaskChecks\":%u,\"parentQueries\":%u,\"inheritanceChecks\":%u,\"parentIsolationChecks\":%u,\"workerIdentityChecks\":%u,\n",parent_sets,parent_old,parent_queries,inheritance,isolation,identity);
    printf("\"hostThreadSignalMasksVerified\":true,\"inheritanceVerified\":true,\"workerMaskIsolationVerified\":true,\"oldMasksVerified\":true,\"unrelatedMaskBitsPreservedVerified\":true,\"originalParentMaskRestoredVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidThreadSignalMasksExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"signalsSent\":false,\"signalDeliveryTested\":false,\"concurrentWorkerMutationsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"fullOriginalMaskRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_signal_masks_oracle_pass\"\n}\n");
    return 0;
}
