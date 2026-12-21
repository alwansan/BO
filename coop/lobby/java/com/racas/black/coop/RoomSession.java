// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.io.IOException;
import java.net.ConnectException;
import java.net.SocketTimeoutException;
import java.net.UnknownHostException;
import javax.net.ssl.SSLHandshakeException;
import java.net.InetAddress;
import java.security.GeneralSecurityException;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.Executor;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/**
 * Explicit, bounded owner-controlled lobby lifecycle. The worker never calls
 * the game, modifies guest memory or creates simulated players.
 */
public final class RoomSession implements AutoCloseable {
    public enum Phase { IDLE, CONNECTING, HOSTING, JOINED, ERROR }
    public static final class HostIdentity {
        public final SSLContext tls;
        public final byte[] fingerprint;
        public HostIdentity(SSLContext tls, byte[] fingerprint) {
            if(tls==null || fingerprint==null || fingerprint.length!=32)
                throw new IllegalArgumentException("Full host identity is required");
            this.tls=tls;this.fingerprint=fingerprint.clone();
        }
    }
    public interface IdentitySource { HostIdentity load() throws Exception; }
    public interface Reporter { void event(String safeCode); }
    private volatile Reporter reporter;
    public void setReporter(Reporter sink){reporter=sink;}
    private void event(String code){Reporter sink=reporter;if(sink!=null)try{sink.event(code);}catch(RuntimeException ignored){}}
    public static final class Status {
        public final Phase phase;
        public final String description, fingerprint;
        public final int port;
        public final RoomWire.State roster;
        private Status(Phase phase,String description,String fingerprint,int port,RoomWire.State roster) {
            this.phase=phase;this.description=description;this.fingerprint=fingerprint;
            this.port=port;this.roster=roster==null?null:RoomWire.copy(roster);
        }
    }
    private final Object lock=new Object();
    private final ThreadPoolExecutor work=new ThreadPoolExecutor(
        1,1,0L,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<>(1),r->{
            Thread t=new Thread(r,"bo-lobby-session");t.setDaemon(true);return t;
        },new ThreadPoolExecutor.DiscardOldestPolicy());
    // Only a future VERIFIED BLACK engine callback may claim this thread.
    // This Java guard prevents socket/UI workers from accidentally invoking
    // the story APIs once the real game thread is bound. It is not proof of
    // a real game hook, scene loader, or shared simulation.
    private Thread storyGameThread;
    // Read-only original first-person CAMERA EYE; never a remote actor root.
    public static final class LocalEye {
        public final int xCm,yCm,zCm,yawCentiDeg;
        private final long atNs;
        private LocalEye(int x,int y,int z,int yaw,long at){
            xCm=x;yCm=y;zCm=z;yawCentiDeg=yaw;atNs=at;
        }
    }
    private LocalEye lastEye;
    private int localEyeTransportSeq,hostEyeWorldTick;
    private RoomStoryWire.Ticket localPadTransportTicket;
    private int localPadTransportSequence;
    // Host presentation uses the same immutable values/tick as its accepted
    // original-eye publication, not a mutable kinematic preview between ticks.
    private RoomWorldSnapshotWire.Snapshot publishedEyeWorld;
    private long publishedEyeWorldAtNs;
    private final RoomTls.PairWorldCadence publishCadence=new RoomTls.PairWorldCadence();
    private boolean eyeBridgeErrorLogged,remoteOriginalFeetLogged;
    // HOST game-thread value-only remote HUMAN movement proxy.
    // Source: real BLACK actor feet; inputs: authenticated TLS socket peers.
    // This is not a real BLACK character, AI, collision or weapon simulation.
    private final RoomHostHumanKinematics hostHumanPoses=new RoomHostHumanKinematics();
    // ORIGINAL local stage candidate, NOT the host-owned TLS scene epoch.
    public static final class OriginalStageCandidate {
        public final int originalEpisode,level,stage;
        private OriginalStageCandidate(int e,int l,int s){
            originalEpisode=e;level=l;stage=s;
        }
    }
    private OriginalStageCandidate lastSourceStage;
    private long lastSourceStageAtNs;
    private final RoomOriginalHostStagePrepareGate sourceStagePrepare=new RoomOriginalHostStagePrepareGate();
    // Exact source-issued PREPARE or lobby START later matched to a
    // verified original stage, even before the local READY attestation.
    private RoomStoryWire.Ticket originalHostSourcePreparedTicket;
    // A lobby START is not a source observation. Only the bound original
    // game thread may associate this exact pending ticket with an episode.
    private RoomStoryWire.Ticket lobbyFirstStageAwaitingSource;
    private int originalHostSourcePreparedEpisode;
    // Only a successful explicit lobby withdrawal of a source-issued
    // pending stage can create this same-episode retry target.
    private RoomStoryWire.Ticket withdrawnHostSourceTicket;
    private boolean observedStageRetryRequested;
    private void clearObservedStageRetryLocked(){
        withdrawnHostSourceTicket=null;observedStageRetryRequested=false;
    }
    private Thread originalGuestFrontendThread;
    // Exact ticket identity for at-most-once local original-running-scene
    // confirmation; native source cannot authorize an unrelated TLS story.
    private RoomStoryWire.Ticket originalRunningReadyTicket;
    private int originalRunningReadyEpisode;
    // Local tombstone after a positive original unload, for either role.
    // Retain monotonic native and story epochs; do not requalify this source.
    private int retiredOriginalSceneEpisode;
    // Guest original scene's own independently enumerated objective IDs.
    // The binding is revoked permanently on a newer native stage episode.
    private RoomStoryWire.Ticket originalObjectiveBindingTicket;
    private int originalObjectiveBindingEpisode;
    /** Compact TLS roster positions, NOT long-lived RoomWire.Player IDs.
     * Source-only bot appearance proposal for genuine joined human devices. */
    public int hostAppearancePeerMaskFromGameThread(){
        synchronized(lock){
            if(closed||!validStoryThread()||phase!=Phase.HOSTING||
               host==null||!host.isRunning())return 0;
            try{
                RoomWire.State state=host.snapshot();
                if(state==null||state.players==null||
                   state.players.size()<2||state.players.size()>4||
                   state.players.get(0).id!=1)return 0;
                int joined=state.players.size()-1;
                return ((1<<(joined+1))-1)&0x0E;
            }catch(IOException unavailable){
                return 0;
            }
        }
    }
    /**
     * Independently signed HOST story epoch for original-game-thread actor
     * readiness. A roster mask or incoming remote input cannot prove COMMIT.
     * The native host actor gate compares this epoch with its TLS input inbox.
     * Does NOT permit allocating or updating an original BLACK actor yet.
     */
    public int hostCommittedOriginalSceneEpochFromGameThread(){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(originalRunningReadyEpisode);
            return t!=null?t.sceneEpoch:0;
        }
    }
    // Called under the session lock, only after accepting a source identity.
    // A raw replacement PREPARE (even with the same stage/epoch) is not START.
    private void matchLobbyFirstStageSourceLocked(int episode,int level,int stage){
        RoomStoryWire.Ticket expected=lobbyFirstStageAwaitingSource;
        if(expected==null)return;
        lobbyFirstStageAwaitingSource=null;
        if(phase!=Phase.HOSTING||host==null||!host.isRunning()||
           level!=0||stage!=1)return;
        RoomTls.StoryProgress progress=host.storyProgress();
        if(progress.ticket==null||progress.committed||!progress.ticket.same(expected))return;
        if(!sourceStagePrepare.matchTwoPhoneFirstStageSource(
                expected.rosterRevision,expected.sceneEpoch,episode))return;
        originalHostSourcePreparedTicket=expected;
        originalHostSourcePreparedEpisode=episode;
    }
    boolean observeOriginalStageIdentityFromGameThread(int episode,int level,int stage){
        synchronized(lock){
            if(closed||!validStoryThread()||
               (phase!=Phase.HOSTING&&phase!=Phase.JOINED)||
               episode<=retiredOriginalSceneEpisode||level<0||level>8||stage<0||stage>15||
               (lastSourceStage!=null&&episode<lastSourceStage.originalEpisode))
                return false;
            long now=System.nanoTime();
            if(lastSourceStage!=null&&episode==lastSourceStage.originalEpisode){
                if(level!=lastSourceStage.level||stage!=lastSourceStage.stage)return false;
                lastSourceStageAtNs=now;
                if(phase==Phase.HOSTING){
                    sourceStagePrepare.observe(episode,level,stage,now);
                    matchLobbyFirstStageSourceLocked(episode,level,stage);
                }
                return false;
            }
            // A NEW source-matched ORIGINAL campaign stage supersedes any
            // old host ticket. Abort old host input/poses/peer READY before
            // sending PREPARE for the next stage; no engine writes/loader.
            if(phase==Phase.HOSTING&&host!=null&&host.storyTicket()!=null){
                RoomStoryWire.Ticket pending=host.storyTicket();
                // A manually prepared first-stage ticket is invalid if the
                // actual host original engine loads a different mission.
                // Previously entered stages also revoke on fresh episode.
                if(pending.mission!=level||pending.stage!=stage||
                   (lastSourceStage!=null&&
                    episode>lastSourceStage.originalEpisode)){
                    host.cancelStory();
                    event("ORIGINAL_HOST_STAGE_MISMATCH_ABORTED");
                }
            }
            // A newer local episode cannot reattest the old READY ticket.
            // Drop its unselected movement and retire its object FIFO, even
            // when the original unload callback was not observed. The exact
            // old ticket check must not affect a replacement PREPARE.
            if(phase==Phase.JOINED&&client!=null&&
               originalRunningReadyTicket!=null&&episode!=originalRunningReadyEpisode){
                client.discardPendingOriginalSource(originalRunningReadyTicket);
                client.revokeOriginalObjectSource(originalRunningReadyTicket);
            }
            // A fresh original stage episode must revoke even a fully
            // received TLS objective snapshot before the next game read.
            if(phase==Phase.JOINED&&client!=null&&
               originalObjectiveBindingTicket!=null&&
               episode!=originalObjectiveBindingEpisode){
                client.revokeObjectiveSource(originalObjectiveBindingTicket);
                originalObjectiveBindingTicket=null;
                originalObjectiveBindingEpisode=0;
                event("ORIGINAL_OBJECTIVE_SCENE_REVOKED");
            }
            originalHostSourcePreparedTicket=null;originalHostSourcePreparedEpisode=0;
            clearObservedStageRetryLocked();
            lastSourceStage=new OriginalStageCandidate(episode,level,stage);
            lastSourceStageAtNs=now;
            if(phase==Phase.HOSTING){
                sourceStagePrepare.observe(episode,level,stage,now);
                matchLobbyFirstStageSourceLocked(episode,level,stage);
            }
            return true;
        }
    }
    // Display-only snapshot of the same local prerequisites used by START.
    // No ticket reservation, guaranteed send or original engine launch.
    enum FirstStageStartStatus { AVAILABLE, HOST_ONLY, NEED_PLAYERS, ACTIVE_STORY,
                                OTHER_SOURCE_STAGE, UNAVAILABLE }
    private FirstStageStartStatus firstStageStartStatusLocked(RoomWire.State current){
        if(closed||phase!=Phase.HOSTING)return FirstStageStartStatus.HOST_ONLY;
        if(host==null||!host.isRunning())return FirstStageStartStatus.UNAVAILABLE;
        if(host.storyTicket()!=null)return FirstStageStartStatus.ACTIVE_STORY;
        if(current==null)return FirstStageStartStatus.UNAVAILABLE;
        if(current.players.size()<2||current.players.size()>4)
            return FirstStageStartStatus.NEED_PLAYERS;
        if(current.players.get(0).id!=1)return FirstStageStartStatus.UNAVAILABLE;
        if(lastSourceStage!=null&&(lastSourceStage.level!=0||lastSourceStage.stage!=1))
            return FirstStageStartStatus.OTHER_SOURCE_STAGE;
        return sourceStagePrepare.nextTwoPhoneFirstStageEpoch(
            current.revision,current.players.size()-1,false)!=0?
            FirstStageStartStatus.AVAILABLE:FirstStageStartStatus.UNAVAILABLE;
    }
    FirstStageStartStatus firstStageStartStatusFromLobby(){
        synchronized(lock){
            if(closed||phase!=Phase.HOSTING||host==null||!host.isRunning())
                return firstStageStartStatusLocked(null);
            try{return firstStageStartStatusLocked(host.snapshot());}
            catch(IOException unavailable){return FirstStageStartStatus.UNAVAILABLE;}
        }
    }
    /**
     * Host-owned 2-4 HUMAN FIRST STAGE START from the Android lobby.
     * Sends a genuine TLS STORY_PREPARE for level 0/stage 1 to all authenticated
     * connected peers in the room. The original game stage is NOT started here.
     * Original game-thread source stage matching and independent scene
     * readiness remain necessary for READY/COMMIT, with no fake actors.
     */
    public boolean requestTwoPhoneFirstStageFromLobby(){
        synchronized(lock){
            if(closed||phase!=Phase.HOSTING||host==null||
               !host.isRunning()||host.storyTicket()!=null)return false;
            try{
                RoomWire.State current=host.snapshot();
                if(firstStageStartStatusLocked(current)!=FirstStageStartStatus.AVAILABLE)
                    return false;
                int epoch=sourceStagePrepare.nextTwoPhoneFirstStageEpoch(
                    current.revision,current.players.size()-1,false);
                if(epoch==0)return false;
                RoomStoryWire.Ticket ticket=host.prepareStoryForRoster(0,1,epoch,current.revision);
                if(ticket==null||ticket.mission!=0||ticket.stage!=1||
                   ticket.participants!=((1<<current.players.size())-1)||
                   ticket.rosterRevision!=current.revision||
                   !sourceStagePrepare.markTwoPhoneFirstStageOffered(
                       ticket.rosterRevision,epoch)){
                    if(ticket!=null)host.cancelStoryIfCurrent(ticket);
                    return false;
                }
                lobbyFirstStageAwaitingSource=ticket;
                event("ROOM_FIRST_STAGE_PREPARED_NEEDS_ORIGINAL_LAUNCH");
                return true;
            }catch(IOException unavailable){return false;}
        }
    }
    /** Production original callback must still describe the accepted
     * source episode and stage. A rejected stale/conflicting observation
     * must not issue PREPARE from a different cached stage, even when a
     * new roster or explicit retry makes that cached stage eligible.
     * A same-identity refresh is valid although observe returns false.
     */
    public boolean prepareObservedHostStageFromGameThread(int episode,int level,int stage){
        synchronized(lock){
            if(!validStoryThread()||lastSourceStage==null||
               episode<=retiredOriginalSceneEpisode||
               episode!=lastSourceStage.originalEpisode||
               level!=lastSourceStage.level||stage!=lastSourceStage.stage)return false;
            return prepareObservedHostStageFromGameThread();
        }
    }
    /** Cached-source fixture adapter; production must pass the callback identity.
     * Queues real TLS STORY_PREPARE only, not READY or an original loader call.
     */
    public boolean prepareObservedHostStageFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||phase!=Phase.HOSTING||host==null||
               !host.isRunning()||lastSourceStage==null||
               lastSourceStage.originalEpisode<=retiredOriginalSceneEpisode||
               host.storyTicket()!=null)return false;
            try{
                RoomWire.State state=host.snapshot();
                if(state.players.size()<2||state.players.size()>4||
                   state.players.get(0).id!=1)return false;
                final boolean retry=observedStageRetryRequested;
                observedStageRetryRequested=false; // one explicit attempt
                final long now=System.nanoTime();
                RoomStoryWire.Ticket retryTarget=retry?observedStageRetryTargetLocked():null;
                if(retry&&retryTarget==null)return false;
                int epoch=retry?sourceStagePrepare.nextExplicitRetry(
                    state.revision,state.players.size()-1,false,now):
                    sourceStagePrepare.nextOffer(
                    state.revision,state.players.size()-1,false,now);
                if(epoch==0)return false;
                RoomStoryWire.Ticket ticket=retry?
                    host.prepareStoryForRoster(sourceStagePrepare.level(),
                        sourceStagePrepare.stage(),epoch,retryTarget.rosterRevision):
                    host.prepareStory(sourceStagePrepare.level(),sourceStagePrepare.stage(),epoch);
                // The server may have accepted a new peer between roster
                // snapshot and prepare. Mark the ACTUAL ticket revision.
                if(ticket==null||!sourceStagePrepare.markOffered(ticket.rosterRevision,epoch))
                    return false;
                lobbyFirstStageAwaitingSource=null;
                originalHostSourcePreparedTicket=ticket;
                originalHostSourcePreparedEpisode=lastSourceStage.originalEpisode;
                clearObservedStageRetryLocked();
                return true;
            }catch(IOException ignored){return false;}
        }
    }
    /**
     * Authenticated FIRST ORIGINAL MISSION on both phones.
     * This only returns a ticket; native must independently verify the
     * actual ORIGINAL frontend/UI before issuing its own menu transition.
     */
    public int[] firstStageAutoMenuPlanFromOriginalFrontend(){
        synchronized(lock){
            final int[] empty=new int[8];
            if(closed||!((phase==Phase.HOSTING&&host!=null&&host.isRunning())||
               (phase==Phase.JOINED&&client!=null&&client.isRunning())))
                return empty;
            if(originalGuestFrontendThread==null)
                originalGuestFrontendThread=Thread.currentThread();
            if(originalGuestFrontendThread!=Thread.currentThread())return empty;
            return phase==Phase.HOSTING?host.firstStageFrontendPlan():
                client.pendingFrontendPlan(true);
        }
    }
    /** Original native FRONTEND callback on guest: TLS-authenticated host
     * PREPARE values enter original engine thread even WITHOUT a loaded
     * player body. Does NOT call the BLACK stage loader or publish READY.
     */
    public int[] guestPreparedStoryFromOriginalFrontend(){
        synchronized(lock){
            final int[] empty=new int[8];
            if(closed||phase!=Phase.JOINED||client==null||
               !client.isRunning())return empty;
            if(originalGuestFrontendThread==null)
                originalGuestFrontendThread=Thread.currentThread();
            if(originalGuestFrontendThread!=Thread.currentThread())return empty;
            return client.pendingFrontendPlan(false);
        }
    }
    /**
     * A second 30 stable original BLACK player/world samples (on top of
     * the native source-matched core/stream/phase/resources) confirm this
     * phone's ORIGINAL level is RUNNING and equals the pending HOST ticket.
     *
     * Host: local scene-ready barrier bit. Guest: enqueue TLS READY only
     * if SAME authenticated ticket was present BEFORE original guest's
     * genuine frontend launch, original streaming stage and running-world
     * witness. NO auto guest level launch or original game memory writes.
     * Local matching stages do NOT mean synchronized AI, actors or quests.
     *
     * Guest tokenHi/tokenLo are bit-exact split of the POSITIVE TLS ticket
     * token; host ignores them and requires no guest look/selection key.
     */
    public int attestOriginalRunningSceneFromGameThread(int episode,
         int level,int stage,int sceneEpoch,int rosterRevision,
         int tokenHi,int tokenLo,int guestSlot){
        return attestOriginalRunningSceneFromGameThread(episode,level,stage,
            sceneEpoch,rosterRevision,tokenHi,tokenLo,guestSlot,null);
    }

    /** Legacy value-fixture adapter: extract only the authored IDs from records. */
    public int attestOriginalRunningSceneFromGameThread(int episode,
         int level,int stage,int sceneEpoch,int rosterRevision,
         int tokenHi,int tokenLo,int guestSlot,byte[] localObjectives){
        return attestOriginalRunningSceneWithBinding(episode,level,stage,sceneEpoch,
            rosterRevision,tokenHi,tokenLo,guestSlot,localObjectives,RoomObjectiveChunks.RECORD_BYTES);
    }

    /** Original JNI source: compact eight-byte IDs, never state or TLS data. */
    public int attestOriginalRunningSceneIdsFromGameThread(int episode,
         int level,int stage,int sceneEpoch,int rosterRevision,
         int tokenHi,int tokenLo,int guestSlot,byte[] localIds){
        return attestOriginalRunningSceneWithBinding(episode,level,stage,sceneEpoch,
            rosterRevision,tokenHi,tokenLo,guestSlot,localIds,8);
    }

    private int attestOriginalRunningSceneWithBinding(int episode,
         int level,int stage,int sceneEpoch,int rosterRevision,
         int tokenHi,int tokenLo,int guestSlot,byte[] localObjectives,int bindingStride){
        synchronized(lock){
            if(closed||!validStoryThread()||
               lastSourceStage==null||episode<=retiredOriginalSceneEpisode||
               lastSourceStage.originalEpisode!=episode||
               lastSourceStage.level!=level||lastSourceStage.stage!=stage||
               level<0||level>7||stage<0||stage>15||
               !originalSourceStageFreshLocked())return 0;
            final long readySourceAtNs=lastSourceStageAtNs;
            try{
                if(phase==Phase.HOSTING&&host!=null&&host.isRunning()){
                    RoomStoryWire.Ticket ticket=host.storyTicket();
                    if(ticket==null||ticket.mission!=level||ticket.stage!=stage||
                       (originalRunningReadyTicket!=null&&
                        originalRunningReadyTicket.same(ticket)))return 0;
                    RoomWire.State state=host.snapshot();
                    if(state.revision!=ticket.rosterRevision||
                       state.players.size()!=Integer.bitCount(ticket.participants))
                        return 0;
                    // The return boolean is COMMIT, not whether the host
                    // source-scene-ready bit was installed successfully.
                    host.hostOriginalSceneLoaded(ticket,level,stage,ticket.sceneEpoch,readySourceAtNs);
                    if(!host.hostLocalStageReady(ticket))return 0;
                    originalRunningReadyTicket=ticket;
                    originalRunningReadyEpisode=episode;
                    event("ORIGINAL_HOST_LOCAL_RUNNING_STAGE_READY_NO_SHARED_AI");
                    return 1;
                }
                if(phase==Phase.JOINED&&client!=null&&client.isRunning()){
                    RoomStoryWire.Ticket ticket=client.storyTicket();
                    RoomWire.State state=client.snapshot();
                    if(ticket==null||state==null||client.storyCommitted()||
                       sceneEpoch<=0||ticket.sceneEpoch!=sceneEpoch||
                       ticket.mission!=level||ticket.stage!=stage||
                       ticket.rosterRevision!=(rosterRevision&0xffffffffL)||
                       ticket.token!=(((long)tokenHi<<32)|(tokenLo&0xffffffffL))||
                       state.revision!=ticket.rosterRevision||
                       !java.security.MessageDigest.isEqual(
                           state.session,ticket.session())||
                       state.players.size()!=Integer.bitCount(ticket.participants)||
                       guestSlot<2||guestSlot>4||
                       RoomWire.storySlot(state,state.self)!=guestSlot||
                       !ticket.includes(guestSlot)||
                       (originalRunningReadyTicket!=null&&
                         originalRunningReadyTicket.same(ticket)))return 0;
                    if(localObjectives!=null&&
                       localObjectives.length%bindingStride==0&&
                       localObjectives.length/bindingStride<=RoomObjectiveChunks.MAX_RECORDS){
                        byte[][] ids=new byte[localObjectives.length/bindingStride][8];
                        boolean valid=true;
                        for(int i=0;i<ids.length;i++){
                            System.arraycopy(localObjectives,i*bindingStride,
                                             ids[i],0,ids[i].length);
                            if(bindingStride==8){
                                boolean nonzero=false;
                                for(byte b:ids[i])nonzero|=b!=0;
                                valid&=nonzero;
                            }
                        }
                        if(!originalSourceStageFreshLocked())return 0;
                        if(valid)bindOriginalObjectiveIds(ticket,episode,ids);
                    }
                    if(!client.acknowledgeOriginalSceneLoaded(ticket,level,stage,sceneEpoch,readySourceAtNs))
                        return 0;
                    originalRunningReadyTicket=ticket;
                    originalRunningReadyEpisode=episode;
                    event("ORIGINAL_GUEST_LOCAL_RUNNING_STAGE_READY_NO_SHARED_AI");
                    return 2;
                }
            }catch(IOException unavailable){return 0;}
            return 0;
        }
    }
    /** Source-only evidence for future launcher verification, not READY. */
    public OriginalStageCandidate originalStageCandidateFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||lastSourceStage==null||
               lastSourceStage.originalEpisode<=retiredOriginalSceneEpisode||
               System.nanoTime()-lastSourceStageAtNs>60000000000L)return null;
            OriginalStageCandidate value=lastSourceStage;
            return new OriginalStageCandidate(value.originalEpisode,value.level,value.stage);
        }
    }
    private int lastStageResourceFolder=-1;
    private long lastStageResourceObservedAt;
    /** Two exact original Xbox level file OPENs + original game-thread player
     * sample. Does not prove selected mission, stage loaded or renderer. */
    boolean observeStageResourceFolderFromOriginalGameThread(int folder){
        synchronized(lock){
            if(closed||!validStoryThread()||
               (phase!=Phase.HOSTING&&phase!=Phase.JOINED)||
               (folder!=0&&folder!=1&&(folder<3||folder>8)))return false;
            // Native episode gate guarantees one callback per valid launch.
            // A new launch may reopen the SAME folder, so report again.
            lastStageResourceFolder=folder;
            lastStageResourceObservedAt=System.nanoTime();
            return true;
        }
    }
    /** Diagnostic, never used to trigger READY/COMMIT. */
    public int originalStageFolderHintFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||lastStageResourceFolder<0||
               System.nanoTime()-lastStageResourceObservedAt>60000000000L)return -1;
            return lastStageResourceFolder;
        }
    }
    boolean observeOriginalEyeFromGameThread(int x,int y,int z,int bx,int by,int bz,
                                              int sourceYaw,int episode,int level,int stage){
        return observeOriginalEyeFromGameThread(x,y,z,bx,by,bz,sourceYaw,episode,level,stage,0);
    }
    // Fresh original port-0 pad INTENT accompanies this source sample.
    // Guests still publish their own controls via the existing input path.
    boolean observeOriginalEyeFromGameThread(int x,int y,int z,int bx,int by,int bz,
                                              int sourceYaw,int episode,int level,int stage,
                                              int padIntentFlags){
        return observeOriginalEyeFromGameThread(x,y,z,bx,by,bz,sourceYaw,episode,
            level,stage,padIntentFlags,System.nanoTime(),0);
    }
    // Production preserves already spent native and Java-entry age.
    // Do not compare absolute SDL and Java clock values.
    boolean observeOriginalEyeFromGameThread(int x,int y,int z,int bx,int by,int bz,
                                              int sourceYaw,int episode,int level,int stage,
                                              int padIntentFlags,long callbackAtNs,int sourceAgeMs){
        return observeOriginalEyeFromGameThread(x,y,z,bx,by,bz,sourceYaw,episode,level,stage,
            padIntentFlags,callbackAtNs,sourceAgeMs,false);
    }
    boolean observeOriginalEyeFromGameThread(int x,int y,int z,int bx,int by,int bz,
                                              int sourceYaw,int episode,int level,int stage,
                                              int padIntentFlags,long callbackAtNs,int sourceAgeMs,boolean padShaped){
        if(sourceAgeMs<0||sourceAgeMs>350)return false;
        final long nativeAgeNs=sourceAgeMs*1000000L;
        final long capturedAtNs=callbackAtNs-nativeAgeNs;
        synchronized(lock){
            final long callbackAge=System.nanoTime()-callbackAtNs;
            if(callbackAge<0||callbackAge>350000000L-nativeAgeNs)return false;
            if(closed||
               (padIntentFlags&~3)!=0||
               x< -20000000||x>20000000||y< -20000000||y>20000000||
               z< -20000000||z>20000000||
               bx< -20000000||bx>20000000||by< -20000000||by>20000000||
               bz< -20000000||bz>20000000||
               sourceYaw< -18000||sourceYaw>18000)return false;
            if(phase==Phase.IDLE&&previewEnabled){
                previewEye(bx,by,bz,sourceYaw,episode,level,stage,capturedAtNs,padShaped);
                return false; // never publish a room eye or claim the story thread
            }
            if(phase!=Phase.HOSTING&&phase!=Phase.JOINED)return false;
            // This original player's native update is an actual game-thread
            // entry point, but does NOT prove a mission scene has loaded.
            if(storyGameThread==null)storyGameThread=Thread.currentThread();
            if(!validStoryThread())return false;
            lastEye=new LocalEye(x,y,z,sourceYaw,capturedAtNs);
            // This is a genuine source-validated original PLAYER CAMERA sample,
            // not a confirmed body transform, remote game actor or stage proof.
            // Story still requires a separately verified engine scene-loaded
            // callback before COMMIT. Never initiate PREPARE/READY here.
            // The native callback carries the CURRENT independent running
            // scene identity (episode=0 if not qualified). A cached prior
            // READY or COMMITTED ticket cannot authorize this new sample.
            final long sourceAge=System.nanoTime()-lastSourceStageAtNs;
            if(episode<=0||lastSourceStage==null||originalRunningReadyTicket==null||
               episode!=originalRunningReadyEpisode||
               episode!=lastSourceStage.originalEpisode||level!=lastSourceStage.level||
               stage!=lastSourceStage.stage||sourceAge<0||sourceAge>3000000000L)
                return true; // valid local diagnostic only
            try{
                if(phase==Phase.JOINED&&client!=null&&localEyeTransportSeq<Integer.MAX_VALUE){
                    final long sourceAtNs=lastEye.atNs;
                    RoomStoryWire.Ticket exact=originalGuestSourceTicketLocked();
                    final long eyeAge=System.nanoTime()-sourceAtNs;
                    // Local diagnostics keep the 350ms window, but guest
                    // eye/feet transport has always had a 300ms budget.
                    if(exact!=null&&eyeAge>=0&&eyeAge<=300000000L){
                        final int sequence=localEyeTransportSeq+1;
                        // A rejected client queue offer does not own a
                        // transport sequence; local eye diagnostics remain valid.
                        if(client.offerScopedOriginalCameraEye(exact,
                            sequence,x,y,z,bx,by,bz,sourceYaw,sourceAtNs))
                            localEyeTransportSeq=sequence;
                    }
                }else if(phase==Phase.HOSTING&&host!=null&&host.isRunning()&&
                         host.storyCommitted()&&hostEyeWorldTick<Integer.MAX_VALUE){
                    // Use the same live original source gate as the other
                    // host world producers, including retirement and stamp.
                    RoomStoryWire.Ticket exact=originalHostObjectTicketLocked(episode);
                    if(exact==null||exact.mission!=level||exact.stage!=stage)return true;
                    final long sourceAtNs=lastEye.atNs;
                    java.util.List<RoomWorldSnapshotWire.Avatar> avatars=
                        new java.util.ArrayList<>(4);
                    // The real original actor's +0xA0 BODY FEET, not eye +0x100.
                    avatars.add(new RoomWorldSnapshotWire.Avatar(1,bx,by,bz,sourceYaw,padIntentFlags,true));
                    // The host owns the canonical positions: the guest's
                    // original-game body feet arrive over an authenticated
                    // TLS socket, and move the host VISUAL pose only through
                    // sequence/epoch/slot and speed-clamped reconciliation.
                    // No raw guest pointer, actor or physics enters BLACK.
                    if(hostHumanPoses.observeHostSourceFeet(
                           exact,bx,by,bz)){
                        for(RoomTls.Server.TrustedEye eye:
                                host.latestVerifiedCameraEyes()){
                            if(hostHumanPoses.reconcileOriginalGuestFeet(exact,
                                    eye.playerSlot,eye.camera,eye.receivedAtNs,System.nanoTime())&&
                               !remoteOriginalFeetLogged){
                                remoteOriginalFeetLogged=true;
                                event("ORIGINAL_HOST_GUEST_FEET_RECONCILED_VISUAL_VALUES_ONLY");
                            }
                        }
                        // The native input drain may precede this first
                        // verified host-feet sample. After reconciliation,
                        // apply only the latest still-fresh staged controls.
                        if(!exact.same(originalHostObjectTicketLocked(episode)))return true;
                        hostHumanPoses.applyStagedAuthenticated(exact,System::nanoTime);
                        avatars.addAll(hostHumanPoses.remotePosesAtNs(exact,System.nanoTime()));
                    }
                    avatars.sort((a,b)->Integer.compare(a.playerId,b.playerId));
                    // Reconciliation can consume time. Do not consume a
                    // world tick or offer a frame on a now-ineligible source.
                    if(!exact.same(originalHostObjectTicketLocked(episode)))return true;
                    final int tick=hostEyeWorldTick+1;
                    if(!host.offerOriginalWorldSnapshot(exact,tick,avatars,sourceAtNs))return true;
                    // Only accepted TLS queue publications advance the local
                    // world sequence. In particular, a rejected stale offer
                    // must not create a gap in otherwise adjacent poses.
                    // Even if the scope now changes, the accepted queue
                    // publication already owns its sequence.
                    hostEyeWorldTick=tick;
                    if(exact.same(originalHostObjectTicketLocked(episode))){
                        boolean publishGap=publishCadence.gap(exact,publishedEyeWorld,
                            publishedEyeWorldAtNs/1_000_000L,sourceAtNs/1_000_000L);
                        publishedEyeWorld=RoomWorldSnapshotWire.create(exact,tick,avatars);
                        publishedEyeWorldAtNs=sourceAtNs;
                        if(publishGap)event("PAIR_HOST_WORLD_SOURCE_GAP_OVER_350MS");
                    }
                }
            }catch(IOException sourceOrTransportError){
                // No identity, world coords or private error content in logs.
                // A single coarse code is sufficient for a later big trial.
                if(!eyeBridgeErrorLogged){
                    eyeBridgeErrorLogged=true;
                    event("ORIGINAL_CAMERA_AND_BODY_WORLD_TRANSPORT_REJECTED");
                }
            }
            return true;
        }
    }
    /** Only the bound original game thread may see recent camera samples. */
    public LocalEye localCameraEyeFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||lastEye==null)return null;
            final long age=System.nanoTime()-lastEye.atNs;
            return age>=0&&age<=350000000L?lastEye:null;
        }
    }
    private int hostNpcTick;
    private long generation;
    private boolean closed;

    /** Read-only ticket status; no live socket or game actor is exposed. */
    public static final class StoryStatus {
        public final RoomStoryWire.Ticket ticket;
        public final boolean committed;
        /** Host-observed READY bits in exact ticket roster order; -1 if unknown. */
        public final int readyMask;
        /** Display-only recent local source attestation for this guest's exact ticket.
         * Not a native scene read, a new READY, or permission to play. */
        public final boolean guestLocalSourceConfirmed;
        /** Historical local READY admission/retirement for this exact TLS
         * ticket. Queued is not delivery; neither flag proves a live scene. */
        public final boolean guestReadyQueued,guestReadyRetired;
        /** Display-only recent local stage identity, not a loaded-scene claim.
         * Both values are -1 without a recent, non-retired observation. */
        public final int guestObservedLevel,guestObservedStage;
        private StoryStatus(RoomStoryWire.Ticket ticket,boolean committed,int readyMask,
                            boolean guestLocalSourceConfirmed,int guestObservedLevel,
                            int guestObservedStage,boolean guestReadyQueued,boolean guestReadyRetired){
            this.ticket=ticket;this.committed=committed;this.readyMask=readyMask;
            this.guestLocalSourceConfirmed=guestLocalSourceConfirmed;
            this.guestReadyQueued=guestReadyQueued;this.guestReadyRetired=guestReadyRetired;
            this.guestObservedLevel=guestObservedLevel;this.guestObservedStage=guestObservedStage;
        }
        private StoryStatus(RoomTls.StoryProgress progress,boolean guestLocalSourceConfirmed,
                            int guestObservedLevel,int guestObservedStage){
            this(progress.ticket,progress.committed,progress.readyMask,guestLocalSourceConfirmed,
                guestObservedLevel,guestObservedStage,progress.guestReadyQueued,progress.guestReadyRetired);
        }
    }

    /**
     * Called exclusively from a future verified BLACK game-thread callback,
     * never from an Android button or a TLS reader. A new room must rebind.
     * This is a thread-identity guard, NOT a scene-load attestation.
     */
    public boolean bindStoryGameThread(){
        synchronized(lock){
            if(closed||(phase!=Phase.HOSTING&&phase!=Phase.JOINED))return false;
            if(storyGameThread==null)storyGameThread=Thread.currentThread();
            return storyGameThread==Thread.currentThread();
        }
    }
    private boolean validStoryThread(){
        return !closed&&storyGameThread!=null&&storyGameThread==Thread.currentThread();
    }
    // Caller holds lock. Missing/future source observations are not
    // fresh simply because their signed age is below the upper bound.
    private boolean originalSourceStageFreshLocked(){
        final long age=System.nanoTime()-lastSourceStageAtNs;
        return lastSourceStageAtNs!=0&&age>=0&&age<=3000000000L;
    }
    // Observation of Java's last accepted source only; UI may read this from
    // a different thread. Do not reuse this predicate to admit native work.
    // Same three-second observation limit as the native Java ingress guard.
    private boolean guestLocalSourceConfirmedLocked(RoomStoryWire.Ticket ticket){
        if(ticket==null||storyGameThread==null||lastSourceStage==null||
           originalRunningReadyTicket==null||!ticket.same(originalRunningReadyTicket)||
           originalRunningReadyEpisode<=retiredOriginalSceneEpisode||
           originalRunningReadyEpisode!=lastSourceStage.originalEpisode||
           ticket.mission!=lastSourceStage.level||ticket.stage!=lastSourceStage.stage)
            return false;
        long age=System.nanoTime()-lastSourceStageAtNs;
        return lastSourceStageAtNs!=0&&age>=0&&age<=3000000000L;
    }
    // The same recent stage observation may disagree with the room's target.
    // Report only that observation (not whether the game is currently loaded).
    private OriginalStageCandidate guestObservedStageForDisplayLocked(RoomStoryWire.Ticket ticket){
        if(ticket==null||storyGameThread==null||lastSourceStage==null||
           lastSourceStage.originalEpisode<=retiredOriginalSceneEpisode||lastSourceStageAtNs==0)
            return null;
        long age=System.nanoTime()-lastSourceStageAtNs;
        return age>=0&&age<=3000000000L?lastSourceStage:null;
    }
    /** Never auto-starts a level or publishes READY when a guest joins. */
    public StoryStatus storyStatus(){
        synchronized(lock){
            if(host!=null&&phase==Phase.HOSTING)
                return new StoryStatus(host.storyProgress(),false,-1,-1);
            if(client!=null&&phase==Phase.JOINED&&client.isRunning()){
                RoomTls.StoryProgress progress=client.storyProgress();
                OriginalStageCandidate observed=guestObservedStageForDisplayLocked(progress.ticket);
                return new StoryStatus(progress,guestLocalSourceConfirmedLocked(progress.ticket),
                    observed==null?-1:observed.level,observed==null?-1:observed.stage);
            }
            return new StoryStatus(null,false,-1,false,-1,-1,false,false);
        }
    }
    /**
     * Mission ID 0..7 from an independently verified game-thread selection
     * only. No UI or network-thread direct access; host is sole authority.
     */
    public RoomStoryWire.Ticket prepareStoryFromGameThread(int mission,int stage,int epoch)
        throws IOException {
        synchronized(lock){
            if(!validStoryThread()||phase!=Phase.HOSTING||host==null)
                throw new IOException("No bound host game thread");
            return host.prepareStory(mission,stage,epoch);
        }
    }
    /**
     * The caller MUST independently prove the actual BLACK scene is loaded.
     * Host return means all participants committed; guest return means READY
     * was QUEUED for its separate TLS network writer (NOT received by host).
     * Neither result, alone, proves real BLACK scene load; only an independently
     * verified game-thread loader callback may call this adapter.
     */
    public boolean reportSceneLoadedFromGameThread(int mission,int stage,int epoch)
        throws IOException {
        synchronized(lock){
            if(!validStoryThread())return false;
            if(host!=null&&phase==Phase.HOSTING)
                return host.hostSceneLoaded(mission,stage,epoch);
            if(client!=null&&phase==Phase.JOINED&&client.isRunning())
                return client.acknowledgeSceneLoaded(mission,stage,epoch);
            return false;
        }
    }
    /** Real TLS movement command, offered only from the verified BLACK game thread. */
     public boolean offerHumanInputFromGameThread(int seq,int x,int y,int yaw,
                                                   boolean fire,boolean jump)
         throws IOException{
         return offerHumanInputFromGameThread(null,seq,x,y,yaw,0,0,fire,jump);
     }
     public boolean offerHumanInputFromGameThread(RoomStoryWire.Ticket expected,int seq,int x,int y,int yaw,
                                                  int lookX,int lookY,boolean fire,boolean jump)
         throws IOException{
        synchronized(lock){
            return validStoryThread()&&phase==Phase.JOINED&&client!=null&&
                 client.offerHumanInput(expected,seq,x,y,yaw,lookX,lookY,fire,jump);
        }
    }
    /** Production native controller input must belong to the independently
     * attested current original guest launch, not merely a committed socket.
     * Retain generic transport fixture API above; production uses this scope. */
    public boolean offerScopedOriginalGuestInputFromGameThread(
            RoomStoryWire.Ticket expected,int episode,int level,int stage,int epoch,
            int revision,long token,int slot,int participants,int seq,int x,int y,int yaw,
            int lookX,int lookY,boolean fire,boolean jump,long sourceAtNs)throws IOException{
        synchronized(lock){
            RoomStoryWire.Ticket current=originalGuestSourceTicketLocked();
            if(current==null||expected==null||!current.same(expected)||episode!=originalRunningReadyEpisode||
               level!=current.mission||stage!=current.stage||epoch!=current.sceneEpoch||
               (revision&0xffffffffL)!=current.rosterRevision||token!=current.token||
               participants!=current.participants||slot<2||slot>4||!current.includes(slot))
                return false;
            RoomWire.State roster=client.snapshot();
            if(roster==null||RoomWire.storySlot(roster,roster.self)!=slot)return false;
            return client.offerScopedOriginalHumanInput(current,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs);
        }
    }
    /** Production adapter carries native elapsed time, not an SDL clock value.
     * Deduct it from the Java-entry budget before the existing TLS admission.
     * A synthesized neutral command from an unavailable report carries age 0. */
    public boolean offerScopedOriginalGuestInputFromGameThread(
            RoomStoryWire.Ticket expected,int episode,int level,int stage,int epoch,
            int revision,long token,int slot,int participants,int seq,int x,int y,int yaw,
            int lookX,int lookY,boolean fire,boolean jump,long callbackAtNs,int sourceAgeMs)throws IOException{
        if(sourceAgeMs<0||sourceAgeMs>250||System.nanoTime()-callbackAtNs<0)return false;
        final long sourceAtNs=callbackAtNs-sourceAgeMs*1000000L;
        return offerScopedOriginalGuestInputFromGameThread(expected,episode,level,stage,epoch,
            revision,token,slot,participants,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs);
    }
    /** Original controller producer. Keep the per-ticket sequence under
     * the same RoomSession lock and owner guard as scoped admission. An
     * unsuccessful callback cannot advance it or adopt a replacement ticket. */
    public boolean offerNextScopedOriginalGuestInputFromGameThread(
            RoomStoryWire.Ticket expected,int episode,int level,int stage,int epoch,
            int revision,long token,int slot,int participants,int x,int y,int yaw,
            int lookX,int lookY,boolean fire,boolean jump,long callbackAtNs,int sourceAgeMs)throws IOException{
        synchronized(lock){
            if(!validStoryThread()||expected==null)return false;
            final int previous=expected.same(localPadTransportTicket)?localPadTransportSequence:0;
            if(previous==Integer.MAX_VALUE)return false;
            final int sequence=previous+1;
            if(!offerScopedOriginalGuestInputFromGameThread(expected,episode,level,stage,epoch,
                revision,token,slot,participants,sequence,x,y,yaw,lookX,lookY,fire,jump,
                callbackAtNs,sourceAgeMs))return false;
            localPadTransportTicket=expected;
            localPadTransportSequence=sequence;
            return true;
        }
    }
    /** Scoped fixture entry: production captures its earlier Java callback stamp. */
    public boolean offerScopedOriginalGuestInputFromGameThread(
            RoomStoryWire.Ticket expected,int episode,int level,int stage,int epoch,
            int revision,long token,int slot,int participants,int seq,int x,int y,int yaw,
            int lookX,int lookY,boolean fire,boolean jump)throws IOException{
        return offerScopedOriginalGuestInputFromGameThread(expected,episode,level,stage,epoch,
            revision,token,slot,participants,seq,x,y,yaw,lookX,lookY,fire,jump,System.nanoTime());
    }
    /** Trust comes from TLS peer identity; generic transport fixture API. */
    public java.util.List<RoomTls.Server.TrustedInput> drainHumanInputsFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||phase!=Phase.HOSTING||host==null)
                return java.util.Collections.emptyList();
            return drainHumanInputsLocked(null);
        }
    }
    // A production native poll needs both the authenticated current ticket
    // and the independently attested HOST original episode. Null revokes
    // native scope; an empty list on an eligible ticket is only an idle poll.
    // No native actor authorization or engine-memory mutation follows.
    public java.util.List<RoomTls.Server.TrustedInput> drainOriginalHostInputsFromGameThread(
            RoomStoryWire.Ticket expected){
        synchronized(lock){
            if(!originalHostInputScopeCurrentLocked(expected))return null;
            java.util.List<RoomTls.Server.TrustedInput> result=drainHumanInputsLocked(expected);
            return originalHostInputScopeCurrentLocked(expected)?result:null;
        }
    }
    public boolean originalHostInputScopeCurrentFromGameThread(RoomStoryWire.Ticket expected){
        synchronized(lock){return originalHostInputScopeCurrentLocked(expected);}
    }
    /** JNI-only generation prefix for the exact original host input poll.
     * No new authority, network fields or actor pointers. */
    public int[] originalHostInputEnvelopeFromGameThread(RoomStoryWire.Ticket expected){
        synchronized(lock){
            if(!originalHostInputScopeCurrentLocked(expected))return null;
            java.nio.ByteBuffer session=java.nio.ByteBuffer.wrap(expected.session());
            return new int[]{originalRunningReadyEpisode,expected.mission,expected.stage,
                (int)expected.rosterRevision,(int)(expected.token>>>32),(int)expected.token,
                expected.participants,session.getInt(),session.getInt(),session.getInt(),session.getInt()};
        }
    }
    private boolean originalHostInputScopeCurrentLocked(RoomStoryWire.Ticket expected){
        if(expected==null||originalRunningReadyEpisode<=retiredOriginalSceneEpisode||
           System.nanoTime()-lastSourceStageAtNs<0)return false;
        RoomStoryWire.Ticket current=originalHostObjectTicketLocked(originalRunningReadyEpisode);
        return current!=null&&current.same(expected);
    }
    private java.util.List<RoomTls.Server.TrustedInput> drainHumanInputsLocked(RoomStoryWire.Ticket expected){
        java.util.List<RoomTls.Server.TrustedInput> accepted=host.drainLatestTrustedInputs(expected);
        if(host.storyCommitted()){
            RoomStoryWire.Ticket exact=host.storyTicket();
            if(exact!=null&&(expected==null||exact.same(expected))){
                for(RoomTls.Server.TrustedInput sample:accepted){
                    // Recheck at each use, after the independent
                    // original source check, not once per drained list.
                    if(expected==null){
                        hostHumanPoses.acceptAuthenticated(exact,sample.playerSlot,
                                                           sample.value,System.nanoTime(),sample.receivedAtMs);
                    }else if(originalHostInputScopeCurrentLocked(exact)){
                        hostHumanPoses.acceptOrStageAuthenticated(exact,sample.playerSlot,
                                                                  sample.value,System.nanoTime(),sample.receivedAtMs);
                    }
                }
            }
        }
        return accepted;
    }
    /** Publish original HOST game-derived locations after verified COMMIT. */
    public boolean publishWorldSnapshotFromGameThread(int tick,
         java.util.List<RoomWorldSnapshotWire.Avatar> avatars)throws IOException{
        synchronized(lock){
            return validStoryThread()&&phase==Phase.HOSTING&&host!=null&&
                host.offerWorldSnapshot(tick,avatars);
        }
    }
    /** Original guest game thread reads latest authenticated HOST-only state. */
    public RoomWorldSnapshotWire.Snapshot readHostWorldFromGameThread(){
        synchronized(lock){
            if(!validStoryThread()||phase!=Phase.JOINED||client==null)
                return null;
            return client.worldSnapshot();
        }
    }
    // Native canonical-source reads require the same independently attested
    // local running episode as the presentation/objective consumers.
    // A still-COMMITTED transport ticket alone is not local scene authority.
    // Caller holds lock. This does not attest a new episode or change TLS.
    private RoomStoryWire.Ticket originalGuestSourceTicketLocked(){
        return originalGuestSourceTicketLocked(true);
    }
    // requireFresh=false is ONLY for classifying a paused object poll.
    // It never authorizes dequeue, publication, consumption or engine use.
    private RoomStoryWire.Ticket originalGuestSourceTicketLocked(boolean requireFresh){
        if(closed||!validStoryThread()||phase!=Phase.JOINED||client==null||
           !client.isRunning()||!client.storyCommitted()||lastSourceStage==null||
           originalRunningReadyTicket==null||originalRunningReadyEpisode<=0||
           originalRunningReadyEpisode<=retiredOriginalSceneEpisode||
           originalRunningReadyEpisode!=lastSourceStage.originalEpisode||
           lastSourceStageAtNs==0)
            return null;
        long age=System.nanoTime()-lastSourceStageAtNs;
        if(requireFresh&&(age<0||age>3000000000L))return null;
        RoomStoryWire.Ticket t=client.storyTicket();
        RoomWire.State roster=client.snapshot();
        if(t==null||!t.same(originalRunningReadyTicket)||
           t.mission!=lastSourceStage.level||t.stage!=lastSourceStage.stage||
           roster==null||roster.revision!=t.rosterRevision||
           roster.players.size()!=Integer.bitCount(t.participants)||
           !java.security.MessageDigest.isEqual(roster.session,t.session()))return null;
        int self=RoomWire.storySlot(roster,roster.self);
        return self>=2&&self<=4&&t.includes(self)?t:null;
    }
    // Native-only envelope: match every field carried by the independent
    // original guest launch witness. The underlying TLS ticket is still
    // checked in full (including room session) before and after packing.
    private int[] originalGuestCanonicalEnvelopeLocked(RoomStoryWire.Ticket t,
                RoomWire.State roster,int[] values){
        int self=RoomWire.storySlot(roster,roster==null?0:roster.self);
        if(self<2||self>4||!t.includes(self))return null;
        int[] frame=new int[8+values.length];
        frame[0]=originalRunningReadyEpisode;frame[1]=(int)t.rosterRevision;
        frame[2]=(int)(t.token>>>32);frame[3]=(int)t.token;
        frame[4]=t.mission;frame[5]=t.stage;frame[6]=self;frame[7]=t.participants;
        System.arraycopy(values,0,frame,8,values.length);
        return frame;
    }
    /** Canonical human values to native; four zeroes revoke the native inbox. */
    public int[] pollOriginalGuestHumanWorldFrameFromGameThread(){
        synchronized(lock){
            final int[] empty=new int[4];
            RoomStoryWire.Ticket before=originalGuestSourceTicketLocked();
            if(before==null)return empty;
            RoomTls.Client.WorldReceived received=client.worldReceived(before);
            if(received==null||!received.world.matches(before))return empty;
            RoomWire.State roster=client.snapshot();
            try{
                int[] values=RoomGuestHostWorldSource.pack(before,received.world,roster);
                // JNI-only duration, outside the raw canonical value layout.
                int[] timed=java.util.Arrays.copyOf(values,values.length+1);
                timed[timed.length-1]=received.remainingMs;
                int[] frame=originalGuestCanonicalEnvelopeLocked(before,roster,timed);
                return frame!=null&&before.same(originalGuestSourceTicketLocked())&&
                    client.worldReceivedCurrent(before,received)?frame:empty;
            }catch(IOException invalid){return empty;}
        }
    }
    /** Canonical NPC values to native; three zeroes revoke the native inbox.
     * A real empty NPC pool has positive epoch/tick and remains distinct. */
    public int[] pollOriginalGuestNpcWorldFrameFromGameThread(){
        synchronized(lock){
            final int[] empty=new int[3];
            RoomStoryWire.Ticket before=originalGuestSourceTicketLocked();
            if(before==null)return empty;
            RoomTls.Client.NpcReceived received=client.npcReceived(before);
            if(received==null||!received.world.matches(before))return empty;
            RoomNpcWorldWire.World source=received.world;
            // JNI-only trailing receive budget. Even an empty pool has it.
            int[] frame=new int[4+source.npcs.size()*6];
            frame[frame.length-1]=received.remainingMs;
            frame[0]=source.epoch;frame[1]=source.tick;frame[2]=source.npcs.size();
            for(int i=0;i<source.npcs.size();i++){
                RoomNpcWorldWire.Npc n=source.npcs.get(i);int at=3+i*6;
                frame[at]=n.slot;frame[at+1]=n.xCm;frame[at+2]=n.yCm;
                frame[at+3]=n.zCm;frame[at+4]=n.healthCenti;frame[at+5]=n.flags;
            }
            int[] scoped=originalGuestCanonicalEnvelopeLocked(before,client.snapshot(),frame);
            return scoped!=null&&before.same(originalGuestSourceTicketLocked())&&
                client.npcReceivedCurrent(before,received)?scoped:empty;
        }
    }
    // Only called under the RoomSession lock, on the existing game thread.
    // An accepted offer is not delivery to every peer. Preserve the existing
    // freshness budget; a newer eye callback alone cannot refresh old values.
    private RoomWorldSnapshotWire.Snapshot currentPublishedEyeWorld(
            RoomStoryWire.Ticket ticket){
        RoomWorldSnapshotWire.Snapshot snap=publishedEyeWorld;
        long age=System.nanoTime()-publishedEyeWorldAtNs;
        return snap!=null&&snap.matches(ticket)&&age>=0&&age<=350000000L?snap:null;
    }
    /**
     * One authenticated TWO-HUMAN original body source for a future BOT LOOK.
     * Exact [epoch, rosterRevision, worldTick, localSlot, otherSlot,
     *        otherFeetXcm, otherFeetYcm, otherFeetZcm, yawCentiDeg, flags].
     *
     * Values are HOST-authoritative; the second phone never chooses an actor
     * pointer/transform. Source only, not an engine character or render call.
     * [0]*10 means no live currently committed exact 2-phone snapshot.
     */
    public int[] otherHumanBodySourceFromGameThread(){
        synchronized(lock){
            final int[] empty=new int[10];
            if(!validStoryThread())return empty;
            RoomStoryWire.Ticket t=phase==Phase.HOSTING&&host!=null?
                host.storyTicket():phase==Phase.JOINED&&client!=null?
                client.storyTicket():null;
            if(t==null||t.participants!=3||t.sceneEpoch<=0||
               t.rosterRevision<=0||t.rosterRevision>0xffffffffL)
                return empty;
            try{
                RoomWire.State state;
                int self,peer,tick;
                RoomWorldSnapshotWire.Avatar other=null;
                if(phase==Phase.HOSTING&&host!=null&&host.isRunning()&&
                   host.storyCommitted()){
                    state=host.snapshot();
                    self=RoomWire.storySlot(state,state.self);peer=2;
                    RoomWorldSnapshotWire.Snapshot w=currentPublishedEyeWorld(t);
                    if(self!=1||w==null||w.avatars.size()!=2)return empty;
                    for(RoomWorldSnapshotWire.Avatar v:w.avatars)
                        if(v.playerId==peer)other=v;
                    tick=w.tick;
                }else if(phase==Phase.JOINED&&client!=null&&
                         client.isRunning()&&client.storyCommitted()){
                    state=client.snapshot();
                    self=RoomWire.storySlot(state,state.self);peer=1;
                    if(self!=2)return empty;
                    RoomWorldSnapshotWire.Snapshot w=client.worldSnapshot(t);
                    if(w==null||!w.matches(t)||w.avatars.size()!=2)
                        return empty;
                    for(RoomWorldSnapshotWire.Avatar v:w.avatars)
                        if(v.playerId==peer)other=v;
                    tick=w.tick;
                }else return empty;
                if(state==null||other==null||tick<=0||
                   state.revision!=t.rosterRevision||
                   state.players.size()!=2||
                   !java.security.MessageDigest.isEqual(
                       state.session,t.session())||
                   !t.includes(self)||!t.includes(peer))
                    return empty;
                return new int[]{t.sceneEpoch,(int)t.rosterRevision,
                    tick,self,peer,other.xCm,other.yCm,other.zCm,
                    other.yawCentiDeg,other.flags};
            }catch(IOException invalid){return empty;}
        }
    }
    /**
     * All other REAL humans, 2–4 player host roster; bounded values for the
     * original BLACK game-thread soldier visuals, not engine actors.
     * [epoch,revision,tick,self,count, (peer,xCm,yCm,zCm,yaw,flags)*count].
     * Only the HOST constructs positions; guest reads a fresh canonical TLS
     * HOST world. Fail closed to all-zero [0]*5 when scope/freshness changes.
     */
    /**
     * Atomic value-only presentation source for the native draw consumer.
     * Header: version 2, originalEpisode, level, stage, epoch, revision,
     * tokenHi, tokenLo, participants, self, tick, count, session[4 big-endian
     * words]; followed by count * (peer,xCm,yCm,zCm,yaw,flags).
     * Presentation flags include bit 2: recent original pose at host publication.
     * The raw canonical and legacy body readers retain only pad-control flags.
     * The full ticket and the independently attested original local episode
     * travel with the poses. This does NOT authorize physical actors or prove
     * a current native camera/frame; the consumer must verify those separately.
     */
    public int[] otherHumanPresentationFromGameThread(){
        return otherHumanPresentationFromGameThread(false);
    }
    /** Local JNI schema 3: exact poses plus roster-owned UTF-8 names.
     * Each trailing record contains byte length followed by 32 byte values
     * (zero padding), in the corresponding pose's compact slot order.
     * No wire change, display-name-derived identity or name logging. */
    public int[] namedOtherHumanPresentationFromGameThread(){
        return otherHumanPresentationFromGameThread(true);
    }
    // Read-only two-person presentation diagnostic. Compare only consecutive
    // accepted host publications containing two recent original-source poses.
    // A reconciled displacement can be catch-up, not necessarily player input.
    static final class PairPoseTrace {
        private RoomStoryWire.Ticket scope;
        private RoomWorldSnapshotWire.Snapshot previous;
        private int episode,reported,initialYaw;
        private boolean headingSeeded;
        // Report only after observing a publication in this exact episode.
        // An unavailable read can have several causes, including expiration.
        String guestGap(RoomStoryWire.Ticket t,int localEpisode,int selected,
                        RoomWorldSnapshotWire.Snapshot current){
            if(scope==null||!scope.same(t)||episode!=localEpisode||selected<0)return null;
            int bit;
            if(current==null)bit=selected==0?4096:8192;
            else if(selected>0&&current.matches(t)&&current.tick>selected)bit=16384;
            else return null;
            if((reported&bit)!=0)return null;
            reported|=bit;
            return bit==4096?"PAIR_GUEST_WORLD_UNAVAILABLE":
                   bit==8192?"PAIR_GUEST_WORLD_LOST_DURING_PACK":"PAIR_GUEST_WORLD_ADVANCED_DURING_PACK";
        }
        boolean firstExpiredWorld(RoomStoryWire.Ticket t,int localEpisode){
            if(scope==null||!scope.same(t)||episode!=localEpisode||(reported&32768)!=0)return false;
            reported|=32768;
            return true;
        }
        private static long horizontal(RoomWorldSnapshotWire.Avatar a,RoomWorldSnapshotWire.Avatar b){
            long x=(long)a.xCm-b.xCm,z=(long)a.zCm-b.zCm;
            return x*x+z*z;
        }
        // QuantizeOriginalForwardYaw uses atan2(forwardX,forwardZ).
        // Horizontal +/-30 degrees only. No pitch, occlusion or pixel claim.
        private static boolean toward(RoomWorldSnapshotWire.Avatar from,RoomWorldSnapshotWire.Avatar to){
            double yaw=Math.toRadians(from.yawCentiDeg/100.0);
            double dot=(to.xCm-from.xCm)*Math.sin(yaw)+(to.zCm-from.zCm)*Math.cos(yaw);
            return dot>0 && 4.0*dot*dot>=3.0*horizontal(from,to);
        }
        int observe(RoomStoryWire.Ticket t,int localEpisode,RoomWorldSnapshotWire.Snapshot w){
            if(t==null||localEpisode<=0||t.participants!=3||w==null||!w.matches(t)||
               w.avatars.size()!=2||w.avatars.get(0).playerId!=1||w.avatars.get(1).playerId!=2){
                previous=null;return 0;
            }
            if(scope==null||!t.same(scope)||episode!=localEpisode){
                scope=t;episode=localEpisode;previous=null;reported=0;headingSeeded=false;
            }
            RoomWorldSnapshotWire.Avatar h=w.avatars.get(0),g=w.avatars.get(1);
            if(previous!=null&&w.tick<=previous.tick)return 0;
            if(!h.recentOriginalPose||!g.recentOriginalPose){previous=null;return 0;}
            long separation=horizontal(h,g);
            int observed=separation<=25L*25L?1:2;
            // Classify both headings on the same publication. A union of
            // separate one-sided observations cannot establish mutual facing.
            if(separation>=200L*200L && (reported&240)!=240){
                int facing=(toward(h,g)?1:0)|(toward(g,h)?2:0);
                observed|=16<<facing;
            }
            if(separation>=400L*400L)observed|=256;
            // Heading change relative to the first separated guest pose.
            // Wrap +/-180 before comparison. No claim about camera pitch,
            // intended input or a continuous turn across missed samples.
            if(separation>=200L*200L){
                if(!headingSeeded){initialYaw=g.yawCentiDeg;headingSeeded=true;}
                int delta=Math.abs(g.yawCentiDeg-initialYaw);
                delta=Math.min(delta,36000-delta);
                if(delta>=3000)observed|=512;
                if(delta>=9000)observed|=1024;
                if(delta>=15000)observed|=2048;
            }
            if(previous!=null&&w.tick-previous.tick==1){
                long dh=horizontal(h,previous.avatars.get(0)),dg=horizontal(g,previous.avatars.get(1));
                if(dh>=100&&dg<=4)observed|=4;
                if(dg>=100&&dh<=4)observed|=8;
            }
            previous=w;
            int fresh=observed&~reported;
            reported|=observed;
            return fresh;
        }
    }
    private final PairPoseTrace pairPoseTrace=new PairPoseTrace();
    private void tracePairPresentation(RoomStoryWire.Ticket t,int tick){
        if(t.participants!=3)return;
        RoomWorldSnapshotWire.Snapshot w=currentOtherHumanWorldLocked(t);
        if(w==null||w.tick!=tick)return;
        int bits=pairPoseTrace.observe(t,originalRunningReadyEpisode,w);
        if((bits&1)!=0)event("PAIR_RECENT_FEET_HORIZONTAL_NEAR");
        if((bits&2)!=0)event("PAIR_RECENT_FEET_HORIZONTAL_APART");
        if((bits&4)!=0)event("PAIR_RECENT_HOST_ONLY_POSE_DELTA");
        if((bits&8)!=0)event("PAIR_RECENT_GUEST_ONLY_POSE_DELTA");
        if((bits&16)!=0)event("PAIR_TWO_METRES_NEITHER_TOWARD");
        if((bits&32)!=0)event("PAIR_TWO_METRES_HOST_TOWARD");
        if((bits&64)!=0)event("PAIR_TWO_METRES_GUEST_TOWARD");
        if((bits&128)!=0)event("PAIR_TWO_METRES_BOTH_TOWARD");
        if((bits&256)!=0)event("PAIR_FOUR_METRES");
        if((bits&512)!=0)event("PAIR_GUEST_HEADING_CHANGE_30");
        if((bits&1024)!=0)event("PAIR_GUEST_HEADING_CHANGE_90");
        if((bits&2048)!=0)event("PAIR_GUEST_HEADING_CHANGE_150");
    }
    private int[] otherHumanPresentationFromGameThread(boolean named){
        synchronized(lock){
            final int[] empty=new int[16];
            // Use the same original host/guest source authority as the
            // all-body reader, including negative age and retired scope.
            RoomStoryWire.Ticket t=originalOtherHumanBodyTicketLocked();
            if(t==null)return empty;
            final boolean hosting=phase==Phase.HOSTING;
            // Reentrant lock keeps the independently attested source and the
            // existing canonical-pose facade in the same RoomSession scope.
            int[] poses=allOtherHumanBodiesFromGameThread(true);
            if(!t.same(originalOtherHumanBodyTicketLocked())||
               poses.length<11||poses[0]!=t.sceneEpoch||
               poses[1]!=(int)t.rosterRevision||poses[2]<=0||
               poses[4]!=Integer.bitCount(t.participants)-1)return empty;
            final int poseEnd=16+6*poses[4];
            int[] frame=new int[poseEnd+(named?33*poses[4]:0)];
            frame[0]=named?3:2;frame[1]=originalRunningReadyEpisode;
            frame[2]=t.mission;frame[3]=t.stage;frame[4]=t.sceneEpoch;
            frame[5]=(int)t.rosterRevision;frame[6]=(int)(t.token>>>32);
            frame[7]=(int)t.token;frame[8]=t.participants;frame[9]=poses[3];
            frame[10]=poses[2];frame[11]=poses[4];
            byte[] id=t.session();
            for(int i=0;i<4;i++){
                int j=i*4;
                frame[12+i]=((id[j]&255)<<24)|((id[j+1]&255)<<16)|
                            ((id[j+2]&255)<<8)|(id[j+3]&255);
            }
            System.arraycopy(poses,5,frame,16,poses.length-5);
            if(named){
                final RoomWire.State roster;
                try{roster=hosting?host.snapshot():client.snapshot();}
                catch(IOException unavailable){return empty;}
                if(roster==null||roster.revision!=t.rosterRevision||
                   !java.security.MessageDigest.isEqual(roster.session,t.session())||
                   roster.players.size()!=Integer.bitCount(t.participants)||
                   RoomWire.storySlot(roster,roster.self)!=poses[3])return empty;
                for(int i=0;i<poses[4];i++){
                    int slot=poses[5+i*6],at=poseEnd+i*33;
                    if(slot<1||slot>roster.players.size()||slot==poses[3]||
                       RoomWire.storySlot(roster,roster.players.get(slot-1).id)!=slot)
                        return empty;
                    byte[] name=roster.players.get(slot-1).name.getBytes(
                        java.nio.charset.StandardCharsets.UTF_8);
                    if(name.length<1||name.length>32)return empty;
                    frame[at]=name.length;
                    for(int j=0;j<name.length;j++)frame[at+1+j]=name[j]&255;
                }
            }
            tracePairPresentation(t,poses[2]);
            // Both schemas recheck the exact local source AND selected world
            // tick after packing. A fresh stage alone cannot renew an expired
            // or superseded canonical pose publication.
            return t.same(originalOtherHumanBodyTicketLocked())&&
                originalOtherHumanWorldTickCurrentLocked(t,poses[2],true)?frame:empty;
        }
    }
    // Shared original source authority for legacy all-body values and
    // ticketed marker/name presentation. Transport COMMIT alone must
    // not let a reloaded guest repopulate either view.
    private RoomStoryWire.Ticket originalOtherHumanBodyTicketLocked(){
        if(phase==Phase.JOINED)return originalGuestSourceTicketLocked();
        if(phase!=Phase.HOSTING||host==null)return null;
        RoomStoryWire.Ticket ticket=host.storyTicket();
        return originalHostInputScopeCurrentLocked(ticket)?ticket:null;
    }
    public int[] allOtherHumanBodiesFromGameThread(){
        synchronized(lock){
            final int[] empty=new int[5];
            RoomStoryWire.Ticket before=originalOtherHumanBodyTicketLocked();
            if(before==null)return empty;
            int[] bodies=allOtherHumanBodiesFromGameThread(false);
            if(bodies.length<11||bodies[0]!=before.sceneEpoch||
               bodies[1]!=(int)before.rosterRevision||
               !before.same(originalOtherHumanBodyTicketLocked())||
               !originalOtherHumanWorldTickCurrentLocked(before,bodies[2],false))return empty;
            return bodies;
        }
    }
    // The caller holds RoomSession.lock and has revalidated the local source.
    // Same ticket/tick identifies the immutable published world; do not renew
    // its receive age or repack a different tick in an existing frame.
    private boolean originalOtherHumanWorldTickCurrentLocked(
            RoomStoryWire.Ticket ticket,int tick,boolean presentation){
        if(ticket==null||tick<=0)return false;
        final RoomWorldSnapshotWire.Snapshot current=currentOtherHumanWorldLocked(ticket);
        if(current!=null&&current.matches(ticket)&&current.tick==tick)return true;
        // Diagnose only the read that actually rejected a presentation.
        if(presentation&&phase==Phase.JOINED&&ticket.participants==3){
            String gap=pairPoseTrace.guestGap(ticket,originalRunningReadyEpisode,tick,current);
            if(gap!=null)event(gap);
        }
        return false;
    }
    private RoomWorldSnapshotWire.Snapshot currentOtherHumanWorldLocked(RoomStoryWire.Ticket ticket){
        return phase==Phase.HOSTING?currentPublishedEyeWorld(ticket):
            phase==Phase.JOINED&&client!=null?client.worldSnapshot(ticket):null;
    }
    private int[] allOtherHumanBodiesFromGameThread(boolean presentation){
        synchronized(lock){
            final int[] empty=new int[5];
            if(closed||!validStoryThread())return empty;
            final boolean hosting=phase==Phase.HOSTING&&host!=null&&
                                  host.isRunning()&&host.storyCommitted();
            final boolean joined=phase==Phase.JOINED&&client!=null&&
                                 client.isRunning()&&client.storyCommitted();
            if(!hosting&&!joined)return empty;
            try{
                RoomStoryWire.Ticket t=hosting?host.storyTicket():client.storyTicket();
                RoomWire.State roster=hosting?host.snapshot():client.snapshot();
                if(t==null||roster==null||t.sceneEpoch<=0||
                   roster.players.size()<2||roster.players.size()>4||
                   roster.players.size()!=Integer.bitCount(t.participants)||
                   roster.revision!=t.rosterRevision||
                   !java.security.MessageDigest.isEqual(
                       roster.session,t.session()))return empty;
                final int self=RoomWire.storySlot(roster,roster.self);
                if(self<1||self>4||!t.includes(self)||
                   (hosting&&self!=1)||(joined&&self==1))return empty;
                final int tick;
                java.util.List<RoomWorldSnapshotWire.Avatar> peers=
                    new java.util.ArrayList<>(3);
                if(hosting){
                    RoomWorldSnapshotWire.Snapshot w=currentPublishedEyeWorld(t);
                    if(w==null||w.avatars.size()!=roster.players.size())return empty;
                    tick=w.tick;
                    for(RoomWorldSnapshotWire.Avatar v:w.avatars)
                        if(v.playerId!=self)peers.add(v);
                }else{
                    RoomTls.Client.WorldReceived selected=client.selectWorld(t);
                    RoomWorldSnapshotWire.Snapshot w=selected==null?null:selected.world;
                    if(presentation&&w==null&&t.participants==3){
                        if(selected!=null&&pairPoseTrace.firstExpiredWorld(t,originalRunningReadyEpisode))
                            event("PAIR_GUEST_WORLD_EXPIRED_AT_SELECTION");
                        String gap=pairPoseTrace.guestGap(t,originalRunningReadyEpisode,0,null);
                        if(gap!=null)event(gap);
                    }
                    if(w==null||!w.matches(t)||w.tick<=0||
                       w.avatars.size()!=roster.players.size())return empty;
                    tick=w.tick;
                    for(RoomWorldSnapshotWire.Avatar v:w.avatars)
                        if(v.playerId!=self)peers.add(v);
                }
                if(peers.size()!=roster.players.size()-1)return empty;
                peers.sort((a,b)->Integer.compare(a.playerId,b.playerId));
                int[] result=new int[5+6*peers.size()];
                result[0]=t.sceneEpoch;result[1]=(int)t.rosterRevision;
                result[2]=tick;result[3]=self;result[4]=peers.size();
                int encountered=1<<(self-1),previous=0;
                for(int i=0;i<peers.size();i++){
                    RoomWorldSnapshotWire.Avatar v=peers.get(i);
                    int id=v.playerId;
                    if(id<=previous||id>4||id==self||!t.includes(id)||
                       id>roster.players.size()||roster.players.get(id-1).id<=0)
                        return empty;
                    encountered|=1<<(id-1);previous=id;
                    int j=5+i*6;
                    result[j]=id;result[j+1]=v.xCm;result[j+2]=v.yCm;
                    result[j+3]=v.zCm;result[j+4]=v.yawCentiDeg;
                    result[j+5]=presentation?v.presentationFlags():v.flags;
                }
                return encountered==t.participants?result:empty;
            }catch(IOException invalid){return empty;}
        }
    }
    /**
     * Original host BLACK NPC source only, after the genuine player/world
     * running ticket gate. This publishes actual original NPC VALUES to TLS
     * clients, not fake NPCs and never guest NPC game-memory writes.
     */
    public boolean publishScopedOriginalHostNpcWorldFromGameThread(int[] expected,
            int originalEpisode,int level,int stage,java.util.List<RoomNpcWorldWire.Npc> npcs,
            long sourceAtNs){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(originalEpisode);
            if(t==null||t.mission!=level||t.stage!=stage||expected==null||
               !java.util.Arrays.equals(expected,originalHostPropTicketValues(t)))return false;
            return offerOriginalNpcWorldLocked(t,npcs,sourceAtNs);
        }
    }
    /** Production carries the bounded duration spent before Java entry.
     * Both encoded chunks keep one deducted stamp in the existing TLS queue. */
    public boolean publishScopedOriginalHostNpcWorldFromGameThread(int[] expected,
            int originalEpisode,int level,int stage,java.util.List<RoomNpcWorldWire.Npc> npcs,
            long callbackAtNs,int sourceAgeMs){
        if(sourceAgeMs<0||sourceAgeMs>350)return false;
        final long nativeAgeNs=sourceAgeMs*1000000L;
        final long callbackAge=System.nanoTime()-callbackAtNs;
        if(callbackAge<0||callbackAge>350000000L-nativeAgeNs)return false;
        return publishScopedOriginalHostNpcWorldFromGameThread(expected,originalEpisode,level,stage,
            npcs,callbackAtNs-nativeAgeNs);
    }
    /** Scoped source fixture adapter; production supplies its earlier Java stamp. */
    public boolean publishScopedOriginalHostNpcWorldFromGameThread(int[] expected,
            int originalEpisode,int level,int stage,java.util.List<RoomNpcWorldWire.Npc> npcs){
        return publishScopedOriginalHostNpcWorldFromGameThread(expected,originalEpisode,level,stage,
            npcs,System.nanoTime());
    }
    /** Source fixture adapter; production JNI always supplies the pre-scan ticket. */
    public boolean publishOriginalHostNpcWorldFromGameThread(int originalEpisode,
              java.util.List<RoomNpcWorldWire.Npc> npcs){
        final long sourceAtNs=System.nanoTime();
        synchronized(lock){
            if(originalEpisode<=retiredOriginalSceneEpisode||
               System.nanoTime()-lastSourceStageAtNs<0||
               hostNpcTick==Integer.MAX_VALUE)return false;
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(originalEpisode);
            return t!=null&&offerOriginalNpcWorldLocked(t,npcs,sourceAtNs);
        }
    }
    // Both paths hold RoomSession.lock; TLS checks the same immutable ticket.
    private boolean offerOriginalNpcWorldLocked(RoomStoryWire.Ticket t,
            java.util.List<RoomNpcWorldWire.Npc> npcs,long sourceAtNs){
        if(hostNpcTick==Integer.MAX_VALUE)return false;
        try {
            if(!host.offerOriginalNpcWorld(t,hostNpcTick+1,npcs,sourceAtNs))return false;
            hostNpcTick++;return true;
        }catch(IOException unavailable){return false;}
    }
    /** Exact authenticated host NPC world (values only) on GUEST game thread. */
    public RoomNpcWorldWire.World readOriginalHostNpcWorldFromGameThread(){
        synchronized(lock){
            if(closed||!validStoryThread()||phase!=Phase.JOINED||
               client==null||!client.isRunning()||!client.storyCommitted())
                return null;
            RoomStoryWire.Ticket t=client.storyTicket();
            RoomNpcWorldWire.World world=client.npcWorld(t);
            return t!=null&&world!=null&&world.matches(t)?world:null;
        }
    }
    /**
     * To be called ONLY from independently verified original BLACK host
     * object-transition hook with stable, non-pointer object identity.
     * No such hook is connected yet. This method is a safe TLS bridge.
     */
    public boolean offerOriginalHostObjectEventFromGameThread(
           int episode,int sequence,int tick,long stableKey,int kind,int state){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(episode);
            if(t==null)return false;
            try{
                return host.offerObjectEvent(
                    new RoomObjectEventWire.Event(t,sequence,tick,stableKey,kind,state));
            }catch(IOException unavailable){return false;}
        }
    }
    // Historical immediate lab offer; not a pre-call provenance witness.
    public boolean offerOriginalHostPropDepletionFromGameThread(
           int episode,int level,int stage,long stableKey,int part,int count,int definition,int healthBits){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(episode);
            if(t==null||t.mission!=level||t.stage!=stage)return false;
            try{
                return host.offerOriginalPartDepletion(t,stableKey,part,count,definition,healthBits);
            }catch(IOException unavailable){return false;}
        }
    }
    // Complete immutable ticket as local JNI values, never a wire extension.
    // Mission/stage and local episode are independently checked by the caller.
    private static int[] originalHostPropTicketValues(RoomStoryWire.Ticket t){
        java.nio.ByteBuffer session=java.nio.ByteBuffer.wrap(t.session());
        return new int[]{t.sceneEpoch,(int)t.rosterRevision,(int)(t.token>>>32),
            (int)t.token,t.participants,session.getInt(),session.getInt(),
            session.getInt(),session.getInt()};
    }
    /** Capture before the original host damage call; empty means not eligible. */
    public int[] captureOriginalHostPropTicketFromGameThread(int episode,int level,int stage){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(episode);
            return t==null||t.mission!=level||t.stage!=stage?new int[0]:
                originalHostPropTicketValues(t);
        }
    }
    /** No late substitution of a new COMMIT for the originally captured scope. */
    public boolean offerScopedOriginalHostPropDepletionFromGameThread(int[] expected,
            int episode,int level,int stage,long stableKey,int part,int count,int definition,int healthBits){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(episode);
            if(t==null||t.mission!=level||t.stage!=stage||expected==null||
               !java.util.Arrays.equals(expected,originalHostPropTicketValues(t)))return false;
            try{
                // The TLS server independently checks the same ticket under
                // its own lifecycle lock before accepting the event.
                return host.offerOriginalPartDepletion(t,stableKey,part,count,definition,healthBits);
            }catch(IOException unavailable){return false;}
        }
    }
    // Shared local source gate for the signed native host epoch and the
    // original object/part producers (also used by NPC/input/objectives).
    private RoomStoryWire.Ticket originalHostObjectTicketLocked(int episode){
        if(closed||!validStoryThread()||phase!=Phase.HOSTING||
           host==null||!host.isRunning()||!host.storyCommitted()||
           episode<=0||episode<=retiredOriginalSceneEpisode||lastSourceStage==null||
           lastSourceStage.originalEpisode!=episode||
           originalRunningReadyEpisode!=episode||
           lastSourceStageAtNs==0||originalRunningReadyTicket==null)return null;
        final long age=System.nanoTime()-lastSourceStageAtNs;
        if(age<0||age>3000000000L)return null;
        RoomStoryWire.Ticket t=host.storyTicket();
        return t!=null&&t.same(originalRunningReadyTicket)&&
            t.mission==lastSourceStage.level&&t.stage==lastSourceStage.stage?t:null;
    }
    /** Guest consumes one signed change; never writes guest BLACK memory. */
    public RoomObjectEventWire.Event pollHostObjectEventFromGameThread(){
        synchronized(lock){
            if(closed||!validStoryThread()||phase!=Phase.JOINED||
               client==null||!client.isRunning()||!client.storyCommitted())
                return null;
            return client.pollHostObjectEvent();
        }
    }
    /**
     * JNI-friendly source-scoped object-event transfer onto ORIGINAL GUEST
     * BLACK game thread. [-1] means revoked/uncommitted/wrong source identity;
     * [-2] means exact local identity and committed ticket, but source age
     * is currently invalid. Neither dequeues nor authorizes application.
     * [0] means eligible but no event queued or no native capacity requested.
     * A part event appends [index,count,definition,healthBits] to the ten-int base.
     */
    private RoomStoryWire.Ticket deliveredObjectTicket;
    private int deliveredObjectEpisode,deliveredObjectSequence;
    public int[] pollOriginalHostObjectEventFrameFromGameThread(){
        return pollOriginalHostObjectEventFrameFromGameThread(true);
    }
    // Legacy fixture adapter. Production always supplies the original key.
    public int[] pollOriginalHostObjectEventFrameFromGameThread(boolean allowDequeue){
        return pollOriginalHostObjectEventFrameLocked(null,allowDequeue,false);
    }
    public int[] pollOriginalHostObjectEventFrameFromGameThread(int[] scope,boolean allowDequeue){
        if(scope==null||scope.length!=9)return new int[]{-1};
        return pollOriginalHostObjectEventFrameLocked(scope,allowDequeue,true);
    }
    private boolean originalObjectPollScopeMatchesLocked(RoomStoryWire.Ticket ticket,int[] scope){
        if(ticket==null||scope==null||scope.length!=9)return false;
        RoomWire.State roster=client.snapshot();
        return scope[0]==originalRunningReadyEpisode&&scope[1]==ticket.mission&&
            scope[2]==ticket.stage&&scope[3]==ticket.sceneEpoch&&
            (scope[4]&0xffffffffL)==ticket.rosterRevision&&
            (((long)scope[5]<<32)|(scope[6]&0xffffffffL))==ticket.token&&
            scope[7]>=2&&scope[7]<=4&&ticket.includes(scope[7])&&scope[8]==ticket.participants&&
            roster!=null&&roster.revision==ticket.rosterRevision&&
            java.security.MessageDigest.isEqual(roster.session,ticket.session())&&
            RoomWire.storySlot(roster,roster.self)==scope[7];
    }
    private int[] pollOriginalHostObjectEventFrameLocked(int[] scope,boolean allowDequeue,boolean scoped){
        synchronized(lock){
            // Check the complete local source authority BEFORE the irreversible
            // FIFO pop, including negative age and exact compact roster.
            RoomStoryWire.Ticket ticket=originalGuestSourceTicketLocked();
            if(ticket==null){
                RoomStoryWire.Ticket identity=originalGuestSourceTicketLocked(false);
                return new int[]{identity==null||
                    (scoped&&!originalObjectPollScopeMatchesLocked(identity,scope))?-1:-2};
            }
            if(scoped&&!originalObjectPollScopeMatchesLocked(ticket,scope))return new int[]{-1};
            // A full native FIFO still needs source status, not another
            // irreversible Java pop. Do not advance the delivery watermark.
            if(!allowDequeue)return new int[]{0};
            // Match the attested ticket under the TLS lifecycle lock
            // before removing an event, not only after a FIFO pop.
            RoomObjectEventWire.Event evt=client.pollHostObjectEvent(ticket);
            if(!client.storyCommitted()||!ticket.same(client.storyTicket()))
                return new int[]{-1};
            if(evt==null)return new int[]{0};
            if(!evt.matches(ticket))return new int[]{-1};
            if(deliveredObjectTicket==null||!deliveredObjectTicket.same(ticket)||
               deliveredObjectEpisode!=lastSourceStage.originalEpisode){
                deliveredObjectSequence=0;
            }
            deliveredObjectTicket=ticket;
            deliveredObjectEpisode=lastSourceStage.originalEpisode;
            deliveredObjectSequence=evt.sequence;
            return RoomObjectEventWire.nativeFrame(evt);
        }
    }
    /** Authority recheck for a frame already delivered to the native FIFO.
     * No socket IO, queue consumption or native-write authorization is implied.
     * Returns false on abort, launch change, stale source or foreign thread. */
    public boolean isOriginalHostObjectScopeCurrentFromGameThread(
            int episode,int level,int stage,int epoch,int revision,long token,
            int slot,int participants,int sequence){
        synchronized(lock){
            RoomStoryWire.Ticket ticket=originalGuestSourceTicketLocked();
            if(ticket==null||deliveredObjectTicket==null||sequence<=0||
               sequence>deliveredObjectSequence||episode!=deliveredObjectEpisode||
               episode!=originalRunningReadyEpisode)return false;
            RoomWire.State roster=client.snapshot();
            return ticket!=null&&ticket.same(deliveredObjectTicket)&&
                ticket.same(originalRunningReadyTicket)&&ticket.mission==level&&
                ticket.stage==stage&&lastSourceStage.level==level&&lastSourceStage.stage==stage&&
                ticket.sceneEpoch==epoch&&ticket.rosterRevision==(revision&0xffffffffL)&&
                ticket.token==token&&ticket.participants==participants&&
                slot>=2&&slot<=4&&ticket.includes(slot)&&roster!=null&&
                RoomWire.storySlot(roster,roster.self)==slot&&
                roster.revision==ticket.rosterRevision&&
                java.security.MessageDigest.isEqual(roster.session,ticket.session());
        }
    }
    /** Only a verified ORIGINAL GUEST game thread can supply its own
     * descriptor table after observing the local stage, before READY.
     * The remote chunks cannot be used as the identity source. */
    public boolean bindOriginalObjectiveIdsFromGameThread(int localEpisode,
                                                           byte[][] independentIds){
        synchronized(lock){
            if(closed||!validStoryThread()||phase!=Phase.JOINED||
               client==null||!client.isRunning()||client.storyCommitted()||
               localEpisode<=retiredOriginalSceneEpisode||lastSourceStage==null||
               lastSourceStage.originalEpisode!=localEpisode||
               !originalSourceStageFreshLocked())return false;
            RoomStoryWire.Ticket t=client.storyTicket();
            if(t==null||t.mission!=lastSourceStage.level||
               t.stage!=lastSourceStage.stage||
               (originalRunningReadyTicket!=null&&
                originalRunningReadyTicket.same(t)))return false;
             return bindOriginalObjectiveIds(t,localEpisode,independentIds);
         }
     }
    // Caller holds lock and has verified the original stage and exact ticket.
    private boolean bindOriginalObjectiveIds(RoomStoryWire.Ticket ticket,int episode,
                                               byte[][] ids){
        if(originalObjectiveBindingTicket!=null&&originalObjectiveBindingTicket.same(ticket))
            return false;
        try{
            if(!client.bindObjectiveIds(ticket,ids))return false;
            originalObjectiveBindingTicket=ticket;
            originalObjectiveBindingEpisode=episode;
            return true;
        }catch(IOException rejected){return false;}
    }
    /** Production JNI: the host ticket captured before local records were
     * read cannot be replaced by a later COMMIT during JNI preparation. */
    public boolean publishScopedOriginalHostObjectiveSnapshotFromGameThread(
            int[] expected,int localEpisode,int level,int stage,long sequence,byte[] records,
            long sourceAtNs){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(localEpisode);
            if(t==null||t.mission!=level||t.stage!=stage||expected==null||
               !java.util.Arrays.equals(expected,originalHostPropTicketValues(t)))return false;
            // TLS rechecks this same immutable ticket under Server.lock.
            try{return host.offerOriginalObjectiveSnapshot(t,sequence,records,sourceAtNs);}
            catch(IOException rejected){return false;}
        }
    }
    /** Native ticket capture and final record rereads spend the same
     * sender budget as Java encoding and writer selection. */
    public boolean publishScopedOriginalHostObjectiveSnapshotFromGameThread(
            int[] expected,int localEpisode,int level,int stage,long sequence,byte[] records,
            long callbackAtNs,int sourceAgeMs){
        if(sourceAgeMs<0)return false;
        final long nativeAgeNs=sourceAgeMs*1000000L;
        final long budgetNs=RoomTls.Server.ObjectivePublication.QUEUE_TTL_NS;
        final long callbackAge=System.nanoTime()-callbackAtNs;
        if(nativeAgeNs>budgetNs||callbackAge<0||callbackAge>budgetNs-nativeAgeNs)return false;
        return publishScopedOriginalHostObjectiveSnapshotFromGameThread(expected,localEpisode,
            level,stage,sequence,records,callbackAtNs-nativeAgeNs);
    }
    /** Scoped fixture entry: production supplies its earlier source stamp. */
    public boolean publishScopedOriginalHostObjectiveSnapshotFromGameThread(
            int[] expected,int localEpisode,int level,int stage,long sequence,byte[] records){
        return publishScopedOriginalHostObjectiveSnapshotFromGameThread(expected,localEpisode,
            level,stage,sequence,records,System.nanoTime());
    }
    /** Generic source fixture adapter; production JNI uses the exact ticket
     * captured before reading the original objective table. */
    public boolean publishOriginalHostObjectiveSnapshotFromGameThread(
            int localEpisode,long sequence,byte[] records){
        synchronized(lock){
            if(localEpisode<=retiredOriginalSceneEpisode||
               System.nanoTime()-lastSourceStageAtNs<0)return false;
            RoomStoryWire.Ticket t=originalHostObjectTicketLocked(localEpisode);
            if(t==null)return false;
            try{return host.offerObjectiveSnapshot(t,sequence,records);}
            catch(IOException rejected){return false;}
        }
    }
    /** Value-only host completion, guarded again by local ORIGINAL source
     * identity and exact current TLS ticket. Never applies engine state. */
    public RoomObjectiveChunks.Snapshot readHostObjectivesFromGameThread(){
        synchronized(lock){
            RoomStoryWire.Ticket t=originalGuestSourceTicketLocked();
            if(t==null||originalObjectiveBindingTicket==null||
               !t.same(originalObjectiveBindingTicket)||
               originalRunningReadyEpisode!=originalObjectiveBindingEpisode)
                return null;
            RoomObjectiveChunks.Snapshot value=client.latestObjectiveSnapshot(t);
            return originalObjectiveCompletionCurrentLocked(t,value)?value:null;
        }
    }

    // Caller holds RoomSession.lock. Revalidate local authority first, then
    // the exact immutable TLS completion under its lifecycle lock. A newer
    // completion or expiration during selection must not return stale values.
    private boolean originalObjectiveCompletionCurrentLocked(
            RoomStoryWire.Ticket expected,RoomObjectiveChunks.Snapshot selected){
        return selected!=null&&expected!=null&&selected.ticket.same(expected)&&
            originalObjectiveBindingTicket!=null&&expected.same(originalObjectiveBindingTicket)&&
            originalRunningReadyEpisode==originalObjectiveBindingEpisode&&
            expected.same(originalGuestSourceTicketLocked())&&
            client.latestObjectiveSnapshot(expected)==selected;
    }

    /** Recheck a retained immutable completion immediately before consuming its
     * values. Exact current completion, ticket, local episode and fresh stage
     * witness are all required. This is value-only; it grants no native writes
     * and cannot authorize deferred use after this check returns. */
    public boolean isHostObjectiveSnapshotCurrentFromGameThread(
            int localEpisode,RoomObjectiveChunks.Snapshot retained){
        synchronized(lock){
            return retained!=null&&localEpisode>0&&
                localEpisode==originalObjectiveBindingEpisode&&
                originalObjectiveCompletionCurrentLocked(retained.ticket,retained);
        }
    }

    /** Exact signed launch scope for the original game-thread JNI bridge. */
    public RoomObjectiveChunks.Snapshot scopedHostObjectivesFromGameThread(
            int episode,int level,int stage,int epoch,int revision,
            long token,int slot,int participants){
        synchronized(lock){
            RoomObjectiveChunks.Snapshot value=readHostObjectivesFromGameThread();
            if(value==null||episode!=originalObjectiveBindingEpisode)return null;
            RoomStoryWire.Ticket ticket=value.ticket;
            RoomWire.State state=client.snapshot();
            return ticket.mission==level&&ticket.stage==stage&&ticket.sceneEpoch==epoch&&
                ticket.rosterRevision==(revision&0xffffffffL)&&ticket.token==token&&
                ticket.participants==participants&&slot>=2&&slot<=4&&ticket.includes(slot)&&
                state!=null&&RoomWire.storySlot(state,state.self)==slot&&
                isHostObjectiveSnapshotCurrentFromGameThread(episode,value)?value:null;
        }
    }

    /** Only a positive source-qualified original unload callback may retire
     * the exact host ticket matched to its source stage or local READY.
     * Network ABORT is not a game reset or a new PREPARE. */
    boolean retireOriginalHostUnloadFromGameThread(int episode,int level,int stage){
        synchronized(lock){
            if(closed||!validStoryThread()||phase!=Phase.HOSTING||host==null||
               !host.isRunning()||episode<=retiredOriginalSceneEpisode||
               lastSourceStage==null||lastSourceStage.originalEpisode!=episode||
               lastSourceStage.level!=level||lastSourceStage.stage!=stage)
                return false;
            final RoomStoryWire.Ticket ready=originalRunningReadyEpisode==episode?
                originalRunningReadyTicket:null;
            final RoomStoryWire.Ticket prepared=originalHostSourcePreparedEpisode==episode?
                originalHostSourcePreparedTicket:null;
            final boolean readyMatches=ready!=null&&ready.mission==level&&ready.stage==stage;
            final boolean preparedMatches=prepared!=null&&prepared.mission==level&&prepared.stage==stage;
            if(!readyMatches&&!preparedMatches)return false;
            // The positive unload can precede local READY. Only the exact
            // source-issued, source-matched START or attested ticket belongs here.
            // If the room already aborted it, retire the source anyway;
            // an unrelated live ticket must not be canceled or adopted.
            RoomStoryWire.Ticket current=host.storyTicket();
            if(current!=null&&!(readyMatches&&current.same(ready))&&
                !(preparedMatches&&current.same(prepared)))return false;
            if(current!=null&&!host.cancelStoryIfCurrent(current)&&host.storyTicket()!=null)
                return false;
            retiredOriginalSceneEpisode=episode;
            lobbyFirstStageAwaitingSource=null;
            originalHostSourcePreparedTicket=null;originalHostSourcePreparedEpisode=0;
            clearObservedStageRetryLocked();
            originalRunningReadyTicket=null;originalRunningReadyEpisode=0;
            lastSourceStageAtNs=0;lastEye=null;
            publishedEyeWorld=null;publishedEyeWorldAtNs=0;
            hostHumanPoses.resetForNewRoom();
            event("ORIGINAL_HOST_UNLOAD_STORY_RETIRED");
            return true;
        }
    }
    /** Role-neutral native callback; guest unload never cancels host story. */
    boolean retireOriginalSceneUnloadFromGameThread(int episode,int level,int stage){
        synchronized(lock){
            if(phase==Phase.HOSTING)
                return retireOriginalHostUnloadFromGameThread(episode,level,stage);
            if(closed||!validStoryThread()||phase!=Phase.JOINED||client==null||
               !client.isRunning()||episode<=retiredOriginalSceneEpisode||
               lastSourceStage==null||lastSourceStage.originalEpisode!=episode||
               lastSourceStage.level!=level||lastSourceStage.stage!=stage)return false;
            // Revoke only local engine authority. A later authenticated
            // PREPARE or the other guests' current story is not ours to cancel.
            if(originalRunningReadyTicket!=null&&originalRunningReadyEpisode==episode){
                client.discardPendingOriginalSource(originalRunningReadyTicket);
                client.revokeOriginalObjectSource(originalRunningReadyTicket);
            }
            if(originalObjectiveBindingTicket!=null&&originalObjectiveBindingEpisode==episode)
                client.revokeObjectiveSource(originalObjectiveBindingTicket);
            retiredOriginalSceneEpisode=episode;
            originalRunningReadyTicket=null;originalRunningReadyEpisode=0;
            originalObjectiveBindingTicket=null;originalObjectiveBindingEpisode=0;
            deliveredObjectTicket=null;deliveredObjectEpisode=deliveredObjectSequence=0;
            lastSourceStageAtNs=0;lastEye=null;
            event("ORIGINAL_GUEST_UNLOAD_LOCAL_SOURCE_RETIRED");
            return true;
        }
    }
    /** Explicit host lobby action, pending ticket only. Never a game reset.
     * The TLS owner rechecks the exact ticket and COMMIT under its lock. */
    public boolean cancelPendingStoryFromLobby(RoomStoryWire.Ticket expected){
        synchronized(lock){
            if(closed||phase!=Phase.HOSTING||host==null||!host.isRunning()||
               expected==null||!host.cancelPendingStoryIfCurrent(expected))return false;
            if(expected.same(lobbyFirstStageAwaitingSource))lobbyFirstStageAwaitingSource=null;
            clearObservedStageRetryLocked();
            if(originalHostSourcePreparedTicket!=null&&
               originalHostSourcePreparedTicket.same(expected)&&
               !(expected.mission==0&&expected.stage==1))
                withdrawnHostSourceTicket=expected;
            return true;
        }
    }
    // UI can only request the exact withdrawn source and roster. It
    // cannot call the native loader or publish PREPARE from its own thread.
    private RoomStoryWire.Ticket observedStageRetryTargetLocked(){
        RoomStoryWire.Ticket expected=withdrawnHostSourceTicket;
        long age=System.nanoTime()-lastSourceStageAtNs;
        if(closed||phase!=Phase.HOSTING||host==null||!host.isRunning()||
           host.storyTicket()!=null||expected==null||lastSourceStage==null||
           originalHostSourcePreparedTicket==null||
           !expected.same(originalHostSourcePreparedTicket)||
           originalHostSourcePreparedEpisode!=lastSourceStage.originalEpisode||
           originalHostSourcePreparedEpisode<=retiredOriginalSceneEpisode||
           expected.mission!=lastSourceStage.level||expected.stage!=lastSourceStage.stage||
           age<0||age>3000000000L)return null;
        try{
            RoomWire.State roster=host.snapshot();
            return roster.revision==expected.rosterRevision&&
                roster.players.size()==Integer.bitCount(expected.participants)&&
                java.security.MessageDigest.isEqual(roster.session,expected.session())?expected:null;
        }catch(IOException unavailable){return null;}
    }
    public RoomStoryWire.Ticket observedStageRetryTargetFromLobby(){
        synchronized(lock){
            return observedStageRetryRequested?null:observedStageRetryTargetLocked();
        }
    }
    public boolean requestObservedStageRetryFromLobby(RoomStoryWire.Ticket expected){
        synchronized(lock){
            RoomStoryWire.Ticket current=observedStageRetryTargetLocked();
            if(observedStageRetryRequested||expected==null||!expected.same(current))return false;
            observedStageRetryRequested=true;
            return true;
        }
    }
    /** Host scene unload/cancel invalidates its prepared ticket. */
    public boolean cancelStoryFromGameThread(){
        synchronized(lock){
            boolean canceled=validStoryThread()&&phase==Phase.HOSTING&&host!=null&&
                   host.cancelStory();
            if(canceled)lobbyFirstStageAwaitingSource=null;
            return canceled;
        }
    }
    // Local rendering exercise only. No roster, network ticket or pad input.
    private boolean previewEnabled;
    private int previewGeneration,previewTick,anchorX,anchorY,anchorZ,anchorYaw;
    private long previewStart,previewAt;
    private int previewEpisode,previewLevel,previewStage;
    private Thread previewThread;
    private int[] previewFrame;
    private static final long PREVIEW_DURATION_NS=60000000000L;
    // Caller holds lock. A recent final sample must not extend the sweep.
    // Waiting for the first controlled frame does not consume display time.
    private boolean previewActiveLocked(long now){
        if(previewEnabled&&previewFrame!=null){
            long elapsed=now-previewStart;
            if(elapsed<0||elapsed>=PREVIEW_DURATION_NS)stopPreview();
        }
        return previewEnabled;
    }
    boolean previewActive(){synchronized(lock){return previewActiveLocked(System.nanoTime());}}
    void stopPreview(){
        synchronized(lock){
            previewEnabled=false;previewThread=null;previewFrame=null;
        }
    }
    boolean startPreview(){
        synchronized(lock){
            if(closed||phase!=Phase.IDLE||previewActiveLocked(System.nanoTime())||
               previewGeneration==Integer.MAX_VALUE)return false;
            ++previewGeneration;previewTick=0;previewEnabled=true;
            return true;
        }
    }
    private void previewEye(int x,int y,int z,int yaw,int episode,int level,int stage,long at,boolean padShaped){
        if(episode<=0||level<0||level>7||stage<0||stage>15){
            if(previewThread!=null)stopPreview();
            return;
        }
        if(previewThread==null){
            previewThread=Thread.currentThread();
            previewEpisode=episode;previewLevel=level;previewStage=stage;
        }else if(previewThread!=Thread.currentThread()||previewEpisode!=episode||
                 previewLevel!=level||previewStage!=stage||at-previewAt<0){
            stopPreview();return;
        }
        previewAt=at;
        if(previewFrame==null){
            // Scripted camera updates can precede player control by minutes.
            // Neither the anchor nor the sixty-second sweep starts there.
            if(!padShaped)return;
            previewStart=at;
            anchorX=x;anchorY=y;anchorZ=z;anchorYaw=yaw;
        }else if(!padShaped||at-previewStart>=PREVIEW_DURATION_NS){
            stopPreview();return;
        }
        // Stay anchored in the world when the local player turns or walks.
        double angle=Math.toRadians(anchorYaw/100.0);
        // At +/-1 m the projected calves overlap at 3.5 m. Keep the
        // diagnostic sweep inside the split-leg silhouette envelope.
        double side=60*Math.sin((at-previewStart)*Math.PI/2000000000.0);
        int px=anchorX+(int)Math.round(350*Math.sin(angle)+side*Math.cos(angle));
        int pz=anchorZ+(int)Math.round(350*Math.cos(angle)-side*Math.sin(angle));
        previewFrame=new int[]{-1,episode,level,stage,previewGeneration,++previewTick,
            px,anchorY,pz,anchorYaw>=0?anchorYaw-18000:anchorYaw+18000};
    }
    int[] rendererFrameFromGameThread(){
        synchronized(lock){
            if(phase==Phase.IDLE&&previewEnabled){
                long now=System.nanoTime();
                if(!previewActiveLocked(now))return new int[0];
                long age=now-previewAt;
                if(previewFrame==null||previewThread!=Thread.currentThread()||
                   age<0||age>350000000L)return new int[0];
                return previewFrame.clone();
            }
        }
        return namedOtherHumanPresentationFromGameThread();
    }
    private Phase phase=Phase.IDLE;
    private String description="",fingerprint="";
    private RoomTls.Server host;
    private RoomDiscovery.Host announcer;
    private RoomTls.Client client;
    private RoomSession(){}
    public static RoomSession create(){return new RoomSession();}
    private static void closeQuietly(AutoCloseable resource){
        if(resource!=null)try{resource.close();}catch(Exception ignored){}
    }
    private long begin() {
        RoomTls.Server oldHost;
        RoomDiscovery.Host oldAnnouncer;
        RoomTls.Client oldClient;
        long token;
        synchronized(lock) {
            if(closed)throw new IllegalStateException("RoomSession was destroyed");
            token=++generation;
            stopPreview();
            storyGameThread=null;lastEye=null;
            hostHumanPoses.resetForNewRoom();
            localEyeTransportSeq=0;hostEyeWorldTick=0;hostNpcTick=0;eyeBridgeErrorLogged=false;remoteOriginalFeetLogged=false;
            localPadTransportTicket=null;localPadTransportSequence=0;
            publishedEyeWorld=null;publishedEyeWorldAtNs=0;
            lastStageResourceFolder=-1;lastStageResourceObservedAt=0;
            lastSourceStage=null;lastSourceStageAtNs=0;
            sourceStagePrepare.reset();
            lobbyFirstStageAwaitingSource=null;
            originalHostSourcePreparedTicket=null;originalHostSourcePreparedEpisode=0;
            clearObservedStageRetryLocked();
            originalGuestFrontendThread=null;
            originalRunningReadyTicket=null;originalRunningReadyEpisode=0;
            retiredOriginalSceneEpisode=0;
            originalObjectiveBindingTicket=null;originalObjectiveBindingEpisode=0;
            oldHost=host;oldClient=client;oldAnnouncer=announcer;
            host=null;client=null;announcer=null;phase=Phase.CONNECTING;
            description="Connecting";fingerprint="";
        }
        closeQuietly(oldAnnouncer);closeQuietly(oldClient);closeQuietly(oldHost);
        event("SESSION_CONNECTING");
        return token;
    }
    private boolean current(long token) {
        synchronized(lock){return !closed && generation==token;}
    }
    private void failure(long token, Exception cause) {
        String message="Could not establish room";
        if(cause instanceof RoomTls.Rejected) {
            int reason=((RoomTls.Rejected)cause).reason;
            message=reason==2?"Incompatible game version":
                    reason==3?"Room is full":
                    reason==RoomWire.REJECT_ACTIVE_STORY?"Mission in progress; join between missions":
                    reason==5?"Too many failed attempts":"Room rejected";
        } else if(cause instanceof SSLHandshakeException) {
            message="Automatic connection failed; check that both phones use the same game build";
        } else if(cause instanceof GeneralSecurityException) {
            message="Could not prepare the automatic connection";
        } else if(cause instanceof SocketTimeoutException) {
            message="Network timeout: check Wi-Fi and access-point isolation";
        } else if(cause instanceof ConnectException) {
            message="Host unreachable: check Wi-Fi or VPN peer connectivity";
        } else if(cause instanceof UnknownHostException) {
            message="Invalid or unreachable host address";
        } else if(cause instanceof IOException) {
            message="Network connection closed or unavailable";
        }
        boolean published=false;
        synchronized(lock) {
            if(!closed && generation==token) {
                phase=Phase.ERROR;description=message;fingerprint="";published=true;
            }
        }
        if(published)event("ERROR_"+cause.getClass().getSimpleName()
            .replaceAll("[^A-Za-z0-9]","").toUpperCase(java.util.Locale.ROOT));
    }
    private void submit(Runnable action,long token){
        try{work.execute(action);}
        catch(java.util.concurrent.RejectedExecutionException e){failure(token,e);}
    }
    public void startHost(IdentitySource identity,InetAddress bind,int port,
                          String displayName,String roomName) {
        if(identity==null||bind==null)throw new IllegalArgumentException("Missing host settings");
        long token=begin();
        submit(()->{
            RoomTls.Server candidate=null;
            RoomDiscovery.Host broadcast=null;
            try {
                if(!current(token))return;
                // Port 0 is reserved for localhost-only isolated instrumentation.
                if(port>65535 || (port<1024 && !(port==0 && bind.isLoopbackAddress())))
                    throw new IOException("Invalid listener port");
                HostIdentity key=identity.load();
                if(!current(token))return;
                candidate=RoomTls.Server.start(key.tls,bind,port,displayName,roomName);
                candidate.setSafeEventSink(this::event);
                boolean discoverable=true;
                if(!bind.isLoopbackAddress()&&port!=0){
                    try{broadcast=RoomDiscovery.Host.start(candidate,bind,RoomDiscovery.PORT,key.fingerprint);}
                    catch(IOException unavailable){discoverable=false;}
                }
                boolean owned;
                synchronized(lock){
                    owned=!closed&&generation==token;
                    if(owned) {
                        host=candidate;announcer=broadcast;phase=Phase.HOSTING;
                        description=discoverable?"Hosting":"Hosting (LAN discovery unavailable)";
                        StringBuilder hex=new StringBuilder(64);
                        for(byte b:key.fingerprint)hex.append(String.format(java.util.Locale.ROOT,"%02X",b&255));
                        fingerprint=hex.toString();
                    }
                }
                if(!owned){closeQuietly(broadcast);closeQuietly(candidate);}
                else event(discoverable?"HOST_DISCOVERY_READY":"HOST_DISCOVERY_DISABLED");
            } catch(Exception e) {
                closeQuietly(broadcast);closeQuietly(candidate);
                failure(token,e);
            }
        },token);
    }
    public void join(String ipv4Port,String hostFingerprint,String displayName) {
        long token=begin();
        submit(()->{
            RoomTls.Client candidate=null;
            try {
                if(!current(token))return;
                if(hostFingerprint==null)candidate=RoomDirect.joinAutomatic(ipv4Port,displayName,()->!current(token));
                else {
                    RoomDirect.Endpoint endpoint=RoomDirect.parse(ipv4Port);
                    candidate=RoomTls.Client.connect(RoomTls.pinnedContext(RoomDirect.fingerprint(hostFingerprint)),endpoint.address,endpoint.port,displayName,()->!current(token));
                }
                // Always-on small safe codes, including after dismissing room UI.
                candidate.setSafeEventSink(this::event);
                boolean owned;
                synchronized(lock){
                    owned=!closed&&generation==token;
                    if(owned) {
                        client=candidate;phase=Phase.JOINED;description="Joined";
                    }
                }
                if(!owned)closeQuietly(candidate);
                else event("JOIN_CONNECTED");
            } catch(Exception e) {
                closeQuietly(candidate);
                failure(token,e);
            }
        },token);
    }
    public void joinAutomatic(String target,String name){join(target,null,name);}
    /** An immutable-by-copy view; no socket or peer pointer reaches UI/game code. */
    public Status snapshot(){
        synchronized(lock) {
            RoomWire.State roster=null;
            int port=0;
            if(host!=null) {
                port=host.port();
                try{roster=host.snapshot();}
                catch(IOException e){return new Status(Phase.ERROR,"Room unavailable","",0,null);}
            } else if(client!=null) {
                roster=client.snapshot();
                if(!client.isRunning()||roster==null)
                    return new Status(Phase.ERROR,"Disconnected","",0,null);
            }
            return new Status(phase,description,fingerprint,port,roster);
        }
    }
    public void stop(){
        RoomTls.Server oldHost;
        RoomDiscovery.Host oldAnnouncer;
        RoomTls.Client oldClient;
        synchronized(lock){
            ++generation;storyGameThread=null;lastEye=null;
            stopPreview();
            localEyeTransportSeq=0;hostEyeWorldTick=0;hostNpcTick=0;eyeBridgeErrorLogged=false;remoteOriginalFeetLogged=false;
            localPadTransportTicket=null;localPadTransportSequence=0;
            publishedEyeWorld=null;publishedEyeWorldAtNs=0;
            lastStageResourceFolder=-1;lastStageResourceObservedAt=0;
            lastSourceStage=null;lastSourceStageAtNs=0;
            sourceStagePrepare.reset();
            lobbyFirstStageAwaitingSource=null;
            originalHostSourcePreparedTicket=null;originalHostSourcePreparedEpisode=0;
            clearObservedStageRetryLocked();
            originalGuestFrontendThread=null;
            originalRunningReadyTicket=null;originalRunningReadyEpisode=0;
            retiredOriginalSceneEpisode=0;
            originalObjectiveBindingTicket=null;originalObjectiveBindingEpisode=0;
            oldHost=host;oldClient=client;oldAnnouncer=announcer;
            host=null;client=null;announcer=null;phase=Phase.IDLE;description="";fingerprint="";
        }
        closeQuietly(oldAnnouncer);closeQuietly(oldClient);closeQuietly(oldHost);
        event("SESSION_STOPPED");
    }
    @Override public void close(){
        synchronized(lock){if(closed)return;closed=true;}
        stop();
        work.shutdownNow();
    }
}
