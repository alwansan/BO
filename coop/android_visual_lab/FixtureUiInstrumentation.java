// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package org.bocoop.black.fixture;

import android.app.Activity;
import android.app.Instrumentation;
import android.app.UiAutomation;
import android.accessibilityservice.AccessibilityServiceInfo;
import android.graphics.Rect;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.KeyCharacterMap;
import android.view.MotionEvent;
import android.view.accessibility.AccessibilityNodeInfo;
import java.util.List;

/** Standard test UI automation; never grants target storage privileges. */
public final class FixtureUiInstrumentation extends Instrumentation {
    private boolean chooser;
    @Override public void onCreate(Bundle arguments){
        super.onCreate(arguments);
        chooser=arguments!=null&&"chooser".equals(arguments.getString("bo_action"));
        start();
    }
    private static boolean chooseIso(AccessibilityNodeInfo root){
        String app="org.bocoop.black.roomnet";
        if(!app.contentEquals(String.valueOf(root.getPackageName())))return false;
        List<AccessibilityNodeInfo> buttons=root.findAccessibilityNodeInfosByViewId("android:id/button1");
        if(buttons.size()!=1)return false;
        AccessibilityNodeInfo node=buttons.get(0);
        return node.refresh()&&app.equals(String.valueOf(node.getPackageName()))&&
            "android:id/button1".equals(node.getViewIdResourceName())&&
            "Choose ISO".equals(String.valueOf(node.getText()))&&
            node.isVisibleToUser()&&node.isEnabled()&&node.isClickable()&&
            node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
    }
    private static boolean picker(AccessibilityNodeInfo node){
        String pkg=String.valueOf(node.getPackageName());
        return pkg.equals("com.android.documentsui")||pkg.equals("com.google.android.documentsui");
    }
    private static void tap(UiAutomation ui,float x,float y){
        long down=SystemClock.uptimeMillis();
        MotionEvent press=MotionEvent.obtain(down,down,MotionEvent.ACTION_DOWN,x,y,0);
        press.setSource(InputDevice.SOURCE_TOUCHSCREEN);
        boolean pressed=ui.injectInputEvent(press,true);press.recycle();
        SystemClock.sleep(20);
        MotionEvent release=MotionEvent.obtain(down,SystemClock.uptimeMillis(),MotionEvent.ACTION_UP,x,y,0);
        release.setSource(InputDevice.SOURCE_TOUCHSCREEN);
        boolean released=ui.injectInputEvent(release,true);release.recycle();
        if(!pressed||!released)throw new IllegalStateException("Input injection failed");
    }
    @Override public void onStart(){
        Bundle result=new Bundle();
        String stage="automation";
        try{
            UiAutomation ui=getUiAutomation();
            if(ui==null)throw new IllegalStateException("No UI automation");
            stage="service-info";
            AccessibilityServiceInfo info=ui.getServiceInfo();
            if(info==null)throw new IllegalStateException("No accessibility service info");
            info.flags|=AccessibilityServiceInfo.FLAG_REPORT_VIEW_IDS;
            ui.setServiceInfo(info);
            ui.waitForIdle(200,3000);
            stage="document-query";
            AccessibilityNodeInfo root=ui.getRootInActiveWindow();
            if(root==null)throw new IllegalStateException("No active window");
            if(chooser){
                stage="chooser";
                boolean clicked=chooseIso(root);
                result.putBoolean("BO_CHOOSER_CLICK",clicked);
                finish(clicked?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
                return;
            }
            List<AccessibilityNodeInfo> candidates=root.findAccessibilityNodeInfosByText("game.iso");
            AccessibilityNodeInfo document=null;
            for(AccessibilityNodeInfo candidate:candidates){
                if(candidate!=null&&picker(candidate)&&"game.iso".equals(String.valueOf(candidate.getText()))){
                    document=candidate;break;
                }
            }
            if(document==null)throw new IllegalStateException("No picker document");
            AccessibilityNodeInfo target=document;
            stage="document-bounds";
            for(AccessibilityNodeInfo parent=document.getParent();parent!=null;parent=parent.getParent()){
                if(!picker(parent))break;
                String id=parent.getViewIdResourceName();
                if(id!=null&&id.endsWith(":id/item_root")){target=parent;break;}
            }
            Rect bounds=new Rect();target.getBoundsInScreen(bounds);
            if(bounds.isEmpty())throw new IllegalStateException("Empty document bounds");
            stage="document-input";
            boolean clicked=target.performAction(AccessibilityNodeInfo.ACTION_CLICK);
            result.putBoolean("BO_DOCUMENT_ACCESSIBILITY_CLICK",clicked);
            result.putString("BO_DOCUMENT_TARGET_ID",target.getViewIdResourceName());
            boolean focused=false;
            if(!clicked){
                focused=target.performAction(AccessibilityNodeInfo.ACTION_FOCUS);
                target.refresh();
                focused=focused&&target.isFocused();
                result.putBoolean("BO_DOCUMENT_FOCUS_VERIFIED",focused);
                if(focused){
                    long now=SystemClock.uptimeMillis();
                    boolean down=ui.injectInputEvent(new KeyEvent(now,now,KeyEvent.ACTION_DOWN,
                        KeyEvent.KEYCODE_ENTER,0,0,KeyCharacterMap.VIRTUAL_KEYBOARD,0,
                        KeyEvent.FLAG_FROM_SYSTEM,InputDevice.SOURCE_KEYBOARD),true);
                    SystemClock.sleep(30);
                    boolean up=ui.injectInputEvent(new KeyEvent(now,SystemClock.uptimeMillis(),KeyEvent.ACTION_UP,
                        KeyEvent.KEYCODE_ENTER,0,0,KeyCharacterMap.VIRTUAL_KEYBOARD,0,
                        KeyEvent.FLAG_FROM_SYSTEM,InputDevice.SOURCE_KEYBOARD),true);
                    result.putBoolean("BO_DOCUMENT_KEY_DOWN",down);
                    result.putBoolean("BO_DOCUMENT_KEY_UP",up);
                    result.putBoolean("BO_DOCUMENT_KEY_INJECTED",down&&up);
                }else tap(ui,bounds.exactCenterX(),bounds.exactCenterY());
            }
            SystemClock.sleep(90);
            AccessibilityNodeInfo after=ui.getRootInActiveWindow();
            if(!clicked&&!focused&&after!=null&&picker(after)&&!after.findAccessibilityNodeInfosByText("game.iso").isEmpty())
                tap(ui,bounds.exactCenterX(),bounds.exactCenterY());
            result.putString("BO_DOCUMENT_INPUT","DOCUMENT_ACTIVATION_ATTEMPTED_NOT_IMPORT_PROOF");
            finish(Activity.RESULT_OK,result);
        }catch(Exception error){
            result.putString("BO_DOCUMENT_INPUT_ERROR",error.getClass().getSimpleName());
            result.putString("BO_DOCUMENT_INPUT_STAGE",stage);
            android.util.Log.e("BoFixture","Document UI fixture failed at "+stage,error);
            finish(Activity.RESULT_CANCELED,result);
        }
    }
}
