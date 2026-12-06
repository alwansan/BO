/* Batch74: owned ES3 four-sample RGBA8 renderbuffer resolve. */
#include <jni.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <stdint.h>
#include <stdlib.h>
#include <setjmp.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_RGBA8_FOUR_SAMPLES_ADVERTISED, F_REQUESTED_SAMPLES, F_SOURCE_SAMPLES, F_DESTINATION_SAMPLES, F_RENDERBUFFERS_CREATED, F_RENDERBUFFER_FORMATS_VERIFIED, F_RENDERBUFFER_DIMENSIONS_VERIFIED, F_FRAMEBUFFERS_CREATED, F_ATTACHMENT_IDENTITIES_VERIFIED, F_FRAMEBUFFER_SAMPLE_STATES_VERIFIED, F_SOURCE_SAMPLE_BUFFERS, F_DESTINATION_SAMPLE_BUFFERS, F_COMPLETE_TARGET_CHECKS, F_DESTINATION_BASELINE_CLEARS, F_SOURCE_COLOR_CLEARS, F_SOURCE_EPOCHS, F_RESOLVE_COMMANDS, F_DISTINCT_RESOLVE_BINDING_CHECKS, F_READBACKS, F_BASELINE_MATCHES, F_BASELINE_HASH, F_FIRST_MATCHES, F_FIRST_HASH, F_RETAINED_MATCHES, F_RETAINED_HASH, F_SECOND_MATCHES, F_SECOND_HASH, F_RETAINED_BYTES_IDENTICAL, F_CHANGED_BYTES, F_UNCHANGED_BYTES, F_TOTAL_BYTE_COMPARISONS, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=27, PIXEL_BYTES=256, REQUESTED_SAMPLES=4 };
_Static_assert(PIXEL_BYTES==SIDE*SIDE*4,"bounded RGBA layout");
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
typedef struct {jmp_buf escape;JNIEnv *env;jobject self;jmethodID callback;int lastPhase,failedCheck;} Diagnostic;
static _Thread_local Diagnostic diagnostic;
static void fail_check(int site){diagnostic.failedCheck=site;longjmp(diagnostic.escape,1);}
#define require_check(site,ok) do {if(!(ok))fail_check(site);} while(0)
static void checkpoint(int phase){
    JNIEnv *env=diagnostic.env;
    (*env)->CallVoidMethod(env,diagnostic.self,diagnostic.callback,(jint)phase);
    if((*env)->ExceptionCheck(env))longjmp(diagnostic.escape,1);
    diagnostic.lastPhase=phase;
}
static jlongArray diagnostic_result(JNIEnv *env){
    if((*env)->ExceptionCheck(env))return NULL;
    const jlong values[2]={diagnostic.lastPhase,diagnostic.failedCheck};
    jlongArray result=(*env)->NewLongArray(env,2);
    if(result!=NULL)(*env)->SetLongArrayRegion(env,result,0,2,values);
    return result;
}
static void mark(State *s,int e){require_check(1,s->events<TRACE_SIZE&&e==s->events+1);s->v[F_FIELD_COUNT+s->events++]=e;checkpoint(e);}
static void egl_ok(void){require_check(2,eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){require_check(3,glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;require_check(4,eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static GLint get_int(GLenum name){GLint v=-1;glGetIntegerv(name,&v);gl_ok();return v;}
static GLint rb_value(GLenum name){GLint v=-1;glGetRenderbufferParameteriv(GL_RENDERBUFFER,name,&v);gl_ok();return v;}
static GLint attach_value(GLenum name){GLint v=-1;glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,name,&v);gl_ok();return v;}
static void allocate(State *s,GLuint rb,GLuint fbo,int multisample){
    glBindRenderbuffer(GL_RENDERBUFFER,rb);
    if(multisample)glRenderbufferStorageMultisample(GL_RENDERBUFFER,REQUESTED_SAMPLES,GL_RGBA8,SIDE,SIDE);
    else glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,SIDE,SIDE);
    gl_ok();require_check(5,glIsRenderbuffer(rb)&&(GLuint)get_int(GL_RENDERBUFFER_BINDING)==rb);
    GLint samples=rb_value(GL_RENDERBUFFER_SAMPLES);
    require_check(6,samples==(multisample?REQUESTED_SAMPLES:0));s->v[multisample?F_SOURCE_SAMPLES:F_DESTINATION_SAMPLES]=samples;
    require_check(7,rb_value(GL_RENDERBUFFER_INTERNAL_FORMAT)==GL_RGBA8&&rb_value(GL_RENDERBUFFER_RED_SIZE)==8&&
         rb_value(GL_RENDERBUFFER_GREEN_SIZE)==8&&rb_value(GL_RENDERBUFFER_BLUE_SIZE)==8&&rb_value(GL_RENDERBUFFER_ALPHA_SIZE)==8);
    require_check(8,rb_value(GL_RENDERBUFFER_WIDTH)==SIDE&&rb_value(GL_RENDERBUFFER_HEIGHT)==SIDE);
    ++s->v[F_RENDERBUFFERS_CREATED];++s->v[F_RENDERBUFFER_FORMATS_VERIFIED];++s->v[F_RENDERBUFFER_DIMENSIONS_VERIFIED];
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);gl_ok();
    require_check(9,glIsFramebuffer(fbo)&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    require_check(10,attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==rb);
    GLint sampleBuffers=get_int(GL_SAMPLE_BUFFERS);
    require_check(11,sampleBuffers==(multisample?1:0)&&get_int(GL_SAMPLES)==samples);
    s->v[multisample?F_SOURCE_SAMPLE_BUFFERS:F_DESTINATION_SAMPLE_BUFFERS]=sampleBuffers;
    ++s->v[F_FRAMEBUFFERS_CREATED];++s->v[F_ATTACHMENT_IDENTITIES_VERIFIED];++s->v[F_FRAMEBUFFER_SAMPLE_STATES_VERIFIED];gl_ok();
}
static void target(State *s,GLuint read,GLuint draw,int drawSamples){
    glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);gl_ok();
    require_check(12,(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==read&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==draw&&
         get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0);
    require_check(13,glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    require_check(14,get_int(GL_SAMPLE_BUFFERS)==(drawSamples?1:0)&&get_int(GL_SAMPLES)==drawSamples);gl_ok();
    ++s->v[F_COMPLETE_TARGET_CHECKS];
}
static void source_colors(State *s,GLuint source,int epoch){
    target(s,source,source,REQUESTED_SAMPLES);
    glEnable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    if(epoch==0){
        glScissor(0,0,4,8);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();
        glScissor(4,0,4,8);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();
    }else{
        glScissor(0,0,8,4);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();
        glScissor(0,4,8,4);glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();
    }
    glDisable(GL_SCISSOR_TEST);gl_ok();require_check(15,glIsEnabled(GL_SCISSOR_TEST)==GL_FALSE);
    s->v[F_SOURCE_COLOR_CLEARS]+=2;++s->v[F_SOURCE_EPOCHS];
}
static void resolve(State *s,GLuint source,GLuint dest){
    require_check(16,source!=dest);target(s,source,dest,0);
    require_check(17,glIsEnabled(GL_SCISSOR_TEST)==GL_FALSE);gl_ok();++s->v[F_DISTINCT_RESOLVE_BINDING_CHECKS];
    glBlitFramebuffer(0,0,SIDE,SIDE,0,0,SIDE,SIDE,GL_COLOR_BUFFER_BIT,GL_NEAREST);gl_ok();++s->v[F_RESOLVE_COMMANDS];
}
static uint32_t read_pixels(State *s,GLuint dest,GLubyte *out,int epoch,int field){
    target(s,dest,dest,0);
    require_check(18,get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&
         get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
    memset(out,165,PIXEL_BYTES);glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();
    uint32_t hash=UINT32_C(2166136261);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)for(int k=0;k<4;k++){
        const GLubyte black[4]={0,0,0,255},red[4]={255,0,0,255},green[4]={0,255,0,255},
           blue[4]={0,0,255,255},white[4]={255,255,255,255};
        const GLubyte *expected=epoch==0?black:epoch==1?(x<4?red:green):(y<4?blue:white);
        GLubyte value=out[(y*SIDE+x)*4+k];require_check(19,value==expected[k]);hash=(hash^value)*UINT32_C(16777619);
        ++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];
    }
    ++s->v[F_READBACKS];return hash;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(20,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(21,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(22,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(23,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(24,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(25,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(26,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(27,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(28,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(29,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(30,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(31,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(32,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(33,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(34,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(35,get_int(GL_MAX_SAMPLES)>=REQUESTED_SAMPLES&&get_int(GL_MAX_RENDERBUFFER_SIZE)>=SIDE);
    GLint countSamples=0,counts[64]={0};glGetInternalformativ(GL_RENDERBUFFER,GL_RGBA8,GL_NUM_SAMPLE_COUNTS,1,&countSamples);
    gl_ok();require_check(36,countSamples>=1&&countSamples<=64);
    glGetInternalformativ(GL_RENDERBUFFER,GL_RGBA8,GL_SAMPLES,countSamples,counts);gl_ok();
    int found=0;for(int i=0;i<countSamples;i++){require_check(37,counts[i]>0);if(counts[i]==REQUESTED_SAMPLES)found=1;}
    require_check(38,found);s.v[F_RGBA8_FOUR_SAMPLES_ADVERTISED]=1;s.v[F_REQUESTED_SAMPLES]=REQUESTED_SAMPLES;mark(&s,9);
    GLuint rb[2]={0},fb[2]={0};glGenRenderbuffers(2,rb);glGenFramebuffers(2,fb);gl_ok();
    require_check(39,rb[0]!=0&&rb[1]!=0&&rb[0]!=rb[1]&&fb[0]!=0&&fb[1]!=0&&fb[0]!=fb[1]);
    allocate(&s,rb[0],fb[0],1);mark(&s,10);
    allocate(&s,rb[1],fb[1],0);mark(&s,11);
    glBindRenderbuffer(GL_RENDERBUFFER,0);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glDisable(GL_DITHER);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    gl_ok();mark(&s,12);
    GLubyte images[4][PIXEL_BYTES];
    target(&s,fb[1],fb[1],0);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();++s.v[F_DESTINATION_BASELINE_CLEARS];mark(&s,13);
    s.v[F_BASELINE_HASH]=read_pixels(&s,fb[1],images[0],0,F_BASELINE_MATCHES);mark(&s,14);
    source_colors(&s,fb[0],0);mark(&s,15);
    resolve(&s,fb[0],fb[1]);mark(&s,16);
    s.v[F_FIRST_HASH]=read_pixels(&s,fb[1],images[1],1,F_FIRST_MATCHES);mark(&s,17);
    source_colors(&s,fb[0],1);mark(&s,18);
    s.v[F_RETAINED_HASH]=read_pixels(&s,fb[1],images[2],1,F_RETAINED_MATCHES);mark(&s,19);
    resolve(&s,fb[0],fb[1]);mark(&s,20);
    s.v[F_SECOND_HASH]=read_pixels(&s,fb[1],images[3],2,F_SECOND_MATCHES);
    for(int i=0;i<PIXEL_BYTES;i++){
        require_check(40,images[1][i]==images[2][i]);++s.v[F_RETAINED_BYTES_IDENTICAL];
        ++s.v[images[1][i]==images[3][i]?F_UNCHANGED_BYTES:F_CHANGED_BYTES];
    }
    require_check(41,s.v[F_CHANGED_BYTES]==128&&s.v[F_UNCHANGED_BYTES]==128&&s.v[F_TOTAL_BYTE_COMPARISONS]==1024);
    mark(&s,21);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glBindRenderbuffer(GL_RENDERBUFFER,0);gl_ok();
    require_check(42,get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_RENDERBUFFER_BINDING)==0);
    s.v[F_BINDINGS_CLEARED]=1;glDeleteFramebuffers(2,fb);glDeleteRenderbuffers(2,rb);gl_ok();
    require_check(43,!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&!glIsRenderbuffer(rb[0])&&!glIsRenderbuffer(rb[1]));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=4;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,22);
    require_check(44,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(45,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,23);
    require_check(46,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,24);
    require_check(47,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,25);
    require_check(48,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,26);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(49,s.v[F_CALLER_RETAINED]);mark(&s,27);
    s.v[F_EVENT_COUNT]=s.events;require_check(50,s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armresolveprobe_ArmResolveProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
