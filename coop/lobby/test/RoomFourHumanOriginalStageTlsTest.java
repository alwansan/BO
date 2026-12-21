// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicBoolean;
import javax.net.ssl.SSLContext;

/**
 * FOUR humans; genuine encrypted TLS sockets; SYNTHETIC original game-thread
 * source evidence injected by the JVM TEST only. Verifies the exact
 * RoomSession facade now used by original Android stage witnesses; no
 * BLACK XBE engine, shared NPC AI, renderer or game memory writes in JVM.
 */
public final class RoomFourHumanOriginalStageTlsTest {
    private RoomFourHumanOriginalStageTlsTest(){}
    private interface Condition{boolean valid()throws Exception;}
    private static void ok(boolean v){if(!v)throw new AssertionError("Four-human original-stage TLS invariant");}
    private static void until(Condition c)throws Exception{
        long cutoff=System.nanoTime()+TimeUnit.SECONDS.toNanos(10);
        while(!c.valid()){
            if(System.nanoTime()>cutoff)throw new AssertionError("Four-human original-stage timeout");
            Thread.sleep(15);
        }
    }
    private static int attest(RoomSession guest,int nativeEpisode,int slot,
                              RoomStoryWire.Ticket t){
        return guest.attestOriginalRunningSceneFromGameThread(nativeEpisode,
            t.mission,t.stage,t.sceneEpoch,(int)t.rosterRevision,
            (int)(t.token>>>32),(int)t.token,slot);
    }
    private static boolean scopedInput(RoomSession guest,RoomStoryWire.Ticket t,
            int episode,int slot,int seq,int x,int y,int yaw,boolean fire,boolean jump)throws Exception{
        return guest.offerScopedOriginalGuestInputFromGameThread(t,episode,t.mission,t.stage,
            t.sceneEpoch,(int)t.rosterRevision,t.token,slot,t.participants,
            seq,x,y,yaw,0,0,fire,jump);
    }
    private static boolean nextScopedInput(RoomSession guest,RoomStoryWire.Ticket t,
            int episode,int slot,int x,boolean fire)throws Exception{
        return guest.offerNextScopedOriginalGuestInputFromGameThread(t,episode,t.mission,t.stage,
            t.sceneEpoch,(int)t.rosterRevision,t.token,slot,t.participants,
            x,0,0,0,0,fire,false,System.nanoTime(),0);
    }
    // Fault injection only: reject the candidate in the real TLS client's
    // queue without fabricating an input or changing the source attestation.
    private static void rejectGuestPadProducer(RoomSession guest,RoomStoryWire.Ticket t,
            int episode)throws Exception{
        java.lang.reflect.Field clientField=RoomSession.class.getDeclaredField("client");
        java.lang.reflect.Field seq=RoomSession.class.getDeclaredField("localPadTransportSequence");
        java.lang.reflect.Field ticket=RoomSession.class.getDeclaredField("localPadTransportTicket");
        java.lang.reflect.Field lifecycle=RoomTls.Client.class.getDeclaredField("lifecycle");
        java.lang.reflect.Field floor=RoomTls.Client.class.getDeclaredField("lastQueuedInputSequence");
        for(java.lang.reflect.Field f:new java.lang.reflect.Field[]{clientField,seq,ticket,lifecycle,floor})
            f.setAccessible(true);
        final Object client=clientField.get(guest),guard=lifecycle.get(client);
        ok(seq.getInt(guest)==0&&ticket.get(guest)==null);
        ok(!nextScopedInput(guest,t,episode+1,2,1000,true));
        ok(!nextScopedInput(guest,t,episode,3,1000,true));
        ok(!guest.offerNextScopedOriginalGuestInputFromGameThread(t,episode,t.mission,t.stage,
            t.sceneEpoch,(int)t.rosterRevision,t.token,2,t.participants,
            1000,0,0,0,0,true,false,System.nanoTime(),251));
        AtomicBoolean denied=new AtomicBoolean();
        Thread foreign=new Thread(()->{
            try{denied.set(!nextScopedInput(guest,t,episode,2,1000,true));}
            catch(Exception error){denied.set(false);}
        });
        foreign.start();foreign.join();ok(denied.get());
        synchronized(guard){ok(floor.getInt(client)==0);floor.setInt(client,1);}
        try{
            for(int i=0;i<2;i++){
                ok(!nextScopedInput(guest,t,episode,2,1000,true));
                ok(seq.getInt(guest)==0&&ticket.get(guest)==null);
                synchronized(guard){ok(floor.getInt(client)==1);}
            }
        }finally{synchronized(guard){floor.setInt(client,0);}}
        ok(guest.storyStatus().committed&&t.same(guest.storyStatus().ticket));
    }
    private static boolean allStory(RoomSession[] guests,RoomStoryWire.Ticket t){
        for(RoomSession g:guests){
            RoomStoryWire.Ticket current=g.storyStatus().ticket;
            if(current==null||!current.same(t))return false;
        }
        return true;
    }
    private static boolean allCommitted(RoomSession host,RoomSession[] guests){
        if(!host.storyStatus().committed)return false;
        for(RoomSession g:guests)if(!g.storyStatus().committed)return false;
        return true;
    }
    private static void hostInputEnvelope(RoomSession host,RoomStoryWire.Ticket ticket,int episode){
        int[] prefix=host.originalHostInputEnvelopeFromGameThread(ticket);
        ok(prefix!=null&&prefix.length==11&&prefix[0]==episode&&
            prefix[1]==ticket.mission&&prefix[2]==ticket.stage&&
            prefix[3]==(int)ticket.rosterRevision&&prefix[4]==(int)(ticket.token>>>32)&&
            prefix[5]==(int)ticket.token&&prefix[6]==ticket.participants);
        java.nio.ByteBuffer session=java.nio.ByteBuffer.wrap(ticket.session());
        for(int i=7;i<11;i++)ok(prefix[i]==session.getInt());
    }
    private static void presentation(RoomSession session,RoomStoryWire.Ticket ticket,
                                     int episode,int slot){
        int[] frame=session.otherHumanPresentationFromGameThread();
        ok(frame.length==34&&frame[0]==2&&frame[1]==episode&&
           frame[2]==ticket.mission&&frame[3]==ticket.stage&&
           frame[4]==ticket.sceneEpoch&&frame[5]==(int)ticket.rosterRevision&&
           frame[6]==(int)(ticket.token>>>32)&&frame[7]==(int)ticket.token&&
           frame[8]==ticket.participants&&frame[9]==slot&&
           frame[10]>0&&frame[11]==3);
        byte[] id=ticket.session();
        for(int i=0;i<4;i++){
            int j=i*4;
            int word=((id[j]&255)<<24)|((id[j+1]&255)<<16)|
                     ((id[j+2]&255)<<8)|(id[j+3]&255);
            ok(frame[12+i]==word);
        }
        int[] poses=session.allOtherHumanBodiesFromGameThread();
        ok(poses.length==23);
        for(int i=0;i<3;i++){
            int expected=i+1<slot?i+1:i+2;
            ok(frame[16+i*6]==expected&&poses[5+i*6]==expected);
        }
        for(int i=0;i<18;i++)
            ok((i%6==5?(frame[16+i]&3):frame[16+i])==poses[5+i]);
        frame[0]=0;frame[16]=99; // caller cannot mutate retained source values
        ok(session.otherHumanPresentationFromGameThread()[0]==2);
    }
    private static void namedPresentation(RoomSession session,int self,String[] names){
        int[] frame=session.namedOtherHumanPresentationFromGameThread();
        ok(frame.length==133&&frame[0]==3&&frame[9]==self&&frame[11]==3);
        for(int i=0;i<3;i++){
            int slot=frame[16+i*6],at=34+i*33;
            ok(slot==(i+1<self?i+1:i+2));
            byte[] bytes=names[slot].getBytes(java.nio.charset.StandardCharsets.UTF_8);
            ok(frame[at]==bytes.length);
            for(int j=0;j<32;j++)ok(frame[at+1+j]==(j<bytes.length?(bytes[j]&255):0));
        }
        frame[35]=0;
        ok(session.namedOtherHumanPresentationFromGameThread()[35]!=0);
    }
    // Test-only impossible source timestamps on a real pending TLS ticket.
    // Neither local READY nor independent objective binding may be admitted.
    private static void rejectPreReadySourceAge(RoomSession session,
            RoomStoryWire.Ticket ticket,int episode,int slot)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        java.lang.reflect.Field binding=RoomSession.class.getDeclaredField("originalObjectiveBindingTicket");
        stamp.setAccessible(true);binding.setAccessible(true);
        long saved=stamp.getLong(session);
        byte[] records=new byte[RoomObjectiveChunks.RECORD_BYTES];records[0]=1;
        byte[][] ids={Arrays.copyOf(records,8)};
        ok(binding.get(session)==null&&!session.storyStatus().committed);
        try{
            for(long invalid:new long[]{System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                    System.nanoTime()-TimeUnit.SECONDS.toNanos(60),0}){
                stamp.setLong(session,invalid);
                if(slot!=1)ok(!session.bindOriginalObjectiveIdsFromGameThread(episode,ids));
                int result=slot==1?session.attestOriginalRunningSceneFromGameThread(
                    episode,ticket.mission,ticket.stage,0,0,0,0,0):
                    session.attestOriginalRunningSceneFromGameThread(
                        episode,ticket.mission,ticket.stage,ticket.sceneEpoch,(int)ticket.rosterRevision,
                        (int)(ticket.token>>>32),(int)ticket.token,slot,records);
                ok(result==0&&binding.get(session)==null);
                RoomSession.StoryStatus state=session.storyStatus();
                ok(ticket.same(state.ticket)&&!state.committed&&
                   !state.guestReadyQueued&&!state.guestLocalSourceConfirmed);
                if(slot==1)ok(state.readyMask==0);
            }
        }finally{stamp.setLong(session,saved);}
        // The same original observation and ticket, not a replacement or
        // a network reset, may recover the independent objective binding.
        if(slot!=1)ok(session.bindOriginalObjectiveIdsFromGameThread(episode,ids));
    }
    // Fault-inject the source timestamp only in this JVM fixture, keeping
    // the genuine TLS ticket and canonical poses intact. A future source
    // stamp and an expired stamp must fail both presentation schemas.
    private static void rejectPresentationSourceAge(RoomSession session)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        stamp.setAccessible(true);
        long saved=stamp.getLong(session);
        try{
            for(long invalid:new long[]{System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                                       System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                stamp.setLong(session,invalid);
                ok(Arrays.equals(session.otherHumanPresentationFromGameThread(),new int[16]));
                ok(Arrays.equals(session.namedOtherHumanPresentationFromGameThread(),new int[16]));
                ok(Arrays.equals(session.allOtherHumanBodiesFromGameThread(),new int[5]));
                ok(session.storyStatus().committed);
            }
        }finally{stamp.setLong(session,saved);}
    }
    // Invoke the actual final publication guard on the already selected
    // tick. Inject age only after capturing that tick; no sleeps or new
    // TLS world publication, and no production test hook.
    private static void checkPresentationFinalWorld(RoomSession session,
            RoomStoryWire.Ticket ticket,boolean hosting)throws Exception{
        java.lang.reflect.Method guard=RoomSession.class.getDeclaredMethod(
            "originalOtherHumanWorldTickCurrentLocked",RoomStoryWire.Ticket.class,int.class,boolean.class);
        guard.setAccessible(true);
        java.lang.reflect.Field lock=RoomSession.class.getDeclaredField("lock");
        lock.setAccessible(true);
        synchronized(lock.get(session)){
            Object target=session;
            if(!hosting){
                java.lang.reflect.Field client=RoomSession.class.getDeclaredField("client");
                client.setAccessible(true);target=client.get(session);
            }
            java.lang.reflect.Field stamp=target.getClass().getDeclaredField(
                hosting?"publishedEyeWorldAtNs":"lastWorldSnapshotAt");
            stamp.setAccessible(true);
            int[] live=session.otherHumanPresentationFromGameThread();
            ok(live.length==34&&live[10]>0);
            int tick=live[10];
            long saved=stamp.getLong(target);
            long second=hosting?TimeUnit.SECONDS.toNanos(1):1000L;
            try{
                ok((Boolean)guard.invoke(session,ticket,tick,true));
                ok(!(Boolean)guard.invoke(session,ticket,tick+1,true));
                for(long invalid:new long[]{saved+60*second,saved-60*second}){
                    stamp.setLong(target,invalid);
                    ok(!(Boolean)guard.invoke(session,ticket,tick,true));
                    ok(Arrays.equals(session.otherHumanPresentationFromGameThread(),new int[16]));
                    ok(Arrays.equals(session.namedOtherHumanPresentationFromGameThread(),new int[16]));
                    ok(Arrays.equals(session.allOtherHumanBodiesFromGameThread(),new int[5]));
                    ok(session.storyStatus().committed);
                }
            }finally{stamp.setLong(target,saved);}
            ok((Boolean)guard.invoke(session,ticket,tick,true));
        }
    }
    // Exercise the production final guards on the actual immutable TLS
    // completions, with synthetic stamp/selection changes under lifecycle.
    // No network race timing, new production test hook or original engine.
    private static void checkCanonicalFinalSelection(RoomSession guest,
            RoomStoryWire.Ticket ticket)throws Exception{
        java.lang.reflect.Field lock=RoomSession.class.getDeclaredField("lock");
        java.lang.reflect.Field clientField=RoomSession.class.getDeclaredField("client");
        lock.setAccessible(true);clientField.setAccessible(true);
        synchronized(lock.get(guest)){
            RoomTls.Client client=(RoomTls.Client)clientField.get(guest);
            java.lang.reflect.Field lifecycle=RoomTls.Client.class.getDeclaredField("lifecycle");
            java.lang.reflect.Field world=RoomTls.Client.class.getDeclaredField("worldSnapshot");
            java.lang.reflect.Field npc=RoomTls.Client.class.getDeclaredField("npcWorld");
            java.lang.reflect.Field worldAt=RoomTls.Client.class.getDeclaredField("lastWorldSnapshotAt");
            java.lang.reflect.Field npcAt=RoomTls.Client.class.getDeclaredField("lastNpcAt");
            for(java.lang.reflect.Field f:new java.lang.reflect.Field[]{lifecycle,world,npc,worldAt,npcAt})
                f.setAccessible(true);
            synchronized(lifecycle.get(client)){
                RoomWorldSnapshotWire.Snapshot saved=(RoomWorldSnapshotWire.Snapshot)world.get(client);
                RoomNpcWorldWire.World savedNpc=(RoomNpcWorldWire.World)npc.get(client);
                long savedWorldAt=worldAt.getLong(client),savedNpcAt=npcAt.getLong(client);
                ok(saved!=null&&savedNpc!=null&&savedNpc.npcs.size()==1);
                // Use a controlled test stamp to avoid consuming the real
                // receive deadline while executing reflection assertions.
                long at=System.nanoTime()/1000000L;
                try{
                    worldAt.setLong(client,at);npcAt.setLong(client,at);
                    RoomTls.Client.WorldReceived humans=client.worldReceived(ticket);
                    RoomTls.Client.NpcReceived enemies=client.npcReceived(ticket);
                    ok(humans!=null&&enemies!=null);
                    ok(client.worldReceivedCurrent(ticket,humans)&&client.npcReceivedCurrent(ticket,enemies));
                    RoomWorldSnapshotWire.Snapshot newer=RoomWorldSnapshotWire.create(
                        ticket,saved.tick+1,saved.avatars);
                    RoomNpcWorldWire.World newerNpc=RoomNpcWorldWire.complete(
                        RoomNpcWorldWire.split(ticket,savedNpc.tick+1,savedNpc.npcs).get(0),null);
                    world.set(client,newer);npc.set(client,newerNpc);
                    ok(!client.worldReceivedCurrent(ticket,humans)&&!client.npcReceivedCurrent(ticket,enemies));
                    world.set(client,saved);npc.set(client,savedNpc);
                    for(long offset:new long[]{-1L,-60000L,60000L}){
                        worldAt.setLong(client,at+offset);npcAt.setLong(client,at+offset);
                        ok(!client.worldReceivedCurrent(ticket,humans)&&!client.npcReceivedCurrent(ticket,enemies));
                        if(offset!=-1L){
                            ok(!client.worldReceivedCurrent(ticket,new RoomTls.Client.WorldReceived(
                                saved,humans.remainingMs,at+offset)));
                            ok(!client.npcReceivedCurrent(ticket,new RoomTls.Client.NpcReceived(
                                savedNpc,enemies.remainingMs,at+offset)));
                        }
                    }
                    worldAt.setLong(client,at);npcAt.setLong(client,at);
                    world.set(client,null);npc.set(client,null);
                    ok(!client.worldReceivedCurrent(ticket,humans)&&!client.npcReceivedCurrent(ticket,enemies));
                    world.set(client,saved);npc.set(client,savedNpc);
                    ok(client.worldReceivedCurrent(ticket,humans)&&client.npcReceivedCurrent(ticket,enemies));
                }finally{
                    world.set(client,saved);npc.set(client,savedNpc);
                    worldAt.setLong(client,savedWorldAt);npcAt.setLong(client,savedNpcAt);
                }
                ok(guest.storyStatus().committed&&ticket.same(guest.storyStatus().ticket));
            }
        }
    }
    // Test only: keep the same committed TLS ticket, ready identity and
    // transport snapshot but remove the local stamp or retire its episode.
    // The production guest scope must reject all of these native channels.
    private static void rejectGuestMissingOrRetiredSource(RoomSession guest,
            RoomStoryWire.Ticket ticket,int episode,int slot)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        java.lang.reflect.Field retired=RoomSession.class.getDeclaredField("retiredOriginalSceneEpisode");
        java.lang.reflect.Field seq=RoomSession.class.getDeclaredField("localEyeTransportSeq");
        stamp.setAccessible(true);retired.setAccessible(true);seq.setAccessible(true);
        final long savedStamp=stamp.getLong(guest);
        final int savedRetired=retired.getInt(guest),savedSeq=seq.getInt(guest);
        ok(savedStamp!=0&&episode>savedRetired&&savedSeq==0);
        int[] live=guest.pollOriginalGuestHumanWorldFrameFromGameThread();
        ok(live.length==37&&live[0]==episode&&live[8]==ticket.sceneEpoch);
        Condition rejected=()->{
            ok(!scopedInput(guest,ticket,episode,slot,1,1000,0,1500,true,false));
            ok(guest.observeOriginalEyeFromGameThread(10,20,30,400,500,600,0,
                episode,ticket.mission,ticket.stage));
            ok(seq.getInt(guest)==savedSeq);
            ok(Arrays.equals(guest.pollOriginalGuestHumanWorldFrameFromGameThread(),new int[4]));
            RoomSession.StoryStatus story=guest.storyStatus();
            ok(story.committed&&ticket.same(story.ticket)&&!story.guestLocalSourceConfirmed);
            return true;
        };
        try{
            stamp.setLong(guest,0);
            ok(rejected.valid());
            stamp.setLong(guest,savedStamp);
            retired.setInt(guest,episode);
            ok(rejected.valid());
        }finally{
            stamp.setLong(guest,savedStamp);retired.setInt(guest,savedRetired);
        }
        live=guest.pollOriginalGuestHumanWorldFrameFromGameThread();
        ok(live.length==37&&live[0]==episode&&live[8]==ticket.sceneEpoch&&
           guest.storyStatus().guestLocalSourceConfirmed);
    }
    // The native signed epoch and host object publishers must share the
    // same independently attested episode and source age. The room stays
    // committed; only the test injects impossible local witness values.
    private static void rejectHostEpochAndObjectSource(RoomSession host,
            RoomStoryWire.Ticket ticket,int episode)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        java.lang.reflect.Field ready=RoomSession.class.getDeclaredField("originalRunningReadyEpisode");
        java.lang.reflect.Field retired=RoomSession.class.getDeclaredField("retiredOriginalSceneEpisode");
        stamp.setAccessible(true);ready.setAccessible(true);retired.setAccessible(true);
        long saved=stamp.getLong(host);
        int savedReady=ready.getInt(host),savedRetired=retired.getInt(host);
        ok(savedReady==episode&&host.hostCommittedOriginalSceneEpochFromGameThread()==ticket.sceneEpoch);
        int[] prop=host.captureOriginalHostPropTicketFromGameThread(episode,ticket.mission,ticket.stage);
        ok(prop.length==9);
        Condition rejected=()->{
            ok(host.hostCommittedOriginalSceneEpochFromGameThread()==0);
            ok(host.captureOriginalHostPropTicketFromGameThread(episode,ticket.mission,ticket.stage).length==0);
            ok(!host.offerOriginalHostObjectEventFromGameThread(episode,1,1,1001L,
                RoomObjectEventWire.DESTROYED,1));
            ok(host.storyStatus().committed&&ticket.same(host.storyStatus().ticket));
            return true;
        };
        try{
            for(long invalid:new long[]{0,System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                                        System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                stamp.setLong(host,invalid);
                ok(rejected.valid());
            }
            stamp.setLong(host,saved);
            ready.setInt(host,episode+1);
            ok(rejected.valid());
            ready.setInt(host,savedReady);
            retired.setInt(host,episode);
            ok(rejected.valid());
        }finally{
            stamp.setLong(host,saved);ready.setInt(host,savedReady);retired.setInt(host,savedRetired);
        }
        ok(host.hostCommittedOriginalSceneEpochFromGameThread()==ticket.sceneEpoch);
        ok(Arrays.equals(prop,host.captureOriginalHostPropTicketFromGameThread(
            episode,ticket.mission,ticket.stage)));
    }
    // Before the first host world publication, fault-inject local source
    // evidence only. The camera remains a local diagnostic, but neither
    // the world tick nor its accepted snapshot may be created or renewed.
    private static void rejectHostHumanWorldSource(RoomSession host,
            RoomStoryWire.Ticket ticket,int episode)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        java.lang.reflect.Field retired=RoomSession.class.getDeclaredField("retiredOriginalSceneEpisode");
        java.lang.reflect.Field tick=RoomSession.class.getDeclaredField("hostEyeWorldTick");
        java.lang.reflect.Field published=RoomSession.class.getDeclaredField("publishedEyeWorld");
        java.lang.reflect.Field publishedAt=RoomSession.class.getDeclaredField("publishedEyeWorldAtNs");
        for(java.lang.reflect.Field f:new java.lang.reflect.Field[]{stamp,retired,tick,published,publishedAt})
            f.setAccessible(true);
        final long savedStamp=stamp.getLong(host),savedPublishedAt=publishedAt.getLong(host);
        final int savedRetired=retired.getInt(host),savedTick=tick.getInt(host);
        final Object savedWorld=published.get(host);
        ok(savedTick==0&&savedWorld==null);
        Condition rejected=()->{
            ok(host.observeOriginalEyeFromGameThread(10,20,30,400,500,600,0,
                episode,ticket.mission,ticket.stage,3));
            ok(tick.getInt(host)==savedTick&&published.get(host)==savedWorld&&
               publishedAt.getLong(host)==savedPublishedAt);
            ok(host.storyStatus().committed&&ticket.same(host.storyStatus().ticket));
            return true;
        };
        try{
            for(long invalid:new long[]{0,System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                    System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                stamp.setLong(host,invalid);
                ok(rejected.valid());
            }
            stamp.setLong(host,savedStamp);
            retired.setInt(host,episode);
            ok(rejected.valid());
        }finally{
            stamp.setLong(host,savedStamp);retired.setInt(host,savedRetired);
        }
        ok(host.hostCommittedOriginalSceneEpochFromGameThread()==ticket.sceneEpoch);
    }
    // Exercise a rejection by the real server AFTER the local source
    // checks and pose preparation. Fault-inject only the server's existing
    // tick floor, without queuing a fabricated snapshot. Restore it before
    // allowing the first accepted publication on this exact ticket.
    private static void rejectHostHumanWorldQueueOffer(RoomSession host,
            RoomStoryWire.Ticket ticket,int episode)throws Exception{
        java.lang.reflect.Field serverField=RoomSession.class.getDeclaredField("host");
        java.lang.reflect.Field tick=RoomSession.class.getDeclaredField("hostEyeWorldTick");
        java.lang.reflect.Field published=RoomSession.class.getDeclaredField("publishedEyeWorld");
        java.lang.reflect.Field publishedAt=RoomSession.class.getDeclaredField("publishedEyeWorldAtNs");
        java.lang.reflect.Field serverLock=RoomTls.Server.class.getDeclaredField("lock");
        java.lang.reflect.Field floor=RoomTls.Server.class.getDeclaredField("lastWorldSnapshotTick");
        for(java.lang.reflect.Field f:new java.lang.reflect.Field[]{
                serverField,tick,published,publishedAt,serverLock,floor})f.setAccessible(true);
        final Object server=serverField.get(host),guard=serverLock.get(server);
        final int savedTick=tick.getInt(host);
        final long savedStamp=publishedAt.getLong(host);
        final Object savedWorld=published.get(host);
        ok(savedTick==0&&savedWorld==null);
        synchronized(guard){
            ok(floor.getInt(server)==0);
            floor.setInt(server,1);
        }
        try{
            // Same seed as the next legitimate first source publication.
            // Local diagnostics/kinematics may still observe the sample;
            // this test checks publication sequence and cache, not rollback.
            for(int i=0;i<2;i++){
                ok(host.observeOriginalEyeFromGameThread(
                    1200,1400,1700,10000,12000,14000,4500,episode,ticket.mission,ticket.stage));
                ok(tick.getInt(host)==savedTick&&published.get(host)==savedWorld&&
                   publishedAt.getLong(host)==savedStamp);
                ok(ticket.same(host.storyStatus().ticket)&&host.storyStatus().committed);
            }
        }finally{
            synchronized(guard){floor.setInt(server,0);}
        }
    }
    // Check the values delivered to the actual native presentation facade
    // for one viewpoint, not a snapshot manufactured by the test.
    private static boolean sameView(int[] frame,RoomWorldSnapshotWire.Snapshot world,
                                    int episode,int self,RoomStoryWire.Ticket ticket){
        if(frame.length!=34||world==null||world.tick!=frame[10])return false;
        ok(world.matches(ticket)&&world.avatars.size()==4);
        ok(frame[0]==2&&frame[1]==episode&&frame[2]==ticket.mission&&
           frame[3]==ticket.stage&&frame[4]==ticket.sceneEpoch&&
           frame[5]==(int)ticket.rosterRevision&&
           frame[6]==(int)(ticket.token>>>32)&&frame[7]==(int)ticket.token&&
           frame[8]==ticket.participants&&frame[9]==self&&frame[11]==3);
        byte[] session=ticket.session();
        for(int i=0;i<4;i++){
            int j=i*4;
            ok(frame[12+i]==((session[j]&255)<<24| (session[j+1]&255)<<16|
                            (session[j+2]&255)<<8| (session[j+3]&255)));
        }
        int at=16;
        for(RoomWorldSnapshotWire.Avatar a:world.avatars){
            if(a.playerId==self)continue;
            ok(frame[at]==a.playerId&&frame[at+1]==a.xCm&&
               frame[at+2]==a.yCm&&frame[at+3]==a.zCm&&
               frame[at+4]==a.yawCentiDeg&&frame[at+5]==a.presentationFlags());
            at+=6;
        }
        ok(at==frame.length);
        return true;
    }

    // Reject a fresh source at the real client queue boundary, not at
    // the earlier RoomSession source gate. Only the fixture changes the
    // existing client sequence floor; no fabricated frame is enqueued.
    private static void rejectGuestEyeQueueOffer(RoomSession guest,
            RoomStoryWire.Ticket ticket,int episode,int[] feet,int yaw)throws Exception{
        java.lang.reflect.Field clientField=RoomSession.class.getDeclaredField("client");
        java.lang.reflect.Field sequence=RoomSession.class.getDeclaredField("localEyeTransportSeq");
        java.lang.reflect.Field lifecycle=RoomTls.Client.class.getDeclaredField("lifecycle");
        java.lang.reflect.Field floor=RoomTls.Client.class.getDeclaredField("lastQueuedEyeSequence");
        for(java.lang.reflect.Field f:new java.lang.reflect.Field[]{
                clientField,sequence,lifecycle,floor})f.setAccessible(true);
        final Object client=clientField.get(guest),guard=lifecycle.get(client);
        final int saved=sequence.getInt(guest);
        synchronized(guard){
            ok(floor.getInt(client)==saved);
            floor.setInt(client,saved+1);
        }
        try{
            for(int i=0;i<2;i++){
                ok(guest.observeOriginalEyeFromGameThread(
                    -9000,4000,5000,feet[0],feet[1],feet[2],yaw,
                    episode,ticket.mission,ticket.stage));
                ok(sequence.getInt(guest)==saved);
                synchronized(guard){ok(floor.getInt(client)==saved+1);}
                ok(ticket.same(guest.storyStatus().ticket)&&guest.storyStatus().committed);
            }
        }finally{
            synchronized(guard){floor.setInt(client,saved);}
        }
    }

    private static void threeIndependentFeet(RoomSession host,RoomSession[] guests,
                    int[] slots,RoomStoryWire.Ticket ticket)throws Exception{
        // Finish any previous publication and use its actual retained values.
        ok(host.observeOriginalEyeFromGameThread(1200,1400,1700,10000,12000,14000,4500,90,2,0));
        int[] before=host.otherHumanPresentationFromGameThread();
        ok(before.length==34);
        int[][] expected=new int[5][3];
        int[] headings=new int[5];
        int[] sequences=new int[5];
        final int[] shifts={7,-9,11}; // separate axes; within even the 12cm base cap
        for(int i=0;i<guests.length;i++){
            int slot=slots[i],at=16+6*(slot-2);
            ok(before[at]==slot);
            for(int axis=0;axis<3;axis++)
                expected[slot][axis]=before[at+1+axis];
            expected[slot][i]+=shifts[i];
            headings[slot]=-1000-i;
            // Eye coordinates are deliberately different from the feet.
            // At >300ms guest sender eligibility is gone even though a
            // local camera diagnostic could still fit the 350ms budget.
            java.lang.reflect.Field eyeSeq=RoomSession.class.getDeclaredField("localEyeTransportSeq");
            eyeSeq.setAccessible(true);
            int beforeSeq=eyeSeq.getInt(guests[i]);
            guests[i].observeOriginalEyeFromGameThread(
                -3000-i,4000+i,5000+i,expected[slot][0],expected[slot][1],
                expected[slot][2],-1000-i,120+i,2,0,0,System.nanoTime(),310);
            ok(eyeSeq.getInt(guests[i])==beforeSeq);
            rejectGuestEyeQueueOffer(guests[i],ticket,120+i,expected[slot],headings[slot]);
            ok(eyeSeq.getInt(guests[i])==beforeSeq);
            ok(guests[i].observeOriginalEyeFromGameThread(
                -3000-i,4000+i,5000+i,expected[slot][0],expected[slot][1],
                expected[slot][2],-1000-i,120+i,2,0,0,System.nanoTime(),1));
            sequences[slot]=beforeSeq+1;
            ok(eyeSeq.getInt(guests[i])==sequences[slot]);
        }
        java.lang.reflect.Field serverField=RoomSession.class.getDeclaredField("host");
        serverField.setAccessible(true);
        RoomTls.Server server=(RoomTls.Server)serverField.get(host);
        Set<Integer> received=new HashSet<>();
        until(()->{
            for(RoomTls.Server.TrustedEye e:server.latestVerifiedCameraEyes()){
                int slot=e.playerSlot;
                if(slot<2||slot>4||e.camera.sequence!=sequences[slot])continue;
                ok(e.camera.matches(ticket)&&e.camera.bodyXcm==expected[slot][0]&&
                   e.camera.bodyYcm==expected[slot][1]&&e.camera.bodyZcm==expected[slot][2]&&
                   e.camera.yawCentiDeg==headings[slot]&&e.camera.xCm!=-9000);
                received.add(slot);
            }
            return received.size()==3;
        });
        until(()->{
            int[] published=host.otherHumanPresentationFromGameThread();
            boolean reached=published.length==34&&published[10]>before[10];
            for(int slot=2;slot<=4&&reached;slot++){
                int at=16+6*(slot-2);
                reached=published[at]==slot&&published[at+1]==expected[slot][0]&&
                    published[at+2]==expected[slot][1]&&published[at+3]==expected[slot][2]&&
                    published[at+4]==headings[slot];
            }
            if(!reached){
                // The latest-only TLS stream may skip intermediate ticks.
                // Stop publishing once all three source targets are present.
                ok(host.observeOriginalEyeFromGameThread(1200,1400,1700,10000,12000,14000,4500,90,2,0));
                return false;
            }
            for(int i=0;i<guests.length;i++){
                RoomWorldSnapshotWire.Snapshot w=guests[i].readHostWorldFromGameThread();
                if(w==null||w.tick!=published[10])return false;
                ok(w.matches(ticket)&&w.avatars.size()==4);
                for(int slot=1;slot<=4;slot++){
                    RoomWorldSnapshotWire.Avatar a=w.avatars.get(slot-1);
                    ok(a.playerId==slot);
                    if(slot==1)ok(a.xCm==10000&&a.yCm==12000&&a.zCm==14000&&
                                  a.yawCentiDeg==4500);
                    else ok(a.xCm==expected[slot][0]&&a.yCm==expected[slot][1]&&
                            a.zCm==expected[slot][2]&&a.yawCentiDeg==headings[slot]);
                }
                if(!sameView(published,w,90,1,ticket)||
                   !sameView(guests[i].otherHumanPresentationFromGameThread(),
                             w,120+i,slots[i],ticket))return false;
            }
            return true;
        });
        System.out.println("GUEST_EYE_ACCEPTED_SEQUENCE_TLS_PASS two client-floor rejections per guest preserve sequence; next accepted sequence received from all three authenticated guests and feet converge on four viewpoints; synthetic only");
        System.out.println("THREE_GUEST_SOURCE_HEADINGS_PASS: exact original pose heading for each guest on four viewpoints; SYNTHETIC SOURCE ONLY");
        System.out.println("THREE_GUEST_FEET_FOUR_VIEWPOINTS_PASS: independent XYZ feet through RoomSession and TLS; exact common tick, all four viewpoints exclude self; SYNTHETIC SOURCE ONLY");
            System.out.println("ORIGINAL_EYE_NATIVE_JAVA_BUDGET_PASS host preserves deducted capture stamp through publication; expired guest source does not consume sequence and fresh three-guest feet converge; synthetic only");
    }

    // Transport COMMIT alone is deliberately possible in a fixture. It
    // must not authorize the production original-host input facade.
    private static void checkTransportOnlyInput(RoomSession.IdentitySource source,InetAddress loop)
        throws Exception{
        try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
            host.startHost(source,loop,0,"Host","Transport only");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            RoomSession.Status endpoint=host.snapshot();
            guest.join("127.0.0.1:"+endpoint.port,endpoint.fingerprint,"Guest");
            until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                guest.snapshot().roster.players.size()==2&&host.snapshot().roster.players.size()==2);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
            RoomStoryWire.Ticket t=host.prepareStoryFromGameThread(0,1,1);
            until(()->t.same(guest.storyStatus().ticket));
            ok(!host.reportSceneLoadedFromGameThread(0,1,1));
            ok(guest.reportSceneLoadedFromGameThread(0,1,1));
            until(()->allCommitted(host,new RoomSession[]{guest}));
            ok(!host.originalHostInputScopeCurrentFromGameThread(t));
            ok(host.originalHostInputEnvelopeFromGameThread(t)==null);
            ok(guest.offerHumanInputFromGameThread(1,0,0,0,false,false));
            until(()->{
                ok(host.drainOriginalHostInputsFromGameThread(t)==null);
                for(RoomTls.Server.TrustedInput input:host.drainHumanInputsFromGameThread())
                    if(input.playerSlot==2&&input.value.sequence==1&&input.value.matches(t))return true;
                return false;
            });
            ok(host.storyStatus().committed&&guest.storyStatus().committed);
        }
        System.out.println("HOST_INPUT_TRANSPORT_ONLY_REJECTED_PASS raw COMMIT does not authorize original host intake; synthetic only");
    }
    // Ordinary newer local episode, without relying on an unload callback.
    // Hold the existing first-send diagnostic briefly so both latest motion
    // slots are genuinely pending. No fake input transport or socket write
    // from the original game thread is introduced.
    private static void checkNewEpisodeDiscardsPendingMotion(
            RoomSession.IdentitySource source,InetAddress loop)throws Exception{
        try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
            host.startHost(source,loop,0,"Host","New local episode");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            RoomSession.Status endpoint=host.snapshot();
            guest.join("127.0.0.1:"+endpoint.port,endpoint.fingerprint,"Guest");
            until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                guest.snapshot().roster.players.size()==2&&host.snapshot().roster.players.size()==2);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
            ok(host.requestTwoPhoneFirstStageFromLobby());
            RoomStoryWire.Ticket t=host.storyStatus().ticket;
            until(()->t.same(guest.storyStatus().ticket));
            ok(host.observeOriginalStageIdentityFromGameThread(10,0,1));
            ok(guest.observeOriginalStageIdentityFromGameThread(20,0,1));
            ok(host.attestOriginalRunningSceneFromGameThread(10,0,1,0,0,0,0,0)==1);
            ok(attest(guest,20,2,t)==2);
            until(()->allCommitted(host,new RoomSession[]{guest}));
            rejectGuestPadProducer(guest,t,20);
            CountDownLatch writerHeld=new CountDownLatch(1),releaseWriter=new CountDownLatch(1);
            AtomicBoolean inputDropped=new AtomicBoolean(),cameraDropped=new AtomicBoolean();
            AtomicBoolean holdFailed=new AtomicBoolean();
            guest.setReporter(code->{
                if("HUMAN_INPUT_TLS_FIRST_SENT".equals(code)){
                    writerHeld.countDown();
                    try{if(!releaseWriter.await(2,TimeUnit.SECONDS))holdFailed.set(true);}
                    catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
                }else if("ORIGINAL_GUEST_PENDING_INPUT_DISCARDED".equals(code))
                    inputDropped.set(true);
                else if("ORIGINAL_GUEST_PENDING_CAMERA_DISCARDED".equals(code))
                    cameraDropped.set(true);
            });
            try{
                ok(nextScopedInput(guest,t,20,2,0,false));
                ok(writerHeld.await(2,TimeUnit.SECONDS));
                java.lang.reflect.Field accepted=RoomSession.class.getDeclaredField("localPadTransportSequence");
                accepted.setAccessible(true);ok(accepted.getInt(guest)==1);
                guest.observeOriginalStageIdentityFromGameThread(20,0,1);
                ok(nextScopedInput(guest,t,20,2,1000,true));
                ok(accepted.getInt(guest)==2);
                ok(guest.observeOriginalEyeFromGameThread(10,20,30,40,50,60,0,20,0,1));
                ok(!inputDropped.get()&&!cameraDropped.get());
                ok(guest.observeOriginalStageIdentityFromGameThread(21,0,1));
                // No positive unload was supplied. Both removal markers
                // correspond to actual queue entries, not an empty clear.
                ok(inputDropped.get()&&cameraDropped.get()&&!holdFailed.get());
                ok(guest.storyStatus().committed&&t.same(guest.storyStatus().ticket)&&
                    !guest.storyStatus().guestLocalSourceConfirmed);
                ok(!nextScopedInput(guest,t,20,2,0,false));
                ok(!nextScopedInput(guest,t,21,2,0,false));
                ok(accepted.getInt(guest)==2);
                ok(host.storyStatus().committed&&t.same(host.storyStatus().ticket)&&
                    host.snapshot().roster.players.size()==2);
            }finally{
                releaseWriter.countDown();
                guest.setReporter(null);
            }
            ok(host.cancelStoryFromGameThread());
            until(()->guest.storyStatus().ticket==null);
            ok(host.observeOriginalStageIdentityFromGameThread(11,1,2));
            ok(host.prepareObservedHostStageFromGameThread());
            RoomStoryWire.Ticket next=host.storyStatus().ticket;
            ok(next!=null&&!next.same(t)&&next.rosterRevision==t.rosterRevision&&
                Arrays.equals(next.session(),t.session()));
            until(()->next.same(guest.storyStatus().ticket));
            ok(guest.observeOriginalStageIdentityFromGameThread(22,1,2));
            ok(host.attestOriginalRunningSceneFromGameThread(11,1,2,0,0,0,0,0)==1);
            ok(attest(guest,22,2,next)==2);
            until(()->allCommitted(host,new RoomSession[]{guest}));
            ok(!nextScopedInput(guest,t,20,2,1000,true));
            ok(nextScopedInput(guest,next,22,2,0,false));
            until(()->{
                java.util.List<RoomTls.Server.TrustedInput> drained=
                    host.drainOriginalHostInputsFromGameThread(next);
                ok(drained!=null);
                for(RoomTls.Server.TrustedInput input:drained)
                    if(input.playerSlot==2&&input.value.sequence==1&&input.value.matches(next))return true;
                return false;
            });
        }
        System.out.println("GUEST_PAD_PRODUCER_ACCEPTED_SEQUENCE_TLS_PASS invalid scope, foreign thread and client-floor rejections preserve first sequence; accepted queued controls and new ticket sequence 1; synthetic only");
        System.out.println("GUEST_NEW_EPISODE_PENDING_MOTION_DISCARDED_TLS_PASS two queued channels removed without unload, same room COMMIT retained, later ticket resumes; synthetic only");
    }
    // Occupy the existing single READY worker only AFTER its first real
    // send. The next READY remains queued until local source retirement.
    // No mock socket, game-thread I/O or arbitrary sleep is needed.
    private static void checkRetiredPendingReady(RoomSession.IdentitySource source,
            InetAddress loop,boolean positiveUnload)throws Exception{
        try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
            host.startHost(source,loop,0,"Host","Pending READY");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            RoomSession.Status endpoint=host.snapshot();
            guest.join("127.0.0.1:"+endpoint.port,endpoint.fingerprint,"Guest");
            until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                host.snapshot().roster.players.size()==2&&guest.snapshot().roster.players.size()==2);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
            CountDownLatch held=new CountDownLatch(1),release=new CountDownLatch(1),
                discarded=new CountDownLatch(1);
            AtomicBoolean firstSent=new AtomicBoolean(),holdFailed=new AtomicBoolean();
            java.util.concurrent.atomic.AtomicInteger sent=new java.util.concurrent.atomic.AtomicInteger();
            guest.setReporter(code->{
                if("STORY_GUEST_READY_SENT".equals(code)){
                    sent.incrementAndGet();
                    if(firstSent.compareAndSet(false,true)){
                        held.countDown();
                        try{if(!release.await(5,TimeUnit.SECONDS))holdFailed.set(true);}
                        catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
                    }
                }else if("STORY_GUEST_RETIRED_READY_NOT_SELECTED".equals(code))discarded.countDown();
            });
            try{
                ok(host.requestTwoPhoneFirstStageFromLobby());
                RoomStoryWire.Ticket first=host.storyStatus().ticket;
                until(()->first.same(guest.storyStatus().ticket));
                ok(host.observeOriginalStageIdentityFromGameThread(10,0,1));
                ok(guest.observeOriginalStageIdentityFromGameThread(20,0,1));
                ok(host.attestOriginalRunningSceneFromGameThread(10,0,1,0,0,0,0,0)==1);
                ok(attest(guest,20,2,first)==2);
                ok(held.await(2,TimeUnit.SECONDS));
                until(()->allCommitted(host,new RoomSession[]{guest}));
                ok(host.cancelStoryFromGameThread());
                until(()->guest.storyStatus().ticket==null);
                ok(host.observeOriginalStageIdentityFromGameThread(11,1,2));
                ok(host.prepareObservedHostStageFromGameThread());
                RoomStoryWire.Ticket second=host.storyStatus().ticket;
                until(()->second.same(guest.storyStatus().ticket));
                ok(host.attestOriginalRunningSceneFromGameThread(11,1,2,0,0,0,0,0)==1);
                ok(guest.observeOriginalStageIdentityFromGameThread(21,1,2));
                ok(attest(guest,21,2,second)==2);
                ok(host.storyStatus().readyMask==1&&sent.get()==1&&
                   guest.storyStatus().guestLocalSourceConfirmed);
                if(positiveUnload)ok(guest.retireOriginalSceneUnloadFromGameThread(21,1,2));
                else ok(guest.observeOriginalStageIdentityFromGameThread(22,1,2));
                ok(!guest.storyStatus().guestLocalSourceConfirmed&&
                   second.same(guest.storyStatus().ticket));
                release.countDown();
                ok(discarded.await(2,TimeUnit.SECONDS)&&!holdFailed.get());
                ok(sent.get()==1&&host.storyStatus().readyMask==1&&
                   !host.storyStatus().committed&&second.same(host.storyStatus().ticket)&&
                   host.snapshot().roster.players.size()==2&&
                   guest.snapshot().phase==RoomSession.Phase.JOINED);
                ok(host.cancelStoryFromGameThread());
                until(()->guest.storyStatus().ticket==null);
                ok(host.observeOriginalStageIdentityFromGameThread(12,2,3));
                ok(host.prepareObservedHostStageFromGameThread());
                RoomStoryWire.Ticket third=host.storyStatus().ticket;
                ok(third.rosterRevision==first.rosterRevision&&
                   Arrays.equals(third.session(),first.session()));
                until(()->third.same(guest.storyStatus().ticket));
                ok(host.attestOriginalRunningSceneFromGameThread(12,2,3,0,0,0,0,0)==1);
                ok(guest.observeOriginalStageIdentityFromGameThread(23,2,3));
                ok(attest(guest,23,2,third)==2);
                until(()->allCommitted(host,new RoomSession[]{guest})&&sent.get()==2);
            }finally{
                release.countDown();
                guest.setReporter(null);
            }
        }
        System.out.println("GUEST_RETIRED_PENDING_READY_TLS_PASS positiveUnload="+positiveUnload+
            " unselected READY discarded; same room waits; fresh ticket commits; synthetic only");
    }
    public static void main(String[] args)throws Exception{
        SSLContext tls=TlsRoomTest.host(Paths.get(args[0]));
        byte[] fingerprint=TlsRoomTest.fingerprint(Paths.get(args[0]));
        RoomSession.IdentitySource source=()->new RoomSession.HostIdentity(tls,fingerprint);
        InetAddress loop=InetAddress.getByName("127.0.0.1");
        checkTransportOnlyInput(source,loop);
        checkNewEpisodeDiscardsPendingMotion(source,loop);
        checkRetiredPendingReady(source,loop,true);
        checkRetiredPendingReady(source,loop,false);
        try(RoomSession host=RoomSession.create();
            RoomSession second=RoomSession.create();
            RoomSession third=RoomSession.create();
            RoomSession fourth=RoomSession.create()){
            RoomSession[] guests={second,third,fourth};
            host.startHost(source,loop,0,"Original host","Four humans");
            until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            RoomSession.Status endpoint=host.snapshot();
            String address="127.0.0.1:"+endpoint.port;
            second.join(address,endpoint.fingerprint,"Guest two");
            third.join(address,endpoint.fingerprint,"\u0639\u0644\u064a");
            fourth.join(address,endpoint.fingerprint,"Guest \ud83d\ude00");
            until(()->{
                if(host.snapshot().roster.players.size()!=4)return false;
                for(RoomSession g:guests)
                    if(g.snapshot().phase!=RoomSession.Phase.JOINED||
                       g.snapshot().roster.players.size()!=4)return false;
                return true;
            });
            ok(host.bindStoryGameThread());
            for(RoomSession g:guests)ok(g.bindStoryGameThread());
            Set<Integer> wire=new HashSet<>();
            Set<Integer> compact=new HashSet<>();
            int[] actualSlots=new int[3];
            for(int i=0;i<3;i++){
                RoomWire.State state=guests[i].snapshot().roster;
                actualSlots[i]=RoomWire.storySlot(state,state.self);
                ok(actualSlots[i]>=2&&actualSlots[i]<=4);
                ok(compact.add(actualSlots[i]));
                ok(wire.add(state.self));
                ok(Arrays.stream(guests[i].guestPreparedStoryFromOriginalFrontend())
                    .allMatch(n->n==0)); // joining a room NEVER launches a scene
            }
            ok(wire.size()==3&&compact.size()==3);
            ok(Arrays.stream(host.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            // Synthetic source-linked native callback only, not actual BLACK.
            ok(host.observeOriginalStageIdentityFromGameThread(90,2,0));
            ok(!host.observeOriginalStageIdentityFromGameThread(89,2,0));
            ok(!host.prepareObservedHostStageFromGameThread(89,2,0));
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,1));
            ok(!host.prepareObservedHostStageFromGameThread(90,2,1));
            ok(!host.observeOriginalStageIdentityFromGameThread(90,3,0));
            ok(!host.prepareObservedHostStageFromGameThread(90,3,0));
            ok(host.storyStatus().ticket==null&&host.storyStatus().readyMask==-1);
            for(RoomSession g:guests)ok(g.storyStatus().ticket==null);
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,0));
            ok(host.prepareObservedHostStageFromGameThread(90,2,0));
            RoomStoryWire.Ticket ticket=host.storyStatus().ticket;
            ok(ticket!=null&&ticket.participants==15&&ticket.sceneEpoch==1);
            until(()->allStory(guests,ticket));
            for(int i=0;i<3;i++){
                RoomWire.State state=guests[i].snapshot().roster;
                int[] frontend=guests[i].guestPreparedStoryFromOriginalFrontend();
                ok(frontend.length==8&&frontend[0]==ticket.sceneEpoch&&
                   frontend[1]==2&&frontend[2]==0&&frontend[6]==actualSlots[i]&&
                   frontend[7]==15&&frontend[3]==(int)ticket.rosterRevision&&
                   (((long)frontend[4]<<32)|(frontend[5]&0xffffffffL))==ticket.token);
                ok(!guests[i].storyStatus().committed);
                ok(!guests[i].storyStatus().guestLocalSourceConfirmed);
                ok(!guests[i].storyStatus().guestReadyQueued&&!guests[i].storyStatus().guestReadyRetired);
            }
            rejectPreReadySourceAge(host,ticket,90,1);
            ok(host.attestOriginalRunningSceneFromGameThread(
                90,2,0,0,0,0,0,0)==1);
            ok(!host.storyStatus().committed);
            for(int i=0;i<3;i++){
                int episode=120+i;
                RoomSession g=guests[i];
                ok(g.observeOriginalStageIdentityFromGameThread(episode,2,0));
                rejectPreReadySourceAge(g,ticket,episode,actualSlots[i]);
                ok(attest(g,episode,actualSlots[i],ticket)==2);
                RoomSession.StoryStatus local=g.storyStatus();
                ok(ticket.same(local.ticket)&&local.guestLocalSourceConfirmed&&
                   local.guestReadyQueued&&!local.guestReadyRetired);
                if(i<2){
                    ok(!host.storyStatus().committed&&!local.committed);
                    ok(!guests[i+1].storyStatus().guestLocalSourceConfirmed);
                }
            }
            until(()->allCommitted(host,guests));
            System.out.println("ORIGINAL_PRE_READY_SOURCE_AGE_TLS_PASS future/expired/missing original source cannot bind objectives or admit host/guest READY; same ticket commits after recovery on four sockets; synthetic only");
            ok(host.hostCommittedOriginalSceneEpochFromGameThread()==ticket.sceneEpoch);
            ok(host.attestOriginalRunningSceneFromGameThread(
                90,2,0,0,0,0,0,0)==0); // duplicate source cannot rearm READY
            rejectHostHumanWorldSource(host,ticket,90);
            // Refuse impossible durations and combined native + Java expiry
            // before the local sample or first host world tick can change.
            RoomSession.LocalEye savedEye=host.localCameraEyeFromGameThread();
            for(int invalid:new int[]{-1,351,349})
                ok(!host.observeOriginalEyeFromGameThread(10,20,30,400,500,600,0,
                    90,2,0,0,System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(5),invalid));
            ok(!host.observeOriginalEyeFromGameThread(10,20,30,400,500,600,0,
                90,2,0,0,System.nanoTime()+TimeUnit.SECONDS.toNanos(1),0));
            ok(host.localCameraEyeFromGameThread()==savedEye);
            rejectHostHumanWorldQueueOffer(host,ticket,90);
            // The first accepted source-based host first-person body feet
            // publication has three independent value-only proxies, not
            // original game actors.
            long hostEyeEntry=System.nanoTime();
            ok(host.observeOriginalEyeFromGameThread(
                1200,1400,1700,10000,12000,14000,4500,90,2,0,0,hostEyeEntry,1));
            java.lang.reflect.Field capturedWorldStamp=RoomSession.class.getDeclaredField("publishedEyeWorldAtNs");
            capturedWorldStamp.setAccessible(true);
            ok(capturedWorldStamp.getLong(host)==hostEyeEntry-TimeUnit.MILLISECONDS.toNanos(1));
            until(()->{
                for(RoomSession g:guests){
                    RoomWorldSnapshotWire.Snapshot w=g.readHostWorldFromGameThread();
                    if(w==null||w.tick<1||w.avatars.size()!=4)return false;
                    ok(w.tick==1&&w.matches(ticket)&&w.avatars.get(0).playerId==1&&
                       w.avatars.get(0).xCm==10000);
                }
                return true;
            });
            System.out.println("HOST_HUMAN_WORLD_ACCEPTED_TICK_TLS_PASS two server-floor rejections preserve local sequence and cache; recovered tick 1 on all three guest sockets; synthetic only");
            System.out.println("ORIGINAL_HOST_HUMAN_WORLD_SOURCE_SCOPE_TLS_PASS missing/future/expired and retired source do not consume world tick; restored source delivers tick 1 to all three guests; synthetic only");
            int[] hostBodies=host.allOtherHumanBodiesFromGameThread();
            ok(hostBodies.length==23&&hostBodies[0]==ticket.sceneEpoch&&
               hostBodies[3]==1&&hostBodies[4]==3&&
               hostBodies[5]==2&&hostBodies[11]==3&&hostBodies[17]==4);
            for(int i=0;i<3;i++){
                RoomSession guest=guests[i];
                int[] bodies=guest.allOtherHumanBodiesFromGameThread();
                ok(bodies.length==23&&bodies[0]==ticket.sceneEpoch&&
                   bodies[3]==actualSlots[i]&&bodies[4]==3);
            }
            presentation(host,ticket,90,1);
            for(int i=0;i<3;i++)presentation(guests[i],ticket,120+i,actualSlots[i]);
            String[] names=new String[5];
            names[1]="Original host";names[actualSlots[0]]="Guest two";
            names[actualSlots[1]]="\u0639\u0644\u064a";names[actualSlots[2]]="Guest \ud83d\ude00";
            namedPresentation(host,1,names);
            for(int i=0;i<3;i++)namedPresentation(guests[i],actualSlots[i],names);
            System.out.println("FOUR_VIEW_ROSTER_LABEL_UTF8_PASS original slot mapping and Unicode labels; synthetic pose source, no text rendering");
            rejectPresentationSourceAge(host);
            for(RoomSession g:guests)rejectPresentationSourceAge(g);
            System.out.println("ORIGINAL_HUMAN_PRESENTATION_SOURCE_AGE_TLS_PASS host and all three guests, future/expired original source rejects both schemas without clearing COMMIT; synthetic source only");
            checkPresentationFinalWorld(host,ticket,true);
            for(RoomSession g:guests)checkPresentationFinalWorld(g,ticket,false);
            System.out.println("ORIGINAL_HUMAN_PRESENTATION_FINAL_WORLD_TICK_TLS_PASS exact selected tick and receive age at final guard, four viewpoints, COMMIT retained; synthetic source only");
            Thread foreign=new Thread(()->ok(Arrays.stream(
                host.otherHumanPresentationFromGameThread()).allMatch(n->n==0)));
            final Throwable[] foreignFailure=new Throwable[1];
            foreign.setUncaughtExceptionHandler((thread,error)->foreignFailure[0]=error);
            foreign.start();foreign.join();ok(foreignFailure[0]==null);
            presentation(host,ticket,90,1);
            RoomWorldSnapshotWire.Snapshot initial=second.readHostWorldFromGameThread();
            ok(initial.avatars.get(0).xCm==10000&&initial.avatars.get(0).playerId==1);
            for(int i=0;i<4;i++)ok(initial.avatars.get(i).playerId==i+1);
            for(int i=0;i<3;i++)
                rejectGuestMissingOrRetiredSource(guests[i],ticket,120+i,actualSlots[i]);
            for(long invalid:new long[]{System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(251),
                                       System.nanoTime()+TimeUnit.SECONDS.toNanos(5)})
                ok(!second.offerScopedOriginalGuestInputFromGameThread(ticket,120,ticket.mission,ticket.stage,
                    ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,actualSlots[0],ticket.participants,
                    1,0,0,0,0,0,false,false,invalid));
            // The actual native-to-Java overload must deduct already spent
            // native age from the Java callback's remaining sender budget.
            for(int invalidAge:new int[]{-1,251,249}){
                long entry=System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(5);
                ok(!second.offerScopedOriginalGuestInputFromGameThread(ticket,120,ticket.mission,ticket.stage,
                    ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,actualSlots[0],ticket.participants,
                    1,1000,0,1500,0,0,true,false,entry,invalidAge));
            }
            ok(!second.offerScopedOriginalGuestInputFromGameThread(ticket,120,ticket.mission,ticket.stage,
                ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,actualSlots[0],ticket.participants,
                1,1000,0,1500,0,0,true,false,System.nanoTime()+TimeUnit.SECONDS.toNanos(1),250));
            ok(second.offerScopedOriginalGuestInputFromGameThread(ticket,120,ticket.mission,ticket.stage,
                ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,actualSlots[0],ticket.participants,
                1,1000,0,1500,0,0,true,false,System.nanoTime(),1));
            ok(scopedInput(third,ticket,121,actualSlots[1],1,0,1000,-500,false,true));
            ok(scopedInput(fourth,ticket,122,actualSlots[2],1,-1000,0,0,true,true));
            Set<Integer> inputSlots=new HashSet<>();
            RoomStoryWire.Ticket wrongInputTicket=new RoomStoryWire.Ticket(ticket.session(),
                ticket.token==Long.MAX_VALUE?ticket.token-1:ticket.token+1,
                ticket.rosterRevision,ticket.mission,ticket.stage,ticket.sceneEpoch,ticket.participants);
            ok(host.drainOriginalHostInputsFromGameThread(null)==null&&
               host.drainOriginalHostInputsFromGameThread(wrongInputTicket)==null);
            until(()->{
                java.util.List<RoomTls.Server.TrustedInput> scoped=host.drainOriginalHostInputsFromGameThread(ticket);
                ok(scoped!=null);
                for(RoomTls.Server.TrustedInput sample:scoped){
                    if(sample.value.sequence==1&&sample.playerSlot>=2&&
                       sample.playerSlot<=4)inputSlots.add(sample.playerSlot);
                }
                return inputSlots.size()==3;
            });
            ok(inputSlots.containsAll(Arrays.asList(2,3,4)));
            System.out.println("ORIGINAL_GUEST_PAD_JAVA_SOURCE_QUEUE_CLOCK_PASS scoped guest input rejects old/future source before sequence 1; all three guests progress; synthetic only");
            System.out.println("ORIGINAL_GUEST_PAD_NATIVE_JAVA_BUDGET_PASS invalid/combined expired/future callback rejected, fresh same sequence delivered; synthetic only");
            System.out.println("ORIGINAL_GUEST_SOURCE_STAMP_RETIREMENT_TLS_PASS missing or retired source denies input, camera sequence and human world read on all three guests; restored scope delivers input sequence 1; synthetic only");
            ok(host.originalHostInputScopeCurrentFromGameThread(ticket));
            hostInputEnvelope(host,ticket,90);
            ok(host.originalHostInputEnvelopeFromGameThread(wrongInputTicket)==null);
            ok(host.originalHostInputEnvelopeFromGameThread(null)==null);
            java.util.concurrent.atomic.AtomicBoolean foreignInputDenied=new java.util.concurrent.atomic.AtomicBoolean();
            Thread foreignInput=new Thread(()->foreignInputDenied.set(
                host.drainOriginalHostInputsFromGameThread(ticket)==null));
            foreignInput.start();foreignInput.join();
            ok(foreignInputDenied.get());
            // Input updates the host's private motion preview, not the
            // already published canonical tick. Until the next original eye
            // publication, both the tick and all visible values stay paired.
            ok(Arrays.equals(hostBodies,host.allOtherHumanBodiesFromGameThread()));
            int[] beforePublish=host.otherHumanPresentationFromGameThread();
            ok(beforePublish.length==34&&beforePublish[10]==initial.tick&&
               Arrays.equals(Arrays.copyOfRange(beforePublish,16,34),
                             Arrays.copyOfRange(hostBodies,5,23)));
            ok(host.observeOriginalEyeFromGameThread(
                1200,1400,1700,10000,12000,14000,4500,90,2,0));
            until(()->{
                for(RoomSession g:guests){
                    RoomWorldSnapshotWire.Snapshot w=g.readHostWorldFromGameThread();
                    if(w==null||w.tick<2||w.avatars.size()!=4)return false;
                }
                return true;
            });
            for(RoomSession g:guests){
                RoomWorldSnapshotWire.Snapshot world=g.readHostWorldFromGameThread();
                RoomWire.State roster=g.snapshot().roster;
                int[] originalGameFrame=RoomGuestHostWorldSource.pack(
                    ticket,world,roster);
                ok(originalGameFrame[0]==1&&originalGameFrame[3]==4&&
                   originalGameFrame[2]==RoomWire.storySlot(roster,roster.self));
                ok(world.avatars.get(actualSlots[0]-1).xCm>
                   initial.avatars.get(actualSlots[0]-1).xCm);
                ok(world.avatars.get(actualSlots[1]-1).zCm>
                   initial.avatars.get(actualSlots[1]-1).zCm);
                ok(world.avatars.get(actualSlots[2]-1).xCm<
                   initial.avatars.get(actualSlots[2]-1).xCm);
                int[] published=host.otherHumanPresentationFromGameThread();
                ok(published.length==34&&published[10]==world.tick);
                for(int p=2;p<=4;p++){
                    RoomWorldSnapshotWire.Avatar a=world.avatars.get(p-1);
                    int at=16+6*(p-2);
                    ok(published[at]==a.playerId&&published[at+1]==a.xCm&&
                       published[at+2]==a.yCm&&published[at+3]==a.zCm&&
                       published[at+4]==a.yawCentiDeg&&published[at+5]==a.presentationFlags());
                }
            }
            System.out.println("HOST_PRESENTATION_PUBLISHED_TICK_PASS: independent input waits for next accepted source publication; same tick and values; SYNTHETIC SOURCE ONLY");
            // Real encrypted sockets now deliver the original second
            // phone's actual BLACK character BODY FEET as source samples.
            // HOST clamps/reconciles them before broadcasting its canonical
            // visual pose; neither this nor TLS is a physics engine actor.
            int oldSecondX=second.readHostWorldFromGameThread()
                .avatars.get(actualSlots[0]-1).xCm;
            ok(second.observeOriginalEyeFromGameThread(
                0,2000,0,oldSecondX+500,12000,14000,-3200,120,2,0));
            until(()->{
                host.observeOriginalEyeFromGameThread(
                    1200,1400,1700,10000,12000,14000,4500,90,2,0);
                RoomWorldSnapshotWire.Snapshot canonical=
                    second.readHostWorldFromGameThread();
                return canonical!=null&&canonical.avatars.size()==4&&
                    canonical.avatars.get(actualSlots[0]-1).xCm>oldSecondX;
            });
            int reconciledSecondX=second.readHostWorldFromGameThread()
                .avatars.get(actualSlots[0]-1).xCm;
            ok(reconciledSecondX>oldSecondX&&
               reconciledSecondX-oldSecondX<=73);
            threeIndependentFeet(host,guests,actualSlots,ticket);
            // Ordinary lapse of original source samples (no disconnect).
            // Refresh only one guest. The full canonical roster must stay
            // present and all four views must agree on who is eligible.
            Thread.sleep(330);
            host.observeOriginalStageIdentityFromGameThread(90,2,0);
            for(int i=0;i<3;i++)
                guests[i].observeOriginalStageIdentityFromGameThread(120+i,2,0);
            final int liveSlot=actualSlots[0];
            until(()->{
                ok(second.observeOriginalEyeFromGameThread(0,2000,0,
                    10075,12000,14000,0,120,2,0));
                ok(host.observeOriginalEyeFromGameThread(1200,1400,1700,
                    10000,12000,14000,4500,90,2,0));
                int[] local=host.otherHumanPresentationFromGameThread();
                if(local.length!=34||(local[16+6*(liveSlot-2)+5]&4)==0)return false;
                // Freeze this exact publication until all guest views arrive.
                return true;
            });
            int[] live=host.otherHumanPresentationFromGameThread();
            until(()->{
                for(int i=0;i<3;i++){
                    RoomWorldSnapshotWire.Snapshot w=guests[i].readHostWorldFromGameThread();
                    if(w==null||w.tick!=live[10])return false;
                    ok(w.avatars.size()==4);
                    for(RoomWorldSnapshotWire.Avatar a:w.avatars)
                        ok(a.recentOriginalPose==(a.playerId==1||a.playerId==liveSlot));
                    if(!sameView(live,w,90,1,ticket)||
                       !sameView(guests[i].otherHumanPresentationFromGameThread(),
                                 w,120+i,actualSlots[i],ticket))return false;
                }
                return true;
            });
            System.out.println("THREE_GUEST_RECENT_POSE_FOUR_VIEWS_PASS: one refreshed guest, retained other slots, all four views agree; synthetic only");
            // Both native source channels see the attested local scene.
            host.observeOriginalStageIdentityFromGameThread(90,2,0);
            ok(host.publishOriginalHostNpcWorldFromGameThread(90,
                Arrays.asList(new RoomNpcWorldWire.Npc(0,10,20,30,100,0))));
            until(()->{
                ok(host.observeOriginalEyeFromGameThread(
                    1200,1400,1700,10000,12000,14000,4500,90,2,0));
                for(RoomSession g:guests){
                    int[] humans=g.pollOriginalGuestHumanWorldFrameFromGameThread();
                    int[] npc=g.pollOriginalGuestNpcWorldFrameFromGameThread();
                    if(humans.length!=37||npc.length!=18)return false;
                    int guestIndex=Arrays.asList(guests).indexOf(g);
                    int[] scope={120+guestIndex,(int)ticket.rosterRevision,
                       (int)(ticket.token>>>32),(int)ticket.token,
                       ticket.mission,ticket.stage,actualSlots[guestIndex],ticket.participants};
                    ok(Arrays.equals(scope,Arrays.copyOf(humans,8))&&
                       Arrays.equals(scope,Arrays.copyOf(npc,8)));
                    ok(humans[8]==ticket.sceneEpoch&&humans[10]==actualSlots[guestIndex]&&
                        humans[36]>=0&&humans[36]<=350&&
                       npc[8]==ticket.sceneEpoch&&npc[10]==1&&npc[11]==0&&
                       npc[12]==10&&npc[13]==20&&npc[14]==30&&npc[15]==100&&npc[16]==0&&
                        npc[17]>=0&&npc[17]<=350);
                }
                return true;
            });
            for(RoomSession g:guests)checkCanonicalFinalSelection(g,ticket);
            System.out.println("GUEST_CANONICAL_FINAL_COMPLETION_TLS_PASS exact human/NPC completion and receipt stamp, supersession and expiry denied, three guests same COMMIT; synthetic only");
            // The independent display snapshot can be read on a non-game thread.
            second.observeOriginalStageIdentityFromGameThread(120,2,0);
            java.util.concurrent.atomic.AtomicBoolean displayLocalReady=
                new java.util.concurrent.atomic.AtomicBoolean(false);
            Thread displayThread=new Thread(()->displayLocalReady.set(
                second.storyStatus().guestLocalSourceConfirmed));
            displayThread.start();displayThread.join();
            ok(displayLocalReady.get()&&!host.storyStatus().guestLocalSourceConfirmed);
            // Positive local unload retires only this guest's source even
            // before a different episode or any HOST ABORT arrives.
            ok(!second.retireOriginalSceneUnloadFromGameThread(120,2,1));
            java.util.concurrent.atomic.AtomicBoolean foreignGuestUnload=
                new java.util.concurrent.atomic.AtomicBoolean(true);
            Thread wrongUnloadThread=new Thread(()->foreignGuestUnload.set(
                second.retireOriginalSceneUnloadFromGameThread(120,2,0)));
            wrongUnloadThread.start();wrongUnloadThread.join();
            ok(!foreignGuestUnload.get());
            ok(second.retireOriginalSceneUnloadFromGameThread(120,2,0));
            ok(!second.retireOriginalSceneUnloadFromGameThread(120,2,0));
            ok(!second.observeOriginalStageIdentityFromGameThread(120,2,0));
            ok(second.originalStageCandidateFromGameThread()==null);
            ok(attest(second,120,actualSlots[0],ticket)==0);
            ok(!scopedInput(second,ticket,120,actualSlots[0],2,1000,0,0,true,false));
            ok(Arrays.stream(second.namedOtherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(Arrays.equals(second.allOtherHumanBodiesFromGameThread(),new int[5]));
            ok(Arrays.equals(second.pollOriginalGuestHumanWorldFrameFromGameThread(),new int[4]));
            ok(Arrays.equals(second.pollOriginalGuestNpcWorldFrameFromGameThread(),new int[3]));
            ok(Arrays.equals(second.pollOriginalHostObjectEventFrameFromGameThread(),new int[]{-1}));
            ok(host.storyStatus().committed&&second.storyStatus().committed&&
               third.storyStatus().committed&&fourth.storyStatus().committed&&
               ticket.same(host.storyStatus().ticket)&&host.snapshot().roster.players.size()==4);
            ok(!second.storyStatus().guestLocalSourceConfirmed);
            ok(second.storyStatus().guestReadyQueued&&second.storyStatus().guestReadyRetired);
            ok(!host.storyStatus().guestReadyQueued&&!host.storyStatus().guestReadyRetired);
            third.observeOriginalStageIdentityFromGameThread(121,2,0);
            ok(third.storyStatus().guestLocalSourceConfirmed);
            // Same level/stage but a NEW native loading episode cannot borrow
            // the old committed ticket's local readiness. Raw transport can
            // still be committed and fresh; native authority must be absent.
            ok(second.observeOriginalStageIdentityFromGameThread(150,2,0));
            ok(Arrays.stream(second.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(Arrays.stream(second.namedOtherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(second.storyStatus().committed&&!second.storyStatus().guestLocalSourceConfirmed);
            ok(Arrays.equals(second.allOtherHumanBodiesFromGameThread(),new int[5]));
            // Transport remains committed; neither retained nor newer local
            // episode can queue production pad input against this ticket.
            ok(!scopedInput(second,ticket,120,actualSlots[0],2,1000,0,1500,true,false));
            ok(!scopedInput(second,ticket,150,actualSlots[0],2,1000,0,1500,true,false));
            ok(Arrays.equals(second.pollOriginalGuestHumanWorldFrameFromGameThread(),new int[4]));
            ok(Arrays.equals(second.pollOriginalGuestNpcWorldFrameFromGameThread(),new int[3]));
            // Fresh updates on that old TLS ticket do not reauthorize the
            // changed guest. Other guests retain their own independent scope.
            ok(host.publishOriginalHostNpcWorldFromGameThread(90,java.util.Collections.emptyList()));
            until(()->{
                ok(host.observeOriginalEyeFromGameThread(
                    1200,1400,1700,10000,12000,14000,4500,90,2,0));
                RoomNpcWorldWire.World raw=second.readOriginalHostNpcWorldFromGameThread();
                if(raw==null||!raw.npcs.isEmpty()||second.readHostWorldFromGameThread()==null)
                    return false;
                ok(second.storyStatus().committed);
                ok(Arrays.equals(second.allOtherHumanBodiesFromGameThread(),new int[5]));
                ok(Arrays.equals(second.pollOriginalGuestHumanWorldFrameFromGameThread(),new int[4]));
                ok(Arrays.equals(second.pollOriginalGuestNpcWorldFrameFromGameThread(),new int[3]));
                int[] hostLegacy=host.allOtherHumanBodiesFromGameThread();
                if(hostLegacy.length!=23||hostLegacy[0]!=ticket.sceneEpoch)return false;
                for(RoomSession g:new RoomSession[]{third,fourth}){
                    int[] legacy=g.allOtherHumanBodiesFromGameThread();
                    if(legacy.length!=23||legacy[0]!=ticket.sceneEpoch||
                       legacy[1]!=(int)ticket.rosterRevision)return false;
                    int[] humans=g.pollOriginalGuestHumanWorldFrameFromGameThread();
                    int[] npc=g.pollOriginalGuestNpcWorldFrameFromGameThread();
                    if(humans.length!=37||npc.length!=12||npc[8]!=ticket.sceneEpoch||npc[10]!=0||npc[11]<0||npc[11]>350)
                        return false;
                    ok(npc[9]>0&&humans[36]>=0&&humans[36]<=350&&
                        Arrays.equals(Arrays.copyOf(humans,8),Arrays.copyOf(npc,8)));
                }
                return true;
            });
            System.out.println("ORIGINAL_LEGACY_BODY_SOURCE_EPISODE_PASS older all-body JNI facade retired for one guest despite fresh raw transport, other views retained; synthetic only");
            // Independent receive-queue regression: the unloaded guest no
            // longer polls objects. More than its 64-entry limit must still
            // traverse its socket while the other two guests consume every
            // event in order. A later world publication is a reader-order
            // barrier, not a sleep-based assertion of delivery.
            host.observeOriginalStageIdentityFromGameThread(90,2,0);
            rejectHostEpochAndObjectSource(host,ticket,90);
            for(int eventSeq=1;eventSeq<=70;eventSeq++){
                final int expectedSequence=eventSeq;
                host.observeOriginalStageIdentityFromGameThread(90,2,0);
                ok(host.offerOriginalHostObjectEventFromGameThread(90,eventSeq,eventSeq,
                    1000L+eventSeq,RoomObjectEventWire.DESTROYED,1));
                final boolean[] consumed={false,false};
                until(()->{
                    RoomSession[] active={third,fourth};
                    for(int n=0;n<active.length;n++){
                        if(consumed[n])continue;
                        active[n].observeOriginalStageIdentityFromGameThread(121+n,2,0);
                        int[] event=active[n].pollOriginalHostObjectEventFrameFromGameThread();
                        if(event.length==1){ok(event[0]==0);continue;}
                        ok(event.length==10&&event[4]==expectedSequence&&event[5]==expectedSequence&&
                           event[6]==0&&event[7]==1000+expectedSequence&&
                           event[8]==RoomObjectEventWire.DESTROYED&&event[9]==1);
                        consumed[n]=true;
                    }
                    return consumed[0]&&consumed[1];
                });
            }
            until(()->{
                host.observeOriginalStageIdentityFromGameThread(90,2,0);
                ok(host.observeOriginalEyeFromGameThread(1300,1400,1700,11000,12000,14000,4500,90,2,0));
                RoomWorldSnapshotWire.Snapshot after=second.readHostWorldFromGameThread();
                return after!=null&&after.matches(ticket)&&after.avatars.get(0).xCm==11000;
            });
            ok(second.snapshot().phase==RoomSession.Phase.JOINED&&
               second.snapshot().roster.revision==ticket.rosterRevision&&
               host.snapshot().roster.players.size()==4&&allCommitted(host,guests));
            ok(second.pollHostObjectEventFromGameThread()==null&&
               Arrays.equals(second.pollOriginalHostObjectEventFrameFromGameThread(),new int[]{-1}));
            System.out.println("ORIGINAL_HOST_SIGNED_EPOCH_OBJECT_SCOPE_TLS_PASS missing/future/expired source, mismatched ready episode and retirement reject epoch and event admission; restored source delivers original sequence 1; synthetic only");
            System.out.println("RETIRED_GUEST_OBJECT_STREAM_TLS_PASS 70 ordered events delivered to active peers; retired peer processes later world on same room and ticket without object backlog; synthetic only");
            System.out.println("ORIGINAL_GUEST_UNLOAD_LOCAL_SCOPE_TLS_PASS one guest retires exact local scene before next episode, no stale pad/world/object scope, other peers and room preserved; synthetic only");
            System.out.println("GUEST_NATIVE_CANONICAL_FRAME_SCOPE_PASS: matching native envelope on humans and NPCs, positive empty pool, changed episode tombstones; SYNTHETIC SOURCE ONLY");
            System.out.println("GUEST_NATIVE_CANONICAL_SOURCE_EPISODE_SCOPE_PASS: fresh committed transport cannot authorize changed local episode; independent peers and empty NPC pool preserved; SYNTHETIC SOURCE ONLY");
            int priorWireId=fourth.snapshot().roster.self;
            fourth.stop(); // network leave must ABORT all committed worlds
            until(()->host.snapshot().roster.players.size()==3&&
                host.storyStatus().ticket==null&&
                second.storyStatus().ticket==null&&
                third.storyStatus().ticket==null);
            ok(!host.storyStatus().committed);
            ok(!second.storyStatus().committed&&!third.storyStatus().committed);
            ok(Arrays.stream(host.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(Arrays.stream(second.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(second.readHostWorldFromGameThread()==null);
            ok(!third.offerHumanInputFromGameThread(
                2,0,0,0,false,false));
            fourth.join(address,endpoint.fingerprint,"Rejoined four");
            until(()->host.snapshot().roster.players.size()==4&&
                fourth.snapshot().phase==RoomSession.Phase.JOINED&&
                fourth.snapshot().roster.players.size()==4);
            ok(fourth.snapshot().roster.self>priorWireId);
            ok(fourth.bindStoryGameThread()); // its new native room generation
            // Same actual original host episode, but new authenticated
            // roster revision => a DIFFERENT TLS story scene epoch.
            ok(!host.observeOriginalStageIdentityFromGameThread(89,2,0));
            ok(!host.prepareObservedHostStageFromGameThread(89,2,0));
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,1));
            ok(!host.prepareObservedHostStageFromGameThread(90,2,1));
            ok(host.storyStatus().ticket==null);
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,0));
            ok(host.prepareObservedHostStageFromGameThread(90,2,0));
            RoomStoryWire.Ticket next=host.storyStatus().ticket;
            ok(next!=null&&next.sceneEpoch==ticket.sceneEpoch+1&&
               !next.same(ticket)&&next.participants==15);
            until(()->allStory(guests,next));
            ok(Arrays.stream(host.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            for(RoomSession g:guests)
                ok(Arrays.stream(g.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(RoomWire.storySlot(fourth.snapshot().roster,
                fourth.snapshot().roster.self)==4);
            ok(fourth.guestPreparedStoryFromOriginalFrontend()[6]==4);
            ok(host.attestOriginalRunningSceneFromGameThread(
                90,2,0,0,0,0,0,0)==1);
            for(int i=0;i<3;i++){
                // Reconnection alone NEVER attests the new host ticket.
                // Synthetic NEW ORIGINAL loading episodes model three
                // genuinely reloaded local campaign stages. The JNI/native
                // OriginalGuestLaunchMatchGate requires exactly this new
                // source entry, not the old ticket's original stage proof.
                int freshOriginalEpisode=220+i;
                RoomSession g=guests[i];
                int currentCompactSlot=RoomWire.storySlot(
                    g.snapshot().roster,g.snapshot().roster.self);
                ok(currentCompactSlot>=2&&currentCompactSlot<=4);
                ok(g.observeOriginalStageIdentityFromGameThread(
                    freshOriginalEpisode,2,0));
                ok(attest(g,freshOriginalEpisode,currentCompactSlot,ticket)==0);
                ok(attest(g,freshOriginalEpisode,currentCompactSlot,next)==2);
            }
            until(()->allCommitted(host,guests));
            // Independent campaign transition, NOT another reconnect.
            // Keep all four authenticated sockets and roster unchanged.
            int[] nextSlots=new int[3],wireIds=new int[3];
            for(int i=0;i<3;i++){
                RoomWire.State r=guests[i].snapshot().roster;
                nextSlots[i]=RoomWire.storySlot(r,r.self);
                wireIds[i]=r.self;
            }
            // Establish actual prior-ticket traffic, not a fabricated cache.
            ok(host.observeOriginalEyeFromGameThread(
                1200,1400,1700,10000,12000,14000,4500,90,2,0));
            ok(host.publishOriginalHostNpcWorldFromGameThread(90,
                Arrays.asList(new RoomNpcWorldWire.Npc(0,10,20,30,100,0))));
            until(()->{
                for(RoomSession g:guests){
                    RoomWorldSnapshotWire.Snapshot w=g.readHostWorldFromGameThread();
                    RoomNpcWorldWire.World n=g.readOriginalHostNpcWorldFromGameThread();
                    if(w==null||n==null||!w.matches(next)||!n.matches(next)||
                       n.npcs.size()!=1)return false;
                }
                return true;
            });
            // Positive original unload facade: the old room story retires
            // BEFORE any new source stage arrives. Four sockets stay joined.
            ok(!host.retireOriginalHostUnloadFromGameThread(89,2,0));
            ok(!host.retireOriginalHostUnloadFromGameThread(90,2,1));
            ok(!guests[0].retireOriginalHostUnloadFromGameThread(220,2,0));
            ok(next.same(host.storyStatus().ticket)&&host.storyStatus().committed);
            final java.util.concurrent.atomic.AtomicBoolean offThread=
                new java.util.concurrent.atomic.AtomicBoolean(true);
            Thread foreignUnload=new Thread(()->offThread.set(
                host.retireOriginalHostUnloadFromGameThread(90,2,0)));
            foreignUnload.start();foreignUnload.join();
            ok(!offThread.get());
            ok(host.retireOriginalHostUnloadFromGameThread(90,2,0));
            ok(!host.retireOriginalHostUnloadFromGameThread(90,2,0));
            ok(host.storyStatus().ticket==null&&host.storyStatus().readyMask==-1);
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,0));
            ok(!host.prepareObservedHostStageFromGameThread());
            ok(host.attestOriginalRunningSceneFromGameThread(90,2,0,0,0,0,0,0)==0);
            ok(host.hostCommittedOriginalSceneEpochFromGameThread()==0);
            ok(host.drainOriginalHostInputsFromGameThread(next)==null);
            ok(host.originalHostInputEnvelopeFromGameThread(next)==null);
            ok(Arrays.stream(host.namedOtherHumanPresentationFromGameThread()).allMatch(n->n==0));
            until(()->{
                for(int i=0;i<3;i++){
                    RoomSession g=guests[i];
                    if(g.storyStatus().ticket!=null)return false;
                    RoomSession.Status status=g.snapshot();
                    ok(status.phase==RoomSession.Phase.JOINED&&status.roster.self==wireIds[i]&&
                       status.roster.revision==next.rosterRevision&&status.roster.players.size()==4);
                    ok(g.readHostWorldFromGameThread()==null&&g.readOriginalHostNpcWorldFromGameThread()==null);
                }
                return true;
            });
            // New source stage creates a strictly later ticket, not a loader.
            ok(host.observeOriginalStageIdentityFromGameThread(91,3,1));
            ok(host.storyStatus().ticket==null);
            ok(Arrays.stream(host.namedOtherHumanPresentationFromGameThread()).allMatch(n->n==0));
            ok(!host.publishOriginalHostNpcWorldFromGameThread(90,
                java.util.Collections.emptyList()));
            ok(!host.observeOriginalStageIdentityFromGameThread(90,2,0));
            ok(!host.prepareObservedHostStageFromGameThread(90,2,0));
            ok(!host.observeOriginalStageIdentityFromGameThread(91,3,2));
            ok(!host.prepareObservedHostStageFromGameThread(91,3,2));
            ok(host.storyStatus().ticket==null);
            ok(host.prepareObservedHostStageFromGameThread(91,3,1));
            RoomStoryWire.Ticket campaign=host.storyStatus().ticket;
            ok(campaign!=null&&campaign.sceneEpoch==next.sceneEpoch+1&&
               campaign.mission==3&&campaign.stage==1&&campaign.token!=next.token&&
               campaign.rosterRevision==next.rosterRevision&&campaign.participants==15&&
               Arrays.equals(campaign.session(),next.session()));
            until(()->allStory(guests,campaign));
            System.out.println("HOST_STAGE_PREPARE_CALLBACK_IDENTITY_TLS_PASS stale/conflicting callbacks cannot offer cached stage; exact refresh, rejoin and next mission receive consecutive tickets on three guests; synthetic only");
            ok(!host.retireOriginalHostUnloadFromGameThread(90,2,0));
            ok(campaign.same(host.storyStatus().ticket));
            System.out.println("ORIGINAL_HOST_UNLOAD_RETIRES_STORY_TLS_PASS: old ticket aborted before next source, same four sockets, old episode cannot reoffer or cancel new PREPARE; synthetic source only");
            RoomSession.StoryStatus initialProgress=host.storyStatus();
            ok(campaign.same(initialProgress.ticket)&&!initialProgress.committed&&
               initialProgress.readyMask==0);
            for(int i=0;i<3;i++){
                RoomSession g=guests[i];
                RoomWire.State r=g.snapshot().roster;
                ok(r.self==wireIds[i]&&RoomWire.storySlot(r,r.self)==nextSlots[i]);
                int[] plan=g.guestPreparedStoryFromOriginalFrontend();
                ok(plan.length==8&&plan[0]==campaign.sceneEpoch&&plan[1]==3&&
                   plan[2]==1&&plan[3]==(int)campaign.rosterRevision&&
                   plan[4]==(int)(campaign.token>>>32)&&plan[5]==(int)campaign.token&&
                   plan[6]==nextSlots[i]&&plan[7]==15);
                ok(!g.storyStatus().committed&&g.readHostWorldFromGameThread()==null&&
                   g.readOriginalHostNpcWorldFromGameThread()==null);
                ok(!g.storyStatus().guestLocalSourceConfirmed);
                ok(!g.storyStatus().guestReadyQueued&&!g.storyStatus().guestReadyRetired);
                ok(Arrays.equals(g.pollOriginalGuestHumanWorldFrameFromGameThread(),new int[4]));
                ok(Arrays.equals(g.pollOriginalGuestNpcWorldFrameFromGameThread(),new int[3]));
                ok(attest(g,220+i,nextSlots[i],campaign)==0); // still prior local stage
            }
            ok(host.attestOriginalRunningSceneFromGameThread(91,3,1,0,0,0,0,0)==1);
            ok(host.storyStatus().readyMask==1);
            // A guest can observe another independently matched local stage
            // while the exact host ticket stays pending. This is display
            // evidence, not permission to send READY.
            RoomSession wrongStageGuest=guests[0];
            ok(wrongStageGuest.observeOriginalStageIdentityFromGameThread(300,2,1));
            RoomSession.StoryStatus wrongStage=wrongStageGuest.storyStatus();
            ok(campaign.same(wrongStage.ticket)&&!wrongStage.committed&&
               !wrongStage.guestLocalSourceConfirmed&&wrongStage.guestObservedLevel==2&&
               wrongStage.guestObservedStage==1);
            ok(host.storyStatus().guestObservedLevel==-1&&host.storyStatus().guestObservedStage==-1);
            ok(attest(wrongStageGuest,300,nextSlots[0],campaign)==0);
            ok(host.storyStatus().readyMask==1);
            int receivedReady=1;
            for(int i=0;i<3;i++){
                RoomSession g=guests[i];
                final int episode=320+i;
                ok(g.observeOriginalStageIdentityFromGameThread(episode,3,1));
                RoomSession.StoryStatus observed=g.storyStatus();
                ok(observed.guestObservedLevel==3&&observed.guestObservedStage==1&&
                   !observed.guestLocalSourceConfirmed&&campaign.same(observed.ticket));
                // Even correct new local stage cannot reuse prior TLS ticket.
                ok(attest(g,episode,nextSlots[i],next)==0);
                ok(attest(g,episode,nextSlots[i],campaign)==2);
                ok(!g.retireOriginalSceneUnloadFromGameThread(120+i,2,0)); // late old callback
                ok(g.storyStatus().guestLocalSourceConfirmed);
                receivedReady|=1<<(nextSlots[i]-1);
                final int expectedReady=receivedReady;
                until(()->{
                    RoomSession.StoryStatus progress=host.storyStatus();
                    return campaign.same(progress.ticket)&&progress.readyMask==expectedReady;
                });
                RoomSession.StoryStatus progress=host.storyStatus();
                ok(progress.committed==(i==2)&&g.storyStatus().readyMask==-1);
            }
            until(()->allCommitted(host,guests));
            ok(host.storyStatus().readyMask==15);
            System.out.println("GUEST_OBSERVED_STAGE_MISMATCH_TLS_PASS mismatched local observation, no READY, matching newer source, same room; synthetic only");
            System.out.println("GUEST_READY_DISPLAY_LIFECYCLE_TLS_PASS queued independently of COMMIT, retired source, host unknown and new ticket resets; synthetic only");
            ok(host.hostCommittedOriginalSceneEpochFromGameThread()==campaign.sceneEpoch);
            // A new attested ticket restores ordered object consumption,
            // including on the previously retired guest's same connection.
            host.observeOriginalStageIdentityFromGameThread(91,3,1);
            ok(host.offerOriginalHostObjectEventFromGameThread(91,1,1,2001L,
                RoomObjectEventWire.DESTROYED,1));
            final boolean[] nextObjectSeen=new boolean[3];
            until(()->{
                for(int i=0;i<guests.length;i++){
                    if(nextObjectSeen[i])continue;
                    guests[i].observeOriginalStageIdentityFromGameThread(320+i,3,1);
                    int[] event=guests[i].pollOriginalHostObjectEventFrameFromGameThread();
                    if(event.length==1){ok(event[0]==0);continue;}
                    ok(event.length==10&&event[0]==campaign.sceneEpoch&&event[4]==1&&event[7]==2001);
                    nextObjectSeen[i]=true;
                }
                return nextObjectSeen[0]&&nextObjectSeen[1]&&nextObjectSeen[2];
            });
            System.out.println("RETIRED_GUEST_OBJECT_STREAM_NEW_TICKET_PASS all three new local sources receive sequence one; synthetic only");
            // COMMIT alone is not a new pose or NPC publication.
            ok(Arrays.stream(host.otherHumanPresentationFromGameThread()).allMatch(n->n==0));
            for(RoomSession g:guests){
                ok(g.readHostWorldFromGameThread()==null&&g.readOriginalHostNpcWorldFromGameThread()==null);
                ok(Arrays.stream(g.namedOtherHumanPresentationFromGameThread()).allMatch(n->n==0));
            }
            // New stage starts with different source feet and NPC values.
            // Remote seed poses must be reset, not retain the prior world's
            // position or recently sampled controls.
            ok(host.publishOriginalHostNpcWorldFromGameThread(91,
                Arrays.asList(new RoomNpcWorldWire.Npc(0,110,220,330,75,0))));
            until(()->{
                host.observeOriginalStageIdentityFromGameThread(91,3,1);
                ok(host.observeOriginalEyeFromGameThread(
                    -1200,1800,3100,-10000,22000,24000,-3500,91,3,1));
                for(int i=0;i<3;i++){
                    RoomSession g=guests[i];
                    g.observeOriginalStageIdentityFromGameThread(320+i,3,1);
                    RoomWorldSnapshotWire.Snapshot w=g.readHostWorldFromGameThread();
                    RoomNpcWorldWire.World n=g.readOriginalHostNpcWorldFromGameThread();
                    if(w==null||n==null||!w.matches(campaign)||!n.matches(campaign))return false;
                    ok(w.avatars.size()==4&&n.npcs.size()==1);
                    for(int slot=1;slot<=4;slot++){
                        RoomWorldSnapshotWire.Avatar a=w.avatars.get(slot-1);
                        ok(a.playerId==slot&&a.xCm==-10000+(slot-1)*75&&
                           a.yCm==22000&&a.zCm==24000&&a.flags==0&&
                           a.yawCentiDeg==(slot==1?-3500:0)&&a.recentOriginalPose==(slot==1));
                    }
                    RoomNpcWorldWire.Npc npc=n.npcs.get(0);
                    ok(npc.slot==0&&npc.xCm==110&&npc.yCm==220&&npc.zCm==330&&npc.healthCenti==75);
                    int[] humans=g.pollOriginalGuestHumanWorldFrameFromGameThread();
                    int[] nativeNpc=g.pollOriginalGuestNpcWorldFrameFromGameThread();
                    if(humans.length!=37||nativeNpc.length!=18)return false;
                    ok(humans[0]==320+i&&humans[8]==campaign.sceneEpoch&&
                        humans[36]>=0&&humans[36]<=350&&
                       nativeNpc[0]==320+i&&nativeNpc[8]==campaign.sceneEpoch&&
                        nativeNpc[17]>=0&&nativeNpc[17]<=350&&
                       Arrays.equals(Arrays.copyOf(humans,8),Arrays.copyOf(nativeNpc,8)));
                    int[] view=g.otherHumanPresentationFromGameThread();
                    if(view.length!=34||view[10]!=w.tick)return false;
                    ok(sameView(view,w,320+i,nextSlots[i],campaign));
                }
                return true;
            });
            System.out.println("FOUR_HUMAN_NEXT_STAGE_SAME_ROSTER_TLS_PASS: distinct stage, unchanged authenticated roster, old frames retired, all fresh READY, new source values; SYNTHETIC ENGINE ONLY");
            // Host-local momentary controls previously published constant zero.
            // Verify each new host intent and its release through real TLS
            // and the actual native presentation facade of all three guests.
            ok(!host.observeOriginalEyeFromGameThread(
                -1200,1800,3100,-10000,22000,24000,-3500,91,3,1,4));
            for(int flags:new int[]{1,2,3,0}){
                until(()->{
                    host.observeOriginalStageIdentityFromGameThread(91,3,1);
                    ok(host.observeOriginalEyeFromGameThread(
                        -1200,1800,3100,-10000,22000,24000,-3500,91,3,1,flags));
                    for(int i=0;i<3;i++){
                        RoomSession g=guests[i];
                        g.observeOriginalStageIdentityFromGameThread(320+i,3,1);
                        RoomWorldSnapshotWire.Snapshot w=g.readHostWorldFromGameThread();
                        if(w==null||!w.matches(campaign)||w.avatars.size()!=4||
                           w.avatars.get(0).flags!=flags)return false;
                        ok(w.avatars.get(0).recentOriginalPose);
                        for(int slot=1;slot<4;slot++)ok(w.avatars.get(slot).flags==0);
                        int[] view=g.otherHumanPresentationFromGameThread();
                        if(!sameView(view,w,320+i,nextSlots[i],campaign))return false;
                        ok(view[16]==1&&view[21]==(flags|RoomWorldSnapshotWire.RECENT_ORIGINAL_POSE));
                    }
                    return true;
                });
            }
            System.out.println("HOST_ORIGINAL_PAD_INTENT_TLS_PASS: four sockets, host bits 1/2/3/0 reach each guest presentation; synthetic source only, no weapon action");
            // Fresh original guest episode under the exact later ticket:
            // production scoped input resumes on the same connection.
            for(int i=0;i<3;i++){
                RoomSession g=guests[i];
                g.observeOriginalStageIdentityFromGameThread(320+i,3,1);
                ok(!scopedInput(g,campaign,220+i,nextSlots[i],1,0,0,0,false,false));
                ok(!scopedInput(g,next,320+i,nextSlots[i],1,0,0,0,false,false));
                ok(scopedInput(g,campaign,320+i,nextSlots[i],1,0,0,0,false,false));
            }
            Set<Integer> freshInputs=new HashSet<>();
            until(()->{
                ok(host.drainOriginalHostInputsFromGameThread(next)==null);
                java.util.List<RoomTls.Server.TrustedInput> scoped=host.drainOriginalHostInputsFromGameThread(campaign);
                ok(scoped!=null);
                for(RoomTls.Server.TrustedInput sample:scoped)
                    if(sample.value.sequence==1)freshInputs.add(sample.playerSlot);
                return freshInputs.size()==3;
            });
            ok(freshInputs.containsAll(Arrays.asList(2,3,4)));
            hostInputEnvelope(host,campaign,91);
            ok(host.originalHostInputEnvelopeFromGameThread(next)==null);
            System.out.println("ORIGINAL_HOST_INPUT_JNI_GENERATION_TLS_PASS full room/ticket prefix and local episode match current host; raw commit, retired and wrong ticket rejected; synthetic only");
            System.out.println("ORIGINAL_HOST_SCOPED_INPUT_TLS_PASS current attested host ticket, foreign thread and retired ticket denied, all three inputs resume on next stage; synthetic only");
            System.out.println("ORIGINAL_GUEST_SCOPED_PAD_TLS_PASS current original source, same-stage reload retires old input scope, later qualified ticket resumes three guests; synthetic only");
            ok(host.cancelStoryFromGameThread());
            until(()->{
                for(RoomSession g:guests)
                    if(g.storyStatus().ticket!=null)return false;
                return true;
            });
            ok(!host.storyStatus().committed&&host.storyStatus().ticket==null&&
               host.storyStatus().readyMask==-1);
            System.out.println("GUEST_LOCAL_SOURCE_STATUS_TLS_PASS exact local attestation independent of COMMIT; new ticket requires fresh source; synthetic only");
            System.out.println("HOST_NEXT_STAGE_READY_PROGRESS_PASS: exact four-slot READY progress resets on new ticket and abort; guests do not infer peers; synthetic engine only");
        }
        System.out.println("FOUR_ORIGINAL_STAGE_REAL_TLS_PASS: 4 humans, original source attestation facade, all READY, host authoritative 4 slots, three encrypted inputs and 3 peers' world, abort, rejoin ID+ and new epoch; SYNTHETIC engine callbacks ONLY");
    }
}
