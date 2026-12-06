package org.blacklab.arminstancepixelsprobe;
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
/** Independent pixel semantics diagnostic, not Batch71 full acceptance. */
public final class ArmInstancePixelsProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.arminstancepixelsprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","compiledShaders","linkedProgram","targetTextureCreated","framebufferComplete","vertexArrayCreated","initialNonDivisorAttributeStateVerified","vertexBuffersCreated","positionBytesUploaded","instanceOffsetBytesUploaded","instanceColorBytesUploaded","attributeSetups","initialDivisorSetups","divisorChanges","nonDivisorAttributeCaptureChecks","globalArrayBufferZeroChecks","requestedDivisor2Draws","requestedDivisor1Draws","zeroInstanceDraws","instancedDrawCommands","instancesRequested","readbacks","firstMatches","firstHash","secondMatches","secondHash","zeroMatches","zeroHash","returnMatches","returnHash","totalByteComparisons","divisorChangeChangedBytes","divisorChangeUnchangedBytes","returnBytesIdentical","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","divisorQueries","divisorQueryMatches","divisorQueryCategory0","divisorQueryCategory1","divisorQueryCategory2","divisorQueryCategory3","divisorQueryCategory4","divisorQueryCategory5","divisorQueryCategory6","divisorQueryCategory7","divisorQueryCategory8","divisorQueryCategory9","divisorQueryCategory10","divisorQueryCategory11","divisorQueryCategory12","divisorQueryCategory13","divisorQueryCategory14","divisorQueryCategory15","divisorQueryCategory16","divisorQueryCategory17","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,3,32,32,64,3,3,2,12,4,2,1,1,4,12,4,256,1360160389,256,1336155205,256,2464626629L,256,1360160389,1024,96,160,256,9,1,1,1,1,1,1,18,18,2,2,2,2,3,4,2,3,4,2,3,3,2,3,3,2,3,4,41};
    static final int[] VARIABLE={35,36,37,38,39,40,41,42,44,45,46,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73};
    static final int[] QUERY_EXPECTED={2,2,2,2,3,4,2,3,4,2,3,3,2,3,3,2,3,4};
    private native long[] observe(int uid,int pid,int tid);
    static boolean variable(int i){for(int x:VARIABLE)if(x==i)return true;return false;}
    static boolean observationComplete(long[] v){
        if(v==null||v.length!=FIELDS.length+41)return false;
        for(int i=0;i<FIELDS.length;i++)if(v[i]<0||v[i]>0xffffffffL||(!variable(i)&&v[i]!=EXPECTED[i]))return false;
        int matches=0;
        for(int i=0;i<18;i++){
            long q=v[56+i];if(q<1||q>5)return false;
            if(q==QUERY_EXPECTED[i])matches++;
        }
        if(matches!=v[55])return false;
        for(int i:new int[]{35,37,39,41,46,44,45})if(v[i]>256)return false;
        for(int i:new int[]{35,37,39,41})if(v[i]==256&&v[i+1]!=EXPECTED[i+1])return false;
        if(v[44]+v[45]!=256)return false;
        for(int i=0;i<41;i++)if(v[FIELDS.length+i]!=i+1)return false;
        return true;
    }
    static boolean exactPixels(long[] v){
        for(int i:new int[]{35,36,37,38,39,40,41,42,46,44,45})if(v[i]!=EXPECTED[i])return false;
        return true;
    }
    static final int MAX_CHECK_SITE=54;
    private int lastNativePhase=-1;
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
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackarminstancepixels");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==4){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=41&&v[1]>=1&&v[1]<=MAX_CHECK_SITE
                    &&v[2]>=0&&v[2]<=3&&v[3]>=0&&v[3]<=8&&((v[2]==3)==(v[3]==0)));
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                nativeDiagnostic.put("attributeIndex",v[2]);nativeDiagnostic.put("attributeProperty",v[3]);
            }
            need(v.length==FIELDS.length+41);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=41);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==41&&lastNativePhase==41&&nativeDiagnostic==null);
            need(observationComplete(v));
            ok=exactPixels(v);
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
