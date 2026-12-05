package org.blacklab.touchprobe;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.Bundle;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import java.util.ArrayList;
import org.json.JSONObject;

/** The only touch consumer. No direct dispatch, event replay from people, or game inputs. */
public final class TouchActivity extends Activity {
    static TouchActivity current;
    static int creations;
    boolean resumed,retired;
    TouchView view;

    // IDs deliberately differ from array indexes. Positions are percent of owned view.
    // Each step is an expected synthetic contract, not an observation.
    static final class Step {
        final int action,changedId,afterMask;
        final int[] ids,x,y;
        Step(int a,int changed,int after,int[] ids,int[] x,int[] y) {
            action=a;changedId=changed;afterMask=after;this.ids=ids;this.x=x;this.y=y;
        }
    }
    static final Step[] PLAN={
        new Step(0,3,1,new int[]{3},new int[]{25},new int[]{30}),
        new Step(5,9,3,new int[]{3,9},new int[]{25,75},new int[]{30,60}),
        new Step(2,-1,3,new int[]{3,9},new int[]{35,65},new int[]{40,70}),
        new Step(6,3,2,new int[]{3,9},new int[]{35,65},new int[]{40,70}),
        new Step(2,-1,2,new int[]{9},new int[]{60},new int[]{55}),
        new Step(1,9,0,new int[]{9},new int[]{60},new int[]{55}),
        new Step(0,9,2,new int[]{9},new int[]{30},new int[]{35}),
        new Step(5,3,3,new int[]{9,3},new int[]{30,70},new int[]{35,65}),
        new Step(2,-1,3,new int[]{9,3},new int[]{40,60},new int[]{45,75}),
        new Step(3,-1,0,new int[]{9,3},new int[]{40,60},new int[]{45,75}),
        new Step(0,3,1,new int[]{3},new int[]{50},new int[]{40}),
        new Step(1,3,0,new int[]{3},new int[]{50},new int[]{40})
    };
    static int bit(int id) { return id==3?1:id==9?2:0; }
    static int[] palette(int step,int mask) {
        // Top quadrants encode active identities; bottom quadrants encode accepted step.
        return new int[]{(mask&1)!=0?0xffed2020:0xff204080,
            (mask&2)!=0?0xff20d020:0xff602080,
            Color.rgb(32+step*14,220-step*12,96),Color.rgb(220-step*12,96,32+step*14)};
    }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        creations++;current=this;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setTurnScreenOn(true);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        view=new TouchView(this);
        int margin=Math.round(32*getResources().getDisplayMetrics().density);
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(-1,-1);
        lp.setMargins(margin,margin,margin,margin);
        root.addView(view,lp);setContentView(root);view.requestFocus();
    }
    @Override protected void onResume() { super.onResume();resumed=true; }
    @Override protected void onPause() { resumed=false;retired=true;super.onPause(); }
    @Override protected void onDestroy() {
        retired=true;
        if(current==this) current=null;
        super.onDestroy();
    }

    static final class EventEvidence {
        final int step,action,changed,index3,index9,before,eventMask,after;
        final boolean localCoordinatesMatched;
        EventEvidence(int step,int action,int changed,int i3,int i9,int before,int em,int after,
                      boolean localCoordinatesMatched) {
            this.step=step;this.action=action;this.changed=changed;index3=i3;index9=i9;
            this.before=before;eventMask=em;this.after=after;
            this.localCoordinatesMatched=localCoordinatesMatched;
        }
        JSONObject json() throws Exception {
            JSONObject r=new JSONObject();
            r.put("step",step);r.put("action",action);r.put("changedId",changed);
            r.put("indexOf3",index3);r.put("indexOf9",index9);
            r.put("beforeMask",before);r.put("eventMask",eventMask);r.put("afterMask",after);
            r.put("coordinatePolicy",action==MotionEvent.ACTION_CANCEL?"cancel_nonpositional":"local_required");
            r.put("coordinatesFinite",true);
            r.put("coordinatesVerified",localCoordinatesMatched);
            r.put("sourceVerified",true);r.put("streamTimeVerified",true);
            return r;
        }
    }
    static final class TouchView extends View {
        final ArrayList<EventEvidence> events=new ArrayList<>();
        final Paint paint=new Paint();
        int mask,rejected;
        String firstReject="none";
        long downTime=-1,lastTime=-1;
        TouchView(Context c) {
            super(c);setFocusable(true);setFocusableInTouchMode(true);
            paint.setAntiAlias(false);
        }
        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            int[] colors=palette(events.size(),mask);
            int w=getWidth(),h=getHeight();
            for(int q=0;q<4;q++){
                paint.setColor(colors[q]);
                int x=q%2,y=q/2;
                canvas.drawRect(x*w/2,y*h/2,(x+1)*w/2,(y+1)*h/2,paint);
            }
        }
        private boolean reject(String why) {
            if(rejected==0) firstReject=why;
            rejected=Math.min(32,rejected+1);
            return true;
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if(rejected!=0||events.size()>=PLAN.length) return reject("unexpected_event");
            Step plan=PLAN[events.size()];
            int action=e.getActionMasked(),count=e.getPointerCount(),changed=-1,em=0;
            if(action!=plan.action||count!=plan.ids.length) return reject("action_or_count");
            if(!e.isFromSource(InputDevice.SOURCE_TOUCHSCREEN)) return reject("source");
            boolean localCoordinatesMatched=true;
            for(int i=0;i<count;i++){
                int id=e.getPointerId(i),b=bit(id);
                if(b==0||(em&b)!=0||id!=plan.ids[i]) return reject("pointer_identity");
                em|=b;
                if(e.getToolType(i)!=MotionEvent.TOOL_TYPE_FINGER) return reject("tool_type");
                float x=e.getX(i),y=e.getY(i);
                if(!Float.isFinite(x)||!Float.isFinite(y)) return reject("coordinates");
                boolean localMatch=Math.abs(x-getWidth()*plan.x[i]/100f)<=4
                    &&Math.abs(y-getHeight()*plan.y[i]/100f)<=4;
                localCoordinatesMatched &= localMatch;
                // AOSP ViewGroup.dispatchTransformedTouchEvent dispatches CANCEL
                // without the ordinary child-coordinate transform. CANCEL ends
                // the stream; it must not commit a position-based action.
                // Keep the measured match/mismatch, and require exact coordinates
                // for every positional event. This is still the same owned stream.
                if(action!=MotionEvent.ACTION_CANCEL&&!localMatch) return reject("coordinates");
            }
            if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_UP
                ||action==MotionEvent.ACTION_POINTER_DOWN||action==MotionEvent.ACTION_POINTER_UP) {
                int index=e.getActionIndex();
                if(index<0||index>=count) return reject("action_index");
                changed=e.getPointerId(index);
            }
            if(changed!=plan.changedId) return reject("changed_pointer");
            long dt=e.getDownTime(),et=e.getEventTime();
            if(dt<=0||et<dt||et<lastTime) return reject("event_time");
            if(action==MotionEvent.ACTION_DOWN) {
                if(mask!=0||dt<=lastTime) return reject("fresh_down_time");
            } else if(downTime<0||dt!=downTime) return reject("stream_down_time");
            int before=mask,b=bit(changed),next=-1;
            switch(action){
                case MotionEvent.ACTION_DOWN:
                    if(before==0&&count==1&&em==b) next=b;
                    break;
                case MotionEvent.ACTION_POINTER_DOWN:
                    if(before!=0&&(before&b)==0&&em==(before|b)) next=em;
                    break;
                case MotionEvent.ACTION_MOVE:
                    if(before!=0&&em==before) next=before;
                    break;
                case MotionEvent.ACTION_POINTER_UP:
                    if(count==2&&em==before&&(before&b)!=0) next=before&~b;
                    break;
                case MotionEvent.ACTION_UP:
                    if(count==1&&em==before&&before==b) next=0;
                    break;
                case MotionEvent.ACTION_CANCEL:
                    if(before!=0&&em==before) next=0;
                    break;
                default: break;
            }
            if(next<0||next!=plan.afterMask) return reject("active_pointer_state");
            if(action==MotionEvent.ACTION_DOWN) downTime=dt;
            if(next==0) downTime=-1;
            lastTime=et;mask=next;
            events.add(new EventEvidence(events.size()+1,action,changed,
                       e.findPointerIndex(3),e.findPointerIndex(9),before,em,next,localCoordinatesMatched));
            invalidate();
            return true;
        }
    }
}
