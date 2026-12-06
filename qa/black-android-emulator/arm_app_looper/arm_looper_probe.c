/* Owned non-callback ALooper registration epochs on one native pthread. */
#include <jni.h>
#include <android/looper.h>
#include <sys/eventfd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, WORKER_DISTINCT, WORKER_IDENTITY, FRESH_LOOPER, LOOPER_PREPARED, FD_FLAGS, ADDS, WRITES, READINESS, FIRST_ID, FIRST_VALUE, DRAINED_FIRST, REMOVED_WHILE_READABLE, IDLE_AFTER_REMOVE, PENDING_VALUE, DRAINED_DETACHED, SECOND_ID, SECOND_VALUE, DRAINED_SECOND, REMOVES, FINAL_IDLE, FD_CLOSED, WORKER_CREATED, WORKER_JOINED, TID_MATCHES, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=20 };
typedef struct {
    jlong v[FIELD_COUNT], trace[TRACE_SIZE];
    int events;
    uid_t uid;
    pid_t pid, caller_tid;
} State;
static void mark(State *s,int event) {
    if(s->events>=TRACE_SIZE)abort();
    s->trace[s->events++]=event;
}
static int ready(int fd,int ident,void *tag) {
    for(int i=0;i<8;i++) {
        int got=-1, events=0; void *data=NULL;
        int r=ALooper_pollOnce(1000,&got,&events,&data);
        if(r==ALOOPER_POLL_WAKE)continue;
        return r==ident&&got==fd&&events==ALOOPER_EVENT_INPUT&&data==tag;
    }
    return 0;
}
static int idle(void) {
    for(int i=0;i<8;i++) {
        int fd=-1, events=0; void *data=NULL;
        int r=ALooper_pollOnce(200,&fd,&events,&data);
        if(r==ALOOPER_POLL_WAKE)continue;
        return r==ALOOPER_POLL_TIMEOUT;
    }
    return 0;
}
static int put(int fd,uint64_t value) { return write(fd,&value,sizeof(value))==(ssize_t)sizeof(value); }
static int take(int fd,uint64_t *value) { return read(fd,value,sizeof(*value))==(ssize_t)sizeof(*value); }
static int drained(int fd) { uint64_t v;errno=0;return read(fd,&v,sizeof(v))==-1&&errno==EAGAIN; }
#define CHECK(x) do { if(!(x))goto cleanup; } while(0)
static void *worker(void *arg) {
    State *s=arg;
    ALooper *looper=NULL;
    int fd=-1, registered=0, tag1=101, tag2=202;
    uint64_t value=0;
    struct pollfd pfd;
    s->v[WORKER_DISTINCT]=gettid()!=s->caller_tid;
    s->v[WORKER_IDENTITY]=getuid()==s->uid&&getpid()==s->pid;
    CHECK(s->v[WORKER_DISTINCT]&&s->v[WORKER_IDENTITY]);mark(s,2);
    s->v[FRESH_LOOPER]=ALooper_forThread()==NULL;CHECK(s->v[FRESH_LOOPER]);
    looper=ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    s->v[LOOPER_PREPARED]=looper!=NULL&&ALooper_forThread()==looper;CHECK(s->v[LOOPER_PREPARED]);mark(s,3);
    fd=eventfd(0,EFD_NONBLOCK|EFD_CLOEXEC);CHECK(fd>=0);
    int status=fcntl(fd,F_GETFL), descriptor=fcntl(fd,F_GETFD);
    s->v[FD_FLAGS]=status>=0&&descriptor>=0&&(status&O_NONBLOCK)!=0&&(descriptor&FD_CLOEXEC)!=0;
    CHECK(s->v[FD_FLAGS]);mark(s,4);
    CHECK(ALooper_addFd(looper,fd,101,ALOOPER_EVENT_INPUT,NULL,&tag1)==1);
    registered=1;s->v[ADDS]++;mark(s,5);
    CHECK(put(fd,3));s->v[WRITES]++;
    CHECK(put(fd,5));s->v[WRITES]++;mark(s,6);
    CHECK(ready(fd,101,&tag1));s->v[READINESS]++;s->v[FIRST_ID]=101;mark(s,7);
    CHECK(take(fd,&value));s->v[FIRST_VALUE]=(jlong)value;CHECK(value==8);
    s->v[DRAINED_FIRST]=drained(fd);CHECK(s->v[DRAINED_FIRST]);mark(s,8);
    CHECK(put(fd,11));s->v[WRITES]++;
    pfd=(struct pollfd){.fd=fd,.events=POLLIN,.revents=0};
    CHECK(poll(&pfd,1,0)==1&&pfd.revents==POLLIN);mark(s,9);
    CHECK(ALooper_removeFd(looper,fd)==1);
    registered=0;s->v[REMOVES]++;s->v[REMOVED_WHILE_READABLE]=1;mark(s,10);
    s->v[IDLE_AFTER_REMOVE]=idle();CHECK(s->v[IDLE_AFTER_REMOVE]);mark(s,11);
    CHECK(take(fd,&value));s->v[PENDING_VALUE]=(jlong)value;CHECK(value==11);
    s->v[DRAINED_DETACHED]=drained(fd);CHECK(s->v[DRAINED_DETACHED]);mark(s,12);
    CHECK(ALooper_addFd(looper,fd,202,ALOOPER_EVENT_INPUT,NULL,&tag2)==1);
    registered=1;s->v[ADDS]++;mark(s,13);
    CHECK(put(fd,13));s->v[WRITES]++;mark(s,14);
    CHECK(ready(fd,202,&tag2));s->v[READINESS]++;s->v[SECOND_ID]=202;mark(s,15);
    CHECK(take(fd,&value));s->v[SECOND_VALUE]=(jlong)value;CHECK(value==13);
    s->v[DRAINED_SECOND]=drained(fd);CHECK(s->v[DRAINED_SECOND]);mark(s,16);
    CHECK(ALooper_removeFd(looper,fd)==1);
    registered=0;s->v[REMOVES]++;mark(s,17);
    s->v[FINAL_IDLE]=idle();CHECK(s->v[FINAL_IDLE]);mark(s,18);
    int close_rc=close(fd);fd=-1;
    s->v[FD_CLOSED]=close_rc==0;CHECK(s->v[FD_CLOSED]);mark(s,19);
cleanup:
    if(registered&&looper!=NULL&&fd>=0)(void)ALooper_removeFd(looper,fd);
    if(fd>=0)(void)close(fd);
    /* The looper is thread-associated, never exported or shared; no extra acquired reference. */
    return NULL;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armlooperprobe_ArmLooperProbe_observe(JNIEnv *env,jclass clazz,jint uid,jint pid,jint tid) {
    (void)clazz;
    State s={0};s.uid=(uid_t)uid;s.pid=(pid_t)pid;s.caller_tid=gettid();
    s.v[MACHINE]=183;s.v[POINTER_BYTES]=sizeof(void *);
    s.v[UID_MATCHES]=getuid()==s.uid;s.v[PID_MATCHES]=getpid()==s.pid;
    s.v[TID_MATCHES]=s.caller_tid==(pid_t)tid;
    if(s.v[UID_MATCHES]&&s.v[PID_MATCHES]&&s.v[TID_MATCHES]){
        mark(&s,1);
        pthread_t thread;
        if(pthread_create(&thread,NULL,worker,&s)==0){
            s.v[WORKER_CREATED]=1;
            /* Never let worker access stack state after return. */
            if(pthread_join(thread,NULL)!=0)abort();
            s.v[WORKER_JOINED]=1;
            if(s.events==19&&s.v[FD_CLOSED])mark(&s,20);
        }
    }
    s.v[TID_MATCHES]=s.v[TID_MATCHES]&&gettid()==s.caller_tid;
    s.v[EVENT_COUNT]=s.events;
    jlong out[FIELD_COUNT+TRACE_SIZE];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=s.v[i];
    for(int i=0;i<TRACE_SIZE;i++)out[FIELD_COUNT+i]=s.trace[i];
    jlongArray a=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(a!=NULL)(*env)->SetLongArrayRegion(env,a,0,FIELD_COUNT+TRACE_SIZE,out);
    return a;
}
