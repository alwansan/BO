package org.blacklab.armtexturelayersoverlapcopycontrol;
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
/** One JNI call, one EGL context, three intentionally overlapping partial shader-source copies. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armtexturelayersoverlapcopycontrol";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","read7Matches","read7Hash","read8Matches","read8Hash","read9Matches","read9Hash","read10Matches","read10Hash","read11Matches","read11Hash","read12Matches","read12Hash","read13Matches","read13Hash","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read0Palette3Matches","read0Palette4Matches","read0Palette5Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read1Palette3Matches","read1Palette4Matches","read1Palette5Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read2Palette3Matches","read2Palette4Matches","read2Palette5Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read3Palette3Matches","read3Palette4Matches","read3Palette5Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read4Palette3Matches","read4Palette4Matches","read4Palette5Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read5Palette3Matches","read5Palette4Matches","read5Palette5Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read6Palette3Matches","read6Palette4Matches","read6Palette5Matches","read7Palette0Matches","read7Palette1Matches","read7Palette2Matches","read7Palette3Matches","read7Palette4Matches","read7Palette5Matches","read8Palette0Matches","read8Palette1Matches","read8Palette2Matches","read8Palette3Matches","read8Palette4Matches","read8Palette5Matches","read9Palette0Matches","read9Palette1Matches","read9Palette2Matches","read9Palette3Matches","read9Palette4Matches","read9Palette5Matches","read10Palette0Matches","read10Palette1Matches","read10Palette2Matches","read10Palette3Matches","read10Palette4Matches","read10Palette5Matches","read11Palette0Matches","read11Palette1Matches","read11Palette2Matches","read11Palette3Matches","read11Palette4Matches","read11Palette5Matches","read12Palette0Matches","read12Palette1Matches","read12Palette2Matches","read12Palette3Matches","read12Palette4Matches","read12Palette5Matches","read13Palette0Matches","read13Palette1Matches","read13Palette2Matches","read13Palette3Matches","read13Palette4Matches","read13Palette5Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","read7SentinelBytes","read8SentinelBytes","read9SentinelBytes","read10SentinelBytes","read11SentinelBytes","read12SentinelBytes","read13SentinelBytes","cycle0FullSourceToDestinationMatches","cycle0BeforeToAfterMatches","cycle0SourceRetainedMatches","cycle1FullSourceToDestinationMatches","cycle1BeforeToAfterMatches","cycle1SourceRetainedMatches","cycle2FullSourceToDestinationMatches","cycle2BeforeToAfterMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","copyTargetTexturesCreated","copyTargetChecks","copyBindingChecks","copyTargetClears","copies","copyReadbacks","copyPreclearReadbacks","source2DReadbacks","copy2DCalls","copyArrayCalls","copySourceTargetChecks","noArrayFboThroughoutVerified","sameContextCycleChecks","priorCopyReadbacks","cycle0ChangedBytes","cycle1ChangedBytes","cycle2ChangedBytes","copyBeforeReadbacks","partialRectChecks","overlapRectSequenceVerified","cycle0RegionSourceMatches","cycle0RegionExpectedMatches","cycle0OutsidePriorMatches","cycle0OutsideExpectedMatches","cycle0RegionChangedBytes","cycle0OutsideChangedBytes","cycle1RegionSourceMatches","cycle1RegionExpectedMatches","cycle1OutsidePriorMatches","cycle1OutsideExpectedMatches","cycle1RegionChangedBytes","cycle1OutsideChangedBytes","cycle2RegionSourceMatches","cycle2RegionExpectedMatches","cycle2OutsidePriorMatches","cycle2OutsideExpectedMatches","cycle2RegionChangedBytes","cycle2OutsideChangedBytes","cycle0OverlapSourceMatches","cycle0OverlapExpectedMatches","cycle0OverlapChangedBytes","cycle0PriorRegionOutsideMatches","cycle0PriorRegionOutsideExpectedMatches","cycle0PriorRegionOutsideChangedBytes","cycle1OverlapSourceMatches","cycle1OverlapExpectedMatches","cycle1OverlapChangedBytes","cycle1PriorRegionOutsideMatches","cycle1PriorRegionOutsideExpectedMatches","cycle1PriorRegionOutsideChangedBytes","cycle2OverlapSourceMatches","cycle2OverlapExpectedMatches","cycle2OverlapChangedBytes","cycle2PriorRegionOutsideMatches","cycle2PriorRegionOutsideExpectedMatches","cycle2PriorRegionOutsideChangedBytes","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,4,0,0,1,10,2,1,2,1,3,3,3,0,3,256,2042014981,256,3640637381L,256,1862959956,256,2042014981,256,1862959956,256,1687821317,256,1862959956,256,2919263100L,256,1687821317,256,2919263100L,256,2042014981,256,2919263100L,256,3509842802L,256,2042014981,256,64,64,70,68,68,64,64,256,238,226,214,70,64,238,256,238,227,256,64,64,70,68,68,70,64,238,256,238,227,64,256,64,64,64,64,70,64,238,256,238,227,68,64,226,238,256,238,64,256,64,64,64,64,68,64,226,238,256,238,256,64,64,70,68,68,68,64,226,238,256,238,68,64,214,227,238,256,256,64,64,70,68,68,0,0,0,0,0,0,0,0,0,0,0,0,0,0,70,238,256,64,238,256,68,238,256,256,256,238,238,227,3584,1,11,1,1,1,1,1,1,1,10,6,1,3,3,1,3,3,0,3,1,3,2,18,18,18,2,3,1,24,24,232,232,18,0,24,24,232,232,18,0,24,24,232,232,18,0,0,0,0,0,0,0,8,8,6,16,16,0,8,8,6,32,32,0,37};
    static final long[] VARIABLE_MAX={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,4294967295L,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,256,256,-1,-1,-1,24,24,232,232,24,232,24,24,232,232,24,232,24,24,232,232,24,232,0,0,0,0,0,0,8,8,8,16,16,16,8,8,8,32,32,32,-1};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=67;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        int global=phase;
        need(global==lastNativePhase+1&&phase>=0&&phase<=37);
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
            System.loadLibrary("blackarmtexturelayersoverlapcopycontrol");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==2){
                need(v[0]>=0&&v[0]<=37&&v[0]==lastNativePhase&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();nativeDiagnostic.put("lastCompletedPhase",lastNativePhase);nativeDiagnostic.put("failedCheck",v[1]);
            }
            need(v.length==FIELDS.length+37&&callerRetained&&lastNativePhase==37&&nativeDiagnostic==null);
            JSONObject observed=new JSONObject();JSONArray stagedTrace=new JSONArray();
            for(int i=0;i<FIELDS.length;i++){
                if(VARIABLE_MAX[i]>=0)need(v[i]>=0&&v[i]<=VARIABLE_MAX[i]);else need(v[i]==EXPECTED[i]);
                observed.put(FIELDS[i],v[i]);
            }
            for(int i=0;i<37;i++){need(v[FIELDS.length+i]==i+1);stagedTrace.put(i+1);}
            nativeData=observed;trace=stagedTrace;ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"diagnostic_complete":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
