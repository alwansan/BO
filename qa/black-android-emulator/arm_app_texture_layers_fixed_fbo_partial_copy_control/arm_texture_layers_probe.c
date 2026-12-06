/* Batch93: preattached independent layer FBOs; paired cumulative partial copies without reattachment. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_ARRAY_LIMITS_ADMITTED, F_ARRAY_TEXTURES_CREATED, F_ALLOCATED_LAYERS, F_ARRAY_IMMUTABLE_STORAGE_VERIFIED, F_ARRAY_SAMPLING_STATE_VERIFIED, F_LAYER_UPLOADS, F_UPLOADED_BYTES, F_FRAMEBUFFER_NAMES_GENERATED, F_LAYER_ATTACHMENTS, F_LAYER_TARGET_CHECKS, F_TARGET_TEXTURES_CREATED, F_TARGET_ATTACHMENT_CHECKS, F_COMPILED_SHADERS, F_LINKED_PROGRAM, F_SAMPLER_UNIFORMS_LOCATED, F_VERTEX_ARRAY_CREATED, F_SAMPLER_BINDINGS_VERIFIED, F_SAMPLER_DRAWS, F_SAMPLER_TARGET_CLEARS, F_LAYER_READBACKS, F_SAMPLER_READBACKS, F_READ_0_MATCHES, F_READ_0_HASH, F_READ_1_MATCHES, F_READ_1_HASH, F_READ_2_MATCHES, F_READ_2_HASH, F_READ_3_MATCHES, F_READ_3_HASH, F_READ_4_MATCHES, F_READ_4_HASH, F_READ_5_MATCHES, F_READ_5_HASH, F_READ_6_MATCHES, F_READ_6_HASH, F_READ_7_MATCHES, F_READ_7_HASH, F_READ_8_MATCHES, F_READ_8_HASH, F_READ_9_MATCHES, F_READ_9_HASH, F_READ_10_MATCHES, F_READ_10_HASH, F_READ_11_MATCHES, F_READ_11_HASH, F_READ_12_MATCHES, F_READ_12_HASH, F_READ_13_MATCHES, F_READ_13_HASH, F_READ_14_MATCHES, F_READ_14_HASH, F_READ_15_MATCHES, F_READ_15_HASH, F_READ_16_MATCHES, F_READ_16_HASH, F_READ_17_MATCHES, F_READ_17_HASH, F_READ_18_MATCHES, F_READ_18_HASH, F_READ_19_MATCHES, F_READ_19_HASH, F_READ_20_MATCHES, F_READ_20_HASH, F_READ_21_MATCHES, F_READ_21_HASH, F_READ_22_MATCHES, F_READ_22_HASH, F_READ_0_P0, F_READ_0_P1, F_READ_0_P2, F_READ_0_P3, F_READ_0_P4, F_READ_0_P5, F_READ_0_P6, F_READ_0_P7, F_READ_1_P0, F_READ_1_P1, F_READ_1_P2, F_READ_1_P3, F_READ_1_P4, F_READ_1_P5, F_READ_1_P6, F_READ_1_P7, F_READ_2_P0, F_READ_2_P1, F_READ_2_P2, F_READ_2_P3, F_READ_2_P4, F_READ_2_P5, F_READ_2_P6, F_READ_2_P7, F_READ_3_P0, F_READ_3_P1, F_READ_3_P2, F_READ_3_P3, F_READ_3_P4, F_READ_3_P5, F_READ_3_P6, F_READ_3_P7, F_READ_4_P0, F_READ_4_P1, F_READ_4_P2, F_READ_4_P3, F_READ_4_P4, F_READ_4_P5, F_READ_4_P6, F_READ_4_P7, F_READ_5_P0, F_READ_5_P1, F_READ_5_P2, F_READ_5_P3, F_READ_5_P4, F_READ_5_P5, F_READ_5_P6, F_READ_5_P7, F_READ_6_P0, F_READ_6_P1, F_READ_6_P2, F_READ_6_P3, F_READ_6_P4, F_READ_6_P5, F_READ_6_P6, F_READ_6_P7, F_READ_7_P0, F_READ_7_P1, F_READ_7_P2, F_READ_7_P3, F_READ_7_P4, F_READ_7_P5, F_READ_7_P6, F_READ_7_P7, F_READ_8_P0, F_READ_8_P1, F_READ_8_P2, F_READ_8_P3, F_READ_8_P4, F_READ_8_P5, F_READ_8_P6, F_READ_8_P7, F_READ_9_P0, F_READ_9_P1, F_READ_9_P2, F_READ_9_P3, F_READ_9_P4, F_READ_9_P5, F_READ_9_P6, F_READ_9_P7, F_READ_10_P0, F_READ_10_P1, F_READ_10_P2, F_READ_10_P3, F_READ_10_P4, F_READ_10_P5, F_READ_10_P6, F_READ_10_P7, F_READ_11_P0, F_READ_11_P1, F_READ_11_P2, F_READ_11_P3, F_READ_11_P4, F_READ_11_P5, F_READ_11_P6, F_READ_11_P7, F_READ_12_P0, F_READ_12_P1, F_READ_12_P2, F_READ_12_P3, F_READ_12_P4, F_READ_12_P5, F_READ_12_P6, F_READ_12_P7, F_READ_13_P0, F_READ_13_P1, F_READ_13_P2, F_READ_13_P3, F_READ_13_P4, F_READ_13_P5, F_READ_13_P6, F_READ_13_P7, F_READ_14_P0, F_READ_14_P1, F_READ_14_P2, F_READ_14_P3, F_READ_14_P4, F_READ_14_P5, F_READ_14_P6, F_READ_14_P7, F_READ_15_P0, F_READ_15_P1, F_READ_15_P2, F_READ_15_P3, F_READ_15_P4, F_READ_15_P5, F_READ_15_P6, F_READ_15_P7, F_READ_16_P0, F_READ_16_P1, F_READ_16_P2, F_READ_16_P3, F_READ_16_P4, F_READ_16_P5, F_READ_16_P6, F_READ_16_P7, F_READ_17_P0, F_READ_17_P1, F_READ_17_P2, F_READ_17_P3, F_READ_17_P4, F_READ_17_P5, F_READ_17_P6, F_READ_17_P7, F_READ_18_P0, F_READ_18_P1, F_READ_18_P2, F_READ_18_P3, F_READ_18_P4, F_READ_18_P5, F_READ_18_P6, F_READ_18_P7, F_READ_19_P0, F_READ_19_P1, F_READ_19_P2, F_READ_19_P3, F_READ_19_P4, F_READ_19_P5, F_READ_19_P6, F_READ_19_P7, F_READ_20_P0, F_READ_20_P1, F_READ_20_P2, F_READ_20_P3, F_READ_20_P4, F_READ_20_P5, F_READ_20_P6, F_READ_20_P7, F_READ_21_P0, F_READ_21_P1, F_READ_21_P2, F_READ_21_P3, F_READ_21_P4, F_READ_21_P5, F_READ_21_P6, F_READ_21_P7, F_READ_22_P0, F_READ_22_P1, F_READ_22_P2, F_READ_22_P3, F_READ_22_P4, F_READ_22_P5, F_READ_22_P6, F_READ_22_P7, F_SENTINEL_0, F_SENTINEL_1, F_SENTINEL_2, F_SENTINEL_3, F_SENTINEL_4, F_SENTINEL_5, F_SENTINEL_6, F_SENTINEL_7, F_SENTINEL_8, F_SENTINEL_9, F_SENTINEL_10, F_SENTINEL_11, F_SENTINEL_12, F_SENTINEL_13, F_SENTINEL_14, F_SENTINEL_15, F_SENTINEL_16, F_SENTINEL_17, F_SENTINEL_18, F_SENTINEL_19, F_SENTINEL_20, F_SENTINEL_21, F_SENTINEL_22, F_PAIR_0, F_PAIR_1, F_PAIR_2, F_PAIR_3, F_PAIR_4, F_PAIR_5, F_PAIR_6, F_PAIR_7, F_PAIR_8, F_PAIR_9, F_PAIR_10, F_PAIR_11, F_PAIR_12, F_PAIR_13, F_PAIR_14, F_PAIR_15, F_PAIR_16, F_PAIR_17, F_PAIR_18, F_PAIR_19, F_PAIR_20, F_PAIR_21, F_PAIR_22, F_PAIR_23, F_PAIR_24, F_PAIR_25, F_TOTAL_BYTE_COMPARISONS, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_COPY_TARGET_TEXTURES_CREATED, F_COPY_TARGET_CHECKS, F_COPY_BINDING_CHECKS, F_COPY_TARGET_CLEARS, F_COPIES, F_COPY_READBACKS, F_COPY_PRECLEAR_READBACKS, F_SOURCE_2D_READBACKS, F_COPY_2D_CALLS, F_COPY_ARRAY_CALLS, F_COPY_SOURCE_TARGET_CHECKS, F_FIXED_LAYER_FBO_READ_SEQUENCE_VERIFIED, F_SAME_CONTEXT_CYCLE_CHECKS, F_PRIOR_COPY_READBACKS, F_CYCLE_0_CHANGED_BYTES, F_CYCLE_1_CHANGED_BYTES, F_CYCLE_2_CHANGED_BYTES, F_DIRECT_READ_BEFORE_SHADER_CHECKS, F_ARRAY_COPY_BEFORE_SHADER_CHECKS, F_CYCLE_0_ARRAY_CHANGED_BYTES, F_CYCLE_1_ARRAY_CHANGED_BYTES, F_CYCLE_2_ARRAY_CHANGED_BYTES, F_COPY_BEFORE_READBACKS, F_PARTIAL_RECT_CHECKS, F_SEPARATE_DESTINATIONS_VERIFIED, F_REGION_0_ARRAY_SOURCE_MATCHES, F_REGION_0_ARRAY_EXPECTED_MATCHES, F_REGION_0_ARRAY_OTHER_LAYER_MATCHES, F_REGION_0_ARRAY_OUTSIDE_PRIOR_MATCHES, F_REGION_0_ARRAY_OUTSIDE_EXPECTED_MATCHES, F_REGION_0_ARRAY_CHANGED_BYTES, F_REGION_0_ARRAY_OUTSIDE_CHANGED_BYTES, F_REGION_0_SHADER_SOURCE_MATCHES, F_REGION_0_SHADER_EXPECTED_MATCHES, F_REGION_0_SHADER_OTHER_LAYER_MATCHES, F_REGION_0_SHADER_OUTSIDE_PRIOR_MATCHES, F_REGION_0_SHADER_OUTSIDE_EXPECTED_MATCHES, F_REGION_0_SHADER_CHANGED_BYTES, F_REGION_0_SHADER_OUTSIDE_CHANGED_BYTES, F_REGION_1_ARRAY_SOURCE_MATCHES, F_REGION_1_ARRAY_EXPECTED_MATCHES, F_REGION_1_ARRAY_OTHER_LAYER_MATCHES, F_REGION_1_ARRAY_OUTSIDE_PRIOR_MATCHES, F_REGION_1_ARRAY_OUTSIDE_EXPECTED_MATCHES, F_REGION_1_ARRAY_CHANGED_BYTES, F_REGION_1_ARRAY_OUTSIDE_CHANGED_BYTES, F_REGION_1_SHADER_SOURCE_MATCHES, F_REGION_1_SHADER_EXPECTED_MATCHES, F_REGION_1_SHADER_OTHER_LAYER_MATCHES, F_REGION_1_SHADER_OUTSIDE_PRIOR_MATCHES, F_REGION_1_SHADER_OUTSIDE_EXPECTED_MATCHES, F_REGION_1_SHADER_CHANGED_BYTES, F_REGION_1_SHADER_OUTSIDE_CHANGED_BYTES, F_REGION_2_ARRAY_SOURCE_MATCHES, F_REGION_2_ARRAY_EXPECTED_MATCHES, F_REGION_2_ARRAY_OTHER_LAYER_MATCHES, F_REGION_2_ARRAY_OUTSIDE_PRIOR_MATCHES, F_REGION_2_ARRAY_OUTSIDE_EXPECTED_MATCHES, F_REGION_2_ARRAY_CHANGED_BYTES, F_REGION_2_ARRAY_OUTSIDE_CHANGED_BYTES, F_REGION_2_SHADER_SOURCE_MATCHES, F_REGION_2_SHADER_EXPECTED_MATCHES, F_REGION_2_SHADER_OTHER_LAYER_MATCHES, F_REGION_2_SHADER_OUTSIDE_PRIOR_MATCHES, F_REGION_2_SHADER_OUTSIDE_EXPECTED_MATCHES, F_REGION_2_SHADER_CHANGED_BYTES, F_REGION_2_SHADER_OUTSIDE_CHANGED_BYTES, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=46, PIXEL_BYTES=256, LAYERS=2 };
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
typedef struct {int sx,sy,dx,dy,w,h,layer;} Rect;
static const Rect rects[3]={{2,1,1,1,3,2,0},{1,3,5,1,2,3,1},{4,4,2,5,3,2,0}};
static void base_pixels(GLubyte *out,int layer){
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        int i=(y*SIDE+x)*4;
        out[i]=(GLubyte)(16+112*layer+x);out[i+1]=(GLubyte)(32+112*layer+y);
        out[i+2]=(GLubyte)(48+128*layer+y*SIDE+x);out[i+3]=255;
    }
}
static void palette(GLubyte *out,int epoch){
    if(epoch<2){base_pixels(out,epoch);return;}
    for(int i=0;i<PIXEL_BYTES;i+=4){out[i]=255;out[i+1]=0;out[i+2]=255;out[i+3]=255;}
    GLubyte source[PIXEL_BYTES];
    int steps=epoch<=5?epoch-2:epoch-4;
    for(int k=0;k<steps;k++){
        Rect r=rects[k];base_pixels(source,epoch>=6&&k==1?0:r.layer);
        for(int y=0;y<r.h;y++)for(int x=0;x<r.w;x++)
            memcpy(out+((r.dy+y)*SIDE+r.dx+x)*4,source+((r.sy+y)*SIDE+r.sx+x)*4,4);
    }
}
static void common_target(GLuint fbo,GLuint texture){
    require_check(5,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fbo&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fbo);
    require_check(6,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glIsFramebuffer(fbo));gl_ok();
    require_check(7,get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0);
    require_check(8,attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attach_value(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==texture&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0);
}
static void layer_target(State *s,GLuint fbo,GLuint texture,int layer){
    common_target(fbo,texture);
    require_check(9,attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==layer&&get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0);
    ++s->v[F_LAYER_TARGET_CHECKS];
}
static void attach_layer(State *s,GLuint fbo,GLuint texture,int layer){
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,texture,0,layer);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);gl_ok();
    layer_target(s,fbo,texture,layer);++s->v[F_LAYER_ATTACHMENTS];
}
static void sample_target(State *s,GLuint fbo,GLuint dest,GLuint source){
    require_check(10,source!=dest);common_target(fbo,dest);++s->v[F_TARGET_ATTACHMENT_CHECKS];
}
static uint32_t read_pixels(State *s,GLubyte *out,int epoch,int field){
    require_check(11,get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&
        get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
    int readIndex=(int)(s->v[F_LAYER_READBACKS]+s->v[F_SAMPLER_READBACKS]+s->v[F_COPY_READBACKS]+s->v[F_COPY_PRECLEAR_READBACKS]+s->v[F_SOURCE_2D_READBACKS]+s->v[F_PRIOR_COPY_READBACKS]+s->v[F_COPY_BEFORE_READBACKS]);
    require_check(12,readIndex>=0&&readIndex<23&&epoch>=0&&epoch<8);
    GLubyte expected[8][PIXEL_BYTES];for(int p=0;p<8;p++)palette(expected[p],p);
    memset(out,165,PIXEL_BYTES);glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out);gl_ok();
    uint32_t hash=UINT32_C(2166136261);
    for(int i=0;i<PIXEL_BYTES;i++){
        hash=(hash^out[i])*UINT32_C(16777619);
        if(out[i]==expected[epoch][i])++s->v[field];
        ++s->v[F_TOTAL_BYTE_COMPARISONS];
        for(int p=0;p<8;p++)if(out[i]==expected[p][i])++s->v[F_READ_0_P0+8*readIndex+p];
        if(out[i]==165)++s->v[F_SENTINEL_0+readIndex];
    }
    return hash;
}
static uint32_t read_layer(State *s,GLuint fbo,GLuint source,int layer,GLubyte *out,int epoch,int field){
    layer_target(s,fbo,source,layer);uint32_t h=read_pixels(s,out,epoch,field);++s->v[F_LAYER_READBACKS];return h;
}
static GLuint shader(State *s,GLenum type,const GLchar *source){
    GLuint sh=glCreateShader(type);require_check(13,sh!=0);glShaderSource(sh,1,&source,NULL);glCompileShader(sh);
    GLint status=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&status);gl_ok();require_check(14,status==GL_TRUE&&glIsShader(sh));gl_ok();
    ++s->v[F_COMPILED_SHADERS];return sh;
}
static uint32_t draw_sample(State *s,GLuint fbo,GLuint dest,GLuint source,GLuint vao,GLuint program,GLint unitLocation,GLint layerLocation,int layer,GLubyte *out,int epoch,int field){
    sample_target(s,fbo,dest,source);
    glUniform1i(layerLocation,layer);gl_ok();GLint selected=-1,unit=-1;
    glGetUniformiv(program,layerLocation,&selected);glGetUniformiv(program,unitLocation,&unit);gl_ok();
    require_check(15,selected==layer&&unit==0&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&
         (GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&
         (GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_SAMPLER_BINDING)==0);
    ++s->v[F_SAMPLER_BINDINGS_VERIFIED];
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();++s->v[F_SAMPLER_TARGET_CLEARS];
    glDrawArrays(GL_TRIANGLES,0,3);gl_ok();++s->v[F_SAMPLER_DRAWS];
    sample_target(s,fbo,dest,source);uint32_t h=read_pixels(s,out,epoch,field);++s->v[F_SAMPLER_READBACKS];return h;
}
static GLint target_attach_value(GLenum target,GLenum name){
    GLint v=-1;glGetFramebufferAttachmentParameteriv(target,GL_COLOR_ATTACHMENT0,name,&v);gl_ok();return v;
}
static void copy_binding_target(State *s,GLuint sourceFbo,GLuint source,int layer,GLuint copyFbo,GLuint dest){
    require_check(16,(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==sourceFbo&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&sourceFbo!=copyFbo&&source!=dest&&glIsFramebuffer(sourceFbo)&&glIsFramebuffer(copyFbo));gl_ok();
    require_check(17,glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==source&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0&&(layer<0||target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==layer));gl_ok();
    require_check(18,get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&(GLuint)get_int(GL_TEXTURE_BINDING_2D)==dest&&glIsTexture(dest)&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL)==0);gl_ok();
    require_check(19,get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_SAMPLER_BINDING)==0&&glIsEnabled(GL_SCISSOR_TEST)==GL_FALSE&&glIsEnabled(GL_DITHER)==GL_FALSE&&glIsEnabled(GL_BLEND)==GL_FALSE);gl_ok();
    ++s->v[F_COPY_BINDING_CHECKS];
}
static void copy_target(State *s,GLuint fbo,GLuint dest){common_target(fbo,dest);++s->v[F_COPY_TARGET_CHECKS];}
static uint32_t preclear(State *s,GLuint fbo,GLuint dest,int epoch,GLubyte *out,int field){
    require_check(20,epoch==2&&s->v[F_COPY_TARGET_CLEARS]<2);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);gl_ok();copy_target(s,fbo,dest);
    glClearColor(1,0,1,1);glClear(GL_COLOR_BUFFER_BIT);gl_ok();++s->v[F_COPY_TARGET_CLEARS];
    copy_target(s,fbo,dest);uint32_t h=read_pixels(s,out,epoch,field);++s->v[F_COPY_PRECLEAR_READBACKS];return h;
}
static uint32_t copy_source(State *s,GLuint sourceFbo,GLuint source,int layer,GLuint copyFbo,GLuint dest,GLubyte *out,int epoch,int field){
    require_check(21,(layer==-1||layer==0||layer==1)&&epoch>=3&&epoch<=5&&s->v[F_COPIES]==2*(epoch-3)+(layer<0?1:0));
    Rect r=rects[epoch-3];
    require_check(22,(layer<0||layer==r.layer)&&r.sx>0&&r.sy>0&&r.dx>0&&r.dy>0&&r.w>0&&r.h>0&&r.sx+r.w<=SIDE&&r.sy+r.h<=SIDE&&r.dx+r.w<=SIDE&&r.dy+r.h<=SIDE&&r.w*r.h*4==24);
    for(int k=0;k<epoch-3;k++){Rect p=rects[k];require_check(23,r.dx+r.w<=p.dx||p.dx+p.w<=r.dx||r.dy+r.h<=p.dy||p.dy+p.h<=r.dy);}
    ++s->v[F_PARTIAL_RECT_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,sourceFbo);gl_ok();common_target(sourceFbo,source);++s->v[F_COPY_SOURCE_TARGET_CHECKS];
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,dest);gl_ok();
    copy_binding_target(s,sourceFbo,source,layer,copyFbo,dest);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,r.dx,r.dy,r.sx,r.sy,r.w,r.h);gl_ok();++s->v[F_COPIES];
    if(layer<0)++s->v[F_COPY_2D_CALLS];else ++s->v[F_COPY_ARRAY_CALLS];
    copy_binding_target(s,sourceFbo,source,layer,copyFbo,dest);
    glBindTexture(GL_TEXTURE_2D,0);glBindFramebuffer(GL_FRAMEBUFFER,copyFbo);gl_ok();copy_target(s,copyFbo,dest);
    uint32_t h=read_pixels(s,out,epoch,field);++s->v[F_COPY_READBACKS];return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=183;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(24,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(25,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(26,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(27,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(28,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(29,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(30,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(31,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(32,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(33,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(34,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(35,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(36,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(37,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(38,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(39,get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_ARRAY_TEXTURE_LAYERS)>=LAYERS&&get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=1);
    s.v[F_ARRAY_LIMITS_ADMITTED]=1;mark(&s,9);
    GLuint textures[4]={0},fb[5]={0};glGenTextures(4,textures);glGenFramebuffers(5,fb);gl_ok();
    require_check(40,textures[0]!=0&&textures[1]!=0&&textures[2]!=0&&textures[0]!=textures[1]&&textures[0]!=textures[2]&&textures[1]!=textures[2]&&textures[3]!=0&&textures[3]!=textures[0]&&textures[3]!=textures[1]&&textures[3]!=textures[2]&&fb[0]!=0&&fb[1]!=0&&fb[2]!=0&&fb[3]!=0&&fb[0]!=fb[1]&&fb[0]!=fb[2]&&fb[0]!=fb[3]&&fb[1]!=fb[2]&&fb[1]!=fb[3]&&fb[2]!=fb[3]&&fb[4]!=0&&fb[4]!=fb[0]&&fb[4]!=fb[1]&&fb[4]!=fb[2]&&fb[4]!=fb[3]);
    s.v[F_FRAMEBUFFER_NAMES_GENERATED]=5;
    GLuint source=textures[0],dest=textures[1],copyDest=textures[2],arrayCopyDest=textures[3];glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY,1,GL_RGBA8,SIDE,SIDE,LAYERS);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,0);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0);gl_ok();
    require_check(41,glIsTexture(source)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE);
    require_check(42,tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&
        tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0);
    s.v[F_ARRAY_TEXTURES_CREATED]=1;s.v[F_ALLOCATED_LAYERS]=LAYERS;s.v[F_ARRAY_IMMUTABLE_STORAGE_VERIFIED]=1;s.v[F_ARRAY_SAMPLING_STATE_VERIFIED]=1;mark(&s,10);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);gl_ok();
    require_check(43,get_int(GL_PIXEL_UNPACK_BUFFER_BINDING)==0&&get_int(GL_UNPACK_ALIGNMENT)==1&&get_int(GL_UNPACK_ROW_LENGTH)==0&&
        get_int(GL_UNPACK_IMAGE_HEIGHT)==0&&get_int(GL_UNPACK_SKIP_ROWS)==0&&get_int(GL_UNPACK_SKIP_PIXELS)==0&&get_int(GL_UNPACK_SKIP_IMAGES)==0);
    GLubyte upload[PIXEL_BYTES];
    for(int layer=0;layer<LAYERS;layer++){palette(upload,layer);glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,layer,SIDE,SIDE,1,GL_RGBA,GL_UNSIGNED_BYTE,upload);
        gl_ok();++s.v[F_LAYER_UPLOADS];s.v[F_UPLOADED_BYTES]+=PIXEL_BYTES;}
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);gl_ok();mark(&s,11);
    GLubyte images[23][PIXEL_BYTES];
    glBindTexture(GL_TEXTURE_2D,dest);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();require_check(44,glIsTexture(dest));
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,dest,0);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);glReadBuffer(color);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    sample_target(&s,fb[2],dest,source);s.v[F_TARGET_TEXTURES_CREATED]=1;mark(&s,12);
    const GLchar *vs="#version 300 es\nvoid main(){vec2 p=gl_VertexID==0?vec2(-1.0,-1.0):gl_VertexID==1?vec2(3.0,-1.0):vec2(-1.0,3.0);gl_Position=vec4(p,0.0,1.0);}";
    const GLchar *fs="#version 300 es\nprecision highp float;precision highp int;uniform highp sampler2DArray uLayers;uniform int uLayer;out vec4 color;void main(){color=texelFetch(uLayers,ivec3(ivec2(gl_FragCoord.xy),uLayer),0);}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs),frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,13);
    GLuint program=glCreateProgram();require_check(45,program!=0);glAttachShader(program,vert);glAttachShader(program,frag);glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);gl_ok();require_check(46,linked==GL_TRUE&&glIsProgram(program));
    GLint unitLocation=glGetUniformLocation(program,"uLayers"),layerLocation=glGetUniformLocation(program,"uLayer");gl_ok();require_check(47,unitLocation>=0&&layerLocation>=0&&unitLocation!=layerLocation);
    GLuint vao=0;glGenVertexArrays(1,&vao);require_check(48,vao!=0);glBindVertexArray(vao);glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);glUniform1i(unitLocation,0);gl_ok();require_check(49,glIsVertexArray(vao));
    s.v[F_LINKED_PROGRAM]=1;s.v[F_SAMPLER_UNIFORMS_LOCATED]=2;s.v[F_VERTEX_ARRAY_CREATED]=1;
    require_check(50,s.v[F_LAYER_ATTACHMENTS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&!glIsFramebuffer(fb[4]));gl_ok();mark(&s,14);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,copyDest);
    glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();
    glBindTexture(GL_TEXTURE_2D,arrayCopyDest);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();s.v[F_COPY_TARGET_TEXTURES_CREATED]=2;mark(&s,15);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[3]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,copyDest,0);
    glDrawBuffers(1,&color);glReadBuffer(color);glBindTexture(GL_TEXTURE_2D,0);gl_ok();copy_target(&s,fb[3],copyDest);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[1]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,arrayCopyDest,0);
    glDrawBuffers(1,&color);glReadBuffer(color);gl_ok();copy_target(&s,fb[1],arrayCopyDest);
    require_check(51,copyDest!=arrayCopyDest&&fb[1]!=fb[3]&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[3]));gl_ok();s.v[F_SEPARATE_DESTINATIONS_VERIFIED]=1;
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    attach_layer(&s,fb[0],source,0);attach_layer(&s,fb[4],source,1);
    require_check(52,s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==2&&fb[0]!=fb[4]&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[4])&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[4]&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==1);gl_ok();mark(&s,16);
    require_check(53,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface&&s.v[F_COPIES]==0&&s.v[F_PARTIAL_RECT_CHECKS]==0&&s.v[F_COPY_TARGET_CLEARS]==0&&s.v[F_COPY_BEFORE_READBACKS]==0&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1&&s.v[F_COPY_ARRAY_CALLS]==0&&s.v[F_COPY_2D_CALLS]==0&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==0&&s.v[F_SAMPLER_DRAWS]==0&&s.v[F_PRIOR_COPY_READBACKS]==0&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==2&&s.v[F_LAYER_READBACKS]==0&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==0&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[4]));egl_ok();gl_ok();++s.v[F_SAME_CONTEXT_CYCLE_CHECKS];
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);gl_ok();
    s.v[F_READ_0_HASH]=read_layer(&s,fb[0],source,0,images[0],0,F_READ_0_MATCHES);mark(&s,17);
    require_check(54,eglGetCurrentContext()==ctx&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_READBACKS]==1&&s.v[F_LAYER_TARGET_CHECKS]==3&&s.v[F_SAMPLER_DRAWS]==0&&s.v[F_COPY_2D_CALLS]==0&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==0&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[0]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[0]);egl_ok();gl_ok();++s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS];
    s.v[F_READ_1_HASH]=preclear(&s,fb[1],arrayCopyDest,2,images[1],F_READ_1_MATCHES);mark(&s,18);
    s.v[F_READ_2_HASH]=copy_source(&s,fb[0],source,0,fb[1],arrayCopyDest,images[2],3,F_READ_2_MATCHES);mark(&s,19);
    require_check(55,eglGetCurrentContext()==ctx&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==1&&s.v[F_COPY_ARRAY_CALLS]==1&&s.v[F_COPY_2D_CALLS]==0&&s.v[F_COPIES]==1&&s.v[F_COPY_PRECLEAR_READBACKS]==1&&s.v[F_COPY_BEFORE_READBACKS]==0&&s.v[F_PARTIAL_RECT_CHECKS]==1&&s.v[F_COPY_READBACKS]==1&&s.v[F_SAMPLER_DRAWS]==0&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[1]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[1]);egl_ok();gl_ok();++s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);gl_ok();
    s.v[F_READ_3_HASH]=draw_sample(&s,fb[2],dest,source,vao,program,unitLocation,layerLocation,0,images[3],0,F_READ_3_MATCHES);mark(&s,20);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);gl_ok();
    s.v[F_READ_4_HASH]=preclear(&s,fb[3],copyDest,2,images[4],F_READ_4_MATCHES);mark(&s,21);
    s.v[F_READ_5_HASH]=copy_source(&s,fb[2],dest,-1,fb[3],copyDest,images[5],3,F_READ_5_MATCHES);mark(&s,22);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);gl_ok();sample_target(&s,fb[2],dest,source);
    s.v[F_READ_6_HASH]=read_pixels(&s,images[6],0,F_READ_6_MATCHES);++s.v[F_SOURCE_2D_READBACKS];mark(&s,23);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[3]);gl_ok();copy_target(&s,fb[3],copyDest);
    s.v[F_READ_7_HASH]=read_pixels(&s,images[7],3,F_READ_7_MATCHES);++s.v[F_PRIOR_COPY_READBACKS];mark(&s,24);
    require_check(56,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface&&s.v[F_COPIES]==2&&s.v[F_PARTIAL_RECT_CHECKS]==2&&s.v[F_COPY_TARGET_CLEARS]==2&&s.v[F_COPY_BEFORE_READBACKS]==0&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1&&s.v[F_COPY_ARRAY_CALLS]==1&&s.v[F_COPY_2D_CALLS]==1&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==1&&s.v[F_SAMPLER_DRAWS]==1&&s.v[F_PRIOR_COPY_READBACKS]==1&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==3&&s.v[F_LAYER_READBACKS]==1&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==1&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[4]));egl_ok();gl_ok();++s.v[F_SAME_CONTEXT_CYCLE_CHECKS];
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    glBindFramebuffer(GL_FRAMEBUFFER,fb[4]);gl_ok();
    s.v[F_READ_8_HASH]=read_layer(&s,fb[4],source,1,images[8],1,F_READ_8_MATCHES);mark(&s,25);
    require_check(57,eglGetCurrentContext()==ctx&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_READBACKS]==2&&s.v[F_LAYER_TARGET_CHECKS]==4&&s.v[F_SAMPLER_DRAWS]==1&&s.v[F_COPY_2D_CALLS]==1&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==1&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[4]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[4]);egl_ok();gl_ok();++s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[1]);gl_ok();copy_target(&s,fb[1],arrayCopyDest);
    s.v[F_READ_9_HASH]=read_pixels(&s,images[9],3,F_READ_9_MATCHES);++s.v[F_COPY_BEFORE_READBACKS];mark(&s,26);
    s.v[F_READ_10_HASH]=copy_source(&s,fb[4],source,1,fb[1],arrayCopyDest,images[10],4,F_READ_10_MATCHES);mark(&s,27);
    require_check(58,eglGetCurrentContext()==ctx&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==2&&s.v[F_COPY_ARRAY_CALLS]==2&&s.v[F_COPY_2D_CALLS]==1&&s.v[F_COPIES]==3&&s.v[F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_COPY_BEFORE_READBACKS]==1&&s.v[F_PARTIAL_RECT_CHECKS]==3&&s.v[F_COPY_READBACKS]==3&&s.v[F_SAMPLER_DRAWS]==1&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[1]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[1]);egl_ok();gl_ok();++s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);gl_ok();
    s.v[F_READ_11_HASH]=draw_sample(&s,fb[2],dest,source,vao,program,unitLocation,layerLocation,1,images[11],1,F_READ_11_MATCHES);mark(&s,28);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);gl_ok();
    glBindFramebuffer(GL_FRAMEBUFFER,fb[3]);gl_ok();copy_target(&s,fb[3],copyDest);
    s.v[F_READ_12_HASH]=read_pixels(&s,images[12],3,F_READ_12_MATCHES);++s.v[F_COPY_BEFORE_READBACKS];mark(&s,29);
    s.v[F_READ_13_HASH]=copy_source(&s,fb[2],dest,-1,fb[3],copyDest,images[13],4,F_READ_13_MATCHES);mark(&s,30);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);gl_ok();sample_target(&s,fb[2],dest,source);
    s.v[F_READ_14_HASH]=read_pixels(&s,images[14],1,F_READ_14_MATCHES);++s.v[F_SOURCE_2D_READBACKS];mark(&s,31);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[3]);gl_ok();copy_target(&s,fb[3],copyDest);
    s.v[F_READ_15_HASH]=read_pixels(&s,images[15],4,F_READ_15_MATCHES);++s.v[F_PRIOR_COPY_READBACKS];mark(&s,32);
    require_check(59,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface&&s.v[F_COPIES]==4&&s.v[F_PARTIAL_RECT_CHECKS]==4&&s.v[F_COPY_TARGET_CLEARS]==2&&s.v[F_COPY_BEFORE_READBACKS]==2&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1&&s.v[F_COPY_ARRAY_CALLS]==2&&s.v[F_COPY_2D_CALLS]==2&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==2&&s.v[F_SAMPLER_DRAWS]==2&&s.v[F_PRIOR_COPY_READBACKS]==2&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==4&&s.v[F_LAYER_READBACKS]==2&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==2&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[4]));egl_ok();gl_ok();++s.v[F_SAME_CONTEXT_CYCLE_CHECKS];
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);gl_ok();
    s.v[F_READ_16_HASH]=read_layer(&s,fb[0],source,0,images[16],0,F_READ_16_MATCHES);mark(&s,33);
    require_check(60,eglGetCurrentContext()==ctx&&s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_READBACKS]==3&&s.v[F_LAYER_TARGET_CHECKS]==5&&s.v[F_SAMPLER_DRAWS]==2&&s.v[F_COPY_2D_CALLS]==2&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==0&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[0]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[0]);egl_ok();gl_ok();++s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[1]);gl_ok();copy_target(&s,fb[1],arrayCopyDest);
    s.v[F_READ_17_HASH]=read_pixels(&s,images[17],4,F_READ_17_MATCHES);++s.v[F_COPY_BEFORE_READBACKS];mark(&s,34);
    s.v[F_READ_18_HASH]=copy_source(&s,fb[0],source,0,fb[1],arrayCopyDest,images[18],5,F_READ_18_MATCHES);mark(&s,35);
    require_check(61,eglGetCurrentContext()==ctx&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==3&&s.v[F_COPY_ARRAY_CALLS]==3&&s.v[F_COPY_2D_CALLS]==2&&s.v[F_COPIES]==5&&s.v[F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_COPY_BEFORE_READBACKS]==3&&s.v[F_PARTIAL_RECT_CHECKS]==5&&s.v[F_COPY_READBACKS]==5&&s.v[F_SAMPLER_DRAWS]==2&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[1]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[1]);egl_ok();gl_ok();++s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS];
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,source);gl_ok();
    s.v[F_READ_19_HASH]=draw_sample(&s,fb[2],dest,source,vao,program,unitLocation,layerLocation,0,images[19],0,F_READ_19_MATCHES);mark(&s,36);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);gl_ok();
    glBindFramebuffer(GL_FRAMEBUFFER,fb[3]);gl_ok();copy_target(&s,fb[3],copyDest);
    s.v[F_READ_20_HASH]=read_pixels(&s,images[20],4,F_READ_20_MATCHES);++s.v[F_COPY_BEFORE_READBACKS];mark(&s,37);
    s.v[F_READ_21_HASH]=copy_source(&s,fb[2],dest,-1,fb[3],copyDest,images[21],5,F_READ_21_MATCHES);mark(&s,38);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[2]);gl_ok();sample_target(&s,fb[2],dest,source);
    s.v[F_READ_22_HASH]=read_pixels(&s,images[22],0,F_READ_22_MATCHES);++s.v[F_SOURCE_2D_READBACKS];mark(&s,39);
    const int pairs[26][2]={{3,5},{4,5},{3,6},{11,13},{12,13},{11,14},{19,21},{20,21},{19,22},{5,7},{13,15},{5,13},{13,21},{5,21},{0,3},{8,11},{16,19},{0,2},{1,2},{2,3},{8,10},{9,10},{10,11},{16,18},{17,18},{18,19}};
    for(int i=0;i<PIXEL_BYTES;i++)for(int p=0;p<26;p++)if(images[pairs[p][0]][i]==images[pairs[p][1]][i])++s.v[F_PAIR_0+p];
    const int starts[3]={0,8,16};
    for(int k=0;k<3;k++){
        Rect r=rects[k];GLubyte expected[PIXEL_BYTES],other[PIXEL_BYTES];palette(expected,3+k);base_pixels(other,1-r.layer);
        for(int route=0;route<2;route++){
            int first=starts[k]+3*route,offset=F_REGION_0_ARRAY_SOURCE_MATCHES+14*k+7*route;
            for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)for(int ch=0;ch<4;ch++){
                int idx=(y*SIDE+x)*4+ch;GLubyte b=images[first+1][idx],a=images[first+2][idx];
                if(x>=r.dx&&x<r.dx+r.w&&y>=r.dy&&y<r.dy+r.h){
                    int si=((r.sy+y-r.dy)*SIDE+r.sx+x-r.dx)*4+ch;
                    s.v[offset]+=(a==images[first][si]);s.v[offset+1]+=(a==expected[idx]);s.v[offset+2]+=(a==other[si]);s.v[offset+5]+=(a!=b);
                }else{
                    s.v[offset+3]+=(a==b);s.v[offset+4]+=(a==expected[idx]);s.v[offset+6]+=(a!=b);
                }
            }
            int pairIndex=route?3*k+1:18+3*k;
            require_check(62,s.v[offset]<=24&&s.v[offset+1]<=24&&s.v[offset+2]<=24&&s.v[offset+3]+s.v[offset+6]==232&&s.v[offset+4]<=232&&s.v[offset+5]<=24&&s.v[offset+5]+s.v[offset+6]==256-s.v[F_PAIR_0+pairIndex]);
        }
    }
    require_check(63,s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==5&&s.v[F_LAYER_READBACKS]==3&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==3&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==3&&s.v[F_COPY_ARRAY_CALLS]==3&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[4]));gl_ok();s.v[F_FIXED_LAYER_FBO_READ_SEQUENCE_VERIFIED]=1;
    glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);gl_ok();common_target(fb[0],source);
    require_check(64,attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==0&&s.v[F_LAYER_ATTACHMENTS]==2);
    glBindFramebuffer(GL_FRAMEBUFFER,fb[4]);gl_ok();common_target(fb[4],source);
    require_check(65,attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==1&&s.v[F_LAYER_ATTACHMENTS]==2);
    require_check(66,s.v[F_SAME_CONTEXT_CYCLE_CHECKS]==3&&s.v[F_COPY_TARGET_TEXTURES_CREATED]==2&&s.v[F_COPY_TARGET_CHECKS]==18&&s.v[F_COPY_BINDING_CHECKS]==12&&s.v[F_COPY_TARGET_CLEARS]==2&&s.v[F_COPIES]==6&&s.v[F_COPY_READBACKS]==6&&s.v[F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_COPY_BEFORE_READBACKS]==4&&s.v[F_PARTIAL_RECT_CHECKS]==6&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1&&s.v[F_COPY_2D_CALLS]==3&&s.v[F_SOURCE_2D_READBACKS]==3&&s.v[F_COPY_SOURCE_TARGET_CHECKS]==6&&s.v[F_PRIOR_COPY_READBACKS]==2&&s.v[F_SAMPLER_DRAWS]==3&&s.v[F_SAMPLER_READBACKS]==3&&s.v[F_TARGET_ATTACHMENT_CHECKS]==10);
    for(int p=0;p<26;p++)require_check(67,s.v[F_PAIR_0+p]<=256);
    s.v[F_CYCLE_0_CHANGED_BYTES]=256-s.v[F_PAIR_1];s.v[F_CYCLE_1_CHANGED_BYTES]=256-s.v[F_PAIR_4];s.v[F_CYCLE_2_CHANGED_BYTES]=256-s.v[F_PAIR_7];
    s.v[F_CYCLE_0_ARRAY_CHANGED_BYTES]=256-s.v[F_PAIR_18];s.v[F_CYCLE_1_ARRAY_CHANGED_BYTES]=256-s.v[F_PAIR_21];s.v[F_CYCLE_2_ARRAY_CHANGED_BYTES]=256-s.v[F_PAIR_24];
    require_check(68,s.v[F_TOTAL_BYTE_COMPARISONS]==5888);mark(&s,40);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);glBindTexture(GL_TEXTURE_2D,0);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindVertexArray(0);glUseProgram(0);gl_ok();
    require_check(69,get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&
        get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0);s.v[F_BINDINGS_CLEARED]=1;
    glDeleteFramebuffers(5,fb);glDeleteTextures(4,textures);glDeleteVertexArrays(1,&vao);glDeleteProgram(program);glDeleteShader(vert);glDeleteShader(frag);gl_ok();
    require_check(70,!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&!glIsFramebuffer(fb[2])&&!glIsFramebuffer(fb[3])&&!glIsFramebuffer(fb[4])&&!glIsTexture(source)&&!glIsTexture(dest)&&!glIsTexture(copyDest)&&!glIsTexture(arrayCopyDest)&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag));gl_ok();
    s.v[F_GL_OBJECTS_DELETED]=13;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,41);
    require_check(71,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(72,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,42);
    require_check(73,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,43);
    require_check(74,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,44);
    require_check(75,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,45);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(76,s.v[F_CALLER_RETAINED]);mark(&s,46);
    s.v[F_EVENT_COUNT]=s.events;require_check(77,s.events==TRACE_SIZE);
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armtexturelayersfixedfbopartialcopycontrol_ArmTextureLayersProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
