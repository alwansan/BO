package org.blacklab.armthreadprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Looper;
import android.os.Process;
import android.system.Os;
import org.json.JSONArray;
import org.json.JSONObject;

/** Serial native pthread generations, each attached to the JVM only on its own thread. */
public final class ArmThreadProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armthreadprobe";
    static final String[] NATIVE_FIELDS={"machine","pointerBytes","uidMatches","pidMatches","callerEnvBefore",
        "created","workerFlags","joined","globalDeleted","callerEnvAfter","result1","result2"};
    final JSONArray trace=new JSONArray(),callbacks=new JSONArray(),workers=new JSONArray();
    Thread caller,firstWorker,secondWorker;
    int callerTid,activeGeneration,expectedStep,unexpected;
    boolean identity,libraryLoaded,distinctWorkers,callerRetained;
    private native long[] runWorker(int generation,int uid,int pid);
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        boolean advertised=false;
        for(String abi:Build.SUPPORTED_ABIS)if("arm64-v8a".equals(abi))advertised=true;
        try{return advertised&&PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    // Only the worker's own JNIEnv invokes this Java callback. No caller monitor is held across join.
    private synchronized int onWorker(int generation,int step,int nativeTid,int nonce)throws Exception{
        Thread here=Thread.currentThread();
        boolean right=generation==activeGeneration&&step==expectedStep&&step>=1&&step<=2
            &&generation>=1&&generation<=2&&nonce==generation*17+step*11
            &&here!=caller&&nativeTid==Process.myTid()&&nativeTid!=callerTid
            &&Looper.myLooper()==null;
        if(!right){unexpected++;throw new IllegalStateException();}
        if(generation==1){
            if(step==1){need(firstWorker==null);firstWorker=here;}else need(firstWorker==here);
        }else{
            if(step==1){need(secondWorker==null&&firstWorker!=null&&firstWorker!=here);secondWorker=here;distinctWorkers=true;}
            else need(secondWorker==here);
        }
        int result=generation*1000+step*100+nonce*3;
        JSONObject row=new JSONObject();row.put("generation",generation);row.put("step",step);row.put("nonce",nonce);
        row.put("result",result);row.put("threadIdentityVerified",true);
        callbacks.put(row);trace.put("callback_"+generation+"_"+step);expectedStep++;
        return result;
    }
    synchronized void begin(int g){need(activeGeneration==0);activeGeneration=g;expectedStep=1;trace.put("begin_"+g);}
    synchronized void finishWorker(int g,long[] row)throws Exception{
        need(row!=null&&row.length==NATIVE_FIELDS.length);
        JSONObject record=new JSONObject();record.put("generation",g);
        for(int i=0;i<row.length;i++)record.put(NATIVE_FIELDS[i],row[i]);
        workers.put(record);
        int r1=g*1000+100+(g*17+11)*3,r2=g*1000+200+(g*17+22)*3;
        need(row[0]==183&&row[1]==8&&row[2]==1&&row[3]==1&&row[4]==1&&row[5]==1&&row[6]==255
            &&row[7]==1&&row[8]==1&&row[9]==1&&row[10]==r1&&row[11]==r2
            &&expectedStep==3&&unexpected==0&&Thread.currentThread()==caller&&Process.myTid()==callerTid);
        activeGeneration=0;trace.put("joined_"+g);
    }
    void execute()throws Exception{
        identity=owned();need(identity);caller=Thread.currentThread();callerTid=Process.myTid();trace.put("identity");
        System.loadLibrary("blackarmthreads");libraryLoaded=true;trace.put("library_loaded");
        for(int g=1;g<=2;g++){
            begin(g);
            long[] result=runWorker(g,Process.myUid(),Process.myPid());
            finishWorker(g,result);
        }
        synchronized(this){
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==callerTid;
            need(callerRetained&&distinctWorkers&&activeGeneration==0&&callbacks.length()==4&&workers.length()==2);
            trace.put("caller_retained");
        }
    }
    @Override public void onStart(){
        boolean complete=false;JSONObject r=new JSONObject();
        try{execute();complete=true;}catch(Exception|LinkageError e){complete=false;}
        boolean ok=complete&&identity&&libraryLoaded&&distinctWorkers&&callerRetained&&unexpected==0&&activeGeneration==0;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",libraryLoaded);
            r.put("distinctWorkers",distinctWorkers);r.put("callerRetained",callerRetained);
            r.put("unexpected",unexpected);r.put("activeGeneration",activeGeneration);
            r.put("trace",trace);r.put("workers",workers);r.put("callbacks",callbacks);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
