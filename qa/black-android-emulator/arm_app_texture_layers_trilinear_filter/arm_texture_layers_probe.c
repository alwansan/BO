/* Batch97: owned ES3 trilinear array sampling at explicit LOD 0, 0.5, 1. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_ARRAY_LIMITS_ADMITTED, F_ARRAY_TEXTURES_CREATED, F_ALLOCATED_LAYERS, F_ALLOCATED_LEVELS, F_ARRAY_IMMUTABLE_STORAGE_VERIFIED, F_ARRAY_SAMPLING_STATE_VERIFIED, F_LAYER_UPLOADS, F_UPLOADED_BYTES, F_FRAMEBUFFER_NAMES_GENERATED, F_TARGET_TEXTURES_CREATED, F_TARGET_ATTACHMENT_CHECKS, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_SAMPLER_UNIFORMS_LOCATED, F_VERTEX_ARRAY_CREATED, F_SAMPLER_BINDINGS_VERIFIED, F_SAMPLER_DRAWS, F_SAMPLER_TARGET_CLEARS, F_SAMPLER_READBACKS, F_READ_0_MATCHES, F_READ_0_HASH, F_READ_1_MATCHES, F_READ_1_HASH, F_READ_2_MATCHES, F_READ_2_HASH, F_READ_3_MATCHES, F_READ_3_HASH, F_READ_4_MATCHES, F_READ_4_HASH, F_READ_5_MATCHES, F_READ_5_HASH, F_READ_6_MATCHES, F_READ_6_HASH, F_RETURN_BYTES_IDENTICAL, F_MIP_ENDPOINT_DIFFERENT_BYTES, F_MIP_ENDPOINT_IDENTICAL_BYTES, F_MIDPOINT_AVERAGE_BYTES_MATCHED, F_TOTAL_BYTE_COMPARISONS, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=28, PIXEL_BYTES=256, LAYERS=2 };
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
static GLint tex_value(GLenum target,GLenum name){GLint v=-1;glGetTexParameteriv(target,name,&v);gl_ok();return v;}
static GLint attach_value(GLenum name){GLint v=-1;glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,name,&v);gl_ok();return v;}
static void texel(GLubyte *out,int layer,int level,int x,int y){
    out[0]=(GLubyte)(16+96*layer+40*level+8*x);out[1]=(GLubyte)(24+96*layer+40*level+8*y);
    out[2]=(GLubyte)(32+96*layer+40*level+8*x+8*y);out[3]=255;
}
static int quarter_coordinate(int x){
    const int q=2*x-1;
    return q<0?0:q>12?12:q;
}
static void palette(GLubyte *out,int epoch){
    const int layer=epoch%2,lodHalf=epoch/2;
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        GLubyte a[4],b[4];texel(a,layer,0,x,y);
        const int qx=quarter_coordinate(x),qy=quarter_coordinate(y);
        b[0]=(GLubyte)(56+96*layer+2*qx);b[1]=(GLubyte)(64+96*layer+2*qy);
        b[2]=(GLubyte)(72+96*layer+2*qx+2*qy);b[3]=255;
        for(int k=0;k<4;k++)out[(y*SIDE+x)*4+k]=(GLubyte)((a[k]*(2-lodHalf)+b[k]*lodHalf)/2);
    }
}
static void common_target(GLuint fbo,GLuint texture){
    require_check(5,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fbo&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fbo);
    require_check(6,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();
    require_check(7,get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0);
    require_check(8,attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==texture&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0);
}
static void sample_target(State *s,GLuint fbo,GLuint dest,GLuint source){
    require_check(9,source!=dest);common_target(fbo,dest);++s->v[F_TARGET_ATTACHMENT_CHECKS];
}
static uint32_t read_pixels(State *s,GLubyte *out,int epoch,int field){
    require_check(10,get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&
        get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
    GLubyte expected[PIXEL_BYTES];palette(expected,epoch);
    memset(out,165,PIXEL_BYTES);glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();
    uint32_t hash=UINT32_C(2166136261);
    for(int i=0;i<PIXEL_BYTES;i++){require_check(11,out[i]==expected[i]);hash=(hash^out[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];}
    return hash;
}
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(12,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);gl_ok();require_check(13,status==GL_TRUE&&glIsShader(sh));gl_ok();
    ++s->v[F_COMPILED_SHADERS];return sh;
}
static uint32_t draw_sample(State *s,GLuint fbo,GLuint dest,GLuint source,GLuint vao,GLuint program,GLint unitLocation,GLint layerLocation,GLint lodHalfLocation,int layer,int lodHalf,GLubyte *out,int epoch,int field){
    sample_target(s,fbo,dest,source);
    glUniform1i(layerLocation,layer);glUniform1i(lodHalfLocation,lodHalf);gl_ok();GLint selected=-1,unit=-1,selectedLodHalf=-1;
    glGetUniformiv(program,layerLocation,&selected);glGetUniformiv(program,unitLocation,&unit);glGetUniformiv(program,lodHalfLocation,&selectedLodHalf);gl_ok();
    require_check(14,selected==layer&&selectedLodHalf==lodHalf&&lodHalf>=0&&lodHalf<=2&&epoch==2*lodHalf+layer&&unit==0&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&
         (GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&
         (GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_SAMPLER_BINDING)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_LINEAR_MIPMAP_LINEAR&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_LINEAR&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==1);
    ++s->v[F_SAMPLER_BINDINGS_VERIFIED];
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();++s->v[F_SAMPLER_TARGET_CLEARS];
    glDrawArrays(GL_TRIANGLES,0,3);gl_ok();++s->v[F_SAMPLER_DRAWS];
    sample_target(s,fbo,dest,source);uint32_t h=read_pixels(s,out,epoch,field);++s->v[F_SAMPLER_READBACKS];return h;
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
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(29,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(30,get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_ARRAY_TEXTURE_LAYERS)>=LAYERS&&get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=1);
    s.v[F_ARRAY_LIMITS_ADMITTED]=1;mark(&s,9);
    GLuint textures[2]={0},fb[1]={0};glGenTextures(2,textures);glGenFramebuffers(1,fb);gl_ok();
    require_check(31,textures[0]!=0&&textures[1]!=0&&textures[0]!=textures[1]&&fb[0]!=0);
    s.v[F_FRAMEBUFFER_NAMES_GENERATED]=1;
    GLuint source=textures[0],dest=textures[1];glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY,2,GL_RGBA8,SIDE,SIDE,LAYERS);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,0);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,1);gl_ok();
    require_check(32,glIsTexture(source)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_LEVELS)==2);
    require_check(33,tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_LINEAR_MIPMAP_LINEAR&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_LINEAR&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==1);
    s.v[F_ARRAY_TEXTURES_CREATED]=1;s.v[F_ALLOCATED_LAYERS]=LAYERS;s.v[F_ALLOCATED_LEVELS]=2;s.v[F_ARRAY_IMMUTABLE_STORAGE_VERIFIED]=1;s.v[F_ARRAY_SAMPLING_STATE_VERIFIED]=1;mark(&s,10);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);gl_ok();
    require_check(34,get_int(GL_PIXEL_UNPACK_BUFFER_BINDING)==0&&get_int(GL_UNPACK_ALIGNMENT)==1&&get_int(GL_UNPACK_ROW_LENGTH)==0&&
        get_int(GL_UNPACK_IMAGE_HEIGHT)==0&&get_int(GL_UNPACK_SKIP_ROWS)==0&&get_int(GL_UNPACK_SKIP_PIXELS)==0&&get_int(GL_UNPACK_SKIP_IMAGES)==0);
    GLubyte upload[PIXEL_BYTES];
    for(int level=0;level<2;level++)for(int layer=0;layer<LAYERS;layer++){
        const int size=SIDE>>level;
        for(int y=0;y<size;y++)for(int x=0;x<size;x++)texel(upload+(y*size+x)*4,layer,level,x,y);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,level,0,0,layer,size,size,1,GL_RGBA,GL_UNSIGNED_BYTE,upload);
        gl_ok();++s.v[F_LAYER_UPLOADS];s.v[F_UPLOADED_BYTES]+=size*size*4;
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);gl_ok();mark(&s,11);
    GLubyte images[7][PIXEL_BYTES];
    glBindTexture(GL_TEXTURE_2D,dest);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();require_check(35,glIsTexture(dest));
    glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,dest,0);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    sample_target(&s,fb[0],dest,source);s.v[F_TARGET_TEXTURES_CREATED]=1;mark(&s,12);
    const GLchar *vs="#version 300 es\nvoid main(){vec2 p=gl_VertexID==0?vec2(-1.0,-1.0):gl_VertexID==1?vec2(3.0,-1.0):vec2(-1.0,3.0);gl_Position=vec4(p,0.0,1.0);}";
    const GLchar *fs="#version 300 es\nprecision highp float;precision highp int;uniform highp sampler2DArray uLayers;uniform int uLayer;uniform int uLodHalf;out vec4 color;void main(){vec2 uv=gl_FragCoord.xy/8.0;color=textureLod(uLayers,vec3(uv,float(uLayer)),0.5*float(uLodHalf));}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs),frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,13);
    GLuint program=glCreateProgram();require_check(36,program!=0);glAttachShader(program,vert);glAttachShader(program,frag);glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);gl_ok();require_check(37,linked==GL_TRUE&&glIsProgram(program));
    GLint unitLocation=glGetUniformLocation(program,"uLayers"),layerLocation=glGetUniformLocation(program,"uLayer"),lodHalfLocation=glGetUniformLocation(program,"uLodHalf");gl_ok();require_check(38,unitLocation>=0&&layerLocation>=0&&lodHalfLocation>=0&&unitLocation!=layerLocation&&unitLocation!=lodHalfLocation&&layerLocation!=lodHalfLocation);
    GLuint vao=0;glGenVertexArrays(1,&vao);require_check(39,vao!=0);glBindVertexArray(vao);glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);glUniform1i(unitLocation,0);gl_ok();require_check(40,glIsVertexArray(vao));
    s.v[F_LINKED_PROGRAM]=1;s.v[F_SAMPLER_UNIFORMS_LOCATED]=3;s.v[F_VERTEX_ARRAY_CREATED]=1;mark(&s,14);
    s.v[F_READ_0_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,0,0,images[0],0,F_READ_0_MATCHES);mark(&s,15);
    s.v[F_READ_1_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,1,1,images[1],3,F_READ_1_MATCHES);mark(&s,16);
    s.v[F_READ_2_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,0,2,images[2],4,F_READ_2_MATCHES);mark(&s,17);
    s.v[F_READ_3_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,1,0,images[3],1,F_READ_3_MATCHES);mark(&s,18);
    s.v[F_READ_4_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,0,1,images[4],2,F_READ_4_MATCHES);mark(&s,19);
    s.v[F_READ_5_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,1,2,images[5],5,F_READ_5_MATCHES);mark(&s,20);
    s.v[F_READ_6_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,unitLocation,layerLocation,lodHalfLocation,0,0,images[6],0,F_READ_6_MATCHES);mark(&s,21);
    for(int i=0;i<PIXEL_BYTES;i++){
        require_check(41,images[0][i]==images[6][i]);++s.v[F_RETURN_BYTES_IDENTICAL];
        const int sum0=images[0][i]+images[2][i],sum1=images[3][i]+images[5][i];
        require_check(42,sum0%2==0&&sum1%2==0&&2*images[4][i]==sum0&&2*images[1][i]==sum1);
        s.v[F_MIDPOINT_AVERAGE_BYTES_MATCHED]+=2;
        const int a=images[0][i]!=images[2][i],b=images[3][i]!=images[5][i];
        s.v[F_MIP_ENDPOINT_DIFFERENT_BYTES]+=a+b;s.v[F_MIP_ENDPOINT_IDENTICAL_BYTES]+=2-a-b;
    }
    require_check(43,s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==4&&s.v[F_UPLOADED_BYTES]==640&&s.v[F_MIP_ENDPOINT_DIFFERENT_BYTES]==376&&s.v[F_MIP_ENDPOINT_IDENTICAL_BYTES]==136&&s.v[F_MIDPOINT_AVERAGE_BYTES_MATCHED]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx);mark(&s,22);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindVertexArray(0);glUseProgram(0);gl_ok();
    require_check(44,get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&
        get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0);s.v[F_BINDINGS_CLEARED]=1;
    glDeleteFramebuffers(1,fb);glDeleteTextures(2,textures);glDeleteVertexArrays(1,&vao);glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);gl_ok();
    require_check(45,!glIsFramebuffer(fb[0])&&!glIsTexture(source)&&!glIsTexture(dest)&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=7;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,23);
    require_check(46,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(47,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,24);
    require_check(48,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,25);
    require_check(49,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,26);
    require_check(50,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,27);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(51,s.v[F_CALLER_RETAINED]);mark(&s,28);
    s.v[F_EVENT_COUNT]=s.events;require_check(52,s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armtexturelayerstrilinearfilter_ArmTextureLayersProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
