#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { N=4, PAYLOAD=128, PAGE=4096 };
typedef struct { int slot; size_t stack, guard; unsigned seed; } Spec;
static const Spec plan[N] = {
    {0,1048576,4096,17},
    {1,2097152,8192,41},
    {2,3145728,12288,67},
    {3,4194304,16384,89},
};
typedef struct {
    Spec spec;
    pthread_t parent;
    size_t configured_stack, configured_guard, actual_stack, actual_guard;
    uint32_t hash;
    unsigned bytes;
    int configured_joinable, actual_joinable, within, distinct, attr_acquired, attr_destroyed, ok;
} Result;

static unsigned value(unsigned seed, unsigned i) { return (seed+31u*i)%251u+1u; }
static uint32_t reference_hash(unsigned seed) {
    uint32_t h=UINT32_C(2166136261);
    for(unsigned i=0;i<PAYLOAD;i++) h=(h^value(seed,i))*UINT32_C(16777619);
    return h;
}
static void print_plan(void) {
    printf("[");
    for(int i=0;i<N;i++) printf("%s[%d,%zu,%zu,%u]",i?",":"",plan[i].slot,plan[i].stack,plan[i].guard,plan[i].seed);
    printf("]");
}
static void print_rows(const Result *results) {
    printf("[");
    for(int i=0;i<N;i++) {
        const Spec *s=&plan[i];
        size_t stack=results?results[i].actual_stack:s->stack;
        size_t guard=results?results[i].actual_guard:s->guard;
        uint32_t hash=results?results[i].hash:reference_hash(s->seed);
        unsigned bytes=results?results[i].bytes:PAYLOAD;
        printf("%s[%d,%zu,%zu,%" PRIu32 ",%u]",i?",":"",i,stack,guard,hash,bytes);
    }
    printf("]");
}
static int fixture(void) {
    unsigned total=0, assertions=0;
#define CHECK(c) do { if(!(c)) return 1; assertions++; } while(0)
    CHECK(N==4);
    CHECK(PAYLOAD==128);
    CHECK(PAGE==4096);
    CHECK(plan[0].stack==1048576 && plan[3].stack==4194304);
    CHECK(plan[0].guard==4096 && plan[3].guard==16384);
    CHECK(plan[0].slot==0 && plan[1].slot==1 && plan[2].slot==2 && plan[3].slot==3);
    CHECK(plan[0].stack<plan[1].stack && plan[1].stack<plan[2].stack && plan[2].stack<plan[3].stack);
    CHECK(plan[0].guard<plan[1].guard && plan[1].guard<plan[2].guard && plan[2].guard<plan[3].guard);
    CHECK(plan[0].stack%PAGE==0 && plan[1].stack%PAGE==0 && plan[2].stack%PAGE==0 && plan[3].stack%PAGE==0);
    CHECK(reference_hash(plan[0].seed)==UINT32_C(149742811) && reference_hash(plan[1].seed)==UINT32_C(3065107092));
    CHECK(reference_hash(plan[2].seed)==UINT32_C(2658261528) && reference_hash(plan[3].seed)==UINT32_C(4170093520));
    for(int i=0;i<N;i++) total+=PAYLOAD;
    CHECK(total==512);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadStackExecuted\":false,\"expectedPlan\":",assertions);
    print_plan(); printf(",\"expectedRows\":"); print_rows(NULL);
    printf(",\"expectedCreated\":4,\"expectedJoined\":4,\"expectedStackSizeSets\":4,\"expectedGuardSizeSets\":4,\"expectedConfiguredAttributeViews\":4,\"expectedLiveAttributeViews\":4,\"expectedStackContainmentChecks\":4,\"expectedDistinctThreadChecks\":4,\"expectedWorkerAttributeDestroys\":4,\"expectedParentAttributeDestroys\":1,\"expectedComparedBytes\":512}\n");
    return 0;
}
static void *worker(void *arg) {
    Result *r=arg;
    pthread_attr_t a;
    void *base=NULL;
    size_t stack=0, guard=0;
    int detach=-1;
    volatile unsigned char payload[PAYLOAD];
    r->distinct=!pthread_equal(pthread_self(),r->parent);
    if(pthread_getattr_np(pthread_self(),&a)!=0) return r;
    r->attr_acquired=1;
    int ok=pthread_attr_getstack(&a,&base,&stack)==0 &&
           pthread_attr_getguardsize(&a,&guard)==0 &&
           pthread_attr_getdetachstate(&a,&detach)==0;
    if(pthread_attr_destroy(&a)==0) r->attr_destroyed=1;
    if(!ok || !r->attr_destroyed) return r;
    r->actual_stack=stack; r->actual_guard=guard;
    r->actual_joinable=(detach==PTHREAD_CREATE_JOINABLE);
    uintptr_t lo=(uintptr_t)base, at=(uintptr_t)&payload[0];
    r->within=(at>=lo && stack>=PAYLOAD && at-lo<=stack-PAYLOAD);
    if(!r->within || !r->distinct || !r->actual_joinable ||
       stack!=r->spec.stack || guard!=r->spec.guard) return r;
    for(unsigned i=0;i<PAYLOAD;i++) payload[i]=(unsigned char)value(r->spec.seed,i);
    uint32_t h=UINT32_C(2166136261);
    for(unsigned i=0;i<PAYLOAD;i++) {
        unsigned byte=payload[i];
        if(byte!=value(r->spec.seed,i)) return r;
        h=(h^byte)*UINT32_C(16777619);
        r->bytes++;
    }
    r->hash=h;
    r->ok=(h==reference_hash(r->spec.seed));
    return r;
}
static int safe_env(const char *s,int hex) {
    if(!s || !*s) return 0;
    for(const char *p=s;*p;p++) if(!((*p>='0'&&*p<='9') || (hex&&*p>='a'&&*p<='f'))) return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage) {
    printf("{\"hostPthreadStackVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_stack_blocked\"}\n",stage);
    return 1;
}
int main(int argc,char **argv) {
    if(argc==2 && strcmp(argv[1],"--self-test")==0) return fixture();
    if(argc!=1) return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;
    const char *run=getenv("GITHUB_RUN_ID"),*revision=getenv("GITHUB_SHA");
    if(uname(&u)!=0 || strcmp(u.machine,"x86_64") || geteuid()==0 ||
       sysconf(_SC_PAGESIZE)!=PAGE || sizeof(void*)!=8 ||
       !safe_env(run,0) || !safe_env(revision,1)) return fail("host_scope");
    Result results[N]={0};
    pthread_attr_t a;
    if(pthread_attr_init(&a)!=0) return fail("parent_attr_init");
    unsigned created=0,joined=0,stack_sets=0,guard_sets=0,configured=0,live=0,within=0,distinct=0,destroyed=0,compared=0;
    const char *failure=NULL;
    for(int i=0;i<N;i++) {
        Result *r=&results[i]; r->spec=plan[i]; r->parent=pthread_self();
        if(r->spec.stack<(size_t)PTHREAD_STACK_MIN) {failure="stack_minimum";break;}
        if(pthread_attr_setstacksize(&a,r->spec.stack)!=0) {failure="stack_set";break;} stack_sets++;
        if(pthread_attr_setguardsize(&a,r->spec.guard)!=0) {failure="guard_set";break;} guard_sets++;
        int detach=-1;
        if(pthread_attr_getstacksize(&a,&r->configured_stack)!=0 ||
           pthread_attr_getguardsize(&a,&r->configured_guard)!=0 ||
           pthread_attr_getdetachstate(&a,&detach)!=0) {failure="configured_read";break;}
        r->configured_joinable=(detach==PTHREAD_CREATE_JOINABLE);
        if(r->configured_stack!=r->spec.stack || r->configured_guard!=r->spec.guard || !r->configured_joinable) {failure="configured_match";break;}
        configured++;
        pthread_t t;
        if(pthread_create(&t,&a,worker,r)!=0) {failure="create";break;} created++;
        void *ret=NULL;
        if(pthread_join(t,&ret)!=0) {
            /* Exit the process rather than destroy shared state while a worker may be alive. */
            return fail("join");
        }
        joined++;
        if(ret!=r || !r->ok) {failure="worker_result";break;}
        live+=(unsigned)r->attr_acquired;within+=(unsigned)r->within;distinct+=(unsigned)r->distinct;
        destroyed+=(unsigned)r->attr_destroyed;compared+=r->bytes;
    }
    int parent_destroyed=(pthread_attr_destroy(&a)==0);
    if(failure) return fail(failure);
    if(!parent_destroyed || created!=N || joined!=N || stack_sets!=N || guard_sets!=N ||
       configured!=N || live!=N || within!=N || distinct!=N || destroyed!=N || compared!=N*PAYLOAD) return fail("accounting");
    printf("{\n");
    printf("\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_stack\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\n",run,revision);
    printf("\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"pageSize\":4096,\n");
    printf("\"observedPlan\":");print_plan();printf(",\n\"observedRows\":");print_rows(results);printf(",\n");
    printf("\"created\":%u,\"joined\":%u,\"stackSizeSets\":%u,\"guardSizeSets\":%u,\"configuredAttributeViews\":%u,\"liveAttributeViews\":%u,\n",created,joined,stack_sets,guard_sets,configured,live);
    printf("\"stackContainmentChecks\":%u,\"distinctThreadChecks\":%u,\"workerAttributeDestroys\":%u,\"parentAttributeDestroys\":%d,\"comparedBytes\":%u,\n",within,distinct,destroyed,parent_destroyed,compared);
    printf("\"hostPthreadStackVerified\":true,\"configuredAttributesVerified\":true,\"liveAttributesVerified\":true,\"stackContainmentVerified\":true,\"joinableVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadStackExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"guardFaultTested\":false,\"stackExhaustionTested\":false,\"concurrentWorkersTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawAddressesRetained\":false,\"rawThreadIdsRetained\":false,\"rawPayloadRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\n");
    printf("\"stage\":\"complete\",\"outcome\":\"host_pthread_stack_oracle_pass\"\n}\n");
    return 0;
}
