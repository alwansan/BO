package org.blacklab.armsyncprobe;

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

/** One native producer (caller) and one worker, no JNI worker attachment required. */
public final class ArmSyncProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armsyncprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","monotonicClock",
        "workerDistinct","workerIdentity","emptyWake","timeoutVerified","timeoutMs","consumed","pending",
        "matches1","matches2","hash1","hash2","created","joined","workerCondDestroyed","callerCondDestroyed",
        "mutexDestroyed","condAttrDestroyed","callerUnlocked","eventCount","tidMatches"};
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
    static long hash(int g){
        long h=2166136261L;
        for(int i=0;i<1024;i++)h=((h^((g*71+i*13+(i/17)*29)&255))*16777619L)&0xffffffffL;
        return h;
    }
    @Override public void onStart(){
        boolean ok=false,identity=false,loaded=false,callerRetained=false;
        JSONObject r=new JSONObject(),nativeData=new JSONObject();JSONArray trace=new JSONArray();
        try{
            identity=owned();need(identity);
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackarmsync");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid;
            need(v!=null&&v.length==40);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            for(int i=25;i<v.length;i++)trace.put(v[i]);
            long[] expected={183,8,1,1,1,1,1,1,1,v[9],2,0,1024,1024,hash(1),hash(2),1,1,1,1,1,1,1,15,1};
            for(int i=0;i<25;i++)need(v[i]==expected[i]);
            need(v[9]>=200&&v[9]<=5000&&callerRetained);
            for(int i=0;i<15;i++)need(v[25+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
