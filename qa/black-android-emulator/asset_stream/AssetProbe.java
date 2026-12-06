package org.blacklab.assetprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.content.res.AssetManager;
import android.content.res.AssetFileDescriptor;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import java.io.InputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.security.MessageDigest;
import org.json.JSONArray;
import org.json.JSONObject;

/** Read only two deterministic assets created specifically for this owned test APK. */
public final class AssetProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.assetprobe";
    static final String STORED="blacklab/stored.bin",DEFLATED="blacklab/deflated.bin";
    static final int SIZE=4096;
    final JSONArray trace=new JSONArray(),reads=new JSONArray();
    boolean identity,compressedFdRejected,descriptorVerified,fullEof,tailEof,tailBounded,independentStreams;
    String compressedError="none";
    int closes,fdOpens;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    void event(String s){trace.put(s);}
    static int value(int g,int i){return (g*67+(i%257)*19+(i/257)*13)&255;}
    static String digest(byte[] bytes)throws Exception{
        byte[] h=MessageDigest.getInstance("SHA-256").digest(bytes);
        char[] digits="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=digits[(h[i]&255)>>4];out[2*i+1]=digits[h[i]&15];}
        return new String(out);
    }
    byte[] readExact(InputStream in,int length)throws Exception{
        byte[] data=new byte[length];int at=0;
        while(at<length){int n=in.read(data,at,Math.min(137,length-at));need(n>0);at+=n;}
        return data;
    }
    void observe(String label,int g,int offset,byte[] data)throws Exception{
        need(offset>=0&&offset+data.length<=SIZE);
        int matches=0;for(int i=0;i<data.length;i++)if((data[i]&255)==value(g,offset+i))matches++;
        JSONObject row=new JSONObject();row.put("label",label);row.put("generation",g);row.put("offset",offset);
        row.put("length",data.length);row.put("matches",matches);row.put("otherBytes",data.length-matches);row.put("sha256",digest(data));
        reads.put(row);event(label);need(matches==data.length);
    }
    void stream(AssetManager am,String name,int gen,String label)throws Exception{
        try(InputStream in=am.open(name,AssetManager.ACCESS_STREAMING)){
            observe(label,gen,0,readExact(in,SIZE));need(in.read()==-1);event(label+"_eof");
        }
        closes++;event(label+"_closed");
    }
    InputStream fd(AssetManager am)throws Exception{
        AssetFileDescriptor a=am.openFd(STORED);
        try{
            need(a.getStartOffset()>0&&a.getDeclaredLength()==SIZE&&a.getLength()==SIZE&&a.getFileDescriptor().valid());
            descriptorVerified=true;InputStream in=a.createInputStream();fdOpens++;return in;
        }catch(Exception e){a.close();throw e;}
    }
    void skipExact(InputStream in,int n)throws Exception{
        int at=0;while(at<n){long k=in.skip(n-at);need(k>0&&k<=n-at);at+=(int)k;}
    }
    void execute()throws Exception{
        identity=owned();need(identity);event("identity");
        AssetManager am=getTargetContext().getAssets();
        stream(am,STORED,1,"stored_stream");
        stream(am,DEFLATED,2,"deflated_stream");
        AssetFileDescriptor unexpected=null;
        try{unexpected=am.openFd(DEFLATED);}
        catch(IOException e){
            compressedError=e instanceof FileNotFoundException?"FileNotFoundException":"IOException";
            compressedFdRejected=true;event("compressed_fd_rejected");
        }
        // A close failure after a successful open must not count as an open rejection.
        if(unexpected!=null){unexpected.close();throw new IllegalStateException();}
        need(compressedFdRejected);
        try(InputStream in=fd(am)){
            event("stored_fd_open");observe("stored_fd_full",1,0,readExact(in,SIZE));
            fullEof=in.read()==-1;need(fullEof);event("stored_fd_eof");
        }
        closes++;event("stored_fd_closed");
        try(InputStream a=fd(am);InputStream b=fd(am)){
            event("two_fd_open");skipExact(a,3584);skipExact(b,137);event("independent_skips");
            byte[] tail=new byte[1024];int n=a.read(tail,0,tail.length);
            // Do not infer EOF from a short read: accumulate only within the declared tail.
            need(n>0&&n<=512);int count=n;
            while(count<512){int k=a.read(tail,count,tail.length-count);need(k>0&&count+k<=512);count+=k;}
            tailBounded=count==512;need(tailBounded);
            observe("tail",1,3584,java.util.Arrays.copyOf(tail,count));
            tailEof=a.read(tail,0,tail.length)==-1&&a.read()==-1;need(tailEof);event("tail_eof");
            observe("middle",1,137,readExact(b,257));
            observe("middle_next",1,394,readExact(b,257));
            independentStreams=true;event("independent_positions_verified");
        }
        closes+=2;event("two_fd_closed");
    }
    @Override public void onStart(){
        boolean complete=false;JSONObject r=new JSONObject();
        try{execute();complete=true;}catch(Exception e){complete=false;}
        boolean ok=complete&&identity&&compressedFdRejected&&descriptorVerified&&fullEof&&tailEof&&tailBounded&&independentStreams
            &&closes==5&&fdOpens==3&&reads.length()==6;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);
            r.put("compressedFdRejected",compressedFdRejected);r.put("compressedError",compressedError);
            r.put("descriptorVerified",descriptorVerified);r.put("fullEof",fullEof);r.put("tailEof",tailEof);
            r.put("tailBounded",tailBounded);r.put("independentStreams",independentStreams);
            r.put("closes",closes);r.put("fdOpens",fdOpens);r.put("trace",trace);r.put("reads",reads);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
