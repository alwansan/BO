/* Owned native ES3 pixel-pack offset/fence/map diagnostic under ARM64 translation.
   No shaders, external textures, native window or game resources. */
#include <jni.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_TARGET_TEXTURE_CREATED, F_FRAMEBUFFER_COMPLETE, F_PACK_BUFFER_CREATED, F_PACK_BUFFER_BYTES, F_PACK_STATE_VERIFIED, F_CLEAR_EPOCHS, F_OFFSET_READBACKS, F_FENCES_CREATED, F_FENCES_SIGNALED, F_READ_MAPS, F_FULL_BUFFER_COMPARISONS, F_GUARD_BYTE_COMPARISONS, F_UNTOUCHED_SECOND_SLOT_COMPARISONS, F_RETAINED_FIRST_SLOT_COMPARISONS, F_GENERATION1_MATCHES, F_GENERATION1_HASH, F_GENERATION2_MATCHES, F_GENERATION2_HASH, F_UNMAPS, F_FENCES_DELETED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, PIXEL_BYTES=256, FIRST_OFFSET=16, SECOND_OFFSET=304, PACK_BYTES=576, SENTINEL=165, TRACE_SIZE=33 };
_Static_assert(PIXEL_BYTES==SIDE*SIDE*4,"pixel size");
_Static_assert(FIRST_OFFSET+PIXEL_BYTES<SECOND_OFFSET&&SECOND_OFFSET+PIXEL_BYTES<PACK_BYTES,"disjoint bounded slots");
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;}
static void egl_ok(void){need(eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){need(glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;need(eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static GLubyte pixel(int g,int i){
    int x=(i/4)%SIDE,y=i/(SIDE*4),k=i%4;
    int patch=x>=2&&x<5&&y>=1&&y<5;
    if(k==3)return 255;
    if(g==1)return (GLubyte)((patch?k==1:k==0)*255);
    return (GLubyte)((patch||k==2)*255);
}
static void clear_epoch(int g){
    glDisable(GL_SCISSOR_TEST);
    if(g==1)glClearColor(1,0,0,1);else glClearColor(0,0,1,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);glScissor(2,1,3,4);
    if(g==1)glClearColor(0,1,0,1);else glClearColor(1,1,1,1);
    glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);gl_ok();
}
static void compare_epoch(State *s,const GLubyte *p,int g){
    uint32_t h=UINT32_C(2166136261);
    int offset=g==1?FIRST_OFFSET:SECOND_OFFSET;
    for(int i=0;i<PACK_BYTES;i++){
        int slot1=i>=FIRST_OFFSET&&i<FIRST_OFFSET+PIXEL_BYTES;
        int slot2=i>=SECOND_OFFSET&&i<SECOND_OFFSET+PIXEL_BYTES;
        GLubyte expected=slot1?pixel(1,i-FIRST_OFFSET):(slot2&&g==2?pixel(2,i-SECOND_OFFSET):SENTINEL);
        need(p[i]==expected);++s->v[F_FULL_BUFFER_COMPARISONS];
        if(!slot1&&!slot2)++s->v[F_GUARD_BYTE_COMPARISONS];
        if(slot2&&g==1)++s->v[F_UNTOUCHED_SECOND_SLOT_COMPARISONS];
        if(slot1&&g==2)++s->v[F_RETAINED_FIRST_SLOT_COMPARISONS];
        if(i>=offset&&i<offset+PIXEL_BYTES)h=(h^p[i])*UINT32_C(16777619);
    }
    s->v[g==1?F_GENERATION1_MATCHES:F_GENERATION2_MATCHES]=PIXEL_BYTES;
    s->v[g==1?F_GENERATION1_HASH:F_GENERATION2_HASH]=h;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armpackprobe_ArmPackProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    need(s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    need(eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);need(d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;need(eglInitialize(d,&major,&minor)==EGL_TRUE);
    need(major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    need(eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;need(eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    need((config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);need(surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    need(eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);need(ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    need(eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    need(eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    need(eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    need(glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    GLuint texture=0,fbo=0,pbo=0;
    glGenTextures(1,&texture);need(texture!=0);glBindTexture(GL_TEXTURE_2D,texture);
    glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);
    need(glIsTexture(texture));gl_ok();s.v[F_TARGET_TEXTURE_CREATED]=1;mark(&s,9);
    glGenFramebuffers(1,&fbo);need(fbo!=0);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);
    need(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));
    gl_ok();s.v[F_FRAMEBUFFER_COMPLETE]=1;mark(&s,10);
    glViewport(0,0,SIDE,SIDE);glDisable(GL_BLEND);glDisable(GL_DITHER);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    GLubyte seed[PACK_BYTES];memset(seed,SENTINEL,sizeof(seed));
    glGenBuffers(1,&pbo);need(pbo!=0);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);
    glBufferData(GL_PIXEL_PACK_BUFFER,PACK_BYTES,seed,GL_STREAM_READ);
    GLint size=0,bound=0,mapped=1;
    glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,GL_BUFFER_SIZE,&size);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&bound);
    glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,GL_BUFFER_MAPPED,&mapped);
    need(size==PACK_BYTES&&(GLuint)bound==pbo&&mapped==GL_FALSE&&glIsBuffer(pbo));
    gl_ok();s.v[F_PACK_BUFFER_CREATED]=1;s.v[F_PACK_BUFFER_BYTES]=size;mark(&s,11);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    const GLenum packParams[]={GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};
    for(int i=0;i<4;i++){GLint actual=-1;glGetIntegerv(packParams[i],&actual);need(actual==(i==0?1:0));}
    gl_ok();s.v[F_PACK_STATE_VERIFIED]=1;mark(&s,12);
    for(int g=1;g<=2;g++){
        int e=13+(g-1)*8,offset=g==1?FIRST_OFFSET:SECOND_OFFSET;
        glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,GL_BUFFER_MAPPED,&mapped);need(mapped==GL_FALSE);
        clear_epoch(g);++s.v[F_CLEAR_EPOCHS];mark(&s,e);
        glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,(void *)(uintptr_t)offset);
        gl_ok();++s.v[F_OFFSET_READBACKS];mark(&s,e+1);
        GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);need(fence!=NULL&&glIsSync(fence));gl_ok();
        ++s.v[F_FENCES_CREATED];mark(&s,e+2);
        GLenum wait=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,UINT64_C(5000000000));
        need(wait==GL_ALREADY_SIGNALED||wait==GL_CONDITION_SATISFIED);gl_ok();
        ++s.v[F_FENCES_SIGNALED];mark(&s,e+3);
        const GLubyte *p=glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,PACK_BYTES,GL_MAP_READ_BIT);
        need(p!=NULL);glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,GL_BUFFER_MAPPED,&mapped);need(mapped==GL_TRUE);
        gl_ok();++s.v[F_READ_MAPS];mark(&s,e+4);
        compare_epoch(&s,p,g);mark(&s,e+5);
        need(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE);p=NULL;
        glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,GL_BUFFER_MAPPED,&mapped);need(mapped==GL_FALSE);gl_ok();
        ++s.v[F_UNMAPS];mark(&s,e+6);
        glDeleteSync(fence);gl_ok();++s.v[F_FENCES_DELETED];mark(&s,e+7);
    }
    need(s.v[F_FULL_BUFFER_COMPARISONS]==1152&&s.v[F_GUARD_BYTE_COMPARISONS]==128&&
         s.v[F_UNTOUCHED_SECOND_SLOT_COMPARISONS]==256&&s.v[F_RETAINED_FIRST_SLOT_COMPARISONS]==256);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
    glDeleteBuffers(1,&pbo);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&texture);
    need(!glIsBuffer(pbo)&&!glIsFramebuffer(fbo)&&!glIsTexture(texture));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=3;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,29);
    need(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    need(eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&
         eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,30);
    need(eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,31);
    need(eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,32);
    need(eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;need(s.v[F_CALLER_RETAINED]);
    mark(&s,33);s.v[F_EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
