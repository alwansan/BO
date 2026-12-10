#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
enum { N=5, WIDTH=2 };
typedef struct Work Work;
typedef struct { Work *owner; unsigned code; } Handler;
struct Work {
    unsigned mode,seed,state,trace[WIDTH],calls,pushes,pops,returned,exit_called,identity_checks,error;
    pthread_t parent,worker;
    Handler outer,inner;
};
static const unsigned seeds[N]={11,17,23,29,31};
static const unsigned expected_trace[N][WIDTH]={{0,0},{2,0},{1,0},{2,1},{2,1}};
static const unsigned expected_calls[N]={0,1,1,2,2};
static const unsigned expected_states[N]={11,529,714,27932,29854};
static void cleanup(void *arg){
    Handler *h=arg;Work *w=h->owner;
    if(w->calls>=WIDTH||!pthread_equal(pthread_self(),w->worker)||pthread_equal(pthread_self(),w->parent)){
        w->error=1;return;
    }
    w->identity_checks++;
    w->trace[w->calls++]=h->code;
    w->state=w->state*31+h->code;
}
static void *worker(void *arg){
    Work *w=arg;
    w->worker=pthread_self();
    if(pthread_equal(w->worker,w->parent)){w->error=1;return w;}
    pthread_cleanup_push(cleanup,&w->outer);
    w->pushes++;
    pthread_cleanup_push(cleanup,&w->inner);
    w->pushes++;
    if(w->mode==4){w->exit_called=1;pthread_exit(w);}
    pthread_cleanup_pop((w->mode&1)!=0);
    w->pops++;
    pthread_cleanup_pop((w->mode&2)!=0);
    w->pops++;
    w->returned=1;
    return w;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void traces(const Work *w){
    printf("[");for(unsigned g=0;g<N;g++){if(g)printf(",");vec(w?w[g].trace:expected_trace[g],WIDTH);}printf("]");
}
static int fixture(void){
    unsigned assertions=0,total=0,pops=0,executed=0,skipped=0,exits=0,returns=0;
    int match=1;
    for(unsigned g=0;g<N;g++){
        unsigned trace[WIDTH]={0},n=0,v=seeds[g];
        if(g==4){trace[n++]=2;trace[n++]=1;exits++;}
        else{
            if(g&1){trace[n++]=2;executed++;}else skipped++;
            if(g&2){trace[n++]=1;executed++;}else skipped++;
            pops+=2;returns++;
        }
        for(unsigned i=0;i<n;i++)v=v*31+trace[i];
        if(memcmp(trace,expected_trace[g],sizeof trace)||n!=expected_calls[g]||v!=expected_states[g])match=0;
        total+=n;
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(N==5);CHECK(WIDTH==2);CHECK(match);CHECK(total==6);CHECK(pops==8);
    CHECK(executed==4);CHECK(skipped==4);CHECK(exits==1);CHECK(returns==4);
    CHECK(N*WIDTH==10);CHECK(expected_states[0]==seeds[0]);CHECK(expected_trace[3][0]==2&&expected_trace[4][1]==1);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadCleanupExecuted\":false,\"expectedSeeds\":",assertions);
    vec(seeds,N);printf(",\"expectedTrace\":");traces(NULL);printf(",\"expectedCalls\":");vec(expected_calls,N);
    printf(",\"expectedFinalStates\":");vec(expected_states,N);
    printf(",\"expectedCreates\":5,\"expectedJoins\":5,\"expectedPushes\":10,\"expectedPops\":8,\"expectedExecutedPops\":4,\"expectedSkippedPops\":4,\"expectedExplicitExits\":1,\"expectedNormalReturns\":4,\"expectedHandlerCalls\":6,\"expectedHandlerIdentityChecks\":6}\n");
    return 0;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostPthreadCleanupVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_cleanup_blocked\"}\n",s);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*revision=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!valid_env(run,0)||!valid_env(revision,1))return fail("host_scope");
    Work work[N]={0};unsigned creates=0,joins=0,pushes=0,pops=0,executed_pops=0,skipped_pops=0,exits=0,returns=0,calls=0,identities=0;
    unsigned observed_seeds[N],observed_calls[N],observed_states[N],observed_pops[N],observed_returns[N],observed_exits[N];
    for(unsigned g=0;g<N;g++){
        Work *w=&work[g];w->mode=g;w->seed=seeds[g];w->state=w->seed;w->parent=pthread_self();
        w->outer=(Handler){w,1};w->inner=(Handler){w,2};
        pthread_t t;void *ret=NULL;
        if(pthread_create(&t,NULL,worker,w)!=0)return fail("create");
        creates++;
        if(pthread_join(t,&ret)!=0)return fail("join");
        joins++;
        if(ret!=w||w->error||w->pushes!=2||w->pops!=(g==4?0u:2u)||w->returned!=(g!=4)||w->exit_called!=(g==4)||
           w->calls!=expected_calls[g]||w->identity_checks!=w->calls||w->state!=expected_states[g]||
           memcmp(w->trace,expected_trace[g],sizeof w->trace)!=0)return fail("handler_oracle");
        pushes+=w->pushes;pops+=w->pops;exits+=w->exit_called;returns+=w->returned;calls+=w->calls;identities+=w->identity_checks;
        if(g!=4){executed_pops+=w->calls;skipped_pops+=w->pops-w->calls;}
        observed_seeds[g]=w->seed;observed_calls[g]=w->calls;observed_states[g]=w->state;observed_pops[g]=w->pops;observed_returns[g]=w->returned;observed_exits[g]=w->exit_called;
    }
    if(creates!=5||joins!=5||pushes!=10||pops!=8||executed_pops!=4||skipped_pops!=4||exits!=1||returns!=4||calls!=6||identities!=6)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_cleanup\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedSeeds\":");vec(observed_seeds,N);printf(",\n\"observedTrace\":");traces(work);
    printf(",\n\"observedCalls\":");vec(observed_calls,N);printf(",\n\"observedFinalStates\":");vec(observed_states,N);
    printf(",\n\"observedPops\":");vec(observed_pops,N);printf(",\n\"observedReturns\":");vec(observed_returns,N);
    printf(",\n\"observedExplicitExits\":");vec(observed_exits,N);printf(",\n");
    printf("\"creates\":%u,\"joins\":%u,\"pushes\":%u,\"pops\":%u,\"executedPops\":%u,\"skippedPops\":%u,\"explicitExits\":%u,\"normalReturns\":%u,\"handlerCalls\":%u,\"handlerIdentityChecks\":%u,\n",creates,joins,pushes,pops,executed_pops,skipped_pops,exits,returns,calls,identities);
    printf("\"hostPthreadCleanupVerified\":true,\"explicitPopSelectionVerified\":true,\"nestedLifoVerified\":true,\"pthreadExitCleanupVerified\":true,\"handlerThreadIdentityVerified\":true,\"allOwnedThreadsJoined\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadCleanupExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"cancellationTested\":false,\"concurrentWorkersTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_cleanup_oracle_pass\"\n}\n");
    return 0;
}
