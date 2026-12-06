package org.blacklab.depthcomplete;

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
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.security.MessageDigest;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import org.json.JSONArray;
import org.json.JSONObject;
import static android.opengl.EGL14.*;
import static android.opengl.GLES20.*;

/** Complete-target-only depth and render-to-texture diagnostic. No invalid GL command. */
public final class CompleteDepthProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.depthcomplete";
    static final int SIZE=32;
    static final int[][] COLORS={{255,0,0,255},{0,255,0,255},{0,0,255,255}};
    static final String SOLID_VS="attribute vec2 position; uniform vec3 transform;"
        +"void main(){gl_Position=vec4(position.x*transform.x+transform.y,position.y,transform.z,1.0);}";
    static final String SOLID_FS="precision mediump float; uniform vec4 color; void main(){gl_FragColor=color;}";
    static final String SAMPLE_VS="attribute vec2 position; attribute vec2 uv; varying mediump vec2 t;"
        +"void main(){gl_Position=vec4(position,0.0,1.0);t=uv;}";
    static final String SAMPLE_FS="precision mediump float; varying mediump vec2 t; uniform sampler2D image;"
        +"void main(){gl_FragColor=texture2D(image,t);}";
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLConfig config;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    int fbo,texture,depth,solid,sample,vbo,solidDraws,sampleDraws,depthClears;
    final JSONArray trace=new JSONArray(),draws=new JSONArray(),guards=new JSONArray();
    int clientVersion;

    @Override public void onCreate(Bundle b){super.onCreate(b);start();}
    static void require(boolean ok){if(!ok)throw new IllegalStateException();}
    static void egl(JSONObject r,boolean ok)throws Exception{
        int error=eglGetError();if(error!=EGL_SUCCESS)r.put("eglError",error);
        require(ok&&error==EGL_SUCCESS);
    }
    static void gl(JSONObject r)throws Exception{
        int error=glGetError();if(error!=GL_NO_ERROR)r.put("glError",error);
        require(error==GL_NO_ERROR);
    }
    static boolean noCurrent(){
        return EGL_NO_CONTEXT.equals(eglGetCurrentContext())
            &&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_DRAW))
            &&EGL_NO_SURFACE.equals(eglGetCurrentSurface(EGL_READ))
            &&EGL_NO_DISPLAY.equals(eglGetCurrentDisplay());
    }
    int configValue(JSONObject r,int attribute)throws Exception{
        int[] v={-1};egl(r,eglGetConfigAttrib(display,config,attribute,v,0));return v[0];
    }
    static FloatBuffer floats(float... values){
        FloatBuffer b=ByteBuffer.allocateDirect(values.length*4).order(ByteOrder.nativeOrder()).asFloatBuffer();
        b.put(values);b.position(0);return b;
    }
    static int shader(JSONObject r,int type,String source)throws Exception{
        int s=glCreateShader(type);gl(r);require(s!=0);
        glShaderSource(s,source);glCompileShader(s);
        int[] status={0};glGetShaderiv(s,GL_COMPILE_STATUS,status,0);gl(r);
        require(status[0]==GL_TRUE&&glIsShader(s));gl(r);return s;
    }
    static String digest(byte[] data)throws Exception{
        byte[] h=MessageDigest.getInstance("SHA-256").digest(data);
        char[] hex="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=hex[(h[i]&255)>>4];out[2*i+1]=hex[h[i]&15];}
        return new String(out);
    }
    static boolean pixel(byte[] data,int offset,int[] color){
        for(int i=0;i<4;i++)if((data[offset+i]&255)!=color[i])return false;return true;
    }

    void event(String e){trace.put(e);}

    int makeProgram(JSONObject r,String vertex,String fragment)throws Exception{
        int vs=shader(r,GL_VERTEX_SHADER,vertex),fs=shader(r,GL_FRAGMENT_SHADER,fragment);
        int p=glCreateProgram();gl(r);require(p>0);
        glAttachShader(p,vs);glAttachShader(p,fs);glLinkProgram(p);
        int[] status={0};glGetProgramiv(p,GL_LINK_STATUS,status,0);gl(r);
        require(status[0]==GL_TRUE&&glIsProgram(p));glDeleteShader(vs);glDeleteShader(fs);gl(r);
        return p;
    }
    int status(JSONObject r)throws Exception{
        int s=glCheckFramebufferStatus(GL_FRAMEBUFFER);gl(r);return s;
    }
    void requireComplete(JSONObject r,int target,String label)throws Exception{
        int[] actual={-1};glGetIntegerv(GL_FRAMEBUFFER_BINDING,actual,0);gl(r);
        require(actual[0]==target&&status(r)==GL_FRAMEBUFFER_COMPLETE);
        // GL_FRAMEBUFFER binds both targets; additionally check read binding in ES3.
        if(clientVersion>=3){
            glGetIntegerv(android.opengl.GLES30.GL_READ_FRAMEBUFFER_BINDING,actual,0);gl(r);
            require(actual[0]==target);
            int readStatus=glCheckFramebufferStatus(android.opengl.GLES30.GL_READ_FRAMEBUFFER);gl(r);
            require(readStatus==GL_FRAMEBUFFER_COMPLETE);
        }
        JSONObject g=new JSONObject();g.put("operation",label);
        g.put("target",target==0?"default":"offscreen");g.put("complete",true);
        guards.put(g);
    }
    int attachment(JSONObject r,int point,int parameter)throws Exception{
        int[] v={-1};glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,point,parameter,v,0);gl(r);return v[0];
    }
    void setupTargets(JSONObject r)throws Exception{
        int[] v={0};glGenFramebuffers(1,v,0);fbo=v[0];require(fbo>0);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);gl(r);
        int s=status(r);r.put("emptyStatus",s);require(s==GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);
        event("empty_fbo_incomplete");
        // No clear, draw or read may target the empty FBO. Attach resources first.
        event("empty_target_not_rendered");
        glGenTextures(1,v,0);texture=v[0];require(texture>0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SIZE,SIZE,0,GL_RGBA,GL_UNSIGNED_BYTE,(java.nio.Buffer)null);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
        glBindTexture(GL_TEXTURE_2D,0);
        glGenRenderbuffers(1,v,0);depth=v[0];require(depth>0);
        glBindRenderbuffer(GL_RENDERBUFFER,depth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,SIZE,SIZE);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_DEPTH_SIZE,v,0);gl(r);
        r.put("depthBits",v[0]);require(v[0]>=16&&v[0]<=32);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,v,0);gl(r);require(v[0]==SIZE);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,v,0);gl(r);require(v[0]==SIZE);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);gl(r);
        s=status(r);r.put("completeStatus",s);require(s==GL_FRAMEBUFFER_COMPLETE);
        require(attachment(r,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE
            &&attachment(r,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==texture
            &&attachment(r,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER
            &&attachment(r,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==depth);
        glGetIntegerv(GL_DEPTH_BITS,v,0);gl(r);r.put("framebufferDepthBits",v[0]);
        require(v[0]>=16&&v[0]<=32);event("attachments_verified");
        glBindRenderbuffer(GL_RENDERBUFFER,0);gl(r);
    }
    void setupPrograms(JSONObject r)throws Exception{
        solid=makeProgram(r,SOLID_VS,SOLID_FS);sample=makeProgram(r,SAMPLE_VS,SAMPLE_FS);
        require(solid!=sample);
        int[] v={0};glGenBuffers(1,v,0);vbo=v[0];require(vbo>0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,64,floats(-1,-1,0,0,1,-1,1,0,-1,1,0,1,1,1,1,1),GL_STATIC_DRAW);
        gl(r);require(glIsBuffer(vbo));gl(r);event("programs_ready");
    }
    void rasterState(JSONObject r)throws Exception{
        glViewport(0,0,SIZE,SIZE);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
        glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(true,true,true,true);
        glDepthMask(true);glDepthRangef(0f,1f);glDepthFunc(GL_LESS);glClearDepthf(1f);gl(r);
    }
    void solidRect(JSONObject r,String label,boolean left,float z,int color)throws Exception{
        glUseProgram(solid);int pos=glGetAttribLocation(solid,"position"),tr=glGetUniformLocation(solid,"transform");
        int col=glGetUniformLocation(solid,"color");gl(r);require(pos>=0&&tr>=0&&col>=0);
        glUniform3f(tr,left?.5f:1f,left?-.5f:0f,z);
        int[] c=COLORS[color];glUniform4f(col,c[0]/255f,c[1]/255f,c[2]/255f,1f);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glEnableVertexAttribArray(pos);glVertexAttribPointer(pos,2,GL_FLOAT,false,16,0);
        requireComplete(r,fbo,label);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(pos);glFinish();gl(r);solidDraws++;
    }
    void read(JSONObject r,String label,int pattern,int target)throws Exception{
        ByteBuffer buffer=ByteBuffer.allocateDirect(SIZE*SIZE*4);glPixelStorei(GL_PACK_ALIGNMENT,1);
        requireComplete(r,target,"read_"+label);glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,buffer);gl(r);
        byte[] bytes=new byte[SIZE*SIZE*4];buffer.position(0);buffer.get(bytes);
        int red=0,green=0,blue=0,other=0,spatial=0;
        for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
            int off=4*(y*SIZE+x);
            if(pixel(bytes,off,COLORS[0]))red++;else if(pixel(bytes,off,COLORS[1]))green++;
            else if(pixel(bytes,off,COLORS[2]))blue++;else other++;
            int expected=pattern==1?1:pattern==2?(x<16?0:1):2;
            if(pixel(bytes,off,COLORS[expected]))spatial++;
        }
        JSONObject d=new JSONObject();d.put("label",label);d.put("pattern",pattern);d.put("red",red);d.put("green",green);
        d.put("blue",blue);d.put("other",other);d.put("spatialMatches",spatial);d.put("sha256",digest(bytes));draws.put(d);
        require(other==0&&spatial==1024&&red==(pattern==2?512:0)&&green==(pattern==1?1024:pattern==2?512:0)
            &&blue==(pattern==3?1024:0));event("draw_"+label);
    }
    void clearBoth(JSONObject r,String label)throws Exception{
        glClearColor(0f,0f,0f,1f);requireComplete(r,fbo,label);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl(r);depthClears++;
    }
    void sampleToDefault(JSONObject r,String label,int pattern)throws Exception{
        glBindFramebuffer(GL_FRAMEBUFFER,0);require(status(r)==GL_FRAMEBUFFER_COMPLETE);
        glDisable(GL_DEPTH_TEST);glClearColor(.25f,.25f,.25f,1f);requireComplete(r,0,"clear_"+label);glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(sample);int p=glGetAttribLocation(sample,"position"),uv=glGetAttribLocation(sample,"uv");
        int u=glGetUniformLocation(sample,"image");gl(r);require(p>=0&&uv>=0&&p!=uv&&u>=0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glUniform1i(u,0);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glEnableVertexAttribArray(p);glEnableVertexAttribArray(uv);
        glVertexAttribPointer(p,2,GL_FLOAT,false,16,0);glVertexAttribPointer(uv,2,GL_FLOAT,false,16,8);
        requireComplete(r,0,"sample_"+label);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(p);glDisableVertexAttribArray(uv);
        glFinish();gl(r);sampleDraws++;read(r,label,pattern,0);
        glBindTexture(GL_TEXTURE_2D,0);gl(r);
    }
    void execute(JSONObject r)throws Exception{
        Context ctx=getTargetContext();int uid=Process.myUid();
        require(PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine));
        event("identity");egl(r,noCurrent());
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);egl(r,display!=null&&!EGL_NO_DISPLAY.equals(display));
        int[] major={-1},minor={-1};egl(r,eglInitialize(display,major,0,minor,0));
        require(major[0]==1&&minor[0]>=4&&minor[0]<=5);r.put("eglMajor",major[0]);r.put("eglMinor",minor[0]);
        egl(r,eglBindAPI(EGL_OPENGL_ES_API));egl(r,eglQueryAPI()==EGL_OPENGL_ES_API);
        EGLConfig[] configs=new EGLConfig[1];int[] count={0};
        egl(r,eglChooseConfig(display,new int[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_SAMPLE_BUFFERS,0,EGL_NONE},
            0,configs,0,1,count,0));require(count[0]>=1&&configs[0]!=null);config=configs[0];
        for(int key:new int[]{EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE})require(configValue(r,key)==8);
        require(configValue(r,EGL_SAMPLE_BUFFERS)==0&&(configValue(r,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0
            &&(configValue(r,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES2_BIT)!=0);event("config_verified");
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,new int[]{EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE},0);
        egl(r,context!=null&&!EGL_NO_CONTEXT.equals(context));
        surface=eglCreatePbufferSurface(display,config,new int[]{EGL_WIDTH,SIZE,EGL_HEIGHT,SIZE,EGL_NONE},0);
        egl(r,surface!=null&&!EGL_NO_SURFACE.equals(surface));egl(r,eglMakeCurrent(display,surface,surface,context));
        egl(r,context.equals(eglGetCurrentContext())&&display.equals(eglGetCurrentDisplay())
            &&surface.equals(eglGetCurrentSurface(EGL_DRAW))&&surface.equals(eglGetCurrentSurface(EGL_READ)));
        int[] v={-1};egl(r,eglQueryContext(display,context,EGL_CONTEXT_CLIENT_VERSION,v,0));
        require(v[0]>=2&&v[0]<=3);clientVersion=v[0];r.put("clientVersion",clientVersion);
        egl(r,eglQuerySurface(display,surface,EGL_WIDTH,v,0));require(v[0]==SIZE);
        egl(r,eglQuerySurface(display,surface,EGL_HEIGHT,v,0));require(v[0]==SIZE);event("current_verified");
        setupTargets(r);setupPrograms(r);rasterState(r);
        glDisable(GL_DEPTH_TEST);gl(r);require(!glIsEnabled(GL_DEPTH_TEST));gl(r);event("depth_disabled_control");clearBoth(r,"clear_control");
        solidRect(r,"control_near",true,-.5f,0);solidRect(r,"control_far",false,.5f,1);read(r,"control",1,fbo);
        glEnable(GL_DEPTH_TEST);gl(r);require(glIsEnabled(GL_DEPTH_TEST));gl(r);event("depth_enabled");clearBoth(r,"clear_depth");
        solidRect(r,"depth_near",true,-.5f,0);solidRect(r,"depth_far",false,.5f,1);read(r,"depth",2,fbo);
        event("sample_default");sampleToDefault(r,"sample",2);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);require(status(r)==GL_FRAMEBUFFER_COMPLETE);
        glEnable(GL_DEPTH_TEST);gl(r);require(glIsEnabled(GL_DEPTH_TEST));gl(r);
        requireComplete(r,fbo,"clear_depth_only");glClear(GL_DEPTH_BUFFER_BIT);gl(r);depthClears++;event("depth_clear_only");
        read(r,"preserved",2,fbo);event("draw_far_after_clear");solidRect(r,"blue_far",false,.5f,2);read(r,"blue",3,fbo);
        event("sample_default_again");sampleToDefault(r,"sample_blue",3);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);gl(r);event("attachments_detached");
        int s=status(r);r.put("detachedStatus",s);require(s==GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);event("empty_fbo_again");
        glBindFramebuffer(GL_FRAMEBUFFER,0);glUseProgram(0);glBindBuffer(GL_ARRAY_BUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
        glDeleteFramebuffers(1,new int[]{fbo},0);glDeleteRenderbuffers(1,new int[]{depth},0);
        glDeleteTextures(1,new int[]{texture},0);glDeleteBuffers(1,new int[]{vbo},0);glDeleteProgram(solid);glDeleteProgram(sample);gl(r);
        require(!glIsFramebuffer(fbo)&&!glIsRenderbuffer(depth)&&!glIsTexture(texture)&&!glIsBuffer(vbo)
            &&!glIsProgram(solid)&&!glIsProgram(sample));gl(r);event("objects_deleted");
        egl(r,eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));egl(r,noCurrent());event("unbound");
        egl(r,eglDestroySurface(display,surface));surface=EGL_NO_SURFACE;event("surface_destroyed");
        egl(r,eglDestroyContext(display,context));context=EGL_NO_CONTEXT;event("context_destroyed");
        egl(r,eglTerminate(display));display=EGL_NO_DISPLAY;event("display_terminated");
        egl(r,eglReleaseThread());event("thread_released");egl(r,noCurrent());event("no_current");
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{r.put("eglError",EGL_SUCCESS);r.put("glError",GL_NO_ERROR);execute(r);
            ok=solidDraws==5&&sampleDraws==2&&depthClears==3&&draws.length()==6&&trace.length()==28&&guards.length()==18;
        }catch(Exception e){ok=false;}
        finally{
            if(!EGL_NO_DISPLAY.equals(display)){
                eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
                if(!EGL_NO_SURFACE.equals(surface))eglDestroySurface(display,surface);
                if(!EGL_NO_CONTEXT.equals(context))eglDestroyContext(display,context);
                eglTerminate(display);eglReleaseThread();
            }
        }
        try{r.put("outcome",ok?"pass":"incomplete");r.put("trace",trace);r.put("draws",draws);r.put("guards",guards);
            r.put("solidDraws",solidDraws);r.put("sampleDraws",sampleDraws);r.put("depthClears",depthClears);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
