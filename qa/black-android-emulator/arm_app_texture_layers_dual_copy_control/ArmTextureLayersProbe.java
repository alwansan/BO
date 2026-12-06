package org.blacklab.armtexturelayersdualcopycontrol;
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
/** One JNI call, one EGL context, three direct array and three shader-copy cycles. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armtexturelayersdualcopycontrol";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","read7Matches","read7Hash","read8Matches","read8Hash","read9Matches","read9Hash","read10Matches","read10Hash","read11Matches","read11Hash","read12Matches","read12Hash","read13Matches","read13Hash","read14Matches","read14Hash","read15Matches","read15Hash","read16Matches","read16Hash","read17Matches","read17Hash","read18Matches","read18Hash","read19Matches","read19Hash","read20Matches","read20Hash","read21Matches","read21Hash","read22Matches","read22Hash","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read0Palette3Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read1Palette3Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read2Palette3Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read3Palette3Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read4Palette3Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read5Palette3Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read6Palette3Matches","read7Palette0Matches","read7Palette1Matches","read7Palette2Matches","read7Palette3Matches","read8Palette0Matches","read8Palette1Matches","read8Palette2Matches","read8Palette3Matches","read9Palette0Matches","read9Palette1Matches","read9Palette2Matches","read9Palette3Matches","read10Palette0Matches","read10Palette1Matches","read10Palette2Matches","read10Palette3Matches","read11Palette0Matches","read11Palette1Matches","read11Palette2Matches","read11Palette3Matches","read12Palette0Matches","read12Palette1Matches","read12Palette2Matches","read12Palette3Matches","read13Palette0Matches","read13Palette1Matches","read13Palette2Matches","read13Palette3Matches","read14Palette0Matches","read14Palette1Matches","read14Palette2Matches","read14Palette3Matches","read15Palette0Matches","read15Palette1Matches","read15Palette2Matches","read15Palette3Matches","read16Palette0Matches","read16Palette1Matches","read16Palette2Matches","read16Palette3Matches","read17Palette0Matches","read17Palette1Matches","read17Palette2Matches","read17Palette3Matches","read18Palette0Matches","read18Palette1Matches","read18Palette2Matches","read18Palette3Matches","read19Palette0Matches","read19Palette1Matches","read19Palette2Matches","read19Palette3Matches","read20Palette0Matches","read20Palette1Matches","read20Palette2Matches","read20Palette3Matches","read21Palette0Matches","read21Palette1Matches","read21Palette2Matches","read21Palette3Matches","read22Palette0Matches","read22Palette1Matches","read22Palette2Matches","read22Palette3Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","read7SentinelBytes","read8SentinelBytes","read9SentinelBytes","read10SentinelBytes","read11SentinelBytes","read12SentinelBytes","read13SentinelBytes","read14SentinelBytes","read15SentinelBytes","read16SentinelBytes","read17SentinelBytes","read18SentinelBytes","read19SentinelBytes","read20SentinelBytes","read21SentinelBytes","read22SentinelBytes","cycle0SourceToCopyMatches","cycle0PreclearToCopyMatches","cycle0SourceRetainedMatches","cycle1SourceToCopyMatches","cycle1PreclearToCopyMatches","cycle1SourceRetainedMatches","cycle2SourceToCopyMatches","cycle2PreclearToCopyMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches","cycle0DirectToShaderMatches","cycle1DirectToShaderMatches","cycle2DirectToShaderMatches","cycle0DirectToArrayCopyMatches","cycle0ArrayPreclearToCopyMatches","cycle0ArrayCopyToShaderMatches","cycle1DirectToArrayCopyMatches","cycle1ArrayPreclearToCopyMatches","cycle1ArrayCopyToShaderMatches","cycle2DirectToArrayCopyMatches","cycle2ArrayPreclearToCopyMatches","cycle2ArrayCopyToShaderMatches","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","copyTargetTexturesCreated","copyTargetChecks","copyBindingChecks","copyTargetClears","copies","copyReadbacks","copyPreclearReadbacks","source2DReadbacks","copy2DCalls","copyArrayCalls","copySourceTargetChecks","reusedLayerFboReadSequenceVerified","sameContextCycleChecks","priorCopyReadbacks","cycle0ChangedBytes","cycle1ChangedBytes","cycle2ChangedBytes","directReadBeforeShaderChecks","arrayCopyBeforeShaderChecks","cycle0ArrayChangedBytes","cycle1ArrayChangedBytes","cycle2ArrayChangedBytes","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,4,3,6,1,10,2,1,2,1,3,3,3,3,3,256,518825605,256,3389604805L,256,518825605,256,518825605,256,3640637381L,256,518825605,256,518825605,256,518825605,256,3605143557L,256,3640637381L,256,3605143557L,256,3605143557L,256,3389604805L,256,3605143557L,256,3605143557L,256,3605143557L,256,518825605,256,3389604805L,256,518825605,256,518825605,256,3640637381L,256,518825605,256,518825605,256,128,128,128,128,192,128,256,256,128,128,128,256,128,128,128,128,192,256,128,256,128,128,128,256,128,128,128,256,128,128,128,128,256,192,192,128,192,256,128,128,256,192,192,128,256,192,192,128,192,128,256,128,256,192,192,128,256,192,192,128,256,192,192,256,128,128,128,128,192,128,256,256,128,128,128,256,128,128,128,128,192,256,128,256,128,128,128,256,128,128,128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,256,128,256,256,192,256,256,128,256,256,256,128,128,256,256,256,256,256,128,256,256,192,256,256,128,256,5888,1,11,1,1,1,1,1,1,1,21,12,6,6,6,6,3,3,3,6,1,3,2,128,64,128,3,3,128,64,128,46};
    static final long[] VARIABLE_MAX={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,256,256,-1,-1,256,256,256,-1};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=70;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        int global=phase;
        need(global==lastNativePhase+1&&phase>=0&&phase<=46);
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
            System.loadLibrary("blackarmtexturelayersdualcopycontrol");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==2){
                need(v[0]>=0&&v[0]<=46&&v[0]==lastNativePhase&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();nativeDiagnostic.put("lastCompletedPhase",lastNativePhase);nativeDiagnostic.put("failedCheck",v[1]);
            }
            need(v.length==FIELDS.length+46&&callerRetained&&lastNativePhase==46&&nativeDiagnostic==null);
            JSONObject observed=new JSONObject();JSONArray stagedTrace=new JSONArray();
            for(int i=0;i<FIELDS.length;i++){
                if(VARIABLE_MAX[i]>=0)need(v[i]>=0&&v[i]<=VARIABLE_MAX[i]);else need(v[i]==EXPECTED[i]);
                observed.put(FIELDS[i],v[i]);
            }
            for(int i=0;i<46;i++){need(v[FIELDS.length+i]==i+1);stagedTrace.put(i+1);}
            nativeData=observed;trace=stagedTrace;ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"diagnostic_complete":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
