package org.blacklab.retireprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.Build;
import android.os.Bundle;
import android.os.IBinder;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONObject;

public final class LifecycleProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.retireprobe";
    Context ctx;
    int connections,unbindReturns;
    boolean identity,sameInstance,retainedAfterA,firstDestroyObserved,freshInstance,freshZero,secondDestroyObserved;
    int afterAValue=-1,secondValue=-1,freshValue=-1,thirdValue=-1;
    long quietMs;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    boolean owned(){
        int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    void main(Runnable r){
        AtomicReference<RuntimeException> failure=new AtomicReference<>();
        runOnMainSync(()->{try{r.run();}catch(RuntimeException e){failure.set(e);}});
        if(failure.get()!=null)throw failure.get();
    }
    final class Conn implements ServiceConnection {
        final String label;
        boolean attempted;
        RetireService.Local endpoint;
        Conn(String label){this.label=label;}
        @Override public void onServiceConnected(ComponentName n,IBinder b){
            if(!attempted||endpoint!=null||!new ComponentName(ctx,RetireService.class).equals(n)
                ||!(b instanceof RetireService.Local)){
                RetireService.unexpected++;RetireService.event("unexpected_connection");return;
            }
            endpoint=(RetireService.Local)b;connections++;RetireService.event("connected_"+label);
        }
        @Override public void onServiceDisconnected(ComponentName n){RetireService.unexpected++;RetireService.event("unexpected_disconnection");}
        @Override public void onNullBinding(ComponentName n){RetireService.unexpected++;RetireService.event("unexpected_null");}
        @Override public void onBindingDied(ComponentName n){RetireService.unexpected++;RetireService.event("unexpected_death");}
    }
    interface Condition {boolean ok();}
    void await(Condition test){
        long end=SystemClock.uptimeMillis()+8000;
        do{
            boolean[] ok={false};main(()->{need(RetireService.unexpected==0);ok[0]=test.ok();});
            if(ok[0])return;
            SystemClock.sleep(20);
        }while(SystemClock.uptimeMillis()<end);
        throw new IllegalStateException();
    }
    void bind(Conn c){
        main(()->{
            need(!c.attempted&&c.endpoint==null);
            c.attempted=true;
            need(ctx.bindService(new Intent(ctx,RetireService.class),c,Context.BIND_AUTO_CREATE));
            RetireService.event("bind_"+c.label);
        });
        await(()->c.endpoint!=null);
    }
    void unbind(Conn c){
        main(()->{
            need(c.attempted&&c.endpoint!=null);
            ctx.unbindService(c);c.attempted=false;c.endpoint=null;unbindReturns++;
            RetireService.event("unbind_"+c.label);
        });
    }
    void cleanup(Conn c){
        main(()->{if(c.attempted){try{ctx.unbindService(c);}catch(RuntimeException ignored){}c.attempted=false;c.endpoint=null;}});
    }
    void execute(Conn a,Conn b,Conn c){
        identity=owned();need(identity);
        main(()->{need(RetireService.creates==0&&RetireService.active==0&&RetireService.trace.length()==0);RetireService.event("identity");});
        bind(a);
        main(()->{
            need(a.endpoint.serial()==1&&a.endpoint.read()==0&&RetireService.creates==1&&RetireService.binds==1);
            a.endpoint.write(111);need(a.endpoint.read()==111);RetireService.event("A_write_111");
        });
        bind(b);
        main(()->{
            sameInstance=a.endpoint==b.endpoint&&b.endpoint.serial()==1&&RetireService.creates==1&&RetireService.binds==1;
            need(sameInstance&&b.endpoint.read()==111);RetireService.event("B_read_111");
        });
        unbind(a);
        long start=SystemClock.uptimeMillis();SystemClock.sleep(300);
        main(()->{
            quietMs=SystemClock.uptimeMillis()-start;
            afterAValue=b.endpoint.read();retainedAfterA=a.endpoint==null&&b.endpoint.serial()==1
                &&RetireService.active==1&&RetireService.creates==1&&RetireService.binds==1
                &&RetireService.unbinds==0&&RetireService.destroys==0&&afterAValue==111&&quietMs>=300;
            need(retainedAfterA);RetireService.event("B_after_A_111");
            b.endpoint.write(222);secondValue=b.endpoint.read();need(secondValue==222);RetireService.event("B_write_222");
        });
        unbind(b);
        await(()->RetireService.destroys==1);
        main(()->{
            firstDestroyObserved=RetireService.active==0&&RetireService.lastDestroyed==1&&RetireService.unbinds==1
                &&RetireService.destroys==1&&a.endpoint==null&&b.endpoint==null;
            need(firstDestroyObserved);RetireService.event("retired_1_observed");
        });
        bind(c);
        main(()->{
            freshInstance=c.endpoint.serial()==2&&RetireService.creates==2&&RetireService.binds==2
                &&RetireService.destroys==1&&RetireService.active==2;
            freshValue=c.endpoint.read();freshZero=freshValue==0;
            need(freshInstance&&freshZero);RetireService.event("C_read_0");
            c.endpoint.write(333);thirdValue=c.endpoint.read();need(thirdValue==333);RetireService.event("C_write_333");
        });
        unbind(c);
        await(()->RetireService.destroys==2);
        main(()->{
            secondDestroyObserved=RetireService.active==0&&RetireService.lastDestroyed==2
                &&RetireService.creates==2&&RetireService.binds==2&&RetireService.unbinds==2
                &&RetireService.destroys==2&&c.endpoint==null;
            need(secondDestroyObserved);RetireService.event("retired_2_observed");
        });
    }
    @Override public void onStart(){
        ctx=getTargetContext().getApplicationContext();Conn a=new Conn("A"),b=new Conn("B"),c=new Conn("C");
        boolean complete=false;
        try{execute(a,b,c);complete=true;}catch(RuntimeException e){complete=false;}
        finally{cleanup(c);cleanup(b);cleanup(a);}
        JSONObject r=new JSONObject();boolean[] ok={false};
        final boolean completed=complete;
        main(()->{
            ok[0]=completed&&identity&&sameInstance&&retainedAfterA&&firstDestroyObserved&&freshInstance&&freshZero
                &&secondDestroyObserved&&RetireService.mainOnly&&RetireService.unexpected==0
                &&connections==3&&unbindReturns==3&&RetireService.active==0&&RetireService.trace.length()==26;
            try{
                r.put("outcome",ok[0]?"pass":"incomplete");r.put("identityVerified",identity);r.put("mainOnly",RetireService.mainOnly);
                r.put("sameInstance",sameInstance);r.put("retainedAfterA",retainedAfterA);r.put("firstDestroyObserved",firstDestroyObserved);
                r.put("freshInstance",freshInstance);r.put("freshZero",freshZero);r.put("secondDestroyObserved",secondDestroyObserved);
                r.put("connections",connections);r.put("unbindReturns",unbindReturns);
                r.put("creates",RetireService.creates);r.put("binds",RetireService.binds);r.put("unbinds",RetireService.unbinds);
                r.put("destroys",RetireService.destroys);r.put("unexpected",RetireService.unexpected);r.put("active",RetireService.active);
                r.put("afterAValue",afterAValue);r.put("secondValue",secondValue);r.put("freshValue",freshValue);r.put("thirdValue",thirdValue);
                r.put("quietMs",quietMs);r.put("trace",RetireService.trace);
            }catch(Exception e){ok[0]=false;}
        });
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok[0]?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
