package org.blacklab.armfilemapprobe;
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
/** Only an app-owned temporary cache file and original JNI caller. */
public final class ArmFileMapProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armfilemapprobe";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","pageBytes","fileBytes","dirOwned","fileOwned","initialSizeVerified","initialWriteBytes","maps","privateInitialMatches","privateInitialHash","sharedInitialMatches","sharedInitialHash","privateWriteBytes","privateModifiedMatches","privateModifiedHash","sharedAfterPrivateMatches","sharedAfterPrivateHash","fileAfterPrivateMatches","fileAfterPrivateHash","privateUnmapped","ownerClosed","sharedAfterCloseMatches","sharedAfterCloseHash","sharedWriteBytes","sharedModifiedMatches","sharedModifiedHash","syncSucceeded","reopenedSameFile","firstPageMatches","firstPageHash","middlePageMatches","middlePageHash","lastPageMatches","lastPageHash","eofVerified","readerClosed","sharedUnmapped","unlinked","absentVerified","dirClosed","callerRetained","tidMatches","eventCount"};
    static long hash(int p,int g){long h=2166136261L;for(int i=0;i<p;i++)h=((h^((g*67+i*13+(i/17)*29)&255))*16777619L)&0xffffffffL;return h;}
    static long[] expected(int p){return new long[]{183,8,1,1,p,3*p,1,1,1,3*p,2,p,hash(p,21),p,hash(p,21),p,p,hash(p,22),p,hash(p,21),p,hash(p,21),1,1,p,hash(p,21),p,p,hash(p,23),1,1,p,hash(p,11),p,hash(p,23),p,hash(p,31),1,1,1,1,1,1,1,1,19};}
    private static native long[] observe(int uid,int pid,int tid,String cacheDir);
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
            System.loadLibrary("blackarmfilemap");loaded=true;
            long[] v=observe(Process.myUid(),Process.myPid(),tid,getTargetContext().getCacheDir().getAbsolutePath());
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null&&v.length==FIELDS.length+19);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=19);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==19);
            need(v[4]==4096||v[4]==16384);long[] expected=expected((int)v[4]);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==expected[i]);
            for(int i=0;i<19;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
