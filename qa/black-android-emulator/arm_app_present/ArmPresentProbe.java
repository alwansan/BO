package org.blacklab.armpresentprobe;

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
import android.view.Surface;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** Verify a Vulkan-produced composed frame, not only the WSI return code. */
public final class ArmPresentProbe extends Instrumentation {
    static final int[][] PALETTES={
        {0xffff0000,0xff00ff00,0xff0000ff,0xffffff00},
        {0xff00ffff,0xffff00ff,0xffffffff,0xff000000}
    };
    private static native String openNative(Surface surface,int width,int height,int uid,int pid,int tid);
    private static native String presentNative(int ordinal);
    @Override public void onCreate(Bundle args) { super.onCreate(args); start(); }

    private static final class Snapshot {
        final ArmPresentActivity activity;
        final Surface surface;
        final int changes;
        final Rect rect,frame;
        final boolean ready;
        Snapshot(ArmPresentActivity a) {
            activity=a;changes=a.changes;
            surface=a.view.getHolder().getSurface();
            frame=new Rect(a.view.getHolder().getSurfaceFrame());
            int[] location=new int[2];a.view.getLocationOnScreen(location);
            rect=new Rect(location[0],location[1],location[0]+a.view.getWidth(),location[1]+a.view.getHeight());
            ready=ArmPresentActivity.creations==1&&a.resumed&&!a.retired&&a.hasWindowFocus()
                &&a.view.isShown()&&surface.isValid()&&a.created==1&&a.destroyed==0&&changes>=1
                &&rect.width()>=96&&rect.height()>=96&&rect.width()<=4096&&rect.height()<=4096
                &&frame.width()==rect.width()&&frame.height()==rect.height();
        }
    }
    private Snapshot snapshot() {
        AtomicReference<Snapshot> out=new AtomicReference<>();
        runOnMainSync(()->{
            ArmPresentActivity a=ArmPresentActivity.current;
            if(a!=null&&a.view!=null) out.set(new Snapshot(a));
        });
        return out.get();
    }
    private static boolean same(Snapshot a,Snapshot b) {
        return a!=null&&b!=null&&a.ready&&b.ready&&a.activity==b.activity&&a.surface==b.surface
            &&a.changes==b.changes&&a.rect.equals(b.rect)&&a.frame.equals(b.frame);
    }
    private Snapshot awaitStable(ArmPresentActivity expected) {
        long deadline=SystemClock.elapsedRealtime()+20000;
        Snapshot previous=null;
        while(SystemClock.elapsedRealtime()<deadline) {
            Snapshot current=snapshot();
            if(current!=null&&current.activity!=expected) return null;
            if(same(previous,current)) return current;
            previous=current;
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
            &&f.getInt("submitFenceResult")==0&&f.getBoolean("presentPathComplete");
    }
    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        r.put("appUidVerified",false);r.put("process64Bit",false);r.put("primaryAbi","other");
        r.put("kernelArch","other");r.put("libraryLoaded",false);r.put("stableInitialSurface",false);
        r.put("viewWidth",0);r.put("viewHeight",0);r.put("initialSurfaceChanges",0);
        r.put("nativeInit",JSONObject.NULL);
        JSONArray frames=new JSONArray();r.put("frames",frames);
        r.put("sameSurfaceBothFrames",false);r.put("javaCallerRetained",false);
        Context context=getTargetContext();
        int uid=Process.myUid();
        boolean owned="org.blacklab.armpresentprobe".equals(context.getPackageName())
            &&"org.blacklab.armpresentprobe".equals(Application.getProcessName())
            &&uid>=10000&&uid==context.getApplicationInfo().uid;
        Thread caller=Thread.currentThread();int pid=Process.myPid(),tid=Process.myTid();
        boolean bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0];
        String kernel=Os.uname().machine;
        r.put("appUidVerified",owned);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        boolean advertised=false;
        for(String supported:Build.SUPPORTED_ABIS)if("arm64-v8a".equals(supported))advertised=true;
        if(!owned||!bit64||!advertised||!"x86_64".equals(abi)||!"x86_64".equals(kernel)) return false;
        r.put("boundary","library_load");r.put("outcome","library_unverified");
        System.loadLibrary("blackarmpresent");r.put("libraryLoaded",true);
        r.put("boundary","initial_surface");r.put("outcome","surface_unverified");
        Intent intent=new Intent(context,ArmPresentActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        ArmPresentActivity activity=(ArmPresentActivity)startActivitySync(intent);
        UiAutomation ui=getUiAutomation();
        if(activity==null||ui==null) return false;
        Snapshot s=awaitStable(activity);
        if(s==null) return false;
        r.put("stableInitialSurface",true);r.put("viewWidth",s.rect.width());r.put("viewHeight",s.rect.height());
        r.put("initialSurfaceChanges",s.changes);
        r.put("boundary","native_init");r.put("outcome","swapchain_unverified");
        JSONObject init=new JSONObject(openNative(s.surface,s.frame.width(),s.frame.height(),uid,pid,tid));
        r.put("nativeInit",init);
        if(!init.getBoolean("ready")||init.getInt("vkResult")!=0||init.getInt("nativeMachine")!=183
            ||init.getInt("pointerBytes")!=8||!init.getBoolean("nativeUidMatches")||!init.getBoolean("nativePidMatches")
            ||!init.getBoolean("nativeTidMatches")||!same(s,snapshot())) return false;
        int images=init.getInt("imageCount");
        for(int ordinal=1;ordinal<=2;ordinal++) {
            r.put("boundary",ordinal==1?"first_present":"second_present");r.put("outcome","present_unverified");
            if(!same(s,snapshot())) return false;
            String nativeReport=presentNative(ordinal);
            long returned=SystemClock.elapsedRealtime();
            JSONObject f=new JSONObject(nativeReport);
            f.put("displaySamples",0);f.put("displayMatchPoints",0);f.put("otherPalettePoints",0);
            f.put("postNativeReturnToObservedMs",-1);f.put("displayVerified",false);f.put("stableSurface",false);
            frames.put(f);
            if(!pathPass(f,ordinal,images)||!same(s,snapshot())) return false;
            r.put("boundary",ordinal==1?"first_display":"second_display");r.put("outcome","display_unverified");
            if(!display(ui,s,ordinal,returned,f)) return false;
        }
        boolean stable=same(s,snapshot());r.put("sameSurfaceBothFrames",stable);
        boolean retained=Thread.currentThread()==caller&&Process.myUid()==uid&&Process.myPid()==pid&&Process.myTid()==tid;
        r.put("javaCallerRetained",retained);
        if(!stable||!retained) return false;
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
