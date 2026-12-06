/* Owned native ES3 instanced attribute divisors 0/1/2 and zero-instance draw under ARM64 translation. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_TARGET_TEXTURE_CREATED, F_FRAMEBUFFER_COMPLETE, F_VERTEX_ARRAY_CREATED, F_INITIAL_ATTRIBUTE_STATE_VERIFIED, F_VERTEX_BUFFERS_CREATED, F_POSITION_BYTES_UPLOADED, F_INSTANCE_OFFSET_BYTES_UPLOADED, F_INSTANCE_COLOR_BYTES_UPLOADED, F_ATTRIBUTE_SETUPS, F_INITIAL_DIVISOR_SETUPS, F_DIVISOR_CHANGES, F_ATTRIBUTE_CAPTURE_CHECKS, F_GLOBAL_ARRAY_BUFFER_ZERO_CHECKS, F_DIVISOR2_DRAWS, F_DIVISOR1_DRAWS, F_ZERO_INSTANCE_DRAWS, F_INSTANCED_DRAW_COMMANDS, F_INSTANCES_REQUESTED, F_READBACKS, F_FIRST_MATCHES, F_FIRST_HASH, F_SECOND_MATCHES, F_SECOND_HASH, F_ZERO_MATCHES, F_ZERO_HASH, F_RETURN_MATCHES, F_RETURN_HASH, F_TOTAL_BYTE_COMPARISONS, F_DIVISOR_CHANGE_CHANGED_BYTES, F_DIVISOR_CHANGE_UNCHANGED_BYTES, F_RETURN_BYTES_IDENTICAL, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, PIXEL_BYTES=256, TRACE_SIZE=41 };
_Static_assert(PIXEL_BYTES==SIDE*SIDE*4&&sizeof(GLfloat)==4,"bounded RGBA/float layout");
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE];int events;} State;
/* Only owned, synchronous JNI execution uses this thread-local diagnostic.
 * A failed assertion returns a bounded tuple, not a partial success report.
 * No signal handlers or raw values are captured. Failed test resources are left
 * to termination of this synthetic instrumentation process, not claimed retired. */
