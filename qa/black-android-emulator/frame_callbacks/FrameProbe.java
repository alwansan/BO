package org.blacklab.frameprobe;

import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import android.view.Choreographer;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONObject;

/** Real main-Looper callbacks; no View, rendering or artificial doFrame calls. */
public final class FrameProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.frameprobe";
    static final long DELAY=500, QUIET=300;
    final CountDownLatch done=new CountDownLatch(1);
    final JSONArray events=new JSONArray();
    Choreographer choreographer;
    boolean identity, mainOnly=true, sameInstance=true, error, postedA, postedOld,
        postedControl, removedOld, postedB, postedFinal, cleanup, reachedFinal;
    int aCount, bCount, controlCount, finalCount, oldCount, unexpected;
    long origin=-1, firstFrame=-1, delayedPost=-1, removed=-1, finalPost=-1, finalArrival=-1, quiet=-1;
    @Override public void onCreate(Bundle b){super.onCreate(b);start();}
    long elapsed(){return origin<0?-1:SystemClock.uptimeMillis()-origin;}
    void record(String label,long frame)throws Exception{
        mainOnly &= Looper.myLooper()==Looper.getMainLooper();
        sameInstance &= choreographer==Choreographer.getInstance();
        if(events.length()>=16){unexpected++;throw new IllegalStateException();}
        JSONObject e=new JSONObject();
        e.put("label",label);e.put("frameDeltaNs",frame-firstFrame);e.put("uptimeDeltaMs",elapsed());
        events.put(e);
    }
    void fail(){error=true;done.countDown();}
    final Choreographer.FrameCallback old=frame->{
        try{oldCount++;record("old",frame);unexpected++;}catch(Exception e){fail();}
    };
    final Choreographer.FrameCallback control=frame->{
        try{controlCount++;record("control",frame);if(controlCount!=1)unexpected++;maybeFinal();}
        catch(Exception e){fail();}
    };
    final Choreographer.FrameCallback b=frame->{
        try{bCount++;record("B1",frame);if(bCount!=1)unexpected++;maybeFinal();}
        catch(Exception e){fail();}
    };
    final Choreographer.FrameCallback last=frame->{
        try{finalCount++;record("B2",frame);if(finalCount!=1)unexpected++;
            finalArrival=elapsed();reachedFinal=true;done.countDown();}
        catch(Exception e){fail();}
    };
    final Choreographer.FrameCallback a=frame->{
        try{
            aCount++;if(aCount!=1){unexpected++;return;}
            origin=SystemClock.uptimeMillis();firstFrame=frame;record("A",frame);
            delayedPost=elapsed();
            choreographer.postFrameCallbackDelayed(old,DELAY);postedOld=true;
            choreographer.postFrameCallbackDelayed(control,DELAY);postedControl=true;
            choreographer.removeFrameCallback(old);removedOld=true;removed=elapsed();
            choreographer.postFrameCallback(b);postedB=true;
        }catch(Exception e){fail();}
    };
    void maybeFinal(){
        if(bCount==1&&controlCount==1&&!postedFinal){
            finalPost=elapsed();choreographer.postFrameCallbackDelayed(last,DELAY);postedFinal=true;
        }
    }
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    boolean valid()throws Exception{
        if(!(identity&&mainOnly&&sameInstance&&!error&&postedA&&postedOld&&postedControl&&removedOld
            &&postedB&&postedFinal&&cleanup&&reachedFinal&&aCount==1&&bCount==1&&controlCount==1
            &&finalCount==1&&oldCount==0&&unexpected==0&&events.length()==4&&delayedPost>=0
            &&removed>=delayedPost&&removed-delayedPost<DELAY&&quiet>=QUIET))return false;
        JSONObject aa=events.getJSONObject(0), one=events.getJSONObject(1), two=events.getJSONObject(2), end=events.getJSONObject(3);
        JSONObject bb="B1".equals(one.getString("label"))?one:two;
        JSONObject cc="control".equals(one.getString("label"))?one:two;
        return "A".equals(aa.getString("label"))&&"B1".equals(bb.getString("label"))
            &&"control".equals(cc.getString("label"))&&bb!=cc&&"B2".equals(end.getString("label"))
            &&aa.getLong("frameDeltaNs")==0&&bb.getLong("frameDeltaNs")>0&&cc.getLong("frameDeltaNs")>0
            &&two.getLong("frameDeltaNs")>=one.getLong("frameDeltaNs")
            &&end.getLong("frameDeltaNs")>Math.max(bb.getLong("frameDeltaNs"),cc.getLong("frameDeltaNs"))
            &&cc.getLong("uptimeDeltaMs")>=delayedPost+DELAY
            &&finalPost>=Math.max(bb.getLong("uptimeDeltaMs"),cc.getLong("uptimeDeltaMs"))
            &&end.getLong("uptimeDeltaMs")>=finalPost+DELAY
            &&finalArrival>=end.getLong("uptimeDeltaMs");
    }
    @Override public void onStart(){
        boolean ok=false;JSONObject r=new JSONObject();
        try{
            identity=owned();
            if(identity){
                runOnMainSync(()->{
                    try{mainOnly=Looper.myLooper()==Looper.getMainLooper();choreographer=Choreographer.getInstance();
                        choreographer.postFrameCallback(a);postedA=true;}
                    catch(Exception e){fail();}
                });
                if(done.await(12,TimeUnit.SECONDS))SystemClock.sleep(QUIET);
                runOnMainSync(()->{
                    try{
                        if(reachedFinal)quiet=elapsed()-finalArrival;
                        if(choreographer!=null){
                            // Observe counts before cleanup; removals cannot manufacture a pass.
                            choreographer.removeFrameCallback(a);choreographer.removeFrameCallback(old);
                            choreographer.removeFrameCallback(control);choreographer.removeFrameCallback(b);
                            choreographer.removeFrameCallback(last);cleanup=true;
                        }
                    }catch(Exception e){fail();}
                });
            }
            ok=valid();
        }catch(Exception e){error=true;}
        try{
            r.put("outcome",ok?"pass":"incomplete");
            r.put("identityVerified",identity);r.put("mainThreadOnly",mainOnly);r.put("sameChoreographer",sameInstance);
            r.put("callbackError",error);r.put("postedA",postedA);r.put("postedOld",postedOld);
            r.put("postedControl",postedControl);r.put("removedOld",removedOld);r.put("postedB",postedB);
            r.put("postedFinal",postedFinal);r.put("cleanupReturned",cleanup);r.put("reachedFinal",reachedFinal);
            r.put("aCount",aCount);r.put("bCount",bCount);r.put("controlCount",controlCount);
            r.put("finalCount",finalCount);r.put("oldCount",oldCount);r.put("unexpected",unexpected);
            r.put("delayMs",DELAY);r.put("quietTargetMs",QUIET);r.put("delayedPostMs",delayedPost);
            r.put("removedMs",removed);r.put("finalPostMs",finalPost);r.put("finalArrivalMs",finalArrival);
            r.put("quietMs",quiet);r.put("events",events);
        }catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
