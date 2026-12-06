/* Owned native worker attachment and retirement; no game/native engine inputs. */
#include <jni.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe requires an actual AArch64 library.
#endif

typedef struct {
    JavaVM *vm;
    jobject receiver;
    jmethodID callback;
    jint generation;
    uid_t uid;
    pid_t pid;
    int flags;
    jint result[2];
} Worker;

static void *worker(void *data) {
    Worker *w=data;
    JNIEnv *env=NULL;
    if ((*w->vm)->GetEnv(w->vm,(void **)&env,JNI_VERSION_1_6)!=JNI_EDETACHED) return NULL;
    w->flags|=1;
    env=NULL;
    if ((*w->vm)->AttachCurrentThread(w->vm,&env,NULL)!=JNI_OK || !env) return NULL;
    w->flags|=2;
    JNIEnv *current=NULL;
    if ((*w->vm)->GetEnv(w->vm,(void **)&current,JNI_VERSION_1_6)==JNI_OK && current==env) w->flags|=4;
    if (getuid()==w->uid && getpid()==w->pid) w->flags|=8;
    if ((w->flags&15)==15) {
        for (int i=0;i<2;i++) {
            if ((*env)->PushLocalFrame(env,8)!=JNI_OK) {
                if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
                break;
            }
            jint nonce=w->generation*17+(i+1)*11;
            jint result=(*env)->CallIntMethod(env,w->receiver,w->callback,
                         w->generation,(jint)(i+1),(jint)gettid(),nonce);
            int ok=!(*env)->ExceptionCheck(env);
            if (!ok) (*env)->ExceptionClear(env);
            (*env)->PopLocalFrame(env,NULL);
            if (!ok || (*env)->ExceptionCheck(env)) {
                if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
                break;
            }
            w->result[i]=result;w->flags|=16<<i;
        }
    }
    if ((*w->vm)->DetachCurrentThread(w->vm)==JNI_OK) {
        w->flags|=64;current=NULL;
        if ((*w->vm)->GetEnv(w->vm,(void **)&current,JNI_VERSION_1_6)==JNI_EDETACHED) w->flags|=128;
    }
    return NULL;
}

JNIEXPORT jlongArray JNICALL
Java_org_blacklab_armthreadprobe_ArmThreadProbe_runWorker(JNIEnv *env,jobject receiver,
                                                    jint generation,jint javaUid,jint javaPid) {
    if (generation!=1 && generation!=2) return NULL;
    Worker w={0};
    w.generation=generation;w.uid=getuid();w.pid=getpid();
    w.result[0]=-1;w.result[1]=-1;
    jlong v[12]={183,sizeof(void *),w.uid==(uid_t)javaUid,w.pid==(pid_t)javaPid,0,0,0,0,0,0,-1,-1};
    JNIEnv *current=NULL;
    if ((*env)->GetJavaVM(env,&w.vm)!=JNI_OK ||
        (*w.vm)->GetEnv(w.vm,(void **)&current,JNI_VERSION_1_6)!=JNI_OK || current!=env) return NULL;
    v[4]=1;
    jclass cls=(*env)->GetObjectClass(env,receiver);
    if (!cls) return NULL;
    w.callback=(*env)->GetMethodID(env,cls,"onWorker","(IIII)I");
    (*env)->DeleteLocalRef(env,cls);
    if (!w.callback || (*env)->ExceptionCheck(env)) return NULL;
    w.receiver=(*env)->NewGlobalRef(env,receiver);
    if (!w.receiver) return NULL;
    pthread_t thread;
    if (pthread_create(&thread,NULL,worker,&w)==0) {
        v[5]=1;
        /* A failed join cannot establish lifetime. Abort this isolated process
           rather than returning while its worker could still own stack/ref. */
        if (pthread_join(thread,NULL)!=0) abort();
        v[7]=1;v[6]=w.flags;v[10]=w.result[0];v[11]=w.result[1];
    }
    (*env)->DeleteGlobalRef(env,w.receiver);v[8]=1;
    current=NULL;
    v[9]=(*w.vm)->GetEnv(w.vm,(void **)&current,JNI_VERSION_1_6)==JNI_OK && current==env;
    jlongArray out=(*env)->NewLongArray(env,12);
    if (out) (*env)->SetLongArrayRegion(env,out,0,12,v);
    return out;
}
