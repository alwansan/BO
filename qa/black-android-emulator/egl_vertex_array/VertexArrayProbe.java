package org.blacklab.vertexarray;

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
import java.nio.ShortBuffer;
import java.nio.ByteBuffer;
import org.json.JSONArray;
import org.json.JSONObject;
import static android.opengl.EGL14.*;
import static android.opengl.GLES30.*;

/** Owned ES3 pbuffer and two VAOs, serial indexed draws and captured state. */
public final class VertexArrayProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.vertexarray";
    static final int SIZE=8, PIXELS=64, BYTES=256, INDEX_OFFSET=4;
    static final int ES3_BIT=0x40;
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLConfig config;
    final int[] vaos=new int[2],buffers=new int[4];
    int program=0,color=-1;
    final JSONArray trace=new JSONArray();
    final JSONObject v=new JSONObject();
    static final String[] FIELDS={"eglError","glError","eglMajor","eglMinor","clientVersion","identityVerified","configVerified","currentVerified","width","height","programLinked","vaosCreated","buffersAllocated","vertexBytesUploaded","indexBytesUploaded","vaoSetups","defaultElementBindingZero","drawStateChecks","globalBindingIndependentChecks","elementBindingChecks","capturedVertexBindingChecks","indexOffsetBytes","completeGuards","clears","indexedDraws","readCommands","firstPixelsMatched","firstHash","secondPixelsMatched","secondHash","returnPixelsMatched","returnHash","vaosDeleted","buffersDeleted","programDeleted","unbound","surfaceDestroyed","contextDestroyed","displayTerminated","threadReleased","noCurrent","eventCount"};
    static final long[] EXPECTED={12288,0,1,4,3,1,1,1,8,8,1,2,4,128,32,2,1,3,3,3,3,4,9,3,3,3,64,2120192133L,64,4125412293L,64,2983527813L,2,4,1,1,1,1,1,1,1,19};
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
    int attrib(int attr)throws Exception{int[] a={-1};glGetVertexAttribiv(0,attr,a,0);gl();return a[0];}
    int bufferSize(int target)throws Exception{int[] a={-1};glGetBufferParameteriv(target,GL_BUFFER_SIZE,a,0);gl();return a[0];}
    static FloatBuffer floats(float... data){FloatBuffer f=ByteBuffer.allocateDirect(data.length*4).order(ByteOrder.nativeOrder()).asFloatBuffer();f.put(data);f.position(0);return f;}
    static ShortBuffer shorts(short... data){ShortBuffer b=ByteBuffer.allocateDirect(data.length*2).order(ByteOrder.nativeOrder()).asShortBuffer();b.put(data);b.position(0);return b;}
    int shader(int type,String source)throws Exception{
        int s=glCreateShader(type);gl();need(s!=0);
        glShaderSource(s,source);glCompileShader(s);int[] q={0};glGetShaderiv(s,GL_COMPILE_STATUS,q,0);gl();
        need(q[0]==GL_TRUE&&glIsShader(s));gl();return s;
    }
    void setupProgram()throws Exception{
        int vs=shader(GL_VERTEX_SHADER,"#version 300 es\nlayout(location=0) in vec2 position; void main(){gl_Position=vec4(position,0.0,1.0);}");
        int fs=shader(GL_FRAGMENT_SHADER,"#version 300 es\nprecision mediump float; uniform vec4 color; out vec4 outColor; void main(){outColor=color;}");
        program=glCreateProgram();gl();need(program!=0);glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
        int[] q={0};glGetProgramiv(program,GL_LINK_STATUS,q,0);gl();need(q[0]==GL_TRUE&&glIsProgram(program));gl();
        glDeleteShader(vs);glDeleteShader(fs);gl();need(glGetAttribLocation(program,"position")==0);
        color=glGetUniformLocation(program,"color");gl();need(color>=0);put("programLinked",1);
    }
    void allocate()throws Exception{
        glGenVertexArrays(2,vaos,0);gl();glGenBuffers(4,buffers,0);gl();
        need(vaos[0]!=0&&vaos[1]!=0&&vaos[0]!=vaos[1]);
        for(int i=0;i<4;i++){need(buffers[i]!=0);for(int j=0;j<i;j++)need(buffers[i]!=buffers[j]);}
    }
    void setupVao(int i)throws Exception{
        glBindVertexArray(vaos[i]);gl();need(glIsVertexArray(vaos[i]));gl();inc("vaosCreated");
        need(query(GL_VERTEX_ARRAY_BINDING)==vaos[i]&&query(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0&&attrib(GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_FALSE);
        glBindBuffer(GL_ARRAY_BUFFER,buffers[2*i]);gl();
        FloatBuffer coords=i==0?floats(-1,-1,0,-1,-1,1,0,1, 0,-1,1,-1,0,1,1,1)
            :floats(-1,-1,1,-1,-1,0,1,0, -1,0,1,0,-1,1,1,1);
        glBufferData(GL_ARRAY_BUFFER,64,coords,GL_STATIC_DRAW);gl();
        need(glIsBuffer(buffers[2*i])&&bufferSize(GL_ARRAY_BUFFER)==64);gl();inc("buffersAllocated");put("vertexBytesUploaded",v.optLong("vertexBytesUploaded")+64);
        glVertexAttribPointer(0,2,GL_FLOAT,false,8,0);glEnableVertexAttribArray(0);gl();
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[2*i+1]);gl();
        ShortBuffer indices=i==0?shorts((short)4,(short)5,(short)0,(short)1,(short)2,(short)2,(short)1,(short)3)
            :shorts((short)0,(short)1,(short)4,(short)5,(short)6,(short)6,(short)5,(short)7);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,16,indices,GL_STATIC_DRAW);gl();
        need(glIsBuffer(buffers[2*i+1])&&bufferSize(GL_ELEMENT_ARRAY_BUFFER)==16);gl();inc("buffersAllocated");put("indexBytesUploaded",v.optLong("indexBytesUploaded")+16);
        need(query(GL_ELEMENT_ARRAY_BUFFER_BINDING)==buffers[2*i+1]&&attrib(GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==buffers[2*i]);inc("vaoSetups");
    }
    void checkState(int i,int global)throws Exception{
        need(query(GL_VERTEX_ARRAY_BINDING)==vaos[i]&&glIsVertexArray(vaos[i]));gl();
        need(query(GL_ARRAY_BUFFER_BINDING)==global&&global!=buffers[2*i]);inc("globalBindingIndependentChecks");
        need(query(GL_ELEMENT_ARRAY_BUFFER_BINDING)==buffers[2*i+1]&&bufferSize(GL_ELEMENT_ARRAY_BUFFER)==16);inc("elementBindingChecks");
        need(attrib(GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==buffers[2*i]
            &&attrib(GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib(GL_VERTEX_ATTRIB_ARRAY_SIZE)==2
            &&attrib(GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib(GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE
            &&attrib(GL_VERTEX_ATTRIB_ARRAY_STRIDE)==8&&attrib(GL_VERTEX_ATTRIB_ARRAY_DIVISOR)==0);inc("capturedVertexBindingChecks");
        inc("drawStateChecks");
    }
    void draw(int i,int global,int g,String count,String hash)throws Exception{
        checkState(i,global);
        clear(0,0,0);
        glUseProgram(program);glUniform4f(color,g==1?1f:0f,g==2?1f:0f,g==3?1f:0f,1f);gl();
        need(query(GL_CURRENT_PROGRAM)==program);complete();
        glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,INDEX_OFFSET);gl();inc("indexedDraws");put("indexOffsetBytes",INDEX_OFFSET);
        need(query(GL_PIXEL_PACK_BUFFER_BINDING)==0&&query(GL_PACK_ALIGNMENT)==1&&query(GL_PACK_ROW_LENGTH)==0
            &&query(GL_PACK_SKIP_PIXELS)==0&&query(GL_PACK_SKIP_ROWS)==0&&query(GL_READ_BUFFER)==GL_BACK);
        complete();ByteBuffer b=ByteBuffer.allocateDirect(BYTES);glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,b);gl();inc("readCommands");
        long h=2166136261L;int matches=0;
        for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
            boolean hit=g==2?y>=4:x<4,exact=true;
            for(int c=0;c<4;c++){
                int val=b.get(4*(y*SIZE+x)+c)&255,want=c==3||(hit&&c==g-1)?255:0;
                if(val!=want)exact=false;h=((h^val)*16777619L)&0xffffffffL;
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
        setupProgram();mark(4);allocate();mark(5);
        setupVao(0);mark(6);setupVao(1);mark(7);
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);gl();
        need(query(GL_VERTEX_ARRAY_BINDING)==0&&query(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0);put("defaultElementBindingZero",1);mark(8);
        glBindVertexArray(vaos[0]);glBindBuffer(GL_ARRAY_BUFFER,buffers[2]);gl();mark(9);
        draw(0,buffers[2],1,"firstPixelsMatched","firstHash");mark(10);
        glBindVertexArray(vaos[1]);glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);gl();mark(11);
        draw(1,buffers[0],2,"secondPixelsMatched","secondHash");mark(12);
        glBindVertexArray(vaos[0]);glBindBuffer(GL_ARRAY_BUFFER,0);gl();mark(13);
        draw(0,0,3,"returnPixelsMatched","returnHash");mark(14);
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glUseProgram(0);gl();
        need(query(GL_VERTEX_ARRAY_BINDING)==0&&query(GL_ELEMENT_ARRAY_BUFFER_BINDING)==0&&query(GL_CURRENT_PROGRAM)==0);
        glDeleteVertexArrays(2,vaos,0);gl();for(int a:vaos){need(!glIsVertexArray(a));gl();inc("vaosDeleted");}
        glDeleteBuffers(4,buffers,0);gl();for(int b:buffers){need(!glIsBuffer(b));gl();inc("buffersDeleted");}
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
                need(FIELDS[i].equals("eglMinor")?(actual==4||actual==5):actual==EXPECTED[i]);
            }ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        finally{
            if(!EGL_NO_DISPLAY.equals(display)){
                if(context.equals(eglGetCurrentContext())){
                    glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glUseProgram(0);
                    glDeleteVertexArrays(2,vaos,0);glDeleteBuffers(4,buffers,0);if(program!=0)glDeleteProgram(program);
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
