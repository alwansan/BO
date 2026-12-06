package org.blacklab.eglshared;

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

/** Two simultaneously live shared EGL contexts; serial current bindings on one thread. */
public final class SharedProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.eglshared";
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
    int texture,program,vbo,allocations,initialUploads,updates,binds,unbinds,contextDestroys,surfaceDestroys;
    EGLContext a=EGL_NO_CONTEXT,b=EGL_NO_CONTEXT;
    EGLSurface sa=EGL_NO_SURFACE,sb=EGL_NO_SURFACE;
    final JSONArray trace=new JSONArray(),draws=new JSONArray();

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
    void bind(JSONObject r,EGLContext c,EGLSurface s,String label)throws Exception{
        egl(r,noCurrent());egl(r,eglMakeCurrent(display,s,s,c));
        egl(r,c.equals(eglGetCurrentContext())&&display.equals(eglGetCurrentDisplay())
            &&s.equals(eglGetCurrentSurface(EGL_DRAW))&&s.equals(eglGetCurrentSurface(EGL_READ)));
        int[] v={-1};
        egl(r,eglQueryContext(display,c,EGL_CONTEXT_CLIENT_VERSION,v,0));
        require(v[0]>=2&&v[0]<=3);
        String key=c.equals(a)?"clientA":"clientB";
        if(r.has(key))require(r.getInt(key)==v[0]);else r.put(key,v[0]);
        egl(r,eglQuerySurface(display,s,EGL_WIDTH,v,0));require(v[0]==SIZE);
        egl(r,eglQuerySurface(display,s,EGL_HEIGHT,v,0));require(v[0]==SIZE);
        binds++;event("bind_"+label);
    }
    void unbind(JSONObject r,String label)throws Exception{
        egl(r,eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
        egl(r,noCurrent());unbinds++;event("unbind_"+label);
    }
    EGLContext create(JSONObject r,EGLContext share)throws Exception{
        EGLContext c=eglCreateContext(display,config,share,new int[]{EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE},0);
        egl(r,c!=null&&!EGL_NO_CONTEXT.equals(c));return c;
    }
    EGLSurface surface(JSONObject r)throws Exception{
        EGLSurface s=eglCreatePbufferSurface(display,config,new int[]{EGL_WIDTH,SIZE,EGL_HEIGHT,SIZE,EGL_NONE},0);
        egl(r,s!=null&&!EGL_NO_SURFACE.equals(s));return s;
    }
    static ByteBuffer texels(int palette){
        ByteBuffer t=ByteBuffer.allocateDirect(16);
        for(int[] color:PALETTE[palette-1])for(int v:color)t.put((byte)v);
        t.position(0);return t;
    }
    void createObjects(JSONObject r)throws Exception{
        int[] v={0};
        int vs=shader(r,GL_VERTEX_SHADER,VS),fs=shader(r,GL_FRAGMENT_SHADER,FS);
        program=glCreateProgram();gl(r);require(program>0);
        glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
        glGetProgramiv(program,GL_LINK_STATUS,v,0);gl(r);require(v[0]==GL_TRUE&&glIsProgram(program));
        glDeleteShader(vs);glDeleteShader(fs);gl(r);
        glGenTextures(1,v,0);gl(r);texture=v[0];require(texture>0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels(1));gl(r);initialUploads++;
        glGenBuffers(1,v,0);gl(r);vbo=v[0];require(vbo>0);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,64,floats(-1,-1,0,0,1,-1,1,0,-1,1,0,1,1,1,1,1),GL_STATIC_DRAW);
        glFinish();gl(r);live(r);allocations++;event("objects_created");
    }
    void live(JSONObject r)throws Exception{
        require(texture>0&&program>0&&vbo>0&&glIsTexture(texture)&&glIsProgram(program)&&glIsBuffer(vbo));gl(r);
    }
    void draw(JSONObject r,String label,int palette)throws Exception{
        live(r);
        int position=glGetAttribLocation(program,"position"),uv=glGetAttribLocation(program,"uv");
        int image=glGetUniformLocation(program,"uTexture");gl(r);require(position>=0&&uv>=0&&position!=uv&&image>=0);
        // Rebind shared objects after the previous context's glFinish, never rely on stale bindings.
        glUseProgram(0);glBindTexture(GL_TEXTURE_2D,0);glBindBuffer(GL_ARRAY_BUFFER,0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glUseProgram(program);glUniform1i(image,0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBindFramebuffer(GL_FRAMEBUFFER,0);require(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        glViewport(0,0,SIZE,SIZE);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glColorMask(true,true,true,true);
        glClearColor(.25f,.25f,.25f,1f);glClear(GL_COLOR_BUFFER_BIT);
        glEnableVertexAttribArray(position);glEnableVertexAttribArray(uv);
        glVertexAttribPointer(position,2,GL_FLOAT,false,16,0);glVertexAttribPointer(uv,2,GL_FLOAT,false,16,8);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);glFinish();gl(r);
        ByteBuffer buffer=ByteBuffer.allocateDirect(SIZE*SIZE*4);glPixelStorei(GL_PACK_ALIGNMENT,1);
        glReadPixels(0,0,SIZE,SIZE,GL_RGBA,GL_UNSIGNED_BYTE,buffer);gl(r);
        byte[] bytes=new byte[SIZE*SIZE*4];buffer.position(0);buffer.get(bytes);
        int[] matches=new int[4];int other=0,opposite=0;
        for(int y=0;y<SIZE;y++)for(int x=0;x<SIZE;x++){
            int q=(y>=16?2:0)+(x>=16?1:0),off=4*(y*SIZE+x);
            if(pixel(bytes,off,PALETTE[palette-1][q]))matches[q]++;else other++;
            for(int[] color:PALETTE[2-palette])if(pixel(bytes,off,color)){opposite++;break;}
        }
        JSONArray counts=new JSONArray();for(int count:matches)counts.put(count);
        JSONObject d=new JSONObject();d.put("label",label);d.put("palette",palette);
        d.put("quadrantMatches",counts);d.put("otherPixels",other);d.put("oppositePixels",opposite);
        d.put("sha256",digest(bytes));draws.put(d);
        require(other==0&&opposite==0&&matches[0]==256&&matches[1]==256&&matches[2]==256&&matches[3]==256);
        event("draw_"+label);
    }
    void update(JSONObject r)throws Exception{
        live(r);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,2,2,GL_RGBA,GL_UNSIGNED_BYTE,texels(2));
        glFinish();gl(r);updates++;event("texture_updated_b");
    }
    void execute(JSONObject r)throws Exception{
        Context ctx=getTargetContext();int uid=Process.myUid();
        require(PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine));
        event("identity");egl(r,noCurrent());
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);egl(r,display!=null&&!EGL_NO_DISPLAY.equals(display));
        int[] major={-1},minor={-1};egl(r,eglInitialize(display,major,0,minor,0));
        require(major[0]==1&&minor[0]>=4&&minor[0]<=5);
        r.put("eglMajor",major[0]);r.put("eglMinor",minor[0]);
        egl(r,eglBindAPI(EGL_OPENGL_ES_API));egl(r,eglQueryAPI()==EGL_OPENGL_ES_API);
        EGLConfig[] configs=new EGLConfig[1];int[] count={0};
        egl(r,eglChooseConfig(display,new int[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_SAMPLE_BUFFERS,0,EGL_NONE},
            0,configs,0,1,count,0));require(count[0]>=1&&configs[0]!=null);config=configs[0];
        for(int key:new int[]{EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE})require(configValue(r,key)==8);
        require(configValue(r,EGL_SAMPLE_BUFFERS)==0&&(configValue(r,EGL_SURFACE_TYPE)&EGL_PBUFFER_BIT)!=0
            &&(configValue(r,EGL_RENDERABLE_TYPE)&EGL_OPENGL_ES2_BIT)!=0);event("config_verified");
        a=create(r,EGL_NO_CONTEXT);sa=surface(r);event("created_a");
        bind(r,a,sa,"a1");createObjects(r);draw(r,"a1",1);unbind(r,"a1");
        b=create(r,a);sb=surface(r);require(!a.equals(b)&&!sa.equals(sb));event("created_shared_b");
        bind(r,b,sb,"b1");int[] state={-1};glGetIntegerv(GL_CURRENT_PROGRAM,state,0);gl(r);
        require(state[0]==0);event("b_initial_program_zero");live(r);event("b_shared_objects_live");
        draw(r,"b1",1);update(r);draw(r,"b2",2);unbind(r,"b1");
        bind(r,a,sa,"a2");draw(r,"a2",2);unbind(r,"a2");
        egl(r,eglDestroySurface(display,sa));sa=EGL_NO_SURFACE;surfaceDestroys++;event("surface_a_destroyed");
        egl(r,eglDestroyContext(display,a));a=EGL_NO_CONTEXT;contextDestroys++;event("context_a_destroyed");
        bind(r,b,sb,"b3");live(r);event("b_surviving_objects_live");draw(r,"b3",2);unbind(r,"b3");
        egl(r,eglDestroySurface(display,sb));sb=EGL_NO_SURFACE;surfaceDestroys++;event("surface_b_destroyed");
        egl(r,eglDestroyContext(display,b));b=EGL_NO_CONTEXT;contextDestroys++;event("context_b_destroyed");
        egl(r,eglTerminate(display));display=EGL_NO_DISPLAY;event("display_terminated");
        egl(r,eglReleaseThread());event("thread_released");egl(r,noCurrent());event("no_current");
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{r.put("eglError",EGL_SUCCESS);r.put("glError",GL_NO_ERROR);execute(r);
            ok=allocations==1&&initialUploads==1&&updates==1&&binds==4&&unbinds==4&&surfaceDestroys==2
                &&contextDestroys==2&&draws.length()==5&&trace.length()==29;
        }catch(Exception e){ok=false;}
        finally{
            // Best effort only on incomplete execution; never promote cleanup to successful trace.
            if(!EGL_NO_DISPLAY.equals(display)){
                eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
                if(!EGL_NO_SURFACE.equals(sa))eglDestroySurface(display,sa);
                if(!EGL_NO_SURFACE.equals(sb))eglDestroySurface(display,sb);
                if(!EGL_NO_CONTEXT.equals(a))eglDestroyContext(display,a);
                if(!EGL_NO_CONTEXT.equals(b))eglDestroyContext(display,b);
                eglTerminate(display);eglReleaseThread();
            }
        }
        try{r.put("outcome",ok?"pass":"incomplete");r.put("trace",trace);r.put("draws",draws);
            r.put("allocations",allocations);r.put("initialUploads",initialUploads);r.put("updates",updates);
            r.put("binds",binds);r.put("unbinds",unbinds);r.put("contextDestroys",contextDestroys);r.put("surfaceDestroys",surfaceDestroys);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
