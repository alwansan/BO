package org.blacklab.windowprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.app.UiAutomation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Rect;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.os.Build;
import android.os.Bundle;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;
import static android.opengl.EGL14.*;
import static android.opengl.GLES20.*;

/** One retained context, program, texture and VBO; two distinct window surfaces. */
public final class WindowProbe extends Instrumentation {
    static WindowProbe owner;
    static final String PACKAGE="org.blacklab.windowprobe";
    static final int[][] PALETTE={{255,0,0},{0,255,0},{0,0,255},{0,0,0}};
    static final String VS="attribute vec2 position;attribute vec2 uv;varying mediump vec2 t;"
        +"void main(){gl_Position=vec4(position,0.,1.);t=uv;}";
    static final String FS="precision mediump float;varying mediump vec2 t;uniform sampler2D tex;uniform float inv;"
        +"void main(){vec4 c=texture2D(tex,t);gl_FragColor=vec4(mix(c.rgb,vec3(1.)-c.rgb,inv),1.);}";
    final JSONArray trace=new JSONArray(),phases=new JSONArray();
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLConfig config;
    WindowActivity activity;
    WindowActivity.Slot activeSlot,firstSlot,secondSlot;
    boolean identity,mainOnly=true,displayInitialized,configVerified,contextCreated,resourcesCreated,
        retainedResources,distinctViews,contextDestroyed,displayTerminated,threadReleased,finalNoCurrent;
    int eglError=EGL_SUCCESS,glError=GL_NO_ERROR,contextCreations,uploads,programCreations,bufferCreations,unexpectedDestroys;
    int program,texture,vbo,position,uv,texUniform,invertUniform,clientVersion;
    @Override public void onCreate(Bundle b){super.onCreate(b);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    void event(String s){if(Looper.myLooper()!=Looper.getMainLooper())mainOnly=false;trace.put(s);}
    interface Work{void run()throws Exception;}
    void main(Work work)throws Exception{
        AtomicReference<Exception> failure=new AtomicReference<>();
        runOnMainSync(()->{try{work.run();}catch(Exception e){failure.set(e);}});
        if(failure.get()!=null)throw failure.get();
    }
    boolean owned(){
        Context c=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(c.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==c.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    void egl(boolean ok){int e=eglGetError();if(e!=EGL_SUCCESS)eglError=e;need(ok&&e==EGL_SUCCESS);}
    void gl(){int e=glGetError();if(e!=GL_NO_ERROR)glError=e;need(e==GL_NO_ERROR);}
    static boolean noCurrent(){return EGL_NO_CONTEXT.equals(eglGetCurrentContext())
        &&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_DRAW))&&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_READ))
        &&EGL_NO_DISPLAY.equals(eglGetCurrentDisplay());}
    int attr(int key){int[] v={-1};egl(eglGetConfigAttrib(display,config,key,v,0));return v[0];}
    void init(){
        egl(noCurrent());display=eglGetDisplay(EGL_DEFAULT_DISPLAY);egl(!EGL_NO_DISPLAY.equals(display));
        int[] version=new int[2];egl(eglInitialize(display,version,0,version,1));displayInitialized=true;
        egl(eglBindAPI(EGL_OPENGL_ES_API));
        int[] attrs={EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,
            EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SAMPLE_BUFFERS,0,EGL_NONE};
        int[] count={0};egl(eglChooseConfig(display,attrs,0,null,0,0,count,0));
        need(count[0]>0&&count[0]<=4096);
        EGLConfig[] choices=new EGLConfig[count[0]];
        egl(eglChooseConfig(display,attrs,0,choices,0,choices.length,count,0));
        need(count[0]>0&&count[0]<=choices.length);
        for(int i=0;i<count[0];i++){
            config=choices[i];need(config!=null);
            if(attr(EGL_RED_SIZE)==8&&attr(EGL_GREEN_SIZE)==8&&attr(EGL_BLUE_SIZE)==8&&attr(EGL_ALPHA_SIZE)==8
                &&(attr(EGL_SURFACE_TYPE)&EGL_WINDOW_BIT)!=0&&(attr(EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES2_BIT)!=0
                &&attr(EGL_SAMPLE_BUFFERS)==0&&attr(EGL_NATIVE_VISUAL_ID)==android.graphics.PixelFormat.RGBA_8888){
                configVerified=true;break;
            }
        }
        need(configVerified);
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,new int[]{EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE},0);
        egl(context!=null&&!EGL_NO_CONTEXT.equals(context));contextCreated=true;contextCreations++;
        int[] v={-1};egl(eglQueryContext(display,context,EGL_CONTEXT_CLIENT_VERSION,v,0));clientVersion=v[0];
        need(clientVersion==2||clientVersion==3);event("context_created");
    }
    int shader(int type,String source){
        int s=glCreateShader(type);gl();need(s!=0);glShaderSource(s,source);glCompileShader(s);
        int[] v={0};glGetShaderiv(s,GL_COMPILE_STATUS,v,0);gl();need(v[0]==GL_TRUE);return s;
    }
    void createResources(){
        int vs=shader(GL_VERTEX_SHADER,VS),fs=shader(GL_FRAGMENT_SHADER,FS);
        program=glCreateProgram();gl();need(program!=0);glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
        int[] v={0};glGetProgramiv(program,GL_LINK_STATUS,v,0);gl();need(v[0]==GL_TRUE&&glIsProgram(program));gl();programCreations++;
        glDeleteShader(vs);glDeleteShader(fs);
        position=glGetAttribLocation(program,"position");uv=glGetAttribLocation(program,"uv");
        texUniform=glGetUniformLocation(program,"tex");invertUniform=glGetUniformLocation(program,"inv");gl();
        need(position>=0&&uv>=0&&position!=uv&&texUniform>=0&&invertUniform>=0);
        glGenTextures(1,v,0);gl();texture=v[0];need(texture!=0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        ByteBuffer pixels=ByteBuffer.allocateDirect(16);
        for(int[] c:PALETTE){for(int x:c)pixels.put((byte)x);pixels.put((byte)255);}
        pixels.position(0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gl();uploads++;
        FloatBuffer points=ByteBuffer.allocateDirect(64).order(ByteOrder.nativeOrder()).asFloatBuffer();
        points.put(new float[]{-1,-1,0,0,1,-1,1,0,-1,1,0,1,1,1,1,1});points.position(0);
        glGenBuffers(1,v,0);gl();vbo=v[0];need(vbo!=0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,64,points,GL_STATIC_DRAW);gl();bufferCreations++;
        resourcesCreated=objectsLive();need(resourcesCreated);event("resources_created");
    }
    boolean objectsLive(){boolean b=glIsProgram(program)&&glIsTexture(texture)&&glIsBuffer(vbo);gl();return b;}
    boolean current(){return context.equals(eglGetCurrentContext())&&display.equals(eglGetCurrentDisplay())
        &&surface.equals(eglGetCurrentSurface(EGL_READ))&&surface.equals(eglGetCurrentSurface(EGL_DRAW));}
    static int expected(int gen,int q,int channel){int c=PALETTE[q][channel];return gen==1?c:255-c;}
    void render(WindowActivity.Slot s,JSONObject p)throws Exception{
        need(s.ready()&&activeSlot==null&&noCurrent());activeSlot=s;
        surface=eglCreateWindowSurface(display,config,s.view.getHolder().getSurface(),new int[]{EGL_NONE},0);
        egl(surface!=null&&!EGL_NO_SURFACE.equals(surface));event("egl_surface_"+s.generation);
        egl(eglMakeCurrent(display,surface,surface,context));egl(current());
        int[] v={0};egl(eglQuerySurface(display,surface,EGL_WIDTH,v,0));int w=v[0];
        egl(eglQuerySurface(display,surface,EGL_HEIGHT,v,0));int h=v[0];
        need(w==s.width&&h==s.height);p.put("width",w);p.put("height",h);p.put("currentVerified",true);
        if(s.generation==1)createResources();
        else {retainedResources=objectsLive()&&uploads==1&&programCreations==1&&bufferCreations==1&&contextCreations==1;
            need(retainedResources);event("resources_retained");}
        glBindFramebuffer(GL_FRAMEBUFFER,0);need(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        glViewport(0,0,w,h);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(true,true,true,true);
        glUseProgram(program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glUniform1i(texUniform,0);glUniform1f(invertUniform,s.generation-1);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glEnableVertexAttribArray(position);glEnableVertexAttribArray(uv);
        glVertexAttribPointer(position,2,GL_FLOAT,false,16,0);glVertexAttribPointer(uv,2,GL_FLOAT,false,16,8);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);glFinish();gl();
        ByteBuffer pixel=ByteBuffer.allocateDirect(4);int matches=0,other=0;
        for(int q=0;q<4;q++)for(int dx:new int[]{-5,0,5})for(int dy:new int[]{-5,0,5}){
            int x=w*((q%2==0?25:75)+dx)/100,y=h*((q/2==0?25:75)+dy)/100;
            pixel.position(0);glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gl();
            boolean good=(pixel.get(3)&255)==255,old=good;
            for(int k=0;k<3;k++){int a=pixel.get(k)&255;good&=a==expected(s.generation,q,k);old&=a==expected(3-s.generation,q,k);}
            if(good)matches++;if(old)other++;
        }
        p.put("glMatchPoints",matches);p.put("glOtherPalettePoints",other);
        need(matches==36&&other==0&&objectsLive());
        event("readback_"+s.generation);egl(eglSwapBuffers(display,surface));p.put("swapReturned",true);
        event("swap_"+s.generation);
        egl(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));egl(noCurrent());
        p.put("noCurrentAfterSwap",true);event("unbind_"+s.generation);
    }
    void retire(WindowActivity.Slot s)throws Exception{
        need(activeSlot==s&&s.destroyed==0&&noCurrent());
        egl(eglDestroySurface(display,surface));surface=EGL_NO_SURFACE;activeSlot=null;event("egl_destroy_"+s.generation);
    }
    void surfaceGoingAway(WindowActivity.Slot s){
        if(activeSlot==s){
            unexpectedDestroys++;
            // Emergency retirement before returning from an unexpected destruction callback.
            try{egl(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
                egl(eglDestroySurface(display,surface));surface=EGL_NO_SURFACE;activeSlot=null;}catch(Exception ignored){}
        }
    }
    Rect rect(WindowActivity.Slot s)throws Exception{
        AtomicReference<Rect> result=new AtomicReference<>();
        main(()->{need(unexpectedDestroys==0&&s.ready()&&activeSlot==s&&noCurrent());
            int[] xy=new int[2];s.view.getLocationOnScreen(xy);
            result.set(new Rect(xy[0],xy[1],xy[0]+s.width,xy[1]+s.height));});
        return result.get();
    }
    boolean sample(UiAutomation ui,WindowActivity.Slot s,JSONObject p)throws Exception{
        Rect r=rect(s);long deadline=SystemClock.elapsedRealtime()+15000;
        for(int attempt=1;attempt<=12&&SystemClock.elapsedRealtime()<deadline;attempt++){
            need(r.equals(rect(s)));p.put("displaySamples",attempt);Bitmap shot=ui.takeScreenshot();
            if(shot!=null){Bitmap b=shot;try{
                if(shot.getConfig()==Bitmap.Config.HARDWARE)b=shot.copy(Bitmap.Config.ARGB_8888,false);
                if(b!=null&&r.left>=0&&r.top>=0&&r.right<=b.getWidth()&&r.bottom<=b.getHeight()){
                    int good=0,other=0;
                    for(int q=0;q<4;q++)for(int dx:new int[]{-5,0,5})for(int dy:new int[]{-5,0,5}){
                        // GL texture/readback has lower-left origin; composed display has upper-left origin.
                        int x=r.left+r.width()*((q%2==0?25:75)+dx)/100;
                        int y=r.top+r.height()*((q/2==0?75:25)+dy)/100;
                        int rgb=b.getPixel(x,y);boolean match=true,prior=true;
                        for(int k=0;k<3;k++){int c=(rgb>>(16-8*k))&255;
                            match&=Math.abs(c-expected(s.generation,q,k))<=4;prior&=Math.abs(c-expected(3-s.generation,q,k))<=4;}
                        if(match)good++;if(prior)other++;
                    }
                    p.put("displayMatchPoints",good);p.put("displayOtherPalettePoints",other);
                    if(good==36&&other==0&&r.equals(rect(s))){p.put("displayVerified",true);
                        main(()->event("display_"+s.generation));return true;}
                }
            }finally{if(b!=null&&b!=shot)b.recycle();shot.recycle();}}
            SystemClock.sleep(250);
        }
        return false;
    }
    void waitFor(WindowActivity.Slot s,boolean destroyed)throws Exception{
        long end=SystemClock.elapsedRealtime()+12000;
        do{boolean[] ok={false};main(()->{need(unexpectedDestroys==0&&s.created<=1&&s.destroyed<=1);
            ok[0]=destroyed?s.destroyed==1:s.ready();});if(ok[0])return;SystemClock.sleep(100);
        }while(SystemClock.elapsedRealtime()<end);throw new IllegalStateException();
    }
    void phase(UiAutomation ui,WindowActivity.Slot s)throws Exception{
        JSONObject p=new JSONObject();p.put("generation",s.generation);phases.put(p);
        waitFor(s,false);main(()->render(s,p));need(sample(ui,s,p));
        main(()->{need(s.ready());retire(s);p.put("eglSurfaceDestroyed",true);activity.remove(s);});
        waitFor(s,true);main(()->{p.put("created",s.created);p.put("destroyed",s.destroyed);
            p.put("changed",s.changed);need(WindowActivity.current==activity&&WindowActivity.creations==1);
            event("retired_"+s.generation);});
    }
    void cleanup()throws Exception{
        main(()->{
            if(displayInitialized){
                egl(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
                if(!EGL_NO_SURFACE.equals(surface)){egl(eglDestroySurface(display,surface));surface=EGL_NO_SURFACE;activeSlot=null;}
                if(!EGL_NO_CONTEXT.equals(context)){egl(eglDestroyContext(display,context));context=EGL_NO_CONTEXT;contextDestroyed=true;event("context_destroyed");}
                egl(eglTerminate(display));displayInitialized=false;displayTerminated=true;event("display_terminated");
                egl(eglReleaseThread());threadReleased=true;event("thread_released");
                finalNoCurrent=noCurrent();need(finalNoCurrent);event("no_current");
            }
            if(activity!=null&&!activity.isFinishing())activity.finish();
        });
    }
    @Override public void onStart(){
        owner=this;boolean complete=false;JSONObject r=new JSONObject();
        try{
            identity=owned();need(identity);main(()->{event("identity");init();});
            activity=(WindowActivity)startActivitySync(new Intent(getTargetContext(),WindowActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            UiAutomation ui=getUiAutomation();need(activity!=null&&ui!=null);
            main(()->firstSlot=activity.add(1));phase(ui,firstSlot);
            main(()->{secondSlot=activity.add(2);distinctViews=firstSlot.view!=secondSlot.view&&firstSlot.destroyed==1;need(distinctViews);});
            phase(ui,secondSlot);complete=true;
        }catch(Exception e){complete=false;}
        finally{try{cleanup();}catch(Exception e){complete=false;}}
        boolean ok=complete&&identity&&mainOnly&&configVerified&&contextCreated&&resourcesCreated&&retainedResources&&distinctViews
            &&contextDestroyed&&displayTerminated&&threadReleased&&finalNoCurrent&&unexpectedDestroys==0&&contextCreations==1
            &&uploads==1&&programCreations==1&&bufferCreations==1&&eglError==EGL_SUCCESS&&glError==GL_NO_ERROR;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("mainOnly",mainOnly);
            r.put("configVerified",configVerified);r.put("contextCreated",contextCreated);r.put("resourcesCreated",resourcesCreated);
            r.put("retainedResources",retainedResources);r.put("distinctViews",distinctViews);r.put("contextDestroyed",contextDestroyed);
            r.put("displayTerminated",displayTerminated);r.put("threadReleased",threadReleased);r.put("finalNoCurrent",finalNoCurrent);
            r.put("clientVersion",clientVersion);r.put("contextCreations",contextCreations);r.put("uploads",uploads);
            r.put("programCreations",programCreations);r.put("bufferCreations",bufferCreations);r.put("unexpectedDestroys",unexpectedDestroys);
            r.put("eglError",eglError);r.put("glError",glError);r.put("activityCreations",WindowActivity.creations);
            r.put("trace",trace);r.put("phases",phases);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
