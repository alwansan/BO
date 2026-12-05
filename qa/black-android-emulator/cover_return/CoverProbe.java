package org.blacklab.coverprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.app.UiAutomation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import android.view.View;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** Actual Activity callbacks, one owned task, in-memory composed color checks. */
public final class CoverProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.coverprobe";
    static final String[] INITIAL={"create","start","resume"};
    static final String[] STOPPED={"create","start","resume","pause","stop"};
    static final String[] RETURNED={"create","start","resume","pause","stop","restart","start","resume"};
    static final String[] COVER_DONE={"create","start","resume","pause","stop","destroy"};
    WorkActivity original;
    View originalView;
    CoverActivity ownedCover;

    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static boolean ready(Activity a,View v){
        return a!=null&&v!=null&&!a.isFinishing()&&!a.isDestroyed()&&a.hasWindowFocus()
            &&v.isAttachedToWindow()&&v.isShown()&&v.getWidth()>=96&&v.getHeight()>=96
            &&v.getWidth()<=4096&&v.getHeight()<=4096;
    }
    static Rect bounds(View v){
        if(v==null)return new Rect();
        int[] loc=new int[2];v.getLocationOnScreen(loc);
        return new Rect(loc[0],loc[1],loc[0]+v.getWidth(),loc[1]+v.getHeight());
    }
    final class Snapshot {
        final boolean sameOriginal,sameView,sameCover,sameTask,workReady,coverReady,workStarted,workResumed,
            workDestroyed,coverDestroyed,armed,active,pending,queued,coverTraceOverflow;
        final int workCreations,coverCreations,token,ticks,posts,removed,activations,deactivations,violations;
        final ArrayList<String> workTrace,coverTrace;
        final ArrayList<Integer> bases;
        final Rect rect;
        Snapshot(){
            WorkActivity a=original;
            CoverActivity b=CoverActivity.instance;
            sameOriginal=WorkActivity.current==a;sameView=a.view==originalView;
            sameCover=ownedCover==null?b==null:b==ownedCover;
            sameTask=b!=null&&a.getTaskId()==b.taskAtCreate;
            workReady=sameOriginal&&a.started&&a.resumed&&!a.destroyed&&ready(a,a.view);
            coverReady=b!=null&&b.started&&b.resumed&&!b.destroyed&&ready(b,b.view);
            workStarted=a.started;workResumed=a.resumed;workDestroyed=a.destroyed;
            coverDestroyed=b!=null&&b.destroyed;coverTraceOverflow=b!=null&&b.traceOverflow;
            armed=a.armed;active=a.active;pending=a.pending;queued=a.handler.hasCallbacks(a.tick);
            workCreations=WorkActivity.creations;coverCreations=CoverActivity.creations;
            token=a.token;ticks=a.ticks;posts=a.posts;removed=a.removed;activations=a.activations;
            deactivations=a.deactivations;violations=a.violations;
            workTrace=new ArrayList<>(a.lifecycle);
            coverTrace=b==null?new ArrayList<>():new ArrayList<>(b.lifecycle);
            bases=new ArrayList<>(a.activationBases);
            rect=workReady?bounds(a.view):coverReady?bounds(b.view):new Rect();
        }
        boolean ledger(){
            return violations==0&&!coverTraceOverflow&&ticks>=0&&ticks<=512&&pending==queued
                &&posts==ticks+removed+(pending?1:0)&&activations==bases.size();
        }
        boolean identity(){
            return sameOriginal&&sameView&&sameCover&&workCreations==1&&!workDestroyed&&token==WorkActivity.TOKEN;
        }
        boolean trace(ArrayList<String> actual,String[] expected){return actual.equals(Arrays.asList(expected));}
        boolean phase(int p,int frozen){
            if(!identity()||!ledger()||!armed)return false;
            if(p==0)return workReady&&workStarted&&workResumed&&!coverReady&&coverCreations==0
                &&active&&pending&&activations==1&&deactivations==0&&removed==0&&bases.equals(Arrays.asList(0))
                &&ticks>=3&&trace(workTrace,INITIAL)&&coverTrace.isEmpty();
            if(p==1)return !workReady&&!workStarted&&!workResumed&&coverReady&&!coverDestroyed&&coverCreations==1&&sameTask
                &&!active&&!pending&&activations==1&&deactivations==1&&removed==1&&bases.equals(Arrays.asList(0))
                &&ticks>=frozen&&trace(workTrace,STOPPED)&&trace(coverTrace,INITIAL);
            return workReady&&workStarted&&workResumed&&!coverReady&&coverDestroyed&&coverCreations==1&&sameTask
                &&active&&pending&&activations==2&&deactivations==1&&removed==1&&bases.equals(Arrays.asList(0,frozen))
                &&ticks>=frozen+3&&trace(workTrace,RETURNED)&&trace(coverTrace,COVER_DONE);
        }
        boolean sameLedger(Snapshot b){
            return ticks==b.ticks&&posts==b.posts&&removed==b.removed&&activations==b.activations
                &&deactivations==b.deactivations&&bases.equals(b.bases);
        }
        JSONObject json() throws Exception{
            JSONObject j=new JSONObject();
            String[] keys={"sameOriginal","sameView","sameCover","sameTask","workReady","coverReady","workStarted",
                "workResumed","workDestroyed","coverDestroyed","armed","active","pending","queued","coverTraceOverflow"};
            boolean[] values={sameOriginal,sameView,sameCover,sameTask,workReady,coverReady,workStarted,workResumed,
                workDestroyed,coverDestroyed,armed,active,pending,queued,coverTraceOverflow};
            for(int i=0;i<keys.length;i++)j.put(keys[i],values[i]);
            String[] nk={"workCreations","coverCreations","token","ticks","posts","removed","activations","deactivations","violations"};
            int[] nv={workCreations,coverCreations,token,ticks,posts,removed,activations,deactivations,violations};
            for(int i=0;i<nk.length;i++)j.put(nk[i],nv[i]);
            j.put("workTrace",new JSONArray(workTrace));j.put("coverTrace",new JSONArray(coverTrace));
            j.put("activationBases",new JSONArray(bases));
            return j;
        }
    }
    Snapshot snapshot(){
        AtomicReference<Snapshot> out=new AtomicReference<>();
        runOnMainSync(()->out.set(new Snapshot()));return out.get();
    }
    Snapshot await(JSONObject r,String key,int phase,int frozen) throws Exception{
        long deadline=SystemClock.elapsedRealtime()+15000;
        while(SystemClock.elapsedRealtime()<deadline){
            Snapshot s=snapshot();r.put(key,s.json());
            if(!s.sameOriginal||!s.sameView||!s.sameCover||s.workCreations!=1||!s.ledger())return null;
            if(s.phase(phase,frozen))return s;
            SystemClock.sleep(100);
        }
        return null;
    }
    static boolean near(int a,int b){
        for(int shift:new int[]{16,8,0})
            if(Math.abs(((a>>shift)&255)-((b>>shift)&255))>4)return false;
        return true;
    }
    boolean display(JSONArray ds,UiAutomation ui,int phase,int frozen) throws Exception{
        JSONObject d=new JSONObject();ds.put(d);
        d.put("phase",phase);d.put("samples",0);d.put("matchPoints",0);
        d.put("otherColorPoints",0);d.put("verified",false);
        int own=phase==1?CoverActivity.COLOR:WorkActivity.COLOR,other=phase==1?WorkActivity.COLOR:CoverActivity.COLOR;
        long deadline=SystemClock.elapsedRealtime()+8000;
        for(int i=1;i<=10&&SystemClock.elapsedRealtime()<deadline;i++){
            Snapshot before=snapshot();if(!before.phase(phase,frozen))return false;
            d.put("samples",i);
            Bitmap shot=ui.takeScreenshot();
            if(shot!=null){
                Bitmap pixels=shot;
                try{
                    if(shot.getConfig()==Bitmap.Config.HARDWARE)pixels=shot.copy(Bitmap.Config.ARGB_8888,false);
                    Rect b=before.rect;
                    if(pixels!=null&&b.left>=0&&b.top>=0&&b.right<=pixels.getWidth()&&b.bottom<=pixels.getHeight()){
                        int matches=0,others=0;
                        for(int x:new int[]{25,50,75})for(int y:new int[]{25,50,75}){
                            int color=pixels.getPixel(b.left+b.width()*x/100,b.top+b.height()*y/100);
                            if(near(color,own))matches++;if(near(color,other))others++;
                        }
                        d.put("matchPoints",matches);d.put("otherColorPoints",others);
                        Snapshot after=snapshot();
                        if(!after.phase(phase,frozen)||!before.rect.equals(after.rect))return false;
                        if(matches==9&&others==0){d.put("verified",true);return true;}
                    }
                }finally{if(pixels!=null&&pixels!=shot)pixels.recycle();shot.recycle();}
            }
            SystemClock.sleep(150);
        }
        return false;
    }
    boolean execute(JSONObject r) throws Exception{
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        for(String k:new String[]{"appUidVerified","processNameVerified","process64Bit","coverLaunchRequested",
            "coverFinishRequested","cleanupVerified"})r.put(k,false);
        for(String k:new String[]{"initial","stopped","returned","cleanup"})r.put(k,JSONObject.NULL);
        r.put("primaryAbi","other");r.put("kernelArch","other");
        JSONArray quiet=new JSONArray(),displays=new JSONArray();r.put("quiet",quiet);r.put("displays",displays);
        Context ctx=getTargetContext();int uid=Process.myUid();
        boolean owned=PACKAGE.equals(ctx.getPackageName())&&uid>=10000&&uid==ctx.getApplicationInfo().uid;
        boolean named=PACKAGE.equals(Application.getProcessName()),bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        r.put("appUidVerified",owned);r.put("processNameVerified",named);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!named||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel))return false;

        r.put("boundary","initial");r.put("outcome","initial_unverified");
        original=(WorkActivity)startActivitySync(new Intent(ctx,WorkActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        if(original==null)return false;
        runOnMainSync(()->originalView=original.view);
        long deadline=SystemClock.elapsedRealtime()+15000;
        boolean ready=false;
        while(SystemClock.elapsedRealtime()<deadline){
            Snapshot s=snapshot();
            if(!s.sameOriginal||!s.sameView||s.workCreations!=1||s.violations!=0)return false;
            if(s.workReady){ready=true;break;}
            SystemClock.sleep(100);
        }
        if(!ready)return false;
        runOnMainSync(()->original.arm());
        Snapshot initial=await(r,"initial",0,0);if(initial==null)return false;
        UiAutomation ui=getUiAutomation();
        r.put("boundary","initial_display");r.put("outcome","display_unverified");
        if(ui==null||!display(displays,ui,0,0))return false;

        r.put("boundary","cover");r.put("outcome","cover_unverified");
        // Activity context, no NEW_TASK, same package and task.
        runOnMainSync(()->original.startActivity(new Intent(original,CoverActivity.class)));
        r.put("coverLaunchRequested",true);
        deadline=SystemClock.elapsedRealtime()+15000;
        while(SystemClock.elapsedRealtime()<deadline&&ownedCover==null){
            runOnMainSync(()->ownedCover=CoverActivity.instance);
            if(ownedCover==null)SystemClock.sleep(100);
        }
        if(ownedCover==null)return false;
        Snapshot stopped=await(r,"stopped",1,initial.ticks);if(stopped==null)return false;
        r.put("boundary","cover_display");r.put("outcome","display_unverified");
        if(!display(displays,ui,1,stopped.ticks))return false;

        r.put("boundary","quiet_window");r.put("outcome","suspension_unverified");
        long start=SystemClock.elapsedRealtime();
        for(int i=0;i<3;i++){
            if(i>0)SystemClock.sleep(550);
            Snapshot q=snapshot();JSONObject observation=new JSONObject();
            observation.put("elapsedMs",SystemClock.elapsedRealtime()-start);observation.put("state",q.json());
            quiet.put(observation);
            if(!q.phase(1,stopped.ticks)||!stopped.sameLedger(q))return false;
        }
        for(int i=1;i<3;i++)
            if(quiet.getJSONObject(i).getLong("elapsedMs")-quiet.getJSONObject(i-1).getLong("elapsedMs")<500)return false;

        r.put("boundary","return");r.put("outcome","return_unverified");
        runOnMainSync(()->ownedCover.finish());r.put("coverFinishRequested",true);
        Snapshot returned=await(r,"returned",2,stopped.ticks);if(returned==null)return false;
        r.put("boundary","return_display");r.put("outcome","display_unverified");
        if(!display(displays,ui,2,stopped.ticks))return false;
        Snapshot finalReturned=snapshot();r.put("returned",finalReturned.json());
        return finalReturned.phase(2,stopped.ticks);
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{ok=execute(r);}
        catch(Exception e){try{r.put("outcome","runtime_error");}catch(Exception ignored){}}
        finally{
            if(original!=null)try{
                AtomicReference<Snapshot> cleaned=new AtomicReference<>();
                runOnMainSync(()->{original.disarm();cleaned.set(new Snapshot());});
                Snapshot s=cleaned.get();r.put("cleanup",s.json());
                boolean clean=s.ledger()&&!s.armed&&!s.active&&!s.pending&&!s.queued;
                r.put("cleanupVerified",clean);if(!clean)ok=false;
            }catch(Exception e){ok=false;try{r.put("outcome","cleanup_unverified");}catch(Exception ignored){}}
        }
        try{
            if(ok&&r.getBoolean("cleanupVerified")){r.put("boundary","complete");r.put("outcome","pass");}
            else if(ok){ok=false;r.put("boundary","cleanup");r.put("outcome","cleanup_unverified");}
        }catch(Exception e){ok=false;}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
