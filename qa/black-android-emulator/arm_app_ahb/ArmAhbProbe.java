package org.blacklab.armahbprobe;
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
/** Bounded native HardwareBuffer CPU layout and retained reference lifetime. */
public final class ArmAhbProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armahbprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","supported","allocated","width","height","layers","rgbaFormatVerified","cpuUsageVerified","descriptionsVerified","strideBoundsVerified","retainedDescriptionMatches","extraReferenceAcquired","originalReferenceReleased","retainedReferenceReleased","planeWriteLocks","singlePlaneLayouts","pixelStrideMatches","rowStrideMatches","directReadLocks","unlocks","generation1BytesWritten","generation1Matches","generation1Hash","generation2BytesWritten","generation2Matches","generation2Hash","totalLogicalBytesWritten","totalLogicalByteComparisons","callerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,1,1,17,9,1,1,1,2,2,1,1,1,1,2,2,2,2,2,4,612,612,1892454773,612,612,2474602265L,1224,1224,1,21};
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
            System.loadLibrary("blackarmahb");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+21);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=21);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==21);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<21;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
