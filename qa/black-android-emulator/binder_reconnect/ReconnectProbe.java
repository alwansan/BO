package org.blacklab.reconnectprobe;
import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.*;
import android.os.*;
import android.os.Process;
import android.system.Os;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BooleanSupplier;
import org.json.JSONArray;
import org.json.JSONObject;

/** Maintained binding, actual old-binder death and automatic fresh connection. */
public final class ReconnectProbe extends Instrumentation {
    static final String PACKAGE=WorkerService.PACKAGE;
    final Handler handler=new Handler(Looper.getMainLooper());
    final Messenger endpoint=new Messenger(new Handler(Looper.getMainLooper(),this::receive));
    final ArrayList<String> trace=new ArrayList<>();
    final JSONArray replies=new JSONArray();
    Context ctx; ComponentName component;
    IBinder oldBinder,newBinder;
    IBinder.DeathRecipient recipient;
    String oldToken;
    int uid,clientPid,oldPid,connections,disconnects,deaths,sends,binds,unbinds,unexpected;
    int activeGeneration,acceptedValue;
    boolean identity,registered,linked,armed,oldDead,oldStateRetired,recoverySent,freshIdentity,clientRetained,cleanup;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    void mark(String s){need(Looper.myLooper()==Looper.getMainLooper());if(trace.size()<24)trace.add(s);else unexpected++;}
    void main(Runnable r){
        AtomicReference<RuntimeException> failure=new AtomicReference<>();
        runOnMainSync(()->{try{r.run();}catch(RuntimeException e){failure.set(e);}});
        if(failure.get()!=null)throw failure.get();
    }
    void await(BooleanSupplier predicate,long limit){
        long end=SystemClock.elapsedRealtime()+limit;
        for(;;){
            boolean[] ready={false};
            main(()->{need(unexpected==0);ready[0]=predicate.getAsBoolean();});
            if(ready[0])return;
            need(SystemClock.elapsedRealtime()<end);
            SystemClock.sleep(20);
        }
    }
    void retireOld(){
        if(!oldStateRetired){need(activeGeneration==1&&acceptedValue==111);
            activeGeneration=0;acceptedValue=0;oldStateRetired=true;}
    }
    final ServiceConnection connection=new ServiceConnection(){
        @Override public void onServiceConnected(ComponentName name,IBinder b){
            try{
                need(registered&&component.equals(name)&&b!=null&&b.isBinderAlive()&&b.queryLocalInterface("android.os.IMessenger")==null);
                if(connections==0){oldBinder=b;connections++;mark("connected_a");}
                else{
                    need(connections==1&&armed&&disconnects==1&&oldStateRetired&&oldBinder!=null&&!oldBinder.equals(b));
                    newBinder=b;connections++;mark("connected_b");
                }
            }catch(Exception e){unexpected++;}
        }
        @Override public void onServiceDisconnected(ComponentName name){
            try{need(registered&&component.equals(name)&&armed&&connections==1&&disconnects==0);
                retireOld();disconnects++;mark("disconnected_a");}
            catch(Exception e){unexpected++;}
        }
        @Override public void onBindingDied(ComponentName n){unexpected++;}
        @Override public void onNullBinding(ComponentName n){unexpected++;}
    };
    void death(IBinder observed){
        try{need(registered&&armed&&linked&&deaths==0&&oldBinder!=null&&oldBinder.equals(observed)&&!observed.isBinderAlive());
            retireOld();deaths++;oldDead=true;mark("death_a");}
        catch(Exception e){unexpected++;}
    }
    void send(IBinder b,int what,int gen,int nonce,String token,String event){
        try{
            need(registered&&b!=null&&b.isBinderAlive());
            Message m=Message.obtain(null,what,gen,nonce);m.replyTo=endpoint;
            Bundle data=new Bundle();data.putInt("clientPid",clientPid);
            if(token!=null)data.putString("instance",token);
            m.setData(data);new Messenger(b).send(m);sends++;mark(event);
        }catch(Exception e){throw new IllegalStateException(e);}
    }
    boolean receive(Message m){
        try{
            int i=replies.length();Bundle b=m.peekData();
            int gen=i==0?1:2,nonce=i==0?1011:2021,expected=i==0?111:222;
            need(registered&&i<2&&b!=null&&m.what==WorkerService.REPLY&&m.arg1==gen&&m.arg2==nonce
                &&m.sendingUid==uid&&b.getInt("uid",-1)==uid&&b.getInt("clientPid",-1)==clientPid
                &&b.getBoolean("identity",false)&&b.getBoolean("senderVerified",false)
                &&b.getInt("before",-1)==0&&b.getInt("value",-1)==expected);
            int pid=b.getInt("pid",-1);String token=b.getString("instance");
            need(pid>0&&pid!=clientPid&&token!=null&&token.matches("[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}"));
            int prior=acceptedValue;
            if(i==0){
                need(connections==1&&sends==1&&!armed&&activeGeneration==0&&prior==0&&oldBinder.isBinderAlive());
                oldPid=pid;oldToken=token;
            }else{
                need(recoverySent&&connections==2&&disconnects==1&&deaths==1&&oldStateRetired&&oldDead
                    &&activeGeneration==0&&prior==0&&pid!=oldPid&&!token.equals(oldToken)&&newBinder.isBinderAlive());
                freshIdentity=true;
            }
            JSONObject row=new JSONObject();row.put("generation",gen);row.put("nonce",nonce);
            row.put("serviceBefore",0);row.put("clientBefore",prior);row.put("acceptedValue",expected);
            row.put("sameUid",true);row.put("distinctFromClient",true);row.put("requestUidVerified",true);
            row.put("freshFromPrevious",i==1);replies.put(row);
            activeGeneration=gen;acceptedValue=expected;mark(i==0?"accepted_a":"accepted_b");
        }catch(Exception e){unexpected++;}
        return true;
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        ctx=getTargetContext();uid=Process.myUid();clientPid=Process.myPid();component=new ComponentName(ctx,WorkerService.class);
        try{
            identity=owned();need(identity);
            main(()->{mark("identity");registered=ctx.bindService(new Intent().setComponent(component),connection,Context.BIND_AUTO_CREATE);
                need(registered);binds++;mark("bind_returned");});
            await(()->connections==1,10000);
            main(()->send(oldBinder,WorkerService.OPEN,1,1011,null,"open_sent"));
            await(()->replies.length()==1,10000);
            main(()->{
                IBinder observed=oldBinder;
                recipient=()->handler.post(()->death(observed));
                try{oldBinder.linkToDeath(recipient,0);}catch(Exception e){throw new IllegalStateException(e);}
                linked=true;mark("death_linked");armed=true;
                send(oldBinder,WorkerService.TERMINATE,1,1012,oldToken,"terminate_sent");
            });
            await(()->deaths==1&&disconnects==1&&connections==2,20000);
            main(()->{
                need(oldDead&&oldStateRetired&&activeGeneration==0&&acceptedValue==0&&!oldBinder.isBinderAlive()
                    &&newBinder.isBinderAlive()&&registered&&binds==1);
                recoverySent=true;mark("recovery_admitted");
                send(newBinder,WorkerService.RECOVER,2,2021,null,"recover_sent");
            });
            await(()->replies.length()==2,10000);
            main(()->{
                need(freshIdentity&&activeGeneration==2&&acceptedValue==222&&unexpected==0&&registered);
                clientRetained=owned()&&Process.myPid()==clientPid&&Process.myUid()==uid;need(clientRetained);mark("client_retained");
                ctx.unbindService(connection);registered=false;unbinds++;activeGeneration=0;acceptedValue=0;
                oldBinder=null;newBinder=null;recipient=null;oldToken=null;mark("unbind_returned");
            });
            SystemClock.sleep(300);
            main(()->{need(unexpected==0&&!registered&&binds==1&&unbinds==1&&connections==2&&deaths==1&&disconnects==1
                    &&sends==3&&activeGeneration==0&&acceptedValue==0&&replies.length()==2);
                cleanup=true;mark("complete");});
            ok=cleanup&&trace.size()==16;
        }catch(Exception e){ok=false;}
        finally{
            if(!cleanup)try{main(()->{if(registered){ctx.unbindService(connection);registered=false;}});}catch(Exception ignored){}
        }
        final boolean passed=ok;
        try{main(()->{
            try{
                r.put("outcome",passed?"pass":"incomplete");r.put("identityVerified",identity);
                r.put("deathLinked",linked);r.put("oldBinderDead",oldDead);r.put("oldStateRetired",oldStateRetired);
                r.put("freshIdentity",freshIdentity);r.put("clientRetained",clientRetained);r.put("cleanupVerified",cleanup);
                r.put("binds",binds);r.put("connections",connections);r.put("disconnects",disconnects);r.put("deaths",deaths);
                r.put("sends",sends);r.put("unbinds",unbinds);r.put("unexpected",unexpected);
                r.put("activeGeneration",activeGeneration);r.put("acceptedValue",acceptedValue);
                r.put("replies",replies);r.put("trace",new JSONArray(trace));
            }catch(Exception e){throw new IllegalStateException(e);}
        });}catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
