/* Owned native producer/consumer with a mutex, two conditions and monotonic deadlines. */
#include <jni.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>

#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { SIZE=1024, TRACE_SIZE=15, RESULT_SIZE=40 };
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t worker_cond,caller_cond;
    int stage,pulse,job,consumed,events;
    int trace[TRACE_SIZE];
    int emptyWake,timeoutRc,timeoutMs,workerDistinct,workerIdentity;
    int matches[2];
    uint32_t hashes[2];
    unsigned char payload[SIZE];
    pid_t callerTid,pid;
    uid_t uid;
} State;

/* A failed invariant terminates only this owned process, rather than
   return while an outstanding worker could still reference stack state. */
static void need(int ok){if(!ok)abort();}
static void event(State *s,int v){need(s->events<TRACE_SIZE);s->trace[s->events++]=v;}
static struct timespec now(void){
    struct timespec t;
    need(clock_gettime(CLOCK_MONOTONIC,&t)==0);
    return t;
}
static struct timespec add_ms(struct timespec t,int ms){
    t.tv_sec+=ms/1000;t.tv_nsec+=(long)(ms%1000)*1000000L;
    if(t.tv_nsec>=1000000000L){t.tv_sec++;t.tv_nsec-=1000000000L;}
    return t;
}
static int elapsed_ms(struct timespec a,struct timespec b){
    int64_t ns=(int64_t)(b.tv_sec-a.tv_sec)*INT64_C(1000000000)+b.tv_nsec-a.tv_nsec;
    need(ns>=0&&ns<=INT64_C(10000000000));return (int)(ns/1000000);
}
static void wait_stage(State *s,int stage){
    struct timespec end=add_ms(now(),5000);
    while(s->stage<stage)need(pthread_cond_timedwait(&s->caller_cond,&s->mutex,&end)==0);
    need(s->stage==stage);
}
static void signal_stage(State *s,int stage){
    s->stage=stage;need(pthread_cond_signal(&s->caller_cond)==0);
}
static unsigned char expected(int g,int i){return (unsigned char)((g*71+i*13+(i/17)*29)&255);}
static void *worker(void *arg){
    State *s=arg;
    need(pthread_mutex_lock(&s->mutex)==0);
    s->workerDistinct=gettid()!=s->callerTid;
    s->workerIdentity=getuid()==s->uid&&getpid()==s->pid;
    need(s->workerDistinct&&s->workerIdentity);
    event(s,3);signal_stage(s,1);
    // The caller can set pulse only after this wait releases the mutex.
    struct timespec end=add_ms(now(),5000);
    while(!s->pulse)need(pthread_cond_timedwait(&s->worker_cond,&s->mutex,&end)==0);
    need(s->job==0&&s->consumed==0);s->emptyWake=1;event(s,5);
    // No producer signal or job is scheduled until stage 2 is acknowledged.
    struct timespec start=now();end=add_ms(start,200);
    int rc;
    do{
        rc=pthread_cond_timedwait(&s->worker_cond,&s->mutex,&end);
        need((rc==0||rc==ETIMEDOUT)&&s->job==0&&s->consumed==0);
    }while(rc==0);
    s->timeoutRc=rc;s->timeoutMs=elapsed_ms(start,now());
    need(s->timeoutMs>=200&&s->timeoutMs<=5000);
    event(s,6);signal_stage(s,2);
    for(int g=1;g<=2;g++){
        end=add_ms(now(),5000);
        while(s->job==0)need(pthread_cond_timedwait(&s->worker_cond,&s->mutex,&end)==0);
        need(s->job==g&&s->consumed==g-1);
        uint32_t h=UINT32_C(2166136261);
        int matches=0;
        for(int i=0;i<SIZE;i++){
            unsigned char b=s->payload[i];
            matches+=b==expected(g,i);
            h=(h^b)*UINT32_C(16777619);
        }
        s->hashes[g-1]=h;s->matches[g-1]=matches;
        need(matches==SIZE);s->consumed=g;s->job=0;
        event(s,g==1?8:10);signal_stage(s,g+2);
    }
    event(s,11);need(pthread_mutex_unlock(&s->mutex)==0);return NULL;
}
JNIEXPORT jlongArray JNICALL
Java_org_blacklab_armsyncprobe_ArmSyncProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;
    State s={0};
    s.callerTid=gettid();s.uid=getuid();s.pid=getpid();
    int uidMatches=s.uid==(uid_t)uid,pidMatches=s.pid==(pid_t)pid;
    int tidMatches=s.callerTid==(pid_t)tid;
    need(uidMatches&&pidMatches&&tidMatches);
    pthread_condattr_t attr;
    need(pthread_mutex_init(&s.mutex,NULL)==0);
    need(pthread_condattr_init(&attr)==0);
    need(pthread_condattr_setclock(&attr,CLOCK_MONOTONIC)==0);
    clockid_t selected;
    need(pthread_condattr_getclock(&attr,&selected)==0&&selected==CLOCK_MONOTONIC);
    need(pthread_cond_init(&s.worker_cond,&attr)==0);
    need(pthread_cond_init(&s.caller_cond,&attr)==0);
    need(pthread_condattr_destroy(&attr)==0);
    event(&s,1);
    need(pthread_mutex_lock(&s.mutex)==0);
    pthread_t thread;
    need(pthread_create(&thread,NULL,worker,&s)==0);event(&s,2);
    wait_stage(&s,1);need(s.job==0&&s.consumed==0);
    s.pulse=1;event(&s,4);need(pthread_cond_signal(&s.worker_cond)==0);
    wait_stage(&s,2);
    for(int g=1;g<=2;g++){
        need(s.job==0&&s.consumed==g-1);
        for(int i=0;i<SIZE;i++)s.payload[i]=expected(g,i);
        s.job=g;event(&s,g==1?7:9);need(pthread_cond_signal(&s.worker_cond)==0);
        wait_stage(&s,g+2);
        need(s.job==0&&s.consumed==g&&s.matches[g-1]==SIZE);
    }
    int callerUnlocked=pthread_mutex_unlock(&s.mutex)==0;need(callerUnlocked);
    need(pthread_join(thread,NULL)==0);event(&s,12);
    need(pthread_cond_destroy(&s.worker_cond)==0);event(&s,13);
    need(pthread_cond_destroy(&s.caller_cond)==0);event(&s,14);
    need(pthread_mutex_destroy(&s.mutex)==0);event(&s,15);
    need(s.events==TRACE_SIZE);
    tidMatches=tidMatches&&gettid()==s.callerTid;need(tidMatches);
    jlong v[RESULT_SIZE]={183,sizeof(void *),uidMatches,pidMatches,selected==CLOCK_MONOTONIC,
        s.workerDistinct,s.workerIdentity,s.emptyWake,s.timeoutRc==ETIMEDOUT,s.timeoutMs,
        s.consumed,s.job,s.matches[0],s.matches[1],s.hashes[0],s.hashes[1],
        1,1,1,1,1,1,callerUnlocked,s.events,tidMatches};
    for(int i=0;i<TRACE_SIZE;i++)v[25+i]=s.trace[i];
    jlongArray out=(*env)->NewLongArray(env,RESULT_SIZE);
    if(out)(*env)->SetLongArrayRegion(env,out,0,RESULT_SIZE,v);
    return out;
}
