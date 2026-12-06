/* Bounded app-owned pthread key values and exit destructors, two serial workers. */
#include <jni.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, TID_MATCHES, KEY_CREATED, CALLER_INITIAL_NULL, CALLER_SET, CALLER_ISOLATION_READS, WORKERS_CREATED, WORKERS_JOINED, WORKER_DISTINCT, WORKER_IDENTITY, WORKER_INITIAL_NULL, WORKER_SET_READBACKS, WORKER_RETURN_ARMED, DESTRUCTOR_CALLS, DESTRUCTOR_ENTRY_NULL, DESTRUCTOR_OWNER_MATCHES, DESTRUCTOR_REARMED, REARM_READBACKS, FINAL_DESTRUCTOR_PASSES, CALLER_DESTRUCTOR_CALLS, CALLER_CLEARED, KEY_DELETED, CALLER_RETAINED, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=18 };
typedef struct State State;
typedef struct Worker Worker;
typedef struct {
    State *s;
    Worker *owner;
    int pass;
} Token;
struct State {
    pthread_key_t key;
    pid_t callerTid,pid;
    uid_t uid;
    jlong v[FIELD_COUNT+TRACE_SIZE];
    int events;
};
struct Worker {
    State *s;
    int baseEvent;
    pid_t tid;
    int calls;
    Token tokens[2];
};
/* Never return from JNI while a worker may still reference owned stack data. */
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){
    need(s->events<TRACE_SIZE);
    s->v[FIELD_COUNT+s->events++]=e;
}
static int same_process(const State *s){return getuid()==s->uid&&getpid()==s->pid;}
static void on_exit_value(void *value){
    Token *t=value;
    need(t!=NULL&&t->s!=NULL);
    State *s=t->s;
    if(t->owner==NULL){
        ++s->v[CALLER_DESTRUCTOR_CALLS];
        need(0);
    }
    Worker *w=t->owner;
    ++s->v[DESTRUCTOR_CALLS];
    need(w->s==s&&w->tid==gettid()&&w->tid!=s->callerTid&&same_process(s));
    need(w->calls>=0&&w->calls<2&&t==&w->tokens[w->calls]&&t->pass==w->calls+1);
    ++s->v[DESTRUCTOR_OWNER_MATCHES];
    need(pthread_getspecific(s->key)==NULL);
    ++s->v[DESTRUCTOR_ENTRY_NULL];
    ++w->calls;
    if(w->calls==1){
        Token *next=&w->tokens[1];
        need(pthread_setspecific(s->key,next)==0);
        ++s->v[DESTRUCTOR_REARMED];
        need(pthread_getspecific(s->key)==next);
        ++s->v[REARM_READBACKS];
        mark(s,w->baseEvent+4);
    }else{
        ++s->v[FINAL_DESTRUCTOR_PASSES];
        mark(s,w->baseEvent+5);
    }
}
static void *worker(void *arg){
    Worker *w=arg;
    State *s=w->s;
    w->tid=gettid();
    need(w->tid!=s->callerTid);++s->v[WORKER_DISTINCT];
    need(same_process(s));++s->v[WORKER_IDENTITY];
    need(pthread_getspecific(s->key)==NULL);++s->v[WORKER_INITIAL_NULL];
    mark(s,w->baseEvent+1);
    need(pthread_setspecific(s->key,&w->tokens[0])==0);
    need(pthread_getspecific(s->key)==&w->tokens[0]);++s->v[WORKER_SET_READBACKS];
    mark(s,w->baseEvent+2);
    need(w->calls==0&&pthread_getspecific(s->key)==&w->tokens[0]);
    ++s->v[WORKER_RETURN_ARMED];mark(s,w->baseEvent+3);
    /* Leave the initial non-null value installed; exit must invoke the destructor. */
    return NULL;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armtsdprobe_ArmTsdProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;
    State s={0};
    s.callerTid=gettid();s.uid=getuid();s.pid=getpid();
    s.v[MACHINE]=183;s.v[POINTER_BYTES]=sizeof(void *);
    s.v[UID_MATCHES]=s.uid==(uid_t)uid;s.v[PID_MATCHES]=s.pid==(pid_t)pid;s.v[TID_MATCHES]=s.callerTid==(pid_t)tid;
    need(s.v[UID_MATCHES]&&s.v[PID_MATCHES]&&s.v[TID_MATCHES]);
    need(pthread_key_create(&s.key,on_exit_value)==0);s.v[KEY_CREATED]=1;mark(&s,1);
    Token caller={.s=&s,.owner=NULL,.pass=0};
    need(pthread_getspecific(s.key)==NULL);s.v[CALLER_INITIAL_NULL]=1;
    need(pthread_setspecific(s.key,&caller)==0);s.v[CALLER_SET]=1;
    need(pthread_getspecific(s.key)==&caller);++s.v[CALLER_ISOLATION_READS];mark(&s,2);
    for(int g=0;g<2;g++){
        Worker w={.s=&s,.baseEvent=3+7*g,.tid=0,.calls=0};
        w.tokens[0]=(Token){.s=&s,.owner=&w,.pass=1};
        w.tokens[1]=(Token){.s=&s,.owner=&w,.pass=2};
        pthread_t t;
        mark(&s,w.baseEvent);
        need(pthread_create(&t,NULL,worker,&w)==0);++s.v[WORKERS_CREATED];
        need(pthread_join(t,NULL)==0);++s.v[WORKERS_JOINED];
        need(w.calls==2&&s.v[DESTRUCTOR_CALLS]==2*(g+1)&&s.v[FINAL_DESTRUCTOR_PASSES]==g+1);
        need(pthread_getspecific(s.key)==&caller);++s.v[CALLER_ISOLATION_READS];
        mark(&s,w.baseEvent+6);
        /* w and both tokens remain live through the complete join. */
    }
    need(pthread_setspecific(s.key,NULL)==0&&pthread_getspecific(s.key)==NULL);
    need(s.v[CALLER_DESTRUCTOR_CALLS]==0&&s.v[DESTRUCTOR_CALLS]==4);
    s.v[CALLER_CLEARED]=1;mark(&s,17);
    need(pthread_key_delete(s.key)==0);s.v[KEY_DELETED]=1;
    /* No use of the deleted key. */
    s.v[CALLER_RETAINED]=same_process(&s)&&gettid()==s.callerTid&&gettid()==(pid_t)tid;
    need(s.v[CALLER_RETAINED]&&s.v[CALLER_DESTRUCTOR_CALLS]==0&&s.v[DESTRUCTOR_CALLS]==4);
    mark(&s,18);s.v[EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