typedef struct {
    jmp_buf escape;
    JNIEnv *env;
    jobject self;
    jmethodID callback,compareCallback;
    EGLDisplay display;EGLContext context;EGLSurface surface;
    GLuint vao,program;
    int lastPhase,failedCheck,attributeIndex,attributeProperty;
    int expectedDivisor,nativeDivisor,nativeQueryError,javaStatus,javaDivisor,javaQueryError;
} Diagnostic;
static _Thread_local Diagnostic diagnostic;
static void fail_check(int site){
    diagnostic.failedCheck=site;
    longjmp(diagnostic.escape,1);
}
#define require_check(site,ok) do {if(!(ok))fail_check(site);} while(0)
static void checkpoint(int phase){
    JNIEnv *env=diagnostic.env;
    (*env)->CallVoidMethod(env,diagnostic.self,diagnostic.callback,(jint)phase);
    if((*env)->ExceptionCheck(env))longjmp(diagnostic.escape,1);
    diagnostic.lastPhase=phase;
}
static int property_code(GLenum name){
    switch(name){
        case GL_VERTEX_ATTRIB_ARRAY_ENABLED:return 1;
        case GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING:return 2;
        case GL_VERTEX_ATTRIB_ARRAY_SIZE:return 3;
        case GL_VERTEX_ATTRIB_ARRAY_TYPE:return 4;
        case GL_VERTEX_ATTRIB_ARRAY_NORMALIZED:return 5;
        case GL_VERTEX_ATTRIB_ARRAY_STRIDE:return 6;
        case GL_VERTEX_ATTRIB_ARRAY_DIVISOR:return 7;
        default:return 0;
    }
}
/* Zero is not-observed; never retain arbitrary values or GL/EGL handles. */
static int divisor_category(GLint v){return v==-1?1:v==0?2:v==1?3:v==2?4:5;}
static int error_category(GLenum e){return e==GL_NO_ERROR?1:e==GL_INVALID_ENUM?2:e==GL_INVALID_VALUE?3:e==GL_INVALID_OPERATION?4:5;}
static int comparison_binding(void){
    if(diagnostic.display==EGL_NO_DISPLAY||diagnostic.context==EGL_NO_CONTEXT||
       diagnostic.surface==EGL_NO_SURFACE||diagnostic.vao==0||diagnostic.program==0)return 0;
    if(eglGetCurrentDisplay()!=diagnostic.display||eglGetCurrentContext()!=diagnostic.context||
       eglGetCurrentSurface(EGL_DRAW)!=diagnostic.surface||eglGetCurrentSurface(EGL_READ)!=diagnostic.surface)return 0;
    if(eglGetError()!=EGL_SUCCESS)return 0;
    GLint vao=-1,program=-1;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    GLenum e=glGetError();return e==GL_NO_ERROR&&(GLuint)vao==diagnostic.vao&&(GLuint)program==diagnostic.program;
}
static void compare_failed_divisor(GLuint index,GLint expected,GLint actual,GLenum error){
    diagnostic.expectedDivisor=divisor_category(expected);diagnostic.nativeDivisor=divisor_category(actual);
    diagnostic.nativeQueryError=error_category(error);
    if(!comparison_binding()){diagnostic.javaStatus=1;return;}
    JNIEnv *env=diagnostic.env;
    jint packed=(*env)->CallIntMethod(env,diagnostic.self,diagnostic.compareCallback,(jint)index,(jint)diagnostic.vao,(jint)diagnostic.program);
    if((*env)->ExceptionCheck(env)){(*env)->ExceptionClear(env);diagnostic.javaStatus=7;return;}
    if(!comparison_binding()){diagnostic.javaStatus=8;return;}
    if(packed<0||packed>699){diagnostic.javaStatus=7;return;}
    int status=packed/100,value=(packed/10)%10,queryError=packed%10;
    if(status<2||status>6||(status==4?(value<1||value>5||queryError<1||queryError>5):(value!=0||queryError!=0))){
        diagnostic.javaStatus=7;return;
    }
    diagnostic.javaStatus=status;diagnostic.javaDivisor=value;diagnostic.javaQueryError=queryError;
}
static jlongArray diagnostic_result(JNIEnv *env){
    if((*env)->ExceptionCheck(env))return NULL;
    const jlong values[10]={diagnostic.lastPhase,diagnostic.failedCheck,diagnostic.attributeIndex,diagnostic.attributeProperty,
        diagnostic.expectedDivisor,diagnostic.nativeDivisor,diagnostic.nativeQueryError,diagnostic.javaStatus,diagnostic.javaDivisor,diagnostic.javaQueryError};
    jlongArray result=(*env)->NewLongArray(env,10);
    if(result!=NULL)(*env)->SetLongArrayRegion(env,result,0,10,values);
    return result;
}
static void mark(State *s,int e){require_check(1,s->events<TRACE_SIZE);s->v[F_FIELD_COUNT+s->events++]=e;checkpoint(e);}
static void egl_ok(void){require_check(2,eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){require_check(3,glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;require_check(4,eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(5,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);require_check(6,status==GL_TRUE&&glIsShader(sh));
    gl_ok();++s->v[F_COMPILED_SHADERS];return sh;
}
static GLint get_int(GLenum name){GLint v=-1;glGetIntegerv(name,&v);gl_ok();return v;}
static void attrib(GLuint index,GLenum name,GLint expected){
    diagnostic.attributeIndex=(int)index;diagnostic.attributeProperty=property_code(name);
    GLint v=-1;glGetVertexAttribiv(index,name,&v);
    GLenum queryError=GL_NO_ERROR;
    if(name==GL_VERTEX_ATTRIB_ARRAY_DIVISOR){
        queryError=glGetError();
        if(v!=expected||queryError!=GL_NO_ERROR)compare_failed_divisor(index,expected,v,queryError);
    }
    require_check(7,v==expected);
    if(name==GL_VERTEX_ATTRIB_ARRAY_DIVISOR){if(queryError!=GL_NO_ERROR)fail_check(3);}
    else gl_ok();
    diagnostic.attributeIndex=3;diagnostic.attributeProperty=0;
}
static void setup(State *s,GLuint buffer,GLuint index,GLint size,const GLfloat *data,GLsizeiptr bytes,int field){
    glBindBuffer(GL_ARRAY_BUFFER,buffer);glBufferData(GL_ARRAY_BUFFER,bytes,data,GL_STATIC_DRAW);
    GLint actual=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&actual);
    require_check(8,glIsBuffer(buffer)&&actual==bytes);
    glVertexAttribPointer(index,size,GL_FLOAT,GL_FALSE,0,(const void *)0);glEnableVertexAttribArray(index);
    gl_ok();++s->v[F_VERTEX_BUFFERS_CREATED];++s->v[F_ATTRIBUTE_SETUPS];s->v[field]=bytes;
}
static void capture(State *s,GLuint vao,const GLuint *buffers,GLuint divisor){
    require_check(9,(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&get_int(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0);
    ++s->v[F_GLOBAL_ARRAY_BUFFER_ZERO_CHECKS];
    for(GLuint i=0;i<3;i++){
        attrib(i,GL_VERTEX_ATTRIB_ARRAY_ENABLED,GL_TRUE);attrib(i,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,(GLint)buffers[i]);
        attrib(i,GL_VERTEX_ATTRIB_ARRAY_SIZE,i==2?4:2);attrib(i,GL_VERTEX_ATTRIB_ARRAY_TYPE,GL_FLOAT);
        attrib(i,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,GL_FALSE);attrib(i,GL_VERTEX_ATTRIB_ARRAY_STRIDE,0);
        attrib(i,GL_VERTEX_ATTRIB_ARRAY_DIVISOR,(GLint)(i==0?0:i==1?1:divisor));
        diagnostic.attributeIndex=(int)i;diagnostic.attributeProperty=8;
        void *p=NULL;glGetVertexAttribPointerv(i,GL_VERTEX_ATTRIB_ARRAY_POINTER,&p);require_check(10,p==NULL);gl_ok();
        diagnostic.attributeIndex=3;diagnostic.attributeProperty=0;
        ++s->v[F_ATTRIBUTE_CAPTURE_CHECKS];
    }
}
static void complete(GLuint fbo){
    require_check(11,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fbo&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fbo);
    require_check(12,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gl_ok();
}
static uint32_t readback(State *s,GLuint fbo,GLubyte *out,int epoch){
    complete(fbo);require_check(13,get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1
        &&get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0
        &&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0);
    glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();
    const GLubyte colors[4][4]={{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,255,255}};
    uint32_t h=UINT32_C(2166136261);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)for(int k=0;k<4;k++){
        int quadrant=(x>=4)+(y>=4)*2;
        GLubyte expected=epoch==2?(GLubyte)(k==3?255:0):colors[epoch==1?quadrant:quadrant/2][k];
        GLubyte b=out[(y*SIDE+x)*4+k];require_check(14,b==expected);h=(h^b)*UINT32_C(16777619);++s->v[F_TOTAL_BYTE_COMPARISONS];
    }
    ++s->v[F_READBACKS];return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(15,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(16,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(17,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(18,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(19,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(20,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(21,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(22,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(23,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(24,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(25,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(26,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(27,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(28,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();diagnostic.display=d;diagnostic.context=ctx;diagnostic.surface=surface;s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(29,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    const GLchar *vs="#version 300 es\nlayout(location=0) in vec2 aPos;layout(location=1) in vec2 aOffset;layout(location=2) in vec4 aColor;out vec4 vColor;void main(){gl_Position=vec4(aPos+aOffset,0.0,1.0);vColor=aColor;}";
    const GLchar *fs="#version 300 es\nprecision highp float;in vec4 vColor;out vec4 color;void main(){color=vColor;}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs),frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,9);
    GLuint program=glCreateProgram();require_check(30,program!=0);glAttachShader(program,vert);glAttachShader(program,frag);glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);
    require_check(31,linked==GL_TRUE&&glIsProgram(program)&&glGetAttribLocation(program,"aPos")==0&&glGetAttribLocation(program,"aOffset")==1&&glGetAttribLocation(program,"aColor")==2);
    glUseProgram(program);gl_ok();diagnostic.program=program;s.v[F_LINKED_PROGRAM]=1;mark(&s,10);
    GLuint texture=0,fbo=0;glGenTextures(1,&texture);require_check(32,texture!=0);glBindTexture(GL_TEXTURE_2D,texture);
    glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);require_check(33,glIsTexture(texture));gl_ok();s.v[F_TARGET_TEXTURE_CREATED]=1;mark(&s,11);
    glGenFramebuffers(1,&fbo);require_check(34,fbo!=0);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);
    require_check(35,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();s.v[F_FRAMEBUFFER_COMPLETE]=1;mark(&s,12);
    require_check(36,get_int(GL_MAX_VERTEX_ATTRIBS)>=3);
    GLuint vao=0,buffers[3]={0};glGenVertexArrays(1,&vao);require_check(37,vao!=0);glBindVertexArray(vao);require_check(38,glIsVertexArray(vao));diagnostic.vao=vao;
    for(GLuint i=0;i<3;i++){attrib(i,GL_VERTEX_ATTRIB_ARRAY_ENABLED,GL_FALSE);attrib(i,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,0);attrib(i,GL_VERTEX_ATTRIB_ARRAY_DIVISOR,0);}
    require_check(39,get_int(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0);gl_ok();s.v[F_VERTEX_ARRAY_CREATED]=1;s.v[F_INITIAL_ATTRIBUTE_STATE_VERIFIED]=1;mark(&s,13);
    glGenBuffers(3,buffers);for(int i=0;i<3;i++){require_check(40,buffers[i]!=0);for(int j=0;j<i;j++)require_check(41,buffers[i]!=buffers[j]);}
    const GLfloat positions[8]={-0.5f,-0.5f,0.5f,-0.5f,-0.5f,0.5f,0.5f,0.5f};
    const GLfloat offsets[8]={-0.5f,-0.5f,0.5f,-0.5f,-0.5f,0.5f,0.5f,0.5f};
    const GLfloat colors[16]={1,0,0,1,0,1,0,1,0,0,1,1,1,1,1,1};
    setup(&s,buffers[0],0,2,positions,sizeof(positions),F_POSITION_BYTES_UPLOADED);mark(&s,14);
    setup(&s,buffers[1],1,2,offsets,sizeof(offsets),F_INSTANCE_OFFSET_BYTES_UPLOADED);mark(&s,15);
    setup(&s,buffers[2],2,4,colors,sizeof(colors),F_INSTANCE_COLOR_BYTES_UPLOADED);mark(&s,16);
    for(GLuint i=0;i<3;i++){glVertexAttribDivisor(i,i);gl_ok();attrib(i,GL_VERTEX_ATTRIB_ARRAY_DIVISOR,(GLint)i);++s.v[F_INITIAL_DIVISOR_SETUPS];}
    mark(&s,17);
    glBindBuffer(GL_ARRAY_BUFFER,0);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glViewport(0,0,SIDE,SIDE);glDisable(GL_BLEND);glDisable(GL_DITHER);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);gl_ok();mark(&s,18);
    GLubyte images[4][PIXEL_BYTES];GLuint currentDivisor=2;
    const int matchFields[4]={F_FIRST_MATCHES,F_SECOND_MATCHES,F_ZERO_MATCHES,F_RETURN_MATCHES};
    const int hashFields[4]={F_FIRST_HASH,F_SECOND_HASH,F_ZERO_HASH,F_RETURN_HASH};
    for(int i=0;i<4;i++){
        int e=19+i*4;GLuint divisor=i==0||i==3?2:1;GLsizei count=i==2?0:4;
        if(currentDivisor!=divisor){glVertexAttribDivisor(2,divisor);gl_ok();currentDivisor=divisor;++s.v[F_DIVISOR_CHANGES];}
        mark(&s,e);capture(&s,vao,buffers,divisor);require_check(42,(GLuint)get_int(GL_CURRENT_PROGRAM)==program);mark(&s,e+1);
        complete(fbo);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,count);gl_ok();++s.v[F_INSTANCED_DRAW_COMMANDS];s.v[F_INSTANCES_REQUESTED]+=count;
        if(count==0)++s.v[F_ZERO_INSTANCE_DRAWS];else ++s.v[divisor==2?F_DIVISOR2_DRAWS:F_DIVISOR1_DRAWS];
        mark(&s,e+2);
        uint32_t h=readback(&s,fbo,images[i],i);s.v[matchFields[i]]=PIXEL_BYTES;s.v[hashFields[i]]=h;mark(&s,e+3);
    }
    for(int i=0;i<PIXEL_BYTES;i++){
        require_check(43,images[0][i]==images[3][i]);++s.v[F_RETURN_BYTES_IDENTICAL];
        ++s.v[images[0][i]==images[1][i]?F_DIVISOR_CHANGE_UNCHANGED_BYTES:F_DIVISOR_CHANGE_CHANGED_BYTES];
    }
    require_check(44,s.v[F_TOTAL_BYTE_COMPARISONS]==1024&&s.v[F_RETURN_BYTES_IDENTICAL]==256
        &&s.v[F_DIVISOR_CHANGE_CHANGED_BYTES]==96&&s.v[F_DIVISOR_CHANGE_UNCHANGED_BYTES]==160
        &&s.v[F_INSTANCES_REQUESTED]==12&&s.v[F_DIVISOR_CHANGES]==2);mark(&s,35);
    glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glBindTexture(GL_TEXTURE_2D,0);glBindFramebuffer(GL_FRAMEBUFFER,0);glUseProgram(0);
    glDeleteVertexArrays(1,&vao);glDeleteBuffers(3,buffers);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&texture);
    glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);
    for(int i=0;i<3;i++)require_check(45,!glIsBuffer(buffers[i]));
    require_check(46,!glIsVertexArray(vao)&&!glIsFramebuffer(fbo)&&!glIsTexture(texture)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));
    gl_ok();s.v[F_GL_OBJECTS_DELETED]=9;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,36);
    require_check(47,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(48,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,37);
    require_check(49,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,38);
    require_check(50,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,39);
    require_check(51,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,40);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(52,s.v[F_CALLER_RETAINED]);mark(&s,41);
    s.v[F_EVENT_COUNT]=s.events;require_check(53,s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_arminstanceprobe_ArmInstanceProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;
    diagnostic.attributeIndex=3;diagnostic.attributeProperty=0;
    diagnostic.expectedDivisor=0;diagnostic.nativeDivisor=0;diagnostic.nativeQueryError=0;
    diagnostic.javaStatus=0;diagnostic.javaDivisor=0;diagnostic.javaQueryError=0;
    diagnostic.display=EGL_NO_DISPLAY;diagnostic.context=EGL_NO_CONTEXT;diagnostic.surface=EGL_NO_SURFACE;
    diagnostic.vao=0;diagnostic.program=0;
    jclass cls=(*env)->GetObjectClass(env,self);
    if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    if(diagnostic.callback==NULL){(*env)->DeleteLocalRef(env,cls);return NULL;}
    diagnostic.compareCallback=(*env)->GetMethodID(env,cls,"compareDivisor","(III)I");
    (*env)->DeleteLocalRef(env,cls);
    if(diagnostic.compareCallback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);
    return execute(env,uid,pid,tid);
}
