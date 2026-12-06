package org.blacklab.reconnectprobe;
import android.app.Application;
import android.app.Service;
import android.content.Intent;
import android.os.*;
import android.os.Process;
import android.system.Os;
import java.util.UUID;

/** Non-exported owned worker. Only its own verified process can terminate. */
public final class WorkerService extends Service {
    static final String PACKAGE="org.blacklab.reconnectprobe";
    static final int OPEN=1,TERMINATE=2,RECOVER=3,REPLY=11;
    private final String token=UUID.randomUUID().toString();
    private int value,clientPid,requests;
    private Messenger endpoint;
    private boolean failed;
    private final Messenger messenger=new Messenger(new Handler(Looper.getMainLooper(),this::receive));
    @Override public IBinder onBind(Intent intent){return messenger.getBinder();}
    private boolean identity(){
        return PACKAGE.equals(getPackageName())&&(PACKAGE+":worker").equals(Application.getProcessName())
            &&Process.myUid()>=10000&&Process.myUid()==getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])
            &&"x86_64".equals(Os.uname().machine);
    }
    private boolean receive(Message m){
        if(failed)return true;
        try{
            Bundle b=m.peekData();
            int pid=b==null?-1:b.getInt("clientPid",-1);
            if(!identity()||m.sendingUid!=Process.myUid()||m.replyTo==null||pid<=0||pid==Process.myPid()){
                failed=true;return true;
            }
            if(requests==1&&m.what==TERMINATE&&m.arg1==1&&m.arg2==1012&&value==111&&pid==clientPid
                &&endpoint!=null&&endpoint.equals(m.replyTo)&&token.equals(b.getString("instance"))){
                requests=2;
                Process.killProcess(Process.myPid()); // no externally supplied target
                return true;
            }
            if(requests!=0||value!=0||!((m.what==OPEN&&m.arg1==1&&m.arg2==1011)||
                (m.what==RECOVER&&m.arg1==2&&m.arg2==2021))){failed=true;return true;}
            requests=1;clientPid=pid;endpoint=m.replyTo;
            int before=value;value=m.arg1==1?111:222;
            Message out=Message.obtain(null,REPLY,m.arg1,m.arg2);
            Bundle data=new Bundle();data.putInt("before",before);data.putInt("value",value);
            data.putInt("uid",Process.myUid());data.putInt("pid",Process.myPid());data.putInt("clientPid",clientPid);
            data.putString("instance",token);data.putBoolean("identity",true);data.putBoolean("senderVerified",true);
            out.setData(data);endpoint.send(out);
        }catch(Exception e){failed=true;}
        return true;
    }
}
