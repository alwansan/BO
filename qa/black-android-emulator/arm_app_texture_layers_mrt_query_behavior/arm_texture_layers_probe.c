/* Batch104: independent explicit-layout MRT behavior and bounded fragment-output query observations. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_ARRAY_LIMITS_ADMITTED, F_ARRAY_TEXTURES_CREATED, F_ALLOCATED_LAYERS, F_ALLOCATED_LEVELS, F_ARRAY_IMMUTABLE_STORAGE_VERIFIED, F_ARRAY_SAMPLING_STATE_VERIFIED, F_SAMPLER_OBJECTS_CREATED, F_SAMPLER_PARAMETER_CHECKS, F_LAYER_UPLOADS, F_UPLOADED_BYTES, F_PATCH_UPLOADS, F_PATCH_UPLOADED_BYTES, F_PATCH_UPDATE_CALLS, F_PATCH_RESTORE_CALLS, F_PATCH_BOUND_UNIT_CHECKS, F_FRAMEBUFFER_NAMES_GENERATED, F_TARGET_TEXTURES_CREATED, F_TARGET_ATTACHMENT_CHECKS, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_SAMPLER_UNIFORMS_LOCATED, F_VERTEX_ARRAY_CREATED, F_SAMPLER_BINDINGS_VERIFIED, F_SAMPLER_BINDING_CHANGES, F_UNIT0_BINDING_CHANGES, F_UNIT1_BINDING_CHANGES, F_DUAL_UNIT_DRAWS, F_UNIT_BINDING_CHECKS, F_SAMPLER_DRAWS, F_SAMPLER_TARGET_CLEARS, F_SAMPLER_READBACKS, F_READ_0_MATCHES, F_READ_0_HASH, F_READ_1_MATCHES, F_READ_1_HASH, F_READ_2_MATCHES, F_READ_2_HASH, F_READ_3_MATCHES, F_READ_3_HASH, F_READ_4_MATCHES, F_READ_4_HASH, F_READ_5_MATCHES, F_READ_5_HASH, F_READ_6_MATCHES, F_READ_6_HASH, F_RETURN_BYTES_IDENTICAL, F_UPDATED_REPEAT_BYTES_IDENTICAL, F_NEAREST_PATCH_CHANGED_BYTES, F_LINEAR_PATCH_CHANGED_BYTES, F_PATCH_OUTSIDE_BYTES_IDENTICAL, F_OTHER_LAYER_BYTES_IDENTICAL, F_TOTAL_BYTE_COMPARISONS, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_SAMPLER_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=28, PIXEL_BYTES=256, PAIR_BYTES=512, LAYERS=2, QUERY_FIELDS=4 };
_Static_assert(PIXEL_BYTES==SIDE*SIDE*4&&PAIR_BYTES==2*PIXEL_BYTES,"bounded paired RGBA layout");
typedef struct {jlong v[F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS];int events;} State;
typedef struct {jmp_buf escape;JNIEnv *env;jobject self;jmethodID callback;int lastPhase,failedCheck;jlong queries[QUERY_FIELDS];} Diagnostic;
static _Thread_local Diagnostic diagnostic;
/* Locations: 0 not attempted, 1 minus one, 2 zero, 3 one, 4 other. Errors: 0 not attempted, 1 no error, 2 error. */
static jlong location_category(GLint v){return v==-1?1:v==0?2:v==1?3:4;}
static void observe_output_query(GLuint program,const GLchar *name,int offset){
    GLint v=glGetFragDataLocation(program,name);
    diagnostic.queries[offset]=location_category(v);
    diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;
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
static GLint sampler_value(GLuint sampler,GLenum name){GLint v=-1;glGetSamplerParameteriv(sampler,name,&v);gl_ok();return v;}
static GLint attach_value(GLenum attachment,GLenum name){GLint v=-1;glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,attachment,name,&v);gl_ok();return v;}
static void texel(GLubyte *out,int layer,int x,int y){
    out[0]=(GLubyte)(16+112*layer+4*x);out[1]=(GLubyte)(32+112*layer+4*y);
    out[2]=(GLubyte)(48+128*layer+4*x+4*y);out[3]=(GLubyte)(64+48*layer+4*x+8*y);
}
static int in_patch(int x,int y){return x>=2&&x<5&&y>=2&&y<5;}
static int coverage(int x){return 3*(x>=2&&x<5)+(x+1>=2&&x+1<5);}
static void palette(GLubyte *out,int epoch){
    const int layer=epoch%2,phase=epoch/2;
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        GLubyte a[4],b[4];texel(a,layer,x,y);texel(b,1-layer,x,y);
        const int dx=x<SIDE-1?1:0,dy=y<SIDE-1?1:0;
        const int nearest=phase&&layer==0&&in_patch(x,y);
        const int weight=phase&&layer==1?coverage(x)*coverage(y):0;
        GLubyte *q=out+(y*SIDE+x)*4,*r=q+PIXEL_BYTES;
        q[0]=(GLubyte)(a[0]+16*nearest);q[1]=(GLubyte)(a[1]+32*nearest);
        q[2]=(GLubyte)(a[2]+48*nearest);q[3]=(GLubyte)(a[3]+64*nearest);
        r[0]=(GLubyte)(b[0]+dx+weight);r[1]=(GLubyte)(b[1]+dy+2*weight);
        r[2]=(GLubyte)(b[2]+dx+dy+3*weight);r[3]=(GLubyte)(b[3]+dx+2*dy+4*weight);
    }
}
static void common_target(GLuint fbo,const GLuint dest[2]){
    require_check(5,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fbo&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fbo);
    require_check(6,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();
    require_check(7,get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_DRAW_BUFFER1)==GL_COLOR_ATTACHMENT1&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0);
    for(GLuint u=0;u<2;u++){
        const GLenum attachment=GL_COLOR_ATTACHMENT0+u;
        require_check(8,attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest[u]&&attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0);
    }
}
static void sample_target(State *s,GLuint fbo,const GLuint dest[2],GLuint source){
    require_check(9,source!=dest[0]&&source!=dest[1]&&dest[0]!=dest[1]);common_target(fbo,dest);++s->v[F_TARGET_ATTACHMENT_CHECKS];
}
static uint32_t read_pixels(State *s,GLubyte *out,int epoch,int field){
    GLubyte expected[PAIR_BYTES];palette(expected,epoch);
    memset(out,165,PAIR_BYTES);
    for(GLuint u=0;u<2;u++){
        glReadBuffer(GL_COLOR_ATTACHMENT0+u);gl_ok();
        require_check(10,get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+u)&&get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&
            get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
        glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out+u*PIXEL_BYTES);gl_ok();++s->v[F_SAMPLER_READBACKS];
    }
    glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();
    uint32_t hash=UINT32_C(2166136261);
    for(int i=0;i<PAIR_BYTES;i++){require_check(11,out[i]==expected[i]);hash=(hash^out[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];}
    return hash;
}
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(12,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);gl_ok();require_check(13,status==GL_TRUE&&glIsShader(sh));gl_ok();
    ++s->v[F_COMPILED_SHADERS];return sh;
}
static void verify_sampler(State *s,GLuint sampler,GLint filter){
    require_check(14,glIsSampler(sampler)&&sampler_value(sampler,GL_TEXTURE_MIN_FILTER)==filter&&sampler_value(sampler,GL_TEXTURE_MAG_FILTER)==filter&&sampler_value(sampler,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&sampler_value(sampler,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE);
    ++s->v[F_SAMPLER_PARAMETER_CHECKS];
}
static void verify_units(State *s,GLuint source,const GLuint samplers[2]){
    for(GLuint u=0;u<2;u++){
        glActiveTexture(GL_TEXTURE0+u);gl_ok();
        require_check(15,get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0);
        ++s->v[F_UNIT_BINDING_CHECKS];
    }
    glActiveTexture(GL_TEXTURE0);gl_ok();
}
static void patch_layer(State *s,GLuint source,const GLuint samplers[2],int restore){
    require_check(16,(restore==0&&s->v[F_PATCH_UPLOADS]==0)||(restore==1&&s->v[F_PATCH_UPLOADS]==1));
    verify_units(s,source,samplers);s->v[F_PATCH_BOUND_UNIT_CHECKS]+=2;
    const GLuint unit=restore?0:1;
    glActiveTexture(GL_TEXTURE0+unit);gl_ok();
    require_check(17,get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+unit)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[unit]);
    require_check(18,get_int(GL_PIXEL_UNPACK_BUFFER_BINDING)==0&&get_int(GL_UNPACK_ALIGNMENT)==1&&get_int(GL_UNPACK_ROW_LENGTH)==0&&get_int(GL_UNPACK_IMAGE_HEIGHT)==0&&get_int(GL_UNPACK_SKIP_ROWS)==0&&get_int(GL_UNPACK_SKIP_PIXELS)==0&&get_int(GL_UNPACK_SKIP_IMAGES)==0);
    GLubyte patch[3*3*4];
    for(int y=0;y<3;y++)for(int x=0;x<3;x++){
        GLubyte *q=patch+(y*3+x)*4;
        texel(q,0,x+2,y+2);
        if(!restore){q[0]+=16;q[1]+=32;q[2]+=48;q[3]+=64;}
    }
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch);gl_ok();
    ++s->v[F_PATCH_UPLOADS];s->v[F_PATCH_UPLOADED_BYTES]+=sizeof(patch);s->v[F_UPLOADED_BYTES]+=sizeof(patch);
    if(restore)++s->v[F_PATCH_RESTORE_CALLS];else ++s->v[F_PATCH_UPDATE_CALLS];
    verify_units(s,source,samplers);s->v[F_PATCH_BOUND_UNIT_CHECKS]+=2;
}
static uint32_t draw_sample(State *s,GLuint fbo,const GLuint dest[2],GLuint source,GLuint vao,GLuint program,const GLuint samplers[2],GLint unit0Location,GLint unit1Location,GLint layerLocation,int layer,int phase,GLubyte *out,int epoch,int field){
    sample_target(s,fbo,dest,source);
    require_check(19,phase>=0&&phase<=1&&layer>=0&&layer<LAYERS&&epoch==2*phase+layer&&phase==(s->v[F_PATCH_UPLOADS]==1));
    verify_sampler(s,samplers[0],GL_NEAREST);verify_sampler(s,samplers[1],GL_LINEAR);
    verify_units(s,source,samplers);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(layerLocation,layer);gl_ok();GLint selected=-1,unit0=-1,unit1=-1;
    glGetUniformiv(program,layerLocation,&selected);glGetUniformiv(program,unit0Location,&unit0);glGetUniformiv(program,unit1Location,&unit1);gl_ok();
    require_check(20,selected==layer&&unit0==0&&unit1==1&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao);
    ++s->v[F_SAMPLER_BINDINGS_VERIFIED];++s->v[F_DUAL_UNIT_DRAWS];
    const GLfloat clear0[4]={0,0,0,1},clear1[4]={1,0,1,0};
    glClearBufferfv(GL_COLOR,0,clear0);gl_ok();++s->v[F_SAMPLER_TARGET_CLEARS];
    glClearBufferfv(GL_COLOR,1,clear1);gl_ok();++s->v[F_SAMPLER_TARGET_CLEARS];
    glDrawArrays(GL_TRIANGLES,0,3);gl_ok();++s->v[F_SAMPLER_DRAWS];
    sample_target(s,fbo,dest,source);uint32_t h=read_pixels(s,out,epoch,field);common_target(fbo,dest);return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(21,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(22,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(23,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(24,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(25,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(26,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(27,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(28,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(29,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(30,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(31,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(32,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(33,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(34,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(35,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(36,get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_ARRAY_TEXTURE_LAYERS)>=LAYERS&&get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=2&&get_int(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS)>=2&&get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2);
    s.v[F_ARRAY_LIMITS_ADMITTED]=1;mark(&s,9);
    GLuint textures[3]={0},fb[1]={0};glGenTextures(3,textures);glGenFramebuffers(1,fb);gl_ok();
    require_check(37,textures[0]!=0&&textures[1]!=0&&textures[2]!=0&&textures[0]!=textures[1]&&textures[0]!=textures[2]&&textures[1]!=textures[2]&&fb[0]!=0);
    s.v[F_FRAMEBUFFER_NAMES_GENERATED]=1;
    GLuint source=textures[0],dest[2]={textures[1],textures[2]};glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY,1,GL_RGBA8,SIDE,SIDE,LAYERS);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,0);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0);gl_ok();
    require_check(38,glIsTexture(source)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_LEVELS)==1);
    require_check(39,tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0);
    s.v[F_ARRAY_TEXTURES_CREATED]=1;s.v[F_ALLOCATED_LAYERS]=LAYERS;s.v[F_ALLOCATED_LEVELS]=1;s.v[F_ARRAY_IMMUTABLE_STORAGE_VERIFIED]=1;s.v[F_ARRAY_SAMPLING_STATE_VERIFIED]=1;mark(&s,10);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);gl_ok();
    require_check(40,get_int(GL_PIXEL_UNPACK_BUFFER_BINDING)==0&&get_int(GL_UNPACK_ALIGNMENT)==1&&get_int(GL_UNPACK_ROW_LENGTH)==0&&
        get_int(GL_UNPACK_IMAGE_HEIGHT)==0&&get_int(GL_UNPACK_SKIP_ROWS)==0&&get_int(GL_UNPACK_SKIP_PIXELS)==0&&get_int(GL_UNPACK_SKIP_IMAGES)==0);
    GLubyte upload[PIXEL_BYTES];
    for(int layer=0;layer<LAYERS;layer++){
        for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)texel(upload+(y*SIDE+x)*4,layer,x,y);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,layer,SIDE,SIDE,1,GL_RGBA,GL_UNSIGNED_BYTE,upload);
        gl_ok();++s.v[F_LAYER_UPLOADS];s.v[F_UPLOADED_BYTES]+=PIXEL_BYTES;
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);gl_ok();mark(&s,11);
    GLubyte images[7][PAIR_BYTES];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);
    for(GLuint u=0;u<2;u++){
        glBindTexture(GL_TEXTURE_2D,dest[u]);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();
        require_check(41,glIsTexture(dest[u])&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,dest[u],0);gl_ok();
        ++s.v[F_TARGET_TEXTURES_CREATED];
    }
    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    sample_target(&s,fb[0],dest,source);mark(&s,12);
    const GLchar *vs="#version 300 es\nvoid main(){vec2 p=gl_VertexID==0?vec2(-1.0,-1.0):gl_VertexID==1?vec2(3.0,-1.0):vec2(-1.0,3.0);gl_Position=vec4(p,0.0,1.0);}";
    const GLchar *fs="#version 300 es\nprecision highp float;precision highp int;uniform highp sampler2DArray uUnit0;uniform highp sampler2DArray uUnit1;uniform int uLayer;layout(location=0) out vec4 nearestColor;layout(location=1) out vec4 linearColor;void main(){vec2 uv=(gl_FragCoord.xy+vec2(0.25))/8.0;nearestColor=textureLod(uUnit0,vec3(uv,float(uLayer)),0.0);linearColor=textureLod(uUnit1,vec3(uv,float(1-uLayer)),0.0);}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs),frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,13);
    GLuint program=glCreateProgram();require_check(42,program!=0);glAttachShader(program,vert);glAttachShader(program,frag);glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);gl_ok();require_check(43,linked==GL_TRUE&&glIsProgram(program));
    GLint unit0Location=glGetUniformLocation(program,"uUnit0");
    require_check(44,glGetError()==GL_NO_ERROR);require_check(45,unit0Location>=0);
    GLint unit1Location=glGetUniformLocation(program,"uUnit1");
    require_check(46,glGetError()==GL_NO_ERROR);require_check(47,unit1Location>=0);
    GLint layerLocation=glGetUniformLocation(program,"uLayer");
    require_check(48,glGetError()==GL_NO_ERROR);require_check(49,layerLocation>=0);
    require_check(50,unit0Location!=unit1Location);
    require_check(51,unit0Location!=layerLocation);
    require_check(52,unit1Location!=layerLocation);
    /* Observe both names before evaluating either query. Pixel behavior is a separate acceptance, not Batch103. */
    observe_output_query(program,"nearestColor",0);
    observe_output_query(program,"linearColor",2);
    require_check(53,diagnostic.queries[1]==1);
    require_check(54,diagnostic.queries[0]>=1&&diagnostic.queries[0]<=4);
    require_check(55,diagnostic.queries[3]==1);
    require_check(56,diagnostic.queries[2]>=1&&diagnostic.queries[2]<=4);
    GLuint samplers[2]={0};glGenSamplers(2,samplers);gl_ok();
    require_check(57,samplers[0]!=0&&samplers[1]!=0&&samplers[0]!=samplers[1]&&glIsSampler(samplers[0])&&glIsSampler(samplers[1]));
    for(GLuint u=0;u<2;u++){
        const GLint filter=u==0?GL_NEAREST:GL_LINEAR;
        glSamplerParameteri(samplers[u],GL_TEXTURE_MIN_FILTER,filter);glSamplerParameteri(samplers[u],GL_TEXTURE_MAG_FILTER,filter);
        glSamplerParameteri(samplers[u],GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glSamplerParameteri(samplers[u],GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);gl_ok();
        verify_sampler(&s,samplers[u],filter);
    }
    s.v[F_SAMPLER_OBJECTS_CREATED]=2;
    GLuint vao=0;glGenVertexArrays(1,&vao);require_check(58,vao!=0);glBindVertexArray(vao);glUseProgram(program);
    for(GLuint u=0;u<2;u++){
        glActiveTexture(GL_TEXTURE0+u);gl_ok();require_check(59,get_int(GL_SAMPLER_BINDING)==0);
        glBindTexture(GL_TEXTURE_2D_ARRAY,source);glBindSampler(u,samplers[u]);gl_ok();
        ++s.v[F_SAMPLER_BINDING_CHANGES];++s.v[u==0?F_UNIT0_BINDING_CHANGES:F_UNIT1_BINDING_CHANGES];
    }
    glActiveTexture(GL_TEXTURE0);glUniform1i(unit0Location,0);glUniform1i(unit1Location,1);gl_ok();require_check(60,glIsVertexArray(vao));
    s.v[F_LINKED_PROGRAM]=1;s.v[F_SAMPLER_UNIFORMS_LOCATED]=3;s.v[F_VERTEX_ARRAY_CREATED]=1;mark(&s,14);
    s.v[F_READ_0_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,0,0,images[0],0,F_READ_0_MATCHES);mark(&s,15);
    s.v[F_READ_1_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,1,0,images[1],1,F_READ_1_MATCHES);mark(&s,16);
    patch_layer(&s,source,samplers,0);
    s.v[F_READ_2_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,0,1,images[2],2,F_READ_2_MATCHES);mark(&s,17);
    s.v[F_READ_3_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,1,1,images[3],3,F_READ_3_MATCHES);mark(&s,18);
    s.v[F_READ_4_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,0,1,images[4],2,F_READ_4_MATCHES);mark(&s,19);
    patch_layer(&s,source,samplers,1);
    s.v[F_READ_5_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,0,0,images[5],0,F_READ_5_MATCHES);mark(&s,20);
    s.v[F_READ_6_HASH]=draw_sample(&s,fb[0],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,1,0,images[6],1,F_READ_6_MATCHES);mark(&s,21);
    for(int i=0;i<PAIR_BYTES;i++){
        require_check(61,images[0][i]==images[5][i]&&images[1][i]==images[6][i]);s.v[F_RETURN_BYTES_IDENTICAL]+=2;
        require_check(62,images[2][i]==images[4][i]);++s.v[F_UPDATED_REPEAT_BYTES_IDENTICAL];
        const int x=((i%PIXEL_BYTES)/4)%SIDE,y=((i%PIXEL_BYTES)/4)/SIDE,attachment=i/PIXEL_BYTES;
        const int a=images[0][i]!=images[2][i],b=images[1][i]!=images[3][i];
        const int nearest=attachment==0&&in_patch(x,y),linear=attachment==1&&coverage(x)>0&&coverage(y)>0;
        require_check(63,a==nearest&&b==linear);
        s.v[F_NEAREST_PATCH_CHANGED_BYTES]+=a;s.v[F_LINEAR_PATCH_CHANGED_BYTES]+=b;
        if(attachment==1){require_check(64,!a);++s.v[F_OTHER_LAYER_BYTES_IDENTICAL];}
        else if(!nearest){require_check(65,!a);++s.v[F_PATCH_OUTSIDE_BYTES_IDENTICAL];}
        if(attachment==0){require_check(66,!b);++s.v[F_OTHER_LAYER_BYTES_IDENTICAL];}
        else if(!linear){require_check(67,!b);++s.v[F_PATCH_OUTSIDE_BYTES_IDENTICAL];}
    }
    require_check(68,s.v[F_TOTAL_BYTE_COMPARISONS]==3584&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==584&&s.v[F_PATCH_UPLOADS]==2&&s.v[F_PATCH_UPLOADED_BYTES]==72&&s.v[F_PATCH_UPDATE_CALLS]==1&&s.v[F_PATCH_RESTORE_CALLS]==1&&s.v[F_PATCH_BOUND_UNIT_CHECKS]==8&&s.v[F_SAMPLER_OBJECTS_CREATED]==2&&s.v[F_SAMPLER_PARAMETER_CHECKS]==16&&s.v[F_SAMPLER_BINDING_CHANGES]==2&&s.v[F_UNIT0_BINDING_CHANGES]==1&&s.v[F_UNIT1_BINDING_CHANGES]==1&&s.v[F_DUAL_UNIT_DRAWS]==7&&s.v[F_UNIT_BINDING_CHECKS]==22&&s.v[F_NEAREST_PATCH_CHANGED_BYTES]==36&&s.v[F_LINEAR_PATCH_CHANGED_BYTES]==64&&s.v[F_PATCH_OUTSIDE_BYTES_IDENTICAL]==412&&s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==512&&s.v[F_RETURN_BYTES_IDENTICAL]==1024&&s.v[F_UPDATED_REPEAT_BYTES_IDENTICAL]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==14&&s.v[F_SAMPLER_TARGET_CLEARS]==14&&s.v[F_TARGET_TEXTURES_CREATED]==2&&eglGetCurrentContext()==ctx);mark(&s,22);
    for(GLuint u=0;u<2;u++){
        glActiveTexture(GL_TEXTURE0+u);gl_ok();require_check(69,(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]);
        glBindSampler(u,0);glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
        require_check(70,get_int(GL_SAMPLER_BINDING)==0&&get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_TEXTURE_BINDING_2D)==0);
    }
    glActiveTexture(GL_TEXTURE0);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindVertexArray(0);glUseProgram(0);gl_ok();
    require_check(71,get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0);s.v[F_BINDINGS_CLEARED]=1;
    glDeleteSamplers(2,samplers);glDeleteFramebuffers(1,fb);glDeleteTextures(3,textures);glDeleteVertexArrays(1,&vao);glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);gl_ok();
    require_check(72,!glIsFramebuffer(fb[0])&&!glIsTexture(source)&&!glIsTexture(dest[0])&&!glIsTexture(dest[1])&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag)&&!glIsSampler(samplers[0])&&!glIsSampler(samplers[1]));gl_ok();
    s.v[F_SAMPLER_OBJECTS_DELETED]=2;s.v[F_GL_OBJECTS_DELETED]=10;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,23);
    require_check(73,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(74,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,24);
    require_check(75,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,25);
    require_check(76,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,26);
    require_check(77,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,27);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(78,s.v[F_CALLER_RETAINED]);mark(&s,28);
    s.v[F_EVENT_COUNT]=s.events;require_check(79,s.events==TRACE_SIZE);
    memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armtexturelayersmrtquerybehavior_ArmTextureLayersProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;memset(diagnostic.queries,0,sizeof(diagnostic.queries));
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
