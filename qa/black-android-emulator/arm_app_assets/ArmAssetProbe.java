package org.blacklab.armassetprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.content.res.AssetManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import java.security.MessageDigest;
import org.json.JSONArray;
import org.json.JSONObject;

public final class ArmAssetProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armassetprobe";
    static final String[] META={"machine","pointerBytes","uidMatches","pidMatches","flags","closes",
        "seekSet","seekCur","seekEnd","rewind","eof","tailBytes","randomLength","bufferLength","tidMatches"};
    static final String[] LABELS={"first","set_window","cur_back_window","tail","rewind_window","whole_buffer"};
    static final int[] OFFSETS={0,1024,1152,4023,0,0},LENGTHS={257,257,129,73,137,4096};
    final JSONArray trace=new JSONArray(),phases=new JSONArray();
    boolean identity,libraryLoaded;
    private static native byte[][] observe(AssetManager manager,int generation,int uid,int pid,int tid,long[] meta);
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
    static int value(int g,int i){return (g*67+(i%257)*19+(i/257)*13)&255;}
    static String digest(byte[] bytes)throws Exception{
        byte[] h=MessageDigest.getInstance("SHA-256").digest(bytes);
        char[] digits="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=digits[(h[i]&255)>>4];out[2*i+1]=digits[h[i]&15];}
        return new String(out);
    }
    void phase(AssetManager manager,int g)throws Exception{
        trace.put("begin_"+g);
        JSONObject p=new JSONObject();p.put("generation",g);phases.put(p);
        long[] meta=new long[META.length];
        Thread caller=Thread.currentThread();int uid=Process.myUid(),pid=Process.myPid(),tid=Process.myTid();
        byte[][] rows=observe(manager,g,uid,pid,tid,meta);
        boolean retained=Thread.currentThread()==caller&&Process.myUid()==uid&&Process.myPid()==pid&&Process.myTid()==tid;
        p.put("javaCallerRetained",retained);
        JSONObject nativeData=new JSONObject();p.put("native",nativeData);
        for(int i=0;i<meta.length;i++)nativeData.put(META[i],meta[i]);
        JSONArray reads=new JSONArray();p.put("reads",reads);
        need(rows!=null&&rows.length==6);
        long[] expected={183,8,1,1,32767,2,1024,1152,4023,0,0,73,4096,4096,1};
        need(retained&&java.util.Arrays.equals(meta,expected));trace.put("native_complete_"+g);
        for(int i=0;i<rows.length;i++){
            byte[] data=rows[i];need(data!=null&&data.length==LENGTHS[i]);int matches=0;
            for(int j=0;j<data.length;j++)if((data[j]&255)==value(g,OFFSETS[i]+j))matches++;
            JSONObject r=new JSONObject();r.put("label",LABELS[i]);r.put("offset",OFFSETS[i]);
            r.put("length",data.length);r.put("matches",matches);r.put("otherBytes",data.length-matches);r.put("sha256",digest(data));
            reads.put(r);need(matches==data.length);
        }
        trace.put("bytes_verified_"+g);
    }
    void execute()throws Exception{
        identity=owned();need(identity);trace.put("identity");
        System.loadLibrary("blackarmassets");libraryLoaded=true;trace.put("library_loaded");
        AssetManager manager=getTargetContext().getAssets();need(manager!=null);
        phase(manager,1);phase(manager,2);trace.put("complete");
    }
    @Override public void onStart(){
        boolean complete=false;JSONObject r=new JSONObject();
        try{execute();complete=true;}catch(Exception|LinkageError e){complete=false;}
        boolean ok=complete&&identity&&libraryLoaded&&phases.length()==2&&trace.length()==9;
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",libraryLoaded);
            r.put("phases",phases);r.put("trace",trace);}catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
