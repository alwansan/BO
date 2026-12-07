// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.net.InetAddress;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import javax.net.ssl.SSLContext;

/** Four real TLS endpoints, SYNTHETIC original-game callbacks and descriptors.
 * No native BLACK engine, real objective table, or Android game is running. */
public final class RoomObjectiveSessionTlsTest {
    private interface Condition { boolean ready() throws Exception; }
    private static int cases;
    private static void ok(boolean value, String message) {
        if(!value) throw new AssertionError(message);
    }
    private static void until(String name, Condition condition) throws Exception {
        long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(15);
        while(!condition.ready()) {
            if(System.nanoTime()>end) throw new AssertionError(name+" timeout");
            Thread.sleep(12);
        }
    }
    private static void passed(String name) {
        ++cases;System.out.println("OBJECTIVE_SESSION_CASE_PASS "+name);
    }
    // Fixture specification is independent of host records or TLS packets.
    private static byte[][] ids(int count) {
        byte[][] value=new byte[count][8];
        for(int i=0;i<count;i++) {
            value[i][0]=(byte)i;value[i][1]=(byte)(i>>>8);
            value[i][7]=(byte)0x80;
        }
        return value;
    }
    private static byte[] compactIds(int count) {
        byte[][] independent=ids(count);
        byte[] compact=new byte[8*count];
        for(int i=0;i<count;i++)System.arraycopy(independent[i],0,compact,8*i,8);
        return compact;
    }
    private static byte[] records(int count,int seed) {
        ByteBuffer b=ByteBuffer.allocate(16*count).order(ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<count;i++) {
            b.putLong(Long.MIN_VALUE|i);
            b.putInt((i+seed*97)&65535);
            b.putInt((i+seed)&3);
        }
        return b.array();
    }
    private static boolean allReceived(RoomSession[] guests,long seq,int count,int seed) {
        for(RoomSession guest:guests) {
            RoomObjectiveChunks.Snapshot value=guest.readHostObjectivesFromGameThread();
            if(value==null||value.sequence!=seq||
               !Arrays.equals(value.records(),records(count,seed)))return false;
        }
        return true;
    }
    // Fixture-only timestamp injection. No wire alteration or engine write.
    private static void rejectHostObjectiveSourceAge(RoomSession host)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        stamp.setAccessible(true);
        long saved=stamp.getLong(host);
        try{
            for(long invalid:new long[]{System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                                       System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                stamp.setLong(host,invalid);
                ok(!host.publishOriginalHostObjectiveSnapshotFromGameThread(50,1,records(4096,9)),
                    "invalid host source cannot consume publication sequence");
                ok(host.storyStatus().committed,"host COMMIT preserved");
            }
        }finally{stamp.setLong(host,saved);}
    }
    private static void rejectGuestObjectiveSourceAge(RoomSession guest,
            RoomObjectiveChunks.Snapshot retained,RoomStoryWire.Ticket ticket,int slot)throws Exception{
        java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
        stamp.setAccessible(true);
        long saved=stamp.getLong(guest);
        try{
            for(long invalid:new long[]{System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                                       System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                stamp.setLong(guest,invalid);
                ok(guest.readHostObjectivesFromGameThread()==null,"invalid guest source cannot read");
                ok(!guest.isHostObjectiveSnapshotCurrentFromGameThread(61,retained),
                    "invalid guest source cannot consume retained completion");
                ok(guest.scopedHostObjectivesFromGameThread(61,0,1,ticket.sceneEpoch,
                    (int)ticket.rosterRevision,ticket.token,slot,ticket.participants)==null,
                    "invalid guest source cannot consume scoped completion");
                ok(guest.storyStatus().committed&&ticket.same(guest.storyStatus().ticket),
                    "guest COMMIT preserved");
            }
        }finally{stamp.setLong(guest,saved);}
        ok(guest.readHostObjectivesFromGameThread()==retained,"restore same current completion");
    }
    // Exercise the production final completion guard with the real received
    // immutable snapshot. Synthetic field changes are synchronized and restored;
    // no race scheduling or extra production test hook is required.
    private static void checkFinalObjectiveCompletion(RoomSession guest,
            RoomStoryWire.Ticket ticket,int episode,int slot)throws Exception{
        java.lang.reflect.Field lock=RoomSession.class.getDeclaredField("lock");
        java.lang.reflect.Field clientField=RoomSession.class.getDeclaredField("client");
        java.lang.reflect.Method guard=RoomSession.class.getDeclaredMethod(
            "originalObjectiveCompletionCurrentLocked",RoomStoryWire.Ticket.class,
            RoomObjectiveChunks.Snapshot.class);
        lock.setAccessible(true);clientField.setAccessible(true);guard.setAccessible(true);
        synchronized(lock.get(guest)){
            RoomTls.Client client=(RoomTls.Client)clientField.get(guest);
            java.lang.reflect.Field lifecycle=RoomTls.Client.class.getDeclaredField("lifecycle");
            java.lang.reflect.Field completion=RoomTls.Client.class.getDeclaredField("objectiveSnapshot");
            java.lang.reflect.Field stamp=RoomTls.Client.class.getDeclaredField("objectiveSnapshotAtNs");
            java.lang.reflect.Field view=RoomTls.Client.class.getDeclaredField("view");
            for(java.lang.reflect.Field field:new java.lang.reflect.Field[]{lifecycle,completion,stamp,view})
                field.setAccessible(true);
            synchronized(lifecycle.get(client)){
                RoomObjectiveChunks.Snapshot selected=(RoomObjectiveChunks.Snapshot)completion.get(client);
                long saved=stamp.getLong(client);
                Object savedView=view.get(client);
                ok(selected!=null,"actual TLS completion");
                try{
                    stamp.setLong(client,System.nanoTime());
                    ok((Boolean)guard.invoke(guest,ticket,selected),"final selection current");
                    for(long invalid:new long[]{0L,System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                                                System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
                        stamp.setLong(client,invalid);
                        ok(!(Boolean)guard.invoke(guest,ticket,selected),"final completion age invalid");
                        ok(guest.readHostObjectivesFromGameThread()==null,"read rejects invalid completion age");
                        ok(!guest.isHostObjectiveSnapshotCurrentFromGameThread(episode,selected),"consume rejects invalid completion age");
                        ok(guest.scopedHostObjectivesFromGameThread(episode,ticket.mission,ticket.stage,
                            ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,slot,ticket.participants)==null,
                            "scoped read rejects invalid completion age");
                    }
                    stamp.setLong(client,System.nanoTime());
                    completion.set(client,null);
                    ok(!(Boolean)guard.invoke(guest,ticket,selected),"missing completion revokes selection");
                    completion.set(client,selected);
                    view.set(client,null);
                    ok(!(Boolean)guard.invoke(guest,ticket,selected),"missing roster revokes selection");
                    view.set(client,savedView);
                    ok((Boolean)guard.invoke(guest,ticket,selected),"restored selection current");
                }finally{
                    completion.set(client,selected);stamp.setLong(client,saved);view.set(client,savedView);
                }
                ok(guest.storyStatus().committed&&ticket.same(guest.storyStatus().ticket),"COMMIT preserved");
            }
        }
    }
    // Ordinary positive room lifecycle: one guest cannot read its optional
    // local objective table yet, while another has independently bound IDs.
    // All callbacks and records are synthetic. No invalid wire input,
    // forged authority, native writes or original engine are involved.
    private static void checkOptionalObjectiveSource(RoomSession.IdentitySource identity,
                                                     InetAddress loop) throws Exception {
        try(RoomSession host=RoomSession.create();
            RoomSession missing=RoomSession.create();
            RoomSession bound=RoomSession.create()) {
            AtomicInteger sent=new AtomicInteger();
            AtomicBoolean unavailable=new AtomicBoolean();
            host.setReporter(code->{
                if("OBJECTIVE_HOST_FIRST_PART_SENT".equals(code))sent.incrementAndGet();
            });
            missing.setReporter(code->{
                if("OBJECTIVE_GUEST_SOURCE_UNAVAILABLE_AT_READY".equals(code))
                    unavailable.set(true);
            });
            host.startHost(identity,loop,0,"Host","OptionalObjectives");
            until("optional host",()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            String address="127.0.0.1:"+host.snapshot().port;
            String fingerprint=host.snapshot().fingerprint;
            missing.join(address,fingerprint,"GuestWithoutTable");
            bound.join(address,fingerprint,"GuestWithTable");
            RoomSession[] guests={missing,bound};
            until("optional roster",()->{
                if(host.snapshot().roster.players.size()!=3)return false;
                for(RoomSession g:guests)if(g.snapshot().phase!=RoomSession.Phase.JOINED||
                    g.snapshot().roster.players.size()!=3)return false;
                return true;
            });
            ok(host.bindStoryGameThread(),"optional host thread");
            for(RoomSession g:guests)ok(g.bindStoryGameThread(),"optional guest thread");
            ok(host.requestTwoPhoneFirstStageFromLobby(),"optional PREPARE");
            RoomStoryWire.Ticket ticket=host.storyStatus().ticket;
            until("optional prepared",()->{
                for(RoomSession g:guests){
                    RoomStoryWire.Ticket t=g.storyStatus().ticket;
                    if(t==null||!t.same(ticket))return false;
                }
                return true;
            });
            ok(host.observeOriginalStageIdentityFromGameThread(1,0,1),"optional host stage");
            ok(host.attestOriginalRunningSceneFromGameThread(1,0,1,0,0,0,0,0)==1,
                "optional host source READY");
            for(int i=0;i<guests.length;i++){
                RoomSession g=guests[i];
                int episode=10+i;
                ok(g.observeOriginalStageIdentityFromGameThread(episode,0,1),
                    "optional guest stage");
                RoomWire.State roster=g.snapshot().roster;
                int slot=RoomWire.storySlot(roster,roster.self);
                byte[] local=i==0?null:compactIds(1);
                ok(g.attestOriginalRunningSceneIdsFromGameThread(episode,0,1,
                    ticket.sceneEpoch,(int)ticket.rosterRevision,
                    (int)(ticket.token>>>32),(int)ticket.token,slot,local)==2,
                    "optional guest source READY");
            }
            ok(unavailable.get(),"missing local table explicitly disabled at queued READY");
            until("optional COMMIT",()->host.storyStatus().committed&&
                missing.storyStatus().committed&&bound.storyStatus().committed);
            ok(host.publishOriginalHostObjectiveSnapshotFromGameThread(1,1,records(1,1)),
                "ordinary host objective publication");
            // One record => one chunk per peer. Wait until the real host
            // writer has sent both chunks, then send ordinary world values.
            // TCP ordering on each connection proves later world receipt
            // cannot bypass the earlier objective chunk.
            until("optional objective sent to both",()->sent.get()==2);
            until("bound guest receives objective",()->{
                bound.observeOriginalStageIdentityFromGameThread(11,0,1);
                return allReceived(new RoomSession[]{bound},1,1,1);
            });
            List<RoomWorldSnapshotWire.Avatar> avatars=Arrays.asList(
                new RoomWorldSnapshotWire.Avatar(1,0,0,0,0,0),
                new RoomWorldSnapshotWire.Avatar(2,75,0,0,0,0),
                new RoomWorldSnapshotWire.Avatar(3,150,0,0,0,0));
            final int[] tick={0};
            until("ordinary world continues for both",()->{
                ok(host.storyStatus().committed&&missing.storyStatus().committed&&
                    bound.storyStatus().committed,"optional room remains committed");
                ok(missing.snapshot().phase==RoomSession.Phase.JOINED&&
                    missing.snapshot().roster.players.size()==3,"optional guest remains joined");
                if(missing.readHostWorldFromGameThread()!=null&&
                    bound.readHostWorldFromGameThread()!=null)return true;
                ok(host.publishWorldSnapshotFromGameThread(++tick[0],avatars),
                    "ordinary world publication after objective chunks");
                return false;
            });
            ok(missing.readHostObjectivesFromGameThread()==null,
                "no objective values without local binding");
            ok(!missing.bindOriginalObjectiveIdsFromGameThread(10,ids(1)),
                "no late binding on this ticket");
            System.out.println("OBJECTIVE_OPTIONAL_SOURCE_ROOM_CONTINUES_PASS "+
                "bound guest receives values; unbound guest remains joined; "+
                "both receive later world snapshot; SYNTHETIC SOURCE ONLY");
        }
    }

    // Real TLS, same observed HOST episode, two separately committed tickets.
    // The JNI capture uses existing local ticket words, never network IDs.
    private static void checkScopedHostPublication(RoomSession.IdentitySource identity,
                                                   InetAddress loop)throws Exception{
        try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
            host.startHost(identity,loop,0,"Host","Scoped objectives");
            until("scoped host",()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
            until("scoped roster",()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
                guest.snapshot().roster.players.size()==2&&host.snapshot().roster.players.size()==2);
            ok(host.bindStoryGameThread()&&guest.bindStoryGameThread(),"scope threads");
            int[] previous=null;
            for(int epoch=1;epoch<=2;epoch++){
                RoomStoryWire.Ticket ticket=host.prepareStoryFromGameThread(0,1,epoch);
                until("scoped PREPARE",()->ticket.same(guest.storyStatus().ticket));
                host.observeOriginalStageIdentityFromGameThread(50,0,1);
                int episode=60+epoch;
                guest.observeOriginalStageIdentityFromGameThread(episode,0,1);
                ok(host.captureOriginalHostPropTicketFromGameThread(50,0,1).length==0,
                    "uncommitted capture denied");
                ok(host.attestOriginalRunningSceneFromGameThread(50,0,1,0,0,0,0,0)==1,
                    "scoped host source READY");
                ok(guest.attestOriginalRunningSceneIdsFromGameThread(episode,0,1,
                    ticket.sceneEpoch,(int)ticket.rosterRevision,(int)(ticket.token>>>32),
                    (int)ticket.token,2,compactIds(1))==2,"scoped guest source READY");
                until("scoped COMMIT",()->host.storyStatus().committed&&guest.storyStatus().committed);
                host.observeOriginalStageIdentityFromGameThread(50,0,1);
                int[] captured=host.captureOriginalHostPropTicketFromGameThread(50,0,1);
                ok(captured.length==9&&captured[0]==ticket.sceneEpoch,"exact captured host scope");
                byte[] invalid=records(1,9);
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(null,50,0,1,1,invalid),
                    "missing expected");
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(
                    Arrays.copyOf(captured,8),50,0,1,1,invalid),"short expected");
                for(int i=0;i<9;i++){
                    int[] wrong=captured.clone();wrong[i]^=1;
                    ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(wrong,50,0,1,1,invalid),
                        "changed exact host ticket word "+i);
                }
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,51,0,1,1,invalid),
                    "wrong episode");
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,1,1,1,invalid),
                    "wrong level");
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,2,1,invalid),
                    "wrong stage");
                if(previous!=null)
                    ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(previous,50,0,1,1,invalid),
                        "old exact scope cannot publish after same-episode replacement COMMIT");
                final int seed=epoch;
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,1,1,invalid,
                    System.nanoTime()-TimeUnit.SECONDS.toNanos(16)),"expired Java objective source");
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,1,1,invalid,
                    System.nanoTime()+TimeUnit.SECONDS.toNanos(5)),"future Java objective source");
                for(int age:new int[]{-1,15001,14999})
                    ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,1,1,invalid,
                        System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(5),age),"invalid/combined expired native age "+age);
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,1,1,invalid,
                    System.nanoTime()+TimeUnit.SECONDS.toNanos(1),15000),"future callback");
                ok(!host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(null,50,0,1,1,invalid,
                    System.nanoTime(),1),"no native scope");
                ok(host.publishScopedOriginalHostObjectiveSnapshotFromGameThread(captured,50,0,1,1,records(1,seed),
                    System.nanoTime(),1),"current source still accepts first sequence");
                until("scoped objectives received",()->{
                    guest.observeOriginalStageIdentityFromGameThread(episode,0,1);
                    RoomObjectiveChunks.Snapshot value=guest.readHostObjectivesFromGameThread();
                    return value!=null&&ticket.same(value.ticket)&&value.sequence==1&&
                        Arrays.equals(value.records(),records(1,seed));
                });
                previous=captured;
                if(epoch==1){
                    ok(host.cancelStoryFromGameThread(),"cancel first scoped ticket");
                    until("scoped ABORT",()->guest.storyStatus().ticket==null);
                }
            }
            System.out.println("ORIGINAL_HOST_OBJECTIVE_CAPTURED_TICKET_TLS_PASS exact nine words, wrong source and retired same-episode ticket refused; fresh sequence received under replacement COMMIT; synthetic only");
            System.out.println("ORIGINAL_HOST_OBJECTIVE_JAVA_SOURCE_QUEUE_CLOCK_PASS scoped session old/future stamp refused before sequence, current source reaches guest; synthetic only");
            System.out.println("ORIGINAL_HOST_OBJECTIVE_NATIVE_JAVA_BUDGET_PASS invalid/combined expired/future source rejected without consuming sequence, fresh same sequence reaches exact ticket; synthetic only");
        }
    }

    public static void main(String[] args) throws Exception {
        SSLContext tls=TlsRoomTest.host(Paths.get(args[0]));
        byte[] pin=TlsRoomTest.fingerprint(Paths.get(args[0]));
        RoomSession.IdentitySource identity=()->new RoomSession.HostIdentity(tls,pin);
        InetAddress loop=InetAddress.getByName("127.0.0.1");
        try(RoomSession host=RoomSession.create();
            RoomSession g2=RoomSession.create();
            RoomSession g3=RoomSession.create();
            RoomSession g4=RoomSession.create()) {
            RoomSession[] guests={g2,g3,g4};
            host.startHost(identity,loop,0,"Host","Objectives");
            until("hosting",()->host.snapshot().phase==RoomSession.Phase.HOSTING);
            String address="127.0.0.1:"+host.snapshot().port;
            String fingerprint=host.snapshot().fingerprint;
            for(int i=0;i<3;i++)guests[i].join(address,fingerprint,"Guest"+(i+2));
            until("roster",()->{
                if(host.snapshot().roster.players.size()!=4)return false;
                for(RoomSession g:guests)if(g.snapshot().phase!=RoomSession.Phase.JOINED||
                    g.snapshot().roster.players.size()!=4)return false;
                return true;
            });
            ok(host.bindStoryGameThread(),"host thread");
            for(RoomSession g:guests)ok(g.bindStoryGameThread(),"guest thread");
            byte[][] expected=ids(4096);
            ok(!g2.bindOriginalObjectiveIdsFromGameThread(61,expected),"no PREPARE/source");
            ok(g2.readHostObjectivesFromGameThread()==null,"uncommitted objective absent");
            passed("no_prepared_source_no_values");

            ok(host.requestTwoPhoneFirstStageFromLobby(),"host PREPARE");
            RoomStoryWire.Ticket ticket=host.storyStatus().ticket;
            until("guest PREPARE",()->{
                for(RoomSession g:guests){
                    RoomStoryWire.Ticket t=g.storyStatus().ticket;
                    if(t==null||!t.same(ticket))return false;
                }
                return true;
            });
            ok(host.observeOriginalStageIdentityFromGameThread(50,0,1),"host source");
            for(int i=0;i<3;i++) {
                RoomSession g=guests[i];int episode=61+i;
                ok(!g.bindOriginalObjectiveIdsFromGameThread(episode,expected),"source required");
                ok(g.observeOriginalStageIdentityFromGameThread(episode,0,1),"local source");
                ok(!g.bindOriginalObjectiveIdsFromGameThread(episode+1,expected),"episode mismatch");
                 if(i!=0) {
                     byte[][] own=ids(4096);
                     ok(g.bindOriginalObjectiveIdsFromGameThread(episode,own),"independent bound");
                     own[0][7]^=1;
                     ok(!g.bindOriginalObjectiveIdsFromGameThread(episode,ids(4096)),"no rebinding");
                 }
            }
            AtomicBoolean crossThreadAccepted=new AtomicBoolean();
            Thread foreign=new Thread(()->{
                crossThreadAccepted.set(g2.bindOriginalObjectiveIdsFromGameThread(61,ids(4096))||
                    g2.readHostObjectivesFromGameThread()!=null);
            },"synthetic-non-game-thread");
            foreign.start();foreign.join();
            ok(!crossThreadAccepted.get(),"game-thread fence");
            passed("independent_pre_ready_binding_and_thread_fence");

            ok(host.attestOriginalRunningSceneFromGameThread(50,0,1,0,0,0,0,0)==1,
                "source host READY");
            for(int i=0;i<3;i++) {
                int slot=RoomWire.storySlot(guests[i].snapshot().roster,
                                             guests[i].snapshot().roster.self);
                byte[] local=null;
                if(i==0) {
                    // The wrong signed key must not bind the local table
                    // ahead of the real native running-scene callback.
                    byte[] wrong=compactIds(4096);
                    wrong[7]=1;
                    ok(g2.attestOriginalRunningSceneIdsFromGameThread(61,0,1,
                        ticket.sceneEpoch,(int)ticket.rosterRevision,
                        (int)(ticket.token>>>32),(int)ticket.token^1,slot,wrong)==0,
                        "wrong token cannot bind or send READY");
                    local=compactIds(4096);
                }
                ok(guests[i].attestOriginalRunningSceneIdsFromGameThread(61+i,0,1,
                    ticket.sceneEpoch,(int)ticket.rosterRevision,
                    (int)(ticket.token>>>32),(int)ticket.token,slot,local)==2,
                    "source guest READY");
            }
            until("COMMIT",()->{
                if(!host.storyStatus().committed)return false;
                for(RoomSession g:guests)if(!g.storyStatus().committed)return false;
                return true;
            });
            ok(!g3.bindOriginalObjectiveIdsFromGameThread(62,expected),"no late rebind");
            ok(!host.publishOriginalHostObjectiveSnapshotFromGameThread(51,1,records(4096,0)),
               "wrong host source");
            rejectHostObjectiveSourceAge(host);
            byte[] offered=records(4096,0);
            ok(host.publishOriginalHostObjectiveSnapshotFromGameThread(50,1,offered),
               "verified host synthetic source offer");
            Arrays.fill(offered,(byte)0);
            until("all objective values",()->{
                host.observeOriginalStageIdentityFromGameThread(50,0,1);
                for(int i=0;i<3;i++)guests[i].observeOriginalStageIdentityFromGameThread(61+i,0,1);
                return allReceived(guests,1,4096,0);
            });
            passed("four_session_tls_4096_exact_complete_values");
            System.out.println("ORIGINAL_OBJECTIVE_COMPACT_BINDING_TLS_PASS independent eight-byte IDs, wrong token refused, 4096 records on all three guests; synthetic only");
            for(int i=0;i<3;i++){
                RoomWire.State roster=guests[i].snapshot().roster;
                checkFinalObjectiveCompletion(guests[i],ticket,61+i,
                    RoomWire.storySlot(roster,roster.self));
            }
            System.out.println("ORIGINAL_OBJECTIVE_FINAL_COMPLETION_TLS_PASS exact current completion, missing/future/expired stamp and missing roster rejected on three guests; synthetic only");

            RoomObjectiveChunks.Snapshot retained=g2.readHostObjectivesFromGameThread();
            RoomWire.State guestState=g2.snapshot().roster;
            int guestSlot=RoomWire.storySlot(guestState,guestState.self);
            int differentSlot=guestSlot==2?3:2;
            rejectGuestObjectiveSourceAge(g2,retained,ticket,guestSlot);
            ok(allReceived(guests,1,4096,0),"all guest values remain exact after source fixture");
            System.out.println("ORIGINAL_OBJECTIVE_LOCAL_SOURCE_SCOPE_TLS_PASS host invalid age cannot consume sequence; guest invalid age cannot read or consume retained completion; synthetic source only");
            ok(g2.scopedHostObjectivesFromGameThread(61,0,1,ticket.sceneEpoch,
                (int)ticket.rosterRevision,ticket.token,guestSlot,ticket.participants)==retained,
                "current exact native scope");
            ok(g2.scopedHostObjectivesFromGameThread(61,0,1,ticket.sceneEpoch,
                (int)ticket.rosterRevision,ticket.token^1,guestSlot,ticket.participants)==null,
                "wrong native token");
            ok(g2.scopedHostObjectivesFromGameThread(61,0,1,ticket.sceneEpoch,
                (int)ticket.rosterRevision,ticket.token,differentSlot,ticket.participants)==null,
                "wrong native slot");
            ok(g2.isHostObjectiveSnapshotCurrentFromGameThread(61,retained),"fresh consume");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(62,retained),"wrong local episode");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(61,null),"null consume");
            AtomicBoolean foreignConsume=new AtomicBoolean(true);
            Thread consumer=new Thread(()->foreignConsume.set(
                g2.isHostObjectiveSnapshotCurrentFromGameThread(61,retained)));
            consumer.start();consumer.join();
            ok(!foreignConsume.get(),"retained consume thread fence");
            // Keep the local scene witness fresh while the complete snapshot
            // ages. Render callbacks/reads must never renew snapshot freshness.
            long expiry=System.nanoTime()+TimeUnit.MILLISECONDS.toNanos(3200);
            while(System.nanoTime()<expiry){
                for(int i=0;i<3;i++)guests[i].observeOriginalStageIdentityFromGameThread(61+i,0,1);
                g2.readHostObjectivesFromGameThread();
                Thread.sleep(20);
            }
            for(RoomSession g:guests)ok(g.readHostObjectivesFromGameThread()==null,
                "delayed complete snapshot expires despite fresh scene");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(61,retained),"delayed retained consume");
            host.observeOriginalStageIdentityFromGameThread(50,0,1);
            ok(host.publishOriginalHostObjectiveSnapshotFromGameThread(50,2,records(4096,1)),"fresh recovery");
            until("fresh recovery received",()->{
                for(int i=0;i<3;i++)guests[i].observeOriginalStageIdentityFromGameThread(61+i,0,1);
                return allReceived(guests,2,4096,1);
            });
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(61,retained),"superseded consume");
            RoomObjectiveChunks.Snapshot beforeScene=g2.readHostObjectivesFromGameThread();
            RoomObjectiveChunks.Snapshot beforeNewer=g3.readHostObjectivesFromGameThread();
            ok(g3.isHostObjectiveSnapshotCurrentFromGameThread(62,beforeNewer),"new sample consumable");
            passed("consume_ttl_episode_thread_and_fresh_recovery");

            ok(g2.retireOriginalSceneUnloadFromGameThread(61,0,1),"positive guest unload");
            ok(g2.readHostObjectivesFromGameThread()==null,"unload revokes current read");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(61,beforeScene),"unload revokes retained completion");
            ok(!g2.observeOriginalStageIdentityFromGameThread(61,0,1),"unloaded episode cannot refresh");
            ok(g2.storyStatus().committed&&host.storyStatus().committed,"local unload does not cancel story");
            ok(g3.readHostObjectivesFromGameThread()!=null&&g4.readHostObjectivesFromGameThread()!=null,
               "other guests retain own objective source");
            System.out.println("ORIGINAL_GUEST_UNLOAD_OBJECTIVE_SCOPE_TLS_PASS local unload revokes only one guest before new launch");
            ok(g2.observeOriginalStageIdentityFromGameThread(100,0,1),
               "new local episode even with same mission and stage");
            ok(g2.readHostObjectivesFromGameThread()==null,"revoked read");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(61,beforeScene),"retained scene revoke");
            ok(!g2.isHostObjectiveSnapshotCurrentFromGameThread(100,beforeScene),"new episode cannot revive retained");
            ok(!g2.bindOriginalObjectiveIdsFromGameThread(100,ids(4096)),
               "no same-ticket identity reset after source change");
            ok(g2.storyStatus().committed,"room connection stays committed");
            ok(g3.readHostObjectivesFromGameThread()!=null&&
               g4.readHostObjectivesFromGameThread()!=null,
               "other guest values remain independent");
            passed("new_local_episode_revokes_one_guest_only");

            host.observeOriginalStageIdentityFromGameThread(50,0,1);
            ok(host.publishOriginalHostObjectiveSnapshotFromGameThread(50,3,records(4096,1)),
               "next host sample");
            until("unaffected guests progress",()->{
                host.observeOriginalStageIdentityFromGameThread(50,0,1);
                g3.observeOriginalStageIdentityFromGameThread(62,0,1);
                g4.observeOriginalStageIdentityFromGameThread(63,0,1);
                RoomObjectiveChunks.Snapshot a=g3.readHostObjectivesFromGameThread();
                RoomObjectiveChunks.Snapshot b=g4.readHostObjectivesFromGameThread();
                return a!=null&&b!=null&&a.sequence==3&&b.sequence==3&&
                    Arrays.equals(a.records(),records(4096,1))&&
                    Arrays.equals(b.records(),records(4096,1));
            });
            ok(g2.readHostObjectivesFromGameThread()==null,
               "late old chunks do not restore revoked values");
            ok(g2.snapshot().phase==RoomSession.Phase.JOINED,
               "revoked objective does not disconnect lobby");
            passed("revoked_inflight_parts_ignored_room_stays_live");

            ok(!g3.isHostObjectiveSnapshotCurrentFromGameThread(62,beforeNewer),"new completion supersedes still fresh retained sample");
            RoomObjectiveChunks.Snapshot beforeAbort=g3.readHostObjectivesFromGameThread();
            ok(g3.isHostObjectiveSnapshotCurrentFromGameThread(62,beforeAbort),"current before abort");
            RoomObjectiveChunks.Snapshot beforeMission=g4.readHostObjectivesFromGameThread();
            ok(g4.isHostObjectiveSnapshotCurrentFromGameThread(63,beforeMission),"current before mission change");
            ok(g4.observeOriginalStageIdentityFromGameThread(101,1,2),"different local mission");
            ok(!g4.isHostObjectiveSnapshotCurrentFromGameThread(63,beforeMission),"old mission consume");
            ok(!g4.isHostObjectiveSnapshotCurrentFromGameThread(101,beforeMission),"new mission cannot reuse old values");
            passed("different_local_mission_revokes_retained_completion");
            ok(host.cancelStoryFromGameThread(),"abort current ticket");
            until("all aborted",()->{
                for(RoomSession g:guests)if(g.storyStatus().ticket!=null)return false;
                return true;
            });
            for(RoomSession g:guests)ok(g.readHostObjectivesFromGameThread()==null,
                                         "abort invalidates reads");
            ok(!g3.isHostObjectiveSnapshotCurrentFromGameThread(62,beforeAbort),"retained abort revoke");
            ok(!host.publishOriginalHostObjectiveSnapshotFromGameThread(50,4,records(4096,2)),
               "no post abort publication");
            passed("abort_revokes_all_objective_reads");

            RoomStoryWire.Ticket next=host.prepareStoryFromGameThread(0,1,
                                                  ticket.sceneEpoch+1);
            ok(!ticket.same(next),"new ticket differs");
            ok(!g3.isHostObjectiveSnapshotCurrentFromGameThread(62,beforeAbort),"new ticket cannot revive retained");
            until("new prepared",()->{
                for(RoomSession g:guests){
                    RoomStoryWire.Ticket t=g.storyStatus().ticket;
                    if(t==null||!t.same(next))return false;
                }
                return true;
            });
            for(int i=0;i<3;i++){
                int episode=201+i;
                RoomSession g=guests[i];
                ok(g.observeOriginalStageIdentityFromGameThread(episode,0,1),
                   "fresh original game episode on new ticket");
                ok(g.bindOriginalObjectiveIdsFromGameThread(episode,ids(1)),
                   "new ticket independent binding");
            }
            ok(!host.reportSceneLoadedFromGameThread(0,1,next.sceneEpoch),"host waits again");
            for(RoomSession g:guests)
                ok(g.reportSceneLoadedFromGameThread(0,1,next.sceneEpoch),
                   "new synthetic guest READY");
            until("new commit",()->{
                if(!host.storyStatus().committed)return false;
                for(RoomSession g:guests)if(!g.storyStatus().committed)return false;
                return true;
            });
            // Native ready witness for this fresh ticket must be independent:
            // a first COMMIT alone never authorizes objective game-thread reads.
            for(RoomSession g:guests)
                ok(g.readHostObjectivesFromGameThread()==null,
                    "new commit not an original scene attestation");
            passed("new_ticket_rebind_requires_fresh_native_attestation");
        }
        checkOptionalObjectiveSource(identity,loop);
        checkScopedHostPublication(identity,loop);
        ok(cases==9,"expected scenario cardinality");
        System.out.println("OBJECTIVE_SESSION_REAL_TLS_PASS scenarios=9 guests=3 records=4096 SYNTHETIC_STAGE_AND_IDS_NO_ANDROID_ENGINE");
    }
}
