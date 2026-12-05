package org.blacklab.interceptprobe;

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
import android.view.InputDevice;
import android.view.MotionEvent;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

public final class InterceptProbe extends Instrumentation{
    static final String PACKAGE="org.blacklab.interceptprobe";
    static final int[] CHECKPOINTS={0,2,3,5,6,7};
    InterceptActivity activity;
    @Override public void onCreate(Bundle b){super.onCreate(b);start();}
    static final class Snap{
        final InterceptActivity a;
        final InterceptActivity.Parent parent;
        final InterceptActivity.Child child;
        final Rect rect,parentRect;
        final boolean ready;
        final int mask,rejected,cancels,childUps,parentMoves,parentUps,intercepts,armed;
        final String firstReject;
        final ArrayList<JSONObject> rows;
        Snap(InterceptActivity x){
            a=x;parent=x.parent;child=x.child;rect=InterceptActivity.rect(child);
            parentRect=InterceptActivity.rect(parent);ready=x.ready();
            mask=x.mask();rejected=x.rejected;firstReject=x.firstReject;armed=x.armed;
            cancels=x.cancels;childUps=x.childUps;parentMoves=x.parentMoves;parentUps=x.parentUps;
            intercepts=x.intercepts;rows=new ArrayList<>(x.accepted);
        }
    }
    Snap snap(){
        AtomicReference<Snap> out=new AtomicReference<>();
        runOnMainSync(()->{if(activity!=null&&activity.child!=null)out.set(new Snap(activity));});
        return out.get();
    }
    boolean same(Snap a,Snap b){
        return a!=null&&b!=null&&a.ready&&b.ready&&a.a==b.a&&a.parent==b.parent&&a.child==b.child
            &&a.rect.equals(b.rect)&&a.parentRect.equals(b.parentRect);
    }
    boolean state(Snap s,int step){
        int mask=step==0?0:InterceptActivity.AFTER[step-1];
        return s!=null&&s.ready&&s.rejected==0&&s.armed==-1&&s.rows.size()==step&&s.mask==mask
            &&s.intercepts==(step>=3?1:0)&&s.cancels==(step>=3?1:0)&&s.parentMoves==(step>=4?1:0)
            &&s.parentUps==(step>=5?1:0)&&s.childUps==(step>=7?1:0);
    }
    void capture(JSONObject r,Snap s)throws Exception{
        if(s==null)return;
        r.put("events",new JSONArray(s.rows));r.put("acceptedEvents",s.rows.size());
        r.put("rejectedEvents",s.rejected);r.put("firstReject",s.firstReject);
        r.put("activeMask",s.mask);r.put("childCancels",s.cancels);r.put("childUps",s.childUps);
        r.put("parentMoves",s.parentMoves);r.put("parentUps",s.parentUps);r.put("intercepts",s.intercepts);
    }
    static boolean near(int a,int b){
        for(int shift:new int[]{16,8,0})if(Math.abs(((a>>shift)&255)-((b>>shift)&255))>4)return false;
        return true;
    }
    static int matches(Bitmap b,Rect rect,int step,int mask,int first){
        if(b==null||rect.left<0||rect.top<0||rect.right>b.getWidth()||rect.bottom>b.getHeight())return -1;
        int count=0;int[] colors=InterceptActivity.palette(step,mask);
        for(int q=first;q<4;q++){
            int cx=q%2==0?25:75,cy=q/2==0?25:75;
            for(int dx:new int[]{-5,0,5})for(int dy:new int[]{-5,0,5}){
                int x=rect.left+rect.width()*(cx+dx)/100,y=rect.top+rect.height()*(cy+dy)/100;
                if(near(b.getPixel(x,y),colors[q]))count++;
            }
        }
        return count;
    }
    boolean display(JSONObject r,JSONArray ds,UiAutomation ui,Snap origin,int step,int prior)throws Exception{
        JSONObject d=new JSONObject();ds.put(d);
        int mask=step==0?0:InterceptActivity.AFTER[step-1];
        int priorMask=prior<=0?0:InterceptActivity.AFTER[prior-1];
        d.put("step",step);d.put("mask",mask);d.put("samples",0);d.put("matchPoints",0);
        d.put("priorMarkerPoints",0);d.put("verified",false);
        long deadline=SystemClock.elapsedRealtime()+10000;
        for(int i=1;i<=12&&SystemClock.elapsedRealtime()<deadline;i++){
            Snap before=snap();capture(r,before);
            if(!same(origin,before)||!state(before,step))return false;
            d.put("samples",i);Bitmap shot=ui.takeScreenshot();
            if(shot!=null){
                Bitmap pixels=shot;
                try{
                    if(shot.getConfig()==Bitmap.Config.HARDWARE)pixels=shot.copy(Bitmap.Config.ARGB_8888,false);
                    int own=matches(pixels,origin.rect,step,mask,0);
                    int stale=prior<0?0:matches(pixels,origin.rect,prior,priorMask,2);
                    d.put("matchPoints",Math.max(0,own));d.put("priorMarkerPoints",Math.max(0,stale));
                    Snap after=snap();capture(r,after);
                    if(!same(origin,after)||!state(after,step))return false;
                    if(own==36&&stale==0){d.put("verified",true);return true;}
                }finally{if(pixels!=null&&pixels!=shot)pixels.recycle();shot.recycle();}
            }
            SystemClock.sleep(150);
        }
        return false;
    }
    boolean execute(JSONObject r)throws Exception{
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        for(String k:new String[]{"appUidVerified","processNameVerified","process64Bit","stableOwnedHierarchy"})r.put(k,false);
        for(String k:new String[]{"viewWidth","viewHeight","injectionAttempts","injectionCallsReturned","injectedCancelCount",
            "acceptedEvents","rejectedEvents","activeMask","childCancels","childUps","parentMoves","parentUps","intercepts"})r.put(k,0);
        r.put("firstReject","none");r.put("primaryAbi","other");r.put("kernelArch","other");
        r.put("events",new JSONArray());JSONArray displays=new JSONArray();r.put("displayObservations",displays);
        Context ctx=getTargetContext();int uid=Process.myUid();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        boolean owned=PACKAGE.equals(ctx.getPackageName())&&uid>=10000&&uid==ctx.getApplicationInfo().uid;
        boolean named=PACKAGE.equals(Application.getProcessName()),bit64=Process.is64Bit();
        r.put("appUidVerified",owned);r.put("processNameVerified",named);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!named||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel))return false;
        r.put("boundary","hierarchy");r.put("outcome","hierarchy_unverified");
        activity=(InterceptActivity)startActivitySync(new Intent(ctx,InterceptActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        UiAutomation ui=getUiAutomation();if(activity==null||ui==null)return false;
        Snap origin=null,previous=null;long deadline=SystemClock.elapsedRealtime()+20000;
        while(SystemClock.elapsedRealtime()<deadline){
            Snap s=snap();capture(r,s);
            if(s!=null&&(s.rejected!=0||!s.rows.isEmpty()))return false;
            if(same(previous,s)&&state(s,0)){origin=s;break;}
            previous=s;SystemClock.sleep(200);
        }
        if(origin==null)return false;
        r.put("stableOwnedHierarchy",true);r.put("viewWidth",origin.rect.width());r.put("viewHeight",origin.rect.height());
        r.put("boundary","display_checkpoint");r.put("outcome","display_unverified");
        if(!display(r,displays,ui,origin,0,-1))return false;
        long down=0,last=0;int prior=0,checkpoint=1;
        for(int i=0;i<InterceptActivity.ACTION.length;i++){
            r.put("boundary","input_dispatch");r.put("outcome","dispatch_unverified");
            Snap before=snap();capture(r,before);if(!same(origin,before)||!state(before,i))return false;
            int action=InterceptActivity.ACTION[i];
            // Hard guard: only ordinary DOWN/MOVE/UP, never inject cancellation.
            if(action!=MotionEvent.ACTION_DOWN&&action!=MotionEvent.ACTION_MOVE&&action!=MotionEvent.ACTION_UP)return false;
            long now=SystemClock.uptimeMillis();
            if(now<=last){SystemClock.sleep(2);now=SystemClock.uptimeMillis();}
            if(now<=last)return false;if(action==MotionEvent.ACTION_DOWN)down=now;
            final int index=i;final long dt=down,et=now;final Rect geometry=new Rect(origin.rect);
            boolean[] armed={false};runOnMainSync(()->armed[0]=activity.arm(index,dt,et,geometry));
            if(!armed[0])return false;
            MotionEvent.PointerProperties prop=new MotionEvent.PointerProperties();prop.id=InterceptActivity.ID[i];
            prop.toolType=MotionEvent.TOOL_TYPE_FINGER;
            MotionEvent.PointerCoords coord=new MotionEvent.PointerCoords();
            coord.x=geometry.left+geometry.width()*InterceptActivity.X[i]/100f;
            coord.y=geometry.top+geometry.height()*InterceptActivity.Y[i]/100f;coord.pressure=1;coord.size=1;
            MotionEvent event=MotionEvent.obtain(dt,et,action,1,new MotionEvent.PointerProperties[]{prop},
                new MotionEvent.PointerCoords[]{coord},0,0,1f,1f,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
            r.put("injectionAttempts",i+1);
            try{sendPointerSync(event);r.put("injectionCallsReturned",i+1);}finally{event.recycle();}
            last=et;boolean received=false;deadline=SystemClock.elapsedRealtime()+3000;
            while(SystemClock.elapsedRealtime()<deadline){
                Snap after=snap();capture(r,after);
                if(!same(origin,after)||after.rejected!=0||after.rows.size()>i+1)return false;
                if(state(after,i+1)){received=true;break;}
                if(after.rows.size()==i+1)return false;
                SystemClock.sleep(100);
            }
            if(!received)return false;
            if(checkpoint<CHECKPOINTS.length&&CHECKPOINTS[checkpoint]==i+1){
                r.put("boundary","display_checkpoint");r.put("outcome","display_unverified");
                if(!display(r,displays,ui,origin,i+1,prior))return false;
                prior=i+1;checkpoint++;
            }
        }
        Snap end=snap();capture(r,end);
        if(!same(origin,end)||!state(end,7)||displays.length()!=CHECKPOINTS.length)return false;
        r.put("boundary","complete");r.put("outcome","pass");return true;
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{ok=execute(r);}catch(Exception ex){try{capture(r,snap());r.put("outcome","runtime_error");}catch(Exception ignored){}}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
