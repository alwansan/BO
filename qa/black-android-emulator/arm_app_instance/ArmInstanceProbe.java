package org.blacklab.arminstanceprobe;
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
/** Bounded native ES3 instance divisors and zero-instance draw. */
public final class ArmInstanceProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.arminstanceprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","compiledShaders","linkedProgram","targetTextureCreated","framebufferComplete","vertexArrayCreated","initialAttributeStateVerified","vertexBuffersCreated","positionBytesUploaded","instanceOffsetBytesUploaded","instanceColorBytesUploaded","attributeSetups","initialDivisorSetups","divisorChanges","attributeCaptureChecks","globalArrayBufferZeroChecks","divisor2Draws","divisor1Draws","zeroInstanceDraws","instancedDrawCommands","instancesRequested","readbacks","firstMatches","firstHash","secondMatches","secondHash","zeroMatches","zeroHash","returnMatches","returnHash","totalByteComparisons","divisorChangeChangedBytes","divisorChangeUnchangedBytes","returnBytesIdentical","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,3,32,32,64,3,3,2,12,4,2,1,1,4,12,4,256,1360160389,256,1336155205,256,2464626629L,256,1360160389,1024,96,160,256,9,1,1,1,1,1,1,41};
    private static native long[] observe(int uid,int pid,int tid);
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
        try{
            identity=owned();need(identity);
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackarminstance");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+41);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=41);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==41);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<41;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
