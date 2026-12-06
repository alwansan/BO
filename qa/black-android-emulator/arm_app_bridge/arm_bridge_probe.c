/* Fixed synthetic AArch64 JNI arithmetic and same-caller callbacks. */
#include <jni.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This test requires an actual arm64-v8a library, not an x86 fallback.
#endif
enum { FIELD_COUNT=13, TRACE_COUNT=7 };
static uint32_t checksum(uint32_t seed){
    volatile uint32_t state=seed;
    for(unsigned i=0;i<4096;i++){uint32_t x=state;x^=x<<13;x^=x>>17;x^=x<<5;state=x;}
    return state;
}
#define CHECK(x) do{if(!(x))goto done;}while(0)
#define MARK(x) do{trace[events++]=(x);}while(0)
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armbridgeprobe_ArmBridgeProbe_observe(
    JNIEnv *env,jclass clazz,jint uid,jint pid,jint tid){
    jlong v[FIELD_COUNT]={0},trace[TRACE_COUNT]={0};int events=0;
    v[0]=183;v[1]=sizeof(void *);
    v[2]=getuid()==(uid_t)uid;v[3]=getpid()==(pid_t)pid;v[4]=gettid()==(pid_t)tid;
    CHECK(v[2]&&v[3]&&v[4]);MARK(1);
    v[5]=4096;v[6]=(jlong)checksum(UINT32_C(0x12345678));MARK(2);
    v[7]=(jlong)checksum(UINT32_C(0x87654321));MARK(3);
    CHECK(v[6]==INT64_C(4142101520)&&v[7]==INT64_C(2425424578));
    jmethodID callback=(*env)->GetStaticMethodID(env,clazz,"callback","(IJ)J");
    if((*env)->ExceptionCheck(env))return NULL;
    v[8]=callback!=NULL;CHECK(v[8]);MARK(4);
    v[9]=(*env)->CallStaticLongMethod(env,clazz,callback,(jint)1,v[6]);
    if((*env)->ExceptionCheck(env))return NULL;
    CHECK(v[9]==v[6]+17);MARK(5);
    v[10]=(*env)->CallStaticLongMethod(env,clazz,callback,(jint)2,v[7]);
    if((*env)->ExceptionCheck(env))return NULL;
    CHECK(v[10]==v[7]+34);MARK(6);
    v[11]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;CHECK(v[11]);MARK(7);
done:
    v[12]=events;
    jlong out[FIELD_COUNT+TRACE_COUNT];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=v[i];
    for(int i=0;i<TRACE_COUNT;i++)out[FIELD_COUNT+i]=trace[i];
    jlongArray a=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_COUNT);
    if(a!=NULL)(*env)->SetLongArrayRegion(env,a,0,FIELD_COUNT+TRACE_COUNT,out);
    return a;
}
