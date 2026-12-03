// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Path;
import javax.net.ssl.SSLContext;

/** Private native-engine trial: real room, original scene sampled by caller. */
public final class PrivatePartAuthorityFixture {
 private final RoomSession host=RoomSession.create(),guest=RoomSession.create();
 private RoomStoryWire.Ticket ticket;
 private int phase;
 private int abortAfterChecks;
 private int lastProgress=-1,progressReports;
 private int lastConnectionError=-1;
 int[] connectionProbeState(){
  return new int[]{host.snapshot().phase.ordinal(),guest.snapshot().phase.ordinal(),
   host.snapshot().roster==null?0:Math.min(host.snapshot().roster.players.size(),4),
   connectionErrorCategory(guest.snapshot().description)};
 }
 void advanceConnectionProbe(){
  if(phase==1&&host.snapshot().phase==RoomSession.Phase.HOSTING){
   guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
   phase=2;
  }
 }
 static int connectionErrorCategory(String message){
  if(message==null)return 0;
  switch(message){
   case "Incompatible game version":return 1;
   case "Room is full":return 2;
   case "Too many failed attempts":return 3;
   case "Room rejected":return 4;
   case "Automatic connection failed; check that both phones use the same game build":return 5;
   case "Could not prepare the automatic connection":return 6;
   case "Network timeout: check Wi-Fi and access-point isolation":return 7;
   case "Host unreachable: check Wi-Fi or VPN peer connectivity":return 8;
   case "Invalid or unreachable host address":return 9;
   case "Network connection closed or unavailable":return 10;
   default:return 0;
  }
 }
 private boolean integratedProgress;
 private int progressMilestones;
 // Positive boundaries of integrated advance() only, once each and independent
 // of the change-report cap. No ticket values or original engine state exported.
 private void milestone(int step){
  if(!integratedProgress)return;
  int bit=1<<(step-1);
  if((progressMilestones&bit)!=0)return;
  progressMilestones|=bit;
  System.err.println("GUEST_PART_FIXTURE_MILESTONE step="+step);
 }
 // Private lab diagnostics only: fixed state categories, never room identities,
 // addresses, certificates or sampled game data. No readiness is changed.
 private void reportProgress(){
  if(guest.snapshot().phase==RoomSession.Phase.ERROR){
   int category=connectionErrorCategory(guest.snapshot().description);
   if(category!=lastConnectionError){
    lastConnectionError=category;
    System.err.println("GUEST_PART_CONNECTION_ERROR category="+category);
   }
  }
  int hp=host.snapshot().phase.ordinal(),gp=guest.snapshot().phase.ordinal();
  int count=host.snapshot().roster==null?0:host.snapshot().roster.players.size();
  boolean hc=host.storyStatus().committed,gc=guest.storyStatus().committed;
  if(phase==4){if(hc)milestone(9);if(gc)milestone(10);}
  int code=phase|(hp<<4)|(gp<<8)|(Math.min(count,4)<<12)|(hc?1<<16:0)|(gc?1<<17:0);
  if(code!=lastProgress&&progressReports<32){
   lastProgress=code;progressReports++;
   System.err.println("GUEST_PART_FIXTURE_PROGRESS phase="+phase+" host="+hp+
    " guest="+gp+" count="+Math.min(count,4)+" hostCommit="+(hc?1:0)+" guestCommit="+(gc?1:0));
  }
 }
 public void armAbort(int checks){require(checks>0);abortAfterChecks=checks;}
 private static SSLContext cachedTls;
 private static byte[] cachedPin;
 public static void warm()throws Exception{
  Path identity=Path.of(System.getenv("BO_HEADLESS_CONTROL_TEST_IDENTITY"));
  cachedTls=TlsRoomTest.host(identity);
  cachedPin=TlsRoomTest.fingerprint(identity);
 }
 private interface Check {boolean ready()throws Exception;}
 private static void require(boolean value){if(!value)throw new AssertionError("Private part scope");}
 private static void until(Check check)throws Exception{
  long limit=System.nanoTime()+8_000_000_000L;
  while(!check.ready()){require(System.nanoTime()<limit);Thread.sleep(2);}
 }
 public PrivatePartAuthorityFixture()throws Exception{
  Path identity=Path.of(System.getenv("BO_HEADLESS_CONTROL_TEST_IDENTITY"));
  SSLContext tls=cachedTls!=null?cachedTls:TlsRoomTest.host(identity);
  byte[] pin=cachedPin!=null?cachedPin:TlsRoomTest.fingerprint(identity);
  host.startHost(()->new RoomSession.HostIdentity(tls,pin),InetAddress.getLoopbackAddress(),0,"Host","Part");
  if(System.getenv("BO_HEADLESS_PROP_INTEGRATED_ADAPTER")!=null){integratedProgress=true;phase=1;return;}
  until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
  guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
  until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&host.snapshot().roster.players.size()==2);
  require(host.bindStoryGameThread()&&guest.bindStoryGameThread());
  require(host.requestTwoPhoneFirstStageFromLobby());
  ticket=host.storyStatus().ticket;
  until(()->ticket.same(guest.storyStatus().ticket));
  // Native caller has already qualified the actual first-stage scene.
  require(host.observeOriginalStageIdentityFromGameThread(1,0,1));
  require(guest.observeOriginalStageIdentityFromGameThread(1,0,1));
  require(host.attestOriginalRunningSceneFromGameThread(1,0,1,0,0,0,0,0)==1);
  require(guest.attestOriginalRunningSceneFromGameThread(1,0,1,ticket.sceneEpoch,
   (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,2)==2);
  until(()->host.storyStatus().committed&&guest.storyStatus().committed);
  phase=4;
 }
 public boolean advance(){
  reportProgress();
  if(phase==1){
   if(host.snapshot().phase!=RoomSession.Phase.HOSTING)return false;
   milestone(1); // host HOSTING observed before initiating guest join
   guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
   phase=2;return false;
  }
  if(phase==2){
   if(guest.snapshot().phase!=RoomSession.Phase.JOINED||host.snapshot().roster.players.size()!=2)return false;
   milestone(2); // guest JOINED and host roster size two observed
   require(host.bindStoryGameThread()&&guest.bindStoryGameThread());
   require(host.requestTwoPhoneFirstStageFromLobby());
   ticket=host.storyStatus().ticket;milestone(3);phase=3;return false;
  }
  if(phase==3){
   if(!ticket.same(guest.storyStatus().ticket))return false;
   milestone(4); // guest exact ticket match, not an Android scene chronology proof
   require(host.observeOriginalStageIdentityFromGameThread(1,0,1));
   milestone(5);
   require(guest.observeOriginalStageIdentityFromGameThread(1,0,1));
   milestone(6);
   require(host.attestOriginalRunningSceneFromGameThread(1,0,1,0,0,0,0,0)==1);
   milestone(7); // host attest returned the expected result
   require(guest.attestOriginalRunningSceneFromGameThread(1,0,1,ticket.sceneEpoch,
    (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,2)==2);
   milestone(8); // guest attest returned the expected result
   phase=4;return false;
  }
  boolean complete=phase==4&&host.storyStatus().committed&&guest.storyStatus().committed;
  if(complete){milestone(9);milestone(10);milestone(11);}
  return complete;
 }
 /** Historical local-seeded positive/abort control only. The native caller's
  * guest part values become a synthetic host event; this is NOT independent
  * host origin, even if TLS and the engine writer succeed. Do not use this
  * method to claim host provenance. The independent source test is
  * NativeObjectAuthorityHarness; original host producer remains unproven. */
 public int[] prepare(int[] part)throws Exception{
  require(part!=null&&part.length==7);
  host.observeOriginalStageIdentityFromGameThread(1,0,1);
  guest.observeOriginalStageIdentityFromGameThread(1,0,1);
  long key=RoomObjectEventWire.propKey(part[0],part[1],part[2]);
  require(host.offerOriginalHostPropDepletionFromGameThread(1,0,1,key,part[3],part[4],part[5],part[6]));
  final int[][] received={null};
  until(()->{
   int[] frame=guest.pollOriginalHostObjectEventFrameFromGameThread();
   if(frame.length==14)received[0]=frame;
   return received[0]!=null;
  });
  int[] out=new int[20];
  out[0]=ticket.sceneEpoch;out[1]=(int)ticket.rosterRevision;
  out[2]=(int)(ticket.token>>>32);out[3]=(int)ticket.token;out[4]=0;out[5]=1;
  System.arraycopy(received[0],0,out,6,14);
  return out;
 }
 public boolean coopOriginalHostObjectScopeCurrent(int[] scope,int sequence)throws Exception{
  if(scope==null||scope.length!=9)return false;
  if(abortAfterChecks>0&&--abortAfterChecks==0)abort();
  guest.observeOriginalStageIdentityFromGameThread(1,0,1);
  return guest.isOriginalHostObjectScopeCurrentFromGameThread(scope[0],scope[1],scope[2],
   scope[3],scope[4],((long)scope[5]<<32)|(scope[6]&0xffffffffL),scope[7],scope[8],sequence);
 }
 public void abort()throws Exception{
  require(host.cancelStoryFromGameThread());
  until(()->guest.storyStatus().ticket==null);
 }
 public void originalReloaded(){
  require(guest.observeOriginalStageIdentityFromGameThread(2,0,1));
 }
 public void close(){guest.close();host.close();}
}
