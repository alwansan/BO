#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { CASES=2, PHASES=3 };
struct item {
    pthread_mutex_t mutex;
    pthread_cond_t ready_cond,clock_cond;
    pthread_t self;
    clockid_t clock;
    int index,ready,published,acked;
    int value,values[PHASES];
    int clock_reads,wait_calls,wait_returns,ready_signals,acks;
};
static struct item items[CASES];
static const int model[CASES][PHASES]={{11,12,13},{21,22,23}};
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_cond_clock_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int code(clockid_t c){
    ck(c==CLOCK_REALTIME||c==CLOCK_MONOTONIC,"clock_id");
    return c==CLOCK_MONOTONIC;
}
static int expected_value(int i,int phase){return (i+1)*10+phase;}
static void *worker(void *arg){
    struct item *p=arg;
    ck(pthread_mutex_lock(&p->mutex)==0,"worker_lock");
    p->self=pthread_self();
    for(int g=1;g<=PHASES;++g){
        ck(p->published==g-1&&p->acked==g-1,"initial_predicate");
        struct timespec deadline;
        ck(clock_gettime(p->clock,&deadline)==0,"selected_clock_read");
        ++p->clock_reads;
        ck(deadline.tv_nsec>=0&&deadline.tv_nsec<1000000000L,"valid_timespec");
        deadline.tv_sec+=30;
        p->ready=g;
        ck(pthread_cond_signal(&p->ready_cond)==0,"ready_signal");++p->ready_signals;
        while(p->published<g){
            ++p->wait_calls;
            ck(pthread_cond_timedwait(&p->clock_cond,&p->mutex,&deadline)==0,"positive_timed_wait");
            ++p->wait_returns;
        }
        ck(p->published==g&&p->value==expected_value(p->index,g),"published_value");
        p->values[g-1]=p->value;
        p->acked=g;
        ck(pthread_cond_signal(&p->ready_cond)==0,"ack_signal");++p->acks;
    }
    ck(pthread_mutex_unlock(&p->mutex)==0,"worker_unlock");
    return NULL;
}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(model[0][0]==expected_value(0,1));
    REF(model[0][1]==expected_value(0,2));
    REF(model[0][2]==expected_value(0,3));
    REF(model[1][0]==expected_value(1,1));
    REF(model[1][1]==expected_value(1,2));
    REF(model[1][2]==expected_value(1,3));
    REF(code(CLOCK_REALTIME)==0);
    REF(code(CLOCK_MONOTONIC)==1);
    REF(CASES*PHASES==6);
    REF(CASES*PHASES*2==12);
    REF(CASES*2==4);
    REF(CASES==2);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostCondClockExecuted\":false,\"expectedClockCodes\":[0,1],\"expectedValues\":[[11,12,13],[21,22,23]],\"expectedCreates\":2,\"expectedJoins\":2,\"expectedClockSets\":2,\"expectedClockReadbacks\":2,\"expectedClockReads\":6,\"minimumTimedWaitsPerWorker\":3,\"expectedReadySignals\":6,\"expectedReadyChecks\":6,\"expectedPublishes\":6,\"expectedPublishSignals\":6,\"expectedAcks\":6,\"expectedAckChecks\":6,\"expectedIdentities\":2,\"expectedAttrDestroys\":2,\"expectedMutexInits\":2,\"expectedMutexDestroys\":2,\"expectedCondInits\":4,\"expectedCondDestroys\":4}\n",n);
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    int creates=0,joins=0,sets=0,readbacks=0,reads=0,ready_signals=0,ready_checks=0;
    int publishes=0,publish_signals=0,acks=0,ack_checks=0,ids=0,ad=0,mi=0,md=0,ci=0,cd=0;
    int codes[CASES];
    for(int i=0;i<CASES;++i){
        struct item *p=&items[i];
        p->index=i;p->clock=i==0?CLOCK_REALTIME:CLOCK_MONOTONIC;
        pthread_condattr_t a;
        ck(pthread_condattr_init(&a)==0,"attr_init");
        ck(pthread_condattr_setclock(&a,p->clock)==0,"clock_set");++sets;
        clockid_t c;
        ck(pthread_condattr_getclock(&a,&c)==0&&c==p->clock,"clock_readback");++readbacks;
        codes[i]=code(c);
        ck(pthread_mutex_init(&p->mutex,NULL)==0,"mutex_init");++mi;
        ck(pthread_cond_init(&p->ready_cond,NULL)==0,"ready_cond_init");++ci;
        ck(pthread_cond_init(&p->clock_cond,&a)==0,"clock_cond_init");++ci;
        ck(pthread_condattr_destroy(&a)==0,"attr_destroy");++ad;
        pthread_t id;
        ck(pthread_create(&id,NULL,worker,p)==0,"create");++creates;
        ck(pthread_mutex_lock(&p->mutex)==0,"parent_lock");
        for(int g=1;g<=PHASES;++g){
            while(p->ready<g)ck(pthread_cond_wait(&p->ready_cond,&p->mutex)==0,"ready_wait");
            ck(p->ready==g&&p->published==g-1&&p->acked==g-1,"ready_predicate");++ready_checks;
            if(g==1){ck(pthread_equal(id,p->self)!=0,"identity");++ids;}
            p->value=expected_value(i,g);p->published=g;++publishes;
            ck(pthread_cond_signal(&p->clock_cond)==0,"publish_signal");++publish_signals;
            while(p->acked<g)ck(pthread_cond_wait(&p->ready_cond,&p->mutex)==0,"ack_wait");
            ck(p->acked==g&&p->values[g-1]==p->value,"ack_predicate");++ack_checks;
        }
        ck(pthread_mutex_unlock(&p->mutex)==0,"parent_unlock");
        void *ret=NULL;
        ck(pthread_join(id,&ret)==0&&ret==NULL,"join");++joins;
        ck(p->wait_calls>=PHASES&&p->wait_returns==p->wait_calls,"wait_counts");
        reads+=p->clock_reads;ready_signals+=p->ready_signals;acks+=p->acks;
        ck(memcmp(p->values,model[i],sizeof p->values)==0,"values");
        ck(pthread_cond_destroy(&p->clock_cond)==0,"clock_cond_destroy");++cd;
        ck(pthread_cond_destroy(&p->ready_cond)==0,"ready_cond_destroy");++cd;
        ck(pthread_mutex_destroy(&p->mutex)==0,"mutex_destroy");++md;
    }
    ck(creates==2&&joins==2&&sets==2&&readbacks==2&&reads==6&&ids==2&&ad==2,"clock_counts");
    ck(ready_signals==6&&ready_checks==6&&publishes==6&&publish_signals==6&&acks==6&&ack_checks==6,"phase_counts");
    ck(mi==2&&md==2&&ci==4&&cd==4,"gate_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_cond_clock\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    printf("\"observedClockCodes\":[%d,%d],\"observedValues\":[[%d,%d,%d],[%d,%d,%d]],\n",codes[0],codes[1],items[0].values[0],items[0].values[1],items[0].values[2],items[1].values[0],items[1].values[1],items[1].values[2]);
    printf("\"timedWaitCalls\":[%d,%d],\"timedWaitReturns\":[%d,%d],\n",items[0].wait_calls,items[1].wait_calls,items[0].wait_returns,items[1].wait_returns);
    printf("\"creates\":%d,\"joins\":%d,\"clockSets\":%d,\"clockReadbacks\":%d,\"clockReads\":%d,\"readySignals\":%d,\"readyChecks\":%d,\"publishes\":%d,\"publishSignals\":%d,\"acks\":%d,\"ackChecks\":%d,\"identities\":%d,\"attrDestroys\":%d,\"mutexInits\":%d,\"mutexDestroys\":%d,\"condInits\":%d,\"condDestroys\":%d,\n",creates,joins,sets,readbacks,reads,ready_signals,ready_checks,publishes,publish_signals,acks,ack_checks,ids,ad,mi,md,ci,cd);
    puts("\"hostCondClockVerified\":true,\"clockAttributeReadbackVerified\":true,\"positiveTimedWaitsVerified\":true,\"predicatePublicationsVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"timeoutBehaviorVerified\":false,\"clockAdjustmentTested\":false,\"wakeOrderVerified\":false,\"timingPerformanceVerified\":false,\"androidCondClockExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"rawClockReadingsRetained\":false,\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_cond_clock_oracle_pass\"\n}");
    return 0;
}
