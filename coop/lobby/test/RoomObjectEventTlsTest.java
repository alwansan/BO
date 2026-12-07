package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;
/** Four real encrypted sockets, synthetic host-owned environment events. */
public final class RoomObjectEventTlsTest {
 private interface Check{boolean okay()throws Exception;}
 private static void yes(boolean v){if(!v)throw new AssertionError("Object event TLS");}
 private static void until(Check c)throws Exception{
  long cutoff=System.nanoTime()+TimeUnit.SECONDS.toNanos(12);
  while(!c.okay()){
   if(System.nanoTime()>cutoff)throw new AssertionError("Object event timeout");
   Thread.sleep(12);
  }
 }
  // Fixture-only inspection under the actual TLS lifecycle lock: establish
 // that the next event really arrived, without removing or fabricating it.
 private static int queuedObjectSequence(RoomSession guest)throws Exception{
  java.lang.reflect.Field clientField=RoomSession.class.getDeclaredField("client");
  clientField.setAccessible(true);
  RoomTls.Client client=(RoomTls.Client)clientField.get(guest);
  java.lang.reflect.Field lockField=RoomTls.Client.class.getDeclaredField("lifecycle");
  java.lang.reflect.Field queueField=RoomTls.Client.class.getDeclaredField("objectEvents");
  lockField.setAccessible(true);queueField.setAccessible(true);
  synchronized(lockField.get(client)){
   RoomObjectEventWire.Event event=(RoomObjectEventWire.Event)
       ((java.util.ArrayDeque<?>)queueField.get(client)).peekFirst();
   return event==null?0:event.sequence;
  }
 }
 private static int[] objectPollScope(RoomStoryWire.Ticket t,int episode){
  return new int[]{episode,t.mission,t.stage,t.sceneEpoch,(int)t.rosterRevision,
      (int)(t.token>>>32),(int)t.token,2,t.participants};
 }
 private static void rejectObjectSourceAge(RoomSession guest,RoomStoryWire.Ticket ticket)
     throws Exception{
  until(()->queuedObjectSequence(guest)==2);
  java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
  stamp.setAccessible(true);
  long saved=stamp.getLong(guest);
  try{
   for(long invalid:new long[]{System.nanoTime()+TimeUnit.SECONDS.toNanos(60),
                              System.nanoTime()-TimeUnit.SECONDS.toNanos(60)}){
    stamp.setLong(guest,invalid);
    yes(java.util.Arrays.equals(guest.pollOriginalHostObjectEventFrameFromGameThread(),new int[]{-2}));
    int[] scope=objectPollScope(ticket,61);
    yes(java.util.Arrays.equals(guest.pollOriginalHostObjectEventFrameFromGameThread(scope,true),new int[]{-2}));
    scope[0]++;
    yes(java.util.Arrays.equals(guest.pollOriginalHostObjectEventFrameFromGameThread(scope,true),new int[]{-1}));
    yes(queuedObjectSequence(guest)==2);
    yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
        ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,1));
    yes(guest.storyStatus().committed&&ticket.same(guest.storyStatus().ticket));
   }
   // No attested timestamp is distinct from a stale nonzero one.
   stamp.setLong(guest,0);
   yes(java.util.Arrays.equals(guest.pollOriginalHostObjectEventFrameFromGameThread(),new int[]{-1}));
   yes(queuedObjectSequence(guest)==2);
   yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
       ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,1));
  }finally{stamp.setLong(guest,saved);}
  yes(guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
      ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,1));
 }
 /** Full RoomSession -> real TLS -> guest ORIGINAL GAME-THREAD JNI
   * frame; native scene signals are synthetic here, never a BLACK engine.
   * Ensures -1 revocation, -2 temporary age denial, 0 no-event and exact object/part host frames. */
  static void sessionBridge(String identityPath)throws Exception {
   SSLContext context=TlsRoomTest.host(Paths.get(identityPath));
   byte[] fingerprint=TlsRoomTest.fingerprint(Paths.get(identityPath));
   RoomSession.IdentitySource identity=()->
       new RoomSession.HostIdentity(context,fingerprint);
   InetAddress loop=InetAddress.getByName("127.0.0.1");
   try(RoomSession host=RoomSession.create();
       RoomSession guest=RoomSession.create()){
    host.startHost(identity,loop,0,"Host","First");
    until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
    RoomSession.Status endpoint=host.snapshot();
    guest.join("127.0.0.1:"+endpoint.port,endpoint.fingerprint,"Guest");
    until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
               guest.snapshot().roster.players.size()==2&&
               host.snapshot().roster.players.size()==2);
    yes(host.bindStoryGameThread()&&guest.bindStoryGameThread());
    yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==-1);
    yes(host.requestTwoPhoneFirstStageFromLobby());
    RoomStoryWire.Ticket ticket=host.storyStatus().ticket;
    until(()->guest.storyStatus().ticket!=null);
    yes(host.observeOriginalStageIdentityFromGameThread(55,0,1));
    yes(guest.observeOriginalStageIdentityFromGameThread(61,0,1));
    yes(host.captureOriginalHostPropTicketFromGameThread(55,0,1).length==0);
    yes(host.attestOriginalRunningSceneFromGameThread(55,0,1,0,0,0,0,0)==1);
    yes(guest.attestOriginalRunningSceneFromGameThread(
         61,0,1,ticket.sceneEpoch,(int)ticket.rosterRevision,
         (int)(ticket.token>>>32),(int)ticket.token,2)==2);
    until(()->host.storyStatus().committed&&guest.storyStatus().committed);
    yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==0);
    yes(!host.offerOriginalHostObjectEventFromGameThread(
         56,1,1,77L,RoomObjectEventWire.DESTROYED,1));
    yes(host.offerOriginalHostObjectEventFromGameThread(
         55,1,1,77L,RoomObjectEventWire.DESTROYED,1));
    final int[][] received=new int[1][];
    until(()->{
     int[] frame=guest.pollOriginalHostObjectEventFrameFromGameThread();
     if(frame.length==10)received[0]=frame;
     return received[0]!=null;
    });
    int[] frame=received[0];
     yes(frame[0]==ticket.sceneEpoch&&frame[1]==ticket.rosterRevision&&
        frame[2]==(int)(ticket.token>>>32)&&frame[3]==(int)ticket.token&&
        frame[4]==1&&frame[5]==1&&frame[6]==0&&frame[7]==77&&
         frame[8]==RoomObjectEventWire.DESTROYED&&frame[9]==1);
     final long key=RoomObjectEventWire.propKey(7,20,14);
     final int health=Float.floatToRawIntBits(35f);
     final int[] captured=host.captureOriginalHostPropTicketFromGameThread(55,0,1);
     yes(captured.length==9&&captured[0]==ticket.sceneEpoch&&
         captured[1]==(int)ticket.rosterRevision&&captured[2]==(int)(ticket.token>>>32)&&
         captured[3]==(int)ticket.token&&captured[4]==ticket.participants);
     java.nio.ByteBuffer sid=java.nio.ByteBuffer.wrap(ticket.session());
     for(int n=5;n<9;n++)yes(captured[n]==sid.getInt());
     yes(guest.captureOriginalHostPropTicketFromGameThread(61,0,1).length==0);
     yes(host.captureOriginalHostPropTicketFromGameThread(54,0,1).length==0);
     yes(host.captureOriginalHostPropTicketFromGameThread(55,0,2).length==0);
     yes(!host.offerScopedOriginalHostPropDepletionFromGameThread(null,55,0,1,key,1,2,3,health));
     yes(!host.offerScopedOriginalHostPropDepletionFromGameThread(new int[8],55,0,1,key,1,2,3,health));
     for(int n=0;n<captured.length;n++){
      int[] wrong=captured.clone();wrong[n]^=1;
      yes(!host.offerScopedOriginalHostPropDepletionFromGameThread(wrong,55,0,1,key,1,2,3,health));
     }
     yes(!guest.offerScopedOriginalHostPropDepletionFromGameThread(captured,61,0,1,key,1,2,3,health));
     final boolean[] denied={false,false};
     Thread sourceWorker=new Thread(()->{
      denied[0]=host.captureOriginalHostPropTicketFromGameThread(55,0,1).length==0;
      denied[1]=!host.offerScopedOriginalHostPropDepletionFromGameThread(captured,55,0,1,key,1,2,3,health);
     });
     sourceWorker.start();sourceWorker.join();yes(denied[0]&&denied[1]);
     yes(!guest.offerOriginalHostPropDepletionFromGameThread(61,0,1,key,1,2,3,health));
     yes(!host.offerOriginalHostPropDepletionFromGameThread(54,0,1,key,1,2,3,health));
     yes(!host.offerOriginalHostPropDepletionFromGameThread(55,0,2,key,1,2,3,health));
     yes(!host.offerOriginalHostPropDepletionFromGameThread(55,0,1,key,1,2,3,0));
     yes(host.offerScopedOriginalHostPropDepletionFromGameThread(captured,55,0,1,key,1,2,3,health));
     rejectObjectSourceAge(guest,ticket);
     received[0]=null;
     until(()->{
      int[] reply=guest.pollOriginalHostObjectEventFrameFromGameThread();
      if(reply.length==14)received[0]=reply;
      return received[0]!=null;
     });
     int[] part=received[0];
      yes(part[0]==ticket.sceneEpoch&&part[1]==ticket.rosterRevision&&part[4]==2&&part[5]==2&&
         part[6]==7&&part[7]==((20<<16)|14)&&part[8]==RoomObjectEventWire.PART_DEPLETED&&
          part[9]==1&&part[10]==1&&part[11]==2&&part[12]==3&&part[13]==health);
     System.out.println("ORIGINAL_GUEST_OBJECT_SOURCE_AGE_FIFO_TLS_PASS: invalid local age cannot pop queued seq2 or authorize seq1; restored fixture consumes exact seq2; no engine apply");
     System.out.println("ORIGINAL_GUEST_OBJECT_PAUSE_CLASSIFICATION_TLS_PASS nonzero invalid age paused, missing stamp and reload revoked, exact FIFO restored; synthetic only");
      yes(guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,3));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(60,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token+1,2,3,2));
      yes(!host.isOriginalHostObjectScopeCurrentFromGameThread(55,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,1,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,2,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch+1,(int)ticket.rosterRevision,ticket.token,2,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision+1,ticket.token,2,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,3,3,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,7,2));
      yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,0));
    yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==0);
     final boolean[] foreign={true,true};
     Thread worker=new Thread(()->{
      foreign[0]=guest.pollOriginalHostObjectEventFrameFromGameThread()[0]!=-1;
      foreign[1]=guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
          ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2);
    });
     worker.start();worker.join();yes(!foreign[0]&&!foreign[1]);
     yes(guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
     Thread.sleep(3100); // source witness freshness, not transport disconnect
     yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
     guest.observeOriginalStageIdentityFromGameThread(61,0,1); // same identity refresh is not a new stage
     yes(guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
     yes(guest.observeOriginalStageIdentityFromGameThread(62,0,1));
     yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
     // Old TLS COMMIT can coexist with a guest reload of the same stage.
     // Do not dequeue into the native FIFO without the new episode witness.
     yes(guest.storyStatus().committed&&ticket.same(guest.storyStatus().ticket));
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==-1);
     host.observeOriginalStageIdentityFromGameThread(55,0,1);
     yes(host.offerOriginalHostPropDepletionFromGameThread(55,0,1,key,0,2,3,health));
     for(int i=0;i<20;i++){
      yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==-1);
      Thread.sleep(10);
     }
     System.out.println("OBJECT_EVENT_RELOAD_SCOPE_REJECTED: same stage, changed original episode, old ticket still committed");
    yes(host.cancelStoryFromGameThread());
    until(()->guest.storyStatus().ticket==null);
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==-1);
     yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(61,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,2));
     // A new host ticket and fresh original attestation, not a same-ticket
     // refresh, reopen the synthetic source bridge. Old sequence 3 is gone.
     // Same-episode refresh renews freshness but returns false: it is not
     // a newly observed original scene. Keep that episode to isolate rollover.
     yes(!host.observeOriginalStageIdentityFromGameThread(55,0,1));
     yes(host.captureOriginalHostPropTicketFromGameThread(55,0,1).length==0);
     yes(!host.offerScopedOriginalHostPropDepletionFromGameThread(captured,55,0,1,key,1,2,3,health));
     RoomStoryWire.Ticket next=host.prepareStoryFromGameThread(0,1,ticket.sceneEpoch+1);
     until(()->next.same(guest.storyStatus().ticket));
     yes(guest.observeOriginalStageIdentityFromGameThread(63,0,1));
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==-1);
     yes(host.attestOriginalRunningSceneFromGameThread(55,0,1,0,0,0,0,0)==1);
     yes(guest.attestOriginalRunningSceneFromGameThread(63,0,1,next.sceneEpoch,
          (int)next.rosterRevision,(int)(next.token>>>32),(int)next.token,2)==2);
     until(()->host.storyStatus().committed&&guest.storyStatus().committed);
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==0);
     final int[] fresh=host.captureOriginalHostPropTicketFromGameThread(55,0,1);
     yes(fresh.length==9&&!java.util.Arrays.equals(captured,fresh));
     yes(!host.offerScopedOriginalHostPropDepletionFromGameThread(captured,55,0,1,key,1,2,3,health));
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]==0);
     yes(host.offerScopedOriginalHostPropDepletionFromGameThread(fresh,55,0,1,key,1,2,3,health));
     until(()->queuedObjectSequence(guest)==1);
     final int[] scope=objectPollScope(next,63);
     for(boolean dequeue:new boolean[]{false,true}){
      yes(guest.pollOriginalHostObjectEventFrameFromGameThread(null,dequeue)[0]==-1);
      yes(guest.pollOriginalHostObjectEventFrameFromGameThread(java.util.Arrays.copyOf(scope,8),dequeue)[0]==-1);
      yes(guest.pollOriginalHostObjectEventFrameFromGameThread(objectPollScope(ticket,61),dequeue)[0]==-1);
      for(int word=0;word<scope.length;word++){
       int[] wrong=scope.clone();wrong[word]^=1;
       yes(guest.pollOriginalHostObjectEventFrameFromGameThread(wrong,dequeue)[0]==-1);
       yes(queuedObjectSequence(guest)==1);
      }
     }
     yes(guest.pollOriginalHostObjectEventFrameFromGameThread(scope,false)[0]==0);
     yes(queuedObjectSequence(guest)==1);
     yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(63,0,1,
         next.sceneEpoch,(int)next.rosterRevision,next.token,2,3,1));
     received[0]=null;
     until(()->{
      int[] reply=guest.pollOriginalHostObjectEventFrameFromGameThread(scope,true);
      if(reply.length==14)received[0]=reply;
      return received[0]!=null;
     });
     yes(received[0][0]==next.sceneEpoch&&received[0][2]==(int)(next.token>>>32)&&
         received[0][3]==(int)next.token&&received[0][4]==1&&received[0][10]==1);
     System.out.println("ORIGINAL_GUEST_OBJECT_EXACT_POLL_SCOPE_TLS_PASS stale ticket and all nine wrong native words leave sequence one queued; exact status-only preserves, exact dequeue delivers; synthetic only");
     yes(!guest.isOriginalHostObjectScopeCurrentFromGameThread(63,0,1,
         ticket.sceneEpoch,(int)ticket.rosterRevision,ticket.token,2,3,1));
     yes(guest.isOriginalHostObjectScopeCurrentFromGameThread(63,0,1,
         next.sceneEpoch,(int)next.rosterRevision,next.token,2,3,1));
     System.out.println("OBJECT_EVENT_HOST_PRECALL_TICKET_PASS: stale full ticket rejected even in same host episode; new sequence 1");
     System.out.println("OBJECT_EVENT_FRESH_TICKET_PASS: old scope denied, new independent synthetic attestation and sequence 1");
   }
  }
 // Real TLS COMMIT and a genuinely queued object event. Exercise the
 // exact roster publication seam with a valid parsed replacement revision
 // while holding the client monitor so no reader can interfere. This is
 // not a claim that a normal departure sends ROSTER before ABORT.
 private static void rosterPublicationRetiresObjectInbox(SSLContext hostTls,
       SSLContext guestTls,InetAddress ip)throws Exception{
  try(RoomTls.Server host=RoomTls.Server.start(hostTls,ip,0,"Host","Roster retirement");
      RoomTls.Client guest=RoomTls.Client.connect(guestTls,ip,host.port(),"Guest");
      RoomTls.Client leaving=RoomTls.Client.connect(guestTls,ip,host.port(),"Leaving")){
   until(()->host.snapshot().players.size()==3&&guest.snapshot().players.size()==3&&
             leaving.snapshot().players.size()==3);
   RoomStoryWire.Ticket exact=host.prepareStory(0,1,79);
   until(()->exact.same(guest.storyTicket())&&exact.same(leaving.storyTicket()));
   yes(!host.hostSceneLoaded(0,1,79));
   yes(guest.acknowledgeSceneLoaded(0,1,79)&&leaving.acknowledgeSceneLoaded(0,1,79));
   until(()->host.storyCommitted()&&guest.storyCommitted()&&leaving.storyCommitted());
   java.lang.reflect.Field lock=RoomTls.Client.class.getDeclaredField("lifecycle");
   java.lang.reflect.Field queue=RoomTls.Client.class.getDeclaredField("objectEvents");
   lock.setAccessible(true);queue.setAccessible(true);
   Object monitor=lock.get(guest);
   java.util.ArrayDeque<?> pending=(java.util.ArrayDeque<?>)queue.get(guest);
   yes(host.offerObjectEvent(new RoomObjectEventWire.Event(exact,1,1,99L,1,1)));
   until(()->{synchronized(monitor){return pending.size()==1;}});
   synchronized(monitor){
    RoomWire.State old=guest.snapshot();
    RoomWire.State same=RoomWire.parseState(RoomWire.decode(RoomWire.state(
        RoomWire.ROSTER,old.session,old.nonce,old.self,old.revision,old.room,old.players)));
    guest.publish(same);
    yes(guest.storyCommitted()&&exact.same(guest.storyTicket())&&pending.size()==1);
    // Same revision cannot change cardinality, wire ID, compact slot
    // order or display name. Exercise the actual publication transaction.
    java.util.List<java.util.List<RoomWire.Player>> invalid=new java.util.ArrayList<>();
    java.util.List<RoomWire.Player> removed=new java.util.ArrayList<>(old.players);
    removed.removeIf(p->p.id==leaving.snapshot().self);
    invalid.add(removed);
    int otherIndex=old.players.get(1).id==old.self?2:1;
    java.util.List<RoomWire.Player> replaced=new java.util.ArrayList<>(old.players);
    RoomWire.Player other=replaced.get(otherIndex);
    replaced.set(otherIndex,new RoomWire.Player(999,other.name));
    invalid.add(replaced);
    java.util.List<RoomWire.Player> reordered=new java.util.ArrayList<>(old.players);
    java.util.Collections.swap(reordered,1,2);
    invalid.add(reordered);
    java.util.List<RoomWire.Player> renamed=new java.util.ArrayList<>(old.players);
    renamed.set(otherIndex,new RoomWire.Player(other.id,"Different"));
    invalid.add(renamed);
    for(java.util.List<RoomWire.Player> players:invalid){
     RoomWire.State contradictory=RoomWire.parseState(RoomWire.decode(RoomWire.state(
         RoomWire.ROSTER,old.session,old.nonce,old.self,old.revision,old.room,players)));
     try{
      guest.publish(contradictory);
      throw new AssertionError("Same revision accepted different roster");
     }catch(java.io.IOException expected){
      yes("Roster changed without revision".equals(expected.getMessage()));
     }
     RoomWire.State retained=guest.snapshot();
     yes(retained.revision==old.revision&&retained.players.size()==old.players.size());
     for(int i=0;i<old.players.size();i++)
      yes(retained.players.get(i).id==old.players.get(i).id&&
          retained.players.get(i).name.equals(old.players.get(i).name));
     yes(guest.storyCommitted()&&exact.same(guest.storyTicket())&&pending.size()==1);
    }
    System.out.println("GUEST_SAME_REVISION_ROSTER_IDENTITY_PASS count, wire ID, order and name rejected before publication; queued event unchanged; synthetic fixture only");
    java.util.List<RoomWire.Player> remaining=new java.util.ArrayList<>(old.players);
    remaining.removeIf(p->p.id==leaving.snapshot().self);
    yes(remaining.size()==2);
    RoomWire.State changed=RoomWire.parseState(RoomWire.decode(RoomWire.state(
        RoomWire.ROSTER,old.session,old.nonce,old.self,old.revision+1,old.room,remaining)));
    guest.publish(changed);
    yes(guest.snapshot().revision==old.revision+1&&guest.snapshot().players.size()==2);
    yes(guest.storyTicket()==null&&!guest.storyCommitted()&&pending.isEmpty());
    yes(guest.pollHostObjectEvent(exact)==null&&guest.pollHostObjectEvent()==null);
    yes(guest.isRunning());
    // The fixture does not change the host's real roster. Close after the
    // transaction rather than assert future network behavior of that seam.
   }
  }
  System.out.println("GUEST_ROSTER_ATOMIC_STORY_RETIREMENT_TLS_PASS same revision preserves queued event; new revision atomically clears story and inbox; synthetic roster fixture only");
 }
 public static void main(String[]args)throws Exception{
  SSLContext hostTls=TlsRoomTest.host(Paths.get(args[0]));
  SSLContext guestTls=RoomTls.pinnedContext(TlsRoomTest.fingerprint(Paths.get(args[0])));
  InetAddress ip=InetAddress.getByName("127.0.0.1");
  rosterPublicationRetiresObjectInbox(hostTls,guestTls,ip);
  try(RoomTls.Server host=RoomTls.Server.start(hostTls,ip,0,"Host","Objects");
      RoomTls.Client g2=RoomTls.Client.connect(guestTls,ip,host.port(),"G2");
      RoomTls.Client g3=RoomTls.Client.connect(guestTls,ip,host.port(),"G3");
      RoomTls.Client g4=RoomTls.Client.connect(guestTls,ip,host.port(),"G4")){
   until(()->host.snapshot().players.size()==4&&
             g2.snapshot().players.size()==4&&
             g3.snapshot().players.size()==4&&
             g4.snapshot().players.size()==4);
   RoomStoryWire.Ticket t=host.prepareStory(0,1,100);
   RoomObjectEventWire.Event a=new RoomObjectEventWire.Event(t,1,1,101L,1,1);
   yes(!host.offerObjectEvent(a));
   until(()->g2.storyTicket()!=null&&g3.storyTicket()!=null&&g4.storyTicket()!=null);
   yes(!host.hostSceneLoaded(0,1,100));
   yes(g2.acknowledgeSceneLoaded(0,1,100));
   yes(g3.acknowledgeSceneLoaded(0,1,100));
   yes(g4.acknowledgeSceneLoaded(0,1,100));
   until(()->host.storyCommitted()&&g2.storyCommitted()&&
             g3.storyCommitted()&&g4.storyCommitted());
   yes(host.offerObjectEvent(a));
   yes(!host.offerObjectEvent(a));
   // A stale expected ticket must not consume a valid queued event.
   byte[] wrongSession=t.session();wrongSession[0]^=1;
   RoomStoryWire.Ticket wrong=new RoomStoryWire.Ticket(wrongSession,t.token,
       t.rosterRevision,t.mission,t.stage,t.sceneEpoch,t.participants);
   for(int i=0;i<20;i++){
    yes(g2.pollHostObjectEvent(wrong)==null);
    yes(g2.pollHostObjectEvent((RoomStoryWire.Ticket)null)==null);
    Thread.sleep(10);
   }
   final RoomObjectEventWire.Event[] seen=new RoomObjectEventWire.Event[3];
   until(()->{
    if(seen[0]==null)seen[0]=g2.pollHostObjectEvent(t);
    if(seen[1]==null)seen[1]=g3.pollHostObjectEvent();
    if(seen[2]==null)seen[2]=g4.pollHostObjectEvent();
    return seen[0]!=null&&seen[1]!=null&&seen[2]!=null;
   });
   for(RoomObjectEventWire.Event e:seen)
    yes(e.matches(t)&&e.sequence==1&&e.objectKey==101L&&e.kind==1);
   System.out.println("OBJECT_EVENT_EXACT_TICKET_FIFO_PASS: stale expected scope cannot pop a valid event");
   yes(g2.pollHostObjectEvent()==null);
   RoomObjectEventWire.Event second=new RoomObjectEventWire.Event(t,2,2,102L,2,3);
   yes(host.offerObjectEvent(second));
   final RoomObjectEventWire.Event[] next=new RoomObjectEventWire.Event[3];
   until(()->{
    if(next[0]==null)next[0]=g2.pollHostObjectEvent();
    if(next[1]==null)next[1]=g3.pollHostObjectEvent();
    if(next[2]==null)next[2]=g4.pollHostObjectEvent();
    return next[0]!=null&&next[1]!=null&&next[2]!=null;
   });
   for(RoomObjectEventWire.Event e:next)yes(e.sequence==2&&e.objectKey==102L);
   // An event with a valid next sequence but a time-travelled source
   // tick must be rejected BEFORE any encrypted packet is sent.
   yes(!host.offerObjectEvent(new RoomObjectEventWire.Event(
       t,3,1,103L,RoomObjectEventWire.ACTIVATED,1)));
    final long depletedKey=RoomObjectEventWire.propKey(7,6,2);
    yes(host.offerObjectEvent(RoomObjectEventWire.depletedPart(t,3,3,depletedKey,2,4,17,0x3F800000)));
   final RoomObjectEventWire.Event[] third=new RoomObjectEventWire.Event[3];
   until(()->{
    if(third[0]==null)third[0]=g2.pollHostObjectEvent();
    if(third[1]==null)third[1]=g3.pollHostObjectEvent();
    if(third[2]==null)third[2]=g4.pollHostObjectEvent();
    return third[0]!=null&&third[1]!=null&&third[2]!=null;
   });
   for(RoomObjectEventWire.Event e:third)
     yes(e.sequence==3&&e.tick==3&&e.objectKey==depletedKey&&
         e.part.index==2&&e.part.count==4&&e.part.definition==17&&e.part.healthBits==0x3F800000);
   yes(host.cancelStory());
   until(()->g2.storyTicket()==null&&g3.storyTicket()==null&&g4.storyTicket()==null);
   yes(g2.pollHostObjectEvent()==null);
   yes(!host.offerObjectEvent(new RoomObjectEventWire.Event(t,3,3,103L,1,1)));
  }
  sessionBridge(args[0]);
   System.out.println("OBJECT_EVENT_REAL_TLS_PASS: 4 players ordered host-only part events, replay and scene abort");
 }
}
