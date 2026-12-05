package org.blacklab.surfaceprobe;

import android.app.Activity;
import android.app.Instrumentation;
import android.app.UiAutomation;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import android.view.PixelCopy;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** No external targets, screen recordings, or private inputs. Observe only our own AVD app. */
public final class SurfaceProbe extends Instrumentation {
    static final int POINTS=36, MAX_COPIES=4, MAX_SAMPLES=12;
    static final int COPY_SIZE=96, TOLERANCE=4;

    @Override public void onCreate(Bundle args) { super.onCreate(args); start(); }

    private static final class Snapshot {
        final ProbeActivity activity;
        final int generation,created,destroyed,posts;
        final boolean restored,ready,drawError;
        final long postedAt;
        final Rect rect;
        Snapshot(ProbeActivity a) {
            activity=a;
            generation=a.generation; created=a.createdSurfaces; destroyed=a.destroyedSurfaces;
            posts=a.postedFrames; restored=a.restored; drawError=a.drawError; postedAt=a.postedAt;
            int[] location=new int[2];
            a.view.getLocationOnScreen(location);
            rect=new Rect(location[0],location[1],location[0]+a.view.getWidth(),
                location[1]+a.view.getHeight());
            ready=a.resumed&&!a.destroyed&&a.hasWindowFocus()&&a.view.isShown()
                &&a.view.getHolder().getSurface().isValid()&&created==1&&destroyed==0
                &&posts==1&&!drawError&&rect.width()>=96&&rect.height()>=96;
        }
    }
    private Snapshot snapshot() {
        AtomicReference<Snapshot> value=new AtomicReference<>();
        runOnMainSync(()->{
            ProbeActivity a=ProbeActivity.current;
            if(a!=null&&a.view!=null) value.set(new Snapshot(a));
        });
        return value.get();
    }
    private static boolean same(Snapshot a,Snapshot b) {
        return a!=null&&b!=null&&b.ready&&a.activity==b.activity
            &&a.generation==b.generation&&a.postedAt==b.postedAt&&a.rect.equals(b.rect);
    }

    private static boolean near(int actual,int target) {
        for(int shift:new int[]{16,8,0})
            if(Math.abs(((actual>>shift)&255)-((target>>shift)&255))>TOLERANCE) return false;
        return true;
    }
    private static int matches(Bitmap b,Rect r,int generation) {
        if(b==null||r.left<0||r.top<0||r.right>b.getWidth()||r.bottom>b.getHeight()
            ||r.width()<96||r.height()<96) return -1;
        int count=0;
        int[] palette=ProbeActivity.PALETTES[generation-1];
        for(int quadrant=0;quadrant<4;quadrant++) {
            int cx=quadrant%2==0?25:75,cy=quadrant/2==0?25:75;
            for(int dx:new int[]{-5,0,5}) for(int dy:new int[]{-5,0,5}) {
                int x=r.left+r.width()*(cx+dx)/100,y=r.top+r.height()*(cy+dy)/100;
                if(near(b.getPixel(x,y),palette[quadrant])) count++;
            }
        }
        return count;
    }
    private static JSONObject phase(int generation) throws Exception {
        JSONObject p=new JSONObject();
        p.put("generation",generation); p.put("stateRestored",false);
        p.put("surfaceCreatedCount",0); p.put("surfaceDestroyedCount",0);
        p.put("postedFrames",0); p.put("drawError",false); p.put("resumedFocused",false);
        p.put("viewWidth",0); p.put("viewHeight",0);
        p.put("copyAttempts",0); p.put("copyResult",-1);
        p.put("surfaceMatchPoints",0); p.put("surfaceOtherPalettePoints",0);
        p.put("displaySamples",0); p.put("displayMatchPoints",0); p.put("displayOtherPalettePoints",0);
        p.put("postToSurfaceObservedMs",-1); p.put("postToDisplayObservedMs",-1);
        p.put("surfaceVerified",false); p.put("displayVerified",false);
        p.put("geometryStable",false);
        return p;
    }
    private static void update(JSONObject p,Snapshot s) throws Exception {
        p.put("stateRestored",s.restored); p.put("surfaceCreatedCount",s.created);
        p.put("surfaceDestroyedCount",s.destroyed); p.put("postedFrames",s.posts);
        p.put("drawError",s.drawError); p.put("resumedFocused",s.ready);
        p.put("viewWidth",s.rect.width()); p.put("viewHeight",s.rect.height());
    }

