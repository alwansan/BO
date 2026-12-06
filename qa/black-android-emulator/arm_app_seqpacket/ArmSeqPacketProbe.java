package org.blacklab.armseqpacketprobe;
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
/** Only an anonymous app-owned local sequenced-packet pair on the original JNI caller. */
public final class ArmSeqPacketProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armseqpacketprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","pairCreated","socketTypes","fdFlags","peerIdentities","initialIdleA","initialIdleB","sendFirst","sendOversized","sendThird","peekBytes","peekHash","firstBytes","firstHash","truncatedReportedBytes","truncatedCopiedBytes","truncatedHash","truncationFlag","tailUntouched","thirdBytes","thirdHash","drainedB","shutdownA","eofB","reverseSent","reverseBytes","reverseHash","drainedA","shutdownB","eofA","closedA","closedB","callerRetained","tidMatches","eventCount"};
    static long checksum(int g,int n){long h=2166136261L;for(int i=0;i<n;i++)h=((h^((g*71+i*29+(i>>2)*17)&255))*16777619L)&0xffffffffL;return h;}
    static final long[] EXPECTED={183,8,1,1,1,2,2,2,1,1,37,113,41,37,checksum(1,37),37,checksum(1,37),113,29,checksum(2,29),1,1,41,checksum(3,41),1,1,1,23,23,checksum(4,23),1,1,1,1,1,1,1,19};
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
            System.loadLibrary("blackarmseqpacket");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+19);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=19);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==19);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<19;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
