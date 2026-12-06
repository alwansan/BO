package org.blacklab.armresolveprobe;
import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import org.json.JSONArray;
import org.json.JSONObject;
/** Owned multisample resolve and exact RGBA8 readback oracle. */
public final class ArmResolveProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armresolveprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","rgba8FourSamplesAdvertised","requestedSamples","sourceSamples","destinationSamples","renderbuffersCreated","renderbufferFormatsVerified","renderbufferDimensionsVerified","framebuffersCreated","attachmentIdentitiesVerified","framebufferSampleStatesVerified","sourceSampleBuffers","destinationSampleBuffers","completeTargetChecks","destinationBaselineClears","sourceColorClears","sourceEpochs","resolveCommands","distinctResolveBindingChecks","readbacks","baselineMatches","baselineHash","firstMatches","firstHash","retainedMatches","retainedHash","secondMatches","secondHash","retainedBytesIdentical","changedBytes","unchangedBytes","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,4,4,0,2,2,2,2,2,2,1,0,9,1,4,2,2,2,4,256,2464626629L,256,518825605,256,518825605,256,3605143557L,256,128,128,1024,1,4,1,1,1,1,1,1,27};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=50;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=27);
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
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackarmresolve");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==2){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=27&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
            }
            need(v.length==FIELDS.length+27);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=27);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==27&&lastNativePhase==27&&nativeDiagnostic==null);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<27;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
