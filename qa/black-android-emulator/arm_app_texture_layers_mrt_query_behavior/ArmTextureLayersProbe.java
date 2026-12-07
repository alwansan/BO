package org.blacklab.armtexturelayersmrtquerybehavior;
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
/** Independent MRT pixel behavior and bounded output-query observations. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armtexturelayersmrtquerybehavior";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","allocatedLevels","arrayImmutableStorageVerified","arraySamplingStateVerified","samplerObjectsCreated","samplerParameterChecks","layerUploads","uploadedBytes","patchUploads","patchUploadedBytes","patchUpdateCalls","patchRestoreCalls","patchBoundUnitChecks","framebufferNamesGenerated","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerBindingChanges","unit0BindingChanges","unit1BindingChanges","dualUnitDraws","unitBindingChecks","samplerDraws","samplerTargetClears","samplerReadbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","returnBytesIdentical","updatedRepeatBytesIdentical","nearestPatchChangedBytes","linearPatchChangedBytes","patchOutsideBytesIdentical","otherLayerBytesIdentical","totalByteComparisons","bindingsCleared","glObjectsDeleted","samplerObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,2,16,2,584,2,72,1,1,8,1,2,15,2,1,3,1,7,2,1,1,7,22,7,14,14,512,1077896923,512,2157514523L,512,794767227,512,1481753715,512,794767227,512,1077896923,512,2157514523L,1024,512,36,64,412,512,3584,1,10,2,1,1,1,1,1,1,28};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=79;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=28);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static JSONObject queryReport(long[] v,int offset)throws Exception{
        long nearest=v[offset],nearestError=v[offset+1],linear=v[offset+2],linearError=v[offset+3];
        need(nearest>=0&&nearest<=4&&linear>=0&&linear<=4&&nearestError>=0&&nearestError<=2&&linearError>=0&&linearError<=2);
        need((nearest==0)==(nearestError==0)&&(linear==0)==(linearError==0)&&(nearest==0)==(linear==0));
        JSONObject q=new JSONObject();
        q.put("nearestLocationCategory",nearest);q.put("nearestErrorCategory",nearestError);
        q.put("linearLocationCategory",linear);q.put("linearErrorCategory",linearError);
        return q;
    }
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
        JSONObject nativeDiagnostic=null,outputQueries=null;
        try{
            reportCheckpoint(0);identity=owned();need(identity);reportCheckpoint(1);
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackarmtexturemrtquerybehavior");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==6){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=28&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                outputQueries=queryReport(v,2);
            }
            need(v.length==FIELDS.length+28+4);
            outputQueries=queryReport(v,FIELDS.length+28);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=28);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==28&&lastNativePhase==28&&nativeDiagnostic==null);
            need(outputQueries.getInt("nearestErrorCategory")==1&&outputQueries.getInt("linearErrorCategory")==1);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<28;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);
            r.put("outputQueries",outputQueries==null?JSONObject.NULL:outputQueries);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
