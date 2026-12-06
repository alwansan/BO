/* Batch73: owned ES3 transform feedback capture of two guarded buffer ranges. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_REFLECTED_VARYINGS, F_INTERLEAVED_INT_VEC4_VERIFIED, F_UNIFORM_LOCATED, F_VERTEX_ARRAY_CREATED, F_DEFAULT_FRAMEBUFFER_VERIFIED, F_FEEDBACK_LIMITS_ADMITTED, F_FEEDBACK_OBJECT_CREATED, F_FEEDBACK_INITIALLY_INACTIVE, F_OUTPUT_BUFFER_CREATED, F_OUTPUT_BYTES_INITIALIZED, F_RASTERIZER_DISCARD_ENABLED, F_QUERY_NAME_GENERATED, F_RANGE_BINDINGS_VERIFIED, F_UNIFORM_VALUES_VERIFIED, F_BEGIN_QUERIES, F_BEGIN_FEEDBACK, F_ACTIVE_FEEDBACK_CHECKS, F_POINT_DRAWS, F_VERTICES_REQUESTED, F_END_FEEDBACK, F_END_QUERIES, F_INACTIVE_FEEDBACK_CHECKS, F_PRIMITIVE_QUERIES_READ, F_FIRST_PRIMITIVES_WRITTEN, F_SECOND_PRIMITIVES_WRITTEN, F_INDEXED_BINDINGS_CLEARED, F_MAPS, F_UNMAPS, F_FIRST_MATCHES, F_FIRST_HASH, F_SECOND_MATCHES, F_SECOND_HASH, F_FIRST_CAPTURED_BYTES_MATCHED, F_SECOND_CAPTURED_BYTES_MATCHED, F_FIRST_FUTURE_BYTES_UNTOUCHED, F_FIRST_GUARD_BYTES_MATCHED, F_SECOND_GUARD_BYTES_MATCHED, F_RETAINED_FIRST_BYTES_MATCHED, F_TOTAL_BYTE_COMPARISONS, F_RASTERIZER_DISCARD_DISABLED, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=34, BUFFER_BYTES=176, CAPTURE_BYTES=64, VERTEX_COUNT=4 };
_Static_assert(sizeof(int32_t)==4&&sizeof(GLint)==4&&CAPTURE_BYTES==VERTEX_COUNT*16,"exact signed 32-bit layout");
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
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(5,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);require_check(6,status==GL_TRUE&&glIsShader(sh));
    gl_ok();++s->v[F_COMPILED_SHADERS];return sh;
}
static GLint get_int(GLenum name){GLint v=-1;glGetIntegerv(name,&v);gl_ok();return v;}
static GLint get_indexed(GLenum name){GLint v=-1;glGetIntegeri_v(name,0,&v);gl_ok();return v;}
static GLint64 get_range(GLenum name){GLint64 v=-1;glGetInteger64i_v(name,0,&v);gl_ok();return v;}
static void feedback_state(GLboolean expected){
    GLboolean active=GL_FALSE,paused=GL_TRUE;
    glGetBooleanv(GL_TRANSFORM_FEEDBACK_ACTIVE,&active);glGetBooleanv(GL_TRANSFORM_FEEDBACK_PAUSED,&paused);
    gl_ok();require_check(7,active==expected&&paused==GL_FALSE);
}
static void fill_capture(unsigned char *out,int bias){
    for(int i=0;i<VERTEX_COUNT;i++){
        const int32_t values[4]={bias+i,bias-2*i,3*i+1,-bias-i};
        memcpy(out+i*16,values,sizeof(values));
    }
}
static uint32_t readback(State *s,GLuint buffer,int epoch,const unsigned char *expected){
    require_check(8,get_int(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0&&get_indexed(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0);
    feedback_state(GL_FALSE);glBindBuffer(GL_COPY_READ_BUFFER,buffer);
    require_check(9,(GLuint)get_int(GL_COPY_READ_BUFFER_BINDING)==buffer);
    GLint bytes=0,mapped=1;glGetBufferParameteriv(GL_COPY_READ_BUFFER,GL_BUFFER_SIZE,&bytes);
    glGetBufferParameteriv(GL_COPY_READ_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();
    require_check(10,bytes==BUFFER_BYTES&&mapped==GL_FALSE);
    const unsigned char *p=glMapBufferRange(GL_COPY_READ_BUFFER,0,BUFFER_BYTES,GL_MAP_READ_BIT);
    gl_ok();require_check(11,p!=NULL);++s->v[F_MAPS];
    glGetBufferParameteriv(GL_COPY_READ_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();require_check(12,mapped==GL_TRUE);
    uint32_t h=UINT32_C(2166136261);int matches=0;
    for(int i=0;i<BUFFER_BYTES;i++){
        unsigned char b=p[i];require_check(13,b==expected[i]);h=(h^b)*UINT32_C(16777619);++matches;++s->v[F_TOTAL_BYTE_COMPARISONS];
        if(i>=16&&i<80)++s->v[epoch==0?F_FIRST_CAPTURED_BYTES_MATCHED:F_RETAINED_FIRST_BYTES_MATCHED];
        else if(i>=96&&i<160)++s->v[epoch==0?F_FIRST_FUTURE_BYTES_UNTOUCHED:F_SECOND_CAPTURED_BYTES_MATCHED];
        else ++s->v[epoch==0?F_FIRST_GUARD_BYTES_MATCHED:F_SECOND_GUARD_BYTES_MATCHED];
    }
    s->v[epoch==0?F_FIRST_MATCHES:F_SECOND_MATCHES]=matches;
    require_check(14,glUnmapBuffer(GL_COPY_READ_BUFFER)==GL_TRUE);gl_ok();++s->v[F_UNMAPS];
    glGetBufferParameteriv(GL_COPY_READ_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();require_check(15,mapped==GL_FALSE);
    glBindBuffer(GL_COPY_READ_BUFFER,0);require_check(16,get_int(GL_COPY_READ_BUFFER_BINDING)==0);
    return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(17,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(18,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(19,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(20,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(21,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(22,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(23,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(24,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(25,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(26,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(27,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(28,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(29,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(30,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(31,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    const uint32_t one=1;require_check(32,*(const unsigned char *)&one==1);
    const GLchar *vs="#version 300 es\nprecision highp int;uniform int uBias;flat out highp ivec4 captured;void main(){int i=gl_VertexID;captured=ivec4(uBias+i,uBias-2*i,3*i+1,-uBias-i);gl_Position=vec4(0.0,0.0,0.0,1.0);gl_PointSize=1.0;}";
    const GLchar *fs="#version 300 es\nprecision highp float;out vec4 color;void main(){color=vec4(1.0);}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs),frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,9);
    GLuint program=glCreateProgram();require_check(33,program!=0);glAttachShader(program,vert);glAttachShader(program,frag);
    const GLchar *varying="captured";
    glTransformFeedbackVaryings(program,1,&varying,GL_INTERLEAVED_ATTRIBS);gl_ok();glLinkProgram(program);
    GLint linked=0,mode=0,countVarying=0,maxName=0;
    glGetProgramiv(program,GL_LINK_STATUS,&linked);glGetProgramiv(program,GL_TRANSFORM_FEEDBACK_BUFFER_MODE,&mode);
    glGetProgramiv(program,GL_TRANSFORM_FEEDBACK_VARYINGS,&countVarying);glGetProgramiv(program,GL_TRANSFORM_FEEDBACK_VARYING_MAX_LENGTH,&maxName);
    gl_ok();require_check(34,linked==GL_TRUE&&glIsProgram(program)&&mode==GL_INTERLEAVED_ATTRIBS&&countVarying==1&&maxName==9);
    GLchar name[16]={0};GLsizei length=0,varyingSize=0;GLenum varyingType=0;
    glGetTransformFeedbackVarying(program,0,sizeof(name),&length,&varyingSize,&varyingType,name);
    gl_ok();require_check(35,length==8&&varyingSize==1&&varyingType==GL_INT_VEC4&&memcmp(name,"captured",9)==0);
    GLint biasLocation=glGetUniformLocation(program,"uBias");gl_ok();require_check(36,biasLocation>=0);glUseProgram(program);gl_ok();
    s.v[F_LINKED_PROGRAM]=1;s.v[F_REFLECTED_VARYINGS]=1;s.v[F_INTERLEAVED_INT_VEC4_VERIFIED]=1;s.v[F_UNIFORM_LOCATED]=1;mark(&s,10);
    require_check(37,get_int(GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS)>=4&&get_int(GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_ATTRIBS)>=1);
    GLuint vao=0;glGenVertexArrays(1,&vao);require_check(38,vao!=0);glBindVertexArray(vao);
    require_check(39,glIsVertexArray(vao)&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0&&get_int(GL_ARRAY_BUFFER_BINDING)==0);
    require_check(40,get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    gl_ok();s.v[F_VERTEX_ARRAY_CREATED]=1;s.v[F_DEFAULT_FRAMEBUFFER_VERIFIED]=1;s.v[F_FEEDBACK_LIMITS_ADMITTED]=1;mark(&s,11);
    GLuint tf=0;glGenTransformFeedbacks(1,&tf);require_check(41,tf!=0);glBindTransformFeedback(GL_TRANSFORM_FEEDBACK,tf);
    require_check(42,glIsTransformFeedback(tf)&&(GLuint)get_int(GL_TRANSFORM_FEEDBACK_BINDING)==tf);
    feedback_state(GL_FALSE);require_check(43,get_indexed(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0);
    s.v[F_FEEDBACK_OBJECT_CREATED]=1;s.v[F_FEEDBACK_INITIALLY_INACTIVE]=1;mark(&s,12);
    GLuint buffer=0;glGenBuffers(1,&buffer);require_check(44,buffer!=0);glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffer);
    unsigned char expected[BUFFER_BYTES];memset(expected,165,sizeof(expected));
    glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,BUFFER_BYTES,expected,GL_DYNAMIC_COPY);
    GLint actualSize=0;glGetBufferParameteriv(GL_TRANSFORM_FEEDBACK_BUFFER,GL_BUFFER_SIZE,&actualSize);gl_ok();
    require_check(45,glIsBuffer(buffer)&&actualSize==BUFFER_BYTES);glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,0);gl_ok();
    s.v[F_OUTPUT_BUFFER_CREATED]=1;s.v[F_OUTPUT_BYTES_INITIALIZED]=BUFFER_BYTES;mark(&s,13);
    require_check(46,glIsEnabled(GL_RASTERIZER_DISCARD)==GL_FALSE);glEnable(GL_RASTERIZER_DISCARD);gl_ok();
    require_check(47,glIsEnabled(GL_RASTERIZER_DISCARD)==GL_TRUE);gl_ok();s.v[F_RASTERIZER_DISCARD_ENABLED]=1;mark(&s,14);
    GLuint query=0;glGenQueries(1,&query);gl_ok();require_check(48,query!=0);
    s.v[F_QUERY_NAME_GENERATED]=1;mark(&s,15);
    const GLintptr offsets[2]={16,96};const GLint biases[2]={10,30};
    for(int epoch=0;epoch<2;epoch++){
        int e=16+epoch*6;
        feedback_state(GL_FALSE);
        glBindBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffer,offsets[epoch],CAPTURE_BYTES);gl_ok();
        require_check(49,(GLuint)get_indexed(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==buffer&&
             get_range(GL_TRANSFORM_FEEDBACK_BUFFER_START)==offsets[epoch]&&get_range(GL_TRANSFORM_FEEDBACK_BUFFER_SIZE)==CAPTURE_BYTES&&
             (GLuint)get_int(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==buffer);
        ++s.v[F_RANGE_BINDINGS_VERIFIED];glUniform1i(biasLocation,biases[epoch]);GLint actualBias=0;
        glGetUniformiv(program,biasLocation,&actualBias);gl_ok();require_check(50,actualBias==biases[epoch]&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program);
        ++s.v[F_UNIFORM_VALUES_VERIFIED];mark(&s,e);
        glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN,query);gl_ok();++s.v[F_BEGIN_QUERIES];
        require_check(51,glIsQuery(query));glBeginTransformFeedback(GL_POINTS);gl_ok();++s.v[F_BEGIN_FEEDBACK];
        feedback_state(GL_TRUE);require_check(52,glIsEnabled(GL_RASTERIZER_DISCARD)==GL_TRUE);gl_ok();++s.v[F_ACTIVE_FEEDBACK_CHECKS];mark(&s,e+1);
        glDrawArrays(GL_POINTS,0,VERTEX_COUNT);gl_ok();++s.v[F_POINT_DRAWS];s.v[F_VERTICES_REQUESTED]+=VERTEX_COUNT;mark(&s,e+2);
        glEndTransformFeedback();gl_ok();++s.v[F_END_FEEDBACK];
        glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);gl_ok();++s.v[F_END_QUERIES];
        feedback_state(GL_FALSE);++s.v[F_INACTIVE_FEEDBACK_CHECKS];
        GLuint written=0;glGetQueryObjectuiv(query,GL_QUERY_RESULT,&written);gl_ok();require_check(53,written==VERTEX_COUNT);
        ++s.v[F_PRIMITIVE_QUERIES_READ];s.v[epoch==0?F_FIRST_PRIMITIVES_WRITTEN:F_SECOND_PRIMITIVES_WRITTEN]=written;mark(&s,e+3);
        glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,0);glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,0);gl_ok();
        require_check(54,get_indexed(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0&&get_int(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0);
        ++s.v[F_INDEXED_BINDINGS_CLEARED];mark(&s,e+4);
        fill_capture(expected+offsets[epoch],biases[epoch]);
        s.v[epoch==0?F_FIRST_HASH:F_SECOND_HASH]=readback(&s,buffer,epoch,expected);mark(&s,e+5);
    }
    glDisable(GL_RASTERIZER_DISCARD);gl_ok();require_check(55,glIsEnabled(GL_RASTERIZER_DISCARD)==GL_FALSE);gl_ok();s.v[F_RASTERIZER_DISCARD_DISABLED]=1;
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK,0);glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,0);glBindVertexArray(0);glUseProgram(0);gl_ok();
    require_check(56,get_int(GL_TRANSFORM_FEEDBACK_BINDING)==0&&get_indexed(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0&&
         get_int(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)==0&&get_int(GL_COPY_READ_BUFFER_BINDING)==0&&
         get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0);
    s.v[F_BINDINGS_CLEARED]=1;mark(&s,28);
    glDeleteQueries(1,&query);glDeleteTransformFeedbacks(1,&tf);glDeleteBuffers(1,&buffer);glDeleteVertexArrays(1,&vao);
    glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);
    require_check(57,!glIsQuery(query)&&!glIsTransformFeedback(tf)&&!glIsBuffer(buffer)&&!glIsVertexArray(vao)&&
         !glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=7;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,29);
    require_check(58,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(59,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,30);
    require_check(60,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,31);
    require_check(61,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,32);
    require_check(62,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,33);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(63,s.v[F_CALLER_RETAINED]);mark(&s,34);
    s.v[F_EVENT_COUNT]=s.events;require_check(64,s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armfeedbackprobe_ArmFeedbackProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
