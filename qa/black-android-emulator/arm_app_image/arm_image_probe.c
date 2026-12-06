/* Owned CPU-written HardwareBuffer imported into EGLImage and sampled by GLES.
   Two serial epochs; no external memory, windows, or game resources. */
#include <jni.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <android/hardware_buffer.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_REQUIRED_EGL_EXTENSIONS, F_REQUIRED_GL_EXTENSION, F_RESOLVED_FUNCTIONS, F_GATE_FAILURE, F_SUPPORTED, F_ALLOCATED, F_DESCRIPTION_VERIFIED, F_STRIDE_BOUNDED, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_TARGET_TEXTURE_CREATED, F_FRAMEBUFFER_COMPLETE, F_VERTEX_BUFFER_CREATED, F_CPU_WRITE_LOCKS, F_CPU_UNLOCKS, F_LOGICAL_BYTES_WRITTEN, F_NATIVE_CLIENT_BUFFERS, F_IMAGES_CREATED, F_IMPORTED_TEXTURES, F_DRAW_CALLS, F_READBACKS, F_GENERATION1_MATCHES, F_GENERATION1_HASH, F_GENERATION2_MATCHES, F_GENERATION2_HASH, F_CHANGED_RGB_BYTES, F_UNCHANGED_ALPHA_BYTES, F_TOTAL_BYTE_COMPARISONS, F_IMPORTED_TEXTURES_DELETED, F_IMAGES_DESTROYED, F_HARDWARE_BUFFER_RELEASED, F_OTHER_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, CHANNELS=4, MAX_STRIDE=1024, TRACE_SIZE=40 };
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;}
static void egl_ok(void){need(eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){need(glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;need(eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static const uint64_t BUFFER_USAGE=AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN|AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE;
static int has_extension(const char *all,const char *name){
    if(all==NULL)return 0;
    size_t len=strlen(name);
    const char *at=all;
    while((at=strstr(at,name))!=NULL){
        if((at==all||at[-1]==' ')&&(at[len]==' '||at[len]=='\0'))return 1;
        at+=len;
    }
    return 0;
}
static GLubyte pixel(int g,int x,int y,int k){
    if(k==3)return 255;
    int row=y<SIDE/2?y:SIDE-1-y; /* symmetric vertically: no orientation inference */
    int q=k==0?x:k==1?row:x+row;
    return (GLubyte)(((q+g)&1)*255);
}
static jlongArray report(JNIEnv *env,State *s){
    s->v[F_EVENT_COUNT]=s->events;
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s->v);
    return out;
}
static jlongArray reject_gate(JNIEnv *env,State *s,EGLDisplay d,EGLContext ctx,EGLSurface surface,int reason){
    s->v[F_GATE_FAILURE]=reason;
    need(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);egl_ok();
    need(eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();
    need(eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();
    need(eglTerminate(d)==EGL_TRUE);egl_ok();
    return report(env,s); /* incomplete prefix only; cannot pass */
}
static GLuint compile_shader(State *s,GLenum kind,const GLchar *src){
    GLuint sh=glCreateShader(kind);need(sh!=0);
    glShaderSource(sh,1,&src,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);
    need(status==GL_TRUE);gl_ok();++s->v[F_COMPILED_SHADERS];return sh;
}
static void bind_texture(GLuint t){
    glBindTexture(GL_TEXTURE_2D,t);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
static void draw(State *s){
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES,0,3);glFinish();gl_ok();++s->v[F_DRAW_CALLS];
}
static void readback(State *s,GLubyte *out,int g,int matchesIndex,int hashIndex,const GLubyte *before){
    glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();++s->v[F_READBACKS];
    int matches=0;uint32_t h=UINT32_C(2166136261);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)for(int k=0;k<CHANNELS;k++){
        int i=(y*SIDE+x)*CHANNELS+k;GLubyte b=out[i];
        need(b==pixel(g,x,y,k));++matches;h=(h^b)*UINT32_C(16777619);
        if(before!=NULL){
            if(k==3){need(before[i]==b);++s->v[F_UNCHANGED_ALPHA_BYTES];}
            else{need(before[i]!=b);++s->v[F_CHANGED_RGB_BYTES];}
        }
    }
    s->v[matchesIndex]=matches;s->v[hashIndex]=h;s->v[F_TOTAL_BYTE_COMPARISONS]+=matches;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armimageprobe_ArmImageProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    need(s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    need(eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);need(d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;need(eglInitialize(d,&major,&minor)==EGL_TRUE);
    need(major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    need(eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;need(eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    need((config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES2_BIT)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);need(surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    need(eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);need(ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    need(eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&(version==2||version==3));
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    need(eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    need(eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    const char *eglExt=eglQueryString(d,EGL_EXTENSIONS);egl_ok();
    const char *glExt=(const char *)glGetString(GL_EXTENSIONS);gl_ok();
    const char *required[]={"EGL_KHR_image_base","EGL_ANDROID_get_native_client_buffer","EGL_ANDROID_image_native_buffer"};
    for(size_t i=0;i<sizeof(required)/sizeof(required[0]);i++)s.v[F_REQUIRED_EGL_EXTENSIONS]+=has_extension(eglExt,required[i]);
    s.v[F_REQUIRED_GL_EXTENSION]=has_extension(glExt,"GL_OES_EGL_image");
    if(s.v[F_REQUIRED_EGL_EXTENSIONS]!=3||s.v[F_REQUIRED_GL_EXTENSION]!=1)return reject_gate(env,&s,d,ctx,surface,1);
    PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC getClient=(PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC)eglGetProcAddress("eglGetNativeClientBufferANDROID");
    PFNEGLCREATEIMAGEKHRPROC createImage=(PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
    PFNEGLDESTROYIMAGEKHRPROC destroyImage=(PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC imageTarget=(PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    s.v[F_RESOLVED_FUNCTIONS]=(getClient!=NULL)+(createImage!=NULL)+(destroyImage!=NULL)+(imageTarget!=NULL);
    if(s.v[F_RESOLVED_FUNCTIONS]!=4)return reject_gate(env,&s,d,ctx,surface,2);
    mark(&s,8);
    AHardwareBuffer_Desc requested={.width=SIDE,.height=SIDE,.layers=1,.format=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,.usage=BUFFER_USAGE};
    if(AHardwareBuffer_isSupported(&requested)!=1)return reject_gate(env,&s,d,ctx,surface,3);
    s.v[F_SUPPORTED]=1;mark(&s,9);
    AHardwareBuffer *buffer=NULL;
    if(AHardwareBuffer_allocate(&requested,&buffer)!=0||buffer==NULL)return reject_gate(env,&s,d,ctx,surface,4);
    s.v[F_ALLOCATED]=1;AHardwareBuffer_Desc desc={0};AHardwareBuffer_describe(buffer,&desc);
    need(desc.width==SIDE&&desc.height==SIDE&&desc.layers==1&&desc.format==AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM&&(desc.usage&BUFFER_USAGE)==BUFFER_USAGE);
    need(desc.stride>=SIDE&&desc.stride<=MAX_STRIDE);
    s.v[F_DESCRIPTION_VERIFIED]=1;s.v[F_STRIDE_BOUNDED]=1;mark(&s,10);
    const GLchar *vs="attribute vec2 aPos; varying vec2 vUV; void main(){vUV=(aPos+1.0)*0.5;gl_Position=vec4(aPos,0.0,1.0);}";
    const GLchar *fs="precision mediump float; varying vec2 vUV; uniform sampler2D uTex; void main(){gl_FragColor=texture2D(uTex,vUV);}";
    GLuint vert=compile_shader(&s,GL_VERTEX_SHADER,vs),frag=compile_shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,11);
    GLuint program=glCreateProgram();need(program!=0);
    glAttachShader(program,vert);glAttachShader(program,frag);glBindAttribLocation(program,0,"aPos");glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);need(linked==GL_TRUE&&glGetAttribLocation(program,"aPos")==0);
    GLint sampler=glGetUniformLocation(program,"uTex");need(sampler>=0);glUseProgram(program);glUniform1i(sampler,0);
    gl_ok();s.v[F_LINKED_PROGRAM]=1;mark(&s,12);
    GLuint target=0;glGenTextures(1,&target);need(target!=0);
    glActiveTexture(GL_TEXTURE0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ALIGNMENT,1);
    bind_texture(target);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SIDE,SIDE,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    need(glIsTexture(target));gl_ok();s.v[F_TARGET_TEXTURE_CREATED]=1;mark(&s,13);
    GLuint fbo=0;glGenFramebuffers(1,&fbo);need(fbo!=0);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    need(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();s.v[F_FRAMEBUFFER_COMPLETE]=1;mark(&s,14);
    const GLfloat vertices[]={-1,-1,3,-1,-1,3};
    GLuint vbo=0;glGenBuffers(1,&vbo);need(vbo!=0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
    need(glIsBuffer(vbo));glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,(const void *)0);glEnableVertexAttribArray(0);
    glViewport(0,0,SIDE,SIDE);glDisable(GL_BLEND);glDisable(GL_DITHER);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glBindTexture(GL_TEXTURE_2D,0);
    gl_ok();s.v[F_VERTEX_BUFFER_CREATED]=1;mark(&s,15);
    GLubyte first[SIDE*SIDE*CHANNELS],second[SIDE*SIDE*CHANNELS];
    for(int g=1;g<=2;g++){
        int e=16+(g-1)*9;
        void *mapping=NULL;
        need(AHardwareBuffer_lock(buffer,AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN,-1,NULL,&mapping)==0&&mapping!=NULL);
        ++s.v[F_CPU_WRITE_LOCKS];mark(&s,e);
        unsigned char *bytes=mapping;
        for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)for(int k=0;k<CHANNELS;k++){
            bytes[((size_t)y*desc.stride+(size_t)x)*CHANNELS+(size_t)k]=pixel(g,x,y,k);
            ++s.v[F_LOGICAL_BYTES_WRITTEN];
        }
        need(AHardwareBuffer_unlock(buffer,NULL)==0);mapping=NULL;bytes=NULL;
        ++s.v[F_CPU_UNLOCKS];mark(&s,e+1);
        EGLClientBuffer client=getClient(buffer);need(client!=NULL);egl_ok();++s.v[F_NATIVE_CLIENT_BUFFERS];mark(&s,e+2);
        const EGLint imageAttrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
        EGLImageKHR image=createImage(d,EGL_NO_CONTEXT,EGL_NATIVE_BUFFER_ANDROID,client,imageAttrs);
        need(image!=EGL_NO_IMAGE_KHR);egl_ok();++s.v[F_IMAGES_CREATED];mark(&s,e+3);
        GLuint source=0;glGenTextures(1,&source);need(source!=0&&source!=target);
        bind_texture(source);imageTarget(GL_TEXTURE_2D,(GLeglImageOES)image);
        need(glIsTexture(source));gl_ok();++s.v[F_IMPORTED_TEXTURES];mark(&s,e+4);
        draw(&s);mark(&s,e+5);
        if(g==1)readback(&s,first,g,F_GENERATION1_MATCHES,F_GENERATION1_HASH,NULL);
        else readback(&s,second,g,F_GENERATION2_MATCHES,F_GENERATION2_HASH,first);
        mark(&s,e+6);
        // Complete all GL work, retire the sibling, then destroy the image
        // before a subsequent CPU write. Keep the AHardwareBuffer owner live.
        glFinish();glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(1,&source);
        need(!glIsTexture(source));gl_ok();++s.v[F_IMPORTED_TEXTURES_DELETED];mark(&s,e+7);
        need(destroyImage(d,image)==EGL_TRUE);egl_ok();++s.v[F_IMAGES_DESTROYED];mark(&s,e+8);
    }
    need(s.v[F_LOGICAL_BYTES_WRITTEN]==512&&s.v[F_TOTAL_BYTE_COMPARISONS]==512&&s.v[F_CHANGED_RGB_BYTES]==192&&s.v[F_UNCHANGED_ALPHA_BYTES]==64);
    AHardwareBuffer_release(buffer);buffer=NULL;s.v[F_HARDWARE_BUFFER_RELEASED]=1;mark(&s,34);
    glDisableVertexAttribArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glUseProgram(0);
    glDeleteFramebuffers(1,&fbo);glDeleteBuffers(1,&vbo);glDeleteTextures(1,&target);
    glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);
    need(!glIsFramebuffer(fbo)&&!glIsBuffer(vbo)&&!glIsTexture(target)&&
         !glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));
    gl_ok();s.v[F_OTHER_GL_OBJECTS_DELETED]=6;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,35);
    need(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    need(eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&
         eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,36);
    need(eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,37);
    need(eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,38);
    need(eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,39);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;need(s.v[F_CALLER_RETAINED]);
    mark(&s,40);need(s.events==TRACE_SIZE);
    return report(env,&s);
}
