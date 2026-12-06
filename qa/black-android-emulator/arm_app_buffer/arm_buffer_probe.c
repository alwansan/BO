/* Synchronous access only to app-owned ByteBuffer slices. No retained pointers. */
#include <jni.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>

#if !defined(__aarch64__)
#error This probe requires an actual AArch64 library.
#endif
enum { SIZE=257, RESULT=13 };
static unsigned char input(int g,int i){
    return (unsigned char)((g*71+i*13+(i/17)*29)&255);
}
static unsigned char mask(int g,int i){
    return (unsigned char)((g*43+i*7)&255);
}
static uint32_t fnv(uint32_t h,unsigned char b){
    return (h^b)*UINT32_C(16777619);
}
JNIEXPORT jlongArray JNICALL
Java_org_blacklab_armbufferprobe_ArmBufferProbe_observe(JNIEnv *env,jclass cls,jobject buffer,jint gen,jint uid,jint pid,jint tid){
    (void)cls;
    // Java signature is ByteBuffer; caller constructs all inputs locally.
    // Validate identity, bounded generation, capacity, address and mutability
    // before dereferencing any buffer memory.
    if(!buffer||(gen!=1&&gen!=2)||getuid()!=(uid_t)uid||getpid()!=(pid_t)pid||gettid()!=(pid_t)tid)return NULL;
    jclass type=(*env)->GetObjectClass(env,buffer);
    if(!type||(*env)->ExceptionCheck(env))return NULL;
    jmethodID method=(*env)->GetMethodID(env,type,"isReadOnly","()Z");
    if(!method||(*env)->ExceptionCheck(env))return NULL;
    jboolean ro=(*env)->CallBooleanMethod(env,buffer,method);
    if((*env)->ExceptionCheck(env))return NULL;
    jlong capacity=(*env)->GetDirectBufferCapacity(env,buffer);
    if((*env)->ExceptionCheck(env))return NULL;
    unsigned char *p=(*env)->GetDirectBufferAddress(env,buffer);
    if((*env)->ExceptionCheck(env))return NULL;
    jlong v[RESULT]={183,sizeof(void *),1,1,capacity,p!=NULL,ro==JNI_TRUE,0,0,0,0,0,1};
    if(capacity<0||!p){
        v[7]=1; // not addressable, no access
    }else if(capacity!=SIZE){
        v[7]=2; // wrong capacity, no access
    }else if(ro==JNI_TRUE){
        v[7]=3; // read-only, no access
    }else{
        uint32_t before=UINT32_C(2166136261),after=UINT32_C(2166136261);
        for(int i=0;i<SIZE;i++){
            unsigned char b=p[i];
            v[8]+=(b==input(gen,i));before=fnv(before,b);
        }
        v[10]=before;
        if(v[8]!=SIZE){
            v[7]=5; // input mismatch: never mutate
        }else{
            for(int i=0;i<SIZE;i++){
                p[i]=(unsigned char)(p[i]^mask(gen,i));v[9]++;
            }
            for(int i=0;i<SIZE;i++)after=fnv(after,p[i]);
            v[11]=after;v[7]=4;
        }
    }
    // Return only counters and checksums, not the address or a new buffer.
    jlongArray out=(*env)->NewLongArray(env,RESULT);
    if(out)(*env)->SetLongArrayRegion(env,out,0,RESULT,v);
    return out;
}
