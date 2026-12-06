package org.blacklab.arminstanceprobe;
import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.opengl.EGL14;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.opengl.GLES30;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import org.json.JSONArray;
import org.json.JSONObject;
/** Bounded native ES3 instance divisors and zero-instance draw. */
public final class ArmInstanceProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.arminstanceprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","compiledShaders","linkedProgram","targetTextureCreated","framebufferComplete","vertexArrayCreated","initialAttributeStateVerified","vertexBuffersCreated","positionBytesUploaded","instanceOffsetBytesUploaded","instanceColorBytesUploaded","attributeSetups","initialDivisorSetups","divisorChanges","attributeCaptureChecks","globalArrayBufferZeroChecks","divisor2Draws","divisor1Draws","zeroInstanceDraws","instancedDrawCommands","instancesRequested","readbacks","firstMatches","firstHash","secondMatches","secondHash","zeroMatches","zeroHash","returnMatches","returnHash","totalByteComparisons","divisorChangeChangedBytes","divisorChangeUnchangedBytes","returnBytesIdentical","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,3,32,32,64,3,3,2,12,4,2,1,1,4,12,4,256,1360160389,256,1336155205,256,2464626629L,256,1360160389,1024,96,160,256,9,1,1,1,1,1,1,41};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=53;
    private int lastNativePhase=-1;
    private Thread diagnosticCaller;
    private int diagnosticTid;
    static int divisorCategory(int v){return v==-1?1:v==0?2:v==1?3:v==2?4:5;}
    static int errorCategory(int e){return e==GLES30.GL_NO_ERROR?1:e==GLES30.GL_INVALID_ENUM?2:e==GLES30.GL_INVALID_VALUE?3:e==GLES30.GL_INVALID_OPERATION?4:5;}
    private boolean sameCaller(){return Thread.currentThread()==diagnosticCaller&&Process.myTid()==diagnosticTid&&owned();}
    private int compareDivisor(int index,int expectedVao,int expectedProgram){
        // Native guard checks original bindings before and after; no handle casts.
        try{
            if(index<0||index>2||!sameCaller())return 200;
            EGLContext context=EGL14.eglGetCurrentContext();EGLDisplay display=EGL14.eglGetCurrentDisplay();
            EGLSurface draw=EGL14.eglGetCurrentSurface(EGL14.EGL_DRAW),read=EGL14.eglGetCurrentSurface(EGL14.EGL_READ);
            if(context==null||display==null||draw==null||read==null||context.equals(EGL14.EGL_NO_CONTEXT)
                ||display.equals(EGL14.EGL_NO_DISPLAY)||draw.equals(EGL14.EGL_NO_SURFACE)||read.equals(EGL14.EGL_NO_SURFACE))return 200;
            if(EGL14.eglGetError()!=EGL14.EGL_SUCCESS||GLES30.glGetError()!=GLES30.GL_NO_ERROR)return 300;
            int[] vao={-1},program={-1};
            GLES30.glGetIntegerv(GLES30.GL_VERTEX_ARRAY_BINDING,vao,0);GLES30.glGetIntegerv(GLES30.GL_CURRENT_PROGRAM,program,0);
            if(GLES30.glGetError()!=GLES30.GL_NO_ERROR)return 300;
            if(vao[0]!=expectedVao||program[0]!=expectedProgram)return 200;
            int[] divisor={-1};GLES30.glGetVertexAttribiv(index,GLES30.GL_VERTEX_ATTRIB_ARRAY_DIVISOR,divisor,0);
            int error=GLES30.glGetError();
            if(!sameCaller()||!context.equals(EGL14.eglGetCurrentContext())||!display.equals(EGL14.eglGetCurrentDisplay())
                ||!draw.equals(EGL14.eglGetCurrentSurface(EGL14.EGL_DRAW))||!read.equals(EGL14.eglGetCurrentSurface(EGL14.EGL_READ)))return 500;
            vao[0]=-1;program[0]=-1;
            GLES30.glGetIntegerv(GLES30.GL_VERTEX_ARRAY_BINDING,vao,0);GLES30.glGetIntegerv(GLES30.GL_CURRENT_PROGRAM,program,0);
            if(EGL14.eglGetError()!=EGL14.EGL_SUCCESS||GLES30.glGetError()!=GLES30.GL_NO_ERROR||vao[0]!=expectedVao||program[0]!=expectedProgram)return 500;
            return 400+10*divisorCategory(divisor[0])+errorCategory(error);
        }catch(Exception|LinkageError e){return 600;}
    }
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=41);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    @Override public void onStart(){
        boolean ok=false,identity=false,loaded=false,callerRetained=false;
        JSONObject r=new JSONObject(),nativeData=new JSONObject();JSONArray trace=new JSONArray();
        JSONObject nativeDiagnostic=null;
        try{
            reportCheckpoint(0);identity=owned();need(identity);reportCheckpoint(1);
            Thread caller=Thread.currentThread();int tid=Process.myTid();diagnosticCaller=caller;diagnosticTid=tid;
            System.loadLibrary("blackarminstance");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==10){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=41&&v[1]>=1&&v[1]<=MAX_CHECK_SITE
                    &&v[2]>=0&&v[2]<=3&&v[3]>=0&&v[3]<=8&&((v[2]==3)==(v[3]==0)));
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                nativeDiagnostic.put("attributeIndex",v[2]);nativeDiagnostic.put("attributeProperty",v[3]);
                need(v[4]==0?(v[5]==0&&v[6]==0&&v[7]==0&&v[8]==0&&v[9]==0&&v[3]!=7):
                    (v[3]==7&&(v[1]==7||v[1]==3)&&v[4]>=2&&v[4]<=4&&v[5]>=1&&v[5]<=5
                    &&v[6]>=1&&v[6]<=5&&v[7]>=1&&v[7]<=8
                    &&(v[1]==7?v[4]!=v[5]:v[4]==v[5]&&v[6]!=1)
                    &&(v[7]==4?(v[8]>=1&&v[8]<=5&&v[9]>=1&&v[9]<=5):(v[8]==0&&v[9]==0))));
                nativeDiagnostic.put("divisorExpectedCategory",v[4]);nativeDiagnostic.put("divisorNativeCategory",v[5]);
                nativeDiagnostic.put("divisorNativeErrorCategory",v[6]);nativeDiagnostic.put("divisorJavaStatus",v[7]);
                nativeDiagnostic.put("divisorJavaCategory",v[8]);nativeDiagnostic.put("divisorJavaErrorCategory",v[9]);
            }
            need(v.length==FIELDS.length+41);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=41);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==41&&lastNativePhase==41&&nativeDiagnostic==null);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<41;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
