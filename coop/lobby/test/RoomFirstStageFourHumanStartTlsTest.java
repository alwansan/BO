// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;
/** REAL encrypted four-human room; FIRST-stage UI START and ticket propagation.
 * The BLACK original engine is NOT running in this JVM contract test. */
public final class RoomFirstStageFourHumanStartTlsTest {
 private interface Check { boolean ready()throws Exception; }
 private static void ok(boolean b){if(!b)throw new AssertionError("four-human room start");}
 private static void until(Check c)throws Exception {
  long limit=System.nanoTime()+TimeUnit.SECONDS.toNanos(15);
  while(!c.ready()){
   if(System.nanoTime()>limit)throw new AssertionError("START timeout");
   Thread.sleep(15);
  }
 }
 public static void main(String[]args)throws Exception{
  SSLContext tls=TlsRoomTest.host(Paths.get(args[0]));
  byte[] fp=TlsRoomTest.fingerprint(Paths.get(args[0]));
  RoomSession.IdentitySource owner=()->new RoomSession.HostIdentity(tls,fp);
  try(RoomSession host=RoomSession.create();
      RoomSession second=RoomSession.create();
      RoomSession third=RoomSession.create();
      RoomSession fourth=RoomSession.create()){
   host.startHost(owner,InetAddress.getByName("127.0.0.1"),0,"Host","4 ORIGINAL");
   until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
   ok(!host.requestTwoPhoneFirstStageFromLobby()); // no participants
   RoomSession.Status h=host.snapshot();
   String address="127.0.0.1:"+h.port;
   second.join(address,h.fingerprint,"P2");
   third.join(address,h.fingerprint,"P3");
   fourth.join(address,h.fingerprint,"P4");
   RoomSession[] guests={second,third,fourth};
   until(()->{
    if(host.snapshot().roster.players.size()!=4)return false;
    for(RoomSession g:guests)
     if(g.snapshot().phase!=RoomSession.Phase.JOINED||
        g.snapshot().roster.players.size()!=4)return false;
    return true;
   });
   ok(host.requestTwoPhoneFirstStageFromLobby());
   ok(!host.requestTwoPhoneFirstStageFromLobby()); // prevent replay
   RoomStoryWire.Ticket t=host.storyStatus().ticket;
   ok(t!=null&&t.mission==0&&t.stage==1&&t.participants==15);
   until(()->{
    for(RoomSession g:guests){
     RoomStoryWire.Ticket other=g.storyStatus().ticket;
     if(other==null||!other.same(t))return false;
    }
    return true;
   });
   int[] sender=host.firstStageAutoMenuPlanFromOriginalFrontend();
   ok(sender.length==8&&sender[0]==t.sceneEpoch&&
      sender[1]==0&&sender[2]==1&&sender[6]==1&&sender[7]==15);
   for(RoomSession guest:guests){
    RoomWire.State roster=guest.snapshot().roster;
    int index=RoomWire.storySlot(roster,roster.self);
    int[] intent=guest.firstStageAutoMenuPlanFromOriginalFrontend();
    ok(index>=2&&index<=4&&intent[0]==t.sceneEpoch&&
       intent[1]==0&&intent[2]==1&&intent[6]==index&&intent[7]==15);
    ok(Arrays.equals(intent,guest.guestPreparedStoryFromOriginalFrontend()));
    ok(intent[3]==(int)t.rosterRevision&&intent[4]==(int)(t.token>>>32)&&
       intent[5]==(int)t.token);
    ok(!guest.storyStatus().committed); // START not READY/COMMIT
   }
   ok(!host.storyStatus().committed);
   ok(host.bindStoryGameThread());
   ok(!host.reportSceneLoadedFromGameThread(0,1,t.sceneEpoch));
   ok(host.storyStatus().readyMask==1&&!host.storyStatus().committed);
   ok(Arrays.equals(host.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
   for(RoomSession guest:guests)
    ok(guest.firstStageAutoMenuPlanFromOriginalFrontend()[0]==t.sceneEpoch);
   ok(host.cancelStoryFromGameThread());
   until(()->{
    for(RoomSession g:guests)
     if(g.storyStatus().ticket!=null)return false;
    return true;
   });
   ok(host.firstStageAutoMenuPlanFromOriginalFrontend()[0]==0);
   for(RoomSession g:guests){
    ok(Arrays.equals(g.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
    ok(Arrays.equals(g.guestPreparedStoryFromOriginalFrontend(),new int[8]));
   }
   // New PREPARE on the same roster must not inherit the retired token.
   ok(host.requestTwoPhoneFirstStageFromLobby());
   RoomStoryWire.Ticket next=host.storyStatus().ticket;
   ok(next!=null&&!next.same(t)&&next.rosterRevision==t.rosterRevision);
   until(()->{
    for(RoomSession g:guests){
     RoomStoryWire.Ticket current=g.storyStatus().ticket;
     if(current==null||!current.same(next))return false;
    }
    return true;
   });
   for(RoomSession g:guests){
    int[] frame=g.guestPreparedStoryFromOriginalFrontend();
    ok(Arrays.equals(frame,g.firstStageAutoMenuPlanFromOriginalFrontend()));
    ok(frame[0]==next.sceneEpoch&&frame[4]==(int)(next.token>>>32)&&
       frame[5]==(int)next.token);
    ok(g.bindStoryGameThread());
    ok(g.reportSceneLoadedFromGameThread(0,1,next.sceneEpoch));
    ok(!g.storyStatus().committed&&g.storyStatus().guestReadyQueued);
    ok(Arrays.equals(g.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
    ok(Arrays.equals(g.guestPreparedStoryFromOriginalFrontend(),new int[8]));
    for(RoomSession pending:guests)
     if(!pending.storyStatus().guestReadyQueued)
      ok(pending.guestPreparedStoryFromOriginalFrontend()[0]==next.sceneEpoch);
    ok(host.firstStageAutoMenuPlanFromOriginalFrontend()[0]==next.sceneEpoch);
   }
   host.reportSceneLoadedFromGameThread(0,1,next.sceneEpoch);
   until(()->{
    if(!host.storyStatus().committed)return false;
    for(RoomSession g:guests)if(!g.storyStatus().committed)return false;
    return true;
   });
   ok(Arrays.equals(host.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
   for(RoomSession g:guests){
    ok(Arrays.equals(g.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
    ok(Arrays.equals(g.guestPreparedStoryFromOriginalFrontend(),new int[8]));
   }
   ok(host.cancelStoryFromGameThread());
   until(()->{
    for(RoomSession g:guests)if(g.storyStatus().ticket!=null)return false;
    return true;
   });
   RoomStoryWire.Ticket later=host.prepareStoryFromGameThread(1,2,next.sceneEpoch+1);
   until(()->{
    for(RoomSession g:guests){
     RoomStoryWire.Ticket current=g.storyStatus().ticket;
     if(current==null||!current.same(later))return false;
    }
    return true;
   });
   ok(Arrays.equals(host.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
   for(RoomSession g:guests){
    int[] frame=g.guestPreparedStoryFromOriginalFrontend();
    ok(frame[0]==later.sceneEpoch&&frame[1]==1&&frame[2]==2&&
       frame[3]==(int)later.rosterRevision&&frame[4]==(int)(later.token>>>32)&&
       frame[5]==(int)later.token&&frame[6]>=2&&frame[6]<=4&&frame[7]==15);
    ok(Arrays.equals(g.firstStageAutoMenuPlanFromOriginalFrontend(),new int[8]));
   }
   // An original-source guest READY, then local unload while other
   // participants are still waiting, must not reauthorize a second launch.
   RoomSession retiring=guests[0];
   int slot=RoomWire.storySlot(retiring.snapshot().roster,retiring.snapshot().roster.self);
   ok(retiring.observeOriginalStageIdentityFromGameThread(30,1,2));
   ok(retiring.attestOriginalRunningSceneFromGameThread(30,1,2,
       later.sceneEpoch,(int)later.rosterRevision,(int)(later.token>>>32),
       (int)later.token,slot)==2);
   ok(!retiring.storyStatus().committed&&retiring.storyStatus().guestReadyQueued);
   ok(Arrays.equals(retiring.guestPreparedStoryFromOriginalFrontend(),new int[8]));
   ok(retiring.retireOriginalSceneUnloadFromGameThread(30,1,2));
   ok(retiring.storyStatus().guestReadyRetired&&later.same(retiring.storyStatus().ticket));
   ok(Arrays.equals(retiring.guestPreparedStoryFromOriginalFrontend(),new int[8]));
   for(int i=1;i<guests.length;i++)
    ok(guests[i].guestPreparedStoryFromOriginalFrontend()[0]==later.sceneEpoch);
   ok(later.same(host.storyStatus().ticket)&&!host.storyStatus().committed);
   ok(host.cancelStoryFromGameThread());
   until(()->{for(RoomSession g:guests)if(g.storyStatus().ticket!=null)return false;return true;});
   RoomStoryWire.Ticket replacement=host.prepareStoryFromGameThread(1,3,later.sceneEpoch+1);
   until(()->{for(RoomSession g:guests)if(!replacement.same(g.storyStatus().ticket))return false;return true;});
   for(RoomSession g:guests){
    ok(!g.storyStatus().guestReadyQueued&&!g.storyStatus().guestReadyRetired);
    ok(g.guestPreparedStoryFromOriginalFrontend()[0]==replacement.sceneEpoch);
   }
   System.out.println("FRONTEND_LOCAL_READY_LAUNCH_RETIREMENT_TLS_PASS host/guest local READY hides only own plan before COMMIT, retired guest remains blocked, new ticket restores; synthetic only");
   System.out.println("FRONTEND_PENDING_PLAN_LIFECYCLE_TLS_PASS exact first/later PREPARE, same-roster replacement, COMMIT/ABORT invalidation; synthetic only");
  }
  System.out.println("FOUR_HUMAN_FIRST_STAGE_START_TLS_PASS: 4 signed slot-scoped auto-menu intents, fail-closed ABORT; NO original engine loader/AI");
 }
}
