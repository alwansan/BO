package org.blacklab.armbridgeprobe;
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

/** Owned ARM64-only JNI test; outer x86_64 guest admission is mandatory. */
public final class ArmBridgeProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armbridgeprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","cpuIterations","hostChecksum","guestChecksum","callbackResolved","firstCallbackReturn","secondCallbackReturn","nativeCallerRetained","eventCount"};
    static final long[] EXPECTED={183,8,1,1,1,4096,4142101520L,2425424578L,1,4142101537L,2425424612L,1,7};
    static Thread caller;
    static int callerUid,callerPid,callerTid,callbackCount;
    static boolean callbacksOnCaller;
    private static native long[] observe(int uid,int pid,int tid);
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static int abiCode(String s){return "x86_64".equals(s)?62:"arm64-v8a".equals(s)?183:0;}
    static int unameCode(String s){return "x86_64".equals(s)?62:"aarch64".equals(s)?183:0;}
    boolean owned(){
        Context c=getTargetContext();int uid=Process.myUid();boolean arm=false;
        for(String abi:Build.SUPPORTED_ABIS)if("arm64-v8a".equals(abi))arm=true;
        return PACKAGE.equals(c.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==c.getApplicationInfo().uid&&Process.is64Bit()&&arm;
    }
    private static long callback(int token,long value){
        boolean ok=Thread.currentThread()==caller&&Process.myUid()==callerUid
            &&Process.myPid()==callerPid&&Process.myTid()==callerTid;
        callbacksOnCaller=callbacksOnCaller&&ok;
        need(ok&&token==callbackCount+1&&token<=2&&value==(token==1?4142101520L:2425424578L));
        callbackCount++;return value+17L*token;
    }
    @Override public void onStart(){
        boolean ok=false,identity=false,loaded=false,retained=false;
        int primary=0,uname=0;String phase="identity",failure="none";
        JSONObject r=new JSONObject(),nativeData=new JSONObject();JSONArray trace=new JSONArray();
        callbackCount=0;callbacksOnCaller=true;
        try{
            primary=Build.SUPPORTED_ABIS.length==0?0:abiCode(Build.SUPPORTED_ABIS[0]);
            uname=unameCode(Os.uname().machine);identity=owned()&&primary!=0&&uname!=0;need(identity);
            caller=Thread.currentThread();callerUid=Process.myUid();callerPid=Process.myPid();callerTid=Process.myTid();
            phase="library_load";System.loadLibrary("blackarmbridge");loaded=true;
            phase="jni_call";long[] v=observe(callerUid,callerPid,callerTid);
            phase="java_verification";
            retained=Thread.currentThread()==caller&&Process.myTid()==callerTid&&Process.myPid()==callerPid
                &&Process.myUid()==callerUid&&owned();
            need(v!=null&&v.length==FIELDS.length+7);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=7);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(retained&&callbacksOnCaller&&callbackCount==2&&events==7);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<7;i++)need(v[FIELDS.length+i]==i+1);
            phase="complete";ok=true;
        }catch(LinkageError e){failure="linkage_error";}
        catch(Exception e){failure="runtime_error";}
        finally{caller=null;}
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("phase",phase);r.put("failureClass",failure);
            r.put("identityVerified",identity);r.put("libraryLoaded",loaded);r.put("javaCallerRetained",retained);
            r.put("callbacksVerified",callbackCount==2&&callbacksOnCaller);
            r.put("callbackCount",callbackCount);r.put("appPrimaryAbiCode",primary);r.put("appUnameCode",uname);
            r.put("native",nativeData);r.put("trace",trace);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
