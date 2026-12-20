// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
import android.content.Context;
import java.net.InetAddress;
import java.security.SecureRandom;
/** Process-owned room and nearby-device presence. No game actor or guest pointer. */
public final class RoomAppRooms {
 private static RoomSession active;private static RoomPresence.Service presence;private static boolean starting;private static long epoch;
 private static final byte[] id=new byte[16];private static volatile String name="Player";private static Context application;
 static{new SecureRandom().nextBytes(id);}
 private RoomAppRooms(){}
 public static synchronized RoomSession obtain(){if(active==null){active=RoomSession.create();active.setReporter(RoomDiagnostics::event);}return active;}
 public static byte[] presenceId(){return id.clone();}
 public static String displayName(){return name;}
 public static void setDisplayName(String value){
  try{String normalized=RoomWire.name(value);name=normalized;Context app=application;if(app!=null)app.getSharedPreferences("coop_room",Context.MODE_PRIVATE).edit().putString("name",normalized).apply();}catch(java.io.IOException ignored){}
 }
 public static void attach(Context context){
  // Initialize safe event persistence at process attach, not only on opening
  // the UI; room reconnection/errors must survive a dismissed dialog.
  RoomDiagnostics.init(context.getApplicationContext());
  final long token;final RoomSession session;
  synchronized(RoomAppRooms.class){
   application=context.getApplicationContext();
   if(presence!=null||starting)return;
   String model=android.os.Build.MODEL;try{RoomWire.name(model);}catch(Exception e){model="Player";}
   name=application.getSharedPreferences("coop_room",Context.MODE_PRIVATE).getString("name",model);
   session=obtain();starting=true;token=++epoch;
  }
  Thread worker=new Thread(()->{
   RoomPresence.Service candidate=null;
   try{candidate=RoomPresence.Service.start(InetAddress.getByAddress(new byte[]{0,0,0,0}),RoomPresence.PORT,id,()->{
    RoomSession.Status state=session.snapshot();
    if(state.phase==RoomSession.Phase.HOSTING&&state.roster!=null)return RoomPresence.Info.host(name,state.roster,state.port,RoomDirect.fingerprint(state.fingerprint));
    if(state.phase==RoomSession.Phase.JOINED&&state.roster!=null)return RoomPresence.Info.joined(name,state.roster);
    return RoomPresence.Info.idle(name);
   });
    synchronized(RoomAppRooms.class){if(token==epoch){presence=candidate;candidate=null;RoomDiagnostics.event("PRESENCE_READY");}}
   }catch(Exception e){RoomDiagnostics.event("PRESENCE_UNAVAILABLE");}
   finally{if(candidate!=null)candidate.close();synchronized(RoomAppRooms.class){if(token==epoch)starting=false;}}
  },"bo-presence-init");worker.setDaemon(true);worker.start();
 }
  private static final java.util.concurrent.atomic.AtomicBoolean localEyeLogged=
      new java.util.concurrent.atomic.AtomicBoolean();
  private static final class MotionWindow {
   private static final long PERIOD_NS=5_000_000_000L;
   private final String eventPrefix;
   private long started,last;
   private int mask;
   MotionWindow(String eventPrefix){this.eventPrefix=eventPrefix;}
   synchronized void sample(int flags){
    final long now=System.nanoTime();
    if(started==0||now-last>2*PERIOD_NS){started=now;mask=0;}
    last=now;
    mask|=flags;
    if(now-started>=PERIOD_NS){
     RoomDiagnostics.event(eventPrefix+mask);
     started=now;mask=0;
    }
   }
  }
  private static final MotionWindow localMotion=new MotionWindow("ORIGINAL_LOCAL_POSE_WINDOW_");
  private static final MotionWindow hostInput=new MotionWindow("ORIGINAL_HOST_TRUSTED_INPUT_WINDOW_");
  private static final MotionWindow guestInput=new MotionWindow("ORIGINAL_GUEST_TLS_INPUT_WINDOW_");
  private static int previousX,previousY,previousZ,previousYaw;
  private static boolean poseSeen;
  private static synchronized void sampleLocalMotion(int x,int y,int z,int yaw){
   int flags=1;
   if(poseSeen){
    if(Math.abs(x-previousX)+Math.abs(y-previousY)+Math.abs(z-previousZ)>=3)flags|=2;
    if(Math.abs(yaw-previousYaw)>=100)flags|=4;
   }
   previousX=x;previousY=y;previousZ=z;previousYaw=yaw;poseSeen=true;
   localMotion.sample(flags);
  }
  private static int inputFlags(int x,int y,int lookX,int lookY,boolean fire,boolean jump){
   return 1|((x!=0||y!=0)?2:0)|((lookX!=0||lookY!=0)?4:0)|(fire?8:0)|(jump?16:0);
  }
 /**
  * Native simulation-thread hook only. Do not log coordinates or create
  * remote players. This is original local CAMERA eye, not actor body root.
  */
 public static void originalPlayerEyeFromGameThread(int x,int y,int z,
                                                     int bx,int by,int bz,int sourceYaw,
                                                     int episode,int level,int stage,int padIntentFlags,boolean padShaped,int sourceAgeMs){
  final long callbackAtNs=System.nanoTime();
  if(sourceAgeMs<0||sourceAgeMs>350)return;
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
   if(session!=null&&session.observeOriginalEyeFromGameThread(
       x,y,z,bx,by,bz,sourceYaw,episode,level,stage,padIntentFlags,callbackAtNs,sourceAgeMs,padShaped)){
    if(localEyeLogged.compareAndSet(false,true))
     RoomDiagnostics.event("ORIGINAL_LOCAL_CAMERA_EYE_AND_BODY_FEET_VALIDATED");
    sampleLocalMotion(bx,by,bz,sourceYaw);
   }
 }
 /** Only called from real original player hook after two known file opens. */
 public static void originalLevelResourceHintFromGameThread(int folder){
  if(folder!=0&&folder!=1&&(folder<3||folder>8))return;
  RoomSession current;
  synchronized(RoomAppRooms.class){current=active;}
  if(current!=null&&current.observeStageResourceFolderFromOriginalGameThread(folder))
   RoomDiagnostics.event("ORIGINAL_LEVEL_"+folder+"_TWO_FILES_OPEN_NOT_SCENE");
 }
 /**
  * A, B, C are ONLY UNPROVEN read-only XBE global values captured at the
  * original mission launch, then correlated with later actual level file
  * opens on this original player's game thread. Not a real mission index.
  */
 public static void originalMissionFieldCandidateFromGameThread(int code){
  if(code<100||code>423)return;
  final int encoded=code-100;
  final int which=encoded/81;
  final int candidateBucket=(encoded%81)/9;
  final int folder=encoded%9;
  if(which>3||candidateBucket>8||
     (folder!=0&&folder!=1&&(folder<3||folder>8)))return;
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session==null||session.originalStageFolderHintFromGameThread()!=folder)return;
  // No addresses, memory bytes, paths, credentials, names or arbitrary strings.
  final String source=which==0?"A":which==1?"B_BEFORE":which==2?"B_AFTER":"C";
  final String value=candidateBucket==0?"OTHER":Integer.toString(candidateBucket-1);
  RoomDiagnostics.event("ORIGINAL_MISSION_"+source+"_"+value+
                        "_LEVEL_"+folder+"_UNPROVEN");
 }
 /**
  * Read-only, source XBE-confirmed original streaming candidate LEVEL/STAGE
  * values; only after matching original level file pair and stable game-thread
  * original player. NOT scene loaded or mission/ticket identity.
  */
 // Matched original core/stream identity only; cannot assert scene READY.
 // Host TLS roster ordinal slots only; original game thread guard is in
 // RoomSession. Returning 0 is NOT a scene-loaded or actor failure.
 public static int hostCommittedOriginalSceneEpochFromGameThread(){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  return session==null?0:session.hostCommittedOriginalSceneEpochFromGameThread();
 }
 public static int hostAppearancePeerMaskFromGameThread(){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  return session==null?0:session.hostAppearancePeerMaskFromGameThread();
 }
 /** Native-authored LevelDat values; no objective state is written by Java. */
 public static void publishOriginalHostObjectivesFromGameThread(int[] expected,int episode,
                                           int level,int stage,long sequence,byte[] records,int sourceAgeMs){
   final long callbackAtNs=System.nanoTime();
   RoomSession session;
   synchronized(RoomAppRooms.class){session=active;}
   if(session!=null)
     session.publishScopedOriginalHostObjectiveSnapshotFromGameThread(
         expected,episode,level,stage,sequence,records,callbackAtNs,sourceAgeMs);
 }
 /** Sequence followed by the existing immutable LevelDat record encoding. */
 public static byte[] originalHostObjectiveFrame(int[] scope){
   RoomObjectiveChunks.Snapshot snapshot=scopedObjectives(scope);
   if(snapshot==null)return null;
   byte[] records=snapshot.records();
   return java.nio.ByteBuffer.allocate(8+records.length)
       .order(java.nio.ByteOrder.LITTLE_ENDIAN).putLong(snapshot.sequence).put(records).array();
 }
 public static boolean originalHostObjectiveCurrent(int[] scope,long sequence){
   RoomObjectiveChunks.Snapshot snapshot=scopedObjectives(scope);
   return snapshot!=null&&snapshot.sequence==sequence;
 }
 private static RoomObjectiveChunks.Snapshot scopedObjectives(int[] scope){
   RoomSession session;
   synchronized(RoomAppRooms.class){session=active;}
   if(session==null||scope==null||scope.length!=9)return null;
   long token=((long)scope[5]<<32)|(scope[6]&0xffffffffL);
   return session.scopedHostObjectivesFromGameThread(scope[0],scope[1],scope[2],
       scope[3],scope[4],token,scope[7],scope[8]);
 }
 /**
  * Both original frontends: exact host-authenticated FIRST STAGE start,
  * no game engine writes/actor creation on this Java network boundary.
  */
 public static int[] firstStageAutoMenuPlanFromOriginalFrontend(){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[8]:s.firstStageAutoMenuPlanFromOriginalFrontend();
 }
 /** Poll from the game's original FRONTEND tick, even before a player
  * actor exists. Network-selected values ONLY, not a launcher call.
  */
 public static int[] guestPreparedStoryFromOriginalFrontend(){
  final RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  return session==null?new int[8]:
      session.guestPreparedStoryFromOriginalFrontend();
 }
 /** Called only from the stable ORIGINAL first-person player update, not
  * from lobby UI or network workers. Local level running is NOT a
  * synchronized SHARED AI world; READY applies to stage loading alone.
  */
 public static void originalRunningSceneFromGameThread(int episode,int level,
   int stage,int epoch,int revision,int tokenHi,int tokenLo,int slot,byte[] objectiveIds){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session==null)return;
  final int ready=session.attestOriginalRunningSceneIdsFromGameThread(
       episode,level,stage,epoch,revision,tokenHi,tokenLo,slot,objectiveIds);
  if(ready==1)
   RoomDiagnostics.event("ORIGINAL_HOST_RUNNING_LOCAL_SCENE_TLS_READY_NO_SHARED_AI");
  else if(ready==2)
   RoomDiagnostics.event("ORIGINAL_GUEST_RUNNING_LOCAL_SCENE_TLS_READY_NO_SHARED_AI");
 }
 public static void retireOriginalSceneUnloadFromGameThread(int episode,int level,int stage){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session!=null)session.retireOriginalSceneUnloadFromGameThread(episode,level,stage);
 }
 public static void originalStageIdentityFromGameThread(int episode,int level,int stage){
  if(episode<=0||level<0||level>8||stage<0||stage>15)return;
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session!=null){
   if(session.observeOriginalStageIdentityFromGameThread(episode,level,stage))
    RoomDiagnostics.event("ORIGINAL_CORE_STREAM_STAGE_IDENTITY_CACHED_NOT_SCENE_READY");
   if(session.prepareObservedHostStageFromGameThread(episode,level,stage))
    RoomDiagnostics.event("ORIGINAL_HOST_STAGE_TLS_PREPARE_QUEUED_NOT_SCENE_READY");
  }
 }
 public static void originalStreamingStageFromGameThread(int code){
  if(code<500||code>2029)return;
  final int encoded=code-500, pair=encoded/9, folder=encoded%9;
  final int levelBucket=pair/17, stageBucket=pair%17;
  if(levelBucket>9||stageBucket>16||
     (folder!=0&&folder!=1&&(folder<3||folder>8)))return;
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session==null||session.originalStageFolderHintFromGameThread()!=folder)return;
  final String level=levelBucket==0?"OTHER":Integer.toString(levelBucket-1);
  final String stage=stageBucket==0?"OTHER":Integer.toString(stageBucket-1);
  RoomDiagnostics.event("ORIGINAL_STREAM_LEVEL_"+level+"_STAGE_"+stage+
                        "_FOLDER_"+folder+"_UNPROVEN");
 }
 /**
  * TRUE TLS peer-identity-validated HUMAN INPUT drained on the actual BLACK
  * original game thread only, after a real story COMMIT.
  * JNI-only prefix: [localEpisode,mission,stage,revision,tokenHi,tokenLo,
  * participants,session0..3], followed by [sceneEpoch,count,
  * [trustedPeer,sequence,moveX,moveY,yaw,fire|jump,lookX,lookY,remainingMs]*].
  * Even an idle poll carries the exact authenticated room generation.
  * remainingMs is the original host TLS receive budget (0..250, -1 expired).
  * An expired latest row still consumes its sequence but cannot renew intent.
  * The TLS server enforces identity, ticket, revision, sequence and 250ms
  * freshness before creating TrustedInput. The native side ALSO validates.
  * Returns [0,0] to immediately purge native state when story is not live.
  * This is NOT a BLACK actor controller, renderer or NPC AI.
  */
 public static int[] pollTrustedHumanInputsFromGameThread(){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  if(session==null)return new int[]{0,0};
  RoomSession.StoryStatus before=session.storyStatus();
  if(!before.committed||before.ticket==null)return new int[]{0,0};
  java.util.List<RoomTls.Server.TrustedInput> source=
      session.drainOriginalHostInputsFromGameThread(before.ticket);
  RoomSession.StoryStatus after=session.storyStatus();
  if(source==null||!after.committed||after.ticket==null||!before.ticket.same(after.ticket)||
     source.size()>3||!session.originalHostInputScopeCurrentFromGameThread(after.ticket))
      return new int[]{0,0};
  java.util.ArrayList<RoomTls.Server.TrustedInput> items=
      new java.util.ArrayList<>(source);
  items.sort((a,b)->Integer.compare(a.playerSlot,b.playerSlot));
  int[] frame=new int[13+items.size()*9];
  frame[11]=after.ticket.sceneEpoch;
   frame[12]=items.size();
   int last=1;
   int activity=0;
  for(int i=0;i<items.size();i++){
   RoomTls.Server.TrustedInput trusted=items.get(i);
   RoomHumanInputWire.Input input=trusted.value;
   if(trusted.playerSlot<=last||trusted.playerSlot>4||input==null||
      !input.matches(after.ticket)||input.sequence<=0)return new int[]{0,0};
   int at=13+i*9;
   frame[at]=trusted.playerSlot;frame[at+1]=input.sequence;
   frame[at+2]=input.moveX;frame[at+3]=input.moveY;
   frame[at+4]=input.yaw;
   frame[at+5]=(input.fire?1:0)|(input.jump?2:0);
    frame[at+6]=input.lookX;frame[at+7]=input.lookY;
    int remaining=RoomTls.remainingInputFreshMs(trusted.receivedAtMs,System.nanoTime()/1_000_000L);
    frame[at+8]=remaining;
    if(remaining>=0)
        activity|=inputFlags(input.moveX,input.moveY,input.lookX,input.lookY,input.fire,input.jump);
    last=trusted.playerSlot;
   }
   if(!session.originalHostInputScopeCurrentFromGameThread(after.ticket))
       return new int[]{0,0};
   hostInput.sample(activity);
   // Capture the complete generation at the final handoff. The active
   // app session may have been replaced before the old object is closed.
   synchronized(RoomAppRooms.class){
    if(active!=session)return new int[]{0,0};
    int[] identity=session.originalHostInputEnvelopeFromGameThread(after.ticket);
    if(identity==null)return new int[]{0,0};
    System.arraycopy(identity,0,frame,0,11);
    return frame;
   }
 }
 /**
  * GUEST only: authenticated HOST world -> original BLACK game thread.
  * Strict story COMMIT, identity, roster and source tick agreement. Returns
  * [0,0,0,0] to purge native poses on scene/connection loss.
  * No app UI, network thread, original NPC/actor pointer or game write here.
  */
 public static int[] pollHostWorldSnapshotFromGameThread(){
  RoomSession session;
  synchronized(RoomAppRooms.class){session=active;}
  return session==null?new int[4]:session.pollOriginalGuestHumanWorldFrameFromGameThread();
 }
 /**
  * Strict source-only HOST-authoritative two-phone other-human pose.
  * Must be invoked by the original BLACK game thread, never UI/TLS.
  * No original game memory, actors or AI can be changed by this function.
  */
 public static int[] pollOtherHumanBodySourceFromGameThread(){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[10]:s.otherHumanBodySourceFromGameThread();
 }
 /** Full ticket, attested local episode and canonical poses in one value read. */
 public static int[] pollOtherHumanPresentationFromGameThread(){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[16]:s.rendererFrameFromGameThread();
 }
 public static synchronized void stopPreview(){if(active!=null)active.stopPreview();}
 private static final RoomNameMaskCache nameMasks=new RoomNameMaskCache(RoomNameRaster::rasterize);
 /** Native supplies its decoded presentation frame and peer. Re-read the
  * active committed source. Empty during shaping; body feed is independent. */
 public static byte[] pollOriginalNameMaskFromGameThread(int[] expected,int peer){
  if(expected==null||expected.length>133||peer<1||peer>4)return new byte[0];
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  if(s==null)return new byte[0];
  int[] current=s.namedOtherHumanPresentationFromGameThread();
  synchronized(RoomAppRooms.class){
   if(active!=s)return new byte[0];
   return nameMasks.poll(expected,current,peer);
  }
 }
 /** Current HOST-authoritative bounded other-human BOT LOOK bodies. */
 public static int[] pollAllOtherHumanBodiesFromGameThread(){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[5]:s.allOtherHumanBodiesFromGameThread();
 }
 /**
  * ORIGINAL host scene, actual character-pool read-only values, 5Hz max.
  * Native supplies [originalEpisode,count,(hostSlot,xyzCm,hpCenti,dead)*].
  * NEVER accepts NPC positions from the remote player or menu UI.
  */
 public static void originalHostNpcSampleFromGameThread(int[] expected,int level,int stage,int[] sample,int sourceAgeMs){
  final long callbackAtNs=System.nanoTime();
  if(sourceAgeMs<0||sourceAgeMs>350||expected==null||expected.length!=9||sample==null||sample.length<2||sample.length>194||
     sample[0]<=0||sample[1]<0||sample[1]>32||
     sample.length!=2+6*sample[1])return;
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  if(s==null)return;
  java.util.ArrayList<RoomNpcWorldWire.Npc> actors=
      new java.util.ArrayList<>(sample[1]);
  int last=-1;
  try{
   for(int i=0;i<sample[1];i++){
    int at=2+i*6,slot=sample[at];
    if(slot<=last)return;
    actors.add(new RoomNpcWorldWire.Npc(slot,sample[at+1],
      sample[at+2],sample[at+3],sample[at+4],sample[at+5]));
    last=slot;
   }
  }catch(java.io.IOException invalid){return;}
  if(s.publishScopedOriginalHostNpcWorldFromGameThread(expected,sample[0],level,stage,actors,callbackAtNs,sourceAgeMs)&&
     npcFirstSent.compareAndSet(false,true))
   RoomDiagnostics.event("ORIGINAL_HOST_NPC_VALUES_FIRST_TLS_QUEUED_NO_SHARED_AI");
 }
 private static final java.util.concurrent.atomic.AtomicBoolean npcFirstSent=
     new java.util.concurrent.atomic.AtomicBoolean();
 /**
  * Guest reads HOST-owned canonical NPC VALUES, never local game memory.
  * Does not freeze or overwrite guest NPC AI: that engine bridge is P0.
  */
 public static int[] pollHostOriginalNpcWorldFromGameThread(){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[3]:s.pollOriginalGuestNpcWorldFrameFromGameThread();
 }
 /**
  * One HOST-only event to verified ORIGINAL guest game thread.
  * Source values only; no game memory, bot AI, or object mutation.
  */
  public static int[] pollHostObjectEventFromGameThread(int[] scope,boolean allowDequeue){
   RoomSession s;
   synchronized(RoomAppRooms.class){s=active;}
   int[] frame=s==null?new int[]{-1}:s.pollOriginalHostObjectEventFrameFromGameThread(scope,allowDequeue);
   if(frame.length==14)
    RoomDiagnostics.event("ORIGINAL_GUEST_HOST_PART_EVENT_DELIVERED_TO_NATIVE");
   return frame;
  }
  public static boolean isHostObjectScopeCurrentFromGameThread(int[] scope,int sequence){
   if(scope==null||scope.length!=9)return false;
   RoomSession session;
   synchronized(RoomAppRooms.class){session=active;}
   final long token=((long)scope[5]<<32)|(scope[6]&0xffffffffL);
   return session!=null&&session.isOriginalHostObjectScopeCurrentFromGameThread(
       scope[0],scope[1],scope[2],scope[3],scope[4],token,scope[7],scope[8],sequence);
  }
 public static int[] captureOriginalHostPropTicketFromGameThread(int episode,int level,int stage){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s==null?new int[0]:s.captureOriginalHostPropTicketFromGameThread(episode,level,stage);
 }
 public static boolean offerOriginalHostPropDepletionFromGameThread(int[] expected,
     int episode,int level,int stage,long key,int part,int count,int definition,int healthBits){
  RoomSession s;
  synchronized(RoomAppRooms.class){s=active;}
  return s!=null&&s.offerScopedOriginalHostPropDepletionFromGameThread(
      expected,episode,level,stage,key,part,count,definition,healthBits);
 }
 // Source-only native gamepad -> authenticated GUEST TLS inputs.
 // RoomSession owns the accepted per-ticket sequence under its game-thread
 // guard; these app-level references only scope the coarse error diagnostic.
 // Not a loaded scene, NPC input, remote actor controller or physics.
 private static RoomSession padSession;
 private static RoomStoryWire.Ticket padTicket;
 private static final java.util.concurrent.atomic.AtomicBoolean padErrorLogged=
     new java.util.concurrent.atomic.AtomicBoolean();
 public static boolean offerOriginalGuestControllerFromGameThread(
    int episode,int level,int stage,int sceneEpoch,int revision,int tokenHi,int tokenLo,
    int slot,int participants,int x,int y,int yaw,int lookX,int lookY,boolean fire,boolean jump,int sourceAgeMs){
  final long callbackAtNs=System.nanoTime();
  if(sourceAgeMs<0||sourceAgeMs>250||x< -1000||x>1000||y< -1000||y>1000||
     yaw< -18000||yaw>18000||
     !RoomHumanInputWire.validStick(lookX)||!RoomHumanInputWire.validStick(lookY))return false;
  final RoomSession session;
  final RoomStoryWire.Ticket ticket;
  synchronized(RoomAppRooms.class){
   session=active;
   if(session==null)return false;
   RoomSession.Status roster=session.snapshot();
   if(roster.phase!=RoomSession.Phase.JOINED)return false;
   RoomSession.StoryStatus story=session.storyStatus();
   if(!story.committed||story.ticket==null)return false;
   ticket=story.ticket;
   if(padSession!=session||padTicket==null||!padTicket.same(story.ticket)){
    padSession=session;padTicket=story.ticket;
    padErrorLogged.set(false);
   }
  }
  try {
    final boolean queued=session.offerNextScopedOriginalGuestInputFromGameThread(ticket,episode,level,stage,
        sceneEpoch,revision,(((long)tokenHi)<<32)|(tokenLo&0xffffffffL),slot,participants,
        x,y,yaw,lookX,lookY,fire,jump,callbackAtNs,sourceAgeMs);
    guestInput.sample(queued?inputFlags(x,y,lookX,lookY,fire,jump):0);
    return queued;
  }catch(java.io.IOException rejected){
   if(padErrorLogged.compareAndSet(false,true))
    RoomDiagnostics.event("ORIGINAL_GUEST_GAMEPAD_TLS_SEND_REJECTED");
   return false;
  }
 }
 public static void shutdown(){
  RoomSession old;RoomPresence.Service beacon;
   synchronized(RoomAppRooms.class){epoch++;starting=false;old=active;beacon=presence;active=null;presence=null;padSession=null;padTicket=null;poseSeen=false;nameMasks.clear();}
  if(beacon!=null)beacon.close();if(old!=null)old.close();
 }
 public static String statusLine(int row){
  RoomSession session;synchronized(RoomAppRooms.class){session=active;}
  RoomSession.Status state=session==null?null:session.snapshot();int count=state==null||state.roster==null?0:state.roster.players.size();
  switch(row){
   case -101:return state==null?"OFFLINE":state.phase==RoomSession.Phase.HOSTING?"HOSTING":state.phase==RoomSession.Phase.JOINED?"JOINED":state.phase==RoomSession.Phase.CONNECTING?"CONNECTING":state.phase==RoomSession.Phase.ERROR?"DISCONNECTED":"OFFLINE";
   case -102:return "HOST ROOM";case -103:return "NEARBY DEVICES";case -104:return count+"/4 HUMANS";case -105:return "LAN / VPN";default:return "";
  }
 }
}
