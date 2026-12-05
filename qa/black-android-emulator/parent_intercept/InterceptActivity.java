package org.blacklab.interceptprobe;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.os.Bundle;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import java.util.ArrayList;
import org.json.JSONArray;
import org.json.JSONObject;

/** Actual framework dispatch; audit observes super.dispatchTouchEvent, never calls receivers. */
public final class InterceptActivity extends Activity {
    static InterceptActivity current;
    static int creations;
    boolean resumed,retired;
    Parent parent;
    Child child;
    int rejected,cancels,childUps,parentUps,parentMoves,intercepts;
    String firstReject="none";
    boolean childActive,parentActive;
    int childId=-1,parentId=-1;
    final ArrayList<JSONObject> accepted=new ArrayList<>();
    static final int[] ACTION={0,2,2,2,1,0,1};
    static final int[] ID={3,3,3,3,3,9,9};
    static final int[] X={25,40,80,70,65,35,35};
    static final int[] Y={40,45,45,55,55,40,40};
    // Expected ordered callback trace, not the mechanism that chooses interception.
    static final String[][] ROLES={{"inspect","child"},{"inspect","child"},{"inspect","child"},
        {"parent"},{"parent"},{"inspect","child"},{"inspect","child"}};
    static final int[][] RECEIVED={{0,0},{2,2},{2,3},{2},{1},{0,0},{1,1}};
    static final int[] BEFORE={0,1,1,2,2,0,1},AFTER={1,1,2,2,0,1,0};
    int armed=-1;
    long expectedDown,expectedTime,previousTime,firstDown;
    Rect expectedChild;
    JSONObject activeRecord;
    JSONArray callbacks;
    int activeStep=-1;
    boolean bad;

