// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.view.KeyEvent;
import android.os.Bundle;
import java.net.InetAddress;
import java.security.MessageDigest;

/** Standalone emulator test; no game, XBE, assets, JNI, or native library. */
public final class PlatformInstrumentation extends Instrumentation {
    private static void check(boolean value){if(!value)throw new AssertionError("Platform invariant failed");}
    private void verifyPublishedRoomExport(android.content.Context context,String expected)throws Exception{
        android.content.ContentResolver resolver=context.getContentResolver();
        android.net.Uri downloads=android.provider.MediaStore.Downloads.EXTERNAL_CONTENT_URI;
        String id=android.provider.MediaStore.MediaColumns._ID;
        try(android.database.Cursor rows=resolver.query(downloads,new String[]{id},
                 android.provider.MediaStore.MediaColumns.DISPLAY_NAME+" LIKE ? AND "+
                 android.provider.MediaStore.MediaColumns.DISPLAY_NAME+" NOT LIKE ? AND "+
                 android.provider.MediaStore.MediaColumns.IS_PENDING+"=0",
                 new String[]{"BLACK-Room-%-events.txt","BLACK-Room-Auto-%"},id+" DESC")){
            check(rows!=null&&rows.moveToFirst());
            android.net.Uri file=android.content.ContentUris.withAppendedId(downloads,rows.getLong(0));
            try(java.io.InputStream input=resolver.openInputStream(file)){
                check(input!=null);
                java.io.BufferedInputStream buffered=new java.io.BufferedInputStream(input);
                byte[] expectedBytes=expected.getBytes(java.nio.charset.StandardCharsets.UTF_8);
                for(byte value:expectedBytes)check(buffered.read()==(value&255));
                check(buffered.read()==-1);
            }
        }
    }
    private String automaticRoomLog(android.content.Context context)throws Exception{
        android.content.ContentResolver resolver=context.getContentResolver();
        android.net.Uri downloads=android.provider.MediaStore.Downloads.EXTERNAL_CONTENT_URI;
        String id=android.provider.MediaStore.MediaColumns._ID;
        try(android.database.Cursor rows=resolver.query(downloads,new String[]{id},
                android.provider.MediaStore.MediaColumns.DISPLAY_NAME+" LIKE ? AND "+
                android.provider.MediaStore.MediaColumns.IS_PENDING+"=0",
                new String[]{"BLACK-Room-Auto-%-events.txt"},id+" DESC")){
            if(rows==null||!rows.moveToFirst())return "";
            android.net.Uri file=android.content.ContentUris.withAppendedId(downloads,rows.getLong(0));
            try(java.io.InputStream input=resolver.openInputStream(file)){
                check(input!=null);
                java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream();
                byte[] bytes=new byte[4096];int count;
                while((count=input.read(bytes))!=-1){
                    check(out.size()+count<=262144);
                    out.write(bytes,0,count);
                }
                return new String(out.toByteArray(),java.nio.charset.StandardCharsets.UTF_8);
            }
        }
    }
    private String awaitAutomaticRoomLog(android.content.Context context,String marker)throws Exception{
        final long deadline=System.nanoTime()+8_000_000_000L;
        for(;;){
            final String rows=automaticRoomLog(context);
            if(rows.contains(" "+marker+"\n"))return rows;
            check(System.nanoTime()<deadline);
            Thread.sleep(50);
        }
    }
    private void verifyAutomaticRoomLog()throws Exception{
        android.content.Context context=getTargetContext().getApplicationContext();
        RoomDiagnostics.activityStarted(context);
        String initial=awaitAutomaticRoomLog(context,"APP_ACTIVITY_STARTED");
        check(initial.startsWith("BO_ROOM_DIAGNOSTICS_SCHEMA=1\n"));
        check(initial.matches("(?s).*\\nBASE_APK_SHA256=[0-9a-f]{64}\\n\\n.*"));
        RoomDiagnostics.event("ROOM_AUTOMATIC_LATER_SAMPLE");
        String next=awaitAutomaticRoomLog(context,"ROOM_AUTOMATIC_LATER_SAMPLE");
        check(next.startsWith(initial));
        check(!next.contains("EXPORT_REQUESTED"));
        android.util.Log.i("BlackTlsPlatform","AUTOMATIC_ROOM_DOWNLOADS_LOG_PASS");
    }
    private void verifySafeRotatedRoomLogs()throws Exception{
        android.content.Context context=getTargetContext().getApplicationContext();
        RoomDiagnostics.init(context);
        java.io.File base=context.getExternalFilesDir(null);
        if(base==null)base=context.getFilesDir();
        java.io.File dir=new java.io.File(base,"logs");
        check(dir.isDirectory()||dir.mkdirs());
        java.io.File recent=new java.io.File(dir,"coop_room_events.log");
        java.io.File older=new java.io.File(dir,"coop_room_events.old.log");
        check(!recent.exists()||recent.delete());
        check(!older.exists()||older.delete());
        RoomDiagnostics.event("STORY_DIAGNOSTICS_BEGIN");
        for(int i=0;i<900;i++)
            RoomDiagnostics.event("STORY_SAFE_ROTATION_SAMPLE_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789");
        // Exercise the production Java mapping and export with native event
        // values supplied by this fixture; the BLACK game does not execute.
        for(int code=2129;code<=2152;code++)RoomDiagnostics.originalPostFrameEvent(code);
        RoomDiagnostics.event("STORY_DIAGNOSTICS_END");
        // Event producer is nonblocking by design; read() is the explicit
        // export barrier that flushes the dedicated bounded IO worker.
        String safe=RoomDiagnostics.read();
        check(recent.isFile()&&older.isFile());
        check(safe.contains("STORY_DIAGNOSTICS_BEGIN")&&safe.contains("STORY_DIAGNOSTICS_END"));
        String exported=RoomDiagnostics.exportContents(context);
        android.content.pm.PackageInfo packageInfo=context.getPackageManager().getPackageInfo(context.getPackageName(),0);
        check(exported.startsWith("BO_ROOM_DIAGNOSTICS_SCHEMA=1\nPACKAGE="+context.getPackageName()+"\n"));
        check(exported.contains("\nVERSION_CODE="+packageInfo.getLongVersionCode()+"\n"));
        check(exported.contains("\nVERSION_NAME="+(packageInfo.versionName==null?"UNKNOWN":packageInfo.versionName)+"\n"));
        MessageDigest apkDigest=MessageDigest.getInstance("SHA-256");
        try(java.io.FileInputStream input=new java.io.FileInputStream(context.getApplicationInfo().sourceDir)){
            byte[] bytes=new byte[8192];int count;
            while((count=input.read(bytes))!=-1)apkDigest.update(bytes,0,count);
        }
        StringBuilder expectedHash=new StringBuilder();
        for(byte value:apkDigest.digest())expectedHash.append(String.format(java.util.Locale.ROOT,"%02x",value&255));
        check(exported.contains("\nBASE_APK_SHA256="+expectedHash+"\n\n"));
        check(exported.endsWith(safe));
        String[] nativeEvents={
            "ORIGINAL_POST_1F1080_GAME_FRAME_STABLE_SOURCE_ONLY_NO_PLAYER2",
            "ORIGINAL_UNIT_ORDINALS_WORLD_LIST_MEMBERSHIP_OBSERVED",
            "ORIGINAL_UNIT_EARLY_TEARDOWN_WORLD_LIST_REMOVAL_OBSERVED",
            "ORIGINAL_SAME_UNIT_WORLD_LIST_RELINK_OBSERVED",
            "ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_VERIFIED",
            "ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_FAILED",
            "ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_VERIFIED",
            "ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_FAILED",
            "ORIGINAL_AUTHORED_PROP_PART_DEPLETION_OBSERVED",
            "ORIGINAL_HOST_PROP_OFFER_NATIVE_SCOPE_REJECTED",
            "ORIGINAL_HOST_PROP_OFFER_JNI_UNAVAILABLE",
            "ORIGINAL_HOST_PROP_OFFER_ROOM_REJECTED",
            "ORIGINAL_HOST_PROP_OFFER_ROOM_QUEUED",
            "ORIGINAL_LOCAL_RUNNING_SCENE_QUALIFIED",
            "ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED",
            "ORIGINAL_REMOTE_HUMAN_MARKER_RENDER_SUBMITTED",
            "ORIGINAL_GUEST_HOST_PART_IDENTITY_WAITING",
            "ORIGINAL_GUEST_HOST_PART_PRESTATE_DIFFERS",
            "ORIGINAL_GUEST_HOST_PART_PRESTATE_MATCHED_NO_WRITE",
            "ORIGINAL_GUEST_PART_AUTHORITY_CHECK_REJECTED",
            "ORIGINAL_GUEST_PART_APPLY_READBACK_VERIFIED",
            "ORIGINAL_GUEST_PART_APPLY_QUARANTINED"
        };
        int prior=exported.indexOf("STORY_DIAGNOSTICS_BEGIN");
        for(String code:nativeEvents){
            int found=exported.indexOf(" "+code+"\n");
            check(found>prior&&exported.lastIndexOf(" "+code+"\n")==found);
            prior=found;
        }
        check(prior<exported.indexOf("STORY_DIAGNOSTICS_END"));
        check(RoomDiagnostics.exportToDownloads(context));
        verifyPublishedRoomExport(context,exported);
        try(java.io.FileOutputStream write=new java.io.FileOutputStream(older,true)){
            write.write("UNTRUSTED_RAW_ADDRESS_OR_SECRET\n".getBytes(java.nio.charset.StandardCharsets.UTF_8));
        }
        check(RoomDiagnostics.read().startsWith("Unable to read"));
        check(!RoomDiagnostics.exportToDownloads(context));
        check(recent.delete()&&older.delete());
        RoomDiagnostics.event("ROOM_SAFE_LOG_EXPORT_VERIFIED");
        android.util.Log.i("BlackTlsPlatform","ORIGINAL_POST_FRAME_JAVA_EXPORT_PASS");
    }
    private static byte[] nameMask(String text){
        byte[] mask=RoomNameRaster.rasterize(text.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        check(mask.length>=5);
        int width=((mask[0]&255)<<8)|(mask[1]&255), height=((mask[2]&255)<<8)|(mask[3]&255);
        check(width>0&&width<=768&&height>0&&height<=64&&mask.length==4+width*height);
        int ink=0;
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            int alpha=mask[4+y*width+x]&255;
            if(alpha!=0){
                check(x>0&&x<width-1&&y>0&&y<height-1);
                ink++;
            }
        }
        check(ink>0);
        return mask;
    }
    private static void verifyNameRaster(){
        String arabic="\u0639\u0644\u064a";
        byte[] first=nameMask(arabic);
        check(java.util.Arrays.equals(first,nameMask(arabic)));
        check(!java.util.Arrays.equals(first,nameMask("\u0639\u0645\u0631")));
        nameMask("\u0639\u0644\u064a 42");
        nameMask("WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
        byte[] again=nameMask(arabic);first[0]^=1;
        check(java.util.Arrays.equals(again,nameMask(arabic)));
        check(!java.util.Arrays.equals(first,again));
        check(RoomNameRaster.rasterize(null).length==0);
        check(RoomNameRaster.rasterize(new byte[0]).length==0);
        check(RoomNameRaster.rasterize(new byte[33]).length==0);
        check(RoomNameRaster.rasterize(new byte[]{(byte)0xc0,(byte)0xaf}).length==0);
        check(RoomNameRaster.rasterize("e\u0301".getBytes(java.nio.charset.StandardCharsets.UTF_8)).length==0);
        check(RoomNameRaster.rasterize("a\u202eb".getBytes(java.nio.charset.StandardCharsets.UTF_8)).length==0);
        check(RoomNameRaster.rasterize(" a".getBytes(java.nio.charset.StandardCharsets.UTF_8)).length==0);
    }
    private static int[] nameFrame(int epoch,int token,int tick,String name){
        int[] f=new int[55];
        int[] head={3,1,0,1,epoch,1,0,token,3,1,tick,1,0,1,2,3,2,0,0,0,0,4};
        System.arraycopy(head,0,f,0,head.length);
        byte[] bytes=name.getBytes(java.nio.charset.StandardCharsets.UTF_8);
        f[22]=bytes.length;
        for(int j=0;j<bytes.length;j++)f[23+j]=bytes[j]&255;
        return f;
    }
    private static byte[] awaitMask(RoomNameMaskCache cache,int[] expected,int[] live)throws Exception{
        long until=System.nanoTime()+4_000_000_000L;
        for(;;){
            byte[] result=cache.poll(expected,live,2);
            if(result.length!=0)return result;
            check(System.nanoTime()<until);
            Thread.sleep(5);
        }
    }
    private static void verifyNameCache()throws Exception{
        java.util.concurrent.CountDownLatch started=new java.util.concurrent.CountDownLatch(1);
        java.util.concurrent.CountDownLatch release=new java.util.concurrent.CountDownLatch(1);
        java.util.concurrent.atomic.AtomicInteger calls=new java.util.concurrent.atomic.AtomicInteger();
        java.util.concurrent.atomic.AtomicBoolean offThread=new java.util.concurrent.atomic.AtomicBoolean(true);
        Thread caller=Thread.currentThread();
        RoomNameMaskCache cache=new RoomNameMaskCache(bytes->{
            if(Thread.currentThread()==caller)offThread.set(false);
            if(calls.incrementAndGet()==1){
                started.countDown();
                try{
                    if(!release.await(4,java.util.concurrent.TimeUnit.SECONDS))return new byte[0];
                }catch(InterruptedException interrupted){
                    Thread.currentThread().interrupt();return new byte[0];
                }
            }
            return RoomNameRaster.rasterize(bytes);
        });
        int[] a=nameFrame(1,11,1,"Alpha");
        int[] b=nameFrame(2,12,1,"\u0639\u0644\u064a");
        try{
            check(cache.poll(a,a,2).length==0);
            check(started.await(2,java.util.concurrent.TimeUnit.SECONDS));
            for(int i=0;i<100;i++)check(cache.poll(a,a,2).length==0);
            check(calls.get()==1);
            check(cache.poll(b,b,2).length==0);
            check(cache.poll(a,b,2).length==0);
            check(calls.get()==1);
        }finally{release.countDown();}
        byte[] result=awaitMask(cache,b,b);
        check(calls.get()==2&&offThread.get());
        byte[] expected=nameMask("\u0639\u0644\u064a");
        check(java.util.Arrays.equals(result,expected));
        result[0]^=1;
        int[] moved=b.clone();moved[10]=2;moved[17]=100;
        check(java.util.Arrays.equals(cache.poll(b,moved,2),expected));
        check(cache.poll(moved,b,2).length==0);
        int[] retired=moved.clone();retired[21]=0;
        check(cache.poll(b,retired,2).length==0);
        int[] renamed=nameFrame(2,12,2,"Other");
        check(cache.poll(b,renamed,2).length==0);
        check(cache.poll(b,b,1).length==0);
        check(calls.get()==2);
        cache.clear();
        check(cache.poll(b,moved,2).length==0);
        check(java.util.Arrays.equals(awaitMask(cache,b,moved),expected));
        check(calls.get()==3);
        cache.clear();
    }
    private static void verifyNameMaskRecovery()throws Exception{
        Thread caller=Thread.currentThread();
        int[] frame=nameFrame(3,13,1,"\u0639\u0644\u064a");
        int[] retired=frame.clone();retired[21]=0;
        byte[] expected=nameMask("\u0639\u0644\u064a");
        for(boolean recovers:new boolean[]{true,false}){
            java.util.concurrent.atomic.AtomicLong now=new java.util.concurrent.atomic.AtomicLong(100);
            java.util.concurrent.atomic.AtomicInteger calls=new java.util.concurrent.atomic.AtomicInteger();
            java.util.concurrent.atomic.AtomicInteger failures=new java.util.concurrent.atomic.AtomicInteger();
            java.util.concurrent.CountDownLatch firstFailure=new java.util.concurrent.CountDownLatch(1);
            java.util.concurrent.CountDownLatch secondFailure=new java.util.concurrent.CountDownLatch(1);
            RoomNameMaskCache cache=new RoomNameMaskCache(bytes->{
                int attempt=calls.incrementAndGet();
                if(recovers&&attempt==2)return RoomNameRaster.rasterize(bytes);
                if(!recovers)throw new IllegalStateException("synthetic raster unavailable");
                return new byte[0];
            },()->{
                // The production worker records the failed result under the
                // cache monitor. This latch avoids sleep-based completion tests.
                long sampled=now.get();
                if(Thread.currentThread()!=caller){
                    if(failures.incrementAndGet()==1)firstFailure.countDown();
                    else secondFailure.countDown();
                }
                return sampled;
            });
            check(cache.poll(frame,frame,2).length==0);
            check(firstFailure.await(2,java.util.concurrent.TimeUnit.SECONDS));
            now.set(1_000_000_099L); // one ns before retry becomes eligible
            for(int i=0;i<100;i++)check(cache.poll(frame,frame,2).length==0);
            check(calls.get()==1);
            now.set(99); // a rollback cannot renew the failed entry
            check(cache.poll(frame,frame,2).length==0&&calls.get()==1);
            now.set(1_000_000_100L);
            check(cache.poll(frame,retired,2).length==0&&calls.get()==1);
            check(cache.poll(frame,frame,2).length==0);
            if(recovers){
                check(java.util.Arrays.equals(awaitMask(cache,frame,frame),expected));
                for(int i=0;i<100;i++)
                    check(java.util.Arrays.equals(cache.poll(frame,frame,2),expected));
            }else{
                check(secondFailure.await(2,java.util.concurrent.TimeUnit.SECONDS));
                now.set(5_000_000_100L);
                for(int i=0;i<100;i++)check(cache.poll(frame,frame,2).length==0);
            }
            check(calls.get()==2);
            cache.clear();
        }
    }
    @Override public void onCreate(Bundle arguments){super.onCreate(arguments);start();}
    @Override public void onStart(){
        Bundle result=new Bundle();
        try{
            verifyNameRaster();
            verifyNameCache();
            verifyNameMaskRecovery();
            verifyAutomaticRoomLog();
            verifySafeRotatedRoomLogs();
            RoomIdentity first=RoomIdentity.load(),second=RoomIdentity.load();
            check(first.fingerprint().length==32&&first.fingerprintHex().length()==64);
            check(MessageDigest.isEqual(first.fingerprint(),second.fingerprint()));
            InetAddress loop=InetAddress.getByName("127.0.0.1");
            try(RoomTls.Server host=RoomTls.Server.start(first.serverContext(),loop,0,"Host","Android Room")){
                try(RoomTls.Client peer=RoomTls.Client.connect(RoomTls.pinnedContext(first.fingerprint()),loop,host.port(),"Client")){
                    check(peer.snapshot()!=null&&peer.snapshot().players.size()==2&&peer.snapshot().self>1);
                    check(host.snapshot().players.size()==2);Thread.sleep(1500);check(peer.isRunning());
                    // Real Conscrypt/AndroidKeyStore encrypted story envelopes.
                    // Synthetic loader assertion only; original BLACK not loaded.
                    long gameCallbackThread=Thread.currentThread().getId();
                    java.util.concurrent.atomic.AtomicLong readySocketThread=
                        new java.util.concurrent.atomic.AtomicLong();
                    java.util.concurrent.atomic.AtomicInteger queued=
                        new java.util.concurrent.atomic.AtomicInteger();
                    peer.setSafeEventSink(code->{
                        if("STORY_GUEST_READY_SENT".equals(code))
                            readySocketThread.set(Thread.currentThread().getId());
                        if("STORY_GUEST_READY_QUEUED".equals(code))queued.incrementAndGet();
                    });
                    RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
                    long storyDeadline=System.nanoTime()+8_000_000_000L;
                    while(peer.storyTicket()==null){
                        check(System.nanoTime()<storyDeadline);Thread.sleep(15);
                    }
                    check(ticket.same(peer.storyTicket()));
                    check(!peer.acknowledgeSceneLoaded(0,1,1)); // wrong stage
                    check(!host.hostSceneLoaded(0,0,1)); // waits for guest
                    check(peer.acknowledgeSceneLoaded(0,0,1)); // mock loader proof for emulator only
                    while(!host.storyCommitted()||!peer.storyCommitted()||readySocketThread.get()==0){
                        check(System.nanoTime()<storyDeadline);Thread.sleep(15);
                    }
                    check(queued.get()==1);
                    check(readySocketThread.get()!=gameCallbackThread);
                    check(peer.isRunning());
                }catch(Throwable failure){
                    Thread.sleep(80);
                    android.util.Log.e("BlackTlsPlatform","TLS server failure kind="+host.handshakeFailureKind()+
                                       " requestedKeyType="+first.lastRequestedKeyType());
                    throw failure;
                }
            }
            // Owner reported BindException after quick Host/Leave/Host.
            // Exercise a closed listener's port with active TLS clients, while
            // rejecting another LISTEN before the old host closes.
            int restartPort;
            try(RoomTls.Server earlier=RoomTls.Server.start(first.serverContext(),loop,0,"Host","Rebind")){
                restartPort=earlier.port();
                try(RoomTls.Server duplicate=RoomTls.Server.start(first.serverContext(),loop,restartPort,"Other","Other")){
                    throw new AssertionError("Concurrent listener unexpectedly accepted port "+duplicate.port());
                }catch(java.net.BindException expected){}
                try(RoomTls.Client connection=RoomTls.Client.connect(
                    RoomTls.pinnedContext(first.fingerprint()),loop,restartPort,"Before restart")){
                    check(connection.snapshot().players.size()==2);
                }
            }
            for(int i=0;i<3;i++){
                try(RoomTls.Server again=RoomTls.Server.start(first.serverContext(),loop,restartPort,"Host","Rebind");
                    RoomTls.Client connection=RoomTls.Client.connect(
                        RoomTls.pinnedContext(first.fingerprint()),loop,restartPort,"Rejoined")){
                    check(again.port()==restartPort&&connection.snapshot().players.size()==2);
                }
            }
             Intent intent=new Intent(Intent.ACTION_MAIN);
             intent.setClassName(getTargetContext().getPackageName(),
                 "com.racas.black.coop.RoomHarnessActivity");
             intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
             Activity harness=startActivitySync(intent);
             check(harness!=null&&!harness.isFinishing());
             RoomSession joining=RoomAppRooms.obtain();
             try(RoomSession hosting=RoomSession.create()){
                hosting.startHost(()->new RoomSession.HostIdentity(
                    first.serverContext(),first.fingerprint()),loop,0,
                    "Phone Host","Android Room");
                long until=System.nanoTime()+7_000_000_000L;
                while(hosting.snapshot().phase!=RoomSession.Phase.HOSTING) {
                    check(System.nanoTime()<until);Thread.sleep(20);
                }
                RoomSession.Status info=hosting.snapshot();
                joining.joinAutomatic("127.0.0.1:"+info.port,"Phone Client");
                until=System.nanoTime()+7_000_000_000L;
                while(joining.snapshot().phase!=RoomSession.Phase.JOINED ||
                      hosting.snapshot().roster.players.size()!=2) {
                    check(System.nanoTime()<until);Thread.sleep(20);
                }
                // OWNER regression: joining guest retained a blocking room
                // overlay after HOST START even though BLACK loaded behind it.
                // Authenticate the same first-stage ticket over real Android
                // TLS and close ONLY the guest UI, not the connection.
                 RoomWire.State waiting=joining.snapshot().roster;
                 check(!RoomOverlay.shouldDismissGuestOnAuthenticatedFirstStage(
                     RoomSession.Phase.JOINED,null,waiting));
                 runOnMainSync(()->{
                     RoomOverlay.show(harness,-103);
                     check(RoomOverlay.isShowingForTest());
                 });
                 check(hosting.requestTwoPhoneFirstStageFromLobby());
                until=System.nanoTime()+7_000_000_000L;
                while(joining.storyStatus().ticket==null){
                    check(System.nanoTime()<until);Thread.sleep(20);
                }
                RoomStoryWire.Ticket prepared=joining.storyStatus().ticket;
                RoomWire.State joined=joining.snapshot().roster;
                 // Same actual TLS room, mixed snapshots only in the
                 // fixture: old one-player roster and opposite role must
                 // not inherit the authenticated current story label.
                 check(RoomOverlay.storyStageLabel(hosting.snapshot(),hosting.storyStatus()).contains("STORY PREPARE"));
                 check(RoomOverlay.storyStageLabel(joining.snapshot(),joining.storyStatus()).contains("STORY PREPARE"));
                 check(RoomOverlay.storyStageLabel(info,hosting.storyStatus()).isEmpty());
                 check(RoomOverlay.storyStageLabel(hosting.snapshot(),joining.storyStatus()).isEmpty());
                 check(RoomOverlay.storyStageLabel(joining.snapshot(),hosting.storyStatus()).isEmpty());
                 check(RoomOverlay.shouldDismissGuestOnAuthenticatedFirstStage(
                     RoomSession.Phase.JOINED,prepared,joined));
                 check(RoomOverlay.shouldDismissGuestOnNewFirstStage(
                     RoomSession.Phase.JOINED,joining.storyStatus(),joined,null));
                 check(!RoomOverlay.shouldDismissGuestOnNewFirstStage(
                     RoomSession.Phase.JOINED,joining.storyStatus(),joined,prepared));
                 check(!RoomOverlay.shouldDismissGuestOnAuthenticatedFirstStage(
                    RoomSession.Phase.HOSTING,prepared,joined));
                check(!RoomOverlay.shouldDismissGuestOnAuthenticatedFirstStage(
                    RoomSession.Phase.JOINED,
                    new RoomStoryWire.Ticket(prepared.session(),prepared.token,
                        prepared.rosterRevision,0,2,prepared.sceneEpoch,
                        prepared.participants),joined));
                check(!RoomOverlay.shouldDismissGuestOnAuthenticatedFirstStage(
                    RoomSession.Phase.JOINED,
                    new RoomStoryWire.Ticket(prepared.session(),prepared.token,
                        prepared.rosterRevision+1,0,1,prepared.sceneEpoch,
                         prepared.participants),joined));
                 until=System.nanoTime()+7_000_000_000L;
                 java.util.concurrent.atomic.AtomicBoolean showing=new java.util.concurrent.atomic.AtomicBoolean(true);
                 while(showing.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->showing.set(RoomOverlay.isShowingForTest()));
                     if(showing.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->RoomOverlay.show(harness,-103));
                 Thread.sleep(600); // allow the original 400ms dismissal check to run
                 runOnMainSync(()->check(RoomOverlay.isShowingForTest()));
                 sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
                 waitForIdleSync();
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED);
                 // Real Android dialog + authenticated TLS later-stage ticket,
                 // with synthetic game-thread source callbacks only.
                 check(hosting.bindStoryGameThread()&&joining.bindStoryGameThread());
                 check(hosting.observeOriginalStageIdentityFromGameThread(10,0,1));
                 check(joining.observeOriginalStageIdentityFromGameThread(20,0,1));
                 check(hosting.attestOriginalRunningSceneFromGameThread(10,0,1,0,0,0,0,0)==1);
                 check(joining.attestOriginalRunningSceneFromGameThread(20,0,1,
                     prepared.sceneEpoch,(int)prepared.rosterRevision,
                     (int)(prepared.token>>>32),(int)prepared.token,2)==2);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hosting.storyStatus().committed||!joining.storyStatus().committed){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 joining.observeOriginalStageIdentityFromGameThread(20,0,1);
                 check(joining.storyStatus().guestLocalSourceConfirmed);
                 check(RoomOverlay.storyStageLabel(hosting.snapshot(),hosting.storyStatus()).contains("STORY TLS COMMIT"));
                 check(RoomOverlay.storyStageLabel(joining.snapshot(),joining.storyStatus()).contains("STORY TLS COMMIT"));
                 check(RoomOverlay.storyStageLabel(info,hosting.storyStatus()).isEmpty());
                 check(RoomOverlay.storyStageLabel(hosting.snapshot(),joining.storyStatus()).isEmpty());
                 check(RoomOverlay.storyStageLabel(joining.snapshot(),hosting.storyStatus()).isEmpty());
                 check(RoomOverlay.guestLocalSourceLabel(hosting.snapshot(),joining.storyStatus()).isEmpty());
                 runOnMainSync(()->{
                     RoomOverlay.show(harness,-103);
                     check(RoomOverlay.isShowingForTest());
                     check(RoomOverlay.laterMissionHintForTest().isEmpty());
                 });
                 java.util.concurrent.atomic.AtomicBoolean localHint=new java.util.concurrent.atomic.AtomicBoolean();
                 until=System.nanoTime()+7_000_000_000L;
                 while(!localHint.get()){
                     check(System.nanoTime()<until);
                     joining.observeOriginalStageIdentityFromGameThread(20,0,1);
                     runOnMainSync(()->localHint.set(RoomOverlay.statusTextForTest().contains(
                         "آخر تأكيد محلي حديث لهذه المرحلة")&&RoomOverlay.statusTextForTest().contains("STORY TLS COMMIT")));
                     if(!localHint.get())Thread.sleep(50);
                 }
                 check(joining.retireOriginalSceneUnloadFromGameThread(20,0,1));
                 until=System.nanoTime()+7_000_000_000L;
                 localHint.set(false);
                 while(!localHint.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->localHint.set(RoomOverlay.statusTextForTest().contains(
                         "لا يوجد تأكيد محلي حديث لهذه المرحلة")));
                     if(!localHint.get())Thread.sleep(50);
                 }
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED&&
                     prepared.same(joining.storyStatus().ticket)&&
                     joining.storyStatus().committed&&hosting.storyStatus().committed);
                 int oldSelf=joining.snapshot().roster.self;
                 check(hosting.observeOriginalStageIdentityFromGameThread(11,1,2));
                 check(hosting.prepareObservedHostStageFromGameThread());
                 RoomStoryWire.Ticket later=hosting.storyStatus().ticket;
                 check(later!=null&&!later.same(prepared)&&later.mission==1&&later.stage==2);
                 RoomSession.Status hostRoster=hosting.snapshot();
                 RoomSession.StoryStatus pendingProgress=hosting.storyStatus();
                 check(RoomOverlay.hostReadyMask(hostRoster,pendingProgress)==0);
                 check(RoomOverlay.hostReadyLabel(hostRoster,pendingProgress).equals("تأكيد READY للمرحلة: 0/2"));
                 check(hosting.attestOriginalRunningSceneFromGameThread(11,1,2,0,0,0,0,0)==1);
                 RoomSession.StoryStatus hostProgress=hosting.storyStatus();
                 check(RoomOverlay.hostReadyMask(hostRoster,hostProgress)==1);
                 check(RoomOverlay.hostReadyLabel(hostRoster,hostProgress).equals("تأكيد READY للمرحلة: 1/2"));
                 check(!hostProgress.committed);
                 until=System.nanoTime()+7_000_000_000L;
                 while(joining.storyStatus().ticket==null||!later.same(joining.storyStatus().ticket)){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 RoomWire.State laterRoster=joining.snapshot().roster;
                 check(RoomOverlay.hostReadyMask(joining.snapshot(),hostProgress)==-1);
                 check(RoomOverlay.hostReadyLabel(hostRoster,joining.storyStatus()).isEmpty());
                 check(!joining.storyStatus().guestLocalSourceConfirmed&&
                     RoomOverlay.guestLocalSourceLabel(joining.snapshot(),joining.storyStatus()).contains(
                         "لا يوجد تأكيد محلي حديث لهذه المرحلة"));
                 check(later.same(RoomOverlay.laterMissionTarget(RoomSession.Phase.JOINED,
                     joining.storyStatus(),laterRoster)));
                 check(RoomOverlay.laterMissionTarget(RoomSession.Phase.HOSTING,
                     joining.storyStatus(),laterRoster)==null);
                 java.util.concurrent.atomic.AtomicBoolean hintReady=new java.util.concurrent.atomic.AtomicBoolean();
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.laterMissionHintForTest().contains(
                         "رقم المستوى في اللعبة: 1 / المرحلة: 2")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 // Independently observed wrong local stage, not a READY.
                 // The retired episode above must not be used for this hint.
                 check(joining.storyStatus().guestObservedLevel==-1);
                 check(joining.observeOriginalStageIdentityFromGameThread(21,2,0));
                 RoomSession.StoryStatus mismatch=joining.storyStatus();
                 check(!mismatch.guestLocalSourceConfirmed&&mismatch.guestObservedLevel==2&&
                     mismatch.guestObservedStage==0&&later.same(mismatch.ticket));
                 check(RoomOverlay.guestLocalSourceLabel(hostRoster,mismatch).isEmpty());
                 java.util.concurrent.atomic.AtomicBoolean mismatchVisible=new java.util.concurrent.atomic.AtomicBoolean();
                 until=System.nanoTime()+7_000_000_000L;
                 while(!mismatchVisible.get()){
                     check(System.nanoTime()<until);
                     joining.observeOriginalStageIdentityFromGameThread(21,2,0);
                     runOnMainSync(()->mismatchVisible.set(RoomOverlay.statusTextForTest().contains(
                         "آخر رصد محلي مختلف عن طلب الغرفة: المستوى 2 / المرحلة 0. المطلوب: المستوى 1 / المرحلة 2")));
                     if(!mismatchVisible.get())Thread.sleep(50);
                 }
                 check(hosting.storyStatus().readyMask==1&&!joining.storyStatus().committed);
                 // Matching identity removes the disagreement without
                 // claiming source attestation or queuing READY.
                 check(joining.observeOriginalStageIdentityFromGameThread(22,1,2));
                 check(!joining.storyStatus().guestLocalSourceConfirmed);
                 until=System.nanoTime()+7_000_000_000L;
                 while(mismatchVisible.get()){
                     check(System.nanoTime()<until);
                     joining.observeOriginalStageIdentityFromGameThread(22,1,2);
                     runOnMainSync(()->{
                         String status=RoomOverlay.statusTextForTest();
                         mismatchVisible.set(status.contains("آخر رصد محلي مختلف عن طلب الغرفة")||
                             !status.contains("لا يوجد تأكيد محلي حديث لهذه المرحلة"));
                     });
                     if(mismatchVisible.get())Thread.sleep(50);
                 }
                 check(hosting.storyStatus().readyMask==1&&!joining.storyStatus().committed);
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest()); // no automatic dismissal
                     check(RoomOverlay.continueLaterMissionForTest());
                 });
                 waitForIdleSync();
                 runOnMainSync(()->check(!RoomOverlay.isShowingForTest()&&!harness.isFinishing()));
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED&&
                     joining.snapshot().roster.self==oldSelf&&later.same(joining.storyStatus().ticket)&&
                     !joining.storyStatus().committed&&!hosting.storyStatus().committed);
                 // Reopening shows the same pending target without auto-closing.
                 runOnMainSync(()->RoomOverlay.show(harness,-103));
                 until=System.nanoTime()+7_000_000_000L;
                 hintReady.set(false);
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(!RoomOverlay.laterMissionHintForTest().isEmpty()));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 check(hosting.cancelStoryFromGameThread());
                 check(RoomOverlay.hostReadyMask(hosting.snapshot(),hosting.storyStatus())==-1);
                 check(RoomOverlay.hostReadyLabel(hosting.snapshot(),hosting.storyStatus()).isEmpty());
                 until=System.nanoTime()+7_000_000_000L;
                 while(joining.storyStatus().ticket!=null){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 check(RoomOverlay.guestLocalSourceLabel(joining.snapshot(),joining.storyStatus()).isEmpty());
                 hintReady.set(true);
                 while(hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(!RoomOverlay.laterMissionHintForTest().isEmpty()));
                     if(hintReady.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest());
                     check(!RoomOverlay.continueLaterMissionForTest());
                 });
                 // A different stage of level zero is not the exact 0/1
                 // automatic initial launch. Test the actual overlay over
                 // TLS; synthetic stage identity does not prove availability.
                 check(hosting.observeOriginalStageIdentityFromGameThread(12,0,2));
                 check(hosting.prepareObservedHostStageFromGameThread());
                 RoomStoryWire.Ticket sameLevel=hosting.storyStatus().ticket;
                 check(sameLevel!=null&&sameLevel.mission==0&&sameLevel.stage==2);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!sameLevel.same(joining.storyStatus().ticket)){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 check(sameLevel.same(RoomOverlay.laterMissionTarget(RoomSession.Phase.JOINED,
                     joining.storyStatus(),joining.snapshot().roster)));
                 check(!RoomOverlay.shouldDismissGuestOnNewFirstStage(RoomSession.Phase.JOINED,
                     joining.storyStatus(),joining.snapshot().roster,null));
                 hintReady.set(false);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.laterMissionHintForTest().contains(
                         "رقم المستوى في اللعبة: 0 / المرحلة: 2")&&
                         RoomOverlay.laterMissionHintForTest().contains("لا يحدد المرحلة أو يحمّلها")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest());
                     check(RoomOverlay.continueLaterMissionForTest());
                 });
                 waitForIdleSync();
                 runOnMainSync(()->check(!RoomOverlay.isShowingForTest()&&!harness.isFinishing()));
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED&&
                     joining.snapshot().roster.self==oldSelf&&sameLevel.same(joining.storyStatus().ticket)&&
                     hosting.storyStatus().readyMask==0&&!joining.storyStatus().guestReadyQueued&&
                     !joining.storyStatus().committed&&!hosting.storyStatus().committed);
                 runOnMainSync(()->RoomOverlay.show(harness,-103));
                 check(hosting.cancelStoryFromGameThread());
                 until=System.nanoTime()+7_000_000_000L;
                 while(joining.storyStatus().ticket!=null){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 hintReady.set(true);
                 while(hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(!RoomOverlay.laterMissionHintForTest().isEmpty()));
                     if(hintReady.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest());
                     check(!RoomOverlay.continueLaterMissionForTest());
                 });
                 // New pending mission, with HOST deliberately not READY.
                 // Guest READY admission must not invite a second local launch.
                 check(hosting.observeOriginalStageIdentityFromGameThread(13,2,1));
                 check(hosting.prepareObservedHostStageFromGameThread());
                 RoomStoryWire.Ticket pendingGuestReadyTicket=hosting.storyStatus().ticket;
                 check(pendingGuestReadyTicket!=null&&pendingGuestReadyTicket.mission==2&&pendingGuestReadyTicket.stage==1);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!pendingGuestReadyTicket.same(joining.storyStatus().ticket)){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 check(!joining.storyStatus().guestReadyQueued&&!joining.storyStatus().guestReadyRetired);
                 check(joining.observeOriginalStageIdentityFromGameThread(23,2,1));
                 check(joining.attestOriginalRunningSceneFromGameThread(23,2,1,
                     pendingGuestReadyTicket.sceneEpoch,(int)pendingGuestReadyTicket.rosterRevision,
                     (int)(pendingGuestReadyTicket.token>>>32),(int)pendingGuestReadyTicket.token,2)==2);
                 check(joining.storyStatus().guestReadyQueued&&!joining.storyStatus().guestReadyRetired);
                 check(!hosting.storyStatus().committed&&!joining.storyStatus().committed);
                 hintReady.set(false);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.laterMissionHintForTest().contains(
                         "انتظر تأكيد الغرفة دون إعادة اختيار المهمة")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest());
                     check(!RoomOverlay.continueLaterMissionForTest());
                 });
                 check(joining.retireOriginalSceneUnloadFromGameThread(23,2,1));
                 check(joining.storyStatus().guestReadyQueued&&joining.storyStatus().guestReadyRetired);
                 hintReady.set(false);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.laterMissionHintForTest().contains(
                         "يلزم طلب مرحلة جديد من المضيف")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 runOnMainSync(()->{
                     check(RoomOverlay.isShowingForTest());
                     check(!RoomOverlay.continueLaterMissionForTest());
                 });
                 check(pendingGuestReadyTicket.same(joining.storyStatus().ticket)&&!joining.storyStatus().committed);
                 check(hosting.cancelStoryFromGameThread());
                 until=System.nanoTime()+7_000_000_000L;
                 while(joining.storyStatus().ticket!=null){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 check(!joining.storyStatus().guestReadyQueued&&!joining.storyStatus().guestReadyRetired);
                 sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
                 waitForIdleSync();
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED);
                 // A fresh first-stage ticket may have already admitted local
                 // READY before an overlay's first observation. Test the
                 // dismissal predicate with no ticket at open, independently
                 // of scheduling; then verify the actual reopened dialog.
                 RoomStoryWire.Ticket firstAgain=hosting.prepareStoryFromGameThread(
                     0,1,pendingGuestReadyTicket.sceneEpoch+1);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!firstAgain.same(joining.storyStatus().ticket)){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 check(RoomOverlay.shouldDismissGuestOnNewFirstStage(RoomSession.Phase.JOINED,
                     joining.storyStatus(),joining.snapshot().roster,null));
                 check(joining.observeOriginalStageIdentityFromGameThread(24,0,1));
                 check(joining.attestOriginalRunningSceneFromGameThread(24,0,1,
                     firstAgain.sceneEpoch,(int)firstAgain.rosterRevision,
                     (int)(firstAgain.token>>>32),(int)firstAgain.token,2)==2);
                 check(joining.storyStatus().guestReadyQueued&&!joining.storyStatus().guestReadyRetired);
                 check(!RoomOverlay.shouldDismissGuestOnNewFirstStage(RoomSession.Phase.JOINED,
                     joining.storyStatus(),joining.snapshot().roster,null));
                 runOnMainSync(()->RoomOverlay.show(harness,-103));
                 hintReady.set(false);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.isShowingForTest()&&
                         RoomOverlay.statusTextForTest().contains("أُدرج READY المحلي للمرحلة الأولى")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 check(joining.retireOriginalSceneUnloadFromGameThread(24,0,1));
                 check(joining.storyStatus().guestReadyQueued&&joining.storyStatus().guestReadyRetired);
                 check(!RoomOverlay.shouldDismissGuestOnNewFirstStage(RoomSession.Phase.JOINED,
                     joining.storyStatus(),joining.snapshot().roster,null));
                 hintReady.set(false);
                 until=System.nanoTime()+7_000_000_000L;
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.isShowingForTest()&&
                         RoomOverlay.statusTextForTest().contains("تقاعد المصدر المحلي للمرحلة الأولى")&&
                         RoomOverlay.statusTextForTest().contains("يلزم طلب مرحلة جديد من المضيف")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 check(firstAgain.same(joining.storyStatus().ticket)&&
                     !joining.storyStatus().committed&&joining.snapshot().roster.self==oldSelf);
                 check(hosting.cancelStoryFromGameThread());
                 until=System.nanoTime()+7_000_000_000L;
                 while(joining.storyStatus().ticket!=null){
                     check(System.nanoTime()<until);Thread.sleep(20);
                 }
                 hintReady.set(false);
                 while(!hintReady.get()){
                     check(System.nanoTime()<until);
                     runOnMainSync(()->hintReady.set(RoomOverlay.isShowingForTest()&&
                         !RoomOverlay.statusTextForTest().contains("تقاعد المصدر المحلي للمرحلة الأولى")));
                     if(!hintReady.get())Thread.sleep(50);
                 }
                 sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
                 waitForIdleSync();
                 check(joining.snapshot().phase==RoomSession.Phase.JOINED);
                joining.stop();hosting.stop();
                check(joining.snapshot().phase==RoomSession.Phase.IDLE);
            }
            // Verify the actual Android Back key dismisses a same-Activity room dialog
            // without calling finish() on the underlying game-activity surrogate.
            runOnMainSync(()->RoomOverlay.show(harness,-102));
            waitForIdleSync();
            runOnMainSync(()->RoomOverlay.startHostForTest());
            long hosted=System.nanoTime()+8_000_000_000L;
            while(RoomAppRooms.obtain().snapshot().phase!=RoomSession.Phase.HOSTING){
                check(System.nanoTime()<hosted);Thread.sleep(20);
            }
            check(RoomAppRooms.obtain().snapshot().port==RoomDirect.DEFAULT_PORT);
            // CL two-device evidence: repeated host taps must not collide with
            // an active listener; auto-discovery must stop once HOSTING/JOINED.
            runOnMainSync(()->RoomOverlay.startHostForTest());
            check(RoomAppRooms.obtain().snapshot().phase==RoomSession.Phase.HOSTING);
            check(RoomDiagnostics.read().contains("HOST_BLOCKED_ALREADY_ACTIVE"));
            int scansBefore=RoomDiagnostics.read().split(" SCAN_STARTED\\n",-1).length;
            runOnMainSync(()->RoomOverlay.show(harness,-103));
            Thread.sleep(6100); // longer than the 5.5s automatic discovery cadence
            waitForIdleSync();
            int scansAfter=RoomDiagnostics.read().split(" SCAN_STARTED\\n",-1).length;
            check(scansAfter==scansBefore);
            check(RoomAppRooms.obtain().snapshot().phase==RoomSession.Phase.HOSTING);
            // Actual host overlay: withdraw only the exact pending story.
            // A separate local TLS guest stays connected; engine is synthetic.
            RoomSession withdrawHost=RoomAppRooms.obtain();
            try(RoomSession withdrawGuest=RoomSession.create()){
                withdrawGuest.joinAutomatic("127.0.0.1:"+withdrawHost.snapshot().port,"Withdrawal guest");
                long withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(withdrawGuest.snapshot().phase!=RoomSession.Phase.JOINED||
                      withdrawHost.snapshot().roster.players.size()!=2){
                    check(System.nanoTime()<withdrawUntil);Thread.sleep(20);
                }
                check(withdrawHost.bindStoryGameThread()&&withdrawGuest.bindStoryGameThread());
                check(withdrawGuest.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.HOST_ONLY);
                check(withdrawHost.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.AVAILABLE);
                java.util.concurrent.atomic.AtomicBoolean startDisplay=new java.util.concurrent.atomic.AtomicBoolean();
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!startDisplay.get()){
                    check(System.nanoTime()<withdrawUntil);
                    runOnMainSync(()->startDisplay.set(RoomOverlay.firstStageStartEnabledForTest()&&
                        RoomOverlay.statusTextForTest().contains("يمكن للمضيف طلب المرحلة الأولى")));
                    if(!startDisplay.get())Thread.sleep(50);
                }
                // The original source now observes a different stage, without a ticket.
                check(withdrawHost.observeOriginalStageIdentityFromGameThread(41,1,2));
                check(withdrawHost.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.OTHER_SOURCE_STAGE);
                check(!withdrawHost.requestTwoPhoneFirstStageFromLobby());
                check(withdrawHost.storyStatus().ticket==null);
                startDisplay.set(false);
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!startDisplay.get()){
                    check(System.nanoTime()<withdrawUntil);
                    runOnMainSync(()->startDisplay.set(!RoomOverlay.firstStageStartEnabledForTest()&&
                        RoomOverlay.statusTextForTest().contains("آخر مرحلة أصلية مرصودة ليست المرحلة الأولى")));
                    if(!startDisplay.get())Thread.sleep(50);
                }
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                RoomStoryWire.Ticket pendingWithdrawal=withdrawHost.prepareStoryFromGameThread(1,2,71);
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!pendingWithdrawal.same(withdrawGuest.storyStatus().ticket)){
                    check(System.nanoTime()<withdrawUntil);Thread.sleep(20);
                }
                int withdrawSelf=withdrawGuest.snapshot().roster.self;
                long withdrawRevision=withdrawHost.snapshot().roster.revision;
                java.util.concurrent.atomic.AtomicBoolean clickedWithdraw=new java.util.concurrent.atomic.AtomicBoolean();
                while(!clickedWithdraw.get()){
                    check(System.nanoTime()<withdrawUntil);
                    runOnMainSync(()->clickedWithdraw.set(RoomOverlay.cancelPendingStageForTest()));
                    if(!clickedWithdraw.get())Thread.sleep(50);
                }
                while(withdrawGuest.storyStatus().ticket!=null){
                    check(System.nanoTime()<withdrawUntil);Thread.sleep(20);
                }
                check(withdrawHost.storyStatus().ticket==null&&
                    withdrawHost.snapshot().roster.revision==withdrawRevision&&
                    withdrawGuest.snapshot().phase==RoomSession.Phase.JOINED&&
                    withdrawGuest.snapshot().roster.self==withdrawSelf);
                runOnMainSync(()->{
                    check(RoomOverlay.isShowingForTest());
                    check(!RoomOverlay.cancelPendingStageForTest());
                });
                check(withdrawHost.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.OTHER_SOURCE_STAGE);
                startDisplay.set(false);
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!startDisplay.get()){
                    check(System.nanoTime()<withdrawUntil);
                    runOnMainSync(()->startDisplay.set(!RoomOverlay.firstStageStartEnabledForTest()&&
                        RoomOverlay.statusTextForTest().contains("آخر مرحلة أصلية مرصودة ليست المرحلة الأولى")));
                    if(!startDisplay.get())Thread.sleep(50);
                }
                // New first-stage observation restores eligibility, not PREPARE or READY.
                check(withdrawHost.observeOriginalStageIdentityFromGameThread(42,0,1));
                check(withdrawHost.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.AVAILABLE);
                startDisplay.set(false);
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!startDisplay.get()){
                    check(System.nanoTime()<withdrawUntil);
                    runOnMainSync(()->startDisplay.set(RoomOverlay.firstStageStartEnabledForTest()&&
                        RoomOverlay.statusTextForTest().contains("يمكن للمضيف طلب المرحلة الأولى")));
                    if(!startDisplay.get())Thread.sleep(50);
                }
                check(withdrawHost.storyStatus().ticket==null&&withdrawGuest.storyStatus().ticket==null);
                RoomStoryWire.Ticket protectedWithdrawal=withdrawHost.prepareStoryFromGameThread(1,3,72);
                withdrawUntil=System.nanoTime()+7_000_000_000L;
                while(!protectedWithdrawal.same(withdrawGuest.storyStatus().ticket)){
                    check(System.nanoTime()<withdrawUntil);Thread.sleep(20);
                }
                check(!withdrawHost.cancelPendingStoryFromLobby(pendingWithdrawal));
                check(!withdrawHost.reportSceneLoadedFromGameThread(1,3,72));
                check(withdrawGuest.reportSceneLoadedFromGameThread(1,3,72));
                while(!withdrawHost.storyStatus().committed||!withdrawGuest.storyStatus().committed){
                    check(System.nanoTime()<withdrawUntil);Thread.sleep(20);
                }
                check(!withdrawHost.cancelPendingStoryFromLobby(protectedWithdrawal));
                // Even if the old pending button has not yet repolled,
                // the click's exact TLS guard cannot cancel this COMMIT.
                runOnMainSync(()->RoomOverlay.cancelPendingStageForTest());
                check(withdrawHost.storyStatus().committed&&withdrawGuest.storyStatus().committed);
                Thread.sleep(450);
                runOnMainSync(()->{
                    check(RoomOverlay.isShowingForTest());
                    check(!RoomOverlay.cancelPendingStageForTest());
                });
            }
            waitForIdleSync();
            sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
            waitForIdleSync();
            check(!harness.isFinishing()&&!harness.isDestroyed());
            runOnMainSync(()->{RoomAppRooms.shutdown();harness.finish();});
            long deadline=System.nanoTime()+8_000_000_000L;
            while(Thread.getAllStackTraces().keySet().stream().anyMatch(t->t.isAlive()&&t.getName().startsWith("bo-room-"))){
                if(System.nanoTime()>deadline)throw new AssertionError("Room threads survived close");Thread.sleep(10);
            }
             result.putString("stream","TLS_PLATFORM_PASS: ROOM_NAME_RASTER_ANDROID_PASS bounded Android software alpha masks; ROOM_NAME_MASK_SCOPE_ASYNC_PASS scoped off-thread CPU cache, no game draw; ROOM_NAME_MASK_BOUNDED_RECOVERY_ANDROID_PASS one delayed retry on eligible poll, persistent failure stays empty, synthetic failure only; AndroidKeyStore TLS room, host-story PREPARE / guest explicit READY / host COMMIT and same-port rapid rehost succeeded over Android29 sockets; AUTOMATIC_ROOM_DOWNLOADS_LOG_PASS initial log and continued appends without manual export; GUEST_ROOM_REOPEN_PASS same authenticated room stays open; ROOM_LATER_MISSION_MANUAL_CONTINUE_PASS exact target, explicit return to game, room retained, canceled target hidden; LEVEL_ZERO_OTHER_STAGE_MANUAL_RETURN_ANDROID_PASS synthetic 0/2 ticket, no auto-dismiss, explicit return, room and pending state retained, abort clears; HOST_NEXT_STAGE_READY_LABEL_ANDROID_PASS host 0/2 to 1/2, guest unknown, abort clears; GUEST_LOCAL_SOURCE_STATUS_ANDROID_PASS distinct local source label during room COMMIT and new PREPARE; GUEST_OBSERVED_STAGE_MISMATCH_ANDROID_PASS observed stage differs from target, matching observation clears hint without READY; GUEST_LATER_MISSION_READY_DISPLAY_ANDROID_PASS pending queued/retired hints and disabled reload action, same room; synthetic only; GUEST_FIRST_STAGE_READY_DISPLAY_ANDROID_PASS no dismissal after queued or retired READY, actual reopened dialog and abort clear; synthetic only; HOST_PENDING_STORY_WITHDRAWAL_ANDROID_PASS actual host dialog, room retained, committed ticket protected; synthetic only; HOST_FIRST_STAGE_START_ELIGIBILITY_ANDROID_PASS actual host START follows owner source eligibility, no implicit ticket; synthetic only; ROOM_STORY_ROSTER_LABEL_ANDROID_PASS current host and guest PREPARE/COMMIT displayed, old roster and wrong role rejected; synthetic source only; ROOM_LOG_ROTATION_PASS verified safe rotated MediaStore export and tamper refusal; ROOM_LOG_ASYNC_PASS bounded off-thread disk writer with export barrier; STORY_READY_ASYNC_ANDROID_PASS write on network worker; ROOM_ACTIVE_SCAN_GATE_PASS no scan storm or duplicate host while connected (NO BLACK game loader/actor)\n");
            finish(Activity.RESULT_OK,result);
        }catch(Throwable failure){
            android.util.Log.e("BlackTlsPlatform","Platform test failed",failure);
            result.putString("stream","TLS_PLATFORM_FAIL: "+failure.getClass().getName()+": "+failure.getMessage()+"\n");
            finish(Activity.RESULT_CANCELED,result);
        }
    }
}
