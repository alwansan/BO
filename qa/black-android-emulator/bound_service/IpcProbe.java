package org.blacklab.ipcprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Message;
import android.os.Messenger;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import java.util.ArrayList;
import java.util.function.BooleanSupplier;
import org.json.JSONArray;
import org.json.JSONObject;

/** Retire owner A, actually unbind A, bind B, then release old A reply. */
public final class IpcProbe extends Instrumentation {
    static final String PACKAGE=PrivateService.PACKAGE;
    final ArrayList<String> trace=new ArrayList<>();
    final ArrayList<JSONObject> replies=new ArrayList<>();
    Context context;
    ComponentName component;
    Connection keeper,a,b;
    Connection active;
    int activeGeneration,acceptedGeneration,acceptedNonce,acceptedValue,acceptedCount,staleRejected,unexpected;
    int servicePid,uid,clientPid,connectedCount,unbindCount,sendCount,connectionFailures;
    String instance;
    boolean identity,cleanupVerified;
    String boundary="identity",outcome="identity_rejected";
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}

    void mark(String event){
        if(trace.size()>=32){unexpected++;return;}trace.add(event);
    }
    final class Connection implements ServiceConnection{
        final String label;final int generation;
        final Messenger endpoint;
        boolean registered,admitted,connected,unbound;
        IBinder binder;
        Connection(String label,int generation){
            this.label=label;this.generation=generation;
            endpoint=new Messenger(new Handler(Looper.getMainLooper(),m->receive(this,m)));
        }
        @Override public void onServiceConnected(ComponentName name,IBinder remote){
            if(!registered||!admitted||unbound||connected||!component.equals(name)||remote==null
               ||!remote.isBinderAlive()||remote.queryLocalInterface("android.os.IMessenger")!=null
               ||(this!=keeper&&(keeper==null||!keeper.connected||!remote.equals(keeper.binder)))){
                connectionFailures++;return;
            }
            binder=remote;connected=true;connectedCount++;mark("connected_"+label);
        }
        @Override public void onServiceDisconnected(ComponentName name){connectionFailures++;}
        @Override public void onBindingDied(ComponentName name){connectionFailures++;}
        @Override public void onNullBinding(ComponentName name){connectionFailures++;}
        void bind(){
            if(registered||unbound){unexpected++;return;}
            admitted=context.bindService(new Intent().setComponent(component),this,Context.BIND_AUTO_CREATE);
            registered=true;
            if(!admitted){connectionFailures++;return;}
            mark("bind_"+label+"_returned");
        }
        void unbind(){
            if(!registered||unbound||active==this){unexpected++;return;}
            context.unbindService(this);registered=false;connected=false;unbound=true;
            binder=null;unbindCount++;mark("unbind_"+label+"_returned");
        }
    }
    JSONObject state()throws Exception{
        JSONObject q=new JSONObject();
        q.put("generation",acceptedGeneration);q.put("nonce",acceptedNonce);
        q.put("value",acceptedValue);q.put("acceptedCount",acceptedCount);return q;
    }
    int[][] expected={
        {PrivateService.VALUE_REPLY,1,1011,1,1,111},
        {PrivateService.HELD_ACK,1,1012,2,2,0},
        {PrivateService.VALUE_REPLY,2,2021,3,3,222},
        {PrivateService.LATE_REPLY,1,1012,2,4,999},
        {PrivateService.CONFIRM_ACK,2,2023,5,5,0}
    };
    boolean receive(Connection owner,Message m){
        try{
            if(replies.size()>=expected.length){unexpected++;return true;}
            int i=replies.size();int[] e=expected[i];Bundle data=m.peekData();
            if(data==null||m.what!=e[0]||m.arg1!=e[1]||m.arg2!=e[2]||owner.generation!=e[1]
                ||data.getInt("ordinal",-1)!=e[3]||data.getInt("sequence",-1)!=e[4]||data.getInt("value",-1)!=e[5]
                ||m.sendingUid!=uid||data.getInt("uid",-1)!=uid||data.getInt("clientPid",-1)!=clientPid
                ||!data.getBoolean("identity",false)||!data.getBoolean("senderVerified",false)){
                unexpected++;return true;
            }
            int pid=data.getInt("pid",-1);String token=data.getString("instance");
            if(pid<=0||pid==clientPid||token==null||!token.matches("[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}")){
                unexpected++;return true;
            }
            if(instance==null){instance=token;servicePid=pid;}
            if(servicePid!=pid||!instance.equals(token)){unexpected++;return true;}
            JSONObject q=new JSONObject();
            q.put("kind",m.what);q.put("endpointGeneration",owner.generation);q.put("generation",m.arg1);
            q.put("nonce",m.arg2);q.put("ordinal",e[3]);q.put("sequence",e[4]);q.put("value",e[5]);
            q.put("senderUid",m.sendingUid);q.put("serviceUid",data.getInt("uid"));q.put("servicePid",pid);
            q.put("clientPidEcho",data.getInt("clientPid"));q.put("serviceIdentityVerified",true);
            q.put("serviceVerifiedRequestUid",true);q.put("sameServiceInstance",true);
            q.put("activeGeneration",activeGeneration);q.put("ownerUnbound",owner.unbound);
            q.put("before",state());
            boolean current=active==owner&&owner.registered&&owner.connected&&!owner.unbound&&activeGeneration==m.arg1;
            String decision;
            if(m.what==PrivateService.VALUE_REPLY||m.what==PrivateService.LATE_REPLY){
                if(current&&m.what==PrivateService.VALUE_REPLY){
                    acceptedGeneration=m.arg1;acceptedNonce=m.arg2;acceptedValue=data.getInt("value");acceptedCount++;
                    decision="accept";
                }else if(!current&&m.what==PrivateService.LATE_REPLY&&owner==a&&owner.unbound
                    &&active==b&&activeGeneration==2&&acceptedGeneration==2&&acceptedNonce==2021
                    &&acceptedValue==222&&acceptedCount==2){
                    staleRejected++;decision="reject_retired";
                }else{unexpected++;return true;}
            }else if(current){decision="ack";}
            else{unexpected++;return true;}
            q.put("decision",decision);q.put("after",state());replies.add(q);
            mark(new String[]{"reply_a_value","reply_a_held_ack","reply_b_value","reply_a_late","reply_b_confirm_ack"}[i]);
        }catch(Exception ex){unexpected++;}
        return true;
    }
    void activate(Connection c){
        if(active!=null||!c.connected||!c.registered||c.unbound||!keeper.connected){unexpected++;return;}
        active=c;activeGeneration=c.generation;mark("activate_"+c.label);
    }
    void retire(Connection c){
        if(active!=c||!c.registered||!c.connected){unexpected++;return;}
        active=null;activeGeneration=0;mark("retire_"+c.label);
    }
    void send(Connection c,int what,int nonce,String event){
        if(active!=c||!c.connected||!c.registered||c.unbound||c.binder==null){unexpected++;return;}
        try{
            Message m=Message.obtain(null,what,c.generation,nonce);
            Bundle data=new Bundle();data.putInt("clientPid",clientPid);m.setData(data);m.replyTo=c.endpoint;
            new Messenger(c.binder).send(m);sendCount++;mark(event);
        }catch(Exception ex){unexpected++;}
    }
    boolean await(BooleanSupplier condition){
        long deadline=SystemClock.elapsedRealtime()+12000;
        while(SystemClock.elapsedRealtime()<deadline){
            boolean[] ready={false},bad={false};
            runOnMainSync(()->{ready[0]=condition.getAsBoolean();bad[0]=unexpected!=0||connectionFailures!=0;});
            if(bad[0])return false;if(ready[0])return true;SystemClock.sleep(100);
        }
        return false;
    }
    void step(String name){boundary=name;outcome=name+"_unverified";}
    boolean execute(){
        context=getTargetContext().getApplicationContext();
        uid=Process.myUid();clientPid=Process.myPid();
        identity=context!=null&&PACKAGE.equals(context.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==context.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);
        if(!identity)return false;
        component=new ComponentName(context,PrivateService.class);
        runOnMainSync(()->{keeper=new Connection("keeper",0);a=new Connection("a",1);b=new Connection("b",2);});
        step("keeper");runOnMainSync(()->keeper.bind());if(!await(()->keeper.connected))return false;
        step("first_bind");runOnMainSync(()->a.bind());if(!await(()->a.connected))return false;
        step("first_reply");runOnMainSync(()->{activate(a);send(a,PrivateService.VALUE,1011,"send_a_value");});
        if(!await(()->replies.size()==1&&acceptedGeneration==1&&acceptedValue==111))return false;
        step("deferred_ack");runOnMainSync(()->send(a,PrivateService.HOLD,1012,"send_a_hold"));
        if(!await(()->replies.size()==2&&acceptedCount==1))return false;
        step("retire_first");runOnMainSync(()->{retire(a);a.unbind();});
        if(!await(()->a.unbound&&active==null&&keeper.connected))return false;
        step("second_bind");runOnMainSync(()->b.bind());if(!await(()->b.connected))return false;
        step("second_reply");runOnMainSync(()->{activate(b);send(b,PrivateService.VALUE,2021,"send_b_value");});
        if(!await(()->replies.size()==3&&acceptedGeneration==2&&acceptedNonce==2021&&acceptedValue==222&&acceptedCount==2))return false;
        step("late_reply");runOnMainSync(()->send(b,PrivateService.RELEASE,2022,"send_b_release"));
        if(!await(()->replies.size()==4&&staleRejected==1&&acceptedGeneration==2&&acceptedValue==222&&acceptedCount==2))return false;
        // Do not assume ordering of deliveries to two Binder endpoints. Confirm
        // only after the actual old-endpoint response has been processed.
        step("confirm_reply");runOnMainSync(()->send(b,PrivateService.CONFIRM,2023,"send_b_confirm"));
        if(!await(()->replies.size()==5&&staleRejected==1&&acceptedGeneration==2&&acceptedValue==222&&acceptedCount==2))return false;
        // Bounded hold for independent host process-name/PID observation.
        SystemClock.sleep(2500);
        return await(()->replies.size()==5&&staleRejected==1&&active==b&&a.unbound&&keeper.connected&&b.connected);
    }
    void cleanup(boolean expected){
        if(active!=null)retire(active);
        for(Connection c:new Connection[]{b,a,keeper}){
            if(c!=null&&c.registered&&!c.unbound){
                try{c.unbind();}catch(Exception ex){unexpected++;}
            }
        }
        cleanupVerified=expected&&active==null&&activeGeneration==0&&a!=null&&b!=null&&keeper!=null
            &&a.unbound&&b.unbound&&keeper.unbound&&unbindCount==3&&unexpected==0&&connectionFailures==0;
    }
    JSONObject snapshot()throws Exception{
        JSONObject r=new JSONObject();r.put("boundary",boundary);r.put("outcome",outcome);
        r.put("clientIdentityVerified",identity);r.put("clientUid",uid);r.put("clientPid",clientPid);r.put("servicePid",servicePid);
        r.put("connectedCount",connectedCount);r.put("unbindCount",unbindCount);r.put("sendCount",sendCount);
        r.put("unexpected",unexpected);r.put("connectionFailures",connectionFailures);r.put("staleRejected",staleRejected);
        r.put("cleanupVerified",cleanupVerified);r.put("activeGeneration",activeGeneration);r.put("finalState",state());
        r.put("trace",new JSONArray(trace));r.put("replies",new JSONArray(replies));
        return r;
    }
    @Override public void onStart(){
        boolean ok=false;
        try{ok=execute();}catch(Exception ex){outcome="runtime_error";}
        final boolean expected=ok;
        try{runOnMainSync(()->cleanup(expected));}catch(Exception ex){ok=false;outcome="cleanup_unverified";}
        if(ok&&cleanupVerified){boundary="complete";outcome="pass";}else{if(ok)outcome="cleanup_unverified";ok=false;}
        String[] encoded={"{}"};
        try{runOnMainSync(()->{try{encoded[0]=snapshot().toString();}catch(Exception ex){encoded[0]="{}";}});}
        catch(Exception ex){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",encoded[0]);finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
