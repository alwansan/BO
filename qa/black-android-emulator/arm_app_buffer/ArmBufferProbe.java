package org.blacklab.armbufferprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import java.nio.ByteBuffer;
import org.json.JSONArray;
import org.json.JSONObject;

/** Two disjoint owned direct slices, synchronous JNI only. */
public final class ArmBufferProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.armbufferprobe";
    static final int SIZE=257, CAP=1024, FIRST=113, SECOND=511;
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","capacity","addressPresent",
        "readOnly","status","readMatches","written","hashBefore","hashAfter","tidMatches"};
    private static native long[] observe(ByteBuffer buffer,int generation,int uid,int pid,int tid);
    final JSONArray phases=new JSONArray(),trace=new JSONArray();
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

    static int input(int g,int i){return (g*71+i*13+(i/17)*29)&255;}
    static int output(int g,int i){return input(g,i)^((g*43+i*7)&255);}
    static long hash(int g,boolean changed){
        long h=2166136261L;
        for(int i=0;i<SIZE;i++)h=((h^(changed?output(g,i):input(g,i)))*16777619L)&0xffffffffL;
        return h;
    }
    static int expected(int i,boolean a,boolean b){
        if(i>=FIRST&&i<FIRST+SIZE)return a?output(1,i-FIRST):input(1,i-FIRST);
        if(i>=SECOND&&i<SECOND+SIZE)return b?output(2,i-SECOND):input(2,i-SECOND);
        return (i*17+29)&255;
    }
    static ByteBuffer full(ByteBuffer owner){ByteBuffer d=owner.duplicate();d.clear();return d;}
    static ByteBuffer slice(ByteBuffer owner,int start,int count){
        ByteBuffer d=full(owner);d.position(start);d.limit(start+count);return d.slice();
    }
    static int ownerMatches(ByteBuffer owner,boolean a,boolean b){
        ByteBuffer d=full(owner);int matches=0;
        for(int i=0;i<CAP;i++)if((d.get(i)&255)==expected(i,a,b))matches++;
        return matches;
    }
    static int heapMatches(ByteBuffer heap){
        int matches=0;
        for(int i=0;i<SIZE;i++)if((heap.get(i)&255)==input(2,i))matches++;
        return matches;
    }
    void phase(String label,ByteBuffer owner,ByteBuffer b,int gen,int status,long capacity,int address,int ro,
            boolean aChanged,boolean bChanged,ByteBuffer heap)throws Exception{
        int position=b.position(),limit=b.limit(),cap=b.capacity();
        boolean direct=b.isDirect(),readonly=b.isReadOnly();
        need(position==0&&limit==cap&&direct==(address==1)&&readonly==(ro==1));
        Thread caller=Thread.currentThread();int tid=Process.myTid();
        long[] v=observe(b,gen,Process.myUid(),Process.myPid(),tid);
        need(v!=null&&v.length==FIELDS.length);
        JSONObject n=new JSONObject(),p=new JSONObject();
        for(int i=0;i<FIELDS.length;i++)n.put(FIELDS[i],v[i]);
        boolean state=b.position()==position&&b.limit()==limit&&b.capacity()==cap
            &&b.isDirect()==direct&&b.isReadOnly()==readonly&&owner.position()==17&&owner.limit()==1000
            &&owner.capacity()==CAP&&Thread.currentThread()==caller&&Process.myTid()==tid;
        int ownerCount=ownerMatches(owner,aChanged,bChanged);
        int heapCount=heap==null?0:heapMatches(heap);
        p.put("phase",label);p.put("native",n);p.put("ownerMatches",ownerCount);
        p.put("heapMatches",heapCount);p.put("javaStateVerified",state);phases.put(p);
        long[] expected={183,8,1,1,capacity,address,ro,status,status==4?SIZE:0,status==4?SIZE:0,
            status==4?hash(gen,false):0,status==4?hash(gen,true):0,1};
        for(int i=0;i<FIELDS.length;i++)need(v[i]==expected[i]);
        need(ownerCount==CAP&&heapCount==(heap==null?0:SIZE)&&state);
        trace.put(label+"_checked");
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean identity=false,loaded=false,ok=false;
        try{
            identity=owned();need(identity);trace.put("identity");
            System.loadLibrary("blackarmbuffer");loaded=true;trace.put("library_loaded");
            ByteBuffer owner=ByteBuffer.allocateDirect(CAP);
            for(int i=0;i<CAP;i++)owner.put(i,(byte)expected(i,false,false));
            owner.position(17);owner.limit(1000);
            ByteBuffer a=slice(owner,FIRST,SIZE),b=slice(owner,SECOND,SIZE);
            ByteBuffer shortView=slice(owner,SECOND,SIZE-1),readOnly=b.asReadOnlyBuffer();
            ByteBuffer heap=ByteBuffer.allocate(SIZE);
            for(int i=0;i<SIZE;i++)heap.put(i,(byte)input(2,i));
            trace.put("owner_initialized");
            phase("heap",owner,heap,2,1,-1,0,0,false,false,heap);
            phase("short",owner,shortView,2,2,SIZE-1,1,0,false,false,null);
            phase("readonly",owner,readOnly,2,3,SIZE,1,1,false,false,null);
            phase("first",owner,a,1,4,SIZE,1,0,true,false,null);
            phase("second",owner,b,2,4,SIZE,1,0,true,true,null);
            trace.put("complete");ok=phases.length()==5&&trace.length()==9;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);
            r.put("libraryLoaded",loaded);r.put("phases",phases);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
