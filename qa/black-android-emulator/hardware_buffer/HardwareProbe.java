package org.blacklab.hwbuffer;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import android.hardware.HardwareBuffer;
import android.os.Parcel;
import org.json.JSONArray;
import org.json.JSONObject;

/** One allocation, distinct Parcel alias, serial CPU mappings and explicit close. */
public final class HardwareProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.hwbuffer";
    static final int W=13,H=9,COUNT=W*H*4;
    static final long USAGE=HardwareBuffer.USAGE_CPU_READ_OFTEN|HardwareBuffer.USAGE_CPU_WRITE_OFTEN;
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","width","height","layers","format","cpuUsageVerified","descStride","lockCode","planeCount","pixelStride","rowStride","bytesWritten","bytesMatched","hash","unlockCode","acquired","released"};
    private static native long[] observe(HardwareBuffer b,int gen,boolean write,int uid,int pid);
    final JSONArray phases=new JSONArray(),trace=new JSONArray();
    int stride=-1,closes;
    boolean supported,aliasDistinct,sameBufferId,ownerClosed,aliasSurvived,aliasClosed,parcelRecycled;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }


    static boolean metadata(HardwareBuffer b){
        return b!=null&&!b.isClosed()&&b.getWidth()==W&&b.getHeight()==H&&b.getLayers()==1
            &&b.getFormat()==HardwareBuffer.RGBA_8888&&(b.getUsage()&USAGE)==USAGE;
    }
    static long hash(int g){
        long h=2166136261L;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<4;c++)
            h=((h^((g*71+x*13+y*29+c*37)&255))*16777619L)&0xffffffffL;
        return h;
    }
    void phase(String label,HardwareBuffer b,int gen,boolean write)throws Exception{
        need(metadata(b));Thread caller=Thread.currentThread();int tid=Process.myTid();
        long[] v=observe(b,gen,write,Process.myUid(),Process.myPid());
        need(v!=null&&v.length==FIELDS.length);
        JSONObject n=new JSONObject(),p=new JSONObject();
        for(int i=0;i<FIELDS.length;i++)n.put(FIELDS[i],v[i]);
        boolean retained=metadata(b)&&Thread.currentThread()==caller&&Process.myTid()==tid;
        p.put("phase",label);p.put("native",n);p.put("callerAndWrapperRetained",retained);phases.put(p);
        if(stride<0){need(v[9]>=W&&v[9]<=4096);stride=(int)v[9];}
        long[] expected={62,8,1,1,W,H,1,1,1,stride,0,1,4,4L*stride,
            write?COUNT:0,write?0:COUNT,write?0:hash(gen),0,1,1};
        for(int i=0;i<FIELDS.length;i++)need(v[i]==expected[i]);
        need(retained);trace.put(label+"_checked");
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean identity=false,loaded=false,ok=false;
        HardwareBuffer owner=null,alias=null;
        try{
            identity=owned();need(identity);trace.put("identity");
            System.loadLibrary("blackhardware");loaded=true;trace.put("library_loaded");
            supported=HardwareBuffer.isSupported(W,H,HardwareBuffer.RGBA_8888,1,USAGE);need(supported);trace.put("supported");
            owner=HardwareBuffer.create(W,H,HardwareBuffer.RGBA_8888,1,USAGE);need(metadata(owner));trace.put("allocated");
            long id=owner.getId();
            phase("owner_write_1",owner,1,true);
            Parcel p=Parcel.obtain();
            try{owner.writeToParcel(p,0);p.setDataPosition(0);alias=HardwareBuffer.CREATOR.createFromParcel(p);}
            finally{p.recycle();parcelRecycled=true;}
            aliasDistinct=alias!=owner&&metadata(alias);need(aliasDistinct);
            sameBufferId=alias.getId()==id&&owner.getId()==id;need(sameBufferId);trace.put("parcel_alias_verified");
            phase("alias_read_1",alias,1,false);
            phase("alias_write_2",alias,2,true);
            phase("owner_read_2",owner,2,false);
            owner.close();closes++;ownerClosed=owner.isClosed();need(ownerClosed);trace.put("owner_closed");
            aliasSurvived=metadata(alias)&&alias.getId()==id;need(aliasSurvived);
            phase("alias_read_2_after_close",alias,2,false);
            alias.close();closes++;aliasClosed=alias.isClosed();need(aliasClosed);trace.put("alias_closed");
            trace.put("complete");ok=phases.length()==5&&trace.length()==13&&closes==2;
        }catch(Exception|LinkageError e){ok=false;}
        finally{
            if(owner!=null&&!owner.isClosed())owner.close();
            if(alias!=null&&!alias.isClosed())alias.close();
        }
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("supported",supported);r.put("aliasDistinct",aliasDistinct);r.put("sameBufferId",sameBufferId);
            r.put("ownerClosed",ownerClosed);r.put("aliasSurvived",aliasSurvived);r.put("aliasClosed",aliasClosed);
            r.put("parcelRecycled",parcelRecycled);r.put("closes",closes);r.put("phases",phases);r.put("trace",trace);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
