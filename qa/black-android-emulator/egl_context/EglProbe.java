package org.blacklab.eglprobe;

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

/** Two serial, non-shared EGL contexts on the instrumentation thread. No window or swap. */
public final class EglProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.eglprobe";
    static final int SIZE=32;
    // Texture upload and readback order both start at the lower-left row.
    static final int[][][] PALETTE={
        {{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,0,255}},
        {{0,255,255,255},{255,0,255,255},{255,255,255,255},{0,0,0,255}}
    };
    static final String VS="attribute vec2 position; attribute vec2 uv; varying mediump vec2 t;"
        +"void main(){gl_Position=vec4(position,0.0,1.0);t=uv;}";
    static final String FS="precision mediump float; varying mediump vec2 t; uniform sampler2D uTexture;"
        +"void main(){gl_FragColor=texture2D(uTexture,t);}";
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLConfig config;
    int previousTexture,previousProgram;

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
    static boolean noGlObjects(int texture,int program){
        return !glIsTexture(texture)&&!glIsProgram(program);
    }
    boolean generation(JSONArray rows,int gen)throws Exception{
        JSONObject r=new JSONObject();rows.put(r);
        r.put("generation",gen);r.put("stage","context");r.put("outcome","incomplete");
        for(String k:new String[]{"noShareRequested","contextCreated","surfaceCreated","currentVerified","dimensionsVerified",
            "vertexCompiled","fragmentCompiled","programLinked","textureUploaded","drawReturned","readbackReturned",
            "liveObjectsBeforeRetirement","drawVerified","unbindReturned","noCurrentAfterUnbind","surfaceDestroyed",
            "contextDestroyed","retired"})r.put(k,false);
        r.put("priorObjectsAbsent",JSONObject.NULL);r.put("clientVersion",-1);
        r.put("glMajor",-1);r.put("glMinor",-1);r.put("width",-1);r.put("height",-1);
        r.put("eglError",EGL_SUCCESS);r.put("glError",GL_NO_ERROR);
        r.put("quadrantMatches",new JSONArray());r.put("otherPixels",-1);r.put("previousPalettePixels",-1);
        r.put("sha256",JSONObject.NULL);
        EGLContext context=EGL_NO_CONTEXT;EGLSurface surface=EGL_NO_SURFACE;
        boolean drawn=false,retired=false;
        try{
            r.put("noShareRequested",true);
            context=eglCreateContext(display,config,EGL_NO_CONTEXT,new int[]{EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE},0);
            egl(r,context!=null&&!EGL_NO_CONTEXT.equals(context));r.put("contextCreated",true);
            r.put("stage","surface");
            surface=eglCreatePbufferSurface(display,config,new int[]{EGL_WIDTH,SIZE,EGL_HEIGHT,SIZE,EGL_NONE},0);
            egl(r,surface!=null&&!EGL_NO_SURFACE.equals(surface));r.put("surfaceCreated",true);
            r.put("stage","current");
            egl(r,eglMakeCurrent(display,surface,surface,context));
            boolean current=context.equals(eglGetCurrentContext())&&display.equals(eglGetCurrentDisplay())
                &&surface.equals(eglGetCurrentSurface(EGL_DRAW))&&surface.equals(eglGetCurrentSurface(EGL_READ));
            egl(r,current);r.put("currentVerified",true);
            int[] v={-1};
            egl(r,eglQueryContext(display,context,EGL_CONTEXT_CLIENT_VERSION,v,0));
            r.put("clientVersion",v[0]);require(v[0]>=2&&v[0]<=3);
            egl(r,eglQuerySurface(display,surface,EGL_WIDTH,v,0));r.put("width",v[0]);require(v[0]==SIZE);
            egl(r,eglQuerySurface(display,surface,EGL_HEIGHT,v,0));r.put("height",v[0]);require(v[0]==SIZE);
            r.put("dimensionsVerified",true);
            String version=glGetString(GL_VERSION);gl(r);
            Matcher m=Pattern.compile("^OpenGL ES ([23])\\.([0-9])(?:\\s|$)").matcher(version==null?"":version);
            require(m.find());r.put("glMajor",Integer.parseInt(m.group(1)));r.put("glMinor",Integer.parseInt(m.group(2)));
            r.put("stage","namespace");
            if(gen==2){
                require(previousTexture>0&&previousProgram>0);
                boolean absent=noGlObjects(previousTexture,previousProgram);gl(r);
                r.put("priorObjectsAbsent",absent);require(absent);
            }
            r.put("stage","program");
            int vs=shader(r,GL_VERTEX_SHADER,VS);r.put("vertexCompiled",true);
            int fs=shader(r,GL_FRAGMENT_SHADER,FS);r.put("fragmentCompiled",true);
            int program=glCreateProgram();gl(r);require(program!=0);
            glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
            glGetProgramiv(program,GL_LINK_STATUS,v,0);gl(r);require(v[0]==GL_TRUE&&glIsProgram(program));gl(r);
            r.put("programLinked",true);
            int position=glGetAttribLocation(program,"position"),uv=glGetAttribLocation(program,"uv"),image=glGetUniformLocation(program,"uTexture");
            gl(r);require(position>=0&&uv>=0&&position!=uv&&image>=0);
            r.put("stage","texture");
            glGenTextures(1,v,0);gl(r);int texture=v[0];require(texture!=0);
            glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            ByteBuffer texels=ByteBuffer.allocateDirect(16);
            for(int[] color:PALETTE[gen-1])for(int value:color)texels.put((byte)value);
            texels.position(0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
            gl(r);require(glIsTexture(texture));gl(r);r.put("textureUploaded",true);
            r.put("stage","draw");
            glBindFramebuffer(GL_FRAMEBUFFER,0);require(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            glViewport(0,0,SIZE,SIZE);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
            glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);
            glColorMask(true,true,true,true);glClearColor(.25f,.25f,.25f,1f);glClear(GL_COLOR_BUFFER_BIT);
            glUseProgram(program);glUniform1i(image,0);
            // Fresh interleaved VBO, valid even if the ES2 request exposes a later
            // GLES version. No dependence on client-side vertex-array admission.
            FloatBuffer vertices=floats(-1,-1,0,0, 1,-1,1,0, -1,1,0,1, 1,1,1,1);
            glGenBuffers(1,v,0);gl(r);int vertexBuffer=v[0];require(vertexBuffer!=0);
            glBindBuffer(GL_ARRAY_BUFFER,vertexBuffer);
            glBufferData(GL_ARRAY_BUFFER,16*4,vertices,GL_STATIC_DRAW);gl(r);
            require(glIsBuffer(vertexBuffer));gl(r);
            glEnableVertexAttribArray(position);glEnableVertexAttribArray(uv);
            glVertexAttribPointer(position,2,GL_FLOAT,false,16,0);glVertexAttribPointer(uv,2,GL_FLOAT,false,16,8);
            glDrawArrays(GL_TRIANGLE_STRIP,0,4);glFinish();gl(r);r.put("drawReturned",true);
            r.put("stage","readback");
            ByteBuffer buffer=ByteBuffer.allocateDirect(SIZE*SIZE*4);glPixelStorei(GL_PACK_ALIGNMENT,1);
            glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,buffer);gl(r);r.put("readbackReturned",true);
            byte[] bytes=new byte[SIZE*SIZE*4];buffer.position(0);buffer.get(bytes);
            int[] matches=new int[4];int other=0,previous=0;
            for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
                int q=(y>=SIZE/2?2:0)+(x>=SIZE/2?1:0),off=4*(y*SIZE+x);
                if(pixel(bytes,off,PALETTE[gen-1][q]))matches[q]++;else other++;
                if(gen==2){for(int[] color:PALETTE[0])if(pixel(bytes,off,color)){previous++;break;}}
            }
            JSONArray counts=new JSONArray();for(int count:matches)counts.put(count);
            r.put("quadrantMatches",counts);r.put("otherPixels",other);r.put("previousPalettePixels",gen==2?previous:-1);
            r.put("sha256",digest(bytes));
            require(other==0&&previous==0&&matches[0]==256&&matches[1]==256&&matches[2]==256&&matches[3]==256);
            // Leave these objects live until context retirement; no numeric handle inequality required.
            boolean live=glIsTexture(texture)&&glIsProgram(program)&&glIsBuffer(vertexBuffer);gl(r);r.put("liveObjectsBeforeRetirement",live);require(live);
            previousTexture=texture;previousProgram=program;r.put("drawVerified",true);drawn=true;
        }catch(Exception e){r.put("outcome","generation_failed");}
        finally{
            // No second generation unless first retirement completed. No retry or GL work after unbind.
            if(drawn)r.put("stage","retirement");
            try{
                egl(r,eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
                r.put("unbindReturned",true);
                egl(r,noCurrent());r.put("noCurrentAfterUnbind",true);
                if(surface!=null&&!EGL_NO_SURFACE.equals(surface)){
                    egl(r,eglDestroySurface(display,surface));r.put("surfaceDestroyed",true);
                }
                if(context!=null&&!EGL_NO_CONTEXT.equals(context)){
                    egl(r,eglDestroyContext(display,context));r.put("contextDestroyed",true);
                }
                retired=r.getBoolean("surfaceDestroyed")&&r.getBoolean("contextDestroyed");
                r.put("retired",retired);
            }catch(Exception e){r.put("outcome","retirement_failed");}
        }
        if(drawn&&retired){r.put("stage","complete");r.put("outcome","pass");return true;}
        return false;
    }
    boolean execute(JSONObject r,JSONArray rows)throws Exception{
        Context ctx=getTargetContext();int uid=Process.myUid();
        boolean owned=PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);
        r.put("appIdentityVerified",owned);if(!owned)return false;
        r.put("boundary","display");r.put("outcome","display_unverified");
        egl(r,noCurrent());r.put("initialNoCurrent",true);
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);egl(r,display!=null&&!EGL_NO_DISPLAY.equals(display));
        int[] major={-1},minor={-1};
        egl(r,eglInitialize(display,major,0,minor,0));r.put("displayInitialized",true);
        r.put("eglMajor",major[0]);r.put("eglMinor",minor[0]);require(major[0]==1&&minor[0]>=4&&minor[0]<=5);
        egl(r,eglBindAPI(EGL_OPENGL_ES_API));egl(r,eglQueryAPI()==EGL_OPENGL_ES_API);r.put("apiBound",true);
        r.put("boundary","config");r.put("outcome","config_unverified");
        EGLConfig[] configs=new EGLConfig[1];int[] count={0};
        egl(r,eglChooseConfig(display,new int[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_SAMPLE_BUFFERS,0,EGL_NONE},
            0,configs,0,1,count,0));
        require(count[0]>=1&&configs[0]!=null);config=configs[0];
        JSONArray rgba=new JSONArray();boolean exact=true;
        for(int key:new int[]{EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE}){
            int size=configValue(r,key);rgba.put(size);exact&=size==8;
        }
        r.put("rgbaBits",rgba);
        int samples=configValue(r,EGL_SAMPLE_BUFFERS);r.put("sampleBuffers",samples);
        boolean pbuffer=(configValue(r,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0;
        boolean es2=(configValue(r,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES2_BIT)!=0;
        r.put("pbufferConfig",pbuffer);r.put("es2Config",es2);
        require(exact&&samples==0&&pbuffer&&es2);r.put("configVerified",true);
        for(int gen=1;gen<=2;gen++){
            r.put("boundary","generation_"+gen);r.put("outcome","generation_unverified");
            if(!generation(rows,gen))return false;
        }
        return true;
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();JSONArray rows=new JSONArray();boolean ok=false;
        try{
            r.put("boundary","identity");r.put("outcome","identity_rejected");r.put("generations",rows);
            for(String k:new String[]{"appIdentityVerified","initialNoCurrent","displayInitialized","apiBound","pbufferConfig",
                "es2Config","configVerified","displayTerminated","threadReleased","finalNoCurrent"})r.put(k,false);
            r.put("eglMajor",-1);r.put("eglMinor",-1);r.put("rgbaBits",new JSONArray());r.put("sampleBuffers",-1);
            r.put("eglError",EGL_SUCCESS);
            ok=execute(r,rows);
        }catch(Exception e){try{r.put("outcome","runtime_error");}catch(Exception ignored){}}
        finally{
            try{
                if(r.optBoolean("displayInitialized")){
                    if(ok)r.put("boundary","display_retirement");
                    egl(r,eglTerminate(display));r.put("displayTerminated",true);
                }
                egl(r,eglReleaseThread());r.put("threadReleased",true);
                egl(r,noCurrent());r.put("finalNoCurrent",true);
            }catch(Exception e){ok=false;try{r.put("outcome","display_retirement_failed");}catch(Exception ignored){}}
        }
        try{
            if(ok&&r.getBoolean("displayTerminated")&&r.getBoolean("threadReleased")&&r.getBoolean("finalNoCurrent")){
                r.put("boundary","complete");r.put("outcome","pass");
            }else ok=false;
        }catch(Exception e){ok=false;}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
