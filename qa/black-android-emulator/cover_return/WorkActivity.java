package org.blacklab.coverprobe;

import android.app.Activity;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.WindowManager;
import java.util.ArrayList;

/** Main-thread-owned periodic work. Only one pending callback at any time. */
public final class WorkActivity extends Activity {
    static final int COLOR=0xff2458c8,TOKEN=731;
    static WorkActivity current;
    static int creations;
    final ArrayList<String> lifecycle=new ArrayList<>();
    final ArrayList<Integer> activationBases=new ArrayList<>();
    final Handler handler=new Handler(Looper.getMainLooper());
    View view;
    int token,ticks,posts,removed,activations,deactivations,violations;
    boolean started,resumed,destroyed,armed,active,pending;

    void event(String name){
        if(lifecycle.size()>=24){violations++;return;}
        lifecycle.add(name);
    }
    boolean eligible(){
        return armed&&current==this&&started&&resumed&&!destroyed&&hasWindowFocus()
            &&view!=null&&view.isShown()&&view.isAttachedToWindow();
    }
    final Runnable tick=new Runnable(){
        @Override public void run(){
            if(Looper.myLooper()!=Looper.getMainLooper()||!pending||!active||!eligible()){
                violations++;pending=false;stopWork();return;
            }
            pending=false;
            if(ticks>=512){violations++;stopWork();return;}
            ticks++;
            postNext();
        }
    };
    void postNext(){
        if(!active||!eligible()||pending||handler.hasCallbacks(tick)){violations++;stopWork();return;}
        if(!handler.postDelayed(tick,100)){violations++;stopWork();return;}
        posts++;pending=true;
    }
    void stopWork(){
        if(active){active=false;deactivations++;}
        boolean queued=handler.hasCallbacks(tick);
        if(queued!=pending)violations++;
        if(pending){handler.removeCallbacks(tick);removed++;pending=false;}
        else if(queued)handler.removeCallbacks(tick);
        if(handler.hasCallbacks(tick))violations++;
    }
    void reconcile(){
        if(!eligible()){stopWork();return;}
        if(active)return;
        if(pending||handler.hasCallbacks(tick)||activationBases.size()>=8){violations++;stopWork();return;}
        active=true;activations++;activationBases.add(ticks);postNext();
    }
    void arm(){
        if(armed||token!=0||!resumed||!hasWindowFocus()){violations++;return;}
        token=TOKEN;armed=true;reconcile();
    }
    void disarm(){armed=false;stopWork();}

    @Override protected void onCreate(Bundle state){
        super.onCreate(state);creations++;current=this;event("create");
        if(state!=null)violations++;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setTurnScreenOn(true);
        view=new View(this);view.setBackgroundColor(COLOR);setContentView(view);
    }
    @Override protected void onStart(){super.onStart();started=true;event("start");reconcile();}
    @Override protected void onResume(){super.onResume();resumed=true;event("resume");reconcile();}
    @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);reconcile();}
    @Override protected void onPause(){resumed=false;event("pause");stopWork();super.onPause();}
    @Override protected void onStop(){started=false;event("stop");stopWork();super.onStop();}
    @Override protected void onRestart(){super.onRestart();event("restart");}
    @Override protected void onDestroy(){
        destroyed=true;event("destroy");disarm();if(current==this)current=null;super.onDestroy();
    }
}
