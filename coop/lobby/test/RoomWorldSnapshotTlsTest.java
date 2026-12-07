package com.racas.black.coop;
import java.io.IOException;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.*;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/**
 * Real 4-party loopback TLS transport, synthetic x/y/z inputs supplied as
 * if an independently verified BLACK HOST world had provided them. NO REAL
 * BLACK actor, scene-loaded callback, remote bot renderer, or world engine.
 */
public final class RoomWorldSnapshotTlsTest {
    static void ok(boolean b){if(!b)throw new AssertionError("World TLS invariant");}
    interface Condition{boolean ready()throws Exception;}
    static void until(Condition condition)throws Exception{
        long stop=System.nanoTime()+TimeUnit.SECONDS.toNanos(10);
        while(!condition.ready()){
            if(System.nanoTime()>stop)throw new AssertionError("Host world fanout timeout");
            Thread.sleep(10);
        }
    }
    static RoomWorldSnapshotWire.Avatar A(int id,int pos)throws IOException{
        return new RoomWorldSnapshotWire.Avatar(id,pos,pos*2,pos*3,500,0);
    }
    static boolean has(RoomTls.Client g,int tick,RoomStoryWire.Ticket story){
        RoomWorldSnapshotWire.Snapshot value=g.worldSnapshot();
        return value!=null&&value.tick==tick&&value.matches(story)&&
               value.avatars.size()==4;
    }
    private static boolean hasThree(RoomTls.Client guest,int tick,RoomStoryWire.Ticket ticket){
        RoomWorldSnapshotWire.Snapshot value=guest.worldSnapshot();
        return value!=null&&value.tick==tick&&value.matches(ticket)&&value.avatars.size()==3;
    }
    // Use the real per-peer writer and an existing after-send diagnostic.
    // Only one writer is held, so the other socket must still get the value.
    private static void checkPeerLocalWorldExpiry(SSLContext server,SSLContext client,
                                                  InetAddress loop)throws Exception{
        final long start=TimeUnit.SECONDS.toNanos(1);
        RoomTls.HostWorldPublication age=new RoomTls.HostWorldPublication(new byte[]{1},start);
        ok(!age.freshAt(start-1)&&age.freshAt(start+TimeUnit.MILLISECONDS.toNanos(350)));
        ok(!age.freshAt(start+TimeUnit.MILLISECONDS.toNanos(350)+1));
        try(RoomTls.Server host=RoomTls.Server.start(server,loop,0,"Host","Independent world queue");
            RoomTls.Client two=RoomTls.Client.connect(client,loop,host.port(),"Two");
            RoomTls.Client three=RoomTls.Client.connect(client,loop,host.port(),"Three")){
            until(()->host.snapshot().players.size()==3&&two.snapshot().players.size()==3&&
                three.snapshot().players.size()==3);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            until(()->ticket.same(two.storyTicket())&&ticket.same(three.storyTicket()));
            ok(!host.hostSceneLoaded(0,0,1));
            ok(two.acknowledgeSceneLoaded(0,0,1)&&three.acknowledgeSceneLoaded(0,0,1));
            until(()->host.storyCommitted()&&two.storyCommitted()&&three.storyCommitted());
            java.util.concurrent.CountDownLatch held=new java.util.concurrent.CountDownLatch(1),
                release=new java.util.concurrent.CountDownLatch(1),
                expired=new java.util.concurrent.CountDownLatch(1);
            java.util.concurrent.atomic.AtomicBoolean first=new java.util.concurrent.atomic.AtomicBoolean(),
                holdFailed=new java.util.concurrent.atomic.AtomicBoolean();
            host.setSafeEventSink(code->{
                if("NPC_HOST_FIRST_PART_SENT".equals(code)&&first.compareAndSet(false,true)){
                    held.countDown();
                    try{if(!release.await(5,TimeUnit.SECONDS))holdFailed.set(true);}
                    catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
                }else if("HOST_QUEUED_WORLD_EXPIRED".equals(code))expired.countDown();
            });
            try{
                // NPC_HOST_FIRST_PART_SENT is emitted only for a TWO-part
                // publication (NpcPart.firstOfPair). Empty/single-part
                // worlds cannot trigger the writer hold.
                List<RoomNpcWorldWire.Npc> pair=new ArrayList<>();
                for(int i=0;i<=RoomNpcWorldWire.PER_CHUNK;i++)
                    pair.add(new RoomNpcWorldWire.Npc(i,i*17,0,-i,7000-i,0));
                ok(RoomNpcWorldWire.split(ticket,1,pair).size()==2);
                ok(host.offerNpcWorld(1,pair));
                ok(held.await(2,TimeUnit.SECONDS));
                List<RoomWorldSnapshotWire.Avatar> avatars=Arrays.asList(A(1,100),A(2,200),A(3,300));
                ok(host.offerOriginalWorldSnapshot(ticket,1,avatars,System.nanoTime()));
                // Capture which guest was observed fresh in the predicate;
                // a second read could cross its receive-expiry boundary.
                final RoomTls.Client[] fast={null};
                until(()->{
                    if(hasThree(two,1,ticket))fast[0]=two;
                    else if(hasThree(three,1,ticket))fast[0]=three;
                    return fast[0]!=null;
                });
                RoomTls.Client slow=fast[0]==two?three:two;
                ok(slow.worldSnapshot()==null);
                // Keep the selected peer's writer occupied beyond the
                // complete local publication budget, without replacing it.
                Thread.sleep(400);
                release.countDown();
                ok(expired.await(2,TimeUnit.SECONDS)&&!holdFailed.get());
                ok(slow.worldSnapshot()==null&&host.storyCommitted()&&two.storyCommitted()&&
                    three.storyCommitted()&&ticket.same(slow.storyTicket()));
                ok(!host.offerWorldSnapshot(ticket,1,avatars));
                ok(host.offerWorldSnapshot(ticket,2,avatars));
                until(()->hasThree(two,2,ticket)&&hasThree(three,2,ticket));
            }finally{release.countDown();host.setSafeEventSink(null);}
        }
        System.out.println("HOST_PEER_LOCAL_WORLD_QUEUE_EXPIRY_TLS_PASS fast guest receives, delayed guest drops expired publication, fresh tick reaches both; synthetic only");
    }
    public static void main(String[]args)throws Exception{
        ok(RoomTls.Client.worldRemainingMs(1000,1000)==350);
        ok(RoomTls.Client.worldRemainingMs(1000,1345)==5);
        ok(RoomTls.Client.worldRemainingMs(1000,1350)==0);
        ok(RoomTls.Client.worldRemainingMs(1000,1351)==-1);
        ok(RoomTls.Client.worldRemainingMs(1000,999)==-1);
        ok(RoomTls.Client.worldRemainingMs(0,0)==-1);
        System.out.println("GUEST_HUMAN_RECEIVE_BUDGET_JAVA_PASS deterministic receive duration; synthetic only");
        var identity=Paths.get(args[0]);
        SSLContext serverContext=TlsRoomTest.host(identity);
        SSLContext clientContext=RoomTls.pinnedContext(TlsRoomTest.fingerprint(identity));
        InetAddress loop=InetAddress.getByName("127.0.0.1");
        checkPeerLocalWorldExpiry(serverContext,clientContext,loop);
        try(RoomTls.Server host=RoomTls.Server.start(serverContext,loop,0,"Host","Campaign");
            RoomTls.Client two=RoomTls.Client.connect(clientContext,loop,host.port(),"Two");
            RoomTls.Client three=RoomTls.Client.connect(clientContext,loop,host.port(),"Three");
            RoomTls.Client four=RoomTls.Client.connect(clientContext,loop,host.port(),"Four")){
            until(()->host.snapshot().players.size()==4&&
                    two.snapshot().players.size()==4&&
                    three.snapshot().players.size()==4&&
                    four.snapshot().players.size()==4);
            int p2=two.snapshot().self,p3=three.snapshot().self,p4=four.snapshot().self;
            int[] ids={p2,p3,p4};Arrays.sort(ids);
            List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
            avatars.add(A(1,100));
            for(int id:ids)avatars.add(A(id,id*100));
            ok(!host.offerWorldSnapshot(1,avatars));
            ok(two.worldSnapshot()==null&&three.worldSnapshot()==null);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,24);
            until(()->two.storyTicket()!=null&&three.storyTicket()!=null&&four.storyTicket()!=null);
            ok(!host.offerWorldSnapshot(1,avatars));
            ok(!host.hostSceneLoaded(0,0,24));
            ok(two.acknowledgeSceneLoaded(0,0,24));
            ok(three.acknowledgeSceneLoaded(0,0,24));
            ok(four.acknowledgeSceneLoaded(0,0,24));
            until(()->host.storyCommitted()&&two.storyCommitted()&&
                    three.storyCommitted()&&four.storyCommitted());
            // Actual source-stamped offer, not a generic queue timestamp.
            // Rejected old/future samples must not consume a server tick
            // or publish to any of the three authenticated guests.
            ok(!host.offerOriginalWorldSnapshot(ticket,1,avatars,
                System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(351)));
            ok(!host.offerOriginalWorldSnapshot(ticket,1,avatars,
                System.nanoTime()+TimeUnit.SECONDS.toNanos(5)));
            ok(!host.offerOriginalWorldSnapshot(null,1,avatars,System.nanoTime()));
            ok(two.worldSnapshot()==null&&three.worldSnapshot()==null&&four.worldSnapshot()==null);
            ok(host.offerOriginalWorldSnapshot(ticket,1,avatars,System.nanoTime()));
            until(()->has(two,1,ticket)&&has(three,1,ticket)&&has(four,1,ticket));
            System.out.println("HOST_ORIGINAL_WORLD_SOURCE_QUEUE_CLOCK_PASS expired/future original sample rejected without consuming server tick, fresh source reaches three guests; synthetic only");
            ok(!host.offerWorldSnapshot(1,avatars)); // replay
            ok(two.worldSnapshot().avatars.get(0).playerId==1);
            ok(two.worldSnapshot().avatars.get(3).playerId==ids[2]);
            // Unknown room peer never becomes a displayed original actor.
            try{
                host.offerWorldSnapshot(2,Arrays.asList(A(1,100),A(999,100)));
                throw new AssertionError("Untrusted avatar accepted");
            }catch(IOException expected){}
            ok(host.offerWorldSnapshot(2,avatars));
            until(()->has(two,2,ticket)&&has(three,2,ticket)&&has(four,2,ticket));
            ok(!host.offerWorldSnapshot(1,avatars));
            // Prevent stale state from remaining indefinitely on screen.
            Thread.sleep(390);
            ok(two.worldSnapshot()==null&&three.worldSnapshot()==null&&four.worldSnapshot()==null);
            ok(host.cancelStory());
            until(()->two.storyTicket()==null&&three.storyTicket()==null&&four.storyTicket()==null);
            ok(!host.offerWorldSnapshot(3,avatars));
            ok(two.worldSnapshot()==null);
            RoomStoryWire.Ticket second=host.prepareStory(1,0,25);
            until(()->two.storyTicket()!=null&&three.storyTicket()!=null&&four.storyTicket()!=null);
            ok(!host.hostSceneLoaded(1,0,25));
            ok(two.acknowledgeSceneLoaded(1,0,25));
            ok(three.acknowledgeSceneLoaded(1,0,25));
            ok(four.acknowledgeSceneLoaded(1,0,25));
            until(()->host.storyCommitted()&&two.storyCommitted()&&
                    three.storyCommitted()&&four.storyCommitted());
            ok(!ticket.same(second));
            ok(host.offerWorldSnapshot(1,avatars)); // resets each new genuine epoch
            ok(host.offerNpcWorld(1,Collections.emptyList()));
            RoomTls.Client[] guests={two,three,four};
            until(()->{
                for(RoomTls.Client guest:guests){
                    RoomTls.Client.WorldReceived received=guest.worldReceived(second);
                    RoomNpcWorldWire.World npcs=guest.npcWorld(second);
                    if(received==null||npcs==null)return false;
                    ok(received.remainingMs>=0&&received.remainingMs<=350);
                    RoomWorldSnapshotWire.Snapshot humans=received.world;
                    ok(humans.matches(second)&&humans.tick==1&&humans.avatars.size()==4);
                    ok(npcs.matches(second)&&npcs.tick==1&&npcs.npcs.isEmpty());
                    // A caller retained the previous exact ticket while the
                    // new ticket already owns fresh frames in both channels.
                    ok(guest.worldSnapshot(ticket)==null&&guest.npcWorld(ticket)==null);
                    ok(guest.worldSnapshot(null)==null&&guest.npcWorld(null)==null);
                    ok(guest.worldReceived(ticket)==null&&guest.worldReceived(null)==null);
                }
                return true;
            });
            System.out.println("CANONICAL_TLS_EXPECTED_TICKET_READ_PASS: fresh human and confirmed-empty NPC frames scoped to caller's exact current ticket, three guests; synthetic source only");
        }
        System.out.println("WORLD_TLS_FANOUT_PASS: one host -> three encrypted guests, 4-person authoritative state, replay+roster+epoch/abort+freshness guard");
        System.out.println("NO BLACK real mission, NPC body, sampled engine positions, gameplay or quest replication yet");
    }
}
