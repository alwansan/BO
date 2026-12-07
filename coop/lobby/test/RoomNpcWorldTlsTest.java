// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.*;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;
import javax.net.ssl.SSLSocket;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;
/** REAL TLS host-to-guest original-NPC state transport; game source callbacks
 * remain SYNTHETIC here and do NOT imply shared BLACK AI or actor mutations. */
public final class RoomNpcWorldTlsTest {
 private interface Check{boolean yes()throws Exception;}
 private static void ok(boolean v){if(!v)throw new AssertionError("host original NPC TLS");}
 private static void until(Check c)throws Exception {
  long stop=System.nanoTime()+TimeUnit.SECONDS.toNanos(12);
  while(!c.yes()){
   if(System.nanoTime()>stop)throw new AssertionError("original NPC snapshot timeout");
   Thread.sleep(12);
  }
 }
 // A normal pinned TLS receiver verifies physical frame order, not just
 // the latest completed value (which could hide a lost first publication).
 private static RoomWire.Packet next(DataInputStream in,int type)throws Exception{
  for(int i=0;i<8;i++){
   RoomWire.Packet p=RoomWire.decode(RoomWire.read(in));
   if(p.type==type)return p;
   ok(p.type==RoomWire.ROSTER);
  }
  throw new AssertionError("expected NPC/control frame");
 }
 private static RoomStoryWire.Ticket commit(RoomTls.Server host,DataInputStream in,
           DataOutputStream out,int mission,int stage,int epoch)throws Exception{
  RoomStoryWire.Ticket t=host.prepareStory(mission,stage,epoch);
  ok(RoomStoryWire.parse(next(in,RoomWire.STORY_PREPARE)).same(t));
  ok(!host.hostSceneLoaded(mission,stage,epoch));
  RoomWire.write(out,RoomStoryWire.encode(RoomWire.STORY_READY,t));
  ok(RoomStoryWire.parse(next(in,RoomWire.STORY_COMMIT)).same(t));
  return t;
 }
 // Use the production reader's assembly with an explicit local monotonic
 // clock. No sleep, scheduling assumptions or game-engine evidence.
 private static void firstPartReceiveBudget(RoomStoryWire.Ticket t)throws Exception{
  ArrayList<RoomNpcWorldWire.Npc> npcs=new ArrayList<>();
  for(int i=0;i<32;i++)npcs.add(new RoomNpcWorldWire.Npc(i,i,0,0,7000,0));
  List<RoomNpcWorldWire.Chunk> pair=RoomNpcWorldWire.split(t,1,npcs);
  RoomTls.Client.NpcAssembly assembly=new RoomTls.Client.NpcAssembly();
  ok(assembly.accept(pair.get(0),1000)==null);
  ok(assembly.accept(pair.get(0),1300)==null); // duplicate does not renew
  RoomTls.Client.NpcCompletion completed=assembly.accept(pair.get(1),1345);
  ok(completed!=null&&completed.world.matches(t)&&completed.world.npcs.size()==32);
  ok(completed.firstReceivedAtMs==1000);
  ok(RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,1345)==5);
  ok(RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,1350)==0);
  ok(RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,1351)==-1);
  pair=RoomNpcWorldWire.split(t,2,npcs);
  ok(assembly.accept(pair.get(0),2000)==null);
  completed=assembly.accept(pair.get(1),2351);
  ok(completed!=null&&completed.world.tick==2&&
     RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,2351)==-1);
  pair=RoomNpcWorldWire.split(t,3,npcs);
  ok(assembly.accept(pair.get(0),3000)==null);
  assembly.clear();
  ok(assembly.accept(pair.get(1),3010)==null); // ABORT/PREPARE clear seam
  List<RoomNpcWorldWire.Chunk> single=RoomNpcWorldWire.split(t,4,npcs.subList(0,24));
  completed=assembly.accept(single.get(0),4000);
  ok(completed!=null&&completed.world.tick==4&&completed.world.npcs.size()==24);
  ok(RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,4000)==350);
  System.out.println("NPC_FIRST_PART_RECEIVE_BUDGET_PASS first-part age, duplicate, expiration, clear and single chunk; synthetic only");
 }
 // Physical frame order on a real pinned TLS socket. Delay only the
 // writer's existing post-first-part diagnostic; no malformed packets.
 private static void expiredPublicationAndTail(SSLContext server,SSLContext client)throws Exception{
  InetAddress loop=InetAddress.getByName("127.0.0.1");
  try(RoomTls.Server host=RoomTls.Server.start(server,loop,0,"Host","NPC queue expiry");
      SSLSocket socket=(SSLSocket)client.getSocketFactory().createSocket(loop,host.port())){
   socket.setSoTimeout(5000);socket.setTcpNoDelay(true);socket.startHandshake();
   DataInputStream in=new DataInputStream(socket.getInputStream());
   DataOutputStream out=new DataOutputStream(socket.getOutputStream());
   RoomWire.write(out,RoomWire.join(new RoomWire.Join("NPC fixture",new byte[16])));
   ok(next(in,RoomWire.ACCEPT).type==RoomWire.ACCEPT);
   RoomStoryWire.Ticket t=commit(host,in,out,0,1,21);
   long start=TimeUnit.SECONDS.toNanos(1);
   RoomTls.Server.NpcPublication age=new RoomTls.Server.NpcPublication(
      t,new byte[]{1},new byte[]{2},start);
   ok(!age.freshAt(start-1)&&age.freshAt(start+TimeUnit.MILLISECONDS.toNanos(350)));
   ok(!age.freshAt(start+TimeUnit.MILLISECONDS.toNanos(350)+1));
   List<RoomNpcWorldWire.Npc> pair=new ArrayList<>();
   for(int i=0;i<32;i++)pair.add(new RoomNpcWorldWire.Npc(i,i,0,0,7000,0));
   java.util.concurrent.CountDownLatch held=new java.util.concurrent.CountDownLatch(1),
      release=new java.util.concurrent.CountDownLatch(1),
      expiredTail=new java.util.concurrent.CountDownLatch(1),
      expiredStart=new java.util.concurrent.CountDownLatch(1);
   AtomicBoolean first=new AtomicBoolean(),holdFailed=new AtomicBoolean();
   host.setSafeEventSink(code->{
    if("NPC_HOST_FIRST_PART_SENT".equals(code)&&first.compareAndSet(false,true)){
     held.countDown();
     try{if(!release.await(5,TimeUnit.SECONDS))holdFailed.set(true);}
     catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
    }else if("HOST_QUEUED_NPC_CONTINUATION_EXPIRED".equals(code))expiredTail.countDown();
    else if("HOST_QUEUED_NPC_EXPIRED".equals(code))expiredStart.countDown();
   });
   try{
    ok(host.offerNpcWorld(1,pair));
    ok(held.await(3,TimeUnit.SECONDS));
    RoomNpcWorldWire.Chunk partial=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
    ok(partial.matches(t)&&partial.tick==1&&partial.part==0&&partial.parts==2);
    RoomTls.Client.NpcAssembly assembly=new RoomTls.Client.NpcAssembly();
    ok(assembly.accept(partial,1000)==null);
    ok(host.offerNpcWorld(2,pair)); // newer, but not selected by the held writer
    Thread.sleep(450);
    release.countDown();
    ok(expiredTail.await(3,TimeUnit.SECONDS)&&expiredStart.await(3,TimeUnit.SECONDS));
    ok(!holdFailed.get()&&host.storyCommitted()&&t.same(host.storyTicket()));
    ok(!host.offerNpcWorld(2,pair)); // rejected ticks are not reissued
    List<RoomNpcWorldWire.Npc> nextValues=Collections.singletonList(
        new RoomNpcWorldWire.Npc(7,555,0,77,4444,0));
    ok(host.offerNpcWorld(3,nextValues));
    // No expired tail of tick 1 or either chunk of tick 2 may precede this.
    RoomNpcWorldWire.Chunk fresh=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
    ok(fresh.matches(t)&&fresh.tick==3&&fresh.part==0&&fresh.parts==1);
    RoomTls.Client.NpcCompletion completed=assembly.accept(fresh,1500);
    ok(completed!=null&&completed.world.tick==3&&completed.world.npcs.size()==1&&
       completed.world.npcs.get(0).xCm==555);
    // Rejected source stamps do not reserve tick 4 or send either part.
    ok(!host.offerOriginalNpcWorld(t,4,pair,
        System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(351)));
    ok(!host.offerOriginalNpcWorld(t,4,pair,
        System.nanoTime()+TimeUnit.SECONDS.toNanos(5)));
    ok(!host.offerOriginalNpcWorld(null,4,pair,System.nanoTime()));
    ok(host.offerOriginalNpcWorld(t,4,pair,System.nanoTime()));
    RoomNpcWorldWire.Chunk a=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
    RoomNpcWorldWire.Chunk b=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
    ok(a.tick==4&&a.part==0&&b.tick==4&&b.part==1&&
       RoomNpcWorldWire.complete(a,b).npcs.size()==32);
    System.out.println("HOST_ORIGINAL_NPC_SOURCE_QUEUE_CLOCK_PASS old/future/null scope rejected; fresh same tick completes both chunks; synthetic only");
   }finally{release.countDown();host.setSafeEventSink(null);}
  }
  System.out.println("HOST_NPC_QUEUE_EXPIRY_TLS_PASS expired selected tail and unstarted pair absent on wire; same ticket recovers single and paired snapshots; synthetic only");
 }
 private static void interleavedPair(SSLContext server,SSLContext client)throws Exception{
  InetAddress loop=InetAddress.getByName("127.0.0.1");
  try(RoomTls.Server host=RoomTls.Server.start(server,loop,0,"Host","NPC continuation");
      SSLSocket socket=(SSLSocket)client.getSocketFactory().createSocket(loop,host.port())){
   socket.setSoTimeout(5000);socket.setTcpNoDelay(true);socket.startHandshake();
   DataInputStream in=new DataInputStream(socket.getInputStream());
   DataOutputStream out=new DataOutputStream(socket.getOutputStream());
   RoomWire.write(out,RoomWire.join(new RoomWire.Join("NPC fixture",new byte[16])));
   ok(next(in,RoomWire.ACCEPT).type==RoomWire.ACCEPT);
   RoomStoryWire.Ticket t=commit(host,in,out,0,1,21);
   firstPartReceiveBudget(t);
   ArrayList<RoomNpcWorldWire.Npc> first=new ArrayList<>();
   for(int i=0;i<32;i++)first.add(new RoomNpcWorldWire.Npc(i,i*17,0,-i,7000-i,0));
   List<RoomNpcWorldWire.Npc> replacement=Collections.singletonList(
       new RoomNpcWorldWire.Npc(8,555,0,77,4444,0));
   AtomicBoolean interposed=new AtomicBoolean();
   AtomicReference<Throwable> failure=new AtomicReference<>();
   host.setSafeEventSink(code->{
    if("NPC_HOST_FIRST_PART_SENT".equals(code)&&interposed.compareAndSet(false,true)){
     try{
      // Called after physical part zero and outside Server.lock. Insert
      // one ordinary reliable object event, then a newer latest NPC value.
      ok(host.offerObjectEvent(new RoomObjectEventWire.Event(t,1,1,42,
          RoomObjectEventWire.ACTIVATED,1)));
      ok(host.offerNpcWorld(2,replacement));
     }catch(Throwable e){failure.set(e);}
    }
   });
   ok(host.offerNpcWorld(1,first));
   RoomNpcWorldWire.Chunk a=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
   ok(a.tick==1&&a.part==0&&a.parts==2&&a.matches(t));
   RoomObjectEventWire.Event event=RoomObjectEventWire.parse(next(in,RoomWire.OBJECT_EVENT));
   ok(event.sequence==1&&event.matches(t)&&event.objectKey==42);
   RoomNpcWorldWire.Chunk b=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
   RoomNpcWorldWire.World completed=RoomNpcWorldWire.complete(a,b);
   ok(completed.tick==1&&completed.npcs.size()==32&&completed.npcs.get(31).xCm==31*17);
   RoomNpcWorldWire.Chunk c=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
   ok(c.tick==2&&c.part==0&&c.parts==1&&c.npcs.size()==1&&c.npcs.get(0).xCm==555);
   ok(interposed.get()&&failure.get()==null);
   System.out.println("NPC_PAIR_CONTROL_INTERLEAVE_TLS_PASS first part, ordered object event, retained second part, newer snapshot; synthetic only");
   // An old remainder must not follow an ABORT or appear on a new ticket.
   AtomicBoolean canceled=new AtomicBoolean();
   host.setSafeEventSink(code->{
    if("NPC_HOST_FIRST_PART_SENT".equals(code)&&canceled.compareAndSet(false,true)){
     try{ok(host.cancelStory());}catch(Throwable e){failure.set(e);}
    }
   });
   ok(host.offerNpcWorld(3,first));
   RoomNpcWorldWire.Chunk old=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
   ok(old.tick==3&&old.part==0&&old.parts==2);
   ok(RoomStoryWire.parse(next(in,RoomWire.STORY_ABORT)).same(t));
   ok(canceled.get()&&failure.get()==null);
   host.setSafeEventSink(null);
   RoomStoryWire.Ticket fresh=commit(host,in,out,1,2,22);
   // A captured old source (even with the first legal tick for the new
   // story) may not consume the new watermark or supply new-story values.
   ok(!host.offerOriginalNpcWorld(t,1,first));
   ok(!host.offerOriginalNpcWorld(null,1,first));
   ok(host.offerOriginalNpcWorld(fresh,1,replacement));
   ok(!host.offerOriginalNpcWorld(fresh,1,first));
   RoomNpcWorldWire.Chunk live=RoomNpcWorldWire.parse(next(in,RoomWire.NPC_WORLD));
   ok(live.matches(fresh)&&live.tick==1&&live.parts==1&&live.npcs.get(0).xCm==555);
   System.out.println("NPC_PAIR_ABORT_RETIRES_CONTINUATION_TLS_PASS same socket, new ticket sequence, no old tail; synthetic only");
   System.out.println("HOST_NPC_EXACT_PUBLICATION_SCOPE_TLS_PASS old/null ticket rejected before new tick, current values accepted; synthetic only");
  }
 }
 // Real TLS, synthetic native source, same local HOST episode on two tickets.
 private static void checkCapturedNpcTicket(RoomSession.IdentitySource identity)throws Exception{
  try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
   host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,"Host","Scoped NPC");
   until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
   guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
   until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
       guest.snapshot().roster.players.size()==2&&host.snapshot().roster.players.size()==2);
   ok(host.bindStoryGameThread()&&guest.bindStoryGameThread());
   int[] previous=null;
   for(int epoch=1;epoch<=2;epoch++){
    RoomStoryWire.Ticket ticket=host.prepareStoryFromGameThread(0,1,epoch);
    until(()->ticket.same(guest.storyStatus().ticket));
    host.observeOriginalStageIdentityFromGameThread(50,0,1);
    int episode=60+epoch;
    guest.observeOriginalStageIdentityFromGameThread(episode,0,1);
    ok(host.captureOriginalHostPropTicketFromGameThread(50,0,1).length==0);
    ok(host.attestOriginalRunningSceneFromGameThread(50,0,1,0,0,0,0,0)==1);
    ok(guest.attestOriginalRunningSceneFromGameThread(episode,0,1,ticket.sceneEpoch,
        (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,2)==2);
    until(()->host.storyStatus().committed&&guest.storyStatus().committed);
    host.observeOriginalStageIdentityFromGameThread(50,0,1);
    int[] expected=host.captureOriginalHostPropTicketFromGameThread(50,0,1);
    ok(expected.length==9&&expected[0]==ticket.sceneEpoch);
    List<RoomNpcWorldWire.Npc> invalid=Collections.singletonList(
        new RoomNpcWorldWire.Npc(0,999,0,0,5000,0));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(null,50,0,1,invalid));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(Arrays.copyOf(expected,8),50,0,1,invalid));
    for(int i=0;i<9;i++){
     int[] wrong=expected.clone();wrong[i]^=1;
     ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(wrong,50,0,1,invalid));
    }
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,51,0,1,invalid));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,1,1,invalid));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,2,invalid));
    if(previous!=null)
     ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(previous,50,0,1,invalid));
    final int tick=epoch;
    final int count=epoch==1?1:32;
    List<RoomNpcWorldWire.Npc> values=new ArrayList<>();
    for(int slot=0;slot<count;slot++)
     values.add(new RoomNpcWorldWire.Npc(slot,epoch*100+slot,slot,-slot,5000-slot,0));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,1,invalid,
        System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(351)));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,1,invalid,
        System.nanoTime()+TimeUnit.SECONDS.toNanos(5)));
    // Real production overload: native scan age plus Java preparation.
    for(int age:new int[]{-1,351,349})
     ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,1,invalid,
         System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(5),age));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,1,invalid,
        System.nanoTime()+TimeUnit.SECONDS.toNanos(1),350));
    ok(!host.publishScopedOriginalHostNpcWorldFromGameThread(null,50,0,1,invalid,
        System.nanoTime(),1));
    ok(host.publishScopedOriginalHostNpcWorldFromGameThread(expected,50,0,1,values,System.nanoTime(),1));
    until(()->{
     RoomNpcWorldWire.World v=guest.readOriginalHostNpcWorldFromGameThread();
     if(v==null||!v.matches(ticket)||v.tick!=tick||v.npcs.size()!=count)return false;
     for(int slot=0;slot<count;slot++){
      RoomNpcWorldWire.Npc npc=v.npcs.get(slot);
      ok(npc.slot==slot&&npc.xCm==tick*100+slot&&npc.yCm==slot&&
         npc.zCm==-slot&&npc.healthCenti==5000-slot&&npc.flags==0);
     }
     return true;
    });
    previous=expected;
    if(epoch==1){
     ok(host.cancelStoryFromGameThread());
     until(()->guest.storyStatus().ticket==null);
    }
   }
   System.out.println("ORIGINAL_HOST_NPC_CAPTURED_TICKET_TLS_PASS exact nine words, retired same-episode ticket and wrong source rejected without consuming tick; synthetic only");
   System.out.println("ORIGINAL_HOST_NPC_JAVA_SOURCE_QUEUE_CLOCK_PASS scoped session refuses old/future source without consuming host tick; synthetic only");
   System.out.println("ORIGINAL_HOST_NPC_NATIVE_JAVA_BUDGET_PASS invalid/combined expired/future source rejected, same tick delivers one and both chunks on exact tickets; synthetic only");
  }
 }
 public static void main(String[]args)throws Exception {
  ok(RoomTls.Client.npcRemainingMs(1000,1000)==350);
  ok(RoomTls.Client.npcRemainingMs(1000,1345)==5);
  ok(RoomTls.Client.npcRemainingMs(1000,1350)==0);
  ok(RoomTls.Client.npcRemainingMs(1000,1351)==-1);
  ok(RoomTls.Client.npcRemainingMs(1000,999)==-1);
  ok(RoomTls.Client.npcRemainingMs(0,1000)==-1);
  System.out.println("GUEST_NPC_RECEIVE_BUDGET_JAVA_PASS deterministic receive duration; synthetic only");
  SSLContext context=TlsRoomTest.host(Paths.get(args[0]));
  byte[] fp=TlsRoomTest.fingerprint(Paths.get(args[0]));
  interleavedPair(context,RoomTls.pinnedContext(fp));
  expiredPublicationAndTail(context,RoomTls.pinnedContext(fp));
  RoomSession.IdentitySource identity=()->new RoomSession.HostIdentity(context,fp);
  try(RoomSession host=RoomSession.create();RoomSession guest=RoomSession.create()){
   host.startHost(identity,InetAddress.getByName("127.0.0.1"),0,"Host","NPC world");
   until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
   RoomSession.Status endpoint=host.snapshot();
   guest.join("127.0.0.1:"+endpoint.port,endpoint.fingerprint,"Guest");
   until(()->host.snapshot().roster.players.size()==2&&
         guest.snapshot().phase==RoomSession.Phase.JOINED&&
         guest.snapshot().roster.players.size()==2);
   ok(host.bindStoryGameThread());
   ok(guest.bindStoryGameThread());
   ArrayList<RoomNpcWorldWire.Npc> npcs=new ArrayList<>();
   for(int i=0;i<32;i++)
    npcs.add(new RoomNpcWorldWire.Npc(i,i*90,0,-i*70,8000-i*30,i%2));
   ok(!host.publishOriginalHostNpcWorldFromGameThread(1,npcs));
   ok(guest.readOriginalHostNpcWorldFromGameThread()==null);
   ok(host.requestTwoPhoneFirstStageFromLobby());
   RoomStoryWire.Ticket t=host.storyStatus().ticket;
   until(()->guest.storyStatus().ticket!=null&&
      guest.storyStatus().ticket.same(t));
   ok(host.observeOriginalStageIdentityFromGameThread(55,0,1));
   ok(guest.observeOriginalStageIdentityFromGameThread(61,0,1));
   ok(host.attestOriginalRunningSceneFromGameThread(55,0,1,0,0,0,0,0)==1);
   ok(guest.attestOriginalRunningSceneFromGameThread(
       61,0,1,t.sceneEpoch,(int)t.rosterRevision,
       (int)(t.token>>>32),(int)t.token,2)==2);
   until(()->host.storyStatus().committed&&guest.storyStatus().committed);
   // First actual source sample can only originate on original game
   // thread and must match the host's independent native source gate.
   ok(!host.publishOriginalHostNpcWorldFromGameThread(56,npcs));
   ok(host.publishOriginalHostNpcWorldFromGameThread(55,npcs));
   until(()->{
    RoomNpcWorldWire.World v=guest.readOriginalHostNpcWorldFromGameThread();
    return v!=null&&v.tick>0&&v.npcs.size()==32;
   });
   RoomNpcWorldWire.World first=guest.readOriginalHostNpcWorldFromGameThread();
   ok(first.matches(t)&&first.npcs.get(31).slot==31);
   // Ordinary successive source samples cross the two-part/one-part
   // boundary on the same room and ticket. Each completion must contain
   // exactly the matching values, including its last occupied source slot.
   int previous=first.tick;
   for(int count:new int[]{25,24,32}){
    ArrayList<RoomNpcWorldWire.Npc> expected=new ArrayList<>();
    for(int i=0;i<count;i++)
     expected.add(new RoomNpcWorldWire.Npc(i,i*90+count,0,-i*70,9000-count-i*30,i%2));
    host.observeOriginalStageIdentityFromGameThread(55,0,1); // refresh same source episode
    ok(host.publishOriginalHostNpcWorldFromGameThread(55,expected));
    final int prior=previous;
    RoomNpcWorldWire.World[] accepted={null};
    until(()->{
     RoomNpcWorldWire.World value=guest.readOriginalHostNpcWorldFromGameThread();
     if(value==null||value.tick<=prior)return false;
     accepted[0]=value;return true;
    });
    RoomNpcWorldWire.World value=accepted[0];
    ok(value.matches(t)&&value.npcs.size()==count);
    for(int i=0;i<count;i++){
     RoomNpcWorldWire.Npc a=value.npcs.get(i),b=expected.get(i);
     ok(a.slot==b.slot&&a.xCm==b.xCm&&a.yCm==b.yCm&&a.zCm==b.zCm&&
        a.healthCenti==b.healthCenti&&a.flags==b.flags);
    }
    previous=value.tick;
   }
   System.out.println("NPC_PUBLICATION_BOUNDARY_SEQUENCE_PASS: 32/25/24/32 values on one TLS room; SYNTHETIC SOURCE ONLY");
   ok(!host.publishOriginalHostNpcWorldFromGameThread(56,npcs));
   ok(host.publishOriginalHostNpcWorldFromGameThread(55,Collections.emptyList()));
   until(()->{
    RoomNpcWorldWire.World v=guest.readOriginalHostNpcWorldFromGameThread();
    return v!=null&&v.tick>first.tick&&v.npcs.isEmpty();
   });
   ok(host.cancelStoryFromGameThread());
   until(()->guest.storyStatus().ticket==null);
   ok(guest.readOriginalHostNpcWorldFromGameThread()==null);
   ok(!host.publishOriginalHostNpcWorldFromGameThread(55,npcs));
  }
  checkCapturedNpcTicket(identity);
  System.out.println("ORIGINAL_NPC_WORLD_REAL_TLS_PASS: 32 host NPC values, 2 complete chunks, source ticket, empty/reset, no guest engine writes");
 }
}
