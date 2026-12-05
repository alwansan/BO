package org.blacklab.retireprobe;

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
import android.view.Surface;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** Verify a Vulkan-produced composed frame, not only the WSI return code. */
public final class PresentProbe extends Instrumentation {
    static final int[][] PALETTES={
        {0xffff0000,0xff00ff00,0xff0000ff,0xffffff00},
        {0xff00ffff,0xffff00ff,0xffffffff,0xff000000}
    };
    private static native String openNative(Surface surface,int width,int height,int uid,int pid,int generation);
    private static native String presentNative(int ordinal);
    private static native String retireNative(int generation);
    @Override public void onCreate(Bundle args) { super.onCreate(args); start(); }

    private static final class Snapshot {
        final PresentActivity activity;
        final Surface surface;
        final int changes,generation;
        final Rect rect,frame;
        final boolean ready;
        Snapshot(PresentActivity a) {
            activity=a;changes=a.changes;generation=a.generation;
            surface=a.view.getHolder().getSurface();
            frame=new Rect(a.view.getHolder().getSurfaceFrame());
            int[] location=new int[2];a.view.getLocationOnScreen(location);
            rect=new Rect(location[0],location[1],location[0]+a.view.getWidth(),location[1]+a.view.getHeight());
            ready=PresentActivity.creations==generation&&generation>=1&&generation<=2&&a.resumed&&!a.retired&&a.hasWindowFocus()
                &&a.view.isShown()&&surface.isValid()&&a.created==1&&a.destroyed==0&&changes>=1
                &&rect.width()>=96&&rect.height()>=96&&rect.width()<=4096&&rect.height()<=4096
                &&frame.width()==rect.width()&&frame.height()==rect.height();
        }
    }
    private Snapshot snapshot() {
        AtomicReference<Snapshot> out=new AtomicReference<>();
        runOnMainSync(()->{
            PresentActivity a=PresentActivity.current;
            if(a!=null&&a.view!=null) out.set(new Snapshot(a));
        });
        return out.get();
    }
    private static boolean same(Snapshot a,Snapshot b) {
        return a!=null&&b!=null&&a.ready&&b.ready&&a.activity==b.activity&&a.surface==b.surface
            &&a.generation==b.generation&&a.changes==b.changes&&a.rect.equals(b.rect)&&a.frame.equals(b.frame);
    }
    private Snapshot awaitStable(PresentActivity expected,int generation) {
        long deadline=SystemClock.elapsedRealtime()+20000;
        Snapshot previous=null;
        while(SystemClock.elapsedRealtime()<deadline) {
            Snapshot current=snapshot();
            if(current!=null&&current.generation>generation) return null;
            if(current!=null&&current.generation==generation) {
                if(expected!=null&&current.activity!=expected) return null;
                if(same(previous,current)) return current;
                previous=current;
            } else previous=null;
            SystemClock.sleep(200);
        }
        return null;
    }
    private static boolean near(int a,int b) {
        for(int shift:new int[]{16,8,0})
            if(Math.abs(((a>>shift)&255)-((b>>shift)&255))>4) return false;
        return true;
    }
    private static int matches(Bitmap b,Rect rect,int ordinal) {
        if(b==null||rect.left<0||rect.top<0||rect.right>b.getWidth()||rect.bottom>b.getHeight()) return -1;
        int count=0;
        for(int q=0;q<4;q++) {
            int cx=q%2==0?25:75,cy=q/2==0?25:75;
            for(int dx:new int[]{-5,0,5}) for(int dy:new int[]{-5,0,5}) {
                int x=rect.left+rect.width()*(cx+dx)/100,y=rect.top+rect.height()*(cy+dy)/100;
                if(near(b.getPixel(x,y),PALETTES[ordinal-1][q])) count++;
            }
        }
        return count;
    }
    private boolean display(UiAutomation ui,Snapshot s,int ordinal,long returned,JSONObject frame) throws Exception {
        long deadline=SystemClock.elapsedRealtime()+15000;
        for(int i=1;i<=12&&SystemClock.elapsedRealtime()<deadline;i++) {
            if(!same(s,snapshot())) return false;
            frame.put("displaySamples",i);
            Bitmap shot=ui.takeScreenshot();
            if(shot!=null) {
                Bitmap pixels=shot;
                try {
                    if(shot.getConfig()==Bitmap.Config.HARDWARE) pixels=shot.copy(Bitmap.Config.ARGB_8888,false);
                    int own=matches(pixels,s.rect,ordinal),other=matches(pixels,s.rect,3-ordinal);
                    frame.put("displayMatchPoints",Math.max(0,own));frame.put("otherPalettePoints",Math.max(0,other));
                    if(own==36&&other==0&&same(s,snapshot())) {
                        frame.put("postNativeReturnToObservedMs",SystemClock.elapsedRealtime()-returned);
                        frame.put("displayVerified",true);frame.put("stableSurface",true);
                        return true;
                    }
                } finally {
                    if(pixels!=null&&pixels!=shot) pixels.recycle();
                    shot.recycle();
                }
            }
            SystemClock.sleep(250);
        }
        return false;
    }
    private static boolean pathPass(JSONObject f,int ordinal,int images) throws Exception {
        int index=f.getInt("imageIndex");
        return f.getInt("frame")==ordinal&&"complete".equals(f.getString("stage"))&&f.getInt("vkResult")==0
            &&index>=0&&index<images&&f.getInt("acquireResult")==0&&f.getBoolean("commandsRecorded")
            &&f.getInt("submitResult")==0&&f.getInt("presentResult")==0&&f.getInt("perSwapchainResult")==0
            &&f.getInt("submitFenceResult")==0&&f.getInt("presentFenceResult")==0&&f.getBoolean("presentPathComplete");
    }
    private boolean generation(JSONObject r,JSONArray generations,UiAutomation ui,Snapshot s,
                               int ordinal,int uid) throws Exception {
        JSONObject g=new JSONObject();
        g.put("generation",ordinal);g.put("viewWidth",s.rect.width());g.put("viewHeight",s.rect.height());
        g.put("surfaceChanges",s.changes);g.put("nativeInit",JSONObject.NULL);
        g.put("frame",JSONObject.NULL);g.put("retirement",JSONObject.NULL);generations.put(g);
        r.put("boundary","generation_init");r.put("outcome","maintenance_or_swapchain_unverified");
        if(!same(s,snapshot())) return false;
        JSONObject init=new JSONObject(openNative(s.surface,s.frame.width(),s.frame.height(),uid,Process.myPid(),ordinal));
        g.put("nativeInit",init);
        if(!init.getBoolean("ready")||init.getInt("vkResult")!=0||!init.getBoolean("featureEnabled")||!same(s,snapshot())) return false;
        r.put("boundary","generation_present");r.put("outcome","present_unverified");
        String raw=presentNative(ordinal);long returned=SystemClock.elapsedRealtime();
        JSONObject f=new JSONObject(raw);
        f.put("displaySamples",0);f.put("displayMatchPoints",0);f.put("otherPalettePoints",0);
        f.put("postNativeReturnToObservedMs",-1);f.put("displayVerified",false);f.put("stableSurface",false);
        g.put("frame",f);
        if(!pathPass(f,ordinal,init.getInt("imageCount"))||!same(s,snapshot())) return false;
        r.put("boundary","generation_display");r.put("outcome","display_unverified");
        if(!display(ui,s,ordinal,returned,f)) return false;
        r.put("boundary","generation_retire");r.put("outcome","retirement_unverified");
        if(!same(s,snapshot())) return false;
        JSONObject retired=new JSONObject(retireNative(ordinal));g.put("retirement",retired);
        return retired.getInt("generation")==ordinal&&"retired".equals(retired.getString("stage"))
            &&retired.getInt("submitFenceStatus")==0&&retired.getInt("presentFenceStatus")==0
            &&retired.getBoolean("destroyCallsReturned")&&retired.getBoolean("windowReferenceReleased")
            &&retired.getBoolean("retired");
    }

    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        for(String k:new String[]{"appUidVerified","process64Bit","libraryLoaded","recreateRequested",
                "oldActivityRetired","oldActivityDestroyed","oldSurfaceDestroyed",
                "newActivityDistinct","newSurfaceDistinct","newViewDistinct"}) r.put(k,false);
        r.put("primaryAbi","other");r.put("kernelArch","other");r.put("activityCreations",0);
        JSONArray generations=new JSONArray();r.put("generations",generations);
        Context context=getTargetContext();int uid=Process.myUid();
        boolean owned="org.blacklab.retireprobe".equals(context.getPackageName())
            &&uid>=10000&&uid==context.getApplicationInfo().uid;
        boolean bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        r.put("appUidVerified",owned);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");
        r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel)) return false;
        r.put("boundary","library_load");r.put("outcome","library_unverified");
        System.loadLibrary("blackretire");r.put("libraryLoaded",true);
        r.put("boundary","initial_surface");r.put("outcome","surface_unverified");
        Intent intent=new Intent(context,PresentActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        PresentActivity first=(PresentActivity)startActivitySync(intent);
        UiAutomation ui=getUiAutomation();
        if(first==null||ui==null) return false;
        Snapshot s=awaitStable(first,1);
        if(s==null) return false;
        r.put("activityCreations",1);
        if(!generation(r,generations,ui,s,1,uid)) return false;

        r.put("boundary","recreate");r.put("outcome","recreation_unverified");
        final boolean[] requested={false};
        runOnMainSync(()->{
            if(PresentActivity.current==first&&!first.retired&&!first.activityDestroyed&&first.destroyed==0) {
                first.recreate();requested[0]=true;
            }
        });
        r.put("recreateRequested",requested[0]);if(!requested[0]) return false;
        r.put("boundary","second_surface");
        Snapshot next=awaitStable(null,2);
        if(next==null) return false;
        boolean[] facts=new boolean[6];int[] count={0};
        runOnMainSync(()->{
            facts[0]=first.retired;facts[1]=first.activityDestroyed;facts[2]=first.destroyed==1;
            facts[3]=next.activity!=first;facts[4]=next.surface!=s.surface;facts[5]=next.activity.view!=first.view;
            count[0]=PresentActivity.creations;
        });
        String[] keys={"oldActivityRetired","oldActivityDestroyed","oldSurfaceDestroyed",
                       "newActivityDistinct","newSurfaceDistinct","newViewDistinct"};
        for(int i=0;i<keys.length;i++) r.put(keys[i],facts[i]);
        r.put("activityCreations",count[0]);for(boolean fact:facts) if(!fact) return false;
        if(count[0]!=2||!generation(r,generations,ui,next,2,uid)) return false;
        r.put("boundary","complete");r.put("outcome","pass");return true;
    }
    @Override public void onStart() {
        JSONObject r=new JSONObject();boolean ok=false;
        try { ok=execute(r); }
        catch(Exception|LinkageError e) {
            try {r.put("outcome",e instanceof LinkageError?"linkage_error":"runtime_error");} catch(Exception ignored) {}
        }
        Bundle result=new Bundle();result.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
    }
}
