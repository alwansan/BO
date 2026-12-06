package org.blacklab.hwtransfer;
import android.app.Service;
import android.content.Intent;
import android.hardware.HardwareBuffer;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Message;
import android.os.Messenger;
import android.os.Process;
import org.json.JSONArray;

/** One bounded same-UID transfer; serial CPU access, never another process's pointer. */
public final class TransferService extends Service {
    static final int TRANSFER=1,FINAL=2,TRANSFER_ACK=11,FINAL_ACK=12;
    private final Messenger messenger=new Messenger(new Handler(Looper.getMainLooper(),this::receive));
    private Messenger client;
    private HardwareBuffer held;
    private int clientPid,stage;
    private long bufferId;
    private boolean failed;
    @Override public IBinder onBind(Intent i){return messenger.getBinder();}
    private void send(int kind,int gen,int nonce,JSONArray rows,boolean closed)throws Exception{
        Message m=Message.obtain(null,kind,gen,nonce);
        Bundle b=new Bundle();b.putString("rows",rows.toString());b.putLong("id",bufferId);
        b.putInt("uid",Process.myUid());b.putInt("pid",Process.myPid());b.putInt("clientPid",clientPid);
        b.putBoolean("identity",BufferOps.owned(this,true));b.putBoolean("requestUidVerified",true);
        b.putBoolean("closed",closed);m.setData(b);client.send(m);
    }
    private boolean receive(Message m){
        if(failed)return true;
        try{
            Bundle b=m.peekData();int pid=b==null?-1:b.getInt("clientPid",-1);
            BufferOps.need(BufferOps.owned(this,true)&&m.sendingUid==Process.myUid()&&m.replyTo!=null
                &&pid>0&&pid!=Process.myPid()&&b!=null&&b.containsKey("id"));
            long id=b.getLong("id");
            if(stage==0&&m.what==TRANSFER&&m.arg1==1&&m.arg2==1011&&b.containsKey("buffer")){
                client=m.replyTo;clientPid=pid;bufferId=id;
                held=b.getParcelable("buffer",HardwareBuffer.class);
                BufferOps.need(BufferOps.metadata(held)&&held.getId()==bufferId);
                System.loadLibrary("blacktransfer");
                JSONArray rows=new JSONArray();
                rows.put(BufferOps.phase(this,true,"worker_read_1",held,1,false));
                rows.put(BufferOps.phase(this,true,"worker_write_2",held,2,true));
                stage=1;send(TRANSFER_ACK,1,1011,rows,false);
            }else if(stage==1&&m.what==FINAL&&m.arg1==2&&m.arg2==2021&&clientPid==pid&&client.equals(m.replyTo)
                &&id==bufferId&&!b.containsKey("buffer")&&BufferOps.metadata(held)&&held.getId()==bufferId){
                JSONArray rows=new JSONArray();
                rows.put(BufferOps.phase(this,true,"worker_read_2_after_close",held,2,false));
                held.close();BufferOps.need(held.isClosed());held=null;
                stage=2;send(FINAL_ACK,2,2021,rows,true);
            }else failed=true;
        }catch(Exception|LinkageError e){failed=true;}
        return true;
    }
    @Override public void onDestroy(){
        if(held!=null&&!held.isClosed())held.close();
        held=null;super.onDestroy();
    }
}
