// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;
/** Real TLS two-phone START from lobby, with SYNTHETIC native scene events. */
public final class RoomTwoPhoneFirstStageStartTlsTest {
    private interface Check{boolean okay()throws Exception;}
    private static void ok(boolean yes){if(!yes)throw new AssertionError("Two-phone first story START");}
    private static void until(Check c)throws Exception{
        long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(12);
        while(!c.okay()){
            if(System.nanoTime()>deadline)throw new AssertionError("Two phone story timeout");
            Thread.sleep(15);
        }
    }
    // Compare each role's actual native presentation facade against the
    // opposite avatar in the committed value snapshot, never its own body.
    private static void checkOtherPose(RoomSession role,RoomStoryWire.Ticket t,
            int episode,int self,RoomWorldSnapshotWire.Avatar other){
        int[] f=role.otherHumanPresentationFromGameThread();
        ok(f.length==22&&f[0]==2&&f[1]==episode&&
           f[2]==t.mission&&f[3]==t.stage&&f[4]==t.sceneEpoch&&
           f[5]==(int)t.rosterRevision&&f[8]==3&&f[9]==self&&
           f[10]>0&&f[11]==1);
        ok(f[16]==other.playerId&&other.playerId!=self&&
           f[17]==other.xCm&&f[18]==other.yCm&&f[19]==other.zCm&&
           f[20]==other.yawCentiDeg&&f[21]==other.presentationFlags());
    }
    private static RoomWorldSnapshotWire.Snapshot sample(RoomStoryWire.Ticket t,int tick,
            int hx,int gx,boolean recent)throws Exception{
        return RoomWorldSnapshotWire.create(t,tick,java.util.Arrays.asList(
                new RoomWorldSnapshotWire.Avatar(1,hx,0,0,0,0,true),
                new RoomWorldSnapshotWire.Avatar(2,gx,0,0,0,0,recent)));
    }
    private static RoomWorldSnapshotWire.Snapshot facing(RoomStoryWire.Ticket t,int tick,
            int x,int z,int hostYaw,int guestYaw,boolean recent)throws Exception{
        return RoomWorldSnapshotWire.create(t,tick,java.util.Arrays.asList(
                new RoomWorldSnapshotWire.Avatar(1,0,0,0,hostYaw,0,true),
                new RoomWorldSnapshotWire.Avatar(2,x,0,z,guestYaw,0,recent)));
    }
    private static void checkFinalGap(RoomSession guest,RoomStoryWire.Ticket t,int tick)throws Exception{
        java.lang.reflect.Method guard=RoomSession.class.getDeclaredMethod(
            "originalOtherHumanWorldTickCurrentLocked",RoomStoryWire.Ticket.class,int.class,boolean.class);
        guard.setAccessible(true);
        java.lang.reflect.Field lock=RoomSession.class.getDeclaredField("lock");
        lock.setAccessible(true);
        java.util.List<String> gaps=new java.util.ArrayList<>();
        synchronized(lock.get(guest)){
            ok(tick>1);
            guest.setReporter(code->{if(code.startsWith("PAIR_GUEST_WORLD_"))gaps.add(code);});
            try{
                ok((Boolean)guard.invoke(guest,t,tick,true));
                ok(!(Boolean)guard.invoke(guest,t,tick-1,false));
                ok(!(Boolean)guard.invoke(guest,t,tick+1,true));
                ok(gaps.isEmpty());
                for(int i=0;i<2;i++)ok(!(Boolean)guard.invoke(guest,t,tick-1,true));
                ok(gaps.equals(java.util.Collections.singletonList("PAIR_GUEST_WORLD_ADVANCED_DURING_PACK")));
                java.lang.reflect.Field peer=RoomSession.class.getDeclaredField("client");
                peer.setAccessible(true);
                RoomTls.Client client=(RoomTls.Client)peer.get(guest);
                java.lang.reflect.Field receipt=RoomTls.Client.class.getDeclaredField("lastWorldSnapshotAt");
                receipt.setAccessible(true);
                long saved=receipt.getLong(client);
                try{
                    byte[] other=t.session();
                    other[15]^=1;
                    RoomStoryWire.Ticket foreign=new RoomStoryWire.Ticket(other,t.token,
                        t.rosterRevision,t.mission,t.stage,t.sceneEpoch,t.participants);
                    ok(client.worldSnapshot(foreign)==null&&client.selectWorld(foreign)==null);
                    ok(client.worldSnapshot(t)==client.worldReceived(t).world);
                    gaps.clear();
                    receipt.setLong(client,Long.MAX_VALUE);
                    ok(client.worldSnapshot(t)==null&&client.selectWorld(t)==null);
                    ok(guest.otherHumanPresentationFromGameThread().length==16);
                    ok(gaps.equals(java.util.Collections.singletonList("PAIR_GUEST_WORLD_UNAVAILABLE")));
                    gaps.clear();
                    receipt.setLong(client,System.nanoTime()/1_000_000L-351);
                    ok(client.selectWorld(foreign)==null&&client.worldSnapshot(foreign)==null);
                    ok(client.worldReceived(t)==null&&client.worldSnapshot(t)==null);
                    guest.allOtherHumanBodiesFromGameThread();
                    ok(gaps.isEmpty());
                    for(int i=0;i<2;i++)ok(guest.otherHumanPresentationFromGameThread().length==16);
                    ok(gaps.equals(java.util.Collections.singletonList("PAIR_GUEST_WORLD_EXPIRED_AT_SELECTION")));
                    // Advance only the diagnostic cooldown, never the launch or
                    // publication deadline. Exercise the named JNI renderer path.
                    java.lang.reflect.Field traceField=RoomSession.class.getDeclaredField("pairPoseTrace");
                    traceField.setAccessible(true);
                    Object trace=traceField.get(guest);
                    java.lang.reflect.Field last=RoomSession.PairPoseTrace.class.getDeclaredField("lastExpiryNs");
                    last.setAccessible(true);
                    last.setLong(trace,System.nanoTime()-2_000_000_000L);
                    gaps.clear();
                    receipt.setLong(client,Long.MAX_VALUE);
                    ok(java.util.Arrays.equals(guest.rendererFrameFromGameThread(),new int[16]));
                    long expired=System.nanoTime()/1_000_000L-351;
                    receipt.setLong(client,expired);
                    guest.allOtherHumanBodiesFromGameThread();
                    ok(gaps.isEmpty());
                    for(int i=0;i<2;i++)
                        ok(java.util.Arrays.equals(guest.rendererFrameFromGameThread(),new int[16]));
                    ok(gaps.equals(java.util.Collections.singletonList("PAIR_GUEST_WORLD_REPEAT_EXPIRY")));
                    ok(receipt.getLong(client)==expired&&client.worldSnapshot(t)==null);
                }finally{receipt.setLong(client,saved);}
                ok(client.worldSnapshot(t).tick==tick);
                int[] recovered=guest.rendererFrameFromGameThread();
                ok(recovered.length==55&&recovered[0]==3&&recovered[10]==tick&&
                   recovered[11]==1&&recovered[16]==1&&gaps.size()==1);
            }finally{guest.setReporter(null);}
        }
    }
    private static void checkPairTrace(RoomStoryWire.Ticket t)throws Exception{
        RoomTls.PairWorldCadence cadence=new RoomTls.PairWorldCadence();
        RoomWorldSnapshotWire.Snapshot prior=sample(t,1,0,110,true);
        ok(!cadence.gap(t,null,1000,1351));
        ok(!cadence.gap(t,prior,1000,999));
        ok(!cadence.gap(t,prior,1000,1350));
        ok(cadence.gap(t,prior,1000,1351));
        ok(!cadence.gap(t,prior,1000,2000));
        RoomTls.PairWorldCadence source=new RoomTls.PairWorldCadence();
        long startNs=1_000_123_456L;
        ok(!source.sourceGapNs(t,null,startNs,startNs+350_000_001L));
        ok(!source.sourceGapNs(t,prior,startNs,startNs-1));
        ok(!source.sourceGapNs(t,prior,startNs,startNs+350_000_000L));
        // Both endpoints truncate to the same 350ms delta as the previous case.
        ok(source.sourceGapNs(t,prior,startNs,startNs+350_000_001L));
        ok(!source.sourceGapNs(t,prior,startNs,startNs+351_000_000L));
        long firstNs=startNs+350_000_001L;
        ok(!source.sourceGapNs(t,prior,firstNs,firstNs+1_999_999_999L));
        ok(!cadence.gap(t,prior,1351,3350));
        ok(!cadence.gap(t,prior,3001,3351));
        ok(!source.sourceGapNs(t,prior,firstNs+1_650_000_000L,firstNs+2_000_000_000L));
        for(int i=1;i<360;i++){
            long ms=1351+2000L*i,ns=firstNs+2_000_000_000L*i;
            ok(cadence.gap(t,prior,ms-351,ms));
            ok(source.sourceGapNs(t,prior,ns-350_000_001L,ns));
        }
        var next=new RoomStoryWire.Ticket(t.session(),t.token,t.rosterRevision,
            t.mission,t.stage,t.sceneEpoch+1,t.participants);
        ok(!cadence.gap(next,prior,800000,800351));
        ok(!cadence.gap(t,prior,800000,800351));
        ok(!source.sourceGapNs(t,prior,firstNs,firstNs+800_000_000_000L));
        ok(cadence.gap(next,sample(next,1,0,110,true),800000,800351));
        RoomSession.PairPoseTrace trace=new RoomSession.PairPoseTrace();
        ok(trace.guestGap(t,77,0,null)==null);
        ok(trace.observe(t,77,sample(t,1,0,110,false))==0);
        ok(!trace.reportExpiry(t,78,0));
        ok(trace.reportExpiry(t,77,0));
        ok(!trace.reportExpiry(t,77,-1)&&!trace.reportExpiry(t,77,1_999_999_999L));
        for(int i=1;i<360;i++)ok(trace.reportExpiry(t,77,i*2_000_000_000L));
        ok(!trace.reportExpiry(t,77,720_000_000_000L));
        ok(trace.guestGap(t,78,0,null)==null);
        ok("PAIR_GUEST_WORLD_UNAVAILABLE".equals(trace.guestGap(t,77,0,null)));
        ok(trace.guestGap(t,77,0,null)==null);
        ok("PAIR_GUEST_WORLD_LOST_DURING_PACK".equals(trace.guestGap(t,77,1,null)));
        ok(trace.guestGap(t,77,1,sample(t,1,0,110,true))==null);
        ok("PAIR_GUEST_WORLD_ADVANCED_DURING_PACK".equals(trace.guestGap(t,77,1,sample(t,2,0,25,true))));
        ok(trace.observe(t,77,sample(t,2,0,25,true))==1);
        ok(trace.observe(t,77,sample(t,2,99,25,true))==0);
        ok(trace.observe(t,77,sample(t,3,-10,27,true))==(2|4));
        ok(trace.observe(t,77,sample(t,4,-20,27,true))==0);
        ok(trace.observe(t,77,sample(t,6,-20,60,true))==0);
        ok(trace.observe(t,77,sample(t,7,-20,80,false))==0);
        ok(trace.observe(t,77,sample(t,8,-20,90,true))==0);
        ok(trace.observe(t,77,sample(t,9,-17,105,true))==0);
        ok(trace.observe(t,77,sample(t,10,-17,115,true))==8);
        ok(trace.observe(t,78,sample(t,11,100,100,true))==1);
        ok("PAIR_GUEST_WORLD_UNAVAILABLE".equals(trace.guestGap(t,78,0,null)));
        ok(trace.reportExpiry(t,78,0));
        ok(trace.observe(t,79,facing(t,1,0,199,0,18000,true))==2);
        ok(trace.observe(t,79,facing(t,2,0,200,0,18000,false))==0);
        // Losing the motion baseline must not let an older or repeated
        // publication seed heading or report a four-metre separation.
        ok(trace.observe(t,79,facing(t,1,0,400,0,18000,true))==0);
        ok(trace.observe(t,79,facing(t,2,0,400,0,18000,true))==0);
        ok(trace.observe(t,79,facing(t,3,0,200,3001,0,true))==16);
        ok(trace.observe(t,79,facing(t,4,0,200,2999,0,true))==32);
        ok(trace.observe(t,79,facing(t,5,0,200,9000,-18000,true))==(64|512|1024|2048));
        ok(trace.observe(t,79,facing(t,5,0,200,0,18000,true))==0);
        ok(trace.observe(t,79,facing(t,6,0,200,0,18000,true))==128);
        ok(trace.observe(t,79,facing(t,7,0,200,0,-18000,true))==0);
        ok(trace.observe(t,80,facing(t,8,200,0,9000,-9000,true))==(2|128));
        ok(trace.observe(t,81,facing(t,9,-200,0,-9000,9000,true))==(2|128));
        ok(trace.observe(t,82,facing(t,10,0,399,0,17999,true))==(2|128));
        ok(trace.observe(t,82,facing(t,11,0,400,0,-17999,true))==256);
        ok(trace.observe(t,82,facing(t,12,0,400,0,-15001,true))==512);
        ok(trace.observe(t,82,facing(t,13,0,400,0,-9001,true))==(32|1024));
        ok(trace.observe(t,82,facing(t,14,0,400,0,-3001,false))==0);
        ok(trace.observe(t,82,facing(t,13,0,400,0,-3001,true))==0);
        ok(trace.observe(t,82,facing(t,14,0,400,0,-3001,true))==0);
        ok(trace.observe(t,82,facing(t,15,0,400,0,-3001,true))==2048);
        ok(trace.observe(t,82,null)==0);
        ok(trace.observe(t,82,sample(t,1,0,25,true))==0);
        ok(trace.observe(t,83,facing(t,16,0,400,0,0,true))==(2|32|256));
        ok(trace.observe(t,84,sample(t,1,0,25,true))==1);
        ok(trace.observe(next,84,sample(next,1,0,25,true))==1);
    }
    public static void main(String[]args)throws Exception{
        SSLContext tls=TlsRoomTest.host(Paths.get(args[0]));
        byte[] fingerprint=TlsRoomTest.fingerprint(Paths.get(args[0]));
        RoomSession.IdentitySource identity=()->
            new RoomSession.HostIdentity(tls,fingerprint);
        try(RoomSession host=RoomSession.create();
            RoomSession guest=RoomSession.create()){
            host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,
                "Phone host","FIRST STAGE");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            ok(!host.requestTwoPhoneFirstStageFromLobby()); // no second player
            RoomSession.Status hs=host.snapshot();
            guest.join("127.0.0.1:"+hs.port,hs.fingerprint,"Phone 2");
            until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                host.snapshot().roster.players.size()==2&&
                guest.snapshot().roster.players.size()==2);
            ok(host.requestTwoPhoneFirstStageFromLobby()); // UI thread
            ok(!host.requestTwoPhoneFirstStageFromLobby()); // no second START
            RoomStoryWire.Ticket first=host.storyStatus().ticket;
            checkPairTrace(first);
            ok(first!=null&&first.mission==0&&first.stage==1&&
                first.participants==3&&first.sceneEpoch==1);
            until(()->{
                RoomStoryWire.Ticket t=guest.storyStatus().ticket;
                return t!=null&&t.same(first);
            });
            ok(!host.storyStatus().committed&&!guest.storyStatus().committed);
            int[] autoHost=host.firstStageAutoMenuPlanFromOriginalFrontend();
            int[] autoGuest=guest.firstStageAutoMenuPlanFromOriginalFrontend();
            ok(autoHost[0]==first.sceneEpoch&&autoHost[1]==0&&
               autoHost[2]==1&&autoHost[6]==1&&autoHost[7]==3);
            ok(autoGuest[0]==first.sceneEpoch&&autoGuest[1]==0&&
               autoGuest[2]==1&&autoGuest[6]==2&&autoGuest[7]==3);
            int[] guestPlan=guest.guestPreparedStoryFromOriginalFrontend();
            ok(guestPlan.length==8&&guestPlan[0]==1&&guestPlan[1]==0&&
               guestPlan[2]==1&&guestPlan[6]==2&&guestPlan[7]==3);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
            // No game source means NO READY, NO COMMIT, NO remote NPC rendering.
            ok(host.attestOriginalRunningSceneFromGameThread(10,0,1,0,0,0,0,0)==0);
            ok(guest.attestOriginalRunningSceneFromGameThread(
                20,0,1,first.sceneEpoch,(int)first.rosterRevision,
                (int)(first.token>>>32),(int)first.token,2)==0);
            // If owner actually starts another mission, pending first-stage
            // request must ABORT, not silently label wrong game as ready.
            ok(host.observeOriginalStageIdentityFromGameThread(10,1,0));
            until(()->host.storyStatus().ticket==null&&
                guest.storyStatus().ticket==null);
            ok(host.requestTwoPhoneFirstStageFromLobby()==false);
            // Restart the room so original stage proof begins fresh.
            host.stop();guest.stop();
        }
        try(RoomSession host=RoomSession.create();
            RoomSession guest=RoomSession.create()){
            host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,
                "Host","FIRST STAGE");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            RoomSession.Status hs=host.snapshot();
            guest.join("127.0.0.1:"+hs.port,hs.fingerprint,"Second");
            until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                host.snapshot().roster.players.size()==2);
            ok(host.requestTwoPhoneFirstStageFromLobby());
            RoomStoryWire.Ticket t=host.storyStatus().ticket;
            until(()->guest.storyStatus().ticket!=null);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
            // Simulated genuine native original scene callbacks. Real engine
            // does not auto-launch from the Android UI yet.
            ok(host.observeOriginalStageIdentityFromGameThread(77,0,1));
            // First original loading episode now MUST preserve initial TLS
            // ticket; previous stage=0 incorrectly ABORTED and re-PREPARED.
            ok(host.storyStatus().ticket!=null&&host.storyStatus().ticket.same(t));
            ok(guest.storyStatus().ticket!=null&&guest.storyStatus().ticket.same(t));
            ok(host.attestOriginalRunningSceneFromGameThread(77,0,1,0,0,0,0,0)==1);
            ok(!host.storyStatus().committed);
            ok(guest.observeOriginalStageIdentityFromGameThread(91,0,1));
            ok(guest.storyStatus().ticket!=null&&guest.storyStatus().ticket.same(t));
            ok(guest.attestOriginalRunningSceneFromGameThread(
                91,0,1,t.sceneEpoch,(int)t.rosterRevision,
                (int)(t.token>>>32),(int)t.token,2)==2);
            until(()->host.storyStatus().committed&&guest.storyStatus().committed);
            // An admitted local eye is not itself a current source-stage
            // publication. Cached READY/COMMIT are still the old episode.
            ok(host.observeOriginalEyeFromGameThread(
                1300,1400,1500,9999,14000,11000,-7500,0,-1,-1));
            ok(host.localCameraEyeFromGameThread()!=null);
            ok(host.otherHumanPresentationFromGameThread().length==16);
            ok(host.observeOriginalEyeFromGameThread(
                1300,1400,1500,9999,14000,11000,-7500,78,0,1));
            ok(host.otherHumanPresentationFromGameThread().length==16);
            ok(host.observeOriginalEyeFromGameThread(
                1300,1400,1500,9000,14000,11000,-7500,77,0,1));
            until(()->guest.readHostWorldFromGameThread()!=null);
            ok(guest.readHostWorldFromGameThread().tick==1);
            ok(guest.readHostWorldFromGameThread().avatars.get(0).yawCentiDeg==-7500);
            int[] hostOther=host.otherHumanBodySourceFromGameThread();
            int[] guestOther=guest.otherHumanBodySourceFromGameThread();
            ok(hostOther.length==10&&hostOther[0]==t.sceneEpoch&&
               hostOther[3]==1&&hostOther[4]==2&&
               hostOther[2]>0&&hostOther[5]>9000);
            ok(guestOther.length==10&&guestOther[0]==t.sceneEpoch&&
               guestOther[3]==2&&guestOther[4]==1&&
               guestOther[5]==9000&&guestOther[6]==14000&&
               guestOther[7]==11000);
            RoomWorldSnapshotWire.Snapshot values=guest.readHostWorldFromGameThread();
            ok(values.avatars.size()==2&&values.avatars.get(0).playerId==1&&
               values.avatars.get(1).playerId==2);
            // Ordinary independent movement of both roles, before sending
            // additional human input. Eye coordinates are deliberately
            // distinct from feet; the host-owned pose must use body samples.
            RoomWorldSnapshotWire.Avatar seed=values.avatars.get(1);
            final int hostX=values.avatars.get(0).xCm+120;
            ok(host.observeOriginalEyeFromGameThread(
                1300,1400,1500,hostX,14000,11000,2500,77,0,1));
            final int[] hostMovedTick={0};
            until(()->{
                RoomWorldSnapshotWire.Snapshot w=guest.readHostWorldFromGameThread();
                if(w==null||w.tick<=values.tick)return false;
                ok(w.matches(t)&&w.avatars.size()==2);
                RoomWorldSnapshotWire.Avatar h=w.avatars.get(0),g=w.avatars.get(1);
                ok(h.playerId==1&&h.xCm==hostX&&h.yCm==14000&&
                   h.zCm==11000&&h.yawCentiDeg==2500);
                ok(g.playerId==2&&g.xCm==seed.xCm&&g.yCm==seed.yCm&&
                   g.zCm==seed.zCm);
                checkOtherPose(host,t,77,1,g);
                checkOtherPose(guest,t,91,2,h);
                hostMovedTick[0]=w.tick;
                return true;
            });
            checkFinalGap(guest,t,hostMovedTick[0]);
            // A normal guest body step within the existing first-source
            // reconciliation bound must change only the guest's visual pose.
            final int guestZ=seed.zCm+40;
            // A different native episode arrives BEFORE the stage refresh.
            // It must not enter the old COMMITTED ticket's feet stream.
            ok(guest.observeOriginalEyeFromGameThread(
                1600,1700,1800,seed.xCm+5000,seed.yCm,seed.zCm,0,92,0,1));
            ok(guest.localCameraEyeFromGameThread()!=null);
            // Give the actual TLS writer/reader opportunities to deliver any
            // erroneously queued sample while the host keeps publishing.
            long checkUntil=System.nanoTime()+150000000L;
            do{
                ok(host.observeOriginalEyeFromGameThread(
                    1300,1400,1500,hostX,14000,11000,2500,77,0,1));
                int[] hostFrame=host.otherHumanPresentationFromGameThread();
                ok(hostFrame.length==22&&hostFrame[17]==seed.xCm&&
                   hostFrame[18]==seed.yCm&&hostFrame[19]==seed.zCm);
                Thread.sleep(10);
            }while(System.nanoTime()<checkUntil);
            ok(guest.storyStatus().committed);
            ok(guest.observeOriginalEyeFromGameThread(
                1600,1700,1800,seed.xCm,seed.yCm,guestZ,0,91,0,1));
            // Stop publishing once the host accepts the step. A further
            // publication can otherwise supersede the guest's selected
            // tick during the final presentation check.
            final int[] guestMovedTick={0};
            until(()->{
                ok(host.observeOriginalEyeFromGameThread(
                    1300,1400,1500,hostX,14000,11000,2500,77,0,1));
                int[] frame=host.otherHumanPresentationFromGameThread();
                ok(frame.length==22&&frame[10]>hostMovedTick[0]&&frame[16]==2);
                if(frame[19]==seed.zCm)return false;
                ok(frame[19]==guestZ);
                guestMovedTick[0]=frame[10];
                return true;
            });
            until(()->{
                RoomWorldSnapshotWire.Snapshot w=guest.readHostWorldFromGameThread();
                if(w==null||w.tick<guestMovedTick[0])return false;
                ok(w.tick==guestMovedTick[0]);
                ok(w.matches(t)&&w.avatars.size()==2);
                RoomWorldSnapshotWire.Avatar h=w.avatars.get(0),g=w.avatars.get(1);
                ok(h.playerId==1&&h.xCm==hostX&&h.yCm==14000&&
                   h.zCm==11000&&h.yawCentiDeg==2500);
                ok(g.playerId==2&&g.xCm==seed.xCm&&g.yCm==seed.yCm&&g.zCm==guestZ);
                checkOtherPose(host,t,77,1,g);
                checkOtherPose(guest,t,91,2,h);
                return true;
            });
            System.out.println("ORIGINAL_EYE_PUBLICATION_EPISODE_SCOPE_PASS: unqualified or changed source cannot publish on cached COMMIT; SYNTHETIC SOURCE ONLY");
            System.out.println("TWO_ROLE_INDEPENDENT_BODY_MOTION_PASS: host moves then guest moves, opposite presentation values; SYNTHETIC SOURCE ONLY");
            ok(guest.offerHumanInputFromGameThread(
                1,1000,0,0,false,false));
            until(()->!host.drainHumanInputsFromGameThread().isEmpty());
            ok(host.cancelStoryFromGameThread());
            until(()->guest.storyStatus().ticket==null);
            ok(guest.readHostWorldFromGameThread()==null);
            ok(host.otherHumanBodySourceFromGameThread()[0]==0);
            ok(guest.otherHumanBodySourceFromGameThread()[0]==0);
        }
        // Exercise lobby START separately from source-issued PREPARE.
        // Both an initial source observation and a same-episode refresh
        // must associate the exact ticket without making the host READY.
        for(boolean observedBeforeStart:new boolean[]{false,true}){
            try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
                host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,
                    "Unload host","FIRST STAGE");
                until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
                RoomSession.Status hs=host.snapshot();
                guest.join("127.0.0.1:"+hs.port,hs.fingerprint,"Unload guest");
                until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                    host.snapshot().roster.players.size()==2);
                ok(host.bindStoryGameThread());
                if(observedBeforeStart)
                    ok(host.observeOriginalStageIdentityFromGameThread(51,0,1));
                ok(host.requestTwoPhoneFirstStageFromLobby());
                RoomStoryWire.Ticket first=host.storyStatus().ticket;
                ok(first!=null);
                until(()->first.same(guest.storyStatus().ticket));
                int guestId=guest.snapshot().roster.self;
                // START alone, or an observation predating START, is not
                // enough to assign the ticket to a new source episode.
                ok(!host.retireOriginalSceneUnloadFromGameThread(51,0,1));
                ok(host.observeOriginalStageIdentityFromGameThread(51,0,1)!=observedBeforeStart);
                ok(first.same(host.storyStatus().ticket)&&host.storyStatus().readyMask==0);
                ok(!host.retireOriginalSceneUnloadFromGameThread(51,0,2));
                if(observedBeforeStart){
                    // The exact captured START cannot authorize withdrawal
                    // of a different raw ticket with the same numeric stage.
                    ok(host.cancelStoryFromGameThread());
                    until(()->guest.storyStatus().ticket==null);
                    RoomStoryWire.Ticket replacement=host.prepareStoryFromGameThread(
                        0,1,first.sceneEpoch);
                    ok(!replacement.same(first));
                    until(()->replacement.same(guest.storyStatus().ticket));
                    ok(!host.observeOriginalStageIdentityFromGameThread(51,0,1));
                    ok(!host.retireOriginalSceneUnloadFromGameThread(51,0,1));
                    ok(replacement.same(host.storyStatus().ticket));
                    ok(host.cancelStoryFromGameThread());
                    until(()->guest.storyStatus().ticket==null);
                }
                ok(host.retireOriginalSceneUnloadFromGameThread(51,0,1));
                until(()->guest.storyStatus().ticket==null);
                ok(!host.observeOriginalStageIdentityFromGameThread(51,0,1));
                ok(!host.prepareObservedHostStageFromGameThread());
                ok(host.snapshot().phase==RoomSession.Phase.HOSTING&&
                    guest.snapshot().phase==RoomSession.Phase.JOINED&&
                    guest.snapshot().roster.self==guestId&&
                    host.snapshot().roster.players.size()==2);
            }
        }
        System.out.println("HOST_LOBBY_FIRST_STAGE_SOURCE_UNLOAD_TLS_PASS exact lobby START bound by subsequent original source before READY, unload retires only that ticket, same room; synthetic only");
        // Explicit withdrawal of START must remain effective even when
        // the first matched source arrived only AFTER START was sent.
        for(boolean sourceBeforeStart:new boolean[]{false,true}){
            try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
                host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,
                    "Withdraw host","FIRST STAGE");
                until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
                RoomSession.Status hs=host.snapshot();
                guest.join("127.0.0.1:"+hs.port,hs.fingerprint,"Withdraw guest");
                until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                    host.snapshot().roster.players.size()==2&&guest.snapshot().roster.players.size()==2);
                ok(host.bindStoryGameThread());
                if(sourceBeforeStart)ok(host.observeOriginalStageIdentityFromGameThread(51,0,1));
                ok(host.requestTwoPhoneFirstStageFromLobby());
                RoomStoryWire.Ticket first=host.storyStatus().ticket;
                ok(first!=null);
                until(()->first.same(guest.storyStatus().ticket));
                ok(host.observeOriginalStageIdentityFromGameThread(51,0,1)!=sourceBeforeStart);
                ok(first.same(host.storyStatus().ticket)&&host.storyStatus().readyMask==0);
                ok(host.cancelPendingStoryFromLobby(first));
                until(()->guest.storyStatus().ticket==null);
                for(int i=0;i<3;++i){
                    ok(!host.observeOriginalStageIdentityFromGameThread(51,0,1));
                    ok(!host.prepareObservedHostStageFromGameThread());
                    ok(host.storyStatus().ticket==null);
                }
                ok(host.firstStageStartStatusFromLobby()==RoomSession.FirstStageStartStatus.AVAILABLE);
                ok(host.requestTwoPhoneFirstStageFromLobby());
                RoomStoryWire.Ticket second=host.storyStatus().ticket;
                ok(second!=null&&second.sceneEpoch==first.sceneEpoch+1&&
                    second.rosterRevision==first.rosterRevision&&!second.same(first));
                until(()->second.same(guest.storyStatus().ticket));
                ok(!host.observeOriginalStageIdentityFromGameThread(51,0,1));
                ok(host.storyStatus().readyMask==0&&!host.storyStatus().committed);
                ok(host.cancelPendingStoryFromLobby(second));
                until(()->guest.storyStatus().ticket==null);
                ok(!host.prepareObservedHostStageFromGameThread());
                // A genuinely different source is still allowed its ordinary
                // automatic PREPARE, with the next epoch and unchanged roster.
                ok(host.observeOriginalStageIdentityFromGameThread(52,1,0));
                ok(host.prepareObservedHostStageFromGameThread());
                RoomStoryWire.Ticket next=host.storyStatus().ticket;
                ok(next!=null&&next.sceneEpoch==second.sceneEpoch+1&&
                    next.rosterRevision==first.rosterRevision&&next.mission==1&&next.stage==0);
                until(()->next.same(guest.storyStatus().ticket));
                ok(host.storyStatus().readyMask==0&&!host.storyStatus().committed);
                ok(guest.snapshot().phase==RoomSession.Phase.JOINED);
            }
        }
        System.out.println("HOST_MATCHED_FIRST_STAGE_WITHDRAWAL_NO_REOFFER_TLS_PASS before/after source START, explicit withdrawal blocks same-episode auto-offer, explicit restart and next mission remain eligible; synthetic only");
        System.out.println("TWO_PHONE_FIRST_STAGE_START_REAL_TLS_PASS: UI-start PREPARE, two device original-source synthetic READY/COMMIT, host two poses, guest input, ABORT; NO AUTO LAUNCH, NO VISIBLE BOTS");
    }
}