    static Rect rect(View v){
        int[] p=new int[2];v.getLocationOnScreen(p);
        return new Rect(p[0],p[1],p[0]+v.getWidth(),p[1]+v.getHeight());
    }
    static int[] palette(int step,int mask){
        return new int[]{(mask&1)!=0?0xffed2020:0xff204080,(mask&2)!=0?0xff20d020:0xff602080,
            Color.rgb(28+step*24,220-step*20,96),Color.rgb(220-step*20,96,28+step*24)};
    }
    int mask(){return (childActive?1:0)|(parentActive?2:0);}
    boolean reject(String reason){
        if(rejected==0)firstReject=reason;
        rejected=Math.min(32,rejected+1);bad=true;return false;
    }
    boolean ready(){
        return current==this&&creations==1&&resumed&&!retired&&hasWindowFocus()
            &&parent!=null&&child!=null&&child.getParent()==parent
            &&child.isAttachedToWindow()&&child.isShown()&&child.hasFocus()
            &&child.getWidth()>=96&&child.getHeight()>=96&&child.getWidth()<=4096&&child.getHeight()<=4096
            &&child.getLeft()>0&&child.getTop()>0;
    }
    @Override protected void onCreate(Bundle state){
        super.onCreate(state);current=this;creations++;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);setTurnScreenOn(true);
        FrameLayout root=new FrameLayout(this);root.setBackgroundColor(Color.BLACK);
        parent=new Parent(this);child=new Child(this);
        int m=Math.round(24*getResources().getDisplayMetrics().density);
        FrameLayout.LayoutParams outer=new FrameLayout.LayoutParams(-1,-1);outer.setMargins(m,m,m,m);
        FrameLayout.LayoutParams inner=new FrameLayout.LayoutParams(-1,-1);inner.setMargins(m,m,m,m);
        parent.addView(child,inner);root.addView(parent,outer);setContentView(root);child.requestFocus();
    }
    @Override protected void onResume(){super.onResume();resumed=true;}
    @Override protected void onPause(){resumed=false;retired=true;super.onPause();}
    @Override protected void onDestroy(){retired=true;if(current==this)current=null;super.onDestroy();}

    boolean arm(int i,long dt,long et,Rect geometry){
        if(!ready()||rejected!=0||armed!=-1||activeRecord!=null||accepted.size()!=i||i<0||i>=ACTION.length
            ||!rect(child).equals(geometry)||et<=previousTime||dt<=0||et<dt
            ||(ACTION[i]==0?dt!=et:dt!=firstDown))return reject("arm");
        armed=i;expectedDown=dt;expectedTime=et;expectedChild=new Rect(geometry);return true;
    }
    boolean identity(MotionEvent e,int action){
        return e.getActionMasked()==action&&e.getPointerCount()==1&&e.getPointerId(0)==ID[activeStep]
            &&e.getToolType(0)==MotionEvent.TOOL_TYPE_FINGER&&e.isFromSource(InputDevice.SOURCE_TOUCHSCREEN)
            &&e.getDownTime()==expectedDown&&e.getEventTime()==expectedTime&&e.getActionIndex()==0
            &&Float.isFinite(e.getX())&&Float.isFinite(e.getY());
    }
    boolean match(float x,float y,Rect receiver){
        return Math.abs(x-(expectedChild.left-receiver.left+expectedChild.width()*X[activeStep]/100f))<=4
            &&Math.abs(y-(expectedChild.top-receiver.top+expectedChild.height()*Y[activeStep]/100f))<=4;
    }
    boolean callback(String role,MotionEvent e,View receiver,boolean decision){
        if(activeRecord==null||bad||activeStep<0)return reject("unexpected_callback");
        int i=callbacks.length(),action=e.getActionMasked();
        if(i>=ROLES[activeStep].length||!ROLES[activeStep][i].equals(role)
            ||!identity(e,RECEIVED[activeStep][i]))return reject("callback_order_or_identity");
        boolean local=match(e.getX(),e.getY(),rect(receiver));
        if(action!=MotionEvent.ACTION_CANCEL&&!local)return reject("local_coordinates");
        if("inspect".equals(role)&&decision!=(activeStep==2))return reject("intercept_decision");
        try{
            JSONObject q=new JSONObject();
            q.put("role",role);q.put("action",action);q.put("id",e.getPointerId(0));
            q.put("intercepted",decision);q.put("sourceVerified",true);q.put("streamTimeVerified",true);
            q.put("coordinatesFinite",true);q.put("localCoordinatesMatched",local);
            callbacks.put(q);return true;
        }catch(Exception ex){return reject("record_error");}
    }
    @Override public boolean dispatchTouchEvent(MotionEvent e){
        if(armed<0||activeRecord!=null||!ready()||rejected!=0){reject("unexpected_ingress");return true;}
        activeStep=armed;armed=-1;bad=false;
        int step=activeStep;
        if(!identity(e,ACTION[step])||!Float.isFinite(e.getRawX())||!Float.isFinite(e.getRawY())
            ||!match(e.getRawX(),e.getRawY(),new Rect())||mask()!=BEFORE[step]){
            reject("ingress");activeStep=-1;return true;
        }
        try{
            activeRecord=new JSONObject();callbacks=new JSONArray();
            activeRecord.put("step",step+1);activeRecord.put("injectedAction",e.getActionMasked());
            activeRecord.put("id",e.getPointerId(0));activeRecord.put("ingressVerified",true);
            activeRecord.put("beforeMask",mask());activeRecord.put("callbacks",callbacks);
            boolean handled=super.dispatchTouchEvent(e);
            if(bad||!handled||callbacks.length()!=ROLES[step].length||mask()!=AFTER[step]){
                reject("dispatch_result");return true;
            }
            activeRecord.put("handled",handled);activeRecord.put("afterMask",mask());
            activeRecord.put("childCancels",cancels);activeRecord.put("childUps",childUps);
            activeRecord.put("parentMoves",parentMoves);activeRecord.put("parentUps",parentUps);
            activeRecord.put("intercepts",intercepts);
            accepted.add(activeRecord);previousTime=expectedTime;
            if(ACTION[step]==MotionEvent.ACTION_DOWN)firstDown=expectedDown;
            child.invalidate();return true;
        }catch(Exception ex){reject("record_error");return true;}
        finally{activeRecord=null;callbacks=null;activeStep=-1;}
    }
    final class Parent extends FrameLayout{
        Parent(Context c){super(c);setBackgroundColor(Color.BLACK);}
        @Override public boolean onInterceptTouchEvent(MotionEvent e){
            // Real policy is geometric and ownership-based, not an injected CANCEL.
            boolean take=e.getActionMasked()==MotionEvent.ACTION_MOVE&&childActive&&!parentActive
                &&e.getX()>=child.getLeft()+child.getWidth()*.65f;
            if(!callback("inspect",e,this,take))return false;
            if(take){
                parentActive=true;parentId=e.getPointerId(0);intercepts++;
            }
            return take;
        }
        @Override public boolean onTouchEvent(MotionEvent e){
            if(!callback("parent",e,this,false))return true;
            if(!parentActive||childActive||parentId!=e.getPointerId(0)){reject("parent_owner");return true;}
            if(e.getActionMasked()==MotionEvent.ACTION_MOVE)parentMoves++;
            else if(e.getActionMasked()==MotionEvent.ACTION_UP){parentUps++;parentActive=false;parentId=-1;}
            else reject("parent_action");
            return true;
        }
    }
    final class Child extends View{
        final Paint paint=new Paint();
        Child(Context c){super(c);setFocusable(true);setFocusableInTouchMode(true);paint.setAntiAlias(false);}
        @Override public boolean onTouchEvent(MotionEvent e){
            if(!callback("child",e,this,false))return true;
            int action=e.getActionMasked(),id=e.getPointerId(0);
            if(action==MotionEvent.ACTION_DOWN){
                if(childActive||parentActive){reject("child_owner");return true;}
                childActive=true;childId=id;
            }else if(!childActive||childId!=id){reject("child_owner");return true;}
            else if(action==MotionEvent.ACTION_CANCEL){
                if(!parentActive||parentId!=id){reject("cancel_without_intercept");return true;}
                cancels++;childActive=false;childId=-1;
            }else if(action==MotionEvent.ACTION_UP){
                if(parentActive){reject("child_up_after_intercept");return true;}
                childUps++;childActive=false;childId=-1;
            }else if(action!=MotionEvent.ACTION_MOVE||parentActive)reject("child_action");
            return true;
        }
        @Override protected void onDraw(Canvas canvas){
            super.onDraw(canvas);
            int[] colors=palette(accepted.size(),mask());int w=getWidth(),h=getHeight();
            for(int q=0;q<4;q++){
                paint.setColor(colors[q]);int x=q%2,y=q/2;
                canvas.drawRect(x*w/2,y*h/2,(x+1)*w/2,(y+1)*h/2,paint);
            }
        }
    }
}
