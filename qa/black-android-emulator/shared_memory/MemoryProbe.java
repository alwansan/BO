package org.blacklab.memoryprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.os.SharedMemory;
import android.system.ErrnoException;
import android.system.Os;
import android.system.OsConstants;
import java.nio.ByteBuffer;
import java.nio.ReadOnlyBufferException;
import java.security.MessageDigest;
import org.json.JSONArray;
import org.json.JSONObject;

/** One owned anonymous shared region, serial same-process mapping lifetime. */
public final class MemoryProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.memoryprobe";
    static final int SIZE=4096;
    final JSONArray trace=new JSONArray(),reads=new JSONArray();
    SharedMemory region;
    ByteBuffer rw,ro;
    boolean identity,regionCreated,rwMapped,protectRead,newRwRejected,roMapped,roWriteRejected,
        ownerClosed,rwUnmapped,roUnmapped;
    String mapError="none";
    int writes,readCount;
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
    static int value(int gen,int i){return (gen*73+i*17+(i>>>8)*29)&255;}
    static boolean mapped(ByteBuffer b,boolean readOnly){
        return b!=null&&b.isDirect()&&b.isReadOnly()==readOnly&&b.capacity()==SIZE&&b.limit()==SIZE;
    }
    void write(int gen,String label){
        need(mapped(rw,false));
        for(int i=0;i<SIZE;i++)rw.put(i,(byte)value(gen,i));
        writes++;event(label);
    }
    static String digest(byte[] bytes)throws Exception{
        byte[] h=MessageDigest.getInstance("SHA-256").digest(bytes);
        char[] digits="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=digits[(h[i]&255)>>4];out[2*i+1]=digits[h[i]&15];}
        return new String(out);
    }
    void read(ByteBuffer map,boolean readOnly,int gen,String label)throws Exception{
        need(mapped(map,readOnly));byte[] data=new byte[SIZE];int matches=0;
        for(int i=0;i<SIZE;i++){data[i]=map.get(i);if((data[i]&255)==value(gen,i))matches++;}
        JSONObject row=new JSONObject();row.put("label",label);row.put("generation",gen);
        row.put("readOnly",map.isReadOnly());row.put("direct",map.isDirect());row.put("size",map.capacity());
        row.put("matches",matches);row.put("otherBytes",SIZE-matches);row.put("sha256",digest(data));
        reads.put(row);readCount++;event(label);need(matches==SIZE);
    }
    void execute()throws Exception{
        identity=owned();need(identity);event("identity");
        region=SharedMemory.create("blacklab-owned",SIZE);
        regionCreated=region!=null&&region.getSize()==SIZE;need(regionCreated);event("create");
        rw=region.mapReadWrite();rwMapped=mapped(rw,false);need(rwMapped);event("map_rw");
        write(1,"write_1");read(rw,false,1,"read_rw_1");
        protectRead=region.setProtect(OsConstants.PROT_READ);need(protectRead);event("protect_read");
        ByteBuffer unexpected=null;
        try{unexpected=region.mapReadWrite();}
        catch(ErrnoException e){
            mapError=e.errno==OsConstants.EACCES?"EACCES":e.errno==OsConstants.EPERM?"EPERM":"other";
            newRwRejected="EACCES".equals(mapError)||"EPERM".equals(mapError);
            event("new_rw_rejected");
        }finally{if(unexpected!=null)SharedMemory.unmap(unexpected);}
        need(newRwRejected);
        ro=region.mapReadOnly();roMapped=mapped(ro,true)&&ro!=rw;need(roMapped);event("map_ro");
        read(ro,true,1,"read_ro_1");
        try{ro.put(0,(byte)(value(1,0)^255));}
        catch(ReadOnlyBufferException e){roWriteRejected=true;event("ro_put_rejected");}
        need(roWriteRejected);
        read(ro,true,1,"read_ro_1_unchanged");
        // Existing writable mapping was created before protection reduction, as documented.
        write(2,"write_2");read(ro,true,2,"read_ro_2");
        region.close();region=null;ownerClosed=true;event("close_owner");
        read(ro,true,2,"read_ro_after_close");
        write(3,"write_3_after_close");
        read(rw,false,3,"read_rw_3");read(ro,true,3,"read_ro_3");
        SharedMemory.unmap(ro);ro=null;roUnmapped=true;event("unmap_ro");
        SharedMemory.unmap(rw);rw=null;rwUnmapped=true;event("unmap_rw");
    }
    @Override public void onStart(){
        boolean complete=false;JSONObject r=new JSONObject();
        try{execute();complete=true;}catch(Exception e){complete=false;}
        finally{
            if(ro!=null)try{SharedMemory.unmap(ro);}catch(Exception ignored){}
            if(rw!=null)try{SharedMemory.unmap(rw);}catch(Exception ignored){}
            if(region!=null)try{region.close();}catch(Exception ignored){}
        }
        boolean ok=complete&&identity&&regionCreated&&rwMapped&&protectRead&&newRwRejected&&roMapped&&roWriteRejected
            &&ownerClosed&&rwUnmapped&&roUnmapped&&writes==3&&readCount==7;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("regionCreated",regionCreated);
            r.put("rwMapped",rwMapped);r.put("protectRead",protectRead);r.put("newRwRejected",newRwRejected);
            r.put("roMapped",roMapped);r.put("roWriteRejected",roWriteRejected);r.put("ownerClosed",ownerClosed);
            r.put("rwUnmapped",rwUnmapped);r.put("roUnmapped",roUnmapped);r.put("mapError",mapError);
            r.put("size",SIZE);r.put("writes",writes);r.put("readCount",readCount);r.put("trace",trace);r.put("reads",reads);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
