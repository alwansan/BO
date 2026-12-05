package org.blacklab.checkpointprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import android.util.AtomicFile;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.security.MessageDigest;
import java.util.Arrays;
import org.json.JSONObject;

/** One operation per isolated instrumentation process; no external files or concurrent writer. */
public final class CheckpointProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.checkpointprobe";
    static final String NAME="checkpoint.bin";
    static final int SIZE=512,PARTIAL=73,MAGIC=0x424c4350;
    private String phase="other";

    @Override public void onCreate(Bundle args){
        super.onCreate(args);
        String v=args==null?null:args.getString("phase");
        if("seed".equals(v)||"rollback".equals(v)||"replace".equals(v)||"verify".equals(v)) phase=v;
        start();
    }
    static byte[] record(int generation){
        byte[] data=new byte[SIZE];
        ByteBuffer.wrap(data).putInt(MAGIC).putInt(generation);
        for(int i=8;i<SIZE;i++)data[i]=(byte)((37*i+19*generation+(i>>2))&255);
        return data;
    }
    static String digest(byte[] data) throws Exception{
        byte[] hash=MessageDigest.getInstance("SHA-256").digest(data);
        char[] hex="0123456789abcdef".toCharArray(),out=new char[hash.length*2];
        for(int i=0;i<hash.length;i++){out[i*2]=hex[(hash[i]&255)>>4];out[i*2+1]=hex[hash[i]&15];}
        return new String(out);
    }
    static byte[] boundedRead(InputStream input) throws IOException{
        ByteArrayOutputStream bytes=new ByteArrayOutputStream(SIZE);
        byte[] chunk=new byte[128];int count;
        while((count=input.read(chunk))!=-1){
            if(count==0||bytes.size()+count>SIZE)throw new IOException("record_size");
            bytes.write(chunk,0,count);
        }
        return bytes.toByteArray();
    }
    static boolean clean(File dir){
        String[] names=dir.list();
        return names!=null&&names.length==1&&NAME.equals(names[0])&&new File(dir,NAME).isFile();
    }
    // Check directory before openRead, so recovery/cleanup by openRead cannot
    // conceal an unexpected staged or backup file at a settled boundary.
    static boolean inspect(JSONObject r,String key,AtomicFile file,File dir,int expected) throws Exception{
        JSONObject read=new JSONObject();r.put(key,read);
        boolean before=clean(dir);read.put("directoryCleanBefore",before);
        read.put("directoryCleanAfter",false);read.put("bytes",-1);read.put("baseBytes",-1);
        read.put("generation",-1);read.put("headerVerified",false);
        read.put("sha256",JSONObject.NULL);read.put("baseSha256",JSONObject.NULL);
        read.put("baseReadMatches",false);read.put("expectedBytesMatch",false);
        if(!before)return false;
        byte[] atom,base;
        try(FileInputStream input=file.openRead()){atom=boundedRead(input);}
        // Diagnostic cross-check only, after the AtomicFile stream closes,
        // with exclusive ownership and a settled directory; not a write path.
        try(FileInputStream input=new FileInputStream(file.getBaseFile())){base=boundedRead(input);}
        read.put("bytes",atom.length);read.put("baseBytes",base.length);
        read.put("sha256",digest(atom));read.put("baseSha256",digest(base));
        boolean header=atom.length>=8&&ByteBuffer.wrap(atom).getInt(0)==MAGIC;
        int generation=header?ByteBuffer.wrap(atom).getInt(4):-1;
        read.put("headerVerified",header);
        read.put("generation",generation==1||generation==2?generation:-1);
        boolean equal=Arrays.equals(atom,base),match=Arrays.equals(atom,record(expected));
        boolean after=clean(dir);
        read.put("baseReadMatches",equal);read.put("expectedBytesMatch",match);
        read.put("directoryCleanAfter",after);
        return after&&header&&generation==expected&&equal&&match;
    }

    static boolean write(JSONObject r,AtomicFile file,int generation,boolean rollback) throws Exception{
        r.put("writeMode",rollback?"rollback":"commit");
        FileOutputStream stream=null;
        try{
            stream=file.startWrite();r.put("startWriteReturned",true);
            byte[] data=record(generation);
            int count=rollback?PARTIAL:SIZE;
            stream.write(data,0,count);stream.flush();r.put("writeReturnedBytes",count);
            long size=stream.getChannel().size(),position=stream.getChannel().position();
            r.put("stagedSize",size);r.put("stagedPosition",position);
            if(size!=count||position!=count)return false;
            if(rollback){
                file.failWrite(stream);stream=null;r.put("failWriteReturned",true);
            }else{
                file.finishWrite(stream);stream=null;r.put("finishWriteReturned",true);
            }
            return true;
        }finally{
            if(stream!=null){
                r.put("cleanupFailWriteAttempted",true);
                file.failWrite(stream);
            }
        }
    }

    boolean execute(JSONObject r) throws Exception{
        r.put("phase",phase);r.put("boundary","identity");r.put("outcome","identity_rejected");
        for(String k:new String[]{"appUidVerified","processNameVerified","process64Bit","privateDirectoryVerified",
            "initialEmptyVerified","startWriteReturned","finishWriteReturned","failWriteReturned","cleanupFailWriteAttempted"})
            r.put(k,false);
        r.put("uid",Process.myUid());r.put("pid",Process.myPid());
        r.put("primaryAbi","other");r.put("kernelArch","other");
        r.put("beforeRead",JSONObject.NULL);r.put("afterRead",JSONObject.NULL);
        r.put("writeMode","none");
        for(String k:new String[]{"writeReturnedBytes","stagedSize","stagedPosition"})r.put(k,-1);
        Context ctx=getTargetContext();int uid=Process.myUid();
        boolean owned=PACKAGE.equals(ctx.getPackageName())&&uid>=10000&&uid==ctx.getApplicationInfo().uid;
        boolean named=PACKAGE.equals(Application.getProcessName());
        boolean bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        r.put("appUidVerified",owned);r.put("processNameVerified",named);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!named||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel)||"other".equals(phase))return false;
        r.put("boundary","directory");r.put("outcome","directory_unverified");
        File files=ctx.getFilesDir().getCanonicalFile(),dir=new File(files,"checkpoint_probe");
        if("seed".equals(phase)&&!dir.exists()&&!dir.mkdir())return false;
        if(!dir.isDirectory()||!dir.getCanonicalFile().equals(dir)||!files.equals(dir.getParentFile()))return false;
        File base=new File(dir,NAME);
        if(!base.getCanonicalFile().equals(base))return false;
        AtomicFile file=new AtomicFile(base);
        r.put("privateDirectoryVerified",true);
        if("seed".equals(phase)){
            String[] list=dir.list();boolean empty=list!=null&&list.length==0;
            r.put("initialEmptyVerified",empty);if(!empty)return false;
        }else{
            r.put("boundary","read_before");r.put("outcome","record_before_unverified");
            if(!inspect(r,"beforeRead",file,dir,"verify".equals(phase)?2:1))return false;
        }
        if(!"verify".equals(phase)){
            r.put("boundary","write");r.put("outcome","write_unverified");
            boolean rollback="rollback".equals(phase);
            if(!write(r,file,"seed".equals(phase)?1:2,rollback))return false;
            r.put("boundary","read_after");r.put("outcome","record_after_unverified");
            if(!inspect(r,"afterRead",file,dir,"replace".equals(phase)?2:1))return false;
        }
        r.put("boundary","complete");r.put("outcome","pass");return true;
    }

    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{ok=execute(r);}
        catch(Exception e){try{r.put("outcome","runtime_error");}catch(Exception ignored){}}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
