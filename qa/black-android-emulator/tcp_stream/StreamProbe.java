package org.blacklab.streamprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.InputStream;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONObject;

/** Three controlled TCP connections, same app process, loopback only. */
public final class StreamProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.streamprobe";
    static final int MAGIC=0x424c5435,SIZE=64,TIMEOUT=5000;
    final JSONArray rows=new JSONArray();
    int generation=0,acceptedCount=0;
    boolean identity,permission,listenerLoopback,listenerClosed,workerTerminated;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    static byte[] payload(int gen,int kind,int length){
        byte[] data=new byte[length];
        for(int i=0;i<length;i++)data[i]=(byte)((gen*37+i*11+kind*79)&255);
        return data;
    }
    static String digest(byte[] data,int length)throws Exception{
        MessageDigest md=MessageDigest.getInstance("SHA-256");md.update(data,0,length);
        byte[] h=md.digest();char[] digits="0123456789abcdef".toCharArray(),out=new char[64];
        for(int i=0;i<h.length;i++){out[2*i]=digits[(h[i]&255)>>4];out[2*i+1]=digits[h[i]&15];}
        return new String(out);
    }
    static int readBounded(InputStream in,byte[] data)throws Exception{
        int count=0;
        while(count<data.length){
            int n=in.read(data,count,data.length-count);
            if(n==-1)break;
            need(n>0);count+=n;
        }
        return count;
    }
    static boolean prefixMatches(byte[] data,int count,int gen,int kind){
        return Arrays.equals(Arrays.copyOf(data,count),payload(gen,kind,count));
    }
    JSONObject server(ServerSocket listener,InetAddress loop,int gen,int clientPort)throws Exception{
        JSONObject row=new JSONObject();
        row.put("generation",gen);row.put("beforeGeneration",generation);row.put("beforeAccepted",acceptedCount);
        Socket peer=listener.accept();
        try{
            peer.setSoTimeout(TIMEOUT);
            boolean endpoints=loop.equals(peer.getInetAddress())&&loop.equals(peer.getLocalAddress())
                &&peer.getLocalPort()==listener.getLocalPort()&&peer.getPort()==clientPort;
            row.put("serverEndpointVerified",endpoints);need(endpoints);
            DataInputStream in=new DataInputStream(peer.getInputStream());
            boolean header=in.readInt()==MAGIC&&in.readInt()==gen&&in.readInt()==SIZE;
            row.put("headerVerified",header);need(header);
            byte[] data=new byte[SIZE];int count=readBounded(in,data);
            boolean eof=count<SIZE||in.read()==-1;
            boolean prefix=prefixMatches(data,count,gen,0);
            row.put("serverReadBytes",count);row.put("serverEof",eof);row.put("requestPrefixVerified",prefix);
            row.put("serverRequestSha256",digest(data,count));
            need(eof&&prefix);
            int responseBytes=0;String responseDigest=digest(new byte[0],0);
            if(count==SIZE){
                need(gen!=2);
                generation=gen;acceptedCount++;
                byte[] response=payload(gen,1,SIZE);
                DataOutputStream out=new DataOutputStream(peer.getOutputStream());
                out.write(response);out.flush();responseBytes=response.length;responseDigest=digest(response,response.length);
            }else need(gen==2&&count==23);
            row.put("accepted",count==SIZE);row.put("afterGeneration",generation);row.put("afterAccepted",acceptedCount);
            row.put("serverResponseBytes",responseBytes);row.put("serverResponseSha256",responseDigest);
            peer.shutdownOutput();row.put("serverOutputShutdown",peer.isOutputShutdown());
            need(peer.isOutputShutdown());
        }finally{peer.close();}
        row.put("serverClosed",peer.isClosed());need(peer.isClosed());
        return row;
    }
    void session(ExecutorService worker,ServerSocket listener,InetAddress loop,int gen)throws Exception{
        final int sent=gen==2?23:SIZE;
        Socket client=new Socket();
        JSONObject row;
        try{
            client.bind(new InetSocketAddress(loop,0));
            int clientPort=client.getLocalPort();need(clientPort>0);
            Future<JSONObject> serverResult=worker.submit(()->server(listener,loop,gen,clientPort));
            client.connect(new InetSocketAddress(loop,listener.getLocalPort()),TIMEOUT);
            client.setSoTimeout(TIMEOUT);
            boolean endpoint=loop.equals(client.getLocalAddress())&&loop.equals(client.getInetAddress())
                &&client.getLocalPort()==clientPort&&client.getPort()==listener.getLocalPort();
            need(endpoint);
            byte[] request=payload(gen,0,SIZE);
            DataOutputStream out=new DataOutputStream(client.getOutputStream());
            out.writeInt(MAGIC);out.writeInt(gen);out.writeInt(SIZE);
            out.write(request,0,7);out.flush();out.write(request,7,16);out.flush();
            if(sent>23){out.write(request,23,sent-23);out.flush();}
            client.shutdownOutput();boolean shutdown=client.isOutputShutdown();need(shutdown);
            byte[] response=new byte[SIZE];InputStream in=client.getInputStream();
            int received=readBounded(in,response);boolean eof=received<SIZE||in.read()==-1;
            boolean verified=received==(gen==2?0:SIZE)&&prefixMatches(response,received,gen,1);
            need(eof&&verified);
            row=serverResult.get(8,TimeUnit.SECONDS);
            row.put("clientEndpointVerified",endpoint);row.put("clientWriteBytes",sent);
            row.put("clientWriteCalls",gen==2?2:3);row.put("clientOutputShutdown",shutdown);
            row.put("clientRequestSha256",digest(request,sent));row.put("clientReadBytes",received);
            row.put("clientEof",eof);row.put("clientResponseVerified",verified);
            row.put("clientResponseSha256",digest(response,received));
            need(row.getString("serverRequestSha256").equals(row.getString("clientRequestSha256"))
                &&row.getString("serverResponseSha256").equals(row.getString("clientResponseSha256")));
        }finally{client.close();}
        row.put("clientClosed",client.isClosed());need(client.isClosed());
        rows.put(row);
    }
    @Override public void onStart(){
        boolean completed=false;JSONObject r=new JSONObject();ServerSocket listener=null;ExecutorService worker=null;
        try{
            identity=owned();permission=getTargetContext().checkSelfPermission("android.permission.INTERNET")==PackageManager.PERMISSION_GRANTED;
            need(identity&&permission);
            InetAddress loop=InetAddress.getByAddress(new byte[]{127,0,0,1});
            listener=new ServerSocket();listener.bind(new InetSocketAddress(loop,0),1);listener.setSoTimeout(TIMEOUT);
            listenerLoopback=loop.equals(listener.getInetAddress())&&listener.getLocalPort()>0&&listener.isBound();
            need(listenerLoopback);worker=Executors.newSingleThreadExecutor();
            for(int gen=1;gen<=3;gen++)session(worker,listener,loop,gen);
            completed=rows.length()==3&&generation==3&&acceptedCount==2;
        }catch(Exception e){completed=false;}
        finally{
            if(listener!=null)try{listener.close();listenerClosed=listener.isClosed();}catch(Exception ignored){}
            if(worker!=null)try{worker.shutdownNow();workerTerminated=worker.awaitTermination(8,TimeUnit.SECONDS);}catch(Exception ignored){}
        }
        boolean ok=completed&&listenerClosed&&workerTerminated;
        try{
            r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("internetPermission",permission);
            r.put("listenerLoopbackVerified",listenerLoopback);r.put("listenerClosed",listenerClosed);
            r.put("workerTerminated",workerTerminated);r.put("connections",rows);
            // A failed, still-running worker must not be read as settled state.
            r.put("finalGeneration",workerTerminated?generation:-1);r.put("acceptedCount",workerTerminated?acceptedCount:-1);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
