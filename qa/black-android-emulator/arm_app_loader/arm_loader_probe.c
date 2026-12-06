/* Only a fixed, APK-owned module and symbol; no arbitrary library input or external target. */
#define _GNU_SOURCE
#include <jni.h>
#include <dlfcn.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, OWNED_PATH_FORMED, OPEN_A, MISSING_SYMBOL_REJECTED, ERROR_CONSUMED, LOOKUP_A, MODULE_PATH_A, VERSION_A, INITIAL_VALUE, SET_A, OPEN_B, LOOKUP_B, MODULE_PATH_B, VERSION_B, SHARED_VALUE_B, SET_B, OBSERVED_BY_A, CLOSE_A, LOOKUP_AFTER_CLOSE, MODULE_PATH_AFTER_CLOSE, VERSION_AFTER_CLOSE, SURVIVING_VALUE, SET_SURVIVOR, READ_SURVIVOR, CLOSE_B, CALLER_TID_RETAINED, TID_MATCHES, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=17 };
typedef uint32_t (*step_fn)(uint32_t,uint32_t);
static const char module_name[]="libblacklabownedarmmodule59.so";
static const char symbol_name[]="blacklab_owned_module_step_v1";
static step_fn lookup(void *handle,const char *path,jlong *found,jlong *path_ok) {
    (void)dlerror();
    void *raw=dlsym(handle,symbol_name);
    const char *error=dlerror();
    *found=raw!=NULL&&error==NULL;
    if(!*found)return NULL;
    Dl_info info={0};
    *path_ok=dladdr(raw,&info)!=0&&info.dli_fname!=NULL&&strcmp(info.dli_fname,path)==0
        &&info.dli_sname!=NULL&&strcmp(info.dli_sname,symbol_name)==0;
    if(!*path_ok)return NULL;
    return (step_fn)raw;
}
#define CHECK(x) do { if(!(x))goto cleanup; } while(0)
#define MARK(x) do { trace[events++]=(x); } while(0)
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armloaderprobe_ArmLoaderProbe_observe(JNIEnv *env,jclass clazz,jint uid,jint pid,jint javaTid,jstring native_dir) {
    (void)clazz;
    jlong v[FIELD_COUNT]={0},trace[TRACE_SIZE]={0};
    int events=0;
    void *a=NULL,*b=NULL;
    step_fn fa=NULL,fb=NULL;
    const char *dir=NULL;
    char path[PATH_MAX];
    pid_t tid=gettid();
    v[MACHINE]=183;v[POINTER_BYTES]=sizeof(void *);
    v[UID_MATCHES]=getuid()==(uid_t)uid;v[PID_MATCHES]=getpid()==(pid_t)pid;
    v[TID_MATCHES]=tid==(pid_t)javaTid;
    CHECK(v[UID_MATCHES]&&v[PID_MATCHES]&&v[TID_MATCHES]&&native_dir!=NULL);
    dir=(*env)->GetStringUTFChars(env,native_dir,NULL);
    CHECK(dir!=NULL&&dir[0]=='/');
    int len=snprintf(path,sizeof(path),"%s/%s",dir,module_name);
    CHECK(len>0&&(size_t)len<sizeof(path));
    (*env)->ReleaseStringUTFChars(env,native_dir,dir);dir=NULL;
    v[OWNED_PATH_FORMED]=1;MARK(1);
    (void)dlerror();
    a=dlopen(path,RTLD_NOW|RTLD_LOCAL);
    const char *open_error=dlerror();
    v[OPEN_A]=a!=NULL&&open_error==NULL;CHECK(v[OPEN_A]);MARK(2);
    (void)dlerror();
    void *missing=dlsym(a,"blacklab_owned_module_missing_59");
    const char *missing_error=dlerror();
    v[MISSING_SYMBOL_REJECTED]=missing==NULL&&missing_error!=NULL;
    v[ERROR_CONSUMED]=dlerror()==NULL;
    CHECK(v[MISSING_SYMBOL_REJECTED]&&v[ERROR_CONSUMED]);MARK(3);
    fa=lookup(a,path,&v[LOOKUP_A],&v[MODULE_PATH_A]);CHECK(fa!=NULL);MARK(4);
    v[VERSION_A]=fa(0,0);v[INITIAL_VALUE]=fa(1,0);
    CHECK(v[VERSION_A]==4101&&v[INITIAL_VALUE]==0);MARK(5);
    v[SET_A]=fa(2,111);CHECK(v[SET_A]==111);MARK(6);
    (void)dlerror();
    b=dlopen(path,RTLD_NOW|RTLD_LOCAL);
    open_error=dlerror();
    v[OPEN_B]=b!=NULL&&open_error==NULL;CHECK(v[OPEN_B]);MARK(7);
    fb=lookup(b,path,&v[LOOKUP_B],&v[MODULE_PATH_B]);CHECK(fb!=NULL);MARK(8);
    v[VERSION_B]=fb(0,0);v[SHARED_VALUE_B]=fb(1,0);
    CHECK(v[VERSION_B]==4101&&v[SHARED_VALUE_B]==111);MARK(9);
    v[SET_B]=fb(2,222);CHECK(v[SET_B]==222);MARK(10);
    v[OBSERVED_BY_A]=fa(1,0);CHECK(v[OBSERVED_BY_A]==222);MARK(11);
    /* Both cached function pointers retired before releasing reference A. */
    fa=NULL;fb=NULL;
    int close_rc=dlclose(a);a=NULL;
    v[CLOSE_A]=close_rc==0;CHECK(v[CLOSE_A]);MARK(12);
    /* Fresh lookup through the still-owned second reference; never use A again. */
    fb=lookup(b,path,&v[LOOKUP_AFTER_CLOSE],&v[MODULE_PATH_AFTER_CLOSE]);
    CHECK(fb!=NULL);MARK(13);
    v[VERSION_AFTER_CLOSE]=fb(0,0);v[SURVIVING_VALUE]=fb(1,0);
    CHECK(v[VERSION_AFTER_CLOSE]==4101&&v[SURVIVING_VALUE]==222);MARK(14);
    v[SET_SURVIVOR]=fb(2,333);v[READ_SURVIVOR]=fb(1,0);
    CHECK(v[SET_SURVIVOR]==333&&v[READ_SURVIVOR]==333);MARK(15);
    fb=NULL;
    close_rc=dlclose(b);b=NULL;
    v[CLOSE_B]=close_rc==0;CHECK(v[CLOSE_B]);MARK(16);
    v[CALLER_TID_RETAINED]=tid==gettid()&&getuid()==(uid_t)uid&&getpid()==(pid_t)pid;
    v[TID_MATCHES]=v[TID_MATCHES]&&gettid()==(pid_t)javaTid;
    CHECK(v[CALLER_TID_RETAINED]&&v[TID_MATCHES]);MARK(17);
cleanup:
    /* No calls through a released reference, no repeated close after an error. */
    fa=NULL;fb=NULL;
    if(b!=NULL)(void)dlclose(b);
    if(a!=NULL)(void)dlclose(a);
    if(dir!=NULL)(*env)->ReleaseStringUTFChars(env,native_dir,dir);
    if((*env)->ExceptionCheck(env))return NULL;
    v[EVENT_COUNT]=events;
    jlong out[FIELD_COUNT+TRACE_SIZE];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=v[i];
    for(int i=0;i<TRACE_SIZE;i++)out[FIELD_COUNT+i]=trace[i];
    jlongArray out_array=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(out_array!=NULL)(*env)->SetLongArrayRegion(env,out_array,0,FIELD_COUNT+TRACE_SIZE,out);
    return out_array;
}
