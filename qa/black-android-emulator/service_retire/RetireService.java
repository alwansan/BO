package org.blacklab.retireprobe;

import android.app.Service;
import android.content.Intent;
import android.os.Binder;
import android.os.IBinder;
import android.os.Looper;
import org.json.JSONArray;

/** No start path used by the probe. All observations are on the owning main Looper. */
public final class RetireService extends Service {
    static final JSONArray trace=new JSONArray();
    static int creates,binds,unbinds,destroys,active,lastDestroyed,unexpected;
    static boolean mainOnly=true;
    int serial,value;
    boolean live;
    final Local endpoint=new Local();
    static void event(String s){
        if(Looper.myLooper()!=Looper.getMainLooper())mainOnly=false;
        trace.put(s);
    }
    public final class Local extends Binder {
        int serial(){if(!live)throw new IllegalStateException();return serial;}
        int read(){if(!live)throw new IllegalStateException();return value;}
        void write(int v){if(!live)throw new IllegalStateException();value=v;}
    }
    @Override public void onCreate(){
        super.onCreate();
        if(active!=0)unexpected++;
        serial=++creates;active=serial;value=0;live=true;event("create_"+serial);
    }
    @Override public IBinder onBind(Intent intent){
        if(!live||active!=serial)unexpected++;
        binds++;event("onbind_"+serial);return endpoint;
    }
    @Override public boolean onUnbind(Intent intent){
        if(!live||active!=serial)unexpected++;
        unbinds++;event("onunbind_"+serial);return false;
    }
    @Override public void onRebind(Intent intent){unexpected++;event("unexpected_rebind");}
    @Override public int onStartCommand(Intent i,int f,int id){
        unexpected++;event("unexpected_start");return START_NOT_STICKY;
    }
    @Override public void onDestroy(){
        if(!live||active!=serial)unexpected++;
        live=false;super.onDestroy();destroys++;lastDestroyed=serial;active=0;event("destroy_"+serial);
    }
}
