package org.blacklab.uniformrange;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.nio.ByteBuffer;
import org.json.JSONArray;
import org.json.JSONObject;
import static android.opengl.EGL14.*;
import static android.opengl.GLES30.*;

/** Owned ES3 uniform buffer ranges, reflected layout and partial update. */
public final class UniformRangeProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.uniformrange";
    static final int SIZE=8, PIXELS=64, BYTES=256, A=4096, B=8192, BLOCK=32, TOTAL=8224;
    static final int ES3_BIT=0x40;
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLConfig config;
    int vao=0,ubo=0,program=0,block=-1;
    final JSONArray trace=new JSONArray();
    final JSONObject v=new JSONObject();
    static final String[] FIELDS={"eglError","glError","eglMajor","eglMinor","clientVersion","identityVerified","configVerified","currentVerified","width","height","programLinked","uniformBlockBytes","uniformMembers","leftOffset","rightOffset","memberLayoutVerified","fragmentBlockVerified","offsetAlignment","rangeAOffset","rangeBOffset","bufferBytes","initialUploadBytes","buffersAllocated","vaosCreated","rangeBindings","blockRemaps","blockBindingChecks","indexedRangeChecks","genericUnboundChecks","subDataUpdates","subDataBytes","completeGuards","clears","draws","readCommands","firstPixelsMatched","firstHash","secondPixelsMatched","secondHash","updatedPixelsMatched","updatedHash","returnPixelsMatched","returnHash","rangeBindingsCleared","bufferDeleted","vaoDeleted","programDeleted","unbound","surfaceDestroyed","contextDestroyed","displayTerminated","threadReleased","noCurrent","eventCount"};
    static final long[] EXPECTED={12288,0,1,4,3,1,1,1,8,8,1,32,2,0,16,1,1,16,4096,8192,8224,8224,1,1,2,3,4,8,4,1,16,12,4,4,4,64,518825605L,64,2407732741L,64,628976709L,64,518825605L,2,1,1,1,1,1,1,1,1,1,19};
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    void put(String k,long x)throws Exception{v.put(k,x);}
    void inc(String k)throws Exception{put(k,v.optLong(k,0)+1);}
    void mark(int n){trace.put(n);}
    void egl(boolean ok)throws Exception{int e=eglGetError();put("eglError",e);need(ok&&e==EGL_SUCCESS);}
    void gl()throws Exception{int e=glGetError();put("glError",e);need(e==GL_NO_ERROR);}
    static boolean noCurrent(){return EGL_NO_DISPLAY.equals(eglGetCurrentDisplay())&&EGL_NO_CONTEXT.equals(eglGetCurrentContext())
        &&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_DRAW))&&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_READ));}
    int query(int attr)throws Exception{int[] a={-1};glGetIntegerv(attr,a,0);gl();return a[0];}
    int cfg(int attr)throws Exception{int[] a={-1};egl(eglGetConfigAttrib(display,config,attr,a,0));return a[0];}
    boolean owned(){Context c=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(c.getPackageName())&&PACKAGE.equals(Application.getProcessName())&&uid>=10000
            &&uid==c.getApplicationInfo().uid&&Process.is64Bit()&&Build.SUPPORTED_ABIS.length>0
            &&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}}
    void current()throws Exception{egl(display.equals(eglGetCurrentDisplay())&&context.equals(eglGetCurrentContext())
        &&surface.equals(eglGetCurrentSurface(EGL_DRAW))&&surface.equals(eglGetCurrentSurface(EGL_READ)));}
    void complete()throws Exception{
        current();need(query(GL_DRAW_FRAMEBUFFER_BINDING)==0&&query(GL_READ_FRAMEBUFFER_BINDING)==0);
        int d=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER),r=glCheckFramebufferStatus(GL_READ_FRAMEBUFFER);gl();
        need(d==GL_FRAMEBUFFER_COMPLETE&&r==GL_FRAMEBUFFER_COMPLETE);inc("completeGuards");
    }
    void clear(float r,float g,float b)throws Exception{
        complete();glClearColor(r,g,b,1f);glClear(GL_COLOR_BUFFER_BIT);gl();inc("clears");
    }
    int blockParam(int attr)throws Exception{int[] a={-1};glGetActiveUniformBlockiv(program,block,attr,a,0);gl();return a[0];}
    int indexed(int attr,int slot)throws Exception{int[] a={-1};glGetIntegeri_v(attr,slot,a,0);gl();return a[0];}
    long indexed64(int attr,int slot)throws Exception{long[] a={-1};glGetInteger64i_v(attr,slot,a,0);gl();return a[0];}
    int bufferSize()throws Exception{int[] a={-1};glGetBufferParameteriv(GL_UNIFORM_BUFFER,GL_BUFFER_SIZE,a,0);gl();return a[0];}
    static FloatBuffer floats(float... data){FloatBuffer f=ByteBuffer.allocateDirect(data.length*4).order(ByteOrder.nativeOrder()).asFloatBuffer();f.put(data);f.position(0);return f;}
    int shader(int type,String source)throws Exception{
        int s=glCreateShader(type);gl();need(s!=0);
        glShaderSource(s,source);glCompileShader(s);int[] q={0};glGetShaderiv(s,GL_COMPILE_STATUS,q,0);gl();
        need(q[0]==GL_TRUE&&glIsShader(s));gl();return s;
    }
    void setupProgram()throws Exception{
        int vs=shader(GL_VERTEX_SHADER,"#version 300 es\nvoid main(){gl_Position=vec4(gl_VertexID==1?3.0:-1.0,gl_VertexID==2?3.0:-1.0,0.0,1.0);}");
        int fs=shader(GL_FRAGMENT_SHADER,"#version 300 es\nprecision mediump float; layout(std140) uniform Palette { vec4 leftColor; vec4 rightColor; }; out vec4 outColor; void main(){outColor=gl_FragCoord.x<4.0?leftColor:rightColor;}");
        program=glCreateProgram();gl();need(program!=0);glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
        int[] q={0};glGetProgramiv(program,GL_LINK_STATUS,q,0);gl();need(q[0]==GL_TRUE&&glIsProgram(program));gl();
        glDeleteShader(vs);glDeleteShader(fs);gl();glGetProgramiv(program,GL_ACTIVE_UNIFORM_BLOCKS,q,0);gl();need(q[0]==1);put("programLinked",1);
    }
    void reflect()throws Exception{
        block=glGetUniformBlockIndex(program,"Palette");gl();need(block>=0);
        int bytes=blockParam(GL_UNIFORM_BLOCK_DATA_SIZE),members=blockParam(GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS);
        put("uniformBlockBytes",bytes);put("uniformMembers",members);need(bytes==BLOCK&&members==2);
        need(blockParam(GL_UNIFORM_BLOCK_REFERENCED_BY_FRAGMENT_SHADER)==GL_TRUE&&blockParam(GL_UNIFORM_BLOCK_REFERENCED_BY_VERTEX_SHADER)==GL_FALSE);
        put("fragmentBlockVerified",1);
        int[] ids={-1,-1},q={-1,-1};
        glGetUniformIndices(program,new String[]{"leftColor","rightColor"},ids,0);gl();need(ids[0]>=0&&ids[1]>=0&&ids[0]!=ids[1]);
        glGetActiveUniformsiv(program,2,ids,0,GL_UNIFORM_OFFSET,q,0);gl();
        put("leftOffset",q[0]);put("rightOffset",q[1]);need(q[0]==0&&q[1]==16);
        glGetActiveUniformsiv(program,2,ids,0,GL_UNIFORM_TYPE,q,0);gl();need(q[0]==GL_FLOAT_VEC4&&q[1]==GL_FLOAT_VEC4);
        glGetActiveUniformsiv(program,2,ids,0,GL_UNIFORM_SIZE,q,0);gl();need(q[0]==1&&q[1]==1);
        glGetActiveUniformsiv(program,2,ids,0,GL_UNIFORM_BLOCK_INDEX,q,0);gl();need(q[0]==block&&q[1]==block);
        put("memberLayoutVerified",1);
    }
    static void vec(ByteBuffer b,int offset,float r,float g,float blue){b.putFloat(offset,r);b.putFloat(offset+4,g);b.putFloat(offset+8,blue);b.putFloat(offset+12,1f);}
    static boolean admittedAlignment(long a){return a>0&&a<=A&&A%a==0&&B%a==0;}
    void allocate()throws Exception{
        int a=query(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT);need(admittedAlignment(a)&&query(GL_MAX_UNIFORM_BUFFER_BINDINGS)>=3&&query(GL_MAX_UNIFORM_BLOCK_SIZE)>=BLOCK);
        put("offsetAlignment",a);put("rangeAOffset",A);put("rangeBOffset",B);
        int[] q={0};glGenVertexArrays(1,q,0);gl();vao=q[0];need(vao!=0);glBindVertexArray(vao);gl();need(glIsVertexArray(vao));gl();inc("vaosCreated");
        glGenBuffers(1,q,0);gl();ubo=q[0];need(ubo!=0);glBindBuffer(GL_UNIFORM_BUFFER,ubo);gl();
        ByteBuffer b=ByteBuffer.allocateDirect(TOTAL).order(ByteOrder.nativeOrder());
        for(int i=0;i<TOTAL;i++)b.put(i,(byte)0);
        vec(b,A,1,0,0);vec(b,A+16,0,1,0);vec(b,B,0,0,1);vec(b,B+16,1,1,1);
        glBufferData(GL_UNIFORM_BUFFER,TOTAL,b,GL_DYNAMIC_DRAW);gl();
        need(glIsBuffer(ubo)&&bufferSize()==TOTAL);gl();put("bufferBytes",TOTAL);put("initialUploadBytes",TOTAL);inc("buffersAllocated");
    }
    void ranges()throws Exception{
        need(indexed(GL_UNIFORM_BUFFER_BINDING,1)==0&&indexed(GL_UNIFORM_BUFFER_BINDING,2)==0);
        glBindBufferRange(GL_UNIFORM_BUFFER,1,ubo,A,BLOCK);gl();inc("rangeBindings");
        glBindBufferRange(GL_UNIFORM_BUFFER,2,ubo,B,BLOCK);gl();inc("rangeBindings");
        glBindBuffer(GL_UNIFORM_BUFFER,0);gl();
    }
    void remap(int slot)throws Exception{glUniformBlockBinding(program,block,slot);gl();inc("blockRemaps");}
    void checkRange(int slot,int offset)throws Exception{
        need(indexed(GL_UNIFORM_BUFFER_BINDING,slot)==ubo&&indexed64(GL_UNIFORM_BUFFER_START,slot)==offset
            &&indexed64(GL_UNIFORM_BUFFER_SIZE,slot)==BLOCK);inc("indexedRangeChecks");
    }
    void updateB()throws Exception{
        glBindBuffer(GL_UNIFORM_BUFFER,ubo);gl();need(bufferSize()==TOTAL);
        glBufferSubData(GL_UNIFORM_BUFFER,B,16,floats(1,1,0,1));gl();inc("subDataUpdates");put("subDataBytes",16);
        glBindBuffer(GL_UNIFORM_BUFFER,0);gl();
    }
    static int component(int g,int x,int c){
        if(c==3)return 255;
        if(x<4)return (g==1?c==0:g==2?c==2:c==0||c==1)?255:0;
        return (g==1?c==1:true)?255:0;
    }
    void draw(int slot,int g,String count,String hash)throws Exception{
        need(query(GL_VERTEX_ARRAY_BINDING)==vao&&query(GL_UNIFORM_BUFFER_BINDING)==0);inc("genericUnboundChecks");
        checkRange(1,A);checkRange(2,B);
        need(blockParam(GL_UNIFORM_BLOCK_BINDING)==slot);inc("blockBindingChecks");
        clear(0,0,0);glUseProgram(program);gl();need(query(GL_CURRENT_PROGRAM)==program);complete();
        glDrawArrays(GL_TRIANGLES,0,3);gl();inc("draws");
        need(query(GL_PIXEL_PACK_BUFFER_BINDING)==0&&query(GL_PACK_ALIGNMENT)==1&&query(GL_PACK_ROW_LENGTH)==0
            &&query(GL_PACK_SKIP_PIXELS)==0&&query(GL_PACK_SKIP_ROWS)==0&&query(GL_READ_BUFFER)==GL_BACK);
        complete();ByteBuffer b=ByteBuffer.allocateDirect(BYTES);glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,b);gl();inc("readCommands");
        long h=2166136261L;int matches=0;
        for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
            boolean exact=true;
            for(int c=0;c<4;c++){
                int val=b.get(4*(y*SIZE+x)+c)&255;
                if(val!=component(g,x,c))exact=false;h=((h^val)*16777619L)&0xffffffffL;
            }
            if(exact)matches++;
        }
        put(count,matches);put(hash,h);need(matches==PIXELS);
    }
    void execute()throws Exception{
        for(String k:FIELDS)put(k,0);need(owned());put("identityVerified",1);mark(1);
        egl(noCurrent());display=eglGetDisplay(EGL_DEFAULT_DISPLAY);egl(display!=null&&!EGL_NO_DISPLAY.equals(display));
        int[] ma={0},mi={0};egl(eglInitialize(display,ma,0,mi,0));need(ma[0]==1&&(mi[0]==4||mi[0]==5));
        put("eglMajor",ma[0]);put("eglMinor",mi[0]);egl(eglBindAPI(EGL_OPENGL_ES_API));
        EGLConfig[] configs=new EGLConfig[1];int[] n={0};
        egl(eglChooseConfig(display,new int[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,ES3_BIT,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_SAMPLE_BUFFERS,0,EGL_NONE},0,configs,0,1,n,0));
        need(n[0]>=1&&configs[0]!=null);config=configs[0];
        for(int attr:new int[]{EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE})need(cfg(attr)==8);
        need(cfg(EGL_SAMPLE_BUFFERS)==0&&(cfg(EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0&&(cfg(EGL_RENDERABLE_TYPE)&ES3_BIT)!=0);
        put("configVerified",1);mark(2);
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,new int[]{EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE},0);
        egl(context!=null&&!EGL_NO_CONTEXT.equals(context));
        surface=eglCreatePbufferSurface(display,config,new int[]{EGL_WIDTH,SIZE,EGL_HEIGHT,SIZE,EGL_NONE},0);
        egl(surface!=null&&!EGL_NO_SURFACE.equals(surface));egl(eglMakeCurrent(display,surface,surface,context));current();
        int[] q={0};egl(eglQueryContext(display,context,EGL_CONTEXT_CLIENT_VERSION,q,0));need(q[0]==3&&query(GL_MAJOR_VERSION)==3);put("clientVersion",q[0]);
        egl(eglQuerySurface(display,surface,EGL_WIDTH,q,0));need(q[0]==SIZE);put("width",q[0]);
        egl(eglQuerySurface(display,surface,EGL_HEIGHT,q,0));need(q[0]==SIZE);put("height",q[0]);put("currentVerified",1);mark(3);
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,SIZE,SIZE);glDisable(GL_DITHER);glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_RASTERIZER_DISCARD);glColorMask(true,true,true,true);glReadBuffer(GL_BACK);
        glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);gl();
        setupProgram();mark(4);reflect();mark(5);allocate();mark(6);ranges();mark(7);
        remap(1);mark(8);draw(1,1,"firstPixelsMatched","firstHash");mark(9);
        remap(2);mark(10);draw(2,2,"secondPixelsMatched","secondHash");mark(11);
        updateB();mark(12);draw(2,3,"updatedPixelsMatched","updatedHash");mark(13);
        remap(1);draw(1,1,"returnPixelsMatched","returnHash");mark(14);
        glUseProgram(0);glBindVertexArray(0);glBindBufferBase(GL_UNIFORM_BUFFER,1,0);glBindBufferBase(GL_UNIFORM_BUFFER,2,0);
        glBindBuffer(GL_UNIFORM_BUFFER,0);gl();
        for(int slot=1;slot<=2;slot++){need(indexed(GL_UNIFORM_BUFFER_BINDING,slot)==0);inc("rangeBindingsCleared");}
        need(query(GL_UNIFORM_BUFFER_BINDING)==0&&query(GL_VERTEX_ARRAY_BINDING)==0&&query(GL_CURRENT_PROGRAM)==0);
        glDeleteBuffers(1,new int[]{ubo},0);gl();need(!glIsBuffer(ubo));gl();ubo=0;put("bufferDeleted",1);
        glDeleteVertexArrays(1,new int[]{vao},0);gl();need(!glIsVertexArray(vao));gl();vao=0;put("vaoDeleted",1);
        glDeleteProgram(program);gl();need(!glIsProgram(program));gl();program=0;put("programDeleted",1);mark(15);
        egl(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));egl(noCurrent());put("unbound",1);mark(16);
        egl(eglDestroySurface(display,surface));surface=EGL_NO_SURFACE;put("surfaceDestroyed",1);
        egl(eglDestroyContext(display,context));context=EGL_NO_CONTEXT;put("contextDestroyed",1);mark(17);
        egl(eglTerminate(display));display=EGL_NO_DISPLAY;put("displayTerminated",1);egl(eglReleaseThread());put("threadReleased",1);mark(18);
        egl(noCurrent());need(owned());put("noCurrent",1);mark(19);put("eventCount",trace.length());
    }
    @Override public void onStart(){
        boolean ok=false;JSONObject r=new JSONObject();
        try{execute();need(trace.length()==19);
            for(int i=0;i<FIELDS.length;i++){
                long actual=v.getLong(FIELDS[i]);
                need(FIELDS[i].equals("eglMinor")?(actual==4||actual==5):FIELDS[i].equals("offsetAlignment")?admittedAlignment(actual):actual==EXPECTED[i]);
            }ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        finally{
            if(!EGL_NO_DISPLAY.equals(display)){
                if(context.equals(eglGetCurrentContext())){
                    glUseProgram(0);glBindVertexArray(0);glBindBufferBase(GL_UNIFORM_BUFFER,1,0);glBindBufferBase(GL_UNIFORM_BUFFER,2,0);
                    glBindBuffer(GL_UNIFORM_BUFFER,0);if(ubo!=0)glDeleteBuffers(1,new int[]{ubo},0);
                    if(vao!=0)glDeleteVertexArrays(1,new int[]{vao},0);if(program!=0)glDeleteProgram(program);
                }
                eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
                if(!EGL_NO_SURFACE.equals(surface))eglDestroySurface(display,surface);
                if(!EGL_NO_CONTEXT.equals(context))eglDestroyContext(display,context);
                eglTerminate(display);eglReleaseThread();
            }
        }
        try{v.put("eventCount",trace.length());r.put("outcome",ok?"pass":"incomplete");r.put("observed",v);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
