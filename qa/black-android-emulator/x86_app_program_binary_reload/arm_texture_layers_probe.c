/* Batch112: source-linked versus binary-reloaded program in one ES3.0 context. */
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
#if !defined(__x86_64__)
#error This comparison is intentionally x86_64 only.
#endif
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_MRT_LIMITS_ADMITTED, F_FRAMEBUFFER_CREATED, F_TARGET_TEXTURES_CREATED, F_TARGET_ROUTING_CHECKS, F_RASTER_STATE_VERIFIED, F_COMPILED_SHADERS, F_LINKED_PROGRAMS, F_VERTEX_ARRAY_CREATED, F_QUERY_ATTEMPTS, F_QUERY_NO_ERROR_COUNT, F_INITIAL_DRAWS, F_UPDATED_DRAWS, F_TARGET_CLEARS, F_READBACKS, F_READ_0_MATCHES, F_READ_0_HASH, F_READ_1_MATCHES, F_READ_1_HASH, F_READ_2_MATCHES, F_READ_2_HASH, F_READ_3_MATCHES, F_READ_3_HASH, F_TOTAL_BYTE_COMPARISONS, F_DISABLED_TARGET_BYTES, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_UNIFORM_WRITES, F_UNIFORM_READBACK_MATCHES, F_VERTEX_BUFFER_CREATED, F_VERTEX_ATTRIBUTE_VERIFIED, F_RELOADED_READ_0_MATCHES, F_RELOADED_READ_0_HASH, F_RELOADED_READ_1_MATCHES, F_RELOADED_READ_1_HASH, F_RELOADED_READ_2_MATCHES, F_RELOADED_READ_2_HASH, F_RELOADED_READ_3_MATCHES, F_RELOADED_READ_3_HASH, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=38, PIXEL_BYTES=256, QUERY_FIELDS=41, MAX_BINARY_BYTES=1048576, MAX_BINARY_FORMATS=64 };
_Static_assert(PIXEL_BYTES==SIDE*SIDE*4,"bounded RGBA8 pixels");
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS];int events;} State;
typedef struct {jmp_buf escape;JNIEnv *env;jobject self;jmethodID callback;int lastPhase,failedCheck;jlong queries[QUERY_FIELDS];} Diagnostic;
static _Thread_local Diagnostic diagnostic;
static jlong location_category(GLint v){return v==-1?1:v==0?2:v==1?3:v>=2?4:5;}
static GLint observe_query(State *s,GLuint program,const GLchar *name,int kind,int offset){
    GLint v=kind==0?glGetUniformLocation(program,name):kind==1?glGetAttribLocation(program,name):glGetFragDataLocation(program,name);
    diagnostic.queries[offset]=location_category(v);
    diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;
    ++s->v[F_QUERY_ATTEMPTS];s->v[F_QUERY_NO_ERROR_COUNT]+=(diagnostic.queries[offset+1]==1);
    return v;
}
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
    jlong values[2+QUERY_FIELDS]={diagnostic.lastPhase,diagnostic.failedCheck};
    memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));
    jlongArray result=(*env)->NewLongArray(env,2+QUERY_FIELDS);
    if(result!=NULL)(*env)->SetLongArrayRegion(env,result,0,2+QUERY_FIELDS,values);
    return result;
}
static void mark(State *s,int e){require_check(1,s->events<TRACE_SIZE&&e==s->events+1);s->v[F_FIELD_COUNT+s->events++]=e;checkpoint(e);}
static void egl_ok(void){require_check(2,eglGetError()==EGL_SUCCESS);}
static void gl_ok(void){require_check(3,glGetError()==GL_NO_ERROR);}
static int config_value(EGLDisplay d,EGLConfig c,EGLint attr){
    EGLint v=0;require_check(4,eglGetConfigAttrib(d,c,attr,&v)==EGL_TRUE);return v;
}
static GLint get_int(GLenum name){GLint v=-1;glGetIntegerv(name,&v);gl_ok();return v;}
static GLint tex_value(GLenum target,GLenum name){GLint v=-1;glGetTexParameteriv(target,name,&v);gl_ok();return v;}