    private Snapshot awaitReady(int generation,JSONObject p) throws Exception {
        long deadline=SystemClock.elapsedRealtime()+20000;
        while(SystemClock.elapsedRealtime()<deadline) {
            Snapshot s=snapshot();
            if(s!=null&&s.generation==generation) {
                update(p,s);
                if(s.drawError||s.created>1||s.destroyed>0) return null;
                if(s.ready) return s;
            } else if(s!=null&&s.generation>generation) return null;
            SystemClock.sleep(200);
        }
        return null;
    }
    private boolean surfaceCopy(Snapshot s,JSONObject p) throws Exception {
        Rect whole=new Rect(0,0,COPY_SIZE,COPY_SIZE);
        for(int attempt=1;attempt<=MAX_COPIES;attempt++) {
            if(!same(s,snapshot())) return false;
            Bitmap b=Bitmap.createBitmap(COPY_SIZE,COPY_SIZE,Bitmap.Config.ARGB_8888);
            CountDownLatch latch=new CountDownLatch(1);
            AtomicInteger result=new AtomicInteger(-2);
            p.put("copyAttempts",attempt);
            runOnMainSync(()->{
                try {
                    if(ProbeActivity.current!=s.activity
                        ||!same(s,new Snapshot(s.activity))) {
                        latch.countDown(); return;
                    }
                    PixelCopy.request(s.activity.view,b,code->{
                        result.set(code); latch.countDown();
                    },new Handler(Looper.getMainLooper()));
                } catch(RuntimeException e) { latch.countDown(); }
            });
            if(!latch.await(2500,TimeUnit.MILLISECONDS)) {
                // Never recycle a destination that a pending request may still use.
                p.put("copyResult",-3);
                return false;
            }
            int code=result.get();
            p.put("copyResult",code);
            try {
                if(code==PixelCopy.SUCCESS) {
                    int current=matches(b,whole,s.generation),other=matches(b,whole,3-s.generation);
                    p.put("surfaceMatchPoints",Math.max(0,current));
                    p.put("surfaceOtherPalettePoints",Math.max(0,other));
                    if(current==POINTS&&other==0&&same(s,snapshot())) {
                        p.put("postToSurfaceObservedMs",SystemClock.elapsedRealtime()-s.postedAt);
                        p.put("surfaceVerified",true);
                        return true;
                    }
                    return false; // no redraw or repeated copy of mismatched content
                }
                if(code!=PixelCopy.ERROR_SOURCE_NO_DATA) return false;
            } finally { b.recycle(); }
            SystemClock.sleep(250);
        }
        return false;
    }

