#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { N=3, WIDTH=8 };
static const unsigned expected[N][WIDTH]={
    {1,1,1,1,1,0,0,1},
    {1,1,1,1,0,1,1,0},
    {0,0,0,1,0,1,1,0}
};
typedef struct {
    pthread_barrier_t barrier;
    pthread_t parent,worker;
    unsigned mode,row[WIDTH],stage,state_sets,type_sets,old_checks,waits,serial,identity,cleanup_identity,error;
} Work;
static int rendezvous(pthread_barrier_t *b,unsigned *waits,unsigned *serial){
    int rc=pthread_barrier_wait(b);
    if(rc!=0&&rc!=PTHREAD_BARRIER_SERIAL_THREAD)return 0;
    (*waits)++;*serial+=(rc==PTHREAD_BARRIER_SERIAL_THREAD);return 1;
}
static int state(Work *w,int target,int want_old){
    int old=-1;
    if(pthread_setcancelstate(target,&old)!=0)return 0;
    w->state_sets++;
    if(old!=want_old)return 0;
    w->old_checks++;return 1;
}
static void cleanup(void *arg){
    Work *w=arg;
    w->row[5]++;w->row[6]=w->stage;
    if(pthread_equal(pthread_self(),w->worker)&&!pthread_equal(pthread_self(),w->parent))w->cleanup_identity++;
    else w->error=1;
}
static void *worker(void *arg){
    Work *w=arg;
    w->worker=pthread_self();
    w->identity=!pthread_equal(w->worker,w->parent);
    int old=-1;
    if(pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED,&old)==0){
        w->type_sets++;
        if(old==PTHREAD_CANCEL_DEFERRED)w->old_checks++;else w->error=1;
    }else w->error=1;
    if(!state(w,w->mode==2?PTHREAD_CANCEL_ENABLE:PTHREAD_CANCEL_DISABLE,PTHREAD_CANCEL_ENABLE))w->error=1;
    else w->row[0]=(w->mode!=2);
    if(!w->identity)w->error=1;
    pthread_cleanup_push(cleanup,w);
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    if(!w->error&&w->mode!=2){
        pthread_testcancel();
        w->row[1]=1;
        if(state(w,PTHREAD_CANCEL_ENABLE,PTHREAD_CANCEL_DISABLE))w->row[2]=1;
        else w->error=1;
    }
    if(!w->error){
        w->stage=1;w->row[3]=1;
        pthread_testcancel();
        w->row[4]=1;w->stage=2;
        if(w->mode!=0)w->error=1;
    }
    pthread_cleanup_pop(0);
    w->row[7]=1;
    return w;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void rows(const unsigned *v){
    printf("[");for(unsigned g=0;g<N;g++){
        if(g)printf(",");
        vec(v?v+g*WIDTH:expected[g],WIDTH);
    }printf("]");
}
static int fixture(void){
    unsigned assertions=0,requests=0,disabled=0,entries=0,returns=0,calls=0,normal=0,sets=0;
    int match=1;
    for(unsigned g=0;g<N;g++){
        unsigned cancel=(g!=0),off=(g!=2);
        unsigned row[WIDTH]={off,off,off,1,!cancel,cancel,cancel,!cancel};
        if(memcmp(row,expected[g],sizeof row))match=0;
        requests+=cancel;disabled+=row[1];entries+=row[3];returns+=row[4];calls+=row[5];normal+=row[7];sets+=1+off;
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(N==3);CHECK(WIDTH==8);CHECK(match);CHECK(requests==2);
    CHECK(disabled==2);CHECK(entries==3);CHECK(returns==1);CHECK(calls==2);
    CHECK(normal==1);CHECK(sets==5);CHECK(sets+N==8);CHECK(4*N==12);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadDeferredCancelExecuted\":false,\"expectedRows\":",assertions);
    rows(NULL);
    printf(",\"expectedCreates\":3,\"expectedJoins\":3,\"expectedCancelRequests\":2,\"expectedCanceledJoins\":2,\"expectedNormalJoins\":1,\"expectedStateSets\":5,\"expectedTypeSets\":3,\"expectedOldChecks\":8,\"expectedDisabledTestReturns\":2,\"expectedEnabledTestEntries\":3,\"expectedEnabledTestReturns\":1,\"expectedCleanupCalls\":2,\"expectedCleanupIdentityChecks\":2,\"expectedWorkerIdentityChecks\":3,\"expectedBarrierWaits\":12,\"expectedSerialReturns\":6,\"expectedBarrierDestroys\":3}\n");
    return 0;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostPthreadDeferredCancelVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_deferred_cancel_blocked\"}\n",s);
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
    unsigned observed[N*WIDTH]={0},creates=0,joins=0,requests=0,canceled=0,normal=0,sets=0,types=0,old=0,disabled=0,entries=0,returns=0,calls=0,cleanup_ids=0,ids=0,waits=0,serial=0,destroys=0;
    for(unsigned g=0;g<N;g++){
        Work w={0};w.mode=g;w.parent=pthread_self();
        if(pthread_barrier_init(&w.barrier,NULL,2)!=0)return fail("barrier_init");
        pthread_t t;void *ret=NULL;
        if(pthread_create(&t,NULL,worker,&w)!=0){(void)pthread_barrier_destroy(&w.barrier);return fail("create");}
        creates++;
        int ok=rendezvous(&w.barrier,&waits,&serial);
        if(g&&ok){
            if(pthread_cancel(t)==0)requests++;else ok=0;
        }
        if(!rendezvous(&w.barrier,&waits,&serial))ok=0;
        if(pthread_join(t,&ret)!=0)return fail("join");
        joins++;
        if(pthread_barrier_destroy(&w.barrier)!=0)return fail("barrier_destroy");
        destroys++;
        if(!ok||w.error||w.identity!=1||w.waits!=2||memcmp(w.row,expected[g],sizeof w.row)!=0)return fail("worker_oracle");
        if(g){
            if(ret!=PTHREAD_CANCELED||w.cleanup_identity!=1)return fail("canceled_join");
            canceled++;
        }else{
            if(ret!=&w||w.cleanup_identity!=0)return fail("normal_join");
            normal++;
        }
        memcpy(observed+g*WIDTH,w.row,sizeof w.row);
        sets+=w.state_sets;types+=w.type_sets;old+=w.old_checks;disabled+=w.row[1];
        entries+=w.row[3];returns+=w.row[4];calls+=w.row[5];cleanup_ids+=w.cleanup_identity;
        ids+=w.identity;waits+=w.waits;serial+=w.serial;
    }
    if(creates!=3||joins!=3||requests!=2||canceled!=2||normal!=1||sets!=5||types!=3||old!=8||
       disabled!=2||entries!=3||returns!=1||calls!=2||cleanup_ids!=2||ids!=3||waits!=12||serial!=6||destroys!=3)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_deferred_cancel\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedRows\":");rows(observed);printf(",\n");
    printf("\"creates\":%u,\"joins\":%u,\"cancelRequests\":%u,\"canceledJoins\":%u,\"normalJoins\":%u,\"stateSets\":%u,\"typeSets\":%u,\"oldChecks\":%u,\"disabledTestReturns\":%u,\"enabledTestEntries\":%u,\"enabledTestReturns\":%u,\"cleanupCalls\":%u,\"cleanupIdentityChecks\":%u,\"workerIdentityChecks\":%u,\"barrierWaits\":%u,\"serialReturns\":%u,\"barrierDestroys\":%u,\n",creates,joins,requests,canceled,normal,sets,types,old,disabled,entries,returns,calls,cleanup_ids,ids,waits,serial,destroys);
    printf("\"hostPthreadDeferredCancelVerified\":true,\"noRequestControlVerified\":true,\"disabledPendingTestReturnVerified\":true,\"deferredExplicitTestVerified\":true,\"canceledJoinStatusVerified\":true,\"cleanupIdentityVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadDeferredCancelExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"asynchronousCancellationTested\":false,\"externalThreadsTargeted\":false,\"concurrentCancellationRequestsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_deferred_cancel_oracle_pass\"\n}\n");
    return 0;
}
