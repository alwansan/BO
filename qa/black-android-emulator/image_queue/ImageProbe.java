package org.blacklab.imageprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.graphics.PixelFormat;
import android.media.Image;
import android.media.ImageReader;
import android.media.ImageWriter;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import java.nio.ByteBuffer;
import java.security.MessageDigest;
import org.json.JSONArray;
import org.json.JSONObject;

/** Owned RGBA buffers only; no camera, window, media input or external target. */
public final class ImageProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.imageprobe";
    static final int W=8,H=8,FORMAT=PixelFormat.RGBA_8888,MAX=2;
    final JSONArray trace=new JSONArray(),reads=new JSONArray();
    ImageReader reader;
    ImageWriter writer;
    Image a,b,c;
    int queued,acquired,closed,limitExceptions;
    boolean identity,config,initialEmpty,limitRejected,bHeld,recovered,finalEmpty,writerClosed,readerClosed;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    static int channel(int g,int x,int y,int c){
        if(c==0)return (g*53+x*11+y*3)&255;
        if(c==1)return (g*67+x*5+y*17)&255;
        if(c==2)return (g*79+x*19+y*7)&255;
        return 255;
    }
    static Image.Plane plane(Image image){
        need(image.getWidth()==W&&image.getHeight()==H&&image.getFormat()==FORMAT);
        android.graphics.Rect crop=image.getCropRect();
        need(crop.left==0&&crop.top==0&&crop.right==W&&crop.bottom==H);
        Image.Plane[] p=image.getPlanes();need(p.length==1&&p[0].getPixelStride()==4);
        need(p[0].getRowStride()>=W*4&&p[0].getRowStride()<=65536);
        return p[0];
    }
    static ByteBuffer bytes(Image.Plane p){
        ByteBuffer data=p.getBuffer().duplicate().slice();
        need(data.limit()>=(H-1)*p.getRowStride()+W*4);
        return data;
    }
    void event(String s){trace.put(s);}
    void produce(int g)throws Exception{
        Image input=writer.dequeueInputImage();
        need(input!=null);
        boolean sent=false;
        try{
            Image.Plane p=plane(input);ByteBuffer data=bytes(p);
            need(!data.isReadOnly());
            for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int k=0;k<4;k++)
                data.put(y*p.getRowStride()+x*4+k,(byte)channel(g,x,y,k));
            writer.queueInputImage(input);sent=true;queued++;event("queue_"+g);
        }finally{if(!sent)input.close();}
    }
    Image take(int g){
        long end=SystemClock.uptimeMillis()+5000;
        do{
            Image image=reader.acquireNextImage();
            if(image!=null){acquired++;event("acquire_"+g);return image;}
            SystemClock.sleep(20);
        }while(SystemClock.uptimeMillis()<end);
        throw new IllegalStateException();
    }
    static String digest(byte[] data)throws Exception{
        byte[] h=MessageDigest.getInstance("SHA-256").digest(data);
        char[] digits="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=digits[(h[i]&255)>>4];out[2*i+1]=digits[h[i]&15];}
        return new String(out);
    }
    String inspect(Image image,int g,String label)throws Exception{
        Image.Plane p=plane(image);ByteBuffer data=bytes(p);byte[] compact=new byte[W*H*4];
        int matches=0,offset=0;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            boolean same=true;
            for(int k=0;k<4;k++){
                byte v=data.get(y*p.getRowStride()+x*4+k);compact[offset++]=v;
                same&=(v&255)==channel(g,x,y,k);
            }
            if(same)matches++;
        }
        String hash=digest(compact);
        JSONObject row=new JSONObject();
        row.put("label",label);row.put("generation",g);row.put("width",image.getWidth());row.put("height",image.getHeight());
        row.put("format",image.getFormat());row.put("planes",1);row.put("pixelStride",p.getPixelStride());
        row.put("rowStride",p.getRowStride());row.put("matches",matches);row.put("otherPixels",W*H-matches);row.put("sha256",hash);
        reads.put(row);event(label);need(matches==W*H);return hash;
    }
    void requireEmpty(String label){
        Image extra=reader.acquireNextImage();
        if(extra!=null){extra.close();throw new IllegalStateException();}
        event(label);
    }
    void execute()throws Exception{
        identity=owned();need(identity);event("identity");
        reader=ImageReader.newInstance(W,H,FORMAT,MAX);
        writer=ImageWriter.newInstance(reader.getSurface(),MAX,FORMAT);
        config=reader.getWidth()==W&&reader.getHeight()==H&&reader.getImageFormat()==FORMAT
            &&reader.getMaxImages()==MAX&&writer.getFormat()==FORMAT&&writer.getMaxImages()==MAX
            &&reader.getSurface().isValid();
        need(config);event("config");
        requireEmpty("initial_empty");initialEmpty=true;
        produce(1);a=take(1);inspect(a,1,"read_A");
        produce(2);b=take(2);String hashB=inspect(b,2,"read_B");
        need(a!=b&&acquired-closed==MAX);
        Image extra=null;
        try{extra=reader.acquireNextImage();}
        catch(IllegalStateException e){limitExceptions++;limitRejected=true;event("limit_exception");}
        if(extra!=null)extra.close();
        need(limitRejected&&limitExceptions==1);
        // Do not enqueue while the reader has all credits held.
        a.close();a=null;closed++;event("close_A");
        need(acquired-closed==1);
        produce(3);c=take(3);need(c!=b);inspect(c,3,"read_C");recovered=true;
        bHeld=hashB.equals(inspect(b,2,"reread_B"));need(bHeld);
        b.close();b=null;closed++;event("close_B");
        c.close();c=null;closed++;event("close_C");
        need(queued==3&&acquired==3&&closed==3);
        requireEmpty("final_empty");finalEmpty=true;
    }
    @Override public void onStart(){
        boolean completed=false;JSONObject r=new JSONObject();
        try{execute();completed=true;}catch(Exception e){completed=false;}
        finally{
            if(a!=null)try{a.close();}catch(Exception ignored){}
            if(b!=null)try{b.close();}catch(Exception ignored){}
            if(c!=null)try{c.close();}catch(Exception ignored){}
            if(writer!=null)try{writer.close();writerClosed=true;event("writer_closed");}catch(Exception ignored){}
            if(reader!=null)try{reader.close();readerClosed=true;event("reader_closed");}catch(Exception ignored){}
        }
        boolean ok=completed&&identity&&config&&initialEmpty&&limitRejected&&bHeld&&recovered&&finalEmpty
            &&writerClosed&&readerClosed&&queued==3&&acquired==3&&closed==3&&limitExceptions==1&&reads.length()==4;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("configVerified",config);
            r.put("initialEmpty",initialEmpty);r.put("limitRejected",limitRejected);r.put("retainedBUnchanged",bHeld);
            r.put("recovered",recovered);r.put("finalEmpty",finalEmpty);r.put("writerClosed",writerClosed);r.put("readerClosed",readerClosed);
            r.put("queued",queued);r.put("acquired",acquired);r.put("closed",closed);r.put("limitExceptions",limitExceptions);
            r.put("maxImages",MAX);r.put("width",W);r.put("height",H);r.put("format",FORMAT);
            r.put("trace",trace);r.put("reads",reads);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
