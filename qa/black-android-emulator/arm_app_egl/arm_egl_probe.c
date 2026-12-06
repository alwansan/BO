/* Owned offscreen EGL/GLES2 texture draw and partial update under ARM64 translation.
   No native window, physical display, external textures or game resources. */
#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_TEXTURE_OBJECTS, F_DISTINCT_TEXTURES, F_INITIAL_UPLOAD_BYTES, F_FRAMEBUFFER_COMPLETE, F_VERTEX_BUFFER_CREATED, F_DRAW_CALLS, F_READBACKS, F_GENERATION1_MATCHES, F_GENERATION1_HASH, F_PATCH_UPLOAD_BYTES, F_GENERATION2_MATCHES, F_GENERATION2_HASH, F_PATCH_PIXELS_MATCHED, F_OUTSIDE_PIXELS_MATCHED, F_CHANGED_PATCH_RGB_BYTES, F_UNCHANGED_OUTSIDE_BYTES, F_TOTAL_BYTE_COMPARISONS, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, PATCH_X=2, PATCH_Y=1, PATCH_W=4, PATCH_H=3, CHANNELS=4, TRACE_SIZE=23 };
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
static void need(int ok){if(!ok)abort();}
static void mark(State *s,int e){need(s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;}
static void egl_ok(void){need(eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){need(glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;need(eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static int in_patch(int x,int y){return x>=PATCH_X&&x<PATCH_X+PATCH_W&&y>=PATCH_Y&&y<PATCH_Y+PATCH_H;}
static GLubyte pixel(int g,int x,int y,int k){
    if(k==3)return 255;
    int q=k==0?x:k==1?y:x+y;
    return (GLubyte)(((q+g)&1)*255);
}
static void fill(GLubyte *p,int g,int x0,int y0,int w,int h){
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int k=0;k<CHANNELS;k++)
        p[(y*w+x)*CHANNELS+k]=pixel(g,x+x0,y+y0,k);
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
static void readback(State *s,GLubyte *out,int patched,int matchesIndex,int hashIndex,const GLubyte *before){
    glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();++s->v[F_READBACKS];
    int matches=0;uint32_t h=UINT32_C(2166136261);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        int patch=patched&&in_patch(x,y);int pixelMatches=0;
        for(int k=0;k<CHANNELS;k++){
            int i=(y*SIDE+x)*CHANNELS+k;GLubyte b=out[i];
            pixelMatches+=b==pixel(patch?2:1,x,y,k);h=(h^b)*UINT32_C(16777619);
            if(patched){
                need(before!=NULL);
                if(patch&&k!=3){need(before[i]!=b);++s->v[F_CHANGED_PATCH_RGB_BYTES];}
                if(!patch){need(before[i]==b);++s->v[F_UNCHANGED_OUTSIDE_BYTES];}
            }
        }
        need(pixelMatches==CHANNELS);matches+=pixelMatches;
        if(patched)++s->v[patch?F_PATCH_PIXELS_MATCHED:F_OUTSIDE_PIXELS_MATCHED];
    }
    s->v[matchesIndex]=matches;s->v[hashIndex]=h;s->v[F_TOTAL_BYTE_COMPARISONS]+=matches;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armeglprobe_ArmEglProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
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
    const GLchar *vs="attribute vec2 aPos; varying vec2 vUV; void main(){vUV=(aPos+1.0)*0.5;gl_Position=vec4(aPos,0.0,1.0);}";
    const GLchar *fs="precision mediump float; varying vec2 vUV; uniform sampler2D uTex; void main(){gl_FragColor=texture2D(uTex,vUV);}";
    GLuint vert=compile_shader(&s,GL_VERTEX_SHADER,vs),frag=compile_shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,8);
    GLuint program=glCreateProgram();need(program!=0);
    glAttachShader(program,vert);glAttachShader(program,frag);glBindAttribLocation(program,0,"aPos");glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);need(linked==GL_TRUE&&glGetAttribLocation(program,"aPos")==0);
    GLint sampler=glGetUniformLocation(program,"uTex");need(sampler>=0);glUseProgram(program);glUniform1i(sampler,0);
    gl_ok();s.v[F_LINKED_PROGRAM]=1;mark(&s,9);
    GLuint tex[2]={0};glGenTextures(2,tex);need(tex[0]!=0&&tex[1]!=0&&tex[0]!=tex[1]);
    glActiveTexture(GL_TEXTURE0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ALIGNMENT,1);
    GLubyte initial[SIDE*SIDE*CHANNELS];fill(initial,1,0,0,SIDE,SIDE);
    bind_texture(tex[0]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SIDE,SIDE,0,GL_RGBA,GL_UNSIGNED_BYTE,initial);
    bind_texture(tex[1]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SIDE,SIDE,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    need(glIsTexture(tex[0])&&glIsTexture(tex[1]));gl_ok();
    s.v[F_TEXTURE_OBJECTS]=2;s.v[F_DISTINCT_TEXTURES]=1;s.v[F_INITIAL_UPLOAD_BYTES]=sizeof(initial);mark(&s,10);
    GLuint fbo=0;glGenFramebuffers(1,&fbo);need(fbo!=0);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);
    need(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();s.v[F_FRAMEBUFFER_COMPLETE]=1;mark(&s,11);
    const GLfloat vertices[]={-1,-1,3,-1,-1,3};
    GLuint vbo=0;glGenBuffers(1,&vbo);need(vbo!=0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
    need(glIsBuffer(vbo));glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,(const void *)0);glEnableVertexAttribArray(0);
    glViewport(0,0,SIDE,SIDE);glDisable(GL_BLEND);glDisable(GL_DITHER);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glBindTexture(GL_TEXTURE_2D,tex[0]);
    gl_ok();s.v[F_VERTEX_BUFFER_CREATED]=1;mark(&s,12);
    GLubyte first[SIDE*SIDE*CHANNELS],second[SIDE*SIDE*CHANNELS];
    draw(&s);mark(&s,13);
    readback(&s,first,0,F_GENERATION1_MATCHES,F_GENERATION1_HASH,NULL);mark(&s,14);
    GLubyte patch[PATCH_W*PATCH_H*CHANNELS];fill(patch,2,PATCH_X,PATCH_Y,PATCH_W,PATCH_H);
    glTexSubImage2D(GL_TEXTURE_2D,0,PATCH_X,PATCH_Y,PATCH_W,PATCH_H,GL_RGBA,GL_UNSIGNED_BYTE,patch);
    gl_ok();s.v[F_PATCH_UPLOAD_BYTES]=sizeof(patch);mark(&s,15);
    draw(&s);mark(&s,16);
    readback(&s,second,1,F_GENERATION2_MATCHES,F_GENERATION2_HASH,first);mark(&s,17);
    need(s.v[F_TOTAL_BYTE_COMPARISONS]==512&&s.v[F_CHANGED_PATCH_RGB_BYTES]==36&&s.v[F_UNCHANGED_OUTSIDE_BYTES]==208);
    glDisableVertexAttribArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glUseProgram(0);
    glDeleteFramebuffers(1,&fbo);glDeleteBuffers(1,&vbo);glDeleteTextures(2,tex);
    glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);
    need(!glIsFramebuffer(fbo)&&!glIsBuffer(vbo)&&!glIsTexture(tex[0])&&!glIsTexture(tex[1])&&
         !glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));
    gl_ok();s.v[F_GL_OBJECTS_DELETED]=7;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,18);
    need(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    need(eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&
         eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,19);
    need(eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,20);
    need(eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,21);
    need(eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,22);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;need(s.v[F_CALLER_RETAINED]);
    mark(&s,23);s.v[F_EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