    private boolean composedDisplay(UiAutomation ui,Snapshot s,JSONObject p) throws Exception {
        long deadline=SystemClock.elapsedRealtime()+15000;
        for(int attempt=1;attempt<=MAX_SAMPLES&&SystemClock.elapsedRealtime()<deadline;attempt++) {
            if(!same(s,snapshot())) return false;
            p.put("displaySamples",attempt);
            Bitmap shot=ui.takeScreenshot();
            if(shot!=null) {
                Bitmap pixels=shot;
                try {
                    if(shot.getConfig()==Bitmap.Config.HARDWARE)
                        pixels=shot.copy(Bitmap.Config.ARGB_8888,false);
                    int current=matches(pixels,s.rect,s.generation),other=matches(pixels,s.rect,3-s.generation);
                    p.put("displayMatchPoints",Math.max(0,current));
                    p.put("displayOtherPalettePoints",Math.max(0,other));
                    if(current==POINTS&&other==0&&same(s,snapshot())) {
                        p.put("postToDisplayObservedMs",SystemClock.elapsedRealtime()-s.postedAt);
                        p.put("displayVerified",true);
                        p.put("geometryStable",true);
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

    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity"); r.put("outcome","identity_rejected");
        r.put("appUidVerified",false); r.put("process64Bit",false);
        r.put("primaryAbi","other"); r.put("kernelArch","other");
        for(String key:new String[]{"recreateRequested","oldActivityPaused","oldActivityDestroyed",
                "oldSurfaceDestroyed","oldStateSaved","newActivityDistinct","newSurfaceViewDistinct",
                "restoredTokenVerified"}) r.put(key,false);
        r.put("activityCreations",0);
        JSONArray phases=new JSONArray(); r.put("phases",phases);
        Context context=getTargetContext();
        int uid=Process.myUid();
        boolean appUid="org.blacklab.surfaceprobe".equals(context.getPackageName())
            &&uid>=10000&&uid==context.getApplicationInfo().uid;
        boolean bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0];
        String kernel=Os.uname().machine;
        r.put("appUidVerified",appUid); r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?"x86_64":"other");
        r.put("kernelArch","x86_64".equals(kernel)?"x86_64":"other");
        if(!appUid||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel)) return false;
        r.put("boundary","initial_launch"); r.put("outcome","launch_or_surface_unverified");
        Intent intent=new Intent(context,ProbeActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        ProbeActivity first=(ProbeActivity)startActivitySync(intent);
        UiAutomation ui=getUiAutomation();
        if(first==null||ui==null) return false;
        JSONObject before=phase(1); phases.put(before);
        r.put("boundary","first_surface");
        Snapshot s=awaitReady(1,before);
        if(s==null||s.activity!=first||s.restored||!surfaceCopy(s,before)) return false;
        r.put("boundary","first_display"); r.put("outcome","display_unverified");
        if(!composedDisplay(ui,s,before)) return false;

        r.put("boundary","recreate"); r.put("outcome","lifecycle_unverified");
        AtomicInteger requested=new AtomicInteger(0);
        runOnMainSync(()->{
            if(ProbeActivity.current==first&&same(s,new Snapshot(first))) {
                first.token=ProbeActivity.TOKEN;
                first.recreate();
                requested.set(1);
            }
        });
        r.put("recreateRequested",requested.get()==1);
        if(requested.get()!=1) return false;
        JSONObject after=phase(2); phases.put(after);
        r.put("boundary","second_surface");
        Snapshot n=awaitReady(2,after);
        if(n==null) return false;
        boolean[] facts=new boolean[7];
        int[] creations={0};
        runOnMainSync(()->{
            facts[0]=first.paused;
            facts[1]=first.destroyed;
            facts[2]=first.destroyedSurfaces==1;
            facts[3]=first.saved;
            facts[4]=n.activity!=first;
            facts[5]=n.activity.view!=first.view;
            facts[6]=n.activity.restored&&n.activity.token==ProbeActivity.TOKEN;
            creations[0]=ProbeActivity.creations;
        });
        String[] keys={"oldActivityPaused","oldActivityDestroyed","oldSurfaceDestroyed","oldStateSaved",
            "newActivityDistinct","newSurfaceViewDistinct","restoredTokenVerified"};
        for(int i=0;i<keys.length;i++) r.put(keys[i],facts[i]);
        r.put("activityCreations",creations[0]);
        for(boolean fact:facts) if(!fact) return false;
        if(creations[0]!=2||!n.restored||!surfaceCopy(n,after)) return false;
        r.put("boundary","second_display"); r.put("outcome","display_unverified");
        if(!composedDisplay(ui,n,after)) return false;
        AtomicInteger finalCreations=new AtomicInteger();
        runOnMainSync(()->finalCreations.set(ProbeActivity.creations));
        r.put("activityCreations",finalCreations.get());
        if(finalCreations.get()!=2||!same(n,snapshot())) return false;
        r.put("boundary","complete"); r.put("outcome","pass");
        return true;
    }

    @Override public void onStart() {
        JSONObject r=new JSONObject(); boolean ok=false;
        try { ok=execute(r); }
        catch(Exception e) {
            try { r.put("outcome","runtime_error"); } catch(Exception ignored) {}
        }
        Bundle result=new Bundle();
        result.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
    }
}
