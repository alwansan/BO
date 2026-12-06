/* Bounded app-owned zlib streams; never accept decoded bytes before stream-end.
   Fixtures generated here, never read from an external or game asset. */
#include <jni.h>
#include <zlib.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_COMPRESSED_STREAMS, F_BOUNDED_COMPRESSED_STREAMS, F_INFLATE_INITIALIZED, F_DECODE_ATTEMPTS, F_INPUT_CHUNKED_ATTEMPTS, F_OUTPUT_CHUNKED_ATTEMPTS, F_COMPLETE_STREAMS, F_TRUNCATED_REJECTED, F_BAD_CHECKSUM_REJECTED, F_RESET_CALLS, F_RESET_TOTALS_ZERO, F_ACCEPTED_PAYLOADS, F_REJECTED_PAYLOADS, F_A_COMPLETE_MATCHES, F_A_COMPLETE_HASH, F_A_TRUNCATED_MATCHES, F_A_TRUNCATED_HASH, F_A_CORRUPT_MATCHES, F_A_CORRUPT_HASH, F_B_COMPLETE_MATCHES, F_B_COMPLETE_HASH, F_ALL_INPUT_CONSUMED, F_TAIL_CHECKS, F_TAIL_BYTE_COMPARISONS, F_TOTAL_BYTE_COMPARISONS, F_INFLATE_ENDED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { PAYLOAD_SIZE=1024, COMPRESSED_CAPACITY=1100, TAIL_SIZE=32, INPUT_CHUNK=13, OUTPUT_CHUNK=31, TRACE_SIZE=16 };
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;}
static unsigned char pattern(int g,int i){return (unsigned char)((g*41+(i%32)*7+(i/256)*13)&255);}
static uInt compress_fixture(State *s,Bytef *dst,int generation){
    Bytef data[PAYLOAD_SIZE];
    for(int i=0;i<PAYLOAD_SIZE;i++)data[i]=pattern(generation,i);
    uLongf len=COMPRESSED_CAPACITY;
    need(compressBound(PAYLOAD_SIZE)<=len);
    need(compress2(dst,&len,data,PAYLOAD_SIZE,Z_BEST_SPEED)==Z_OK);
    ++s->v[F_COMPRESSED_STREAMS];
    need(len>4&&len<PAYLOAD_SIZE&&len<=COMPRESSED_CAPACITY);
    ++s->v[F_BOUNDED_COMPRESSED_STREAMS];return (uInt)len;
}
static void reset_stream(State *s,z_stream *z){
    need(inflateReset(z)==Z_OK);++s->v[F_RESET_CALLS];
    need(z->total_in==0&&z->total_out==0);++s->v[F_RESET_TOTALS_ZERO];
    z->next_in=Z_NULL;z->avail_in=0;z->next_out=Z_NULL;z->avail_out=0;
}
static void decode(State *s,z_stream *z,Bytef *input,uInt size,int generation,int expected,
                   int matchesIndex,int hashIndex){
    Bytef dst[PAYLOAD_SIZE+TAIL_SIZE];memset(dst,0xa5,sizeof(dst));
    need(z->total_in==0&&z->total_out==0);
    z->next_in=Z_NULL;z->avail_in=0;z->next_out=Z_NULL;z->avail_out=0;
    uInt fed=0;int feeds=0,windows=0,rc=Z_OK,terminal=0;
    ++s->v[F_DECODE_ATTEMPTS];
    for(int step=0;step<2048;step++){
        if(z->avail_in==0&&fed<size){
            uInt amount=size-fed;if(amount>INPUT_CHUNK)amount=INPUT_CHUNK;
            z->next_in=input+fed;z->avail_in=amount;fed+=amount;++feeds;
        }
        if(z->avail_out==0){
            need(z->total_out<=PAYLOAD_SIZE);
            // Bounded extra window permits trailer processing; any excess
            // produced byte fails before acceptance.
            uLong room=PAYLOAD_SIZE+TAIL_SIZE/2-z->total_out;
            uInt amount=(uInt)(room>OUTPUT_CHUNK?OUTPUT_CHUNK:room);
            need(amount>0);z->next_out=dst+z->total_out;z->avail_out=amount;++windows;
        }
        uLong beforeIn=z->total_in,beforeOut=z->total_out;
        rc=inflate(z,Z_NO_FLUSH);
        need(z->total_in<=size&&z->total_out<=PAYLOAD_SIZE);
        if(rc==Z_STREAM_END||rc==Z_DATA_ERROR){terminal=1;break;}
        need(rc==Z_OK||rc==Z_BUF_ERROR);
        if(rc==Z_BUF_ERROR&&fed==size&&z->avail_in==0&&z->avail_out>0&&
           z->total_in==beforeIn&&z->total_out==beforeOut){terminal=1;break;}
    }
    need(terminal&&rc==expected&&fed==size&&z->avail_in==0&&z->total_in==size&&z->total_out==PAYLOAD_SIZE);
    need(feeds>1&&windows>1);++s->v[F_INPUT_CHUNKED_ATTEMPTS];++s->v[F_OUTPUT_CHUNKED_ATTEMPTS];
    ++s->v[F_ALL_INPUT_CONSUMED];
    int matches=0;uint32_t h=UINT32_C(2166136261);
    for(int i=0;i<PAYLOAD_SIZE;i++){
        Bytef b=dst[i];matches+=b==pattern(generation,i);h=(h^b)*UINT32_C(16777619);
    }
    need(matches==PAYLOAD_SIZE);
    s->v[matchesIndex]=matches;s->v[hashIndex]=h;s->v[F_TOTAL_BYTE_COMPARISONS]+=matches;
    for(int i=PAYLOAD_SIZE;i<PAYLOAD_SIZE+TAIL_SIZE;i++){
        need(dst[i]==0xa5);++s->v[F_TAIL_BYTE_COMPARISONS];
    }
    ++s->v[F_TAIL_CHECKS];
    if(rc==Z_STREAM_END){++s->v[F_COMPLETE_STREAMS];++s->v[F_ACCEPTED_PAYLOADS];}
    else{
        ++s->v[F_REJECTED_PAYLOADS];
        if(rc==Z_BUF_ERROR)++s->v[F_TRUNCATED_REJECTED];
        else if(rc==Z_DATA_ERROR)++s->v[F_BAD_CHECKSUM_REJECTED];
        else need(0);
    }
    // Do not retain pointers into this function's stack.
    z->next_out=Z_NULL;z->avail_out=0;z->next_in=Z_NULL;z->avail_in=0;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armzlibprobe_ArmZlibProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    need(s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    Bytef a[COMPRESSED_CAPACITY],b[COMPRESSED_CAPACITY];
    uInt na=compress_fixture(&s,a,1);mark(&s,2);
    uInt nb=compress_fixture(&s,b,2);mark(&s,3);
    z_stream z={0};need(inflateInit(&z)==Z_OK);s.v[F_INFLATE_INITIALIZED]=1;mark(&s,4);
    decode(&s,&z,a,na,1,Z_STREAM_END,F_A_COMPLETE_MATCHES,F_A_COMPLETE_HASH);mark(&s,5);
    reset_stream(&s,&z);mark(&s,6);
    // Plaintext match is insufficient without the final trailer byte.
    decode(&s,&z,a,na-1,1,Z_BUF_ERROR,F_A_TRUNCATED_MATCHES,F_A_TRUNCATED_HASH);mark(&s,7);
    need(s.v[F_ACCEPTED_PAYLOADS]==1&&s.v[F_REJECTED_PAYLOADS]==1);mark(&s,8);
    reset_stream(&s,&z);mark(&s,9);a[na-1]^=1;
    decode(&s,&z,a,na,1,Z_DATA_ERROR,F_A_CORRUPT_MATCHES,F_A_CORRUPT_HASH);mark(&s,10);
    need(s.v[F_ACCEPTED_PAYLOADS]==1&&s.v[F_REJECTED_PAYLOADS]==2);mark(&s,11);
    reset_stream(&s,&z);mark(&s,12);
    decode(&s,&z,b,nb,2,Z_STREAM_END,F_B_COMPLETE_MATCHES,F_B_COMPLETE_HASH);mark(&s,13);
    need(s.v[F_ACCEPTED_PAYLOADS]==2&&s.v[F_REJECTED_PAYLOADS]==2&&s.v[F_TOTAL_BYTE_COMPARISONS]==4096&&s.v[F_TAIL_BYTE_COMPARISONS]==128);mark(&s,14);
    need(inflateEnd(&z)==Z_OK);s.v[F_INFLATE_ENDED]=1;mark(&s,15);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;need(s.v[F_CALLER_RETAINED]);
    mark(&s,16);s.v[F_EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
