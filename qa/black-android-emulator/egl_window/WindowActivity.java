package org.blacklab.windowprobe;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.Bundle;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowManager;
import android.widget.FrameLayout;

/** Owned surfaces. Every surface and EGL operation is serialized on the main thread. */
public final class WindowActivity extends Activity {
    static WindowActivity current;
    static int creations;
    FrameLayout root;
    Slot slot;
    boolean resumed,destroyed;
    @Override protected void onCreate(Bundle b){
        super.onCreate(b);current=this;creations++;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setTurnScreenOn(true);
        root=new FrameLayout(this);root.setBackgroundColor(Color.BLACK);setContentView(root);
    }
    @Override protected void onResume(){super.onResume();resumed=true;}
    @Override protected void onPause(){resumed=false;super.onPause();}
    @Override protected void onDestroy(){destroyed=true;if(current==this)current=null;super.onDestroy();}
    final class Slot implements SurfaceHolder.Callback {
        final int generation;
        final SurfaceView view;
        int created,changed,destroyed,width,height,format;
        Slot(int g){generation=g;view=new SurfaceView(WindowActivity.this);
            view.getHolder().setFormat(PixelFormat.RGBA_8888);view.getHolder().addCallback(this);}
        @Override public void surfaceCreated(SurfaceHolder h){created++;WindowProbe.owner.event("created_"+generation);}
        @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int hgt){
            changed++;width=w;height=hgt;format=f;
        }
        @Override public void surfaceDestroyed(SurfaceHolder h){
            // A rendering operation cannot be concurrent on this same main thread.
            WindowProbe.owner.surfaceGoingAway(this);
            destroyed++;WindowProbe.owner.event("destroyed_"+generation);
        }
        boolean ready(){
            return current==WindowActivity.this&&resumed&&!WindowActivity.this.destroyed&&hasWindowFocus()
                &&slot==this&&created==1&&changed>=1&&destroyed==0&&format==PixelFormat.RGBA_8888
                &&width>=96&&height>=96&&view.getWidth()==width&&view.getHeight()==height&&view.isShown()
                &&view.getHolder().getSurface().isValid();
        }
    }
    Slot add(int g){
        if(slot!=null)throw new IllegalStateException();
        Slot s=new Slot(g);slot=s;
        int m=Math.round(32*getResources().getDisplayMetrics().density);
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(-1,-1);lp.setMargins(m,m,m,m);
        WindowProbe.owner.event("add_"+g);root.addView(s.view,lp);return s;
    }
    void remove(Slot s){
        if(slot!=s)throw new IllegalStateException();
        WindowProbe.owner.event("remove_"+s.generation);
        root.removeView(s.view);slot=null;
    }
}
