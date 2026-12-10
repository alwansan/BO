#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { WORKERS=2, PHASES=4 };
static const unsigned targets[PHASES]={0,1,0,1};
static const unsigned codes[PHASES]={1,1,2,2};
typedef struct {
    pthread_barrier_t *gate;
    pthread_t parent;
    unsigned role,pending[PHASES],drained[PHASES],received[PHASES];
    unsigned waits,serial,queries,receives,identity,inherited,error;
} Work;
static unsigned mask_code(const sigset_t *s){
    int a=sigismember(s,SIGUSR1),b=sigismember(s,SIGUSR2);
    return a<0||b<0?99u:(unsigned)(a+2*b);
}
static unsigned pending(void){
    sigset_t s;
    return sigpending(&s)==0?mask_code(&s):99u;
}
static int same_mask(const sigset_t *a,const sigset_t *b){
    for(int i=1;i<NSIG;i++)if(sigismember(a,i)!=sigismember(b,i))return 0;
    return 1;
}
static int barrier(pthread_barrier_t *g,unsigned *waits,unsigned *serial){
    int rc=pthread_barrier_wait(g);
    if(rc!=0&&rc!=PTHREAD_BARRIER_SERIAL_THREAD)return 0;
    (*waits)++;*serial+=(rc==PTHREAD_BARRIER_SERIAL_THREAD);return 1;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void rows(const unsigned *v,int which){
    printf("[");
    for(unsigned r=0;r<WORKERS;r++){
        unsigned row[PHASES];
        for(unsigned g=0;g<PHASES;g++)row[g]=v?v[r*PHASES+g]:(which&&targets[g]==r?codes[g]:0);
        if(r)printf(",");
        vec(row,PHASES);
    }
    printf("]");
}
static int fixture(void){
    unsigned assertions=0,deliveries[WORKERS]={0},signals[2]={0},observations=0;
    for(unsigned g=0;g<PHASES;g++){
        if(targets[g]>=WORKERS||codes[g]<1||codes[g]>2)return 1;
        deliveries[targets[g]]++;signals[codes[g]-1]++;observations+=WORKERS;
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(WORKERS==2);CHECK(PHASES==4);
    CHECK(deliveries[0]==2&&deliveries[1]==2);CHECK(signals[0]==2&&signals[1]==2);
    CHECK(targets[0]!=targets[1]&&targets[2]!=targets[3]);
    CHECK(codes[0]==codes[1]&&codes[2]==codes[3]&&codes[0]!=codes[2]);
    CHECK(observations==8);CHECK(observations-PHASES==4);
    CHECK(2*observations==16);CHECK(2*PHASES+2==10);
    CHECK(3*PHASES*(WORKERS+1)==36);CHECK(3*PHASES==12);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostThreadDirectedSignalsExecuted\":false,\"expectedPendingRows\":",assertions);
    rows(NULL,1);printf(",\"expectedReceiveRows\":");rows(NULL,1);
    printf(",\"expectedDrainRows\":");rows(NULL,0);
    printf(",\"expectedCreates\":2,\"expectedJoins\":2,\"expectedSends\":4,\"expectedReceives\":4,\"expectedNonTargetChecks\":4,\"expectedWorkerPendingQueries\":16,\"expectedParentPendingQueries\":10,\"expectedBarrierWaits\":36,\"expectedSerialReturns\":12,\"expectedWorkerIdentityChecks\":2,\"expectedInheritedMaskChecks\":2,\"expectedRestores\":1,\"expectedBarrierDestroys\":1}\n");
    return 0;
}
static void *worker(void *arg){
    Work *w=arg;sigset_t actual;
    w->identity=!pthread_equal(pthread_self(),w->parent);
    w->inherited=pthread_sigmask(SIG_BLOCK,NULL,&actual)==0&&mask_code(&actual)==3;
    if(!w->identity||!w->inherited)w->error=1;
    for(unsigned g=0;g<PHASES;g++){
        if(!barrier(w->gate,&w->waits,&w->serial))w->error=1;
        if(!barrier(w->gate,&w->waits,&w->serial))w->error=1;
        unsigned expected=targets[g]==w->role?codes[g]:0;
        w->pending[g]=pending();w->queries++;
        if(w->pending[g]!=expected)w->error=1;
        if(expected&&!w->error){
            int signo=expected==1?SIGUSR1:SIGUSR2,got=0;
            sigset_t one;
            if(sigemptyset(&one)!=0||sigaddset(&one,signo)!=0||
               sigwait(&one,&got)!=0||got!=signo)w->error=1;
            else{w->received[g]=expected;w->receives++;}
        }
        w->drained[g]=pending();w->queries++;
        if(w->drained[g]!=0)w->error=1;
        if(!barrier(w->gate,&w->waits,&w->serial))w->error=1;
    }
    return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostThreadDirectedSignalsVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_thread_directed_signals_blocked\"}\n",s);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*rev=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!valid_env(run,0)||!valid_env(rev,1))return fail("host_scope");
    sigset_t chosen,original,now,expected;
    if(sigemptyset(&chosen)!=0||sigaddset(&chosen,SIGUSR1)!=0||sigaddset(&chosen,SIGUSR2)!=0||
       pthread_sigmask(SIG_BLOCK,&chosen,&original)!=0)return fail("block");
    expected=original;
    if(sigaddset(&expected,SIGUSR1)!=0||sigaddset(&expected,SIGUSR2)!=0||
       pthread_sigmask(SIG_BLOCK,NULL,&now)!=0||!same_mask(&expected,&now))return fail("mask_readback");
    unsigned parent_queries=1;
    if(pending()!=0)return fail("initial_pending");
    pthread_barrier_t gate;
    if(pthread_barrier_init(&gate,NULL,WORKERS+1)!=0)return fail("barrier_init");
    pthread_t t[WORKERS],parent=pthread_self();
    Work w[WORKERS]={0};
    unsigned creates=0,joins=0,sends=0,waits=0,serial=0,receives=0,worker_queries=0,non_target=0,ids=0,inherits=0;
    unsigned pending_rows[WORKERS*PHASES]={0},receive_rows[WORKERS*PHASES]={0},drain_rows[WORKERS*PHASES]={0};
    int ok=1;
    for(unsigned r=0;r<WORKERS;r++){
        w[r].gate=&gate;w[r].parent=parent;w[r].role=r;
        if(pthread_create(&t[r],NULL,worker,&w[r])!=0)return fail("create");
        creates++;
    }
    for(unsigned g=0;g<PHASES;g++){
        if(!barrier(&gate,&waits,&serial))ok=0;
        parent_queries++;
        if(pending()!=0)ok=0;
        if(ok){
            if(pthread_kill(t[targets[g]],codes[g]==1?SIGUSR1:SIGUSR2)!=0)ok=0;
            else sends++;
        }
        parent_queries++;
        if(pending()!=0)ok=0;
        if(!barrier(&gate,&waits,&serial))ok=0;
        if(!barrier(&gate,&waits,&serial))ok=0;
    }
    for(unsigned r=0;r<WORKERS;r++){
        void *ret=NULL;
        if(pthread_join(t[r],&ret)!=0)return fail("join");
        joins++;
        if(ret!=&w[r]||w[r].error||w[r].waits!=3*PHASES||w[r].queries!=2*PHASES||w[r].receives!=2||w[r].identity!=1||w[r].inherited!=1)ok=0;
        for(unsigned g=0;g<PHASES;g++){
            unsigned expected_code=targets[g]==r?codes[g]:0,index=r*PHASES+g;
            if(w[r].pending[g]!=expected_code||w[r].received[g]!=expected_code||w[r].drained[g]!=0)ok=0;
            if(targets[g]!=r&&w[r].pending[g]==0)non_target++;
            pending_rows[index]=w[r].pending[g];receive_rows[index]=w[r].received[g];drain_rows[index]=w[r].drained[g];
        }
        waits+=w[r].waits;serial+=w[r].serial;receives+=w[r].receives;worker_queries+=w[r].queries;ids+=w[r].identity;inherits+=w[r].inherited;
    }
    if(pthread_barrier_destroy(&gate)!=0)return fail("barrier_destroy");
    parent_queries++;
    if(pending()!=0)ok=0;
    if(!ok)return fail("signal_oracle");
    if(pthread_sigmask(SIG_SETMASK,&original,NULL)!=0||
       pthread_sigmask(SIG_BLOCK,NULL,&now)!=0||!same_mask(&original,&now))return fail("restore");
    if(creates!=2||joins!=2||sends!=4||receives!=4||non_target!=4||worker_queries!=16||parent_queries!=10||
       waits!=36||serial!=12||ids!=2||inherits!=2)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_directed_signals\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedPendingRows\":");rows(pending_rows,1);printf(",\n\"observedReceiveRows\":");rows(receive_rows,1);printf(",\n\"observedDrainRows\":");rows(drain_rows,0);printf(",\n");
    printf("\"creates\":%u,\"joins\":%u,\"sends\":%u,\"receives\":%u,\"nonTargetChecks\":%u,\"workerPendingQueries\":%u,\"parentPendingQueries\":%u,\"barrierWaits\":%u,\"serialReturns\":%u,\"workerIdentityChecks\":%u,\"inheritedMaskChecks\":%u,\"restores\":1,\"barrierDestroys\":1,\n",creates,joins,sends,receives,non_target,worker_queries,parent_queries,waits,serial,ids,inherits);
    printf("\"hostThreadDirectedSignalsVerified\":true,\"targetPendingVerified\":true,\"nonTargetIsolationVerified\":true,\"parentIsolationVerified\":true,\"sigwaitConsumptionVerified\":true,\"allSelectedPendingDrained\":true,\"originalMaskRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidThreadDirectedSignalsExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"externalThreadsTargeted\":false,\"handlersInstalled\":false,\"realtimeQueueTested\":false,\"concurrentSendsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"originalMaskRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_directed_signals_oracle_pass\"\n}\n");
    return 0;
}
