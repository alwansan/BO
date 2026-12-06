/* Bounded app-owned C11 atomic release/acquire publication and RMW accounting. */
#include <jni.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, TID_MATCHES, PHASE_LOCK_FREE, COUNTER_LOCK_FREE, FAILED_CAS, EXPECTED_UPDATED, FAILED_CAS_UNCHANGED, WORKER_DISTINCT, WORKER_IDENTITY, CALLER_CAS, WORKER_CAS, FINAL_PHASE, CALLER_ADDS, WORKER_ADDS, UNIQUE_OLD_VALUES, COUNTER_HIGH, COUNTER_LOW, MATCHES1, HASH1, MATCHES2, HASH2, CREATED, JOINED, EVENT_COUNT, FIELD_COUNT };
enum { COUNT=1024, SIZE=512, TRACE_SIZE=12 };
static const uint64_t base=UINT64_C(0x1fffffc00);
typedef struct {
    _Atomic uint32_t phase;
    _Atomic uint64_t counter;
    pid_t callerTid,pid;
    uid_t uid;
    unsigned char payload[SIZE];
    uint64_t oldCaller[COUNT],oldWorker[COUNT];
    int matches[2],workerDistinct,workerIdentity,callerCas,workerCas,events;
    uint32_t hashes[2];
    int trace[TRACE_SIZE];
} State;
/* Fail closed in the owned instrumentation process rather than return
   while a worker can still reference stack state. */
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int event){need(s->events<TRACE_SIZE);s->trace[s->events++]=event;}
static void wait_phase(State *s,uint32_t want){
    struct timespec start,now,pause={0,1000000};
    need(clock_gettime(CLOCK_MONOTONIC,&start)==0);
    for(;;){
        uint32_t observed=atomic_load_explicit(&s->phase,memory_order_acquire);
        if(observed==want)return;
        need(observed<want&&clock_gettime(CLOCK_MONOTONIC,&now)==0);
        int64_t ns=(int64_t)(now.tv_sec-start.tv_sec)*INT64_C(1000000000)+now.tv_nsec-start.tv_nsec;
        need(ns>=0&&ns<INT64_C(5000000000));
        (void)nanosleep(&pause,NULL);
    }
}
static void advance(State *s,uint32_t from,int *count){
    uint32_t expected=from;
    need(atomic_compare_exchange_strong_explicit(&s->phase,&expected,from+1,memory_order_acq_rel,memory_order_acquire));
    ++*count;
}
static unsigned char pattern(int g,int i){return (unsigned char)((g*83+i*19+(i/13)*31)&255);}
static void fill(State *s,int g){for(int i=0;i<SIZE;i++)s->payload[i]=pattern(g,i);}
static void verify_payload(State *s,int g){
    uint32_t h=UINT32_C(2166136261);int matches=0;
    for(int i=0;i<SIZE;i++){unsigned char b=s->payload[i];matches+=b==pattern(g,i);h=(h^b)*UINT32_C(16777619);}
    s->matches[g-1]=matches;s->hashes[g-1]=h;need(matches==SIZE);
}
static void adds(State *s,uint64_t *out){
    for(int i=0;i<COUNT;i++)out[i]=atomic_fetch_add_explicit(&s->counter,UINT64_C(1),memory_order_relaxed);
}
static void *worker(void *arg){
    State *s=arg;
    wait_phase(s,1);
    s->workerDistinct=gettid()!=s->callerTid;
    s->workerIdentity=getuid()==s->uid&&getpid()==s->pid;
    need(s->workerDistinct&&s->workerIdentity);mark(s,3);
    advance(s,1,&s->workerCas);
    wait_phase(s,3);
    verify_payload(s,1);adds(s,s->oldWorker);mark(s,5);
    advance(s,3,&s->workerCas);
    wait_phase(s,5);
    verify_payload(s,2);mark(s,8);
    advance(s,5,&s->workerCas);
    return NULL;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armatomicprobe_ArmAtomicProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;
    State s={0};
    atomic_init(&s.phase,0);atomic_init(&s.counter,base);
    s.callerTid=gettid();s.uid=getuid();s.pid=getpid();
    jlong v[FIELD_COUNT+TRACE_SIZE]={0};
    v[MACHINE]=183;v[POINTER_BYTES]=sizeof(void *);
    v[UID_MATCHES]=s.uid==(uid_t)uid;v[PID_MATCHES]=s.pid==(pid_t)pid;v[TID_MATCHES]=s.callerTid==(pid_t)tid;
    need(v[UID_MATCHES]&&v[PID_MATCHES]&&v[TID_MATCHES]);
    v[PHASE_LOCK_FREE]=atomic_is_lock_free(&s.phase);v[COUNTER_LOCK_FREE]=atomic_is_lock_free(&s.counter);
    need(v[PHASE_LOCK_FREE]&&v[COUNTER_LOCK_FREE]);
    uint32_t wrong=99;
    v[FAILED_CAS]=!atomic_compare_exchange_strong_explicit(&s.phase,&wrong,100,memory_order_acq_rel,memory_order_acquire);
    v[EXPECTED_UPDATED]=wrong==0;
    v[FAILED_CAS_UNCHANGED]=atomic_load_explicit(&s.phase,memory_order_acquire)==0;
    need(v[FAILED_CAS]&&v[EXPECTED_UPDATED]&&v[FAILED_CAS_UNCHANGED]);mark(&s,1);
    pthread_t thread;
    need(pthread_create(&thread,NULL,worker,&s)==0);v[CREATED]=1;mark(&s,2);
    advance(&s,0,&s.callerCas);
    wait_phase(&s,2);
    fill(&s,1);mark(&s,4);advance(&s,2,&s.callerCas);
    adds(&s,s.oldCaller);
    wait_phase(&s,4);
    need(s.matches[0]==SIZE);mark(&s,6);
    fill(&s,2);mark(&s,7);advance(&s,4,&s.callerCas);
    wait_phase(&s,6);
    need(s.matches[1]==SIZE);mark(&s,9);
    need(pthread_join(thread,NULL)==0);v[JOINED]=1;mark(&s,10);
    /* Each actual fetch_add return must occupy exactly one slot in the
       contiguous expected range, including the carry across 32 bits. */
    unsigned char seen[2*COUNT]={0};
    for(int i=0;i<COUNT;i++){
        uint64_t values[]={s.oldCaller[i],s.oldWorker[i]};
        for(int j=0;j<2;j++){
            uint64_t old=values[j];need(old>=base&&old<base+2*COUNT);
            size_t k=(size_t)(old-base);need(!seen[k]);seen[k]=1;
            ++v[UNIQUE_OLD_VALUES];
        }
    }
    need(v[UNIQUE_OLD_VALUES]==2*COUNT);mark(&s,11);
    uint64_t counter=atomic_load_explicit(&s.counter,memory_order_relaxed);
    need(counter==base+2*COUNT);
    v[COUNTER_HIGH]=(jlong)(counter>>32);v[COUNTER_LOW]=(jlong)(counter&UINT64_C(0xffffffff));
    v[WORKER_DISTINCT]=s.workerDistinct;v[WORKER_IDENTITY]=s.workerIdentity;
    v[CALLER_CAS]=s.callerCas;v[WORKER_CAS]=s.workerCas;
    v[FINAL_PHASE]=atomic_load_explicit(&s.phase,memory_order_acquire);
    v[CALLER_ADDS]=COUNT;v[WORKER_ADDS]=COUNT;
    v[MATCHES1]=s.matches[0];v[HASH1]=s.hashes[0];v[MATCHES2]=s.matches[1];v[HASH2]=s.hashes[1];
    v[TID_MATCHES]=v[TID_MATCHES]&&gettid()==(pid_t)tid&&getuid()==(uid_t)uid&&getpid()==(pid_t)pid;
    need(v[TID_MATCHES]&&v[CALLER_CAS]==3&&v[WORKER_CAS]==3&&v[FINAL_PHASE]==6);mark(&s,12);
    v[EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    for(int i=0;i<TRACE_SIZE;i++)v[FIELD_COUNT+i]=s.trace[i];
    jlongArray out=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,FIELD_COUNT+TRACE_SIZE,v);
    return out;
}
