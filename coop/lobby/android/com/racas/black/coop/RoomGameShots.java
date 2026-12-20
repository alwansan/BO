// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.graphics.Bitmap;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.MediaStore;
import android.view.PixelCopy;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import java.io.OutputStream;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Local, explicitly enabled, one-session game surface samples. Android 10+. */
public final class RoomGameShots implements Runnable {
    private static final Handler main=new Handler(Looper.getMainLooper());
    private static final ExecutorService disk=Executors.newSingleThreadExecutor();
    private static volatile RoomGameShots active;
    private final Activity activity;
    private final RoomSession session;
    private final long until=SystemClock.elapsedRealtime()+15*60_000L;
    private RoomStoryWire.Ticket ticket;
    private int remaining=180;
    private RoomGameShots(Activity a,RoomSession s){activity=a;session=s;}

    static void addControl(Activity activity,RoomSession session,LinearLayout panel){
        CheckBox box=new CheckBox(activity);
        box.setText("حفظ صور اللعبة محلياً بعد START كل 5 ثوانٍ لمدة 15 دقيقة كحد أقصى. يتوقف عند مغادرة التطبيق. لا رفع تلقائي.");
        box.setTextColor(android.graphics.Color.WHITE);
        box.setChecked(active!=null&&active.activity==activity);
        box.setOnCheckedChangeListener((button,on)->{
            stop(activity);
            if(on){
                active=new RoomGameShots(activity,session);
                RoomDiagnostics.event("GAME_SHOTS_ENABLED");
                main.postDelayed(active,1000);
            }
        });
        panel.addView(box);
    }
    public static void stop(Activity a){
        RoomGameShots old=active;
        if(old!=null&&old.activity==a){
            active=null;
            main.removeCallbacks(old);
            RoomDiagnostics.event("GAME_SHOTS_STOPPED");
        }
    }
    private static SurfaceView find(View view){
        if(view instanceof SurfaceView&&view.getClass().getName().equals("org.libsdl.app.SDLSurface"))
            return (SurfaceView)view;
        if(view instanceof ViewGroup){
            ViewGroup group=(ViewGroup)view;
            for(int i=0;i<group.getChildCount();i++){
                SurfaceView surface=find(group.getChildAt(i));
                if(surface!=null)return surface;
            }
        }
        return null;
    }
    private boolean valid(){
        return active==this&&!activity.isFinishing()&&!activity.isDestroyed()
            &&SystemClock.elapsedRealtime()<until;
    }
    private void next(){
        if(active!=this)return;
        if(!valid()||remaining==0){stop(activity);return;}
        main.postDelayed(this,5000);
    }
    public void run(){
        if(active!=this)return;
        if(!valid()){stop(activity);return;}
        RoomStoryWire.Ticket current=session.storyStatus().ticket;
        if(ticket!=null&&(current==null||!ticket.same(current))){stop(activity);return;}
        if(current==null||!activity.hasWindowFocus()){next();return;}
        ticket=current;
        SurfaceView surface=find(activity.getWindow().getDecorView());
        if(surface==null||!surface.isShown()||!surface.getHolder().getSurface().isValid()
            ||surface.getWidth()<=surface.getHeight()||surface.getHeight()<1){
            RoomDiagnostics.event("GAME_SHOTS_SURFACE_UNAVAILABLE");
            next();return;
        }
        int w=Math.min(960,surface.getWidth());
        int h=Math.max(1,(int)((long)w*surface.getHeight()/surface.getWidth()));
        remaining--;
        try{
            Bitmap frame=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
            long stamp=System.currentTimeMillis();
            PixelCopy.request(surface,frame,result->{
                RoomStoryWire.Ticket live=session.storyStatus().ticket;
                if(result!=PixelCopy.SUCCESS||!valid()||!activity.hasWindowFocus()
                        ||live==null||!ticket.same(live)){
                    frame.recycle();next();return;
                }
                disk.execute(()->{
                    try{if(active==this)save(frame,stamp);}
                    finally{frame.recycle();main.post(this::next);}
                });
            },main);
        }catch(RuntimeException|OutOfMemoryError failed){
            RoomDiagnostics.event("GAME_SHOTS_CAPTURE_FAILED");stop(activity);
        }
    }
    private void save(Bitmap frame,long stamp){
        ContentResolver resolver=activity.getContentResolver();
        Uri uri=null;
        try{
            ContentValues values=new ContentValues();
            values.put(MediaStore.MediaColumns.DISPLAY_NAME,"BLACK-Game-"+stamp+".jpg");
            values.put(MediaStore.MediaColumns.MIME_TYPE,"image/jpeg");
            values.put(MediaStore.MediaColumns.RELATIVE_PATH,"Download/Games/cl/black log/shots/");
            values.put(MediaStore.MediaColumns.IS_PENDING,1);
            uri=resolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI,values);
            if(uri==null)throw new java.io.IOException();
            try(OutputStream stream=resolver.openOutputStream(uri,"w")){
                if(stream==null||!frame.compress(Bitmap.CompressFormat.JPEG,88,stream))
                    throw new java.io.IOException();
            }
            if(active!=this)return;
            values.clear();
            values.put(MediaStore.MediaColumns.IS_PENDING,0);
            if(resolver.update(uri,values,null,null)!=1)throw new java.io.IOException();
            uri=null;
            RoomDiagnostics.event("GAME_SHOT_SAVED");
        }catch(Exception failed){
            RoomDiagnostics.event("GAME_SHOTS_SAVE_FAILED");
            main.post(()->{if(active==this)stop(activity);});
        }finally{
            if(uri!=null)try{resolver.delete(uri,null,null);}catch(RuntimeException ignored){}
        }
    }
}
