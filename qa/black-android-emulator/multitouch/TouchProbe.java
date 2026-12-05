package org.blacklab.touchprobe;

import android.app.Activity;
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
import android.view.InputDevice;
import android.view.MotionEvent;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** All injections target the instrumented synthetic app; screenshots remain in memory. */
public final class TouchProbe extends Instrumentation {
    static final int[] CHECKPOINTS={0,3,4,6,9,10,11,12};
    @Override public void onCreate(Bundle args) { super.onCreate(args);start(); }

    private static final class Snapshot {
        final TouchActivity activity;
        final TouchActivity.TouchView view;
        final Rect rect;
        final boolean ready;
        final int mask,rejected;
        final String firstReject;
        final ArrayList<TouchActivity.EventEvidence> events;
        Snapshot(TouchActivity a) {
            activity=a;view=a.view;
            int[] loc=new int[2];view.getLocationOnScreen(loc);
            rect=new Rect(loc[0],loc[1],loc[0]+view.getWidth(),loc[1]+view.getHeight());
            ready=TouchActivity.creations==1&&a.resumed&&!a.retired&&a.hasWindowFocus()
                &&view.isShown()&&view.isAttachedToWindow()&&view.hasFocus()
                &&rect.width()>=96&&rect.height()>=96&&rect.width()<=4096&&rect.height()<=4096;
            mask=view.mask;rejected=view.rejected;firstReject=view.firstReject;
            events=new ArrayList<>(view.events);
        }
    }
    private Snapshot snapshot() {
        AtomicReference<Snapshot> out=new AtomicReference<>();
        runOnMainSync(()->{
            TouchActivity a=TouchActivity.current;
            if(a!=null&&a.view!=null) out.set(new Snapshot(a));
        });
        return out.get();
    }
    private static boolean same(Snapshot s,Snapshot t) {
        return s!=null&&t!=null&&s.ready&&t.ready&&s.activity==t.activity&&s.view==t.view&&s.rect.equals(t.rect);
    }
    private static boolean state(Snapshot s,int step,int mask) {
        return s!=null&&s.ready&&s.rejected==0&&s.events.size()==step&&s.mask==mask;
    }
    private Snapshot ready(TouchActivity a) {
        long deadline=SystemClock.elapsedRealtime()+20000;
        Snapshot previous=null;
        while(SystemClock.elapsedRealtime()<deadline){
            Snapshot s=snapshot();
            if(s!=null&&(s.activity!=a||s.rejected!=0||!s.events.isEmpty())) return null;
            if(same(previous,s)) return s;
            previous=s;SystemClock.sleep(200);
        }
        return null;
    }
    private static void capture(JSONObject r,Snapshot s) throws Exception {
        if(s==null) return;
        JSONArray events=new JSONArray();
        for(TouchActivity.EventEvidence e:s.events) events.put(e.json());
        r.put("events",events);r.put("acceptedEvents",s.events.size());
        r.put("rejectedEvents",s.rejected);r.put("firstReject",s.firstReject);
        r.put("activeMask",s.mask);
    }
    private Snapshot received(JSONObject r,Snapshot origin,int step,int mask) throws Exception {
        long deadline=SystemClock.elapsedRealtime()+3000;
        while(SystemClock.elapsedRealtime()<deadline) {
            Snapshot s=snapshot();capture(r,s);
            if(!same(origin,s)||s.rejected!=0||s.events.size()>step) return null;
            if(state(s,step,mask)) return s;
            if(s.events.size()==step) return null;
            SystemClock.sleep(100);
        }
        return null;
    }
    private static boolean near(int a,int b) {
        for(int shift:new int[]{16,8,0})
            if(Math.abs(((a>>shift)&255)-((b>>shift)&255))>4) return false;
        return true;
    }
    private static int matches(Bitmap b,Rect rect,int step,int mask,int firstQuadrant) {
        if(b==null||rect.left<0||rect.top<0||rect.right>b.getWidth()||rect.bottom>b.getHeight()) return -1;
        int total=0;int[] colors=TouchActivity.palette(step,mask);
        for(int q=firstQuadrant;q<4;q++){
            int cx=q%2==0?25:75,cy=q/2==0?25:75;
            for(int dx:new int[]{-5,0,5}) for(int dy:new int[]{-5,0,5}){
                int x=rect.left+rect.width()*(cx+dx)/100,y=rect.top+rect.height()*(cy+dy)/100;
                if(near(b.getPixel(x,y),colors[q])) total++;
            }
        }
        return total;
    }
    private boolean display(JSONObject r,JSONArray observations,UiAutomation ui,Snapshot origin,
                            int step,int mask,int priorStep,int priorMask) throws Exception {
        JSONObject d=new JSONObject();
        d.put("step",step);d.put("expectedMask",mask);d.put("samples",0);
        d.put("matchPoints",0);d.put("priorMarkerPoints",0);d.put("verified",false);
        observations.put(d);
        long deadline=SystemClock.elapsedRealtime()+10000;
        for(int i=1;i<=12&&SystemClock.elapsedRealtime()<deadline;i++){
            Snapshot before=snapshot();capture(r,before);
            if(!same(origin,before)||!state(before,step,mask)) return false;
            d.put("samples",i);
            Bitmap shot=ui.takeScreenshot();
            if(shot!=null){
                Bitmap pixels=shot;
                try{
                    if(shot.getConfig()==Bitmap.Config.HARDWARE) pixels=shot.copy(Bitmap.Config.ARGB_8888,false);
                    int own=matches(pixels,origin.rect,step,mask,0);
                    int stale=priorStep<0?0:matches(pixels,origin.rect,priorStep,priorMask,2);
                    d.put("matchPoints",Math.max(0,own));d.put("priorMarkerPoints",Math.max(0,stale));
                    Snapshot after=snapshot();capture(r,after);
                    if(!same(origin,after)||!state(after,step,mask)) return false;
                    if(own==36&&stale==0){d.put("verified",true);return true;}
                }finally{
                    if(pixels!=null&&pixels!=shot) pixels.recycle();
                    shot.recycle();
                }
            }
            SystemClock.sleep(200);
        }
        return false;
    }

    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        r.put("appUidVerified",false);r.put("process64Bit",false);
        r.put("primaryAbi","other");r.put("kernelArch","other");r.put("stableOwnedView",false);
        r.put("viewWidth",0);r.put("viewHeight",0);r.put("injectionAttempts",0);r.put("injectionCallsReturned",0);
        r.put("acceptedEvents",0);r.put("rejectedEvents",0);r.put("firstReject","none");r.put("activeMask",0);
        r.put("events",new JSONArray());JSONArray observations=new JSONArray();r.put("displayObservations",observations);
        Context context=getTargetContext();int uid=Process.myUid();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        boolean owned="org.blacklab.touchprobe".equals(context.getPackageName())&&uid>=10000
            &&uid==context.getApplicationInfo().uid;
        boolean bit64=Process.is64Bit();
        r.put("appUidVerified",owned);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel)) return false;
        r.put("boundary","initial_view");r.put("outcome","owned_view_unverified");
        TouchActivity a=(TouchActivity)startActivitySync(new Intent(context,TouchActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        UiAutomation ui=getUiAutomation();
        if(a==null||ui==null) return false;
        Snapshot origin=ready(a);capture(r,origin);
        if(!state(origin,0,0)) return false;
        r.put("stableOwnedView",true);r.put("viewWidth",origin.rect.width());r.put("viewHeight",origin.rect.height());
        r.put("boundary","display_checkpoint");r.put("outcome","display_unverified");
        if(!display(r,observations,ui,origin,0,0,-1,0)) return false;

        int priorStep=0,priorMask=0,mask=0,nextCheckpoint=1;
        long downTime=0,lastEventTime=0;
        for(int i=0;i<TouchActivity.PLAN.length;i++){
            int step=i+1;TouchActivity.Step p=TouchActivity.PLAN[i];
            r.put("boundary","input_dispatch");r.put("outcome","input_unverified");
            Snapshot before=snapshot();capture(r,before);
            if(!same(origin,before)||!state(before,i,mask)) return false;
            long eventTime=SystemClock.uptimeMillis();
            if(eventTime<=lastEventTime){SystemClock.sleep(2);eventTime=SystemClock.uptimeMillis();}
            if(eventTime<=lastEventTime) return false;
            if(p.action==MotionEvent.ACTION_DOWN) downTime=eventTime;
            MotionEvent.PointerProperties[] props=new MotionEvent.PointerProperties[p.ids.length];
            MotionEvent.PointerCoords[] coords=new MotionEvent.PointerCoords[p.ids.length];
            int action=p.action;
            for(int j=0;j<p.ids.length;j++){
                props[j]=new MotionEvent.PointerProperties();props[j].id=p.ids[j];props[j].toolType=MotionEvent.TOOL_TYPE_FINGER;
                coords[j]=new MotionEvent.PointerCoords();
                coords[j].x=origin.rect.left+origin.rect.width()*p.x[j]/100f;
                coords[j].y=origin.rect.top+origin.rect.height()*p.y[j]/100f;
                coords[j].pressure=1;coords[j].size=1;
                if((p.action==MotionEvent.ACTION_POINTER_DOWN||p.action==MotionEvent.ACTION_POINTER_UP)&&p.ids[j]==p.changedId)
                    action|=j<<MotionEvent.ACTION_POINTER_INDEX_SHIFT;
            }
            MotionEvent event=MotionEvent.obtain(downTime,eventTime,action,p.ids.length,props,coords,
                0,0,1f,1f,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
            r.put("injectionAttempts",step);
            try{sendPointerSync(event);r.put("injectionCallsReturned",step);}
            finally{event.recycle();}
            lastEventTime=eventTime;
            Snapshot after=received(r,origin,step,p.afterMask);
            if(after==null) return false;
            mask=p.afterMask;
            if(nextCheckpoint<CHECKPOINTS.length&&CHECKPOINTS[nextCheckpoint]==step){
                r.put("boundary","display_checkpoint");r.put("outcome","display_unverified");
                if(!display(r,observations,ui,origin,step,mask,priorStep,priorMask)) return false;
                priorStep=step;priorMask=mask;nextCheckpoint++;
            }
        }
        Snapshot last=snapshot();capture(r,last);
        if(!same(origin,last)||!state(last,12,0)||observations.length()!=CHECKPOINTS.length) return false;
        r.put("boundary","complete");r.put("outcome","pass");return true;
    }
    @Override public void onStart() {
        JSONObject r=new JSONObject();boolean ok=false;
        try{ok=execute(r);}catch(Exception e){
            try{capture(r,snapshot());r.put("outcome","runtime_error");}catch(Exception ignored){}
        }
        Bundle b=new Bundle();b.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
