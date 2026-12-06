/* Only an anonymous, app-owned local message socket pair; no address or external target. */
#define _GNU_SOURCE
#include <jni.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, PAIR_CREATED, SOCKET_TYPES, FD_FLAGS, PEER_IDENTITIES, INITIAL_IDLE_A, INITIAL_IDLE_B, SEND_FIRST, SEND_OVERSIZED, SEND_THIRD, PEEK_BYTES, PEEK_HASH, FIRST_BYTES, FIRST_HASH, TRUNCATED_REPORTED_BYTES, TRUNCATED_COPIED_BYTES, TRUNCATED_HASH, TRUNCATION_FLAG, TAIL_UNTOUCHED, THIRD_BYTES, THIRD_HASH, DRAINED_B, SHUTDOWN_A, EOF_B, REVERSE_SENT, REVERSE_BYTES, REVERSE_HASH, DRAINED_A, SHUTDOWN_B, EOF_A, CLOSED_A, CLOSED_B, CALLER_RETAINED, TID_MATCHES, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=19, BUFFER_BYTES=128 };
static unsigned char pattern(unsigned g,size_t i){return (unsigned char)((g*71u+i*29u+(i>>2)*17u)&255u);}
static int exact(const unsigned char *b,size_t n,unsigned g,jlong *hash){
    uint32_t h=UINT32_C(2166136261);
    for(size_t i=0;i<n;i++){if(b[i]!=pattern(g,i))return 0;h=(h^b[i])*UINT32_C(16777619);}
    *hash=(jlong)h;return 1;
}
static int send_packet(int fd,size_t n,unsigned g,jlong *sent){
    unsigned char b[BUFFER_BYTES];if(n>sizeof(b))return 0;
    for(size_t i=0;i<n;i++)b[i]=pattern(g,i);
    ssize_t result=send(fd,b,n,MSG_NOSIGNAL);if(result!=(ssize_t)n)return 0;
    *sent=(jlong)result;return 1;
}
static int peer(int fd,uid_t uid,pid_t pid){
    struct ucred cr={0};socklen_t n=sizeof(cr);
    return getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&cr,&n)==0&&n==sizeof(cr)&&cr.uid==uid&&cr.pid==pid;
}
static int type_ok(int fd){
    int t=0;socklen_t n=sizeof(t);
    return getsockopt(fd,SOL_SOCKET,SO_TYPE,&t,&n)==0&&n==sizeof(t)&&t==SOCK_SEQPACKET;
}
static int flags_ok(int fd){
    int status=fcntl(fd,F_GETFL),descriptor=fcntl(fd,F_GETFD);
    return status>=0&&descriptor>=0&&(status&O_NONBLOCK)!=0&&(descriptor&FD_CLOEXEC)!=0;
}
static int idle(int fd){
    struct pollfd p={.fd=fd,.events=POLLIN,.revents=0};unsigned char b;
    if(poll(&p,1,0)!=0||p.revents!=0)return 0;
    errno=0;ssize_t n=recv(fd,&b,1,0);
    return n==-1&&(errno==EAGAIN||errno==EWOULDBLOCK);
}
static int eof(int fd){unsigned char b;return recv(fd,&b,1,0)==0;}
static int full_packet(int fd,int input_flags,size_t want,unsigned g,jlong *bytes,jlong *hash){
    unsigned char b[BUFFER_BYTES];memset(b,0xa5,sizeof(b));
    struct iovec io={.iov_base=b,.iov_len=sizeof(b)};
    struct msghdr msg={.msg_iov=&io,.msg_iovlen=1};
    ssize_t got=recvmsg(fd,&msg,input_flags);
    if(got!=(ssize_t)want||(msg.msg_flags&(MSG_TRUNC|MSG_CTRUNC))!=0)return 0;
    *bytes=(jlong)got;return exact(b,want,g,hash);
}
static int truncated(int fd,jlong *v){
    unsigned char b[BUFFER_BYTES];memset(b,0xa5,sizeof(b));
    struct iovec io={.iov_base=b,.iov_len=29};
    struct msghdr msg={.msg_iov=&io,.msg_iovlen=1};
    /* Linux MSG_TRUNC input requests the full record size, not the copied byte count. */
    ssize_t got=recvmsg(fd,&msg,MSG_TRUNC);
    if(got!=113)return 0;
    v[TRUNCATED_REPORTED_BYTES]=got;
    v[TRUNCATION_FLAG]=(msg.msg_flags&MSG_TRUNC)!=0&&(msg.msg_flags&MSG_CTRUNC)==0;
    if(!v[TRUNCATION_FLAG]||!exact(b,29,2,&v[TRUNCATED_HASH]))return 0;
    v[TRUNCATED_COPIED_BYTES]=29;
    for(size_t i=29;i<sizeof(b);i++)if(b[i]!=0xa5)return 0;
    v[TAIL_UNTOUCHED]=1;return 1;
}
#define CHECK(x) do{if(!(x))goto cleanup;}while(0)
#define MARK(x) do{trace[events++]=(x);}while(0)
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armseqpacketprobe_ArmSeqPacketProbe_observe(JNIEnv *env,jclass clazz,jint uid,jint pid,jint javaTid){
    (void)clazz;
    jlong v[FIELD_COUNT]={0},trace[TRACE_SIZE]={0};int events=0,fd[2]={-1,-1};
    pid_t tid=gettid();
    v[MACHINE]=183;v[POINTER_BYTES]=sizeof(void *);
    v[UID_MATCHES]=getuid()==(uid_t)uid;v[PID_MATCHES]=getpid()==(pid_t)pid;
    v[TID_MATCHES]=tid==(pid_t)javaTid;
    CHECK(v[UID_MATCHES]&&v[PID_MATCHES]&&v[TID_MATCHES]);MARK(1);
    CHECK(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_NONBLOCK|SOCK_CLOEXEC,0,fd)==0);
    v[PAIR_CREATED]=fd[0]>=0&&fd[1]>=0&&fd[0]!=fd[1];CHECK(v[PAIR_CREATED]);
    for(int i=0;i<2;i++){
        CHECK(type_ok(fd[i]));v[SOCKET_TYPES]++;
        CHECK(flags_ok(fd[i]));v[FD_FLAGS]++;
        CHECK(peer(fd[i],(uid_t)uid,(pid_t)pid));v[PEER_IDENTITIES]++;
    }
    MARK(2);
    v[INITIAL_IDLE_A]=idle(fd[0]);v[INITIAL_IDLE_B]=idle(fd[1]);
    CHECK(v[INITIAL_IDLE_A]&&v[INITIAL_IDLE_B]);MARK(3);
    CHECK(send_packet(fd[0],37,1,&v[SEND_FIRST]));MARK(4);
    CHECK(send_packet(fd[0],113,2,&v[SEND_OVERSIZED]));MARK(5);
    CHECK(send_packet(fd[0],41,3,&v[SEND_THIRD]));MARK(6);
    CHECK(full_packet(fd[1],MSG_PEEK,37,1,&v[PEEK_BYTES],&v[PEEK_HASH]));MARK(7);
    CHECK(full_packet(fd[1],0,37,1,&v[FIRST_BYTES],&v[FIRST_HASH]));MARK(8);
    CHECK(truncated(fd[1],v));MARK(9);
    CHECK(full_packet(fd[1],0,41,3,&v[THIRD_BYTES],&v[THIRD_HASH]));MARK(10);
    v[DRAINED_B]=idle(fd[1]);CHECK(v[DRAINED_B]);MARK(11);
    v[SHUTDOWN_A]=shutdown(fd[0],SHUT_WR)==0;CHECK(v[SHUTDOWN_A]);MARK(12);
    v[EOF_B]=eof(fd[1]);CHECK(v[EOF_B]);MARK(13);
    CHECK(send_packet(fd[1],23,4,&v[REVERSE_SENT]));MARK(14);
    CHECK(full_packet(fd[0],0,23,4,&v[REVERSE_BYTES],&v[REVERSE_HASH]));MARK(15);
    v[DRAINED_A]=idle(fd[0]);CHECK(v[DRAINED_A]);MARK(16);
    v[SHUTDOWN_B]=shutdown(fd[1],SHUT_WR)==0;CHECK(v[SHUTDOWN_B]);MARK(17);
    v[EOF_A]=eof(fd[0]);CHECK(v[EOF_A]);MARK(18);
    int rc=close(fd[0]);fd[0]=-1;v[CLOSED_A]=rc==0;
    rc=close(fd[1]);fd[1]=-1;v[CLOSED_B]=rc==0;
    v[CALLER_RETAINED]=tid==gettid()&&getuid()==(uid_t)uid&&getpid()==(pid_t)pid;
    v[TID_MATCHES]=v[TID_MATCHES]&&gettid()==(pid_t)javaTid;
    CHECK(v[CLOSED_A]&&v[CLOSED_B]&&v[CALLER_RETAINED]&&v[TID_MATCHES]);MARK(19);
cleanup:
    for(int i=0;i<2;i++)if(fd[i]>=0)(void)close(fd[i]);
    v[EVENT_COUNT]=events;
    jlong out[FIELD_COUNT+TRACE_SIZE];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=v[i];
    for(int i=0;i<TRACE_SIZE;i++)out[FIELD_COUNT+i]=trace[i];
    jlongArray a=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(a!=NULL)(*env)->SetLongArrayRegion(env,a,0,FIELD_COUNT+TRACE_SIZE,out);
    return a;
}
