/* Fixed, owned monotonic timerfd; serial one-shot cancellation and rearm. */
#include <jni.h>
#include <sys/timerfd.h>
#include <sys/types.h>
#include <time.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, TIMER_CREATED, FD_FLAGS, INITIAL_IDLE, INITIAL_DISARMED, ARMS, DISARMS, PENDING_BEFORE_CANCEL, REMAINING_ON_CANCEL, AFTER_PENDING_CANCEL_IDLE, AFTER_PENDING_CANCEL_DISARMED, FIRST_READY, FIRST_COUNT, FIRST_DRAINED, FIRST_DISARMED, UNREAD_READY, UNREAD_DISARMED, AFTER_UNREAD_CANCEL_IDLE, AFTER_UNREAD_CANCEL_DISARMED, ABSOLUTE_ARM, FINAL_READY, FINAL_COUNT, FINAL_DRAINED, FINAL_DISARMED, FD_CLOSED, CALLER_RETAINED, TID_MATCHES, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=19 };
static int zero_time(struct timespec t){return t.tv_sec==0&&t.tv_nsec==0;}
static int positive_time(struct timespec t){
    return t.tv_sec>=0&&t.tv_nsec>=0&&t.tv_nsec<1000000000L&&!zero_time(t);
}
static int state(int fd,int pending){
    struct itimerspec t={0};
    return timerfd_gettime(fd,&t)==0&&zero_time(t.it_interval)&&
        (pending?positive_time(t.it_value):zero_time(t.it_value));
}
static int idle(int fd){
    struct pollfd p={.fd=fd,.events=POLLIN,.revents=0};
    uint64_t value=0;
    if(poll(&p,1,0)!=0||p.revents!=0)return 0;
    errno=0;
    return read(fd,&value,sizeof(value))==-1&&errno==EAGAIN;
}
static int ready(int fd){
    struct pollfd p={.fd=fd,.events=POLLIN,.revents=0};
    return poll(&p,1,2000)==1&&p.revents==POLLIN;
}
static int take(int fd,jlong *count){
    uint64_t n=0;
    if(read(fd,&n,sizeof(n))!=(ssize_t)sizeof(n)||n!=1)return 0;
    *count=(jlong)n;return 1;
}
static int relative(int fd,time_t sec,long ns){
    struct itimerspec t={.it_interval={0,0},.it_value={sec,ns}};
    return timerfd_settime(fd,0,&t,NULL)==0;
}
static int absolute_short(int fd){
    struct timespec now={0};
    if(clock_gettime(CLOCK_MONOTONIC,&now)!=0)return 0;
    now.tv_nsec+=50000000L;
    if(now.tv_nsec>=1000000000L){now.tv_nsec-=1000000000L;now.tv_sec++;}
    struct itimerspec t={.it_interval={0,0},.it_value=now};
    return timerfd_settime(fd,TFD_TIMER_ABSTIME,&t,NULL)==0;
}
#define CHECK(x) do{if(!(x))goto cleanup;}while(0)
#define MARK(x) do{trace[events++]=(x);}while(0)
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armtimerfdprobe_ArmTimerFdProbe_observe(JNIEnv *env,jclass clazz,jint uid,jint pid,jint javaTid){
    (void)clazz;
    jlong v[FIELD_COUNT]={0},trace[TRACE_SIZE]={0};int events=0,fd=-1;
    pid_t tid=gettid();
    struct itimerspec zero={0},old={0};
    v[MACHINE]=183;v[POINTER_BYTES]=sizeof(void *);
    v[UID_MATCHES]=getuid()==(uid_t)uid;v[PID_MATCHES]=getpid()==(pid_t)pid;
    v[TID_MATCHES]=tid==(pid_t)javaTid;
    CHECK(v[UID_MATCHES]&&v[PID_MATCHES]&&v[TID_MATCHES]);MARK(1);
    fd=timerfd_create(CLOCK_MONOTONIC,TFD_NONBLOCK|TFD_CLOEXEC);
    v[TIMER_CREATED]=fd>=0;CHECK(v[TIMER_CREATED]);
    int status=fcntl(fd,F_GETFL),descriptor=fcntl(fd,F_GETFD);
    v[FD_FLAGS]=status>=0&&descriptor>=0&&(status&O_NONBLOCK)!=0&&(descriptor&FD_CLOEXEC)!=0;
    CHECK(v[FD_FLAGS]);MARK(2);
    v[INITIAL_DISARMED]=state(fd,0);v[INITIAL_IDLE]=idle(fd);
    CHECK(v[INITIAL_DISARMED]&&v[INITIAL_IDLE]);MARK(3);
    CHECK(relative(fd,60,0));v[ARMS]++;MARK(4);
    v[PENDING_BEFORE_CANCEL]=state(fd,1)&&idle(fd);
    CHECK(v[PENDING_BEFORE_CANCEL]);MARK(5);
    CHECK(timerfd_settime(fd,0,&zero,&old)==0);v[DISARMS]++;
    v[REMAINING_ON_CANCEL]=zero_time(old.it_interval)&&positive_time(old.it_value);
    CHECK(v[REMAINING_ON_CANCEL]);MARK(6);
    v[AFTER_PENDING_CANCEL_DISARMED]=state(fd,0);v[AFTER_PENDING_CANCEL_IDLE]=idle(fd);
    CHECK(v[AFTER_PENDING_CANCEL_DISARMED]&&v[AFTER_PENDING_CANCEL_IDLE]);MARK(7);
    CHECK(relative(fd,0,50000000L));v[ARMS]++;MARK(8);
    v[FIRST_READY]=ready(fd);CHECK(v[FIRST_READY]);MARK(9);
    CHECK(take(fd,&v[FIRST_COUNT]));MARK(10);
    v[FIRST_DRAINED]=idle(fd);v[FIRST_DISARMED]=state(fd,0);
    CHECK(v[FIRST_DRAINED]&&v[FIRST_DISARMED]);MARK(11);
    CHECK(relative(fd,0,50000000L));v[ARMS]++;MARK(12);
    v[UNREAD_READY]=ready(fd);v[UNREAD_DISARMED]=state(fd,0);
    CHECK(v[UNREAD_READY]&&v[UNREAD_DISARMED]);MARK(13);
    /* Actual readable one-shot counter intentionally left unread. */
    CHECK(timerfd_settime(fd,0,&zero,NULL)==0);v[DISARMS]++;MARK(14);
    v[AFTER_UNREAD_CANCEL_DISARMED]=state(fd,0);v[AFTER_UNREAD_CANCEL_IDLE]=idle(fd);
    CHECK(v[AFTER_UNREAD_CANCEL_DISARMED]&&v[AFTER_UNREAD_CANCEL_IDLE]);MARK(15);
    v[ABSOLUTE_ARM]=absolute_short(fd);CHECK(v[ABSOLUTE_ARM]);v[ARMS]++;MARK(16);
    v[FINAL_READY]=ready(fd);CHECK(v[FINAL_READY]&&take(fd,&v[FINAL_COUNT]));MARK(17);
    v[FINAL_DRAINED]=idle(fd);v[FINAL_DISARMED]=state(fd,0);
    CHECK(v[FINAL_DRAINED]&&v[FINAL_DISARMED]);MARK(18);
    int close_rc=close(fd);fd=-1;v[FD_CLOSED]=close_rc==0;
    v[CALLER_RETAINED]=gettid()==tid&&getuid()==(uid_t)uid&&getpid()==(pid_t)pid;
    v[TID_MATCHES]=v[TID_MATCHES]&&gettid()==(pid_t)javaTid;
    CHECK(v[FD_CLOSED]&&v[CALLER_RETAINED]&&v[TID_MATCHES]);MARK(19);
cleanup:
    if(fd>=0)(void)close(fd);
    v[EVENT_COUNT]=events;
    jlong out[FIELD_COUNT+TRACE_SIZE];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=v[i];
    for(int i=0;i<TRACE_SIZE;i++)out[FIELD_COUNT+i]=trace[i];
    jlongArray a=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(a!=NULL)(*env)->SetLongArrayRegion(env,a,0,FIELD_COUNT+TRACE_SIZE,out);
    return a;
}
