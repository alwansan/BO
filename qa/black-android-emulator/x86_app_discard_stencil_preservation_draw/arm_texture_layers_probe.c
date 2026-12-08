/* Batch177 masked and unmasked scissored depth clear followed by read-only depth comparison. */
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
enum { F_MACHINE, F_POINTER_BYTES, F_UID_MATCHES, F_PID_MATCHES, F_TID_MATCHES, F_DISPLAY_INITIALIZED, F_API_BOUND, F_RGBA_PBUFFER_CONFIG_VERIFIED, F_PBUFFER_CREATED, F_PBUFFER_DIMENSIONS_VERIFIED, F_CONTEXT_CREATED, F_CLIENT_VERSION_ADMITTED, F_CURRENT_BINDING_VERIFIED, F_GL_MAJOR_ADMITTED, F_MRT_LIMITS_ADMITTED, F_FRAMEBUFFER_CREATED, F_TARGET_TEXTURES_CREATED, F_TARGET_ROUTING_CHECKS, F_RASTER_STATE_VERIFIED, F_COMPILED_SHADERS, F_LINKED_PROGRAMS, F_VERTEX_ARRAY_CREATED, F_QUERY_ATTEMPTS, F_QUERY_NO_ERROR_COUNT, F_INITIAL_DRAWS, F_RETURNED_FIRST_PROGRAM_DRAWS, F_TARGET_CLEARS, F_READBACKS, F_READ_0_MATCHES, F_READ_0_HASH, F_READ_1_MATCHES, F_READ_1_HASH, F_READ_2_MATCHES, F_READ_2_HASH, F_READ_3_MATCHES, F_READ_3_HASH, F_TOTAL_BYTE_COMPARISONS, F_DISABLED_TARGET_BYTES, F_BINDINGS_CLEARED, F_GL_OBJECTS_DELETED, F_GL_ERRORS_ABSENT, F_BINDING_RELEASED, F_CONTEXT_DESTROYED, F_SURFACE_DESTROYED, F_DISPLAY_TERMINATED, F_CALLER_RETAINED, F_UNIFORM_WRITES, F_UNIFORM_READBACK_MATCHES, F_VERTEX_BUFFER_CREATED, F_VERTEX_ATTRIBUTE_VERIFIED, F_ACTIVE_INTERFACE_COUNTS_VERIFIED, F_ACTIVE_INTERFACE_MAX_NAME_LENGTHS_VERIFIED, F_ACTIVE_INTERFACE_RECORDS_VERIFIED, F_ENUMERATED_LOCATIONS_VERIFIED, F_ARRAY_LOCATIONS_VERIFIED, F_INACTIVE_PROGRAM_ELEMENT_READBACKS, F_BULK_UNIFORM_CALLS, F_BULK_UNIFORM_ELEMENTS_READBACKS, F_READ_4_MATCHES, F_READ_4_HASH, F_READ_5_MATCHES, F_READ_5_HASH, F_PROGRAM_ISOLATION_CHECKS, F_CURRENT_PROGRAM_ELEMENT_READBACKS, F_SECOND_PROGRAM_DRAWS, F_SECOND_PROGRAM_LOCATIONS_VERIFIED, F_RETURNED_FIRST_PROGRAM_VERIFIED, F_DISTINCT_PROGRAMS_VERIFIED, F_MATCHING_SHADER_ATTACHMENTS, F_DISCARD_STENCIL_PRESERVATION_STAGES, F_DISCARD_STENCIL_PRESERVATION_BINDING_CHECKS, F_DISCARD_STENCIL_PRESERVATION_STORE_STATE_CHECKS, F_DISCARD_STENCIL_PRESERVATION_POINTER_CHECKS, F_DISCARD_STENCIL_PRESERVATION_READ_CALLS, F_DISCARD_STENCIL_PRESERVATION_MAP_STATE_CHECKS, F_DISCARD_STENCIL_PRESERVATION_UNMAPS, F_DISCARD_STENCIL_PRESERVATION_POST_UNMAPPED_CHECKS, F_DISCARD_STENCIL_PRESERVATION_READ_BYTES, F_DISCARD_STENCIL_PRESERVATION_COMPLETION_CHECKS, F_DISCARD_STENCIL_PRESERVATION_DISABLED_DRAWS, F_DISCARD_STENCIL_PRESERVATION_ENABLED_DRAWS, F_DISCARD_STENCIL_PRESERVATION_DRAW_POINTER_CHECKS, F_DISCARD_STENCIL_PRESERVATION_DRAW_VERTICES, F_DISCARD_STENCIL_PRESERVATION_COVERED_PIXELS, F_DISCARD_STENCIL_PRESERVATION_CLEARED_PIXELS, F_DISCARD_STENCIL_PRESERVATION_PRECLEAR_CHECKS, F_DISCARD_STENCIL_PRESERVATION_DRAW_STATE_CHECKS, F_DISCARD_STENCIL_PRESERVATION_RESTORE_CHECKS, F_DISCARD_STENCIL_PRESERVATION_ATTACHMENT_CHECKS, F_DISCARD_STENCIL_PRESERVATION_SEED_CLEARS, F_DISCARD_STENCIL_PRESERVATION_SEED_STATE_CHECKS, F_DISCARD_STENCIL_PRESERVATION_RETIRED, F_DISCARD_STENCIL_PRESERVATION_PREPASS_DRAWS, F_DISCARD_STENCIL_PRESERVATION_PREPASS_VERTICES, F_DISCARD_STENCIL_PRESERVATION_PREPASS_STATE_CHECKS, F_EVENT_COUNT, F_FIELD_COUNT };
enum { SIDE=8, TRACE_SIZE=29, PIXEL_BYTES=256, QUERY_FIELDS=46 };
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
    GLuint p=glCreateProgram();require_check(7,p!=0);glAttachShader(p,vert);glAttachShader(p,frag);glLinkProgram(p);
    GLint linked=0;glGetProgramiv(p,GL_LINK_STATUS,&linked);gl_ok();require_check(8,linked==GL_TRUE&&glIsProgram(p));++s->v[F_LINKED_PROGRAMS];return p;
}
static void enumerate_active(State *s,GLuint program,int kind,const GLchar *expected,GLenum expectedType,GLint original,int offset){
    const size_t expectedLength=strlen(expected);
    GLint count=-1,maximum=-1;
    glGetProgramiv(program,kind==0?GL_ACTIVE_UNIFORMS:GL_ACTIVE_ATTRIBUTES,&count);
    diagnostic.queries[offset]=count==0?1:count==1?2:count>1?3:4;
    diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;
    require_check(9,diagnostic.queries[offset]==2&&diagnostic.queries[offset+1]==1);
    ++s->v[F_ACTIVE_INTERFACE_COUNTS_VERIFIED];
    glGetProgramiv(program,kind==0?GL_ACTIVE_UNIFORM_MAX_LENGTH:GL_ACTIVE_ATTRIBUTE_MAX_LENGTH,&maximum);
    diagnostic.queries[offset+2]=maximum==(GLint)(expectedLength+1)?1:maximum<=0?2:maximum<=64?3:4;
    diagnostic.queries[offset+3]=glGetError()==GL_NO_ERROR?1:2;
    require_check(10,diagnostic.queries[offset+2]==1&&diagnostic.queries[offset+3]==1&&maximum>0&&maximum<=64);
    ++s->v[F_ACTIVE_INTERFACE_MAX_NAME_LENGTHS_VERIFIED];
    GLchar name[64];memset(name,0xA5,sizeof(name));
    GLsizei length=-1;GLint size=-1;GLenum type=0;
    if(kind==0)glGetActiveUniform(program,0,maximum,&length,&size,&type,name);
    else glGetActiveAttrib(program,0,maximum,&length,&size,&type,name);
    GLenum error=glGetError();
    diagnostic.queries[offset+4]=length==(GLsizei)expectedLength?1:length>=0&&length<64?2:3;
    diagnostic.queries[offset+5]=size==(kind==0?2:1)?1:2;
    diagnostic.queries[offset+6]=type==expectedType?1:2;
    diagnostic.queries[offset+7]=memcmp(name,expected,expectedLength+1)==0?1:2;
    int guard=1;for(int i=maximum;i<64;i++)if((unsigned char)name[i]!=0xA5)guard=0;
    diagnostic.queries[offset+8]=guard?1:2;
    diagnostic.queries[offset+9]=error==GL_NO_ERROR?1:2;
    require_check(11,diagnostic.queries[offset+4]==1&&diagnostic.queries[offset+5]==1&&diagnostic.queries[offset+6]==1&&diagnostic.queries[offset+7]==1&&diagnostic.queries[offset+8]==1&&diagnostic.queries[offset+9]==1);
    ++s->v[F_ACTIVE_INTERFACE_RECORDS_VERIFIED];
    GLint location=kind==0?glGetUniformLocation(program,name):glGetAttribLocation(program,name);
    diagnostic.queries[offset+10]=location_category(location);
    diagnostic.queries[offset+11]=location==original?1:2;
    diagnostic.queries[offset+12]=glGetError()==GL_NO_ERROR?1:2;
    require_check(12,location==original&&location>=0&&diagnostic.queries[offset+12]==1);
    ++s->v[F_ENUMERATED_LOCATIONS_VERIFIED];
}
static void verify_targets(State *s,GLuint fb,const GLuint targets[2],int count){
    require_check(13,count==1||count==2);
    require_check(14,(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb&&glIsFramebuffer(fb));
    require_check(15,glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gl_ok();
    require_check(16,get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_DRAW_BUFFER1)==(count==2?GL_COLOR_ATTACHMENT1:GL_NONE)&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0);
    require_check(17,targets[0]!=targets[1]);
    for(GLuint u=0;u<2;u++){
        GLenum a=GL_COLOR_ATTACHMENT0+u;
        require_check(18,glIsTexture(targets[u])&&attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==targets[u]&&attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0);
    }
    ++s->v[F_TARGET_ROUTING_CHECKS];
}
static GLint attrib_value(GLuint index,GLenum name){GLint v=-1;glGetVertexAttribiv(index,name,&v);gl_ok();return v;}
static void verify_vertex(State *s,GLuint vbo,GLuint vao,GLuint index){
    require_check(19,(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsBuffer(vbo)&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==(GLint)(2*sizeof(GLfloat))&&
        attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE&&
        (GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo);
    ++s->v[F_VERTEX_ATTRIBUTE_VERIFIED];
}
static void verify_program_pair(State *s,GLuint a,GLuint b,GLuint vert,GLuint frag){
    require_check(20,a!=b&&glIsProgram(a)&&glIsProgram(b)&&get_int(GL_CURRENT_PROGRAM)==0&&s->v[F_LINKED_PROGRAMS]==2&&s->v[F_UNIFORM_WRITES]==0);gl_ok();
    s->v[F_DISTINCT_PROGRAMS_VERIFIED]=1;
    const GLuint programs[2]={a,b};
    for(int i=0;i<2;i++){
        GLint linked=0;glGetProgramiv(programs[i],GL_LINK_STATUS,&linked);gl_ok();
        GLuint attached[2]={0,0};GLsizei count=-1;
        glGetAttachedShaders(programs[i],2,&count,attached);gl_ok();
        require_check(21,linked==GL_TRUE&&count==2&&vert!=frag&&((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)));
        ++s->v[F_MATCHING_SHADER_ATTACHMENTS];
    }
}
static void set_bulk_uniform(State *s,GLuint program,GLint base,GLint zero,GLint one,const GLubyte first[4],const GLubyte second[4]){
    glUseProgram(program);gl_ok();
    require_check(22,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&base==zero&&zero>=0&&one>=0&&zero!=one);
    GLfloat rgba[8],got[4];
    for(int i=0;i<4;i++){rgba[i]=(GLfloat)first[i]/255.0f;rgba[4+i]=(GLfloat)second[i]/255.0f;}
    glUniform4fv(base,2,rgba);gl_ok();++s->v[F_UNIFORM_WRITES];++s->v[F_BULK_UNIFORM_CALLS];
    const GLint locations[2]={zero,one};
    for(int j=0;j<2;j++){
        for(int i=0;i<4;i++)got[i]=-1;
        glGetUniformfv(program,locations[j],got);gl_ok();
        for(int i=0;i<4;i++)require_check(23,got[i]==rgba[4*j+i]);
        ++s->v[F_UNIFORM_READBACK_MATCHES];++s->v[F_BULK_UNIFORM_ELEMENTS_READBACKS];
    }
}
static void verify_other_element(State *s,GLuint program,GLint location,const GLubyte color[4]){
    GLfloat got[4]={-1,-1,-1,-1};glGetUniformfv(program,location,got);gl_ok();
    for(int i=0;i<4;i++)require_check(24,got[i]==(GLfloat)color[i]/255.0f);
    ++s->v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS];
}
static void verify_discard_stencil_preservation_draw_store(State *s,GLuint a,GLuint b,GLuint current,GLuint vao,GLuint vbo,GLuint index,int restore){
    const GLfloat expected[12]={ -1.0f,-1.0f,1.125f,-1.0f,-1.0f,1.125f,-1.0f,1.125f,1.125f,1.125f,1.125f,-1.0f };
    require_check(76,sizeof(GLfloat)==4&&sizeof(expected)==48&&SIDE==8&&a!=b&&restore==(int)s->v[F_DISCARD_STENCIL_PRESERVATION_STAGES]&&current==(restore?a:b)&&(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&glIsBuffer(vbo)&&s->v[F_UNIFORM_WRITES]==2&&s->v[F_LINKED_PROGRAMS]==2);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_BINDING_CHECKS];
    void *pointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&pointer);gl_ok();
    require_check(77,pointer==NULL&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==8&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE);++s->v[F_DISCARD_STENCIL_PRESERVATION_POINTER_CHECKS];
    glBindBuffer(GL_ARRAY_BUFFER,vbo);gl_ok();
    GLint mapped=-1,size=-1,usage=-1,flags=-1;GLint64 offset=-1,length=-1;
    glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_USAGE,&usage);gl_ok();
    require_check(84,(GLuint)get_int(GL_ARRAY_BUFFER_BINDING)==vbo&&mapped==GL_FALSE&&size==48&&usage==GL_STATIC_DRAW);++s->v[F_DISCARD_STENCIL_PRESERVATION_STORE_STATE_CHECKS];
    const void *ptr=glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT);gl_ok();
    require_check(78,ptr!=NULL);
    glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_ACCESS_FLAGS,&flags);gl_ok();glGetBufferParameteri64v(GL_ARRAY_BUFFER,GL_BUFFER_MAP_OFFSET,&offset);gl_ok();glGetBufferParameteri64v(GL_ARRAY_BUFFER,GL_BUFFER_MAP_LENGTH,&length);gl_ok();
    require_check(79,mapped==GL_TRUE&&flags==GL_MAP_READ_BIT&&offset==0&&length==48);++s->v[F_DISCARD_STENCIL_PRESERVATION_MAP_STATE_CHECKS];
    if(restore){require_check(81,memcmp(ptr,expected,sizeof(expected))==0);}
    else{require_check(80,memcmp(ptr,expected,sizeof(expected))==0);}
    ++s->v[F_DISCARD_STENCIL_PRESERVATION_READ_CALLS];s->v[F_DISCARD_STENCIL_PRESERVATION_READ_BYTES]+=sizeof(expected);
    require_check(82,glUnmapBuffer(GL_ARRAY_BUFFER)==GL_TRUE);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_UNMAPS];
    mapped=-1;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();
    require_check(83,mapped==GL_FALSE);++s->v[F_DISCARD_STENCIL_PRESERVATION_POST_UNMAPPED_CHECKS];
    glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();
    require_check(85,get_int(GL_ARRAY_BUFFER_BINDING)==0&&(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsBuffer(vbo)&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&s->v[F_UNIFORM_WRITES]==2&&s->v[F_LINKED_PROGRAMS]==2);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_BINDING_CHECKS];
    require_check(86,s->v[F_DISCARD_STENCIL_PRESERVATION_READ_CALLS]==restore+1&&s->v[F_DISCARD_STENCIL_PRESERVATION_READ_BYTES]==(restore+1)*48&&s->v[F_DISCARD_STENCIL_PRESERVATION_DISABLED_DRAWS]==1&&s->v[F_DISCARD_STENCIL_PRESERVATION_ENABLED_DRAWS]==restore);++s->v[F_DISCARD_STENCIL_PRESERVATION_COMPLETION_CHECKS];++s->v[F_DISCARD_STENCIL_PRESERVATION_STAGES];
}
static void verify_program_isolation(State *s,GLuint current,GLuint inactive,GLint zero,GLint one,GLint inactiveZero,GLint inactiveOne,const GLubyte first[4],const GLubyte second[4],const GLubyte otherFirst[4],const GLubyte otherSecond[4]){
    require_check(25,(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&current!=inactive&&glIsProgram(current)&&glIsProgram(inactive)&&zero>=0&&one>=0&&zero!=one&&inactiveZero>=0&&inactiveOne>=0&&inactiveZero!=inactiveOne);gl_ok();
    require_check(26,s->v[F_UNIFORM_WRITES]==2&&s->v[F_BULK_UNIFORM_CALLS]==2&&s->v[F_LINKED_PROGRAMS]==2&&s->v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s->v[F_MATCHING_SHADER_ATTACHMENTS]==2);
    const GLint locations[2]={zero,one};
    const GLubyte *expected[2]={first,second};
    for(int j=0;j<2;j++){
        GLfloat got[4]={-1,-1,-1,-1};
        glGetUniformfv(current,locations[j],got);gl_ok();
        for(int i=0;i<4;i++)require_check(28,got[i]==(GLfloat)expected[j][i]/255.0f);
        ++s->v[F_CURRENT_PROGRAM_ELEMENT_READBACKS];
    }
    verify_other_element(s,inactive,inactiveZero,otherFirst);
    verify_other_element(s,inactive,inactiveOne,otherSecond);
    require_check(27,(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&s->v[F_UNIFORM_WRITES]==2);
    ++s->v[F_PROGRAM_ISOLATION_CHECKS];
}
static void draw_case(State *s,GLuint fb,const GLuint targets[2],GLuint vao,GLuint program,GLuint vbo,GLuint index,int updated){
    const int outputs=1;
    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();verify_targets(s,fb,targets,2);
    GLint box[4]={-1,-1,-1,-1};GLboolean mask[4]={GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE};glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();
    require_check(87,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_PRECLEAR_CHECKS];
    const GLfloat clear0[4]={16.0f/255.0f,64.0f/255.0f,128.0f/255.0f,240.0f/255.0f},guard[4]={8.0f/255.0f,40.0f/255.0f,72.0f/255.0f,104.0f/255.0f};
    glClearBufferfv(GL_COLOR,0,clear0);gl_ok();++s->v[F_TARGET_CLEARS];
    glClearBufferfv(GL_COLOR,1,guard);gl_ok();++s->v[F_TARGET_CLEARS];
    glDrawBuffers(outputs,colors);glBindVertexArray(vao);gl_ok();verify_targets(s,fb,targets,outputs);
    const int tested=updated==2;
    if(tested){
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);gl_ok();glDepthMask(GL_FALSE);gl_ok();glStencilMask(0xffu);gl_ok();glStencilFunc(GL_ALWAYS,99,0xffu);gl_ok();glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);gl_ok();glEnable(GL_STENCIL_TEST);gl_ok();
        glDepthRangef(0.0f,0.25f);gl_ok();
        glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();
        void *writePointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&writePointer);gl_ok();GLfloat depthRange[2]={-1.0f,-1.0f};glGetFloatv(GL_DEPTH_RANGE,depthRange);gl_ok();GLfloat factor=-1.0f,units=-1.0f;glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&factor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&units);gl_ok();
        require_check(96,glIsEnabled(GL_STENCIL_TEST)&&!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_FALSE&&s->v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_DRAWS]==0&&s->v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_VERTICES]==0&&depthRange[0]==0.0f&&depthRange[1]==0.25f&&!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&factor==0.0f&&units==0.0f&&!glIsEnabled(GL_SCISSOR_TEST)&&!glIsEnabled(GL_CULL_FACE)&&!glIsEnabled(GL_BLEND)&&!mask[0]&&!mask[1]&&!mask[2]&&!mask[3]&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==99&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_REPLACE&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==99&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_REPLACE&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&writePointer==NULL&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==8&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_STATE_CHECKS];
        glDrawArrays(GL_TRIANGLES,0,6);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_DRAWS];s->v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_VERTICES]+=6;
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gl_ok();glDepthRangef(0.0f,1.0f);gl_ok();glStencilFunc(GL_EQUAL,46,0xffu);gl_ok();glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);gl_ok();glStencilMask(0u);gl_ok();
    }
    glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();
    GLfloat readRange[2]={-1.0f,-1.0f};glGetFloatv(GL_DEPTH_RANGE,readRange);gl_ok();GLint restoredScissor[4]={-1,-1,-1,-1};glGetIntegerv(GL_SCISSOR_BOX,restoredScissor);gl_ok();GLfloat readFactor=-1.0f,readUnits=-1.0f;glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&readFactor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&readUnits);gl_ok();
    require_check(88,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==(tested?GL_FALSE:GL_TRUE)&&readRange[0]==0.0f&&readRange[1]==1.0f&&!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&readFactor==0.0f&&readUnits==0.0f&&!glIsEnabled(GL_SCISSOR_TEST)&&restoredScissor[0]==0&&restoredScissor[1]==0&&restoredScissor[2]==SIDE&&restoredScissor[3]==SIDE&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&glIsEnabled(GL_STENCIL_TEST)==(tested?GL_TRUE:GL_FALSE)&&get_int(GL_STENCIL_FUNC)==(tested?GL_EQUAL:GL_ALWAYS)&&get_int(GL_STENCIL_REF)==(tested?46:0)&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==(tested?0:0xff)&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==(tested?GL_EQUAL:GL_ALWAYS)&&get_int(GL_STENCIL_BACK_REF)==(tested?46:0)&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==(tested?0:0xff)&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_DRAW_STATE_CHECKS];
    void *pointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&pointer);gl_ok();
    require_check(29,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsProgram(program)&&glIsVertexArray(vao)&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&pointer==NULL&&(updated==0||updated==1||updated==2)&&(tested==0||tested==1));++s->v[F_DISCARD_STENCIL_PRESERVATION_DRAW_POINTER_CHECKS];
    verify_vertex(s,vbo,vao,index);glDrawArrays(GL_TRIANGLES,0,6);gl_ok();
    if(tested){glDisable(GL_STENCIL_TEST);gl_ok();glStencilMask(0xffu);gl_ok();glStencilFunc(GL_ALWAYS,0,0xffu);gl_ok();glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);gl_ok();glDepthMask(GL_TRUE);gl_ok();glDepthFunc(GL_LESS);gl_ok();glDepthRangef(0.0f,1.0f);gl_ok();}
    glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();
    glGetFloatv(GL_DEPTH_RANGE,readRange);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,restoredScissor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&readFactor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&readUnits);gl_ok();
    require_check(89,!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&readFactor==0.0f&&readUnits==0.0f&&restoredScissor[0]==0&&restoredScissor[1]==0&&restoredScissor[2]==SIDE&&restoredScissor[3]==SIDE&&readRange[0]==0.0f&&readRange[1]==1.0f&&!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_DISCARD_STENCIL_PRESERVATION_RESTORE_CHECKS];++s->v[tested?F_DISCARD_STENCIL_PRESERVATION_ENABLED_DRAWS:F_DISCARD_STENCIL_PRESERVATION_DISABLED_DRAWS];s->v[F_DISCARD_STENCIL_PRESERVATION_DRAW_VERTICES]+=6;++s->v[updated==2?F_SECOND_PROGRAM_DRAWS:updated==1?F_RETURNED_FIRST_PROGRAM_DRAWS:F_INITIAL_DRAWS];
}
static uint32_t read_target(State *s,int attachment,const GLubyte color[4],int field){
    glReadBuffer(GL_COLOR_ATTACHMENT0+attachment);gl_ok();
    require_check(30,get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+attachment)&&get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);
    GLubyte pixels[PIXEL_BYTES];memset(pixels,165,sizeof(pixels));glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gl_ok();
    uint32_t h=UINT32_C(2166136261);
    const GLubyte clear[4]={16,64,128,240};
    for(int i=0;i<PIXEL_BYTES;i++){
        const int channel=i%4,pixel=i/4,x=pixel%SIDE,y=pixel/SIDE,covered=((x>=5||y<2)&&!(x>=1&&x<6&&y>=2&&y<5));
        const GLubyte expected=field==F_READ_2_MATCHES&&!covered?clear[channel]:color[channel];
        require_check(31,pixels[i]==expected);
        if(field==F_READ_2_MATCHES&&channel==3)++s->v[covered?F_DISCARD_STENCIL_PRESERVATION_COVERED_PIXELS:F_DISCARD_STENCIL_PRESERVATION_CLEARED_PIXELS];
        h=(h^pixels[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];
    }
    glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();++s->v[F_READBACKS];return h;
}
static jlongArray execute(JNIEnv *env,jint uid,jint pid,jint tid){
    State s={0};
    s.v[F_MACHINE]=62;s.v[F_POINTER_BYTES]=sizeof(void *);
    s.v[F_UID_MATCHES]=getuid()==(uid_t)uid;s.v[F_PID_MATCHES]=getpid()==(pid_t)pid;s.v[F_TID_MATCHES]=gettid()==(pid_t)tid;
    require_check(32,s.v[F_UID_MATCHES]&&s.v[F_PID_MATCHES]&&s.v[F_TID_MATCHES]);mark(&s,1);
    require_check(33,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY);egl_ok();
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require_check(34,d!=EGL_NO_DISPLAY);
    EGLint major=0,minor=0;require_check(35,eglInitialize(d,&major,&minor)==EGL_TRUE);
    require_check(36,major>1||(major==1&&minor>=4));egl_ok();s.v[F_DISPLAY_INITIALIZED]=1;mark(&s,2);
    require_check(37,eglBindAPI(EGL_OPENGL_ES_API)==EGL_TRUE&&eglQueryAPI()==EGL_OPENGL_ES_API);egl_ok();s.v[F_API_BOUND]=1;mark(&s,3);
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg=NULL;EGLint count=0;require_check(38,eglChooseConfig(d,attrs,&cfg,1,&count)==EGL_TRUE&&count==1);
    require_check(39,(config_value(d,cfg,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&
         (config_value(d,cfg,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES3_BIT_KHR)!=0&&
         config_value(d,cfg,EGL_RED_SIZE)>=8&&config_value(d,cfg,EGL_GREEN_SIZE)>=8&&
         config_value(d,cfg,EGL_BLUE_SIZE)>=8&&config_value(d,cfg,EGL_ALPHA_SIZE)>=8);
    egl_ok();s.v[F_RGBA_PBUFFER_CONFIG_VERIFIED]=1;mark(&s,4);
    const EGLint pbattrs[]={EGL_WIDTH,SIDE,EGL_HEIGHT,SIDE,EGL_NONE};
    EGLSurface surface=eglCreatePbufferSurface(d,cfg,pbattrs);require_check(40,surface!=EGL_NO_SURFACE);
    s.v[F_PBUFFER_CREATED]=1;EGLint w=0,h=0;
    require_check(41,eglQuerySurface(d,surface,EGL_WIDTH,&w)==EGL_TRUE&&eglQuerySurface(d,surface,EGL_HEIGHT,&h)==EGL_TRUE&&w==SIDE&&h==SIDE);
    egl_ok();s.v[F_PBUFFER_DIMENSIONS_VERIFIED]=1;mark(&s,5);
    const EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);require_check(42,ctx!=EGL_NO_CONTEXT);
    s.v[F_CONTEXT_CREATED]=1;EGLint version=0;
    require_check(43,eglQueryContext(d,ctx,EGL_CONTEXT_CLIENT_VERSION,&version)==EGL_TRUE&&version==3);
    egl_ok();s.v[F_CLIENT_VERSION_ADMITTED]=1;mark(&s,6);
    require_check(44,eglMakeCurrent(d,surface,surface,ctx)==EGL_TRUE);
    require_check(45,eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface);
    egl_ok();gl_ok();s.v[F_CURRENT_BINDING_VERIFIED]=1;mark(&s,7);
    GLint glMajor=0;glGetIntegerv(GL_MAJOR_VERSION,&glMajor);
    const GLubyte *versionString=glGetString(GL_VERSION);
    require_check(46,glMajor==3&&versionString!=NULL&&strncmp((const char *)versionString,"OpenGL ES 3.",12)==0);
    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);
    require_check(47,get_int(GL_MINOR_VERSION)==0);
    require_check(48,get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2);
    s.v[F_MRT_LIMITS_ADMITTED]=1;mark(&s,9);
    GLuint targets[2]={0},fb=0;glGenTextures(2,targets);glGenFramebuffers(1,&fb);gl_ok();
    require_check(49,targets[0]!=0&&targets[1]!=0&&targets[0]!=targets[1]&&fb!=0);
    glBindFramebuffer(GL_FRAMEBUFFER,fb);
    for(GLuint u=0;u<2;u++){
        glBindTexture(GL_TEXTURE_2D,targets[u]);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE);gl_ok();
        require_check(50,glIsTexture(targets[u])&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,targets[u],0);gl_ok();++s.v[F_TARGET_TEXTURES_CREATED];
    }
    GLuint discardStencilPreservationRb=0;glGenRenderbuffers(1,&discardStencilPreservationRb);gl_ok();glBindRenderbuffer(GL_RENDERBUFFER,discardStencilPreservationRb);gl_ok();
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,SIDE,SIDE);gl_ok();
    GLint rw=-1,rh=-1,rf=-1,rbits=-1,dbits=-1;glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&rw);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&rh);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_INTERNAL_FORMAT,&rf);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_STENCIL_SIZE,&rbits);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_DEPTH_SIZE,&dbits);gl_ok();
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,discardStencilPreservationRb);gl_ok();
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,discardStencilPreservationRb);gl_ok();
    require_check(90,discardStencilPreservationRb!=0&&glIsRenderbuffer(discardStencilPreservationRb)&&(GLuint)get_int(GL_RENDERBUFFER_BINDING)==discardStencilPreservationRb);gl_ok();
    require_check(97,rw==SIDE&&rh==SIDE);gl_ok();
    require_check(98,rf==GL_DEPTH24_STENCIL8);gl_ok();
    require_check(99,rbits==8);gl_ok();
    require_check(100,dbits==24);gl_ok();
    require_check(101,attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER);gl_ok();
    require_check(102,(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==discardStencilPreservationRb);gl_ok();
    require_check(103,attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER);gl_ok();
    require_check(104,(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==discardStencilPreservationRb);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_ATTACHMENT_CHECKS];
    glBindRenderbuffer(GL_RENDERBUFFER,0);gl_ok();
    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();
    verify_targets(&s,fb,targets,2);s.v[F_FRAMEBUFFER_CREATED]=1;mark(&s,10);
    glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);glScissor(0,0,SIDE,SIDE);glFrontFace(GL_CCW);glCullFace(GL_BACK);gl_ok();
    glStencilFunc(GL_ALWAYS,0,0xffu);gl_ok();glStencilMask(0xffu);gl_ok();glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);gl_ok();glDepthFunc(GL_LESS);gl_ok();glDepthMask(GL_TRUE);gl_ok();glDepthRangef(0.0f,1.0f);gl_ok();
    GLint seedBox[4]={-1,-1,-1,-1};glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();
    require_check(91,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&get_int(GL_STENCIL_BITS)==8&&get_int(GL_RENDERBUFFER_BINDING)==0&&!glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==0&&seedBox[1]==0&&seedBox[2]==SIDE&&seedBox[3]==SIDE&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_STATE_CHECKS];
    const GLint baseStencil=46,patchStencil=208;const GLfloat baseDepth=0.25f,patchDepth=0.75f;glClearBufferfv(GL_DEPTH,0,&baseDepth);gl_ok();glClearBufferiv(GL_STENCIL,0,&baseStencil);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_CLEARS];
    glScissor(1,2,5,3);gl_ok();glEnable(GL_SCISSOR_TEST);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();
    require_check(92,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==1&&seedBox[1]==2&&seedBox[2]==5&&seedBox[3]==3&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_STATE_CHECKS];
    glClearBufferfv(GL_DEPTH,0,&patchDepth);gl_ok();glClearBufferiv(GL_STENCIL,0,&patchStencil);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_CLEARS];
    glDisable(GL_SCISSOR_TEST);gl_ok();glScissor(0,0,SIDE,SIDE);gl_ok();glStencilMask(0xffu);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();
    require_check(93,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==0&&seedBox[1]==0&&seedBox[2]==SIDE&&seedBox[3]==SIDE&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP&&s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_CLEARS]==2);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_STATE_CHECKS];
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);gl_ok();
    require_check(51,!glIsEnabled(GL_DITHER)&&!glIsEnabled(GL_BLEND)&&!glIsEnabled(GL_SCISSOR_TEST)&&!glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_STENCIL_TEST)&&!glIsEnabled(GL_CULL_FACE));gl_ok();
    GLuint vao=0;glGenVertexArrays(1,&vao);glBindVertexArray(vao);gl_ok();require_check(52,vao!=0&&glIsVertexArray(vao));s.v[F_VERTEX_ARRAY_CREATED]=1;s.v[F_RASTER_STATE_VERIFIED]=1;mark(&s,11);
    const GLchar *vs="#version 300 es\nlayout(location=1) in vec2 position;void main(){gl_Position=vec4(position,0.0,1.0);}";
    const GLchar *fs="#version 300 es\nprecision highp float;uniform vec4 tint[2];layout(location=0) out vec4 firstColor;void main(){if(gl_FragCoord.z<0.375&&(gl_FragCoord.x>=5.0||gl_FragCoord.y<2.0))discard;firstColor=vec4(tint[0].rg,tint[1].ba);}";
    GLuint vert=shader(&s,GL_VERTEX_SHADER,vs);mark(&s,12);
    GLuint frag=shader(&s,GL_FRAGMENT_SHADER,fs);mark(&s,13);
    GLuint program=link_program(&s,vert,frag);mark(&s,14);
    require_check(53,eglGetCurrentContext()==ctx&&glIsProgram(program)&&get_int(GL_CURRENT_PROGRAM)==0);gl_ok();
    GLint uniform=observe_query(&s,program,"tint",0,0);
    GLint missingUniform=observe_query(&s,program,"missingUniform",0,2);
    GLint position=observe_query(&s,program,"position",1,4);
    GLint missingAttribute=observe_query(&s,program,"missingAttribute",1,6);
    (void)observe_query(&s,program,"firstColor",2,8);
    (void)observe_query(&s,program,"missingColor",2,10);
    require_check(54,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6);
    require_check(55,uniform>=0&&missingUniform==-1);
    require_check(56,position==1&&missingAttribute==-1);
    require_check(57,diagnostic.queries[8]<=4&&diagnostic.queries[10]<=4);mark(&s,15);
    require_check(58,eglGetCurrentContext()==ctx&&glIsProgram(program)&&get_int(GL_CURRENT_PROGRAM)==0);gl_ok();
    enumerate_active(&s,program,0,"tint[0]",GL_FLOAT_VEC4,uniform,12);
    enumerate_active(&s,program,1,"position",GL_FLOAT_VEC2,position,25);
    GLint zero=glGetUniformLocation(program,"tint[0]");
    diagnostic.queries[38]=location_category(zero);diagnostic.queries[39]=zero==uniform?1:2;diagnostic.queries[40]=glGetError()==GL_NO_ERROR?1:2;
    GLint one=glGetUniformLocation(program,"tint[1]");
    diagnostic.queries[41]=location_category(one);diagnostic.queries[42]=one!=zero?1:2;diagnostic.queries[43]=glGetError()==GL_NO_ERROR?1:2;
    GLint outside=glGetUniformLocation(program,"tint[2]");
    diagnostic.queries[44]=location_category(outside);diagnostic.queries[45]=glGetError()==GL_NO_ERROR?1:2;
    require_check(59,zero==uniform&&zero>=0&&one>=0&&one!=zero&&outside==-1&&diagnostic.queries[40]==1&&diagnostic.queries[43]==1&&diagnostic.queries[45]==1);
    s.v[F_ARRAY_LOCATIONS_VERIFIED]=1;mark(&s,16);
    GLuint otherProgram=link_program(&s,vert,frag);
    verify_program_pair(&s,program,otherProgram,vert,frag);
    GLint otherBase=glGetUniformLocation(otherProgram,"tint");gl_ok();
    GLint otherZero=glGetUniformLocation(otherProgram,"tint[0]");gl_ok();
    GLint otherOne=glGetUniformLocation(otherProgram,"tint[1]");gl_ok();
    GLint otherOutside=glGetUniformLocation(otherProgram,"tint[2]");gl_ok();
    GLint otherMissingUniform=glGetUniformLocation(otherProgram,"missingUniform");gl_ok();
    GLint otherPosition=glGetAttribLocation(otherProgram,"position");gl_ok();
    GLint otherMissingAttribute=glGetAttribLocation(otherProgram,"missingAttribute");gl_ok();
    require_check(74,otherBase==otherZero&&otherZero>=0&&otherOne>=0&&otherOne!=otherZero&&otherOutside==-1&&otherMissingUniform==-1&&otherPosition==position&&position==1&&otherMissingAttribute==-1);
    s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]=1;
    const GLfloat vertices[12]={ -1.0f,-1.0f,1.125f,-1.0f,-1.0f,1.125f,-1.0f,1.125f,1.125f,1.125f,1.125f,-1.0f };
    GLuint vbo=0;glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);gl_ok();
    require_check(60,vbo!=0&&glIsBuffer(vbo));
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);gl_ok();
    GLint size=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);gl_ok();
    require_check(61,size==(GLint)sizeof(vertices)&&(GLuint)get_int(GL_ARRAY_BUFFER_BINDING)==vbo);
    glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL);
    glEnableVertexAttribArray((GLuint)position);glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();
    s.v[F_VERTEX_BUFFER_CREATED]=1;
    const GLubyte initial[4]={32,96,160,224},guard[4]={8,40,72,104},otherColor[4]={112,48,176,208};
    const GLubyte first[4]={32,96,12,20},second[4]={56,64,160,224},otherFirst[4]={112,48,28,36},otherSecond[4]={80,72,176,208};
    set_bulk_uniform(&s,program,uniform,zero,one,first,second);
    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,0);mark(&s,17);
    verify_targets(&s,fb,targets,1);
    s.v[F_READ_0_HASH]=read_target(&s,0,initial,F_READ_0_MATCHES);
    s.v[F_READ_1_HASH]=read_target(&s,1,guard,F_READ_1_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]=s.v[F_READ_1_MATCHES];
    verify_targets(&s,fb,targets,1);mark(&s,18);
    require_check(62,eglGetCurrentContext()==ctx&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program);mark(&s,19);
    set_bulk_uniform(&s,otherProgram,otherBase,otherZero,otherOne,otherFirst,otherSecond);
    verify_discard_stencil_preservation_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0);
    verify_program_isolation(&s,otherProgram,program,otherZero,otherOne,zero,one,otherFirst,otherSecond,first,second);
    draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)otherPosition,2);
    verify_targets(&s,fb,targets,1);
    s.v[F_READ_2_HASH]=read_target(&s,0,otherColor,F_READ_2_MATCHES);
    s.v[F_READ_3_HASH]=read_target(&s,1,guard,F_READ_3_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_3_MATCHES];
    verify_targets(&s,fb,targets,1);
    glUseProgram(program);gl_ok();
    require_check(75,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&s.v[F_UNIFORM_WRITES]==2&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READ_2_MATCHES]==PIXEL_BYTES&&s.v[F_READ_3_MATCHES]==PIXEL_BYTES);
    s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]=1;
    verify_discard_stencil_preservation_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1);
    verify_program_isolation(&s,program,otherProgram,zero,one,otherZero,otherOne,first,second,otherFirst,otherSecond);mark(&s,20);
    require_check(63,s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==4&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==2&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==4&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2);mark(&s,21);
    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,1);mark(&s,22);
    verify_targets(&s,fb,targets,1);
    s.v[F_READ_4_HASH]=read_target(&s,0,initial,F_READ_4_MATCHES);
    s.v[F_READ_5_HASH]=read_target(&s,1,guard,F_READ_5_MATCHES);
    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_5_MATCHES];
    verify_targets(&s,fb,targets,1);
    require_check(94,get_int(GL_RENDERBUFFER_BINDING)==0&&glIsRenderbuffer(discardStencilPreservationRb)&&attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==discardStencilPreservationRb&&attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==discardStencilPreservationRb&&get_int(GL_STENCIL_BITS)==8&&get_int(GL_DEPTH_BITS)==24&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gl_ok();++s.v[F_DISCARD_STENCIL_PRESERVATION_ATTACHMENT_CHECKS];
    require_check(64,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_RETURNED_FIRST_PROGRAM_DRAWS]==1&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READBACKS]==6&&s.v[F_TARGET_CLEARS]==6&&s.v[F_TOTAL_BYTE_COMPARISONS]==1536&&s.v[F_DISABLED_TARGET_BYTES]==768&&s.v[F_TARGET_ROUTING_CHECKS]==13&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==3&&s.v[F_ARRAY_LOCATIONS_VERIFIED]==1&&s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==4&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==2&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==4&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_STAGES]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_BINDING_CHECKS]==4&&s.v[F_DISCARD_STENCIL_PRESERVATION_STORE_STATE_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_POINTER_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_READ_CALLS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_MAP_STATE_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_UNMAPS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_POST_UNMAPPED_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_READ_BYTES]==96&&s.v[F_DISCARD_STENCIL_PRESERVATION_COMPLETION_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_DISABLED_DRAWS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_ENABLED_DRAWS]==1&&s.v[F_DISCARD_STENCIL_PRESERVATION_DRAW_POINTER_CHECKS]==3&&s.v[F_DISCARD_STENCIL_PRESERVATION_DRAW_VERTICES]==18&&s.v[F_DISCARD_STENCIL_PRESERVATION_COVERED_PIXELS]==31&&s.v[F_DISCARD_STENCIL_PRESERVATION_CLEARED_PIXELS]==33&&s.v[F_DISCARD_STENCIL_PRESERVATION_PRECLEAR_CHECKS]==3&&s.v[F_DISCARD_STENCIL_PRESERVATION_DRAW_STATE_CHECKS]==3&&s.v[F_DISCARD_STENCIL_PRESERVATION_RESTORE_CHECKS]==3&&s.v[F_DISCARD_STENCIL_PRESERVATION_ATTACHMENT_CHECKS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_CLEARS]==2&&s.v[F_DISCARD_STENCIL_PRESERVATION_SEED_STATE_CHECKS]==3&&s.v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_DRAWS]==1&&s.v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_VERTICES]==6&&s.v[F_DISCARD_STENCIL_PRESERVATION_PREPASS_STATE_CHECKS]==1&&eglGetCurrentContext()==ctx);mark(&s,23);
    glDisableVertexAttribArray((GLuint)position);glBindFramebuffer(GL_FRAMEBUFFER,0);glBindVertexArray(0);glUseProgram(0);glBindTexture(GL_TEXTURE_2D,0);glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();
    require_check(65,get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0&&get_int(GL_TEXTURE_BINDING_2D)==0&&get_int(GL_ARRAY_BUFFER_BINDING)==0);s.v[F_BINDINGS_CLEARED]=1;
    glDeleteFramebuffers(1,&fb);glDeleteTextures(2,targets);glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteProgram(program);glDeleteProgram(otherProgram);glDeleteShader(vert);glDeleteShader(frag);gl_ok();
    require_check(66,!glIsFramebuffer(fb)&&!glIsTexture(targets[0])&&!glIsTexture(targets[1])&&!glIsVertexArray(vao)&&!glIsBuffer(vbo)&&!glIsProgram(program)&&!glIsProgram(otherProgram)&&!glIsShader(vert)&&!glIsShader(frag));gl_ok();
    glDeleteRenderbuffers(1,&discardStencilPreservationRb);gl_ok();require_check(95,!glIsRenderbuffer(discardStencilPreservationRb)&&get_int(GL_RENDERBUFFER_BINDING)==0);gl_ok();s.v[F_DISCARD_STENCIL_PRESERVATION_RETIRED]=1;
    s.v[F_GL_OBJECTS_DELETED]=10;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,24);
    require_check(67,eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)==EGL_TRUE);
    require_check(68,eglGetCurrentContext()==EGL_NO_CONTEXT&&eglGetCurrentDisplay()==EGL_NO_DISPLAY&&eglGetCurrentSurface(EGL_DRAW)==EGL_NO_SURFACE&&eglGetCurrentSurface(EGL_READ)==EGL_NO_SURFACE);
    egl_ok();s.v[F_BINDING_RELEASED]=1;mark(&s,25);
    require_check(69,eglDestroyContext(d,ctx)==EGL_TRUE);egl_ok();s.v[F_CONTEXT_DESTROYED]=1;mark(&s,26);
    require_check(70,eglDestroySurface(d,surface)==EGL_TRUE);egl_ok();s.v[F_SURFACE_DESTROYED]=1;mark(&s,27);
    require_check(71,eglTerminate(d)==EGL_TRUE);egl_ok();s.v[F_DISPLAY_TERMINATED]=1;mark(&s,28);
    s.v[F_CALLER_RETAINED]=getuid()==(uid_t)uid&&getpid()==(pid_t)pid&&gettid()==(pid_t)tid;require_check(72,s.v[F_CALLER_RETAINED]);mark(&s,29);
    s.v[F_EVENT_COUNT]=s.events;require_check(73,s.events==TRACE_SIZE);
    memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));
    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS);
    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS,s.v);
    return out;
}
JNIEXPORT jlongArray JNICALL Java_org_blacklab_x86discardstencilpreservationdraw_ArmTextureLayersProbe_observe(JNIEnv *env,jobject self,jint uid,jint pid,jint tid){
    diagnostic.env=env;diagnostic.self=self;diagnostic.lastPhase=-1;diagnostic.failedCheck=0;memset(diagnostic.queries,0,sizeof(diagnostic.queries));
    jclass cls=(*env)->GetObjectClass(env,self);if(cls==NULL)return NULL;
    diagnostic.callback=(*env)->GetMethodID(env,cls,"nativeCheckpoint","(I)V");
    (*env)->DeleteLocalRef(env,cls);if(diagnostic.callback==NULL)return NULL;
    if(setjmp(diagnostic.escape)!=0)return diagnostic_result(env);
    checkpoint(0);return execute(env,uid,pid,tid);
}
