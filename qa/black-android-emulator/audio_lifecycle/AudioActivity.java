package org.blacklab.audioprobe;

import android.app.Activity;
import android.os.Bundle;
import android.view.WindowManager;
import android.widget.TextView;

public final class AudioActivity extends Activity {
    static AudioActivity current;
    boolean resumed,retired;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);current=this;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setTurnScreenOn(true);
        TextView v=new TextView(this);v.setText("Synthetic audio lifecycle probe");setContentView(v);
    }
    @Override protected void onResume(){super.onResume();resumed=true;}
    @Override protected void onPause(){resumed=false;retired=true;super.onPause();}
    @Override protected void onDestroy(){retired=true;if(current==this)current=null;super.onDestroy();}
}
