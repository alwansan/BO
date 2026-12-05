/* Owned synthetic JNI adapter. The original draw core is pinned and adapted at build. */
#include <jni.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#if defined(__x86_64__)
#define ELF_MACHINE 62
#elif defined(__aarch64__)
#define ELF_MACHINE 183
#else
#error Unsupported synthetic ABI
#endif

typedef struct {
    const char *stage;
    int vk_result;
    uint32_t api_version;
    unsigned width,height,colored,clear,other;
    int center,corners,verified,submitted;
} draw_report;

#include "triangle_for_jni.inc"

static uint32_t checksum(uint32_t seed) {
    volatile uint32_t state=seed;
    for (unsigned i=0;i<4096;i++) {
        uint32_t x=state;
        x^=x<<13; x^=x>>17; x^=x<<5;
        state=x;
    }
    return (uint32_t)state;
}

JNIEXPORT jlongArray JNICALL
Java_org_blacklab_nativeprobe_NativeProbe_cpuReport(JNIEnv *env, jclass cls) {
    (void)cls;
    jlong values[]={ELF_MACHINE,sizeof(void *),getuid(),getpid(),4096,
                    (jlong)checksum(UINT32_C(0x12345678)),(jlong)checksum(UINT32_C(0x87654321))};
    jlongArray result=(*env)->NewLongArray(env,7);
    if (result) (*env)->SetLongArrayRegion(env,result,0,7,values);
    return result;
}

static const char *flag(int value) { return value?"true":"false"; }

JNIEXPORT jstring JNICALL
Java_org_blacklab_nativeprobe_NativeProbe_draw(JNIEnv *env, jclass cls, jboolean host) {
    (void)cls;
    draw_report out={0};
    int rc=draw_triangle(host==JNI_TRUE,&out);
    char report[768];
    int n=snprintf(report,sizeof(report),
        "{\"role\":\"%s\",\"stage\":\"%s\",\"returnCode\":%d,\"vkResult\":%d,\"apiVersion\":%u,"
        "\"width\":%u,\"height\":%u,\"trianglePixels\":%u,\"clearPixels\":%u,\"otherPixels\":%u,"
        "\"centerMatches\":%s,\"cornersClear\":%s,\"drawReadbackVerified\":%s,\"unresolvedSubmit\":%s}",
        host==JNI_TRUE?"host":"guest",out.stage?out.stage:"init",rc,out.vk_result,out.api_version,
        out.width,out.height,out.colored,out.clear,out.other,
        flag(out.center),flag(out.corners),flag(out.verified),flag(out.submitted));
    if (n<0 || (size_t)n>=sizeof(report)) return NULL;
    return (*env)->NewStringUTF(env,report);
}
