package org.blacklab.armheapprobe;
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
/** Bounded app-owned heap initialization, aligned allocation, resizing and retirement. */
public final class ArmHeapProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armheapprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","callocCreated","zeroMatches","aInitialBytes","invalidAlignmentRejected","invalidOutputUnchanged","alignedCreated","alignment","alignmentVerified","bBytes","growSucceeded","aGrownBytes","shrinkSucceeded","aShrunkBytes","aInitialMatches","aInitialHash","bInitialMatches","bInitialHash","aGrowPrefixMatches","aGrowPrefixHash","bAfterGrowMatches","bAfterGrowHash","aGrownMatches","aGrownHash","aShrinkPrefixMatches","aShrinkPrefixHash","bAfterShrinkMatches","bAfterShrinkHash","bAfterAFreeMatches","bAfterAFreeHash","totalBytesWritten","totalByteComparisons","aFreed","bFreed","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,323,323,1,1,1,256,1,513,1,1001,1,127,323,256182028,513,1798435692,323,256182028,513,1798435692,1001,344729579,127,2177569618L,513,1798435692,513,1798435692,1837,4149,1,1,1,15};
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
            System.loadLibrary("blackarmheap");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+15);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=15);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==15);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<15;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
