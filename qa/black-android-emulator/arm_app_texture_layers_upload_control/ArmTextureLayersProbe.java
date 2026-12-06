package org.blacklab.armtexturelayersuploadcontrol;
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
/** Two serial fresh-context FBO controls; complete only when both finish. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armtexturelayersuploadcontrol";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","layerPatchUploads","patchedLayer","patchedPixels","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","arm","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","read7Matches","read7Hash","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read7Palette0Matches","read7Palette1Matches","read7Palette2Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","read7SentinelBytes","sample0BeforeAfterPatchMatches","sample1BeforeAfterPatchMatches","sample0AfterPatchDirectMatches","sample1AfterPatchDirectMatches","sample0BeforeAfterDirectMatches","sample1BeforeAfterDirectMatches","direct0FinalSampleMatches","direct1FinalSampleMatches","patchLeftBytesIdentical","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","patchUploadedBytes","noLayerFboBeforePatchVerified","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,3,2,4,1,1,32,1,13,2,1,2,1,6,6,6,2,6,0,256,518825605,256,3605143557L,256,518825605,256,3629234917L,256,518825605,256,3629234917L,256,518825605,256,3629234917L,256,128,160,128,256,192,256,128,160,160,192,256,256,128,160,160,192,256,256,128,160,160,192,256,0,0,0,0,0,0,0,0,256,192,256,256,256,256,256,256,128,2048,1,9,1,1,1,1,1,1,128,1,33};
    static final long[] VARIABLE_MAX={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,128,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    private native long[] observe(int uid,int pid,int tid,int arm);
    static final int MAX_CHECK_SITE=56;
    private int lastNativePhase=-1;
    private int currentArm=0;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        int global=currentArm*34+phase;
        need(global==lastNativePhase+1&&phase>=0&&phase<=33);
        reportCheckpoint(global+3);lastNativePhase=global;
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
            System.loadLibrary("blackarmtexturelayersuploadcontrol");loaded=true;reportCheckpoint(2);
            JSONObject staged=new JSONObject();JSONArray stagedTrace=new JSONArray();
            for(int arm=0;arm<2;arm++){
                currentArm=arm;
                long[] v=observe(Process.myUid(),Process.myPid(),tid,arm);
                callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
                need(v!=null);
                if(v.length==2){
                    need(v[0]>=0&&v[0]<=33&&v[0]+34*arm==lastNativePhase&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                    nativeDiagnostic=new JSONObject();nativeDiagnostic.put("lastCompletedPhase",lastNativePhase);
                    nativeDiagnostic.put("failedArm",arm);nativeDiagnostic.put("failedLocalPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                }
                need(v.length==FIELDS.length+33&&callerRetained&&lastNativePhase==34*arm+33&&nativeDiagnostic==null);
                JSONObject observed=new JSONObject();
                for(int i=0;i<FIELDS.length;i++){
                    long expected=FIELDS[i].equals("arm")?arm:EXPECTED[i];
                    if(VARIABLE_MAX[i]>=0)need(v[i]>=0&&v[i]<=VARIABLE_MAX[i]);else need(v[i]==expected);
                    observed.put(FIELDS[i],v[i]);
                }
                for(int i=0;i<33;i++){need(v[FIELDS.length+i]==i+1);stagedTrace.put(arm*34+i+1);}
                staged.put(arm==0?"reused":"independent",observed);
            }
            nativeData=staged;trace=stagedTrace;ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"diagnostic_complete":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
