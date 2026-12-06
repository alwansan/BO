package org.blacklab.armtexturelayersdiag;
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
/** Batch76 bounded diagnostic; completed observations need not be exact pixel matches. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armtexturelayersdiag";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","layerPatchClears","patchedLayer","patchedPixels","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","firstLayerMatches","firstLayerHash","secondLayerMatches","secondLayerHash","patchedLayerMatches","patchedLayerHash","retainedLayerMatches","retainedLayerHash","sampleFirstMatches","sampleFirstHash","samplePatchedMatches","samplePatchedHash","sampleReturnMatches","sampleReturnHash","retainedLayerBytesIdentical","patchLeftBytesIdentical","patchChangedBytes","patchUnchangedBytes","sampledBytesIdenticalToDirect","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","sampleFirstDirectMatches","samplePatchedDirectMatches","sampleReturnDirectMatches","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,2,3,8,1,1,32,1,7,2,1,2,1,3,3,3,4,3,256,518825605,256,3605143557L,256,3629234917L,256,518825605,256,518825605,256,3629234917L,256,518825605,256,128,64,192,768,1792,1,8,1,1,1,1,1,1,256,128,160,128,256,192,160,192,256,256,128,160,256,128,160,160,192,256,256,128,160,0,0,0,0,0,0,0,256,256,256,32};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=55;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=32);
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
            System.loadLibrary("blackarmtexturelayersdiag");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==2){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=32&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
            }
            need(v.length==FIELDS.length+32);
            int events=(int)v[FIELDS.length-1];
            need(callerRetained&&events==32&&lastNativePhase==32&&nativeDiagnostic==null);
            for(int i=0;i<FIELDS.length;i++){
                if((i>=38&&i<=56)||(i>=66&&i<FIELDS.length-1)){
                    long max=FIELDS[i].endsWith("Hash")?0xffffffffL:FIELDS[i].equals("patchLeftBytesIdentical")?128:FIELDS[i].equals("sampledBytesIdenticalToDirect")?768:256;
                    need(v[i]>=0&&v[i]<=max);
                }else need(v[i]==EXPECTED[i]);
            }
            for(int i=0;i<32;i++)need(v[FIELDS.length+i]==i+1);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"diagnostic_complete":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
