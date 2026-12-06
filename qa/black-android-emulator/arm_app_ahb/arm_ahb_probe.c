/* App-owned native RGBA HardwareBuffer; sequential CPU locks only.
   Never touch row padding, retain a mapping after unlock, or access a retired reference. */
#include <jni.h>
#include <android/hardware_buffer.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_SUPPORTED, F_ALLOCATED, F_WIDTH, F_HEIGHT, F_LAYERS, F_RGBA_FORMAT_VERIFIED, F_CPU_USAGE_VERIFIED, F_DESCRIPTIONS_VERIFIED, F_STRIDE_BOUNDS_VERIFIED, F_RETAINED_DESCRIPTION_MATCHES, F_EXTRA_REFERENCE_ACQUIRED, F_ORIGINAL_REFERENCE_RELEASED, F_RETAINED_REFERENCE_RELEASED, F_PLANE_WRITE_LOCKS, F_SINGLE_PLANE_LAYOUTS, F_PIXEL_STRIDE_MATCHES, F_ROW_STRIDE_MATCHES, F_DIRECT_READ_LOCKS, F_UNLOCKS, F_GENERATION1_BYTES_WRITTEN, F_GENERATION1_MATCHES, F_GENERATION1_HASH, F_GENERATION2_BYTES_WRITTEN, F_GENERATION2_MATCHES, F_GENERATION2_HASH, F_TOTAL_LOGICAL_BYTES_WRITTEN, F_TOTAL_LOGICAL_BYTE_COMPARISONS, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { WIDTH=17, HEIGHT=9, PIXEL_BYTES=4, MAX_STRIDE_PIXELS=1024, TRACE_SIZE=21 };
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;}
static const uint64_t CPU_USAGE=AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN|AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN;
static unsigned char pattern(int g,int y,int x,int k){
    return (unsigned char)((g*53+y*19+x*11+k*67)&255);
}
static AHardwareBuffer_Desc describe(State *s,AHardwareBuffer *b){
    AHardwareBuffer_Desc d={0};
    AHardwareBuffer_describe(b,&d);
    need(d.width==WIDTH&&d.height==HEIGHT&&d.layers==1&&d.format==AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM);
    need((d.usage&CPU_USAGE)==CPU_USAGE);
    need(d.stride>=WIDTH&&d.stride<=MAX_STRIDE_PIXELS);
    ++s->v[F_DESCRIPTIONS_VERIFIED];++s->v[F_STRIDE_BOUNDS_VERIFIED];
    return d;
}
static void write_pixels(State *s,AHardwareBuffer *b,uint32_t stride,int g,int event,int bytesIndex){
    AHardwareBuffer_Planes planes={0};
    need(AHardwareBuffer_lockPlanes(b,AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN,-1,NULL,&planes)==0);
    ++s->v[F_PLANE_WRITE_LOCKS];
    need(planes.planeCount==1&&planes.planes[0].data!=NULL);++s->v[F_SINGLE_PLANE_LAYOUTS];
    need(planes.planes[0].pixelStride==PIXEL_BYTES);++s->v[F_PIXEL_STRIDE_MATCHES];
    need(planes.planes[0].rowStride==stride*PIXEL_BYTES);++s->v[F_ROW_STRIDE_MATCHES];
    mark(s,event);
    unsigned char *data=planes.planes[0].data;
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)for(int k=0;k<PIXEL_BYTES;k++){
        size_t offset=(size_t)y*planes.planes[0].rowStride+(size_t)x*PIXEL_BYTES+(size_t)k;
        data[offset]=pattern(g,y,x,k);++s->v[bytesIndex];++s->v[F_TOTAL_LOGICAL_BYTES_WRITTEN];
    }
    mark(s,event+1);
    need(AHardwareBuffer_unlock(b,NULL)==0);++s->v[F_UNLOCKS];mark(s,event+2);
}
static void read_pixels(State *s,AHardwareBuffer *b,uint32_t stride,int g,int event,int matchesIndex,int hashIndex){
    void *mapping=NULL;
    need(AHardwareBuffer_lock(b,AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN,-1,NULL,&mapping)==0&&mapping!=NULL);
    ++s->v[F_DIRECT_READ_LOCKS];mark(s,event);
    const unsigned char *data=mapping;
    int matches=0;uint32_t h=UINT32_C(2166136261);
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++)for(int k=0;k<PIXEL_BYTES;k++){
        size_t offset=((size_t)y*stride+(size_t)x)*PIXEL_BYTES+(size_t)k;
        unsigned char v=data[offset];matches+=v==pattern(g,y,x,k);h=(h^v)*UINT32_C(16777619);
    }
    need(matches==WIDTH*HEIGHT*PIXEL_BYTES);
    s->v[matchesIndex]=matches;s->v[hashIndex]=h;s->v[F_TOTAL_LOGICAL_BYTE_COMPARISONS]+=matches;
    mark(s,event+1);
    need(AHardwareBuffer_unlock(b,NULL)==0);++s->v[F_UNLOCKS];mark(s,event+2);
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armahbprobe_ArmAhbProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    need(s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    AHardwareBuffer_Desc requested={.width=WIDTH,.height=HEIGHT,.layers=1,.format=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,.usage=CPU_USAGE};
    need(AHardwareBuffer_isSupported(&requested)==1);s.v[F_SUPPORTED]=1;mark(&s,2);
    AHardwareBuffer *original=NULL;
    need(AHardwareBuffer_allocate(&requested,&original)==0&&original!=NULL);
    s.v[F_ALLOCATED]=1;mark(&s,3);
    AHardwareBuffer_Desc d=describe(&s,original);
    s.v[F_WIDTH]=d.width;s.v[F_HEIGHT]=d.height;s.v[F_LAYERS]=d.layers;
    s.v[F_RGBA_FORMAT_VERIFIED]=1;s.v[F_CPU_USAGE_VERIFIED]=1;mark(&s,4);
    write_pixels(&s,original,d.stride,1,5,F_GENERATION1_BYTES_WRITTEN);
    AHardwareBuffer_acquire(original);
    AHardwareBuffer *retained=original;s.v[F_EXTRA_REFERENCE_ACQUIRED]=1;mark(&s,8);
    AHardwareBuffer_release(original);original=NULL;s.v[F_ORIGINAL_REFERENCE_RELEASED]=1;mark(&s,9);
    AHardwareBuffer_Desc r=describe(&s,retained);
    need(r.width==d.width&&r.height==d.height&&r.layers==d.layers&&r.format==d.format&&r.usage==d.usage&&r.stride==d.stride);
    s.v[F_RETAINED_DESCRIPTION_MATCHES]=1;mark(&s,10);
    read_pixels(&s,retained,r.stride,1,11,F_GENERATION1_MATCHES,F_GENERATION1_HASH);
    write_pixels(&s,retained,r.stride,2,14,F_GENERATION2_BYTES_WRITTEN);
    read_pixels(&s,retained,r.stride,2,17,F_GENERATION2_MATCHES,F_GENERATION2_HASH);
    AHardwareBuffer_release(retained);retained=NULL;s.v[F_RETAINED_REFERENCE_RELEASED]=1;mark(&s,20);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;
    need(s.v[F_CALLER_RETAINED]&&s.v[F_TOTAL_LOGICAL_BYTES_WRITTEN]==1224&&s.v[F_TOTAL_LOGICAL_BYTE_COMPARISONS]==1224&&s.v[F_UNLOCKS]==4);
    mark(&s,21);s.v[F_EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
