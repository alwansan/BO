package org.blacklab.armpackprobe;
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
/** Bounded native ES3 pixel-pack offsets, fences and read maps. */
public final class ArmPackProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armpackprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","targetTextureCreated","framebufferComplete","packBufferCreated","packBufferBytes","packStateVerified","clearEpochs","offsetReadbacks","fencesCreated","fencesSignaled","readMaps","fullBufferComparisons","guardByteComparisons","untouchedSecondSlotComparisons","retainedFirstSlotComparisons","generation1Matches","generation1Hash","generation2Matches","generation2Hash","unmaps","fencesDeleted","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,576,1,2,2,2,2,2,1152,128,256,256,256,1885240317,256,1133855373,2,2,3,1,1,1,1,1,1,33};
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
            System.loadLibrary("blackarmpack");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+33);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=33);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==33);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<33;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
