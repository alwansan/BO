/* Bounded owned heap allocation, alignment and successful realloc preservation.
   No foreign memory, oversized allocation, use after free or allocator internals. */
#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, TID_MATCHES, CALLOC_CREATED, ZERO_MATCHES, A_INITIAL_BYTES, INVALID_ALIGNMENT_REJECTED, INVALID_OUTPUT_UNCHANGED, ALIGNED_CREATED, ALIGNMENT, ALIGNMENT_VERIFIED, B_BYTES, GROW_SUCCEEDED, A_GROWN_BYTES, SHRINK_SUCCEEDED, A_SHRUNK_BYTES, A_INITIAL_MATCHES, A_INITIAL_HASH, B_INITIAL_MATCHES, B_INITIAL_HASH, A_GROW_PREFIX_MATCHES, A_GROW_PREFIX_HASH, B_AFTER_GROW_MATCHES, B_AFTER_GROW_HASH, A_GROWN_MATCHES, A_GROWN_HASH, A_SHRINK_PREFIX_MATCHES, A_SHRINK_PREFIX_HASH, B_AFTER_SHRINK_MATCHES, B_AFTER_SHRINK_HASH, B_AFTER_A_FREE_MATCHES, B_AFTER_A_FREE_HASH, TOTAL_BYTES_WRITTEN, TOTAL_BYTE_COMPARISONS, A_FREED, B_FREED, CALLER_RETAINED, EVENT_COUNT, FIELD_COUNT };
enum { A_INITIAL=323, A_GROWN=1001, A_SHRUNK=127, B_SIZE=513, REQUESTED_ALIGNMENT=256, TRACE_SIZE=15 };
typedef struct {jlong v[FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[FIELD_COUNT+s->events++]=e;}
static unsigned char pattern(int g,int i){return (unsigned char)((g*59+i*23+(i/17)*37)&255);}
static void fill(State *s,unsigned char *p,int n,int g){
    for(int i=0;i<n;i++)p[i]=pattern(g,i);
    s->v[TOTAL_BYTES_WRITTEN]+=n;
}
static void verify(State *s,const unsigned char *p,int n,int g,int countIndex,int hashIndex){
    uint32_t h=UINT32_C(2166136261);
    int matches=0;
    for(int i=0;i<n;i++){
        unsigned char b=p[i];matches+=b==pattern(g,i);
        h=(h^b)*UINT32_C(16777619);
    }
    need(matches==n);
    s->v[countIndex]=matches;s->v[hashIndex]=h;
    s->v[TOTAL_BYTE_COMPARISONS]+=matches;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armheapprobe_ArmHeapProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;
    State s={0};
    s.v[MACHINE]=183;s.v[POINTER_BYTES]=sizeof(void *);
    s.v[UID_MATCHES]=getuid()==(uid_t)uid;s.v[PID_MATCHES]=getpid()==(pid_t)pid;s.v[TID_MATCHES]=gettid()==(pid_t)tid;
    need(s.v[UID_MATCHES]&&s.v[PID_MATCHES]&&s.v[TID_MATCHES]);mark(&s,1);
    unsigned char *a=calloc(17,19);
    need(a!=NULL);s.v[CALLOC_CREATED]=1;s.v[A_INITIAL_BYTES]=17*19;
    for(int i=0;i<A_INITIAL;i++)s.v[ZERO_MATCHES]+=a[i]==0;
    need(s.v[ZERO_MATCHES]==A_INITIAL);s.v[TOTAL_BYTE_COMPARISONS]+=s.v[ZERO_MATCHES];mark(&s,2);
    fill(&s,a,A_INITIAL,1);verify(&s,a,A_INITIAL,1,A_INITIAL_MATCHES,A_INITIAL_HASH);mark(&s,3);
    void *invalid=NULL;
    int rc=posix_memalign(&invalid,3,B_SIZE);
    s.v[INVALID_ALIGNMENT_REJECTED]=rc==EINVAL;s.v[INVALID_OUTPUT_UNCHANGED]=invalid==NULL;
    need(s.v[INVALID_ALIGNMENT_REJECTED]&&s.v[INVALID_OUTPUT_UNCHANGED]);mark(&s,4);
    void *aligned=NULL;
    need(posix_memalign(&aligned,REQUESTED_ALIGNMENT,B_SIZE)==0&&aligned!=NULL);
    unsigned char *b=aligned;
    s.v[ALIGNED_CREATED]=1;s.v[ALIGNMENT]=REQUESTED_ALIGNMENT;s.v[ALIGNMENT_VERIFIED]=((uintptr_t)b%REQUESTED_ALIGNMENT)==0;s.v[B_BYTES]=B_SIZE;
    need(s.v[ALIGNMENT_VERIFIED]);mark(&s,5);
    fill(&s,b,B_SIZE,2);verify(&s,b,B_SIZE,2,B_INITIAL_MATCHES,B_INITIAL_HASH);mark(&s,6);
    /* Only the returned pointer is used after a successful resize. */
    unsigned char *next=realloc(a,A_GROWN);
    if(next==NULL){free(a);free(b);return NULL;}
    a=next;s.v[GROW_SUCCEEDED]=1;s.v[A_GROWN_BYTES]=A_GROWN;mark(&s,7);
    verify(&s,a,A_INITIAL,1,A_GROW_PREFIX_MATCHES,A_GROW_PREFIX_HASH);
    verify(&s,b,B_SIZE,2,B_AFTER_GROW_MATCHES,B_AFTER_GROW_HASH);mark(&s,8);
    fill(&s,a,A_GROWN,3);verify(&s,a,A_GROWN,3,A_GROWN_MATCHES,A_GROWN_HASH);mark(&s,9);
    next=realloc(a,A_SHRUNK);
    if(next==NULL){free(a);free(b);return NULL;}
    a=next;s.v[SHRINK_SUCCEEDED]=1;s.v[A_SHRUNK_BYTES]=A_SHRUNK;mark(&s,10);
    verify(&s,a,A_SHRUNK,3,A_SHRINK_PREFIX_MATCHES,A_SHRINK_PREFIX_HASH);
    verify(&s,b,B_SIZE,2,B_AFTER_SHRINK_MATCHES,B_AFTER_SHRINK_HASH);mark(&s,11);
    free(a);a=NULL;next=NULL;s.v[A_FREED]=1;mark(&s,12);
    verify(&s,b,B_SIZE,2,B_AFTER_A_FREE_MATCHES,B_AFTER_A_FREE_HASH);mark(&s,13);
    free(b);b=NULL;aligned=NULL;s.v[B_FREED]=1;mark(&s,14);
    s.v[CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;
    need(s.v[CALLER_RETAINED]&&s.v[TOTAL_BYTES_WRITTEN]==1837&&s.v[TOTAL_BYTE_COMPARISONS]==4149);
    mark(&s,15);s.v[EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