static GLint attachment_value(GLenum attachment,GLenum name){GLint v=-1;glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,attachment,name,&v);gl_ok();return v;}
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(5,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);gl_ok();require_check(6,status==GL_TRUE&&glIsShader(sh));gl_ok();
    ++s->v[F_COMPILED_SHADERS];return sh;
}
static GLuint link_program(State *s,GLuint vert,GLuint frag){
    GLuint p=glCreateProgram();require_check(7,p!=0);glAttachShader(p,vert);glAttachShader(p,frag);gl_ok();
    glProgramParameteri(p,GL_PROGRAM_BINARY_RETRIEVABLE_HINT,GL_TRUE);
    diagnostic.queries[27]=glGetError()==GL_NO_ERROR?1:2;
    require_check(8,diagnostic.queries[27]==1);
    GLint hint=-1;glGetProgramiv(p,GL_PROGRAM_BINARY_RETRIEVABLE_HINT,&hint);
    diagnostic.queries[28]=hint==GL_TRUE?2:hint==GL_FALSE?1:3;
    diagnostic.queries[29]=glGetError()==GL_NO_ERROR?1:2;
    require_check(9,diagnostic.queries[28]==2&&diagnostic.queries[29]==1);
    glLinkProgram(p);
    GLint linked=0;glGetProgramiv(p,GL_LINK_STATUS,&linked);gl_ok();require_check(10,linked==GL_TRUE&&glIsProgram(p));++s->v[F_LINKED_PROGRAMS];return p;
}
static void verify_targets(State *s,GLuint fb,const GLuint targets[2],int count){
    require_check(11,count==1||count==2);
    require_check(12,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb&&glIsFramebuffer(fb));
    require_check(13,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gl_ok();
    require_check(14,get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_DRAW_BUFFER1)==(count==2?GL_COLOR_ATTACHMENT1:GL_NONE)&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0);
    require_check(15,targets[0]!=targets[1]);
    for(GLuint u=0;u<2;u++){
        GLenum a=GL_COLOR_ATTACHMENT0+u;
        require_check(16,glIsTexture(targets[u])&&attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==targets[u]&&attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0);
    }
    ++s->v[F_TARGET_ROUTING_CHECKS];
}
static GLint attrib_value(GLuint index,GLenum name){GLint v=-1;glGetVertexAttribiv(index,name,&v);gl_ok();return v;}
static void verify_vertex(State *s,GLuint vbo,GLuint vao,GLuint index){
    require_check(17,(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsBuffer(vbo)&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==(GLint)(2*sizeof(GLfloat))&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE&&
        (GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo);
    ++s->v[F_VERTEX_ATTRIBUTE_VERIFIED];
}
static void set_uniform(State *s,GLuint program,GLint location,const GLubyte color[4]){
    glUseProgram(program);gl_ok();
    require_check(18,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&location>=0);
    GLfloat rgba[4],got[4]={-1,-1,-1,-1};
    for(int i=0;i<4;i++)rgba[i]=(GLfloat)color[i]/255.0f;
    glUniform4fv(location,1,rgba);gl_ok();++s->v[F_UNIFORM_WRITES];
    glGetUniformfv(program,location,got);gl_ok();
    for(int i=0;i<4;i++){require_check(19,got[i]==rgba[i]);}
    ++s->v[F_UNIFORM_READBACK_MATCHES];
}
static void draw_case(State *s,GLuint fb,const GLuint targets[2],GLuint vao,GLuint program,GLuint vbo,GLuint index,int updated){
    const int outputs=1;
    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();verify_targets(s,fb,targets,2);
    const GLfloat clear0[4]={0,0,0,0},guard[4]={8.0f/255.0f,40.0f/255.0f,72.0f/255.0f,104.0f/255.0f};
    glClearBufferfv(GL_COLOR,0,clear0);gl_ok();++s->v[F_TARGET_CLEARS];
    glClearBufferfv(GL_COLOR,1,guard);gl_ok();++s->v[F_TARGET_CLEARS];
    glDrawBuffers(outputs,colors);glUseProgram(program);glBindVertexArray(vao);gl_ok();verify_targets(s,fb,targets,outputs);
    require_check(20,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsProgram(program)&&glIsVertexArray(vao));
    verify_vertex(s,vbo,vao,index);glDrawArrays(GL_TRIANGLES,0,3);gl_ok();++s->v[updated?F_UPDATED_DRAWS:F_INITIAL_DRAWS];
}
static uint32_t read_target(State *s,int attachment,const GLubyte color[4],int field){
    glReadBuffer(GL_COLOR_ATTACHMENT0+attachment);gl_ok();
    require_check(21,get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+attachment)&&get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
    GLubyte pixels[PIXEL_BYTES];memset(pixels,165,sizeof(pixels));glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gl_ok();
    uint32_t h=UINT32_C(2166136261);
    for(int i=0;i<PIXEL_BYTES;i++){require_check(22,pixels[i]==color[i%4]);h=(h^pixels[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];}
    glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();++s->v[F_READBACKS];return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=62;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(23,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(24,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(25,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(26,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(27,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(28,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(29,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(30,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(31,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(32,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(33,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(34,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(35,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(36,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(37,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(38,get_int(GL_MINOR_VERSION)==0);
    GLint formatCount=-1;glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS,&formatCount);
    diagnostic.queries[24]=formatCount==0?1:formatCount>0&&formatCount<=MAX_BINARY_FORMATS?2:formatCount>MAX_BINARY_FORMATS?3:4;
    diagnostic.queries[25]=glGetError()==GL_NO_ERROR?1:2;
    require_check(39,diagnostic.queries[24]==2&&diagnostic.queries[25]==1);
    GLint formats[MAX_BINARY_FORMATS]={0};glGetIntegerv(GL_PROGRAM_BINARY_FORMATS,formats);
    diagnostic.queries[26]=glGetError()==GL_NO_ERROR?1:2;
    require_check(40,diagnostic.queries[26]==1);
    require_check(41,get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2);
    s.v[F_MRT_LIMITS_ADMITTED]=1;mark(&s,9);
    GLuint targets[2]={0},fb=0;glGenTextures(2,targets);glGenFramebuffers(1,&fb);gl_ok();
    require_check(42,targets[0]!=0&&targets[1]!=0&&targets[0]!=targets[1]&&fb!=0);
    glBindFramebuffer(GL_FRAMEBUFFER,fb);
    for(GLuint u=0;u<2;u++){
        glBindTexture(GL_TEXTURE_2D,targets[u]);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();
        require_check(43,glIsTexture(targets[u])&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,targets[u],0);gl_ok();++s.v[F_TARGET_TEXTURES_CREATED];
    }
    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    verify_targets(&s,fb,targets,2);s.v[F_FRAMEBUFFER_CREATED]=1;mark(&s,10);
    glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);gl_ok();
    require_check(44,!glIsEnabled(GL_DITHER)&&!glIsEnabled(GL_BLEND)&&!glIsEnabled(GL_SCISSOR_TEST)&&!glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_STENCIL_TEST)&&!glIsEnabled(GL_CULL_FACE));gl_ok();
    GLuint vao=0;glGenVertexArrays(1,&vao);glBindVertexArray(vao);gl_ok();require_check(45,vao!=0&&glIsVertexArray(vao));s.v[F_VERTEX_ARRAY_CREATED]=1;s.v[F_RASTER_STATE_VERIFIED]=1;mark(&s,11);
    const GLchar *vs="#version 300 es\nlayout(location=1) in vec2 position;void main(){gl_Position=vec4(position,0.0,1.0);}";
    const GLchar *fs="#version 300 es\nprecision highp float;uniform vec4 tint;layout(location=0) out vec4 firstColor;void main(){firstColor=tint;}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs);mark(&s,12);
    GLuint frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,13);
    GLuint program=link_program(&s,vert,frag);mark(&s,14);
    require_check(46,eglGetCurrentContext()==ctx&&glIsProgram(program));gl_ok();
    GLint uniform=observe_query(&s,program,"tint",0,0);
    GLint missingUniform=observe_query(&s,program,"missingUniform",0,2);
    GLint position=observe_query(&s,program,"position",1,4);
    GLint missingAttribute=observe_query(&s,program,"missingAttribute",1,6);
    (void)observe_query(&s,program,"firstColor",2,8);
    (void)observe_query(&s,program,"missingColor",2,10);
    require_check(47,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6);
    require_check(48,uniform>=0&&missingUniform==-1);
    require_check(49,position==1&&missingAttribute==-1);
    require_check(50,diagnostic.queries[8]<=4&&diagnostic.queries[10]<=4);mark(&s,15);
    const GLfloat vertices[6]={-1.0f,-1.0f,3.0f,-1.0f,-1.0f,3.0f};
    GLuint vbo=0;glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);gl_ok();
    require_check(51,vbo!=0&&glIsBuffer(vbo));
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);gl_ok();
    GLint size=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);gl_ok();
    require_check(52,size==(GLint)sizeof(vertices)&&(GLuint)get_int(GL_ARRAY_BUFFER_BINDING)==vbo);
    glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL);
    glEnableVertexAttribArray((GLuint)position);glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();
    s.v[F_VERTEX_BUFFER_CREATED]=1;
    const GLubyte initial[4]={32,96,160,224},guard[4]={8,40,72,104},updated[4]={48,112,176,208};
    set_uniform(&s,program,uniform,initial);
    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,0);mark(&s,16);
    verify_targets(&s,fb,targets,1);
    s.v[F_READ_0_HASH]=read_target(&s,0,initial,F_READ_0_MATCHES);
    s.v[F_READ_1_HASH]=read_target(&s,1,guard,F_READ_1_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]=s.v[F_READ_1_MATCHES];
    verify_targets(&s,fb,targets,1);mark(&s,17);
    require_check(53,eglGetCurrentContext()==ctx&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program);mark(&s,18);
    set_uniform(&s,program,uniform,updated);mark(&s,19);
    require_check(54,s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==2);mark(&s,20);
    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,1);mark(&s,21);
    verify_targets(&s,fb,targets,1);
    s.v[F_READ_2_HASH]=read_target(&s,0,updated,F_READ_2_MATCHES);
    s.v[F_READ_3_HASH]=read_target(&s,1,guard,F_READ_3_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_3_MATCHES];
    verify_targets(&s,fb,targets,1);
    require_check(55,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_UPDATED_DRAWS]==1&&s.v[F_READBACKS]==4&&s.v[F_TARGET_CLEARS]==4&&s.v[F_TOTAL_BYTE_COMPARISONS]==1024&&s.v[F_DISABLED_TARGET_BYTES]==512&&s.v[F_TARGET_ROUTING_CHECKS]==9&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==2&&s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==2&&eglGetCurrentContext()==ctx);mark(&s,22);
    GLint capacity=-1;glGetProgramiv(program,GL_PROGRAM_BINARY_LENGTH,&capacity);
    diagnostic.queries[30]=capacity<=0?1:capacity<=MAX_BINARY_BYTES?2:3;
    diagnostic.queries[31]=glGetError()==GL_NO_ERROR?1:2;
    require_check(56,diagnostic.queries[30]==2&&diagnostic.queries[31]==1);
    GLuint reloadedProgram=glCreateProgram();gl_ok();require_check(57,reloadedProgram!=0&&reloadedProgram!=program&&glIsProgram(reloadedProgram));gl_ok();
    void *binary=calloc(1,(size_t)capacity);
    diagnostic.queries[32]=binary==NULL?1:2;
    require_check(58,binary!=NULL);
    GLsizei returned=-1;GLenum format=0;
    glGetProgramBinary(program,capacity,&returned,&format,binary);
    diagnostic.queries[35]=glGetError()==GL_NO_ERROR?1:2;
    diagnostic.queries[33]=returned<=0?1:returned<=capacity?2:3;
    int listed=0;for(int i=0;i<formatCount;i++)listed|=(format==(GLenum)formats[i]);
    diagnostic.queries[34]=listed?2:1;
    int retrieved=diagnostic.queries[33]==2&&diagnostic.queries[34]==2&&diagnostic.queries[35]==1;
    if(!retrieved){free(binary);binary=NULL;}
    require_check(59,retrieved&&binary!=NULL);
    glProgramBinary(reloadedProgram,format,binary,returned);
    diagnostic.queries[36]=glGetError()==GL_NO_ERROR?1:2;
    free(binary);binary=NULL;mark(&s,23);
    require_check(60,diagnostic.queries[36]==1);
    GLint loaded=-1;glGetProgramiv(reloadedProgram,GL_LINK_STATUS,&loaded);
    diagnostic.queries[37]=loaded==GL_TRUE?2:loaded==GL_FALSE?1:3;
    diagnostic.queries[38]=glGetError()==GL_NO_ERROR?1:2;
    require_check(61,diagnostic.queries[37]==2&&diagnostic.queries[38]==1);
    GLint attached=-1;glGetProgramiv(reloadedProgram,GL_ATTACHED_SHADERS,&attached);
    diagnostic.queries[39]=attached==0?2:attached>0?1:3;
    diagnostic.queries[40]=glGetError()==GL_NO_ERROR?1:2;
    require_check(62,diagnostic.queries[39]==2&&diagnostic.queries[40]==1);
    ++s.v[F_LINKED_PROGRAMS];mark(&s,24);
    require_check(63,eglGetCurrentContext()==ctx&&glIsProgram(reloadedProgram)&&glIsProgram(program)&&reloadedProgram!=program);gl_ok();
    GLint reloadedUniform=observe_query(&s,reloadedProgram,"tint",0,12);
    GLint reloadedMissingUniform=observe_query(&s,reloadedProgram,"missingUniform",0,14);
    GLint reloadedPosition=observe_query(&s,reloadedProgram,"position",1,16);
    GLint reloadedMissingAttribute=observe_query(&s,reloadedProgram,"missingAttribute",1,18);
    (void)observe_query(&s,reloadedProgram,"firstColor",2,20);
    (void)observe_query(&s,reloadedProgram,"missingColor",2,22);
    require_check(64,s.v[F_QUERY_ATTEMPTS]==12&&s.v[F_QUERY_NO_ERROR_COUNT]==12);
    require_check(65,reloadedUniform>=0&&reloadedMissingUniform==-1);
    require_check(66,reloadedPosition==1&&reloadedMissingAttribute==-1);
    require_check(67,diagnostic.queries[20]<=4&&diagnostic.queries[22]<=4);mark(&s,25);
    set_uniform(&s,reloadedProgram,reloadedUniform,initial);
    draw_case(&s,fb,targets,vao,reloadedProgram,vbo,(GLuint)reloadedPosition,0);mark(&s,26);
    verify_targets(&s,fb,targets,1);
    s.v[F_RELOADED_READ_0_HASH]=read_target(&s,0,initial,F_RELOADED_READ_0_MATCHES);
    s.v[F_RELOADED_READ_1_HASH]=read_target(&s,1,guard,F_RELOADED_READ_1_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_RELOADED_READ_1_MATCHES];
    verify_targets(&s,fb,targets,1);mark(&s,27);
    require_check(68,eglGetCurrentContext()==ctx&&(GLuint)get_int(GL_CURRENT_PROGRAM)==reloadedProgram);mark(&s,28);
    set_uniform(&s,reloadedProgram,reloadedUniform,updated);mark(&s,29);
    require_check(69,s.v[F_UNIFORM_WRITES]==4&&s.v[F_UNIFORM_READBACK_MATCHES]==4);mark(&s,30);
    draw_case(&s,fb,targets,vao,reloadedProgram,vbo,(GLuint)reloadedPosition,1);mark(&s,31);
    verify_targets(&s,fb,targets,1);
    s.v[F_RELOADED_READ_2_HASH]=read_target(&s,0,updated,F_RELOADED_READ_2_MATCHES);
    s.v[F_RELOADED_READ_3_HASH]=read_target(&s,1,guard,F_RELOADED_READ_3_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_RELOADED_READ_3_MATCHES];
    verify_targets(&s,fb,targets,1);
    require_check(70,s.v[F_QUERY_ATTEMPTS]==12&&s.v[F_QUERY_NO_ERROR_COUNT]==12&&s.v[F_INITIAL_DRAWS]==2&&s.v[F_UPDATED_DRAWS]==2&&s.v[F_READBACKS]==8&&s.v[F_TARGET_CLEARS]==8&&s.v[F_TOTAL_BYTE_COMPARISONS]==2048&&s.v[F_DISABLED_TARGET_BYTES]==1024&&s.v[F_TARGET_ROUTING_CHECKS]==17&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==4&&s.v[F_UNIFORM_WRITES]==4&&s.v[F_UNIFORM_READBACK_MATCHES]==4&&eglGetCurrentContext()==ctx);mark(&s,32);
    glDisableVertexAttribArray((GLuint)position);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindVertexArray(0);glUseProgram(0);glBindTexture(GL_TEXTURE_2D,0);glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();
    require_check(71,get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_ARRAY_BUFFER_BINDING)==0);s.v[F_BINDINGS_CLEARED]=1;
    glDeleteFramebuffers(1,&fb);glDeleteTextures(2,targets);glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteProgram(program);glDeleteProgram(reloadedProgram);glDeleteShader(vert);glDeleteShader(frag);gl_ok();
    require_check(72,!glIsFramebuffer(fb)&&!glIsTexture(targets[0])&&!glIsTexture(targets[1])&&!glIsVertexArray(vao)&&!glIsBuffer(vbo)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag)&&!glIsProgram(reloadedProgram));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=9;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,33);
    require_check(73,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(74,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,34);
    require_check(75,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,35);
    require_check(76,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,36);
    require_check(77,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,37);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(78,s.v[F_CALLER_RETAINED]);mark(&s,38);
    s.v[F_EVENT_COUNT]=s.events;require_check(79,s.events==TRACE_SIZE);
    memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_x86programbinaryreload_ArmTextureLayersProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;memset(diagnostic.queries,0,sizeof(diagnostic.queries));
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
