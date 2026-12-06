/* Only the two generated assets in this owned synthetic APK. */
#include <jni.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This probe requires an actual AArch64 library.
#endif

enum { SIZE=4096, ROWS=6, META=15 };

static int copy_row(JNIEnv *env,jobjectArray rows,int i,const void *data,int length){
    jbyteArray row=(*env)->NewByteArray(env,length);
    if(!row)return 0;
    (*env)->SetByteArrayRegion(env,row,0,length,(const jbyte *)data);
    if(!(*env)->ExceptionCheck(env))(*env)->SetObjectArrayElement(env,rows,i,row);
    (*env)->DeleteLocalRef(env,row);
    return !(*env)->ExceptionCheck(env);
}
static int read_exact(AAsset *a,unsigned char *out,int length){
    int done=0;
    while(done<length){
        int got=AAsset_read(a,out+done,(size_t)(length-done));
        if(got<=0||got>length-done)return 0;
        done+=got;
    }
    return 1;
}

JNIEXPORT jobjectArray JNICALL
Java_org_blacklab_armassetprobe_ArmAssetProbe_observe(JNIEnv *env,jclass cls,jobject javaManager,
                                                  jint gen,jint uid,jint pid,jint tid,jlongArray meta){
    (void)cls;
    if((gen!=1&&gen!=2)||!javaManager||!meta||(*env)->GetArrayLength(env,meta)!=META)return NULL;
    const char *name=gen==1?"blacklab/stored.bin":"blacklab/deflated.bin";
    jlong v[META]={183,sizeof(void *),getuid()==(uid_t)uid,getpid()==(pid_t)pid,0,0,
                    -1,-1,-1,-1,-1,-1,-1,-1,gettid()==(pid_t)tid};
    int flags=0,closes=0,ok=0;
    AAsset *a=NULL;
    jobjectArray rows=NULL;
    unsigned char data[256+1];
    if(!v[2]||!v[3]||!v[14])goto done;
    // javaManager is a live JNI local reference throughout this synchronous call.
    AAssetManager *am=AAssetManager_fromJava(env,javaManager);
    if(!am||(*env)->ExceptionCheck(env))goto done;
    flags|=1;
    jclass byteArray=(*env)->FindClass(env,"[B");
    if(!byteArray)goto done;
    rows=(*env)->NewObjectArray(env,ROWS,byteArray,NULL);
    (*env)->DeleteLocalRef(env,byteArray);
    if(!rows)goto done;
    a=AAssetManager_open(am,name,AASSET_MODE_RANDOM);
    if(!a)goto done;
    v[12]=AAsset_getLength64(a);
    if(v[12]!=SIZE||AAsset_getRemainingLength64(a)!=SIZE)goto done;
    flags|=2;
    if(!read_exact(a,data,257)||AAsset_getRemainingLength64(a)!=SIZE-257||!copy_row(env,rows,0,data,257))goto done;
    flags|=4;
    v[6]=AAsset_seek64(a,1024,SEEK_SET);
    if(v[6]!=1024||AAsset_getRemainingLength64(a)!=SIZE-1024)goto done;
    flags|=8;
    if(!read_exact(a,data,257)||AAsset_getRemainingLength64(a)!=SIZE-1281||!copy_row(env,rows,1,data,257))goto done;
    flags|=16;
    v[7]=AAsset_seek64(a,-129,SEEK_CUR);
    if(v[7]!=1152||AAsset_getRemainingLength64(a)!=SIZE-1152)goto done;
    flags|=32;
    if(!read_exact(a,data,129)||AAsset_getRemainingLength64(a)!=SIZE-1281||!copy_row(env,rows,2,data,129))goto done;
    flags|=64;
    v[8]=AAsset_seek64(a,-73,SEEK_END);
    if(v[8]!=4023||AAsset_getRemainingLength64(a)!=73)goto done;
    flags|=128;
    int tail=0;
    while(tail<73){
        int got=AAsset_read(a,data+tail,(size_t)(256-tail));
        if(got<=0||got>73-tail)goto done;
        tail+=got;
    }
    v[11]=tail;
    unsigned char extra;
    v[10]=AAsset_read(a,&extra,1);
    if(v[10]!=0||AAsset_getRemainingLength64(a)!=0||!copy_row(env,rows,3,data,tail))goto done;
    flags|=256;
    v[9]=AAsset_seek64(a,0,SEEK_SET);
    if(v[9]!=0||AAsset_getRemainingLength64(a)!=SIZE)goto done;
    flags|=512;
    if(!read_exact(a,data,137)||AAsset_getRemainingLength64(a)!=SIZE-137||!copy_row(env,rows,4,data,137))goto done;
    flags|=1024;
    AAsset_close(a);a=NULL;closes++;flags|=2048;
    a=AAssetManager_open(am,name,AASSET_MODE_BUFFER);
    if(!a)goto done;
    v[13]=AAsset_getLength64(a);
    if(v[13]!=SIZE||AAsset_getRemainingLength64(a)!=SIZE)goto done;
    flags|=4096;
    const void *buffer=AAsset_getBuffer(a);
    // Copy the entire owned buffer while its AAsset is still alive; never retain/use the pointer after close.
    if(!buffer||!copy_row(env,rows,5,buffer,SIZE))goto done;
    flags|=8192;
    AAsset_close(a);a=NULL;closes++;flags|=16384;
    ok=1;
done:
    if(a){AAsset_close(a);closes++;}
    v[4]=flags;v[5]=closes;
    if((*env)->ExceptionCheck(env))return NULL;
    (*env)->SetLongArrayRegion(env,meta,0,META,v);
    return ok?rows:NULL;
}
