package org.blacklab.surfaceprobe;

import android.app.Activity;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowManager;
import android.widget.FrameLayout;

/** Two unique synthetic frames on two Activity generations; main-thread state only. */
public final class ProbeActivity extends Activity implements SurfaceHolder.Callback {
    static final int TOKEN=731;
    static final String STATE="surface_probe_token";
    static final int[][] PALETTES={
        {0xffe02020,0xff20d040,0xff2040e0,0xfff0d020},
        {0xff20d0e0,0xffd020d0,0xfff08020,0xff7020d0}
    };
    static ProbeActivity current;
    static int creations;
    int generation,token,createdSurfaces,destroyedSurfaces,postedFrames;
    boolean restored,resumed,paused,destroyed,saved,drawError;
    long postedAt;
    SurfaceView view;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        generation=++creations;
        token=state==null?0:state.getInt(STATE,0);
        restored=state!=null&&token==TOKEN;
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
        view.getHolder().setFormat(PixelFormat.OPAQUE);
        view.getHolder().addCallback(this);
        setContentView(root);
    }

    @Override protected void onResume() { super.onResume(); resumed=true; }
    @Override protected void onPause() { resumed=false; paused=true; super.onPause(); }
    @Override protected void onSaveInstanceState(Bundle out) {
        out.putInt(STATE,token);
        saved=true;
        super.onSaveInstanceState(out);
    }
    @Override protected void onDestroy() {
        destroyed=true;
        if (current==this) current=null;
        super.onDestroy();
    }
    @Override public void surfaceCreated(SurfaceHolder holder) { createdSurfaces++; }
    @Override public void surfaceDestroyed(SurfaceHolder holder) { destroyedSurfaces++; }

    @Override public void surfaceChanged(SurfaceHolder holder,int format,int width,int height) {
        if (postedFrames!=0||drawError||width<96||height<96) return;
        if (generation<1||generation>2||(generation==2&&!restored)) {
            drawError=true;
            return;
        }
        Canvas canvas=null;
        boolean painted=false;
        try {
            canvas=holder.lockCanvas();
            if (canvas!=null) {
                Paint p=new Paint();
                p.setAntiAlias(false);
                int[] colors=PALETTES[generation-1];
                int w=canvas.getWidth(),h=canvas.getHeight();
                for(int i=0;i<4;i++) {
                    p.setColor(colors[i]);
                    int x=i%2,y=i/2;
                    canvas.drawRect(x*w/2,y*h/2,(x+1)*w/2,(y+1)*h/2,p);
                }
                painted=true;
            }
        } catch (RuntimeException e) {
            drawError=true;
        } finally {
            if(canvas!=null) {
                try {
                    holder.unlockCanvasAndPost(canvas);
                    if(painted&&!drawError) {
                        postedFrames++;
                        postedAt=SystemClock.elapsedRealtime();
                    }
                } catch(RuntimeException e) { drawError=true; }
            }
            if(!painted) drawError=true;
        }
    }
}
