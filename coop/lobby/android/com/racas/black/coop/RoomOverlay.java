// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import android.app.Activity;
import android.app.Dialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.os.Handler;
import android.os.Looper;
import android.text.InputFilter;
import android.text.InputType;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.net.InetAddress;
import java.net.Inet4Address;
import java.net.NetworkInterface;
import java.util.Enumeration;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/** In-process, game-styled lobby. Android Back dismisses this Dialog, never the game. */
public final class RoomOverlay {
    private static RoomOverlay active;
    private static final int FG=Color.rgb(226,223,213), MUTED=Color.rgb(170,167,162);
    private final Activity activity;
    private final RoomSession session;
    private final RoomStoryWire.Ticket storyAtOpen;
    private final Dialog dialog;
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newSingleThreadExecutor(r->{
        Thread t=new Thread(r,"black-room-discovery");t.setDaemon(true);return t;
    });
    private final AtomicBoolean scanning=new AtomicBoolean();
    private AtomicBoolean cancelScan=new AtomicBoolean();
    private LinearLayout hostPanel,joinPanel,results,manualPanel;
    private EditText hostName,roomName,guestName,ip;
    private TextView status,scanStatus,notice;
    private Button twoPhoneStart,continueMission,cancelPendingStage,retryObservedStage;
    private RoomStoryWire.Ticket displayedObservedStageRetry;
    private TextView missionTarget;
    private RoomStoryWire.Ticket displayedLaterMission,displayedPendingCancellation;
    private boolean closed;
    private int tab;
    private String lastPhase="";
    private long nextScan;
    private final Runnable poll=new Runnable(){
        public void run(){
            if(closed)return;
            RoomSession.Status state=session.snapshot();
            RoomSession.StoryStatus story=session.storyStatus();
            RoomSession.FirstStageStartStatus startStatus=session.firstStageStartStatusFromLobby();
            String text=describe(state,story,startStatus);
            if(!text.equals(status.getText().toString()))status.setText(text);
            String phase=state.phase.name();
            if(!phase.equals(lastPhase)){lastPhase=phase;RoomDiagnostics.event("ROOM_"+phase);}
            updateLaterMission(state,story);
            updatePendingCancellation(state,story);
            updateObservedStageRetry();
            // A signed HOST first-stage PREPARE already reached this guest.
            // Dismiss only the overlay, NEVER stop the shared TLS room.
            // The ORIGINAL BLACK frontend remains responsible for stage load.
            if(shouldDismissGuestOnNewFirstStage(state.phase,story,state.roster,storyAtOpen)){
                RoomDiagnostics.event("MENU_GUEST_FIRST_STAGE_AUTO_DISMISSED");
                dialog.dismiss();
                return;
            }
            boolean startPossible=state.phase==RoomSession.Phase.HOSTING&&
                story.ticket==null&&startStatus==RoomSession.FirstStageStartStatus.AVAILABLE;
            if(twoPhoneStart!=null&&twoPhoneStart.isEnabled()!=startPossible)
                twoPhoneStart.setEnabled(startPossible);
            if(!RoomScanGate.canSearch(state.phase) && !cancelScan.get()){
                // Stop the previous untrusted discovery task after TLS connects.
                cancelScan.set(true);
                if(tab==-103)scanStatus.setText("تم الاتصال؛ لا حاجة للبحث عن غرف أخرى.");
                RoomDiagnostics.event("SCAN_PAUSED_ACTIVE_ROOM");
            }
            if(RoomScanGate.shouldAutoScan(tab,state.phase,scanning.get(),
                    android.os.SystemClock.elapsedRealtime(),nextScan))scan();
            handler.postDelayed(this,400);
        }
    };
    // Pure, fail-closed first-stage guest UI gate; exercised on Android29.
    // JOINED alone must NOT close the lobby while the guest is waiting.
    static boolean shouldDismissGuestOnAuthenticatedFirstStage(
            RoomSession.Phase phase,RoomStoryWire.Ticket ticket,
            RoomWire.State roster){
        if(phase!=RoomSession.Phase.JOINED||ticket==null||roster==null||
           ticket.mission!=0||ticket.stage!=1||ticket.sceneEpoch<=0||
           (ticket.participants!=3&&ticket.participants!=7&&ticket.participants!=15)||
           roster.players==null||roster.players.size()<2||roster.players.size()>4||
           roster.players.size()!=Integer.bitCount(ticket.participants)||
           roster.revision!=ticket.rosterRevision||
           !java.security.MessageDigest.isEqual(roster.session,ticket.session()))
            return false;
        int slot=RoomWire.storySlot(roster,roster.self);
        return slot>=2&&slot<=4&&ticket.includes(slot);
    }
    static boolean shouldDismissGuestOnNewFirstStage(RoomSession.Phase phase,
            RoomSession.StoryStatus story,RoomWire.State roster,RoomStoryWire.Ticket atOpen){
        return !story.committed&&story.ticket!=null&&
            !story.guestReadyQueued&&!story.guestReadyRetired&&
            (atOpen==null||!story.ticket.same(atOpen))&&
            shouldDismissGuestOnAuthenticatedFirstStage(phase,story.ticket,roster);
    }
    // Only the authenticated current guest roster may expose an explicit
    // manual continuation target. This is presentation, not local admission.
    static RoomStoryWire.Ticket laterMissionTarget(RoomSession.Phase phase,
             RoomSession.StoryStatus story,RoomWire.State roster){
        if(phase!=RoomSession.Phase.JOINED||story.committed||story.ticket==null||
           roster==null)return null;
        RoomStoryWire.Ticket t=story.ticket;
        // Only the exact initial 0/1 ticket uses the first-stage auto
        // path. Another stage in level zero is an explicit return target,
        // not a claim that the original frontend can select/load it.
        if(t.mission<0||t.mission>7||(t.mission==0&&t.stage==1)||
           t.stage<0||t.stage>15||t.sceneEpoch<=0||
           (t.participants!=3&&t.participants!=7&&t.participants!=15)||
           roster.players==null||roster.players.size()!=Integer.bitCount(t.participants)||
           roster.revision!=t.rosterRevision||
           !java.security.MessageDigest.isEqual(roster.session,t.session()))return null;
        int slot=RoomWire.storySlot(roster,roster.self);
        return slot>=2&&slot<=4&&t.includes(slot)?t:null;
    }
    private static String laterMissionHint(RoomStoryWire.Ticket t,RoomSession.StoryStatus story){
        String target="المهمة المطلوبة من المضيف — رقم المستوى في اللعبة: "+t.mission+
            " / المرحلة: "+t.stage;
        if(story.guestReadyRetired)
            return target+"\nتقاعد المصدر المحلي لهذه التذكرة. يلزم طلب مرحلة جديد من المضيف؛ إعادة التحميل وحدها لا تعيد READY. الاتصال بالغرفة مستقل.";
        if(story.guestReadyQueued)
            return target+"\nأُدرج READY المحلي لهذه التذكرة؛ انتظر تأكيد الغرفة دون إعادة اختيار المهمة. الإدراج لا يثبت وصوله أو استمرار المشهد.";
        if(t.mission==0)
            return target+"\nارجع إلى اللعبة لمتابعة المرحلة عبر المسار الأصلي. هذا الزر لا يحدد المرحلة أو يحمّلها؛ الاتصال يبقى قائمًا.";
        return target+"\nارجع إلى اللعبة واختر المهمة المفتوحة من القائمة الأصلية. الاتصال يبقى قائمًا؛ التحميل والجاهزية لم يتأكدا بعد.";
    }
    private void updateLaterMission(RoomSession.Status state,RoomSession.StoryStatus story){
        displayedLaterMission=laterMissionTarget(state.phase,story,state.roster);
        boolean visible=displayedLaterMission!=null;
        missionTarget.setVisibility(visible?View.VISIBLE:View.GONE);
        boolean mayContinue=visible&&!story.guestReadyQueued&&!story.guestReadyRetired;
        continueMission.setVisibility(mayContinue?View.VISIBLE:View.GONE);
        continueMission.setEnabled(mayContinue);
        if(visible){
            String hint=laterMissionHint(displayedLaterMission,story);
            if(!hint.equals(missionTarget.getText().toString()))missionTarget.setText(hint);
        }else missionTarget.setText("");
    }
    private void continueLaterMission(){
        RoomStoryWire.Ticket expected=displayedLaterMission;
        RoomSession.Status state=session.snapshot();
        RoomSession.StoryStatus story=session.storyStatus();
        RoomStoryWire.Ticket current=laterMissionTarget(state.phase,story,state.roster);
        if(expected==null||current==null||!current.same(expected)||
           story.guestReadyQueued||story.guestReadyRetired){
            updateLaterMission(state,story);
            notice.setText("تغيّر طلب المرحلة. راجع المهمة المطلوبة حاليًا.");
            return;
        }
        // Explicit user action. Dismiss only the room overlay, never stop the
        // TLS session, select a locked mission, call a loader or send READY.
        dialog.dismiss();
    }
    // Display eligibility only. The session/TLS owner decides the action.
    static RoomStoryWire.Ticket pendingCancellationTarget(RoomSession.Status state,
            RoomSession.StoryStatus story){
        return !story.committed&&hostReadyMask(state,story)>=0?story.ticket:null;
    }
    private void updatePendingCancellation(RoomSession.Status state,RoomSession.StoryStatus story){
        displayedPendingCancellation=pendingCancellationTarget(state,story);
        boolean visible=displayedPendingCancellation!=null;
        cancelPendingStage.setVisibility(visible?View.VISIBLE:View.GONE);
        cancelPendingStage.setEnabled(visible);
        if(visible)cancelPendingStage.setText("إلغاء طلب المرحلة المعلّق — "+
            displayedPendingCancellation.mission+" / "+displayedPendingCancellation.stage);
    }
    private void cancelDisplayedPendingStage(){
        RoomStoryWire.Ticket expected=displayedPendingCancellation;
        if(expected==null||!session.cancelPendingStoryFromLobby(expected)){
            updatePendingCancellation(session.snapshot(),session.storyStatus());
            notice.setText("تغيّر طلب المرحلة أو اكتمل تأكيده؛ لم يُلغَ.");
            return;
        }
        updatePendingCancellation(session.snapshot(),session.storyStatus());
        updateObservedStageRetry();
        RoomDiagnostics.event("ROOM_PENDING_STORY_CANCELLED_FROM_LOBBY");
        notice.setText("أُلغي طلب المرحلة فقط. الغرفة باقية؛ لا يوقف هذا التحميل المحلي أو يعيد تشغيل المهمة. تابع عبر اللعبة الأصلية.");
    }
    private void updateObservedStageRetry(){
        displayedObservedStageRetry=session.observedStageRetryTargetFromLobby();
        boolean visible=displayedObservedStageRetry!=null;
        retryObservedStage.setVisibility(visible?View.VISIBLE:View.GONE);
        retryObservedStage.setEnabled(visible);
        if(visible)retryObservedStage.setText("إعادة طلب المرحلة المرصودة — "+
            displayedObservedStageRetry.mission+" / "+displayedObservedStageRetry.stage);
    }
    private void requestObservedStageRetry(){
        RoomStoryWire.Ticket expected=displayedObservedStageRetry;
        if(expected==null||!session.requestObservedStageRetryFromLobby(expected)){
            updateObservedStageRetry();
            notice.setText("لم يعد طلب المرحلة الملغى مؤهلاً لإعادة الطلب.");
            return;
        }
        // Let the original source callback consume the intent after return.
        // This is not proof of a sent PREPARE or a loaded stage.
        android.widget.Toast.makeText(activity,
            "سُجل طلب المتابعة؛ عُد للعبة ليتحقق المصدر مجدداً.",android.widget.Toast.LENGTH_LONG).show();
        dialog.dismiss();
    }
    public static void show(Activity activity,int action){
        if(action!=-102&&action!=-103)return;
        if(active!=null&&!active.closed&&active.activity==activity){
            active.select(action);return;
        }
        if(active!=null)active.dialog.dismiss();
        RoomDiagnostics.init(activity.getApplicationContext());
        RoomOverlay overlay=new RoomOverlay(activity);
        active=overlay;
        overlay.select(action);
        overlay.dialog.show();
        Window w=overlay.dialog.getWindow();
        if(w!=null){
            w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            w.setLayout(-1,-1);
            w.addFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
            WindowManager.LayoutParams attrs=w.getAttributes();
            attrs.dimAmount=0.68f;w.setAttributes(attrs);
        }
        overlay.handler.post(overlay.poll);
        RoomDiagnostics.event("MENU_OPEN");
    }
    static void startHostForTest(){
        if(active==null)throw new IllegalStateException("Room dialog closed");
        View button=active.dialog.getWindow().getDecorView().findViewWithTag("room_host_start");
        if(button==null||!button.performClick())throw new IllegalStateException("Host button missing");
    }
    static boolean isShowingForTest(){
        return active!=null&&!active.closed&&active.dialog.isShowing();
    }
    static String statusTextForTest(){
        return active==null?"":active.status.getText().toString();
    }
    static boolean firstStageStartEnabledForTest(){
        return active!=null&&active.twoPhoneStart.isEnabled();
    }
    static String laterMissionHintForTest(){
        if(active==null||active.missionTarget.getVisibility()!=View.VISIBLE)return "";
        return active.missionTarget.getText().toString();
    }
    static boolean continueLaterMissionForTest(){
        return active!=null&&active.continueMission.isEnabled()&&
            active.continueMission.getVisibility()==View.VISIBLE&&active.continueMission.performClick();
    }
    static boolean cancelPendingStageForTest(){
        return active!=null&&active.cancelPendingStage.isEnabled()&&
            active.cancelPendingStage.getVisibility()==View.VISIBLE&&active.cancelPendingStage.performClick();
    }
    private RoomOverlay(Activity context){
        activity=context;RoomAppRooms.attach(context);session=RoomAppRooms.obtain();
        storyAtOpen=session.storyStatus().ticket;
        dialog=new Dialog(context);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        ScrollView scroll=new ScrollView(context);
        scroll.setFillViewport(true);
        LinearLayout root=new LinearLayout(context);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(22),dp(14),dp(22),dp(22));
        root.setBackgroundColor(Color.rgb(14,15,17));
        scroll.addView(root);dialog.setContentView(scroll);
        label(root,"B L A C K    /    C O - O P",24,Color.rgb(176,55,47));
        label(root,"الشبكة المحلية / VPN",14,FG);
        label(root,"اتصال الأجهزة والغرف؛ مزامنة الشخصيات والقصة قيد التطوير.",12,MUTED);
        LinearLayout tabs=new LinearLayout(context);
        tabs.setOrientation(LinearLayout.HORIZONTAL);
        root.addView(tabs);
        button(tabs,"استضافة",()->select(-102));
        button(tabs,"الأجهزة والغرف",()->select(-103));
        // A real landscape game needs two columns, not a tall Android settings page.
        boolean wide=context.getResources().getConfiguration().screenWidthDp>=600;
        LinearLayout sections=new LinearLayout(context);
        sections.setOrientation(wide?LinearLayout.HORIZONTAL:LinearLayout.VERTICAL);
        root.addView(sections,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout controls=new LinearLayout(context);
        controls.setOrientation(LinearLayout.VERTICAL);
        LinearLayout side=new LinearLayout(context);
        side.setOrientation(LinearLayout.VERTICAL);
        if(wide){
            sections.addView(controls,new LinearLayout.LayoutParams(0,-2,2f));
            sections.addView(side,new LinearLayout.LayoutParams(0,-2,1f));
        }else{
            sections.addView(controls,new LinearLayout.LayoutParams(-1,-2));
            sections.addView(side,new LinearLayout.LayoutParams(-1,-2));
        }
        hostPanel=group(controls);
        label(hostPanel,"إنشاء غرفة",18,FG);
        hostName=field(hostPanel,"اسمك","Host",32,false);hostName.setText(RoomAppRooms.displayName());
        roomName=field(hostPanel,"اسم الغرفة","BLACK LAN",32,false);roomName.setText("BLACK LAN");
        button(hostPanel,"بدء الاستضافة",this::host).setTag("room_host_start");
        joinPanel=group(controls);
        label(joinPanel,"الأجهزة المفتوحة والغرف المتاحة",18,FG);
        guestName=field(joinPanel,"اسمك","Player",32,false);guestName.setText(RoomAppRooms.displayName());
        button(joinPanel,"تحديث الآن",this::scan);
        scanStatus=label(joinPanel,"جارٍ اكتشاف الأجهزة تلقائياً…",12,MUTED);
        results=group(joinPanel);
        button(joinPanel,"اتصال يدوي عند الحاجة",()->manualPanel.setVisibility(
            manualPanel.getVisibility()==View.GONE?View.VISIBLE:View.GONE));
        manualPanel=group(joinPanel);manualPanel.setVisibility(View.GONE);
        ip=field(manualPanel,"عنوان جهاز المضيف IPv4","192.168.1.10",21,false);
        button(manualPanel,"انضمام",()->join(value(ip)));
        LinearLayout statusPanel=group(side);
        label(statusPanel,"حالة الاتصال",15,FG);
        status=label(statusPanel,"OFFLINE",14,FG);
        notice=label(statusPanel,"اختر الاستضافة أو جهازاً من القائمة.",12,MUTED);
        twoPhoneStart=button(statusPanel,
            "START • المرحلة الأولى — 2 إلى 4 لاعبين",
            this::startTwoPhoneFirstStage);
        twoPhoneStart.setTag("room_story_start_first_room");
        twoPhoneStart.setEnabled(false);
        cancelPendingStage=button(statusPanel,"إلغاء طلب المرحلة المعلّق",this::cancelDisplayedPendingStage);
        cancelPendingStage.setTag("room_story_cancel_pending");
        cancelPendingStage.setVisibility(View.GONE);
        cancelPendingStage.setEnabled(false);
        retryObservedStage=button(statusPanel,"إعادة طلب المرحلة المرصودة",this::requestObservedStageRetry);
        retryObservedStage.setTag("room_story_retry_observed_stage");
        retryObservedStage.setVisibility(View.GONE);
        retryObservedStage.setEnabled(false);
        missionTarget=label(statusPanel,"",13,FG);
        missionTarget.setVisibility(View.GONE);
        continueMission=button(statusPanel,"متابعة المهمة المطلوبة في اللعبة",this::continueLaterMission);
        continueMission.setTag("room_story_continue_later_mission");
        continueMission.setVisibility(View.GONE);
        continueMission.setEnabled(false);
        label(statusPanel,
            "يرسل START طلب المرحلة الأولى لجميع الموجودين بالغرفة. يبدأ المحرك بمحاولة تشغيل القصة الأصلية تلقائياً؛ اشتراك الأعداء والضرر والأهداف ما زال قيد التطوير.",
            11,MUTED);
        button(statusPanel,"مغادرة الغرفة والرجوع",()->{
            RoomGameShots.stop(activity);cancelScan.set(true);session.stop();RoomDiagnostics.event("ROOM_LEFT");dialog.dismiss();
        });
        button(statusPanel,"الرجوع للعبة مع إبقاء الاتصال",()->dialog.dismiss());
        if(session.snapshot().phase==RoomSession.Phase.IDLE){
            final boolean stoppingPreview=session.previewActive();
            button(statusPanel,stoppingPreview?"إيقاف الضيف الوهمي":
                "اختبار رسم ضيف وهمي • دقيقة واحدة دون اتصال",()->{
                if(stoppingPreview){
                    session.stopPreview();
                    RoomDiagnostics.event("LOCAL_PREVIEW_STOPPED");
                }else if(session.startPreview()){
                    RoomDiagnostics.event("LOCAL_PREVIEW_ARMED");
                }else return;
                dialog.dismiss();
            }).setTag("room_local_body_preview");
        }
        if(android.os.Build.VERSION.SDK_INT>=29)RoomGameShots.addControl(activity,session,statusPanel);
        button(statusPanel,"SAVE ROOM LOG TO DOWNLOADS",()->{
            RoomDiagnostics.event("EXPORT_REQUESTED");
            RoomDiagnostics.exportToDownloadsAsync(activity,result->{
                RoomDiagnostics.event(result?"EXPORT_OK":"EXPORT_FAILED");
                handler.post(()->{
                    if(closed)return;
                    if(result)notice.setText("Saved safe room events to Downloads/Games/cl/black log/logs. Share from BOTH phones.");
                    else notice.setText("Could not export room events; use COPY SAFE CONNECTION LOG.");
                });
            });
        });
        button(statusPanel,"COPY SAFE CONNECTION LOG",()->{
            ClipboardManager clip=(ClipboardManager)activity.getSystemService(Context.CLIPBOARD_SERVICE);
            if(clip!=null){clip.setPrimaryClip(ClipData.newPlainText("BLACK Co-op",RoomDiagnostics.read()));
                notice.setText("Log copied; collect a copy from EACH device.");}
        });
        dialog.setOnDismissListener(ignored->{
            closed=true;cancelScan.set(true);worker.shutdownNow();handler.removeCallbacks(poll);
            if(active==this)active=null;
            RoomDiagnostics.event("MENU_BACK_TO_GAME");
        });
    }
    private int dp(int n){return (int)(n*activity.getResources().getDisplayMetrics().density+0.5f);}
    private GradientDrawable style(int color){
        GradientDrawable d=new GradientDrawable();
        d.setColor(color);d.setCornerRadius(dp(4));
        d.setStroke(dp(1),Color.rgb(83,65,63));return d;
    }
    private LinearLayout group(LinearLayout parent){
        LinearLayout view=new LinearLayout(activity);view.setOrientation(LinearLayout.VERTICAL);
        view.setPadding(dp(10),dp(8),dp(10),dp(8));
        view.setBackground(style(Color.rgb(29,29,31)));
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin=dp(8);parent.addView(view,lp);return view;
    }
    private TextView label(LinearLayout parent,String text,int size,int color){
        TextView view=new TextView(activity);
        view.setText(text);view.setTextSize(size);view.setTextColor(color);
        view.setPadding(dp(4),dp(6),dp(4),dp(6));
        parent.addView(view);return view;
    }
    private Button button(LinearLayout parent,String text,Runnable click){
        Button button=new Button(activity);
        button.setText(text);button.setAllCaps(false);button.setTextSize(13);
        button.setTextColor(FG);button.setBackground(style(Color.rgb(74,30,29)));
        boolean horizontal=parent.getOrientation()==LinearLayout.HORIZONTAL;
        LinearLayout.LayoutParams lp=horizontal?
            new LinearLayout.LayoutParams(0,dp(45),1f):
            new LinearLayout.LayoutParams(-1,dp(45));
        lp.topMargin=dp(5);parent.addView(button,lp);
        button.setOnClickListener(v->click.run());return button;
    }
    private EditText field(LinearLayout parent,String title,String hint,int size,boolean secret){
        label(parent,title,11,MUTED);
        EditText field=new EditText(activity);
        field.setSingleLine(true);field.setHint(hint);field.setTextSize(15);
        field.setTextColor(FG);field.setHintTextColor(MUTED);
        field.setFilters(new InputFilter[]{new InputFilter.LengthFilter(size)});
        field.setInputType(secret?InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_VARIATION_PASSWORD:
            InputType.TYPE_CLASS_TEXT);
        field.setBackground(style(Color.rgb(13,14,16)));
        field.setPadding(dp(9),dp(6),dp(9),dp(6));
        parent.addView(field,new LinearLayout.LayoutParams(-1,dp(42)));return field;
    }
    private static String value(EditText field){return field.getText().toString().trim();}
    private void select(int action){
        tab=action;hostPanel.setVisibility(action==-102?View.VISIBLE:View.GONE);
        joinPanel.setVisibility(action==-103?View.VISIBLE:View.GONE);
        if(action==-103 && RoomScanGate.canSearch(session.snapshot().phase))scan();
        else{
            cancelScan.set(true);
            if(action==-103)scanStatus.setText("متصل بغرفة؛ غادر الغرفة قبل البحث من جديد.");
        }
    }
    private void host(){
        if(!RoomScanGate.canStartRoom(session.snapshot().phase)){
            notice.setText("هناك غرفة قيد الاتصال؛ غادرها أولاً قبل إنشاء غرفة جديدة.");
            RoomDiagnostics.event("HOST_BLOCKED_ALREADY_ACTIVE");return;
        }
        try{
            String name=RoomWire.name(value(hostName)),room=RoomWire.name(value(roomName));
            RoomAppRooms.setDisplayName(name);
            session.startHost(()->{RoomIdentity identity=RoomIdentity.load();return new RoomSession.HostIdentity(identity.serverContext(),identity.fingerprint());},InetAddress.getByAddress(new byte[]{0,0,0,0}),RoomDirect.DEFAULT_PORT,name,room);
            RoomDiagnostics.event("HOST_REQUEST");notice.setText("جارٍ فتح الغرفة…");
        }catch(Exception error){RoomDiagnostics.event("HOST_INPUT_ERROR");notice.setText("أدخل اسماً قصيراً للاعب والغرفة.");}
    }
    private void startTwoPhoneFirstStage(){
        if(!session.requestTwoPhoneFirstStageFromLobby()){
            RoomDiagnostics.event("ROOM_FIRST_STAGE_START_BLOCKED");
            RoomSession.FirstStageStartStatus current=session.firstStageStartStatusFromLobby();
            twoPhoneStart.setEnabled(current==RoomSession.FirstStageStartStatus.AVAILABLE);
            notice.setText(current==RoomSession.FirstStageStartStatus.AVAILABLE?
                "تعذر إرسال START الآن؛ لم يُؤكّد الطلب. يمكنك المحاولة مجدداً.":firstStageStartLabel(current));
            return;
        }
        RoomDiagnostics.event("ROOM_FIRST_STAGE_START_REQUESTED");
        notice.setText("أُرسل START للمستوى 0/المرحلة 1 لجميع اللاعبين؛ العالم التعاوني الكامل قيد التطوير.");
        android.widget.Toast.makeText(activity,
            "أُرسل START لجميع اللاعبين في الغرفة.",
            android.widget.Toast.LENGTH_LONG).show();
        dialog.dismiss();
    }
    private RoomPresence.Peer lastRoute;
    private AtomicBoolean displayedScan;
    private void join(String address){join(address,null);}
    private void join(String address,RoomPresence.Peer peer){
        RoomSession.Status status=session.snapshot();
        if(!RoomScanGate.canStartRoom(status.phase)){
            notice.setText("هناك اتصال نشط؛ غادر الغرفة أولاً قبل الانضمام لغيرها.");
            RoomDiagnostics.event("JOIN_BLOCKED_ALREADY_ACTIVE");return;
        }
        try{
            String name=RoomWire.name(value(guestName));RoomDirect.manual(address);RoomAppRooms.setDisplayName(name);
            if(peer==null){
                lastRoute=null;
                session.joinAutomatic(address,name);
            }else{
                boolean networkError=status.phase==RoomSession.Phase.ERROR&&
                    ("Host unreachable: check Wi-Fi or VPN peer connectivity".equals(status.description)||
                     "Network timeout: check Wi-Fi and access-point isolation".equals(status.description));
                RoomPresence.Peer route=networkError?peer.routeAfterFailure(lastRoute):peer;
                session.join(route.address.getHostAddress()+":"+route.info.port,
                    RoomPeerTrust.hex(route.info.fingerprint),name);
                RoomDiagnostics.event(route.routeEvent(networkError?lastRoute:null));
                lastRoute=route;
            }
            cancelScan.set(true);
            // Retire the clicked scan, including queued clicks on detached
            // rows. Only a new challenge may supply another Join button.
            displayedScan=null;
            results.removeAllViews();
            nextScan=0;
            RoomDiagnostics.event("JOIN_REQUEST");notice.setText("جارٍ الانضمام تلقائياً…");
        }catch(Exception error){notice.setText("أدخل اسمك وعنوان IP صحيحاً للمضيف.");RoomDiagnostics.event("JOIN_INPUT_ERROR");}
    }
    private void scan(){
        if(closed||tab!=-103||!RoomScanGate.canSearch(session.snapshot().phase)
           ||!scanning.compareAndSet(false,true))return;
        nextScan=android.os.SystemClock.elapsedRealtime()+5500;
        cancelScan.set(true);AtomicBoolean cancelled=new AtomicBoolean();cancelScan=cancelled;
        scanStatus.setText("جارٍ البحث عن الأجهزة والغرف…");RoomDiagnostics.event("SCAN_STARTED");
        worker.execute(()->{
            List<RoomPresence.Peer> found=null;boolean failed=false;
            try{found=RoomPresence.scan(RoomPresence.targets(),RoomPresence.PORT,4000,RoomAppRooms.presenceId(),cancelled);}catch(Exception error){failed=true;RoomDiagnostics.event("SCAN_FAILED");}
            List<RoomPresence.Peer> peers=found;final boolean scanFailed=failed;
            handler.post(()->{
                scanning.set(false);
                if(closed||cancelled.get()||tab!=-103||
                   !RoomScanGate.canSearch(session.snapshot().phase))return;
                displayedScan=cancelled;
                results.removeAllViews();int count=peers==null?0:peers.size();RoomDiagnostics.event("SCAN_RESULTS_"+Math.min(count,32));
                if(scanFailed)scanStatus.setText("تعذر البحث الآن. يمكنك استخدام عنوان IP يدوياً.");
                else if(count==0)scanStatus.setText("لا أجهزة ظاهرة حالياً؛ البحث يتجدد تلقائياً. يمكنك استخدام عنوان IP.");
                else{
                    scanStatus.setText("أجهزة اللعبة المتاحة: "+count);
                    for(RoomPresence.Peer peer:peers){
                        String name=peer.info.name;
                        if(!peer.compatible){label(results,name+" — حدّث اللعبة على الجهازين",13,MUTED);continue;}
                        if(peer.info.role==1){
                            String target=peer.address.getHostAddress()+":"+peer.info.port;
                            Button choice=button(results,name+" · "+peer.info.room+" · "+peer.info.occupied+"/4 — انضمام",()->{
                                if(displayedScan==cancelled&&!closed&&tab==-103)join(target,peer);
                            });choice.setEnabled(peer.info.occupied<4);
                        }else label(results,name+(peer.info.role==2?" — متصل بغرفة":" — متاح، لم ينشئ غرفة"),14,FG);
                    }
                }
            });
        });
    }
    private static String addresses(){
        StringBuilder result=new StringBuilder();
        try{
            Enumeration<NetworkInterface> interfaces=NetworkInterface.getNetworkInterfaces();
            while(interfaces!=null&&interfaces.hasMoreElements()){
                NetworkInterface nic=interfaces.nextElement();
                if(!nic.isUp()||nic.isLoopback())continue;
                Enumeration<InetAddress> ip=nic.getInetAddresses();
                while(ip.hasMoreElements()){
                    InetAddress candidate=ip.nextElement();
                    if(candidate instanceof Inet4Address&&!candidate.isLoopbackAddress()&&
                       !candidate.isAnyLocalAddress()&&!candidate.isLinkLocalAddress()){
                        if(result.length()>0)result.append(" / ");
                        result.append(candidate.getHostAddress());
                    }
                }
            }
        }catch(Exception ignored){}
        return result.toString();
    }
    // A separately polled roster may have changed. Never attach a READY bit
    // to a name unless the host roster still matches this exact story scope.
    static int hostReadyMask(RoomSession.Status state,RoomSession.StoryStatus story){
        RoomStoryWire.Ticket t=story.ticket;
        RoomWire.State r=state.roster;
        int mask=story.readyMask;
        if(state.phase!=RoomSession.Phase.HOSTING||t==null||r==null||
           mask<0||(mask&~t.participants)!=0||
           (t.participants!=3&&t.participants!=7&&t.participants!=15)||
           r.players==null||r.players.size()!=Integer.bitCount(t.participants)||
           r.revision!=t.rosterRevision||
           !java.security.MessageDigest.isEqual(r.session,t.session())||
           RoomWire.storySlot(r,r.self)!=1||
           (story.committed&&mask!=t.participants))return -1;
        return mask;
    }
    static String hostReadyLabel(RoomSession.Status state,RoomSession.StoryStatus story){
        int mask=hostReadyMask(state,story);
        if(mask<0)return "";
        return "تأكيد READY للمرحلة: "+Integer.bitCount(mask)+"/"+
            Integer.bitCount(story.ticket.participants);
    }
    // The roster and story are polled separately. A local observation must
    // not be attributed to a different room, roster revision or guest slot.
    static String guestLocalSourceLabel(RoomSession.Status state,RoomSession.StoryStatus story){
        RoomStoryWire.Ticket t=story.ticket;
        RoomWire.State r=state.roster;
        if(state.phase!=RoomSession.Phase.JOINED||t==null||r==null||
           (t.participants!=3&&t.participants!=7&&t.participants!=15)||
           r.players==null||r.players.size()!=Integer.bitCount(t.participants)||
           r.revision!=t.rosterRevision||
           !java.security.MessageDigest.isEqual(r.session,t.session()))return "";
        int slot=RoomWire.storySlot(r,r.self);
        if(slot<2||slot>4||!t.includes(slot))return "";
        // The initial 0/1 ticket has no later-mission panel. A guest
        // whose local READY was queued or retired must not be invited to
        // launch again, even if the first overlay poll missed PREPARE.
        if(!story.committed&&t.mission==0&&t.stage==1){
            if(story.guestReadyRetired)
                return "تقاعد المصدر المحلي للمرحلة الأولى. يلزم طلب مرحلة جديد من المضيف؛ إعادة التحميل وحدها لا تعيد READY. الاتصال بالغرفة مستقل.";
            if(story.guestReadyQueued)
                return "أُدرج READY المحلي للمرحلة الأولى؛ انتظر تأكيد الغرفة دون إعادة اختيار المهمة. الإدراج لا يثبت وصوله أو استمرار المشهد.";
        }
        if(!story.guestLocalSourceConfirmed){
            String status="لا يوجد تأكيد محلي حديث لهذه المرحلة؛ الاتصال بالغرفة مستقل.";
            if(story.guestObservedLevel>=0&&story.guestObservedLevel<=8&&
               story.guestObservedStage>=0&&story.guestObservedStage<=15&&
               (story.guestObservedLevel!=t.mission||story.guestObservedStage!=t.stage)){
                status+="\nآخر رصد محلي مختلف عن طلب الغرفة: المستوى "+story.guestObservedLevel+
                    " / المرحلة "+story.guestObservedStage+
                    ". المطلوب: المستوى "+t.mission+" / المرحلة "+t.stage+
                    ". تحقق من المهمة داخل اللعبة؛ الرصد لا يثبت استمرار تحميل المشهد.";
            }
            return status;
        }
        return story.committed?
            "آخر تأكيد محلي حديث لهذه المرحلة؛ استمرار المشهد واللعب المشترك غير مثبتين.":
            "آخر تأكيد محلي حديث؛ أُدرج READY للإرسال، وليس تأكيداً لوصوله للمضيف.";
    }
    static String firstStageStartLabel(RoomSession.FirstStageStartStatus status){
        switch(status){
            case AVAILABLE:return "START: يمكن للمضيف طلب المرحلة الأولى؛ لا يعني ذلك اكتمال التحميل.";
            case HOST_ONLY:return "START: انتظر طلب المرحلة من المضيف.";
            case NEED_PLAYERS:return "START: يلزم اتصال 2 إلى 4 لاعبين بالغرفة.";
            case ACTIVE_STORY:return "START: يوجد طلب مرحلة قائم.";
            case OTHER_SOURCE_STAGE:return "START: آخر مرحلة أصلية مرصودة ليست المرحلة الأولى (0 / 1). تابع المهمة في اللعبة الأصلية.";
            default:return "START: الطلب غير متاح الآن.";
        }
    }
    // Status and story progress are separate snapshots. Never attribute a
    // PREPARE/COMMIT or target stage to an unmatched displayed roster.
    // This is a display-only consistency check, not engine admission.
    static String storyStageLabel(RoomSession.Status state,RoomSession.StoryStatus story){
        RoomStoryWire.Ticket t=story.ticket;
        RoomWire.State r=state.roster;
        if(t==null||r==null)return "";
        if(state.phase==RoomSession.Phase.HOSTING){
            if(hostReadyMask(state,story)<0)return "";
        }else if(state.phase==RoomSession.Phase.JOINED){
            if(story.readyMask!=-1||
               (t.participants!=3&&t.participants!=7&&t.participants!=15)||
               r.players==null||r.players.size()!=Integer.bitCount(t.participants)||
               r.revision!=t.rosterRevision||
               !java.security.MessageDigest.isEqual(r.session,t.session()))return "";
            int slot=RoomWire.storySlot(r,r.self);
            if(slot<2||slot>4||!t.includes(slot))return "";
        }else return "";
        return "المستوى "+t.mission+" / المرحلة "+t.stage+
            (story.committed?
                "\nSTORY TLS COMMIT: اكتملت جاهزية الغرفة للمرحلة؛ القتال المشترك غير مثبت.":
                "\nSTORY PREPARE: طلب المرحلة وصل؛ ينتظر تأكيد تحميل BLACK الأصلي على جميع الأجهزة.");
    }
    private String describe(RoomSession.Status state,RoomSession.StoryStatus story,
                            RoomSession.FirstStageStartStatus startStatus){
        StringBuilder out=new StringBuilder("STATE: ").append(state.phase);
        if(!state.description.isEmpty())out.append("\n").append(state.description);
        if(state.phase==RoomSession.Phase.HOSTING)out.append("\nعنوان المضيف للاتصال اليدوي: ").append(addresses());
        if(state.roster!=null){
            out.append("\nاللاعبون المتصلون: ").append(state.roster.players.size()).append("/4");
            int ready=hostReadyMask(state,story);
            for(int index=0;index<state.roster.players.size();index++){
                RoomWire.Player player=state.roster.players.get(index);
                out.append("\n").append(player.id).append(" · ").append(player.name);
                if(ready>=0)out.append((ready&(1<<index))!=0?
                    " · وصل READY":" · لم يصل READY");
            }
            String progress=hostReadyLabel(state,story);
            if(!progress.isEmpty())out.append("\n").append(progress);
            if(story.ticket!=null){
                String stage=storyStageLabel(state,story);
                if(stage.isEmpty()){
                    out.append("\nحالة المرحلة قيد التحديث؛ لم تتطابق بعد مع قائمة اللاعبين المعروضة.");
                }else{
                    out.append("\n").append(stage);
                    String local=guestLocalSourceLabel(state,story);
                    if(!local.isEmpty())out.append("\n").append(local);
                }
            }else out.append("\n").append(firstStageStartLabel(startStatus));
        }
        return out.toString();
    }
}
