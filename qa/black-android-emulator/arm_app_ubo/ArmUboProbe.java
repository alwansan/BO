package org.blacklab.armuboprobe;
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
/** Bounded native ES3 std140 reflection, indexed uniform ranges and isolated patch. */
public final class ArmUboProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armuboprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","compiledShaders","linkedProgram","targetTextureCreated","framebufferComplete","uniformBlockBytes","uniformMembers","fragmentBlockVerified","initialBlockBindingZero","leftOffset","rightOffset","memberLayoutVerified","offsetAlignment","alignmentAdmitted","emptyVaoCreated","uniformBufferCreated","bufferBytes","initialUploadBytes","firstRangeOffset","secondRangeOffset","rangeBytes","initialIndexedBindingsZero","rangeBindings","blockRemaps","indexedRangeChecks","genericUnboundChecks","blockBindingChecks","subDataUpdates","subDataBytes","draws","readbacks","firstMatches","firstHash","secondMatches","secondHash","patchedMatches","patchedHash","returnMatches","returnHash","totalByteComparisons","returnBytesIdentical","secondRightUnchangedBytes","secondLeftChangedRgbBytes","secondLeftUnchangedAlphaBytes","indexedBindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,32,2,1,1,0,16,1,0,1,1,1,8224,8224,4096,8192,32,1,2,3,8,4,4,1,16,4,4,256,518825605,256,2407732741L,256,628976709,256,518825605,1024,256,128,96,32,2,7,1,1,1,1,1,1,42};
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
            System.loadLibrary("blackarmubo");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+42);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=42);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==42);
            for(int i=0;i<FIELDS.length;i++){
                if("offsetAlignment".equals(FIELDS[i]))need(v[i]>0&&v[i]<=4096&&4096%v[i]==0&&8192%v[i]==0);
                else need(v[i]==EXPECTED[i]);
            }
            for(int i=0;i<42;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
