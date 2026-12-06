/* CPU-only, serial, app-owned RGBA HardwareBuffer. No pointer or handle escapes JNI. */
#include <jni.h>
#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>

#if !defined(__x86_64__)
#error Intentionally x86_64-only synthetic probe.
#endif
enum { W=13,H=9,CHANNELS=4 };
enum { MACHINE,PTR,UID,PID,WIDTH,HEIGHT,LAYERS,FORMAT,CPU_USAGE,DESC_STRIDE,
       LOCK_CODE,PLANES,PIXEL_STRIDE,ROW_STRIDE,WRITTEN,MATCHED,HASH,UNLOCK_CODE,ACQUIRED,RELEASED,COUNT };
static unsigned char expected(int g,int x,int y,int channel){
    return (unsigned char)((g*71+x*13+y*29+channel*37)&255);
}
JNIEXPORT jlongArray JNICALL
Java_org_blacklab_hwbuffer_HardwareProbe_observe(JNIEnv *env,jclass cls,jobject obj,jint gen,jboolean write,jint uid,jint pid){
    (void)cls;
    if(!obj||(gen!=1&&gen!=2)||getuid()!=(uid_t)uid||getpid()!=(pid_t)pid)return NULL;
    jlong v[COUNT]={0};
    v[MACHINE]=62;v[PTR]=sizeof(void *);v[UID]=1;v[PID]=1;v[LOCK_CODE]=-9999;v[UNLOCK_CODE]=-9999;
    AHardwareBuffer *buffer=AHardwareBuffer_fromHardwareBuffer(env,obj);
    if((*env)->ExceptionCheck(env))return NULL;
    if(!buffer)goto finish;
    AHardwareBuffer_acquire(buffer);v[ACQUIRED]=1;
    AHardwareBuffer_Desc d={0};
    AHardwareBuffer_describe(buffer,&d);
    v[WIDTH]=d.width;v[HEIGHT]=d.height;v[LAYERS]=d.layers;v[FORMAT]=d.format;v[DESC_STRIDE]=d.stride;
    v[CPU_USAGE]=(d.usage&AHARDWAREBUFFER_USAGE_CPU_READ_MASK)==AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN
        &&(d.usage&AHARDWAREBUFFER_USAGE_CPU_WRITE_MASK)==AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN;
    if(d.width!=W||d.height!=H||d.layers!=1||d.format!=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM
        ||!v[CPU_USAGE]||d.stride<W||d.stride>4096)goto release;
    AHardwareBuffer_Planes p={0};
    uint64_t usage=write?AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN:AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN;
    v[LOCK_CODE]=AHardwareBuffer_lockPlanes(buffer,usage,-1,NULL,&p);
    if(v[LOCK_CODE]!=0)goto release;
    v[PLANES]=p.planeCount;
    if(p.planeCount==1){
        v[PIXEL_STRIDE]=p.planes[0].pixelStride;v[ROW_STRIDE]=p.planes[0].rowStride;
        // Check the reported packed RGBA layout. Never touch row padding.
        if(p.planes[0].data&&p.planes[0].pixelStride==CHANNELS
            &&p.planes[0].rowStride==d.stride*CHANNELS){
            unsigned char *data=(unsigned char *)p.planes[0].data;
            uint32_t hash=UINT32_C(2166136261);
            for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int channel=0;channel<CHANNELS;channel++){
                size_t off=(size_t)y*p.planes[0].rowStride+(size_t)x*CHANNELS+(size_t)channel;
                unsigned char b=expected(gen,x,y,channel);
                if(write){data[off]=b;v[WRITTEN]++;}
                else{unsigned char actual=data[off];v[MATCHED]+=(actual==b);hash=(hash^actual)*UINT32_C(16777619);}
            }
            if(!write)v[HASH]=hash;
        }
    }
    // NULL fence requests blocking unlock; never reuse the mapped pointer.
    v[UNLOCK_CODE]=AHardwareBuffer_unlock(buffer,NULL);
release:
    AHardwareBuffer_release(buffer);v[RELEASED]=1;
finish:
    ;
    jlongArray out=(*env)->NewLongArray(env,COUNT);
    if(out)(*env)->SetLongArrayRegion(env,out,0,COUNT,v);
    return out;
}
