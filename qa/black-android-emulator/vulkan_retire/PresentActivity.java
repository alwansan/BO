package org.blacklab.retireprobe;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.Bundle;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowManager;
import android.widget.FrameLayout;

/** Own a separate window per generation; never draw Canvas. */
public final class PresentActivity extends Activity implements SurfaceHolder.Callback {
    static PresentActivity current;
    static int creations;
    SurfaceView view;
    int generation,created,destroyed,changes;
    boolean resumed,retired,activityDestroyed;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        generation=++creations;
        current=this;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setTurnScreenOn(true);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        view=new SurfaceView(this);
        int margin=Math.round(32*getResources().getDisplayMetrics().density);
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,FrameLayout.LayoutParams.MATCH_PARENT);
        lp.setMargins(margin,margin,margin,margin);
        root.addView(view,lp);
        view.getHolder().setFormat(PixelFormat.RGBA_8888);
        view.getHolder().addCallback(this);
        setContentView(root);
    }
    @Override protected void onResume() { super.onResume(); resumed=true; }
    @Override protected void onPause() { resumed=false; retired=true; super.onPause(); }
    @Override protected void onDestroy() {
        retired=true;activityDestroyed=true;
        if(current==this) current=null;
        super.onDestroy();
    }
    @Override public void surfaceCreated(SurfaceHolder holder) { created++; }
    @Override public void surfaceDestroyed(SurfaceHolder holder) { destroyed++; retired=true; }
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int width,int height) {
        changes++;
    }
}
