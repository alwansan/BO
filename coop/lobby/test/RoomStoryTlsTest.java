package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/** Real encrypted loopback SOCKETS; story frames only, no game scene or actor. */
public final class RoomStoryTlsTest {
    static void ok(boolean v){if(!v)throw new AssertionError("TLS story preflight");}
    interface Condition {boolean ready()throws Exception;}
    static void until(Condition predicate)throws Exception{
        long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(8);
        while(!predicate.ready()){
            if(System.nanoTime()>deadline)throw new AssertionError("Story handshake timeout");
            Thread.sleep(15);
        }
    }
    // The only independent producer used to be PONG. Exercise its actual
    // queue-admission helper while the server monitor reserves two slots.
    // The worker must wait, not consume a reserved slot or reorder PREPARE.
    private static void heartbeatRespectsControlReservation()throws Exception{
        Object monitor=new Object();
        java.util.concurrent.ArrayBlockingQueue<byte[]> queue=
            new java.util.concurrent.ArrayBlockingQueue<>(8);
        byte[] previous={1},roster={2},prepare={3},pong=RoomWire.pulse(RoomWire.PONG,1);
        for(int i=0;i<6;i++)ok(queue.offer(previous));
        java.util.concurrent.CountDownLatch attempting=new java.util.concurrent.CountDownLatch(1);
        java.util.concurrent.atomic.AtomicReference<Boolean> admitted=
            new java.util.concurrent.atomic.AtomicReference<>();
        Thread worker=new Thread(()->{
            attempting.countDown();
            admitted.set(RoomTls.offerHostHeartbeat(monitor,queue,pong));
        },"heartbeat-reservation-fixture");
        worker.setDaemon(true);
        synchronized(monitor){
            ok(queue.remainingCapacity()==2);
            worker.start();
            ok(attempting.await(2,TimeUnit.SECONDS));
            until(()->worker.getState()==Thread.State.BLOCKED||admitted.get()!=null);
            ok(worker.getState()==Thread.State.BLOCKED&&admitted.get()==null);
            ok(queue.remainingCapacity()==2);
            ok(queue.offer(roster)&&queue.offer(prepare));
        }
        worker.join(2000);
        ok(!worker.isAlive()&&Boolean.FALSE.equals(admitted.get()));
        for(int i=0;i<6;i++)ok(queue.poll()==previous);
        // Independent writer removal frees space, not a second producer.
        ok(RoomTls.offerHostHeartbeat(monitor,queue,pong));
        ok(queue.poll()==roster&&queue.poll()==prepare&&queue.poll()==pong&&queue.isEmpty());
        System.out.println("HOST_CONTROL_HEARTBEAT_RESERVATION_PASS PONG cannot steal reserved PREPARE capacity; FIFO and full-queue rejection retained; synthetic only");
    }
    // Actual writer selection helper with bounded, independent control and
    // latest-value lanes. A pending control must not destroy an unsent pose.
    private static void worldSelectionRespectsControl()throws Exception{
        writerWakeup();
        Object monitor=new Object();
        java.util.concurrent.ArrayBlockingQueue<byte[]> control=
            new java.util.concurrent.ArrayBlockingQueue<>(8);
        java.util.concurrent.atomic.AtomicReference<byte[]> latest=
            new java.util.concurrent.atomic.AtomicReference<>();
        byte[] world1={1},world2={2},world3={3},pong=RoomWire.pulse(RoomWire.PONG,1);
        synchronized(monitor){
            latest.set(world1);
            ok(RoomTls.offerHostHeartbeat(monitor,control,pong));
            ok(RoomTls.takeHostWorldFrame(monitor,control,latest)==null&&latest.get()==world1);
            // Conflation still applies while a control is pending.
            latest.set(world2);
            ok(RoomTls.takeHostWorldFrame(monitor,control,latest)==null&&latest.get()==world2);
        }
        ok(control.poll()==pong);
        ok(RoomTls.takeHostWorldFrame(monitor,control,latest)==world2&&latest.get()==null);
        ok(RoomTls.takeHostWorldFrame(monitor,control,latest)==null);
        synchronized(monitor){
            latest.set(world3);
            ok(RoomTls.offerHostHeartbeat(monitor,control,pong));
            latest.set(null); // existing story retirement clears the lane
        }
        ok(control.poll()==pong&&RoomTls.takeHostWorldFrame(monitor,control,latest)==null);
        System.out.println("HOST_WORLD_CONTROL_SELECTION_PASS pending control retains latest unsent value, conflation and retirement; synthetic only");
    }
    private static void writerWakeup()throws Exception{
        RoomTls.HostControlQueue queue=new RoomTls.HostControlQueue();
        java.util.concurrent.atomic.AtomicReference<byte[]> latest=
            new java.util.concurrent.atomic.AtomicReference<>();
        byte[] world={1},control={2};
        for(int mode=0;mode<3;mode++){
            latest.set(mode==2?world:null);
            java.util.concurrent.FutureTask<byte[]> read=new java.util.concurrent.FutureTask<>(
                ()->queue.awaitControl(latest,30000));
            Thread writer=new Thread(read);
            writer.start();
            try{
                if(mode!=2){
                    until(()->writer.getState()==Thread.State.TIMED_WAITING);
                    if(mode==0){
                        latest.set(world);
                        queue.worldPublished();
                    }else ok(queue.offer(control));
                }
                ok(read.get(2,TimeUnit.SECONDS)==(mode==1?control:null));
                ok(queue.remainingCapacity()==8&&latest.get()==(mode==1?null:world));
            }finally{
                writer.interrupt();
                writer.join(2000);
            }
        }
        for(int i=0;i<8;i++)ok(queue.offer(control));
        queue.worldPublished();
        ok(!queue.offer(control));
        for(int i=0;i<8;i++)ok(queue.awaitControl(latest,20)==control);
        ok(latest.get()==world&&queue.isEmpty());
        System.out.println("HOST_WRITER_WAKE_PASS pending and published worlds, FIFO and capacity");
    }
    // Explicit deterministic time and scope cases; no sleeps or game state.
    private static void retiredIngressContract()throws Exception{
        RoomTls.RetiredPeerIngress peer=new RoomTls.RetiredPeerIngress();
        RoomTls.RetiredPeerIngress unrelated=new RoomTls.RetiredPeerIngress();
        byte[] session=new byte[16];
        RoomStoryWire.Ticket pending=new RoomStoryWire.Ticket(session,1,1,0,0,1,3);
        RoomStoryWire.Ticket committed=new RoomStoryWire.Ticket(session,2,1,1,0,2,3);
        peer.remember(pending,false,false,0,0,100);
        ok(!unrelated.discardReady(pending,101));
        ok(!peer.discardInput(new RoomHumanInputWire.Input(pending,1,0,0,0,false,false),101));
        ok(!peer.discardEye(new RoomCameraEyeWire.Eye(pending,1,0,0,0,0,0,0,0),101));
        ok(peer.discardReady(pending,101));
        ok(!peer.discardReady(pending,102));
        peer.remember(committed,true,true,7,8,200);
        ok(!peer.discardReady(committed,201));
        ok(!peer.discardInput(new RoomHumanInputWire.Input(committed,7,0,0,0,false,false),201));
        ok(peer.discardInput(new RoomHumanInputWire.Input(committed,8,0,0,0,false,false),201));
        ok(!peer.discardInput(new RoomHumanInputWire.Input(committed,8,0,0,0,false,false),202));
        ok(!peer.discardEye(new RoomCameraEyeWire.Eye(committed,8,0,0,0,0,0,0,0),202));
        ok(peer.discardEye(new RoomCameraEyeWire.Eye(committed,9,0,0,0,0,0,0,0),5200));
        ok(!peer.discardEye(new RoomCameraEyeWire.Eye(committed,10,0,0,0,0,0,0,0),5201));
        RoomStoryWire.Ticket[] recent=new RoomStoryWire.Ticket[5];
        for(int i=0;i<recent.length;i++){
            recent[i]=new RoomStoryWire.Ticket(session,10+i,1,0,0,10+i,3);
            peer.remember(recent[i],false,false,0,0,5300+i);
        }
        ok(!peer.discardReady(recent[0],5310));
        for(int i=1;i<recent.length;i++)ok(peer.discardReady(recent[i],5310));
        RoomStoryWire.Ticket unknown=new RoomStoryWire.Ticket(session,99,1,0,0,14,3);
        ok(!peer.discardReady(unknown,5310));
        peer.remember(pending,false,false,0,0,5400);
        ok(!peer.discardReady(pending,5399)); // observed clock rollback
        ok(!peer.discardReady(pending,5401)); // no revival
        System.out.println("RETIRED_STORY_INGRESS_CONTRACT_PASS bounded per-socket scope, sequence, expiry, unknown/refused and rollback");
    }
    // A pinned TLS protocol fixture controls arrival order at the real server.
    // It does not run BLACK or modify production client workers.
    private static final class DelayedGuest implements AutoCloseable {
        final javax.net.ssl.SSLSocket socket;
        final java.io.DataInputStream in;
        final java.io.DataOutputStream out;
        final RoomWire.State joined;
        DelayedGuest(SSLContext context,InetAddress addr,int port)throws Exception{
            socket=(javax.net.ssl.SSLSocket)context.getSocketFactory().createSocket(addr,port);
            socket.setSoTimeout(5000);socket.setTcpNoDelay(true);socket.startHandshake();
            in=new java.io.DataInputStream(socket.getInputStream());
            out=new java.io.DataOutputStream(socket.getOutputStream());
            send(RoomWire.join(new RoomWire.Join("Delayed fixture",new byte[16])));
            RoomWire.Packet accepted=RoomWire.decode(RoomWire.read(in));
            ok(accepted.type==RoomWire.ACCEPT);
            joined=RoomWire.parseState(accepted);
        }
        void send(byte[] frame)throws Exception{RoomWire.write(out,frame);}
        RoomWire.Packet expect(int type)throws Exception{
            long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(8);
            while(System.nanoTime()<deadline){
                RoomWire.Packet p=RoomWire.decode(RoomWire.read(in));
                if(p.type==type)return p;
                ok(p.type==RoomWire.ROSTER);
            }
            throw new AssertionError("Delayed guest control deadline");
        }
        void expectStory(int type,RoomStoryWire.Ticket ticket)throws Exception{
            ok(RoomStoryWire.parse(expect(type)).same(ticket));
        }
        void ping(long seq)throws Exception{send(RoomWire.pulse(RoomWire.PING,seq));}
        void pong(long seq)throws Exception{ok(RoomWire.parsePulse(expect(RoomWire.PONG))==seq);}
        @Override public void close()throws java.io.IOException{socket.close();}
    }
    // JVM-only monitor contention fixture: locate the actual TLS reader
    // blocked on the exact server monitor, not a writer/timer or a guessed delay.
    private static boolean readerWaitingOn(Object monitor){
        java.lang.management.ThreadMXBean threads=java.lang.management.ManagementFactory.getThreadMXBean();
        for(java.lang.management.ThreadInfo info:threads.getThreadInfo(threads.getAllThreadIds(),16)){
            if(info==null||info.getThreadState()!=Thread.State.BLOCKED||
               info.getLockOwnerId()!=Thread.currentThread().getId()||info.getLockInfo()==null||
               info.getLockInfo().getIdentityHashCode()!=System.identityHashCode(monitor))continue;
            for(StackTraceElement frame:info.getStackTrace())
                if(frame.getClassName().equals(RoomTls.Server.class.getName())&&
                   frame.getMethodName().equals("serve"))return true;
        }
        return false;
    }
    private static void hostReceiptBeforeMonitor(SSLContext hostContext,SSLContext guestContext,
                                                 InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Receipt clock");
            DelayedGuest guest=new DelayedGuest(guestContext,loop,host.port())){
            RoomStoryWire.Ticket exact=host.prepareStory(0,1,71);
            guest.expectStory(RoomWire.STORY_PREPARE,exact);
            ok(!host.hostSceneLoaded(0,1,71));
            guest.send(RoomStoryWire.encode(RoomWire.STORY_READY,exact));
            guest.expectStory(RoomWire.STORY_COMMIT,exact);
            ok(host.storyCommitted());
            guest.ping(1);guest.pong(1);
            java.lang.reflect.Field field=RoomTls.Server.class.getDeclaredField("lock");
            field.setAccessible(true);
            Object monitor=field.get(host);
            synchronized(monitor){
                guest.send(RoomHumanInputWire.encode(exact,1,900,0,0,true,true));
                until(()->readerWaitingOn(monitor));
                Thread.sleep(400);
            }
            guest.ping(2);guest.pong(2);
            ok(host.drainLatestTrustedInputs(exact).isEmpty());
            synchronized(monitor){
                guest.send(RoomCameraEyeWire.encode(exact,1,100,200,300,400,500,600,0));
                until(()->readerWaitingOn(monitor));
                Thread.sleep(400);
            }
            guest.ping(3);guest.pong(3);
            ok(host.latestVerifiedCameraEyes().isEmpty());
            // Same authenticated socket and same COMMIT recover with the next
            // sequence. Expiry is not a disconnect or a new story.
            guest.send(RoomHumanInputWire.encode(exact,2,300,0,0,false,true));
            guest.send(RoomCameraEyeWire.encode(exact,2,11,22,33,44,55,66,0));
            guest.ping(4);guest.pong(4);
            java.util.List<RoomTls.Server.TrustedInput> input=host.drainLatestTrustedInputs(exact);
            java.util.List<RoomTls.Server.TrustedEye> eyes=host.latestVerifiedCameraEyes();
            ok(input.size()==1&&input.get(0).value.sequence==2&&input.get(0).peerId==guest.joined.self);
            ok(eyes.size()==1&&eyes.get(0).camera.sequence==2&&eyes.get(0).peerId==guest.joined.self);
            ok(host.storyCommitted()&&exact.same(host.storyTicket())&&host.snapshot().players.size()==2);
        }
        System.out.println("HOST_GUEST_RECEIPT_BEFORE_MONITOR_TLS_PASS expired input/eye blocked on server monitor not renewed; fresh next sequences on same socket and ticket; synthetic only");
    }
    private static void delayedStoryIngress(SSLContext hostContext,SSLContext guestContext,
                                            InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Transitions");
            DelayedGuest guest=new DelayedGuest(guestContext,loop,host.port())){
            int id=guest.joined.self;
            long revision=guest.joined.revision;
            RoomStoryWire.Ticket old=host.prepareStory(0,1,41);
            guest.expectStory(RoomWire.STORY_PREPARE,old);
            ok(!host.hostSceneLoaded(0,1,41));
            ok(host.cancelStory());
            RoomStoryWire.Ticket next=host.prepareStory(1,0,42);
            // Old READY reaches host after ABORT, before guest reads ABORT.
            // PONG proves the same socket processed it, not a reconnection.
            guest.send(RoomStoryWire.encode(RoomWire.STORY_READY,old));
            guest.ping(1);
            guest.expectStory(RoomWire.STORY_ABORT,old);
            guest.expectStory(RoomWire.STORY_PREPARE,next);
            guest.pong(1);
            ok(next.same(host.storyTicket())&&!host.storyCommitted()&&host.storyProgress().readyMask==0);
            ok(!host.hostSceneLoaded(1,0,42));
            guest.send(RoomStoryWire.encode(RoomWire.STORY_READY,next));
            guest.expectStory(RoomWire.STORY_COMMIT,next);
            ok(host.storyCommitted());
            guest.send(RoomHumanInputWire.encode(next,1,200,0,0,true,false));
            guest.send(RoomCameraEyeWire.encode(next,1,10,20,30,40,50,60,0));
            guest.ping(2);guest.pong(2);
            // Read accepted values before aborting; the retained ingress
            // tombstone must preserve sequence watermarks, not these values.
            java.util.List<RoomTls.Server.TrustedInput> first=host.drainLatestTrustedInputs();
            ok(first.size()==1&&first.get(0).peerId==id&&first.get(0).value.matches(next));
            ok(host.latestVerifiedCameraEyes().size()==1);
            ok(host.cancelStory());
            RoomStoryWire.Ticket latest=host.prepareStory(2,1,43);
            guest.send(RoomHumanInputWire.encode(next,2,900,0,0,true,true));
            guest.send(RoomCameraEyeWire.encode(next,2,100,200,300,400,500,600,0));
            guest.ping(3);
            guest.expectStory(RoomWire.STORY_ABORT,next);
            guest.expectStory(RoomWire.STORY_PREPARE,latest);
            guest.pong(3);
            ok(latest.same(host.storyTicket())&&host.storyProgress().readyMask==0);
            ok(host.drainLatestTrustedInputs().isEmpty()&&host.latestVerifiedCameraEyes().isEmpty());
            ok(!host.hostSceneLoaded(2,1,43));
            guest.send(RoomStoryWire.encode(RoomWire.STORY_READY,latest));
            guest.expectStory(RoomWire.STORY_COMMIT,latest);
            // Even after the new COMMIT, an eligible delayed prior-ticket
            // frame is discarded, never inserted in the new live inbox.
            guest.send(RoomHumanInputWire.encode(next,3,800,0,0,true,true));
            guest.send(RoomCameraEyeWire.encode(next,3,100,200,300,400,500,600,0));
            guest.ping(4);guest.pong(4);
            ok(host.drainLatestTrustedInputs().isEmpty()&&host.latestVerifiedCameraEyes().isEmpty());
            ok(latest.same(host.storyTicket())&&host.storyCommitted()&&
               host.snapshot().revision==revision&&host.snapshot().players.size()==2&&
               host.snapshot().players.get(1).id==id);
            guest.send(RoomHumanInputWire.encode(latest,1,300,0,0,false,true));
            guest.send(RoomCameraEyeWire.encode(latest,1,11,22,33,44,55,66,0));
            guest.ping(5);guest.pong(5);
            java.util.List<RoomTls.Server.TrustedInput> current=host.drainLatestTrustedInputs();
            ok(current.size()==1&&current.get(0).peerId==id&&current.get(0).value.matches(latest));
            ok(host.latestVerifiedCameraEyes().size()==1&&host.latestVerifiedCameraEyes().get(0).camera.matches(latest));
            // Current-ticket replay still terminates the offending peer.
            guest.send(RoomHumanInputWire.encode(latest,1,300,0,0,false,true));
            until(()->host.snapshot().players.size()==1&&host.storyTicket()==null);
        }
        System.out.println("RETIRED_STORY_INGRESS_TLS_PASS delayed READY/input/eye discarded before and after fresh COMMIT; same socket and roster; current replay refused; synthetic protocol only");
    }
    // Deterministically place normal membership changes between the
    // caller's roster read and the actual production queue admission.
    // PONG on each unchanged socket is a FIFO barrier: no stale PREPARE
    // (not even a PREPARE followed by ABORT) may precede it.
    private static void firstStageRosterAdmission(SSLContext hostContext,SSLContext guestContext,
                                                 InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Roster admission");
            DelayedGuest first=new DelayedGuest(guestContext,loop,host.port())){
            until(()->host.snapshot().players.size()==2);
            RoomWire.State firstRead=host.snapshot();
            long two=firstRead.revision;
            byte[] session=firstRead.session.clone();
            firstRead.session[0]^=1;
            firstRead.nonce[0]^=1;
            RoomWire.State secondRead=host.snapshot();
            ok(secondRead!=firstRead&&secondRead.revision==two&&
               java.util.Arrays.equals(secondRead.session,session)&&secondRead.nonce[0]==0&&
               secondRead.players.get(1)==firstRead.players.get(1));
            long three;
            int departed;
            try(DelayedGuest joining=new DelayedGuest(guestContext,loop,host.port())){
                until(()->host.snapshot().players.size()==3);
                RoomWire.State joined=host.snapshot();
                three=joined.revision;
                departed=joined.players.get(2).id;
                ok(three>two);
                try{host.prepareStoryForRoster(0,1,1,two);throw new AssertionError("Stale roster accepted");}
                catch(java.io.IOException expected){}
                ok(host.storyTicket()==null);
                first.ping(1);joining.ping(1);
                first.pong(1);joining.pong(1);
            }
            until(()->host.snapshot().players.size()==2);
            try(DelayedGuest replacement=new DelayedGuest(guestContext,loop,host.port())){
                until(()->host.snapshot().players.size()==3);
                RoomWire.State replaced=host.snapshot();
                long current=replaced.revision;
                ok(current>three&&replaced.players.get(2).id>departed&&
                   replaced.players.get(1).id==secondRead.players.get(1).id&&
                   java.util.Arrays.equals(replaced.session,session));
                // Same headcount does not mean the same membership.
                try{host.prepareStoryForRoster(0,1,1,three);throw new AssertionError("Replaced roster accepted");}
                catch(java.io.IOException expected){}
                try{host.prepareStoryForRoster(0,1,1,0);throw new AssertionError("Missing revision accepted");}
                catch(java.io.IOException expected){}
                ok(host.storyTicket()==null&&!host.storyCommitted());
                first.ping(2);replacement.ping(1);
                first.pong(2);replacement.pong(1);
                RoomStoryWire.Ticket accepted=host.prepareStoryForRoster(0,1,1,current);
                ok(accepted.rosterRevision==current&&accepted.participants==7&&accepted.sceneEpoch==1);
                first.expectStory(RoomWire.STORY_PREPARE,accepted);
                replacement.expectStory(RoomWire.STORY_PREPARE,accepted);
                ok(!host.storyCommitted()&&host.storyProgress().readyMask==0);
                ok(!host.hostSceneLoaded(0,1,1));
                first.send(RoomStoryWire.encode(RoomWire.STORY_READY,accepted));
                replacement.send(RoomStoryWire.encode(RoomWire.STORY_READY,accepted));
                first.expectStory(RoomWire.STORY_COMMIT,accepted);
                replacement.expectStory(RoomWire.STORY_COMMIT,accepted);
                ok(host.storyCommitted());
            }
        }
        System.out.println("FIRST_STAGE_EXACT_ROSTER_ADMISSION_TLS_PASS stale revision and same-count replacement produce no PREPARE; current roster commits; synthetic only");
    }
    // A real third socket must not retire an existing committed story
    // just to gain membership. This is NOT mid-mission world catch-up.
    private static void committedMissionAdmission(SSLContext hostContext,SSLContext guestContext,
                                                   InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Mission");
            RoomTls.Client existing=RoomTls.Client.connect(guestContext,loop,host.port(),"Existing")){
            RoomStoryWire.Ticket ticket=host.prepareStory(0,1,41);
            until(()->ticket.same(existing.storyTicket()));
            ok(!host.hostSceneLoaded(0,1,41));
            ok(existing.acknowledgeSceneLoaded(0,1,41));
            until(()->host.storyCommitted()&&existing.storyCommitted());
            RoomWire.State roster=host.snapshot();
            final int id=existing.snapshot().self;
            java.util.List<RoomWorldSnapshotWire.Avatar> poses=java.util.Arrays.asList(
                new RoomWorldSnapshotWire.Avatar(1,100,200,300,0,0),
                new RoomWorldSnapshotWire.Avatar(2,175,200,300,0,0));
            ok(host.offerWorldSnapshot(ticket,1,poses));
            until(()->{RoomWorldSnapshotWire.Snapshot w=existing.worldSnapshot(ticket);
                return w!=null&&w.tick==1;});
            ok(existing.offerHumanInput(ticket,1,100,0,0,0,0,true,false));
            until(()->host.drainLatestTrustedInputs(ticket).stream().anyMatch(v->
                v.peerId==id&&v.value.sequence==1));
            try{
                RoomTls.Client unexpected=RoomTls.Client.connect(guestContext,loop,host.port(),"Late");
                unexpected.close();
                throw new AssertionError("Late admission interrupted mission");
            }catch(RoomTls.Rejected rejected){ok(rejected.reason==RoomWire.REJECT_ACTIVE_STORY);}
            ok(host.snapshot().revision==roster.revision&&host.snapshot().players.size()==2&&
               ticket.same(host.storyTicket())&&host.storyCommitted()&&
               ticket.same(existing.storyTicket())&&existing.storyCommitted());
            ok(host.offerWorldSnapshot(ticket,2,poses));
            until(()->{RoomWorldSnapshotWire.Snapshot w=existing.worldSnapshot(ticket);
                return w!=null&&w.tick==2;});
            ok(existing.snapshot().revision==roster.revision&&existing.snapshot().self==id);
            ok(existing.offerHumanInput(ticket,2,0,0,0,0,0,false,false));
            until(()->host.drainLatestTrustedInputs(ticket).stream().anyMatch(v->
                v.peerId==id&&v.value.sequence==2&&!v.value.fire));
            ok(host.cancelStory());
            until(()->existing.storyTicket()==null);
            try(RoomTls.Client admitted=RoomTls.Client.connect(guestContext,loop,host.port(),"Late")){
                until(()->host.snapshot().players.size()==3&&existing.snapshot().players.size()==3);
                ok(admitted.snapshot().players.size()==3&&
                   host.snapshot().revision>roster.revision&&host.storyTicket()==null);
                RoomStoryWire.Ticket next=host.prepareStory(1,2,42);
                until(()->next.same(existing.storyTicket())&&next.same(admitted.storyTicket()));
                ok(next.participants==7&&!host.hostSceneLoaded(1,2,42));
                ok(existing.acknowledgeSceneLoaded(1,2,42)&&admitted.acknowledgeSceneLoaded(1,2,42));
                until(()->host.storyCommitted()&&existing.storyCommitted()&&admitted.storyCommitted());
            }
        }
        System.out.println("COMMITTED_MISSION_JOIN_PRESERVES_ROSTER_TLS_PASS late admission refused without ABORT, current world/input continue, join after cancel and new PREPARE; synthetic only");
    }
    // Real TLS peers; hold the actual selected writer outside Server.lock
    // and inject only its stop-request flag (the same flag used after
    // unsuccessful ABORT enqueue). This models the interval before its
    // reader removes the peer from the roster. No fake network packets.
    private static void stoppingPeerCannotAuthorizeStory(SSLContext hostContext,SSLContext guestContext,
                                                         InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Stopping peer");
            RoomTls.Client healthy=RoomTls.Client.connect(guestContext,loop,host.port(),"Healthy");
            RoomTls.Client stopping=RoomTls.Client.connect(guestContext,loop,host.port(),"Stopping")){
            until(()->host.snapshot().players.size()==3&&healthy.snapshot().players.size()==3&&
                       stopping.snapshot().players.size()==3);
            final int stoppingId=stopping.snapshot().self;
            RoomStoryWire.Ticket old=host.prepareStory(0,1,1);
            until(()->old.same(healthy.storyTicket())&&old.same(stopping.storyTicket()));
            ok(healthy.bindObjectiveIds(old,new byte[0][])&&stopping.bindObjectiveIds(old,new byte[0][]));
            ok(!host.hostSceneLoaded(0,1,1));
            ok(healthy.acknowledgeSceneLoaded(0,1,1)&&stopping.acknowledgeSceneLoaded(0,1,1));
            until(()->host.storyCommitted()&&healthy.storyCommitted()&&stopping.storyCommitted());
            java.lang.reflect.Field lockField=RoomTls.Server.class.getDeclaredField("lock");
            java.lang.reflect.Field peersField=RoomTls.Server.class.getDeclaredField("peers");
            lockField.setAccessible(true);peersField.setAccessible(true);
            Object lock=lockField.get(host),peer;
            synchronized(lock){
                peer=((java.util.Map<?,?>)peersField.get(host)).get(stoppingId);
                ok(peer!=null);
            }
            java.lang.reflect.Field writer=peer.getClass().getDeclaredField("writer");
            java.lang.reflect.Field stop=peer.getClass().getDeclaredField("stopRequested");
            java.lang.reflect.Field dead=peer.getClass().getDeclaredField("dead");
            java.lang.reflect.Field outbound=peer.getClass().getDeclaredField("outbound");
            writer.setAccessible(true);stop.setAccessible(true);
            dead.setAccessible(true);outbound.setAccessible(true);
            Thread selected=(Thread)writer.get(peer);
            java.util.concurrent.CountDownLatch held=new java.util.concurrent.CountDownLatch(1),
                release=new java.util.concurrent.CountDownLatch(1);
            java.util.concurrent.atomic.AtomicBoolean holdFailed=new java.util.concurrent.atomic.AtomicBoolean();
            host.setSafeEventSink(code->{
                if("OBJECTIVE_HOST_FIRST_PART_SENT".equals(code)&&Thread.currentThread()==selected){
                    held.countDown();
                    try{if(!release.await(5,TimeUnit.SECONDS))holdFailed.set(true);}
                    catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
                }
            });
            try{
                ok(host.offerObjectiveSnapshot(old,1,new byte[0]));
                ok(held.await(3,TimeUnit.SECONDS));
                synchronized(lock){
                    java.util.concurrent.ArrayBlockingQueue<?> queue=
                        (java.util.concurrent.ArrayBlockingQueue<?>)outbound.get(peer);
                    ok(!((java.util.concurrent.atomic.AtomicBoolean)dead.get(peer)).get()&&
                        queue.remainingCapacity()>=3&&host.storyCommitted());
                    stop.setBoolean(peer,true);
                    // The event must fail for STOP_REQUESTED, not a dead
                    // socket, a full queue or an already retired ticket.
                    try{
                        host.offerObjectEvent(new RoomObjectEventWire.Event(old,1,1,77,
                            RoomObjectEventWire.DESTROYED,1));
                        throw new AssertionError("Stopping peer accepted object event");
                    }catch(java.io.IOException expected){
                        ok("Original object event fanout blocked".equals(expected.getMessage()));
                    }
                    ok(host.storyTicket()==null&&!host.storyCommitted()&&
                        queue.remainingCapacity()>=2&&
                        !((java.util.concurrent.atomic.AtomicBoolean)dead.get(peer)).get());
                    try{
                        host.prepareStory(1,0,2);
                        throw new AssertionError("Stopping peer admitted into new PREPARE");
                    }catch(java.io.IOException expected){
                        ok("Peer cannot accept story prepare".equals(expected.getMessage()));
                    }
                    ok(host.storyTicket()==null&&host.snapshot().players.size()==3);
                }
            }finally{
                release.countDown();
                host.setSafeEventSink(null);
            }
            ok(!holdFailed.get());
            until(()->host.snapshot().players.size()==2&&healthy.snapshot().players.size()==2&&
                       healthy.storyTicket()==null);
            ok(healthy.isRunning()&&healthy.pollHostObjectEvent(old)==null);
            RoomStoryWire.Ticket next=host.prepareStory(1,0,2);
            until(()->next.same(healthy.storyTicket()));
            ok(next.participants==3&&next.rosterRevision>old.rosterRevision);
            ok(!host.hostSceneLoaded(1,0,2)&&healthy.acknowledgeSceneLoaded(1,0,2));
            until(()->host.storyCommitted()&&healthy.storyCommitted());
            ok(host.offerObjectEvent(new RoomObjectEventWire.Event(next,1,1,78,
                RoomObjectEventWire.DESTROYED,1)));
            until(()->{
                RoomObjectEventWire.Event received=healthy.pollHostObjectEvent(next);
                return received!=null&&received.sequence==1&&received.objectKey==78&&received.matches(next);
            });
        }
        System.out.println("STORY_STOPPING_PEER_ADMISSION_TLS_PASS live stop-requested writer with spare capacity rejects event and PREPARE; remaining peer commits and receives next sequence one; synthetic only");
    }
    // A replacement with deliberately reused scene numbers exercises the
    // exact-ticket boundary independently of production epoch allocation.
    private static void originalReadyAdmission(SSLContext hostContext,SSLContext guestContext,
                                               InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Ready scope");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,loop,host.port(),"Guest")){
            RoomStoryWire.Ticket old=host.prepareStory(0,1,41);
            until(()->old.same(guest.storyTicket()));
            ok(host.cancelStory());
            until(()->guest.storyTicket()==null);
            RoomStoryWire.Ticket current=host.prepareStory(0,1,41);
            until(()->current.same(guest.storyTicket()));
            ok(!old.same(current)&&old.rosterRevision==current.rosterRevision);
            java.util.concurrent.atomic.AtomicInteger queued=new java.util.concurrent.atomic.AtomicInteger();
            guest.setSafeEventSink(code->{if("STORY_GUEST_READY_QUEUED".equals(code))queued.incrementAndGet();});
            ok(!host.hostSceneLoaded(0,1,41));
            ok(!guest.acknowledgeOriginalSceneLoaded(old,0,1,41,System.nanoTime()));
            ok(!guest.acknowledgeOriginalSceneLoaded(null,0,1,41,System.nanoTime()));
            for(long invalid:new long[]{0,System.nanoTime()-TimeUnit.SECONDS.toNanos(4),
                    System.nanoTime()+TimeUnit.SECONDS.toNanos(4)}){
                ok(!guest.acknowledgeOriginalSceneLoaded(current,0,1,41,invalid));
                ok(!guest.storyProgress().guestReadyQueued&&queued.get()==0);
            }
            ok(queued.get()==0&&!host.storyCommitted()&&current.same(guest.storyTicket()));
            ok(guest.acknowledgeOriginalSceneLoaded(current,0,1,41,System.nanoTime()));
            ok(!guest.acknowledgeOriginalSceneLoaded(current,0,1,41,System.nanoTime()));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            ok(queued.get()==1&&current.same(host.storyTicket())&&current.same(guest.storyTicket()));
        }
        System.out.println("ORIGINAL_GUEST_READY_EXACT_ADMISSION_TLS_PASS stale token and null refused before queue, current token commits; synthetic only");
    }
    // Deliberately reuse the numeric scene tuple through the transport
    // fixture, not the production original-stage epoch allocator.
    private static void originalHostReadyAdmission(SSLContext hostContext,SSLContext guestContext,
                                                   InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Host READY scope");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,loop,host.port(),"Guest")){
            RoomStoryWire.Ticket old=host.prepareStory(0,1,41);
            until(()->old.same(guest.storyTicket()));
            ok(host.cancelStory());
            until(()->guest.storyTicket()==null);
            RoomStoryWire.Ticket current=host.prepareStory(0,1,41);
            until(()->current.same(guest.storyTicket()));
            ok(!old.same(current)&&old.rosterRevision==current.rosterRevision);
            java.util.concurrent.atomic.AtomicInteger ready=new java.util.concurrent.atomic.AtomicInteger();
            host.setSafeEventSink(code->{if("STORY_HOST_SCENE_READY".equals(code))ready.incrementAndGet();});
            // Let the guest become READY first. A stale host confirmation
            // would now cause the wrong story to COMMIT immediately.
            ok(guest.acknowledgeOriginalSceneLoaded(current,0,1,41,System.nanoTime()));
            until(()->{
                RoomTls.StoryProgress progress=host.storyProgress();
                return current.same(progress.ticket)&&(progress.readyMask&2)!=0;
            });
            ok(!host.hostOriginalSceneLoaded(old,0,1,41,System.nanoTime()));
            ok(!host.hostOriginalSceneLoaded(null,0,1,41,System.nanoTime()));
            ok(!host.hostOriginalSceneLoaded(current,0,0,41,System.nanoTime()));
            for(long invalid:new long[]{0,System.nanoTime()-TimeUnit.SECONDS.toNanos(4),
                    System.nanoTime()+TimeUnit.SECONDS.toNanos(4)}){
                ok(!host.hostOriginalSceneLoaded(current,0,1,41,invalid));
                ok(!host.hostLocalStageReady(current)&&!host.storyCommitted()&&ready.get()==0);
            }
            ok(ready.get()==0&&!host.hostLocalStageReady(current)&&!host.storyCommitted()&&
               !guest.storyCommitted()&&current.same(host.storyTicket()));
            ok(host.hostOriginalSceneLoaded(current,0,1,41,System.nanoTime()));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            ok(!host.hostOriginalSceneLoaded(current,0,1,41,System.nanoTime()));
            ok(ready.get()==1&&host.hostLocalStageReady(current)&&
               current.same(host.storyTicket())&&current.same(guest.storyTicket()));
        }
        System.out.println("ORIGINAL_HOST_READY_EXACT_ADMISSION_TLS_PASS stale token/null/wrong stage cannot commit guest-ready replacement; exact host attestation commits once; synthetic only");
    }
    // Hold actual client output ownership until the READY worker has
    // selected its reservation. Identify the wait using the JVM monitor
    // owner and the READY worker's stack, not an assumed delay.
    private static void readyRetiredWaitingForOutput(SSLContext hostContext,
            SSLContext guestContext,InetAddress loop)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","READY output");
            RoomTls.Client retired=RoomTls.Client.connect(guestContext,loop,host.port(),"Retired");
            RoomTls.Client live=RoomTls.Client.connect(guestContext,loop,host.port(),"Live")){
            until(()->host.snapshot().players.size()==3&&retired.snapshot().players.size()==3&&
                live.snapshot().players.size()==3);
            RoomStoryWire.Ticket first=host.prepareStory(0,1,41);
            until(()->first.same(retired.storyTicket())&&first.same(live.storyTicket()));
            int retiredSlot=RoomWire.storySlot(retired.snapshot(),retired.snapshot().self);
            int liveSlot=RoomWire.storySlot(live.snapshot(),live.snapshot().self);
            int retiredBit=1<<(retiredSlot-1),liveBit=1<<(liveSlot-1);
            ok(!host.hostSceneLoaded(0,1,41));
            java.lang.reflect.Field outField=RoomTls.Client.class.getDeclaredField("out");
            outField.setAccessible(true);
            Object output=outField.get(retired);
            java.util.concurrent.CountDownLatch refused=new java.util.concurrent.CountDownLatch(1);
            java.util.concurrent.atomic.AtomicInteger sent=new java.util.concurrent.atomic.AtomicInteger();
            retired.setSafeEventSink(code->{
                if("STORY_GUEST_RETIRED_READY_AT_OUTPUT".equals(code))refused.countDown();
                if("STORY_GUEST_READY_SENT".equals(code))sent.incrementAndGet();
            });
            try{
                synchronized(output){
                    ok(retired.acknowledgeOriginalSceneLoaded(first,0,1,41,System.nanoTime()));
                    long owner=Thread.currentThread().getId();
                    java.lang.management.ThreadMXBean threads=
                        java.lang.management.ManagementFactory.getThreadMXBean();
                    until(()->{
                        for(java.lang.management.ThreadInfo info:
                                threads.getThreadInfo(threads.getAllThreadIds(),16)){
                            if(info==null||info.getThreadState()!=Thread.State.BLOCKED||
                               info.getLockOwnerId()!=owner||info.getLockInfo()==null||
                               info.getLockInfo().getIdentityHashCode()!=System.identityHashCode(output))
                                continue;
                            for(StackTraceElement frame:info.getStackTrace())
                                if(frame.getClassName().equals(RoomTls.Client.class.getName())&&
                                   frame.getMethodName().equals("sendReadyFromNetworkWorker"))
                                    return true;
                        }
                        return false;
                    });
                    ok(retired.discardPendingOriginalSource(first));
                }
                ok(refused.await(2,TimeUnit.SECONDS)&&sent.get()==0);
                RoomTls.StoryProgress local=retired.storyProgress();
                ok(first.same(local.ticket)&&local.guestReadyQueued&&local.guestReadyRetired);
                ok(!retired.acknowledgeOriginalSceneLoaded(first,0,1,41,System.nanoTime()));
                ok(live.acknowledgeOriginalSceneLoaded(first,0,1,41,System.nanoTime()));
                until(()->(host.storyProgress().readyMask&liveBit)!=0);
                RoomTls.StoryProgress waiting=host.storyProgress();
                ok(first.same(waiting.ticket)&&!waiting.committed&&
                   (waiting.readyMask&1)!=0&&(waiting.readyMask&retiredBit)==0);
                ok(!retired.storyCommitted()&&!live.storyCommitted()&&retired.isRunning());
                // A fresh PREPARE, not a duplicate READY on the retired
                // ticket, restores participation for both original sources.
                ok(host.cancelStory());
                until(()->retired.storyTicket()==null&&live.storyTicket()==null);
                RoomStoryWire.Ticket next=host.prepareStory(0,1,41);
                ok(!next.same(first));
                until(()->next.same(retired.storyTicket())&&next.same(live.storyTicket()));
                ok(!host.hostSceneLoaded(0,1,41));
                ok(!retired.acknowledgeOriginalSceneLoaded(first,0,1,41,System.nanoTime()));
                ok(retired.acknowledgeOriginalSceneLoaded(next,0,1,41,System.nanoTime()));
                ok(live.acknowledgeOriginalSceneLoaded(next,0,1,41,System.nanoTime()));
                until(()->host.storyCommitted()&&retired.storyCommitted()&&live.storyCommitted()&&sent.get()==1);
            }finally{retired.setSafeEventSink(null);}
        }
        System.out.println("GUEST_READY_OUTPUT_RETIREMENT_TLS_PASS selected READY retired while waiting for actual output monitor, no false COMMIT, fresh ticket recovers; synthetic only");
    }
    public static void main(String[]args)throws Exception{
        var identity=Paths.get(args[0]);
        SSLContext hostContext=TlsRoomTest.host(identity);
        SSLContext guestContext=RoomTls.pinnedContext(TlsRoomTest.fingerprint(identity));
        InetAddress loop=InetAddress.getByName("127.0.0.1");
        heartbeatRespectsControlReservation();
        worldSelectionRespectsControl();
        retiredIngressContract();
        firstStageRosterAdmission(hostContext,guestContext,loop);
        committedMissionAdmission(hostContext,guestContext,loop);
        stoppingPeerCannotAuthorizeStory(hostContext,guestContext,loop);
        originalReadyAdmission(hostContext,guestContext,loop);
        readyRetiredWaitingForOutput(hostContext,guestContext,loop);
        originalHostReadyAdmission(hostContext,guestContext,loop);
        ok(RoomTls.originalReadySourceFresh(1L,3000000001L));
        ok(!RoomTls.originalReadySourceFresh(1L,3000000002L));
        ok(!RoomTls.originalReadySourceFresh(2L,1L));
        ok(!RoomTls.originalReadySourceFresh(0L,1L));
        System.out.println("ORIGINAL_READY_ADMISSION_SOURCE_CLOCK_TLS_PASS host and guest reject zero/future/expired source under admission monitor; same fresh ticket commits; synthetic only");
        hostReceiptBeforeMonitor(hostContext,guestContext,loop);
        delayedStoryIngress(hostContext,guestContext,loop);
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Campaign");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,loop,host.port(),"Remote human")){
            until(()->guest.snapshot()!=null&&guest.snapshot().players.size()==2);
            final Thread gameThread=Thread.currentThread();
            final java.util.concurrent.atomic.AtomicReference<Thread> writerThread=
                new java.util.concurrent.atomic.AtomicReference<>();
            final java.util.concurrent.atomic.AtomicInteger queued=
                new java.util.concurrent.atomic.AtomicInteger();
            final java.util.concurrent.atomic.AtomicInteger sent=
                new java.util.concurrent.atomic.AtomicInteger();
            guest.setSafeEventSink(code->{
                if("STORY_GUEST_READY_QUEUED".equals(code))queued.incrementAndGet();
                if("STORY_GUEST_READY_SENT".equals(code)){
                    writerThread.set(Thread.currentThread());
                    sent.incrementAndGet();
                }
            });
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            ok(ticket.mission==0&&ticket.stage==0&&ticket.sceneEpoch==1&&ticket.participants==3);
            ok(!host.storyCommitted()&&!guest.storyCommitted());
            until(()->guest.storyTicket()!=null);
            ok(ticket.same(guest.storyTicket()));
            ok(!host.hostSceneLoaded(0,1,1)); // wrong stage
            ok(!guest.acknowledgeSceneLoaded(7,0,1));
            ok(!guest.acknowledgeSceneLoaded(0,0,2));
            ok(!host.hostSceneLoaded(0,0,1)); // locally loaded but guest not yet READY
            ok(!host.storyCommitted());
            ok(guest.acknowledgeSceneLoaded(0,0,1)); // only enqueues
            ok(!guest.acknowledgeSceneLoaded(0,0,1)); // duplicate
            until(()->host.storyCommitted()&&guest.storyCommitted());
            until(()->sent.get()==1);
            ok(queued.get()==1&&writerThread.get()!=null&&writerThread.get()!=gameThread);
            ok(ticket.same(guest.storyTicket()));
            // Story host barrier cannot silently start a second mission.
            try{host.prepareStory(1,0,2);throw new AssertionError("Duplicate story accepted");}
            catch(java.io.IOException expected){}
            ok(host.cancelStory());
            until(()->guest.storyTicket()==null);
            var second=host.prepareStory(1,0,2);
            ok(second.token!=ticket.token);
            until(()->guest.storyTicket()!=null&&second.same(guest.storyTicket()));
            ok(!host.hostSceneLoaded(1,0,2)); // waits for guest's actual second stage
            ok(guest.acknowledgeSceneLoaded(1,0,2));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            until(()->sent.get()==2);
            ok(queued.get()==2&&writerThread.get()!=gameThread);
            ok(second.same(guest.storyTicket()));
        }
        // A peer exit during PREPARE must revoke the barrier and refuse COMMIT.
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Campaign")){
            try(RoomTls.Client guest=RoomTls.Client.connect(guestContext,loop,host.port(),"Remote")){
                until(()->guest.snapshot()!=null&&guest.snapshot().players.size()==2);
                host.prepareStory(0,0,11);
                until(()->guest.storyTicket()!=null);
            } // guest exits before any READY; no manual close() on try resources
            until(()->host.snapshot().players.size()==1);
            ok(host.storyTicket()==null&&!host.storyCommitted());
        }
        // Compacted participant slots must NOT rely on permanently increasing
        // room player IDs; old ID is never reused across disconnects.
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,loop,0,"Host","Campaign")){
            int old;
            try(RoomTls.Client first=RoomTls.Client.connect(guestContext,loop,host.port(),"First")){
                old=first.snapshot().self;
            }
            until(()->host.snapshot().players.size()==1);
            try(RoomTls.Client later=RoomTls.Client.connect(guestContext,loop,host.port(),"Later")){
                ok(later.snapshot().self>old);
                var ticket=host.prepareStory(7,0,33);
                until(()->later.storyTicket()!=null);
                ok(ticket.participants==3&&ticket.same(later.storyTicket()));
                ok(!host.hostSceneLoaded(7,0,33));
                ok(later.acknowledgeSceneLoaded(7,0,33));
                until(()->host.storyCommitted()&&later.storyCommitted());
                // REAL rejoin regression: physical TLS peer is ID 3+, but
                // authenticated original-game world and input use slot 2.
                int longWireId=later.snapshot().self;
                ok(RoomWire.storySlot(later.snapshot(),longWireId)==2);
                java.util.List<RoomWorldSnapshotWire.Avatar> poses=
                    java.util.Arrays.asList(
                        new RoomWorldSnapshotWire.Avatar(1,100,200,300,0,0),
                        new RoomWorldSnapshotWire.Avatar(2,175,200,300,0,0));
                ok(host.offerWorldSnapshot(1,poses));
                until(()->later.worldSnapshot()!=null&&
                          later.worldSnapshot().tick==1);
                int[] nativeWorld=RoomGuestHostWorldSource.pack(
                    ticket,later.worldSnapshot(),later.snapshot());
                ok(nativeWorld[2]==2&&nativeWorld[3]==2&&
                   nativeWorld[10]==2&&nativeWorld[11]==175);
                ok(later.offerHumanInput(1,350,-120,200,false,true));
                java.util.concurrent.atomic.AtomicBoolean receivedSlot=
                    new java.util.concurrent.atomic.AtomicBoolean();
                until(()->{
                    for(RoomTls.Server.TrustedInput sample:
                        host.drainLatestTrustedInputs())
                        if(sample.peerId==longWireId&&sample.playerSlot==2&&
                           sample.value.jump)receivedSlot.set(true);
                    return receivedSlot.get();
                });
            }
        }
        // Owner CL reported ERROR_BINDEXCEPTION on rapid Host -> Leave -> Host.
        // An active second listener must still be rejected on the same port;
        // rebind AFTER shutdown and completed TLS clients must be allowed.
        int reusablePort;
        try(RoomTls.Server first=RoomTls.Server.start(hostContext,loop,0,"Host","Restart")){
            reusablePort=first.port();
            try(RoomTls.Server illegal=RoomTls.Server.start(hostContext,loop,reusablePort,"Other","Other")){
                throw new AssertionError("Concurrent host unexpectedly bound TCP port "+illegal.port());
            }catch(java.net.BindException expected){}
            try(RoomTls.Client connected=RoomTls.Client.connect(guestContext,loop,reusablePort,"Before leave")){
                ok(connected.snapshot().players.size()==2);
            }
        }
        for(int attempt=0;attempt<4;attempt++){
            try(RoomTls.Server restarted=RoomTls.Server.start(hostContext,loop,reusablePort,"Host","Restart")){
                ok(restarted.port()==reusablePort);
                try(RoomTls.Client joined=RoomTls.Client.connect(guestContext,loop,reusablePort,"Again")){
                    ok(joined.snapshot().players.size()==2);
                }
            }
        }
        System.out.println("ROOM_REHOST_PASS: concurrent listener refused; 4 rapid same-port host restarts with real TLS clients");
        System.out.println("STORY_READY_ASYNC_PASS: READY queued on game callback thread; TLS socket write on separate bounded network worker; no duplicate");
        System.out.println("STORY_TLS_PASS: real authenticated host PREPARE, guest scene READY, host COMMIT, abort on leave, compact slots after rejoin");
        System.out.println("NO BLACK engine scene loading, gameplay actor or phone co-op executed");
    }
}
