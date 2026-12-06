package org.blacklab.hwtransfer;
import android.app.Activity;
import android.app.Instrumentation;
import android.content.*;
import android.hardware.HardwareBuffer;
import android.os.*;
import android.os.Process;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BooleanSupplier;
import org.json.JSONArray;
import org.json.JSONObject;

/** Client sends one actual HardwareBuffer over Binder; no same-process Parcel shortcut. */
public final class TransferProbe extends Instrumentation {
    final JSONArray phases=new JSONArray(),trace=new JSONArray();
    final Messenger endpoint=new Messenger(new Handler(Looper.getMainLooper(),this::receive));
    Context ctx;ComponentName component;IBinder binder;HardwareBuffer owner;
    long id;int uid,pid,workerPid,binds,connections,sends,replies,unbinds,unexpected;
    boolean registered,identity,loaded,supported,sameId,distinctWorker,requestUidVerified,ownerClosed,workerClosed,clientRetained,cleanup;
    @Override public void onCreate(Bundle b){super.onCreate(b);start();}
    static void need(boolean ok){BufferOps.need(ok);}
    void mark(String s){need(Looper.myLooper()==Looper.getMainLooper());if(trace.length()<24)trace.put(s);else unexpected++;}
    void main(Runnable r){
        AtomicReference<RuntimeException> failure=new AtomicReference<>();
        runOnMainSync(()->{try{r.run();}catch(RuntimeException e){failure.set(e);}});
        if(failure.get()!=null)throw failure.get();
    }
    void await(BooleanSupplier predicate){
        long end=SystemClock.elapsedRealtime()+12000;
        for(;;){
            boolean[] ready={false};main(()->{need(unexpected==0);ready[0]=predicate.getAsBoolean();});
            if(ready[0])return;need(SystemClock.elapsedRealtime()<end);SystemClock.sleep(20);
        }
    }
    final ServiceConnection connection=new ServiceConnection(){
        @Override public void onServiceConnected(ComponentName n,IBinder b){
            try{need(registered&&connections==0&&component.equals(n)&&b!=null&&b.isBinderAlive()
                &&b.queryLocalInterface("android.os.IMessenger")==null);
                binder=b;connections++;mark("connected");}
            catch(Exception e){unexpected++;}
        }
        @Override public void onServiceDisconnected(ComponentName n){unexpected++;}
        @Override public void onBindingDied(ComponentName n){unexpected++;}
        @Override public void onNullBinding(ComponentName n){unexpected++;}
    };
    void localPhase(String label,int gen,boolean write){
        try{phases.put(BufferOps.phase(ctx,false,label,owner,gen,write));mark(label+"_checked");}
        catch(Exception e){throw new IllegalStateException(e);}
    }
    void send(int what,int gen,int nonce,boolean attach,String label){
        try{
            need(registered&&binder!=null&&binder.isBinderAlive());
            Message m=Message.obtain(null,what,gen,nonce);m.replyTo=endpoint;
            Bundle b=new Bundle();b.putInt("clientPid",pid);b.putLong("id",id);
            if(attach){need(BufferOps.metadata(owner)&&owner.getId()==id);b.putParcelable("buffer",owner);}
            else need(ownerClosed&&owner.isClosed());
            m.setData(b);new Messenger(binder).send(m);sends++;mark(label);
        }catch(Exception e){throw new IllegalStateException(e);}
    }
    void appendRows(JSONArray rows,String... labels)throws Exception{
        need(rows.length()==labels.length);
        for(int i=0;i<labels.length;i++){
            JSONObject p=rows.getJSONObject(i);need(labels[i].equals(p.getString("phase"))&&"worker".equals(p.getString("process"))
                &&p.getBoolean("callerAndWrapperRetained"));
            phases.put(p);mark(labels[i]+"_checked");
        }
    }
    boolean receive(Message m){
        try{
            Bundle b=m.peekData();need(registered&&replies<2&&b!=null&&m.sendingUid==uid&&b.getInt("uid",-1)==uid
                &&b.getInt("clientPid",-1)==pid&&b.getBoolean("identity")&&b.getBoolean("requestUidVerified")
                &&b.containsKey("id")&&b.getLong("id")==id);
            int remotePid=b.getInt("pid",-1);need(remotePid>0&&remotePid!=pid);
            JSONArray rows=new JSONArray(b.getString("rows"));
            if(replies==0){
                need(sends==1&&m.what==TransferService.TRANSFER_ACK&&m.arg1==1&&m.arg2==1011&&!b.getBoolean("closed")
                    &&BufferOps.metadata(owner)&&owner.getId()==id);
                workerPid=remotePid;sameId=true;distinctWorker=true;requestUidVerified=true;
                appendRows(rows,"worker_read_1","worker_write_2");replies++;mark("worker_ack");
            }else{
                need(sends==2&&m.what==TransferService.FINAL_ACK&&m.arg1==2&&m.arg2==2021&&b.getBoolean("closed")
                    &&remotePid==workerPid&&ownerClosed&&owner.isClosed());
                appendRows(rows,"worker_read_2_after_close");workerClosed=true;mark("worker_closed");
                replies++;mark("final_ack");
            }
        }catch(Exception e){unexpected++;}
        return true;
    }
    @Override public void onStart(){
        JSONObject report=new JSONObject();boolean ok=false;
        ctx=getTargetContext();uid=Process.myUid();pid=Process.myPid();component=new ComponentName(ctx,TransferService.class);
        try{
            main(()->{
                identity=BufferOps.owned(ctx,false);need(identity);mark("identity");
                System.loadLibrary("blacktransfer");loaded=true;mark("library_loaded");
                supported=HardwareBuffer.isSupported(BufferOps.W,BufferOps.H,HardwareBuffer.RGBA_8888,1,BufferOps.USAGE);
                need(supported);mark("supported");
                registered=ctx.bindService(new Intent().setComponent(component),connection,Context.BIND_AUTO_CREATE);
                need(registered);binds++;mark("bind_returned");
            });
            await(()->connections==1);
            main(()->{
                owner=HardwareBuffer.create(BufferOps.W,BufferOps.H,HardwareBuffer.RGBA_8888,1,BufferOps.USAGE);
                need(BufferOps.metadata(owner));id=owner.getId();mark("allocated");
                localPhase("owner_write_1",1,true);
                send(TransferService.TRANSFER,1,1011,true,"transfer_sent");
            });
            await(()->replies==1);
            main(()->{
                localPhase("owner_read_2",2,false);
                owner.close();ownerClosed=owner.isClosed();need(ownerClosed);mark("owner_closed");
                send(TransferService.FINAL,2,2021,false,"final_sent");
            });
            await(()->replies==2);
            main(()->{
                clientRetained=BufferOps.owned(ctx,false)&&Process.myPid()==pid&&Process.myUid()==uid;
                need(clientRetained&&workerClosed&&unexpected==0&&registered);
                ctx.unbindService(connection);registered=false;unbinds++;binder=null;mark("unbind_returned");
            });
            SystemClock.sleep(300);
            main(()->{
                need(unexpected==0&&!registered&&binds==1&&connections==1&&sends==2&&replies==2&&unbinds==1&&phases.length()==5);
                cleanup=true;mark("complete");
            });
            ok=cleanup&&trace.length()==19;
        }catch(Exception|LinkageError e){ok=false;}
        finally{
            if(!cleanup)try{main(()->{if(owner!=null&&!owner.isClosed())owner.close();if(registered){ctx.unbindService(connection);registered=false;}});}catch(Exception ignored){}
        }
        try{
            report.put("outcome",ok?"pass":"incomplete");report.put("identityVerified",identity);report.put("libraryLoaded",loaded);
            report.put("supported",supported);report.put("sameBufferId",sameId);report.put("distinctWorker",distinctWorker);
            report.put("requestUidVerified",requestUidVerified);report.put("ownerClosed",ownerClosed);report.put("workerClosed",workerClosed);
            report.put("clientRetained",clientRetained);report.put("cleanupVerified",cleanup);
            report.put("binds",binds);report.put("connections",connections);report.put("sends",sends);report.put("replies",replies);
            report.put("unbinds",unbinds);report.put("unexpected",unexpected);report.put("phases",phases);report.put("trace",trace);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",report.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
