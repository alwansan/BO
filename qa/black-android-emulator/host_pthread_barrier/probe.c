#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { N=3, CYCLES=4, SIZE=64 };
static const uint32_t expected[CYCLES][N]={
    {UINT32_C(3432144771),UINT32_C(1947441957),UINT32_C(3149046516)},
    {UINT32_C(2722101687),UINT32_C(2636799976),UINT32_C(3334001541)},
    {UINT32_C(2266032765),UINT32_C(2943037111),UINT32_C(1374981924)},
    {UINT32_C(1626946284),UINT32_C(2026451357),UINT32_C(60549004)},
};
typedef struct {
    pthread_barrier_t publish, consume;
    pthread_mutex_t gate;
    pthread_cond_t ready;
    int start;
    pthread_t main_thread;
    unsigned char images[N][SIZE];
} State;
typedef struct {
    State *s;
    unsigned slot, published, consumed, compared, identity;
    unsigned serial[CYCLES][2];
    uint32_t observed[CYCLES][N];
} Worker;

static unsigned value(unsigned g,unsigned t,unsigned i){return (17u+53u*g+71u*t+31u*i)%251u+1u;}
static uint32_t reference_hash(unsigned g,unsigned t){
    uint32_t h=UINT32_C(2166136261);
    for(unsigned i=0;i<SIZE;i++)h=(h^value(g,t,i))*UINT32_C(16777619);
    return h;
}
static void print_hashes(void){
    printf("[");
    for(unsigned g=0;g<CYCLES;g++){
        printf("%s[",g?",":"");
        for(unsigned t=0;t<N;t++)printf("%s%" PRIu32,t?",":"",expected[g][t]);
        printf("]");
    }
    printf("]");
}
static void print_observed(const Worker w[N]){
    printf("[");
    for(unsigned g=0;g<CYCLES;g++){
        printf("%s[",g?",":"");
        for(unsigned t=0;t<N;t++){
            printf("%s[",t?",":"");
            for(unsigned k=0;k<N;k++)printf("%s%" PRIu32,k?",":"",w[t].observed[g][k]);
            printf("]");
        }
        printf("]");
    }
    printf("]");
}
static int fixture(void){
    unsigned assertions=0,checks=0,distinct=0;
    for(unsigned g=0;g<CYCLES;g++)for(unsigned t=0;t<N;t++){
        if(reference_hash(g,t)!=expected[g][t])return 1;
        checks++;
        for(unsigned gg=0;gg<=g;gg++)for(unsigned tt=0;tt<N;tt++){
            if(gg==g&&tt>=t)continue;
            if(expected[gg][tt]!=expected[g][t])distinct++;
        }
    }
#define CHECK(c) do{if(!(c))return 1;assertions++;}while(0)
    CHECK(N==3);
    CHECK(CYCLES==4);
    CHECK(SIZE==64);
    CHECK(checks==12);
    CHECK(distinct==66);
    CHECK(CYCLES*N==12);
    CHECK(CYCLES*N*2==24);
    CHECK(CYCLES*2==8);
    CHECK(CYCLES*N*N==36);
    CHECK(CYCLES*N*N*SIZE==2304);
    CHECK(CYCLES*N*SIZE==768);
    CHECK(N-1==2);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadBarrierExecuted\":false,\"expectedHashes\":",assertions);
    print_hashes();
    printf(",\"expectedParticipants\":3,\"expectedCycles\":4,\"expectedWorkerCreates\":2,\"expectedWorkerJoins\":2,\"expectedIdentityChecks\":3,\"expectedPublishCalls\":12,\"expectedConsumeCalls\":12,\"expectedSerialReturns\":8,\"expectedReadbacks\":36,\"expectedComparedBytes\":2304,\"expectedWrittenBytes\":768,\"expectedBarrierInits\":2,\"expectedBarrierDestroys\":2}\n");
    return 0;
}
static void fatal(const char *stage){
    /* A failed participant cannot safely leave peers waiting at a barrier. */
    fprintf(stderr,"owned barrier probe stopped: %s\n",stage);
    fflush(stderr);_Exit(1);
}
static void wait_positive(pthread_barrier_t *b,unsigned *serial){
    int rv=pthread_barrier_wait(b);
    if(rv==PTHREAD_BARRIER_SERIAL_THREAD)*serial=1;
    else if(rv==0)*serial=0;
    else fatal("barrier_wait");
}
static void run_cycles(Worker *w){
    State *s=w->s;
    if((pthread_equal(pthread_self(),s->main_thread)!=0)!=(w->slot==0))fatal("thread_role");
    w->identity++;
    for(unsigned g=0;g<CYCLES;g++){
        for(unsigned i=0;i<SIZE;i++)s->images[w->slot][i]=(unsigned char)value(g,w->slot,i);
        wait_positive(&s->publish,&w->serial[g][0]);w->published++;
        for(unsigned t=0;t<N;t++){
            uint32_t h=UINT32_C(2166136261);
            for(unsigned i=0;i<SIZE;i++){
                unsigned byte=s->images[t][i];
                if(byte!=value(g,t,i))fatal("exact_payload");
                h=(h^byte)*UINT32_C(16777619);w->compared++;
            }
            if(h!=expected[g][t])fatal("exact_digest");
            w->observed[g][t]=h;
        }
        /* No participant may overwrite the next generation before all reads finish. */
        wait_positive(&s->consume,&w->serial[g][1]);w->consumed++;
    }
}
static void *worker(void *arg){
    Worker *w=arg;State *s=w->s;
    if(pthread_mutex_lock(&s->gate)!=0)fatal("gate_lock");
    while(s->start==0)if(pthread_cond_wait(&s->ready,&s->gate)!=0)fatal("gate_wait");
    int start=s->start;
    if(pthread_mutex_unlock(&s->gate)!=0)fatal("gate_unlock");
    if(start==1)run_cycles(w);
    return w;
}
static int safe_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage){
    printf("{\"hostPthreadBarrierVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_barrier_blocked\"}\n",stage);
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
    State s={0};Worker w[N]={0};pthread_t t[N-1];s.main_thread=pthread_self();
    if(pthread_mutex_init(&s.gate,NULL)!=0)return fail("gate_init");
    if(pthread_cond_init(&s.ready,NULL)!=0){pthread_mutex_destroy(&s.gate);return fail("gate_cond_init");}
    if(pthread_barrier_init(&s.publish,NULL,N)!=0){pthread_cond_destroy(&s.ready);pthread_mutex_destroy(&s.gate);return fail("publish_init");}
    if(pthread_barrier_init(&s.consume,NULL,N)!=0){pthread_barrier_destroy(&s.publish);pthread_cond_destroy(&s.ready);pthread_mutex_destroy(&s.gate);return fail("consume_init");}
    for(unsigned i=0;i<N;i++){w[i].s=&s;w[i].slot=i;}
    unsigned created=0,joined=0;
    for(unsigned i=1;i<N;i++){
        if(pthread_create(&t[i-1],NULL,worker,&w[i])!=0)break;
        created++;
    }
    if(pthread_mutex_lock(&s.gate)!=0)fatal("start_lock");
    int admitted=(created==N-1);
    if(admitted)admitted=!pthread_equal(t[0],t[1])&&!pthread_equal(t[0],s.main_thread)&&!pthread_equal(t[1],s.main_thread);
    s.start=admitted?1:-1;
    if(pthread_cond_broadcast(&s.ready)!=0||pthread_mutex_unlock(&s.gate)!=0)fatal("start_release");
    if(admitted)run_cycles(&w[0]);
    for(unsigned i=0;i<created;i++){
        void *ret=NULL;
        if(pthread_join(t[i],&ret)!=0||ret!=&w[i+1])fatal("owned_join");
        joined++;
    }
    unsigned destroys=0;
    if(pthread_barrier_destroy(&s.consume)==0)destroys++;else return fail("consume_destroy");
    if(pthread_barrier_destroy(&s.publish)==0)destroys++;else return fail("publish_destroy");
    if(pthread_cond_destroy(&s.ready)!=0||pthread_mutex_destroy(&s.gate)!=0)return fail("gate_destroy");
    if(!admitted)return fail("worker_admission");
    unsigned pub=0,con=0,compared=0,identity=0,serial_total=0;
    unsigned serial_counts[CYCLES][2]={{0}};
    for(unsigned i=0;i<N;i++){
        pub+=w[i].published;con+=w[i].consumed;compared+=w[i].compared;identity+=w[i].identity;
        for(unsigned g=0;g<CYCLES;g++)for(unsigned k=0;k<2;k++)serial_counts[g][k]+=w[i].serial[g][k];
    }
    for(unsigned g=0;g<CYCLES;g++)for(unsigned k=0;k<2;k++){
        if(serial_counts[g][k]!=1)return fail("serial_count");
        serial_total+=serial_counts[g][k];
    }
    if(created!=2||joined!=2||destroys!=2||pub!=12||con!=12||compared!=2304||identity!=3||serial_total!=8)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_barrier\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedHashes\":");print_observed(w);printf(",\n\"serialCounts\":[");
    for(unsigned g=0;g<CYCLES;g++)printf("%s[%u,%u]",g?",":"",serial_counts[g][0],serial_counts[g][1]);
    printf("],\n");
    printf("\"participants\":3,\"cycles\":4,\"workerCreates\":%u,\"workerJoins\":%u,\"identityChecks\":%u,\"publishCalls\":%u,\"consumeCalls\":%u,\"serialReturns\":%u,\n",created,joined,identity,pub,con,serial_total);
    printf("\"readbacks\":%u,\"comparedBytes\":%u,\"writtenBytes\":%u,\"barrierInits\":2,\"barrierDestroys\":%u,\n",compared/SIZE,compared,pub*SIZE,destroys);
    printf("\"hostPthreadBarrierVerified\":true,\"reusableBarriersVerified\":true,\"exactSerialCountsVerified\":true,\"crossThreadImagesVerified\":true,\"distinctParticipantsVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadBarrierExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"cancellationTested\":false,\"rawAddressesRetained\":false,\"rawThreadIdsRetained\":false,\"rawPayloadRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_barrier_oracle_pass\"\n}\n");
    return 0;
}
