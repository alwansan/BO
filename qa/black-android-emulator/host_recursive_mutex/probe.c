#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { SIZE=96, N=33, A=0, U=1, W=2, R=3 };
typedef struct { unsigned phase,slot,op,off,len,seed; } Step;
typedef struct { unsigned index,d0,d1; uint32_t hash; } Row;
static const Step plan[N]={
    {0,0,0,0,0,0},
    {0,0,0,0,0,0},
    {0,0,2,7,19,41},
    {0,0,3,0,0,0},
    {0,0,1,0,0,0},
    {0,1,0,0,0,0},
    {0,1,3,0,0,0},
    {0,1,1,0,0,0},
    {1,1,0,0,0,0},
    {1,1,0,0,0,0},
    {1,1,2,11,23,67},
    {1,1,3,0,0,0},
    {1,1,1,0,0,0},
    {1,1,3,0,0,0},
    {1,1,1,0,0,0},
    {2,0,0,0,0,0},
    {2,0,2,63,29,89},
    {2,0,3,0,0,0},
    {2,0,1,0,0,0},
    {2,0,3,0,0,0},
    {2,0,1,0,0,0},
    {2,1,0,0,0,0},
    {2,1,3,0,0,0},
    {2,1,1,0,0,0},
    {3,0,0,0,0,0},
    {3,0,3,0,0,0},
    {3,0,1,0,0,0},
    {3,1,0,0,0,0},
    {3,1,0,0,0,0},
    {3,1,2,61,31,113},
    {3,1,3,0,0,0},
    {3,1,1,0,0,0},
    {3,1,1,0,0,0},
};
static const Row reference[N]={
    {0,1,0,UINT32_C(0)},
    {1,2,0,UINT32_C(0)},
    {2,2,0,UINT32_C(0)},
    {3,2,0,UINT32_C(1844369884)},
    {4,1,0,UINT32_C(0)},
    {5,1,1,UINT32_C(0)},
    {6,1,1,UINT32_C(2639014255)},
    {7,1,0,UINT32_C(0)},
    {8,1,1,UINT32_C(0)},
    {9,1,2,UINT32_C(0)},
    {10,1,2,UINT32_C(0)},
    {11,1,2,UINT32_C(3076994860)},
    {12,1,1,UINT32_C(0)},
    {13,1,1,UINT32_C(3076994860)},
    {14,1,0,UINT32_C(0)},
    {15,2,0,UINT32_C(0)},
    {16,2,0,UINT32_C(0)},
    {17,2,0,UINT32_C(3052540545)},
    {18,1,0,UINT32_C(0)},
    {19,1,0,UINT32_C(3052540545)},
    {20,0,0,UINT32_C(0)},
    {21,0,1,UINT32_C(0)},
    {22,0,1,UINT32_C(3076994860)},
    {23,0,0,UINT32_C(0)},
    {24,1,0,UINT32_C(0)},
    {25,1,0,UINT32_C(3052540545)},
    {26,0,0,UINT32_C(0)},
    {27,0,1,UINT32_C(0)},
    {28,0,2,UINT32_C(0)},
    {29,0,2,UINT32_C(0)},
    {30,0,2,UINT32_C(1905221218)},
    {31,0,1,UINT32_C(0)},
    {32,0,0,UINT32_C(0)},
};
typedef struct {
    pthread_mutex_t locks[2];
    pthread_t main_thread;
    unsigned char images[2][SIZE];
    unsigned depth[2], owner[2];
    Row observed[N];
    unsigned step,acquired,released,nested,reads,writes,written,max_depth,identity_checks;
    int ok;
} State;
typedef struct { State *s; unsigned phase; } Work;
static unsigned value(unsigned seed,unsigned i) { return (seed+31u*i)%251u+1u; }
static uint32_t digest(const unsigned char *p) {
    uint32_t h=UINT32_C(2166136261);
    for(unsigned i=0;i<SIZE;i++) h=(h^p[i])*UINT32_C(16777619);
    return h;
}
static void expected_image(unsigned index,unsigned slot,unsigned char out[SIZE]) {
    unsigned seed=slot?97u:17u;
    for(unsigned i=0;i<SIZE;i++) out[i]=(unsigned char)value(seed,i);
    for(unsigned i=0;i<=index;i++) {
        const Step *q=&plan[i];
        if(q->slot==slot&&q->op==W)
            for(unsigned j=0;j<q->len;j++) out[q->off+j]=(unsigned char)value(q->seed,j);
    }
}
static int same(Row a,Row b) {return a.index==b.index&&a.d0==b.d0&&a.d1==b.d1&&a.hash==b.hash;}
static void print_plan(void) {
    printf("[");
    for(unsigned i=0;i<N;i++){Step q=plan[i];printf("%s[%u,%u,%u,%u,%u,%u]",i?",":"",q.phase,q.slot,q.op,q.off,q.len,q.seed);}
    printf("]");
}
static void print_rows(const Row *rows) {
    printf("[");
    for(unsigned i=0;i<N;i++)printf("%s[%u,%u,%u,%" PRIu32 "]",i?",":"",rows[i].index,rows[i].d0,rows[i].d1,rows[i].hash);
    printf("]");
}
static int fixture(void) {
    unsigned depth[2]={0,0},owner[2]={0,0},acq=0,rel=0,nested=0,read=0,write=0,wb=0,peak=0,assertions=0;
    int valid=1,match=1,overlap=0,partial=0;
    unsigned char expected[SIZE];
    for(unsigned i=0;i<N;i++){
        Step q=plan[i];unsigned who=q.phase%2?q.phase:0,slot=q.slot;uint32_t hash=0;
        if(slot>1||q.phase>3||q.op>R){valid=0;break;}
        if(q.op==A){
            if(depth[slot]&&owner[slot]!=who){valid=0;break;}
            nested+=(depth[slot]>0);owner[slot]=who;depth[slot]++;acq++;
            if(depth[slot]>peak)peak=depth[slot];
            if(depth[0]&&depth[1]&&owner[0]!=owner[1])overlap=1;
        }else{
            if(!depth[slot]||owner[slot]!=who){valid=0;break;}
            if(q.op==U){depth[slot]--;rel++;if(depth[slot])partial=1;}
            else if(q.op==W){if(!q.len||q.off>=SIZE||q.len>SIZE-q.off){valid=0;break;}write++;wb+=q.len;}
            else{expected_image(i,slot,expected);hash=digest(expected);read++;}
        }
        Row row={i,depth[0],depth[1],hash};
        if(!same(row,reference[i]))match=0;
    }
#define CHECK(c) do {if(!(c))return 1;assertions++;}while(0)
    CHECK(N==33);
    CHECK(valid);
    CHECK(match);
    CHECK(acq==10&&rel==acq);
    CHECK(nested==4&&peak==2);
    CHECK(read==9&&read*SIZE==864);
    CHECK(write==4&&wb==102);
    CHECK(depth[0]==0&&depth[1]==0);
    CHECK(overlap);
    CHECK(partial);
    CHECK(reference[7].d0==1&&reference[7].d1==0);
    CHECK(reference[N-1].d0==0&&reference[N-1].d1==0);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostRecursiveMutexExecuted\":false,\"expectedPlan\":",assertions);
    print_plan();printf(",\"expectedRows\":");print_rows(reference);
    printf(",\"expectedSteps\":%u,\"expectedAcquireCalls\":%u,\"expectedReleaseCalls\":%u,\"expectedRecursiveAcquires\":%u,\"expectedPeakDepth\":%u,\"expectedReadbacks\":%u,\"expectedComparedBytes\":%u,\"expectedWrites\":%u,\"expectedWrittenBytes\":%u,\"expectedWorkerJoins\":2,\"expectedThreadIdentityChecks\":4,\"expectedMutexInits\":2,\"expectedMutexDestroys\":2,\"expectedAttributeDestroys\":1}\n",(unsigned)N,acq,rel,nested,peak,read,read*SIZE,write,wb);
    return 0;
}
static int phase_run(State *s,unsigned phase) {
    unsigned who=phase%2?phase:0;
    if((pthread_equal(pthread_self(),s->main_thread)!=0)!=(who==0))return 0;
    s->identity_checks++;
    while(s->step<N&&plan[s->step].phase==phase){
        unsigned i=s->step;Step q=plan[i];unsigned slot=q.slot;uint32_t hash=0;
        if(q.op==A){
            if(s->depth[slot]&&s->owner[slot]!=who)return 0;
            if(pthread_mutex_trylock(&s->locks[slot])!=0)return 0;
            s->nested+=(s->depth[slot]>0);s->owner[slot]=who;s->depth[slot]++;s->acquired++;
            if(s->depth[slot]>s->max_depth)s->max_depth=s->depth[slot];
        }else{
            if(!s->depth[slot]||s->owner[slot]!=who)return 0;
            if(q.op==U){
                if(pthread_mutex_unlock(&s->locks[slot])!=0)return 0;
                s->depth[slot]--;s->released++;
            }else if(q.op==W){
                if(!q.len||q.off>=SIZE||q.len>SIZE-q.off)return 0;
                for(unsigned j=0;j<q.len;j++)s->images[slot][q.off+j]=(unsigned char)value(q.seed,j);
                s->written+=q.len;s->writes++;
            }else{
                unsigned char expected[SIZE];expected_image(i,slot,expected);
                if(memcmp(s->images[slot],expected,SIZE)!=0)return 0;
                hash=digest(s->images[slot]);s->reads++;
            }
        }
        Row row={i,s->depth[0],s->depth[1],hash};
        if(!same(row,reference[i]))return 0;
        s->observed[i]=row;s->step++;
    }
    return 1;
}
static void *worker(void *arg){Work *w=arg;w->s->ok=phase_run(w->s,w->phase);return w;}
static int safe_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage){
    printf("{\"hostRecursiveMutexVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_recursive_mutex_blocked\"}\n",stage);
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
    State s={0};s.main_thread=pthread_self();
    for(unsigned slot=0;slot<2;slot++)for(unsigned i=0;i<SIZE;i++)s.images[slot][i]=(unsigned char)value(slot?97u:17u,i);
    pthread_mutexattr_t attr;
    if(pthread_mutexattr_init(&attr)!=0)return fail("attr_init");
    int type=-1;
    if(pthread_mutexattr_settype(&attr,PTHREAD_MUTEX_RECURSIVE)!=0||
       pthread_mutexattr_gettype(&attr,&type)!=0||type!=PTHREAD_MUTEX_RECURSIVE){
        pthread_mutexattr_destroy(&attr);return fail("recursive_type");
    }
    unsigned inits=0,destroys=0,joins=0;
    for(unsigned i=0;i<2;i++){
        if(pthread_mutex_init(&s.locks[i],&attr)!=0){
            for(unsigned j=0;j<inits;j++)pthread_mutex_destroy(&s.locks[j]);
            pthread_mutexattr_destroy(&attr);return fail("mutex_init");
        }
        inits++;
    }
    if(pthread_mutexattr_destroy(&attr)!=0){
        for(unsigned i=0;i<inits;i++)pthread_mutex_destroy(&s.locks[i]);
        return fail("attr_destroy");
    }
    for(unsigned phase=0;phase<4;phase++){
        if(phase%2==0){if(!phase_run(&s,phase))return fail("parent_phase");}
        else{
            Work work={&s,phase};pthread_t t;void *ret=NULL;s.ok=0;
            if(pthread_create(&t,NULL,worker,&work)!=0)return fail("worker_create");
            if(pthread_join(t,&ret)!=0)return fail("worker_join");
            joins++;
            if(ret!=&work||!s.ok)return fail("worker_phase");
        }
    }
    if(s.step!=N||s.depth[0]||s.depth[1]||s.acquired!=10||s.released!=10||s.nested!=4||
       s.max_depth!=2||s.reads!=9||s.writes!=4||s.written!=102||joins!=2||s.identity_checks!=4)return fail("accounting");
    for(unsigned i=0;i<2;i++){if(pthread_mutex_destroy(&s.locks[i])!=0)return fail("mutex_destroy");destroys++;}
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_recursive_mutex\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedPlan\":");print_plan();printf(",\n\"observedRows\":");print_rows(s.observed);printf(",\n");
    printf("\"steps\":%u,\"acquireCalls\":%u,\"releaseCalls\":%u,\"recursiveAcquires\":%u,\"peakDepth\":%u,\"readbacks\":%u,\"comparedBytes\":%u,\"writes\":%u,\"writtenBytes\":%u,\n",s.step,s.acquired,s.released,s.nested,s.max_depth,s.reads,s.reads*SIZE,s.writes,s.written);
    printf("\"workerJoins\":%u,\"threadIdentityChecks\":%u,\"mutexInits\":%u,\"mutexDestroys\":%u,\"attributeDestroys\":1,\n",joins,s.identity_checks,inits,destroys);
    printf("\"hostRecursiveMutexVerified\":true,\"recursiveTypeVerified\":true,\"positiveRecursiveAcquiresVerified\":true,\"independentLockHandoverVerified\":true,\"balancedUnlocksVerified\":true,\"exactPayloadsVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidRecursiveMutexExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"conflictingAcquisitionTested\":false,\"blockingLockTested\":false,\"concurrentWritesTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawAddressesRetained\":false,\"rawThreadIdsRetained\":false,\"rawPayloadRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_recursive_mutex_oracle_pass\"\n}\n");
    return 0;
}
