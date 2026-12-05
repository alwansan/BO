package org.blacklab.ipcprobe;

import android.app.Application;
import android.app.Service;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Message;
import android.os.Messenger;
import android.os.Process;
import android.os.RemoteException;
import android.system.Os;
import java.util.UUID;

/** Fixed, non-exported, same-UID synthetic protocol. No started service or external peer. */
public final class PrivateService extends Service {
    static final String PACKAGE="org.blacklab.ipcprobe";
    static final int VALUE=1,HOLD=2,RELEASE=3,CONFIRM=4,VALUE_REPLY=11,HELD_ACK=12,LATE_REPLY=13,CONFIRM_ACK=14;
    private final String instance=UUID.randomUUID().toString();
    private int received,sent,clientPid;
    private Messenger first,held,second;
    private int heldNonce;
    private boolean failed;
    private final Messenger messenger=new Messenger(new Handler(Looper.getMainLooper(),this::receive));

    @Override public IBinder onBind(Intent intent){return messenger.getBinder();}

    private boolean identity(){
        return PACKAGE.equals(getPackageName())&&(PACKAGE+":worker").equals(Application.getProcessName())
            &&Process.myUid()>=10000&&Process.myUid()==getApplicationInfo().uid
            &&Process.is64Bit()&&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])
            &&"x86_64".equals(Os.uname().machine);
    }
    private void reply(Messenger to,int kind,int generation,int nonce,int ordinal,int value)throws RemoteException{
        Message m=Message.obtain(null,kind,generation,nonce);
        Bundle b=new Bundle();
        b.putInt("ordinal",ordinal);b.putInt("sequence",++sent);b.putInt("value",value);
        b.putInt("uid",Process.myUid());b.putInt("pid",Process.myPid());b.putInt("clientPid",clientPid);
        b.putString("instance",instance);b.putBoolean("identity",identity());b.putBoolean("senderVerified",true);
        m.setData(b);to.send(m);
    }
    private boolean receive(Message m){
        if(failed)return true;
        try{
            Bundle b=m.peekData();
            int pid=b==null?-1:b.getInt("clientPid",-1);
            if(!identity()||m.sendingUid!=Process.myUid()||m.replyTo==null||pid<=0||pid==Process.myPid()
               ||(received!=0&&pid!=clientPid)){failed=true;return true;}
            int gen=m.arg1,nonce=m.arg2;
            if(received==0&&m.what==VALUE&&gen==1&&nonce==1011){
                clientPid=pid;first=m.replyTo;received=1;reply(first,VALUE_REPLY,1,nonce,1,111);
            }else if(received==1&&m.what==HOLD&&gen==1&&nonce==1012&&first.equals(m.replyTo)){
                held=m.replyTo;heldNonce=nonce;received=2;reply(held,HELD_ACK,1,nonce,2,0);
            }else if(received==2&&m.what==VALUE&&gen==2&&nonce==2021&&!first.equals(m.replyTo)&&held!=null){
                second=m.replyTo;received=3;reply(second,VALUE_REPLY,2,nonce,3,222);
            }else if(received==3&&m.what==RELEASE&&gen==2&&nonce==2022&&second.equals(m.replyTo)&&held!=null){
                received=4;
                // Release only on the client's explicit post-acceptance request, not a timer.
                Messenger target=held;int original=heldNonce;held=null;
                reply(target,LATE_REPLY,1,original,2,999);
            }else if(received==4&&m.what==CONFIRM&&gen==2&&nonce==2023&&second.equals(m.replyTo)&&held==null){
                received=5;reply(second,CONFIRM_ACK,2,nonce,5,0);
            }else failed=true;
        }catch(Exception e){failed=true;}
        return true;
    }
}
