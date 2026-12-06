package org.blacklab.pixelpack;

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
import java.nio.Buffer;
import java.nio.ByteBuffer;
import org.json.JSONArray;
import org.json.JSONObject;
import static android.opengl.EGL14.*;
import static android.opengl.GLES30.*;

/** Owned ES3 pbuffer and one pixel-pack buffer, with bounded serial fence/map epochs. */
public final class PixelPackProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.pixelpack";
    static final int SIZE=8, PIXELS=64, BYTES=256, TOTAL=640, A=32, B=320;
    static final int SENTINEL=0xa5, ES3_BIT=0x40;
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLConfig config;
    int pbo=0;long fence=0;boolean mapped=false;
    final JSONArray trace=new JSONArray();
    final JSONObject v=new JSONObject();
    static final String[] FIELDS={"eglError","glError","eglMajor","eglMinor","clientVersion","identityVerified","configVerified","currentVerified","width","height","bufferBytes","offsetA","offsetB","pixelBytes","buffersAllocated","storesInitialized","completeGuards","clears","readCommands","fencesCreated","fencesSignaled","fencesDeleted","maps","unmaps","firstPixelsMatched","firstHash","secondPixelsMatched","secondHash","firstPreservedPixels","firstPreservedHash","firstGuardsMatched","secondGuardsMatched","bufferDeleted","unbound","surfaceDestroyed","contextDestroyed","displayTerminated","threadReleased","noCurrent","eventCount"};
    static final long[] EXPECTED={12288,0,1,4,3,1,1,1,8,8,640,32,320,256,1,1,6,4,2,2,2,2,2,2,64,518825605L,64,3605143557L,64,518825605L,384,128,1,1,1,1,1,1,1,19};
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
    int bufferParam(int attr)throws Exception{int[] a={-1};glGetBufferParameteriv(GL_PIXEL_PACK_BUFFER,attr,a,0);gl();return a[0];}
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
    void palette(int g)throws Exception{
        glDisable(GL_SCISSOR_TEST);gl();if(g==1)clear(0,1,0);else clear(1,1,1);
        glEnable(GL_SCISSOR_TEST);if(g==1)glScissor(0,0,4,SIZE);else glScissor(0,0,SIZE,4);gl();
        if(g==1)clear(1,0,0);else clear(0,0,1);
        glDisable(GL_SCISSOR_TEST);gl();
    }
    void binding(boolean wantMapped)throws Exception{
        need(query(GL_PIXEL_PACK_BUFFER_BINDING)==pbo&&bufferParam(GL_BUFFER_SIZE)==TOTAL
            &&bufferParam(GL_BUFFER_MAPPED)==(wantMapped?GL_TRUE:GL_FALSE));
    }
    void enqueue(int offset)throws Exception{
        binding(false);complete();
        need(query(GL_PACK_ALIGNMENT)==1&&query(GL_PACK_ROW_LENGTH)==0&&query(GL_PACK_SKIP_ROWS)==0
            &&query(GL_PACK_SKIP_PIXELS)==0&&query(GL_READ_BUFFER)==GL_BACK);
        glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,offset);gl();inc("readCommands");
        fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);gl();need(fence!=0&&glIsSync(fence));gl();inc("fencesCreated");
    }
    void waitFence()throws Exception{
        need(fence!=0);int result=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,2000000000L);gl();
        need(result==GL_ALREADY_SIGNALED||result==GL_CONDITION_SATISFIED);inc("fencesSignaled");
    }
    void retireFence()throws Exception{glDeleteSync(fence);gl();fence=0;inc("fencesDeleted");}
    static int component(int g,int x,int y,int c){
        if(c==3)return 255;
        if(g==1)return (x<4?c==0:c==1)?255:0;
        return y<4?(c==2?255:0):255;
    }
    void verifyPixels(ByteBuffer b,int start,int generation,String count,String hash)throws Exception{
        long h=2166136261L;int matches=0;
        for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
            boolean exact=true;
            for(int c=0;c<4;c++){
                int i=start+4*(y*SIZE+x)+c,val=b.get(i)&255;
                if(val!=component(generation,x,y,c))exact=false;
                h=((h^val)*16777619L)&0xffffffffL;
            }
            if(exact)matches++;
        }
        put(count,matches);put(hash,h);need(matches==PIXELS);
    }
    void observe(boolean second)throws Exception{
        binding(false);Buffer result=glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,TOTAL,GL_MAP_READ_BIT);
        mapped=result!=null;gl();need(result instanceof ByteBuffer);
        ByteBuffer b=(ByteBuffer)result;need(b.isDirect()&&b.capacity()==TOTAL);binding(true);inc("maps");
        try{
            verifyPixels(b,A,1,second?"firstPreservedPixels":"firstPixelsMatched",second?"firstPreservedHash":"firstHash");
            if(second)verifyPixels(b,B,2,"secondPixelsMatched","secondHash");
            int guards=0;
            for(int i=0;i<TOTAL;i++){
                if(i>=A&&i<A+BYTES)continue;
                if(second&&i>=B&&i<B+BYTES)continue;
                if((b.get(i)&255)==SENTINEL)guards++;
            }
            put(second?"secondGuardsMatched":"firstGuardsMatched",guards);need(guards==(second?TOTAL-2*BYTES:TOTAL-BYTES));
        }finally{
            boolean ok=glUnmapBuffer(GL_PIXEL_PACK_BUFFER);mapped=false;gl();need(ok);inc("unmaps");binding(false);
        }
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
        glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glColorMask(true,true,true,true);glReadBuffer(GL_BACK);
        glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);gl();
        glGenBuffers(1,q,0);gl();pbo=q[0];need(pbo!=0);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);gl();
        need(glIsBuffer(pbo));gl();inc("buffersAllocated");
        ByteBuffer init=ByteBuffer.allocateDirect(TOTAL);for(int i=0;i<TOTAL;i++)init.put(i,(byte)SENTINEL);
        glBufferData(GL_PIXEL_PACK_BUFFER,TOTAL,init,GL_STREAM_READ);gl();binding(false);inc("storesInitialized");
        put("bufferBytes",TOTAL);put("offsetA",A);put("offsetB",B);put("pixelBytes",BYTES);mark(4);
        palette(1);mark(5);enqueue(A);mark(6);waitFence();mark(7);observe(false);mark(8);retireFence();mark(9);
        palette(2);mark(10);enqueue(B);mark(11);waitFence();mark(12);observe(true);mark(13);retireFence();mark(14);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);gl();need(query(GL_PIXEL_PACK_BUFFER_BINDING)==0);
        glDeleteBuffers(1,new int[]{pbo},0);gl();need(!glIsBuffer(pbo));gl();pbo=0;put("bufferDeleted",1);mark(15);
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
                    if(mapped)glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
                    if(fence!=0)glDeleteSync(fence);
                    if(pbo!=0){glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glDeleteBuffers(1,new int[]{pbo},0);}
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
