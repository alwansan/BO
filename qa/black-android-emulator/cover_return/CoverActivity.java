package org.blacklab.coverprobe;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.view.WindowManager;
import java.util.ArrayList;

/** Opaque same-task cover owned by the same synthetic package. */
public final class CoverActivity extends Activity {
    static final int COLOR=0xffdc8028;
    static CoverActivity instance;
    static int creations;
    final ArrayList<String> lifecycle=new ArrayList<>();
    View view;
    int taskAtCreate;
    boolean started,resumed,destroyed,traceOverflow;
    void event(String name){if(lifecycle.size()>=24)traceOverflow=true;else lifecycle.add(name);}
    @Override protected void onCreate(Bundle state){
        super.onCreate(state);instance=this;creations++;taskAtCreate=getTaskId();event("create");
        if(state!=null)traceOverflow=true;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        view=new View(this);view.setBackgroundColor(COLOR);setContentView(view);
    }
    @Override protected void onStart(){super.onStart();started=true;event("start");}
    @Override protected void onResume(){super.onResume();resumed=true;event("resume");}
    @Override protected void onPause(){resumed=false;event("pause");super.onPause();}
    @Override protected void onStop(){started=false;event("stop");super.onStop();}
    @Override protected void onDestroy(){destroyed=true;event("destroy");super.onDestroy();}
}
