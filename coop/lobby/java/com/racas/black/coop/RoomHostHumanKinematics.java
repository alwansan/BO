// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.function.LongSupplier;

/**
 * HOST-ONLY authoritative VALUES for up to three remote human placeholders.
 *
 * Inputs and actual original player feet arrive from authenticated TLS sockets.
 * Guest source coordinates never become host positions directly: the host
 * validates story scope, compact player slot, sequence and movement speed.
 * Host positions begin at the original host's source-verified player feet,
 * then bounded input is reconciled toward the guests' real original feet.
 *
 * Not a game ENGINE actor, physics/collision, real bot renderer, AI, health,
 * shot/hit authority or mission synchronizer. Real actor creation follows.
 */
final class RoomHostHumanKinematics {
    static final int MAX_CM=20000000, MAX_STEP_CM=30;
    static final int WALK_CM_S=300;
    private static final int OFFSET_CM=75;

    private static final class Slot {
        int x,y,z,yaw,flags,sequence;
        long lastSourceReceivedAtNs,lastInputReceivedAtMs;
        double previewRemainderX,previewRemainderZ;
        int lastSourceSeq;
        boolean sourceActive;
    }
    // Before the first verified host feet, retain only the latest fresh
    // authenticated input per guest. This is not an additional TLS queue
    // or a native actor command; it is a bounded visual preview handoff.
    private static final class StagedInput {
        final RoomHumanInputWire.Input value;
        final long receivedAtMs;
        StagedInput(RoomHumanInputWire.Input value,long receivedAtMs){
            this.value=value;this.receivedAtMs=receivedAtMs;
        }
    }
    private final Slot[] slots=new Slot[5];
    private final StagedInput[] stagedInputs=new StagedInput[5];
    private RoomStoryWire.Ticket ticket;
    private Thread owner;
    private boolean seeded;

    // RoomSession is the sole owner. Called under its own lock on room reset.
    void resetForNewRoom(){
        ticket=null;owner=null;seeded=false;
        for(int i=0;i<slots.length;i++){
            slots[i]=null;stagedInputs[i]=null;
        }
    }
    private boolean sameOwner(){return owner!=null&&Thread.currentThread()==owner;}
    private boolean scope(RoomStoryWire.Ticket proposed){
        return ticket!=null&&proposed!=null&&ticket.same(proposed);
    }
    private static boolean safe(int c){return c>=-MAX_CM&&c<=MAX_CM;}
    private static int boundPreviewAxis(long proposed){
        return (int)Math.max(-MAX_CM,Math.min(MAX_CM,proposed));
    }
    private static double boundPreviewRemainder(long proposed,int bounded,double remainder){
        // Drop blocked displacement, including outward fractional debt.
        // It must never delay or accelerate the next inward movement.
        if(proposed!=bounded||(bounded==MAX_CM&&remainder>0)||
           (bounded== -MAX_CM&&remainder<0))return 0.0;
        return remainder;
    }

    /**
     * Only called for the original validated first-person local player
     * inside an already COMMITTED host story; not a scene-loaded attestation.
     */
    boolean observeHostSourceFeet(RoomStoryWire.Ticket source,int x,int y,int z){
        if(source==null||!safe(x)||!safe(y)||!safe(z)||!source.includes(1))
            return false;
        if(owner!=null&&!sameOwner())return false;
        if(!scope(source)){
            resetForNewRoom();
            owner=Thread.currentThread();
            ticket=source;
        }
        if(!seeded){
            // Preserve the ordinary +X layout unless the highest occupied
            // guest slot would exceed the representable coordinate range.
            // Then seed the whole roster inward, retaining slot spacing.
            // This is a numerical bound, not original map/collision geometry.
            int lastGuest=4;
            while(lastGuest>1&&!ticket.includes(lastGuest))--lastGuest;
            final int direction=(long)x+(long)(lastGuest-1)*OFFSET_CM>MAX_CM?-1:1;
            for(int id=2;id<=4;id++){
                if(!ticket.includes(id))continue;
                long proposedX=(long)x+(long)direction*(id-1)*OFFSET_CM;
                if(proposedX>MAX_CM||proposedX< -MAX_CM){
                    resetForNewRoom();return false;
                }
                Slot p=new Slot();
                p.x=(int)proposedX;p.y=y;p.z=z;
                slots[id]=p;
            }
            seeded=true;
        }
        return true;
    }
    // Production caller has independently verified the exact current HOST
    // original source and the authenticated peer/committed ticket. Native
    // drain may precede the first eye/feet observation for that ticket.
    boolean acceptOrStageAuthenticated(RoomStoryWire.Ticket source,int peer,
            RoomHumanInputWire.Input input,long nowNs,long receivedAtMs){
        if((owner!=null&&!sameOwner())||source==null||!source.includes(1)||
           peer<2||peer>4||!source.includes(peer)||input==null||
           !input.matches(source)||nowNs<=0||
           RoomTls.remainingInputFreshMs(receivedAtMs,nowNs/1_000_000L)<0)return false;
        if(seeded&&scope(source))
            return acceptAuthenticated(source,peer,input,nowNs,receivedAtMs);
        if(!scope(source)){
            resetForNewRoom();
            owner=Thread.currentThread();ticket=source;
        }
        final StagedInput old=stagedInputs[peer];
        if(old!=null&&(input.sequence<=old.value.sequence||
                       receivedAtMs<old.receivedAtMs))return false;
        stagedInputs[peer]=new StagedInput(input,receivedAtMs);
        return true;
    }
    // First eligible host feet must have seeded positions. Reuse the
    // ordinary acceptance path and original receipt timestamp; never
    // renew expired input or replay a staged press after a newer release.
    // Apply after any current original guest feet so pad-only preview
    // cannot replace a source-owned pose or heading.
    // Fixed clock for deterministic value fixtures.
    void applyStagedAuthenticated(RoomStoryWire.Ticket current,long nowNs){
        if(nowNs<=0)return;
        applyStagedAuthenticated(current,()->nowNs);
    }
    void applyStagedAuthenticated(RoomStoryWire.Ticket current,LongSupplier clock){
        if(!sameOwner()||!seeded||!scope(current)||clock==null)return;
        for(int id=2;id<=4;id++){
            final StagedInput sample=stagedInputs[id];
            stagedInputs[id]=null;
            // Time spent handling an earlier peer cannot renew the
            // receipt budget of a later peer. Retain original receipt
            // for the preview step; consume the staged value only once.
            if(sample!=null)
                acceptAuthenticated(current,id,sample.value,clock.getAsLong(),sample.receivedAtMs);
        }
    }
    /**
     * Must only receive RoomTls.Server.TrustedInput.peerId, not an ID in any
     * guest payload. Caller must have verified bound original BLACK thread
     * and host's current committed ticket. No value affects game RAM.
     */
    boolean acceptAuthenticated(RoomStoryWire.Ticket source,int peer,
                                RoomHumanInputWire.Input input,long nowNs,long receivedAtMs){
        if(!sameOwner()||!seeded||!scope(source)||peer<2||peer>4||
           !ticket.includes(peer)||input==null||!input.matches(ticket)||
           nowNs<=0)return false;
        Slot p=slots[peer];
        if(p==null||input.sequence<=p.sequence||
           RoomTls.remainingInputFreshMs(receivedAtMs,nowNs/1_000_000L)<0)
            return false;
        // A delayed game-thread drain must not inflate a speculative pad
        // step, or shrink another peer's step. Use the same host monotonic
        // receipt domain as the TLS freshness guard, never the guest clock.
        if(p.sequence>0&&receivedAtMs<p.lastInputReceivedAtMs)return false;
        long dtMs=p.sequence==0?25L:receivedAtMs-p.lastInputReceivedAtMs;
        if(dtMs<0)return false;
        // Same-millisecond samples may still update intent with zero step.
        // Network stalls cannot create teleports or accelerated catch-up.
        dtMs=Math.min(50L,dtMs);
        double step=((double)WALK_CM_S*dtMs)/1000.0;
        final double dx=input.moveX/1000.0, dz=input.moveY/1000.0;
        final double norm=Math.max(1.0,Math.sqrt(dx*dx+dz*dz));
        // Carry only sub-centimeter rounding error per slot. At 40Hz,
        // 7.5cm steps must not accumulate as +8cm or -7cm indefinitely.
        // The authoritative source pose never consumes preview remainder.
        final double previewX=dx/norm*step+(p.sourceActive?0.0:p.previewRemainderX);
        final double previewZ=dz/norm*step+(p.sourceActive?0.0:p.previewRemainderZ);
        int vx=(int)Math.round(previewX), vz=(int)Math.round(previewZ);
        if(vx>MAX_STEP_CM||vx< -MAX_STEP_CM||vz>MAX_STEP_CM||vz< -MAX_STEP_CM)
            return false;
        long nx=(long)p.x+vx,nz=(long)p.z+vz;
        // Numerical bounds limit preview geometry per axis, never a
        // valid authenticated input's independent button intent or release.
        // They do not represent original map walls or actor physics.
        // Once an original pose has arrived, the sampled position AND
        // forward heading remain authoritative for visual values. Pad
        // intent (even a newer sequence or missing-yaw neutral fallback)
        // must not replace that pose with another trajectory or heading.
        if(!p.sourceActive){
            p.x=boundPreviewAxis(nx);p.z=boundPreviewAxis(nz);p.yaw=input.yaw;
            p.previewRemainderX=boundPreviewRemainder(nx,p.x,previewX-vx);
            p.previewRemainderZ=boundPreviewRemainder(nz,p.z,previewZ-vz);
        }
        // These buttons are value-only; fire/jump must never directly invoke
        // original weapon physics, NPC AI or quest state.
        p.flags=(input.fire?1:0)|(input.jump?2:0);
        p.sequence=input.sequence;
        p.lastInputReceivedAtMs=receivedAtMs;
        return true;
    }
    /**
     * Reconcile the original game's guest feet into HOST-owned visual values.
     * Never copy unbounded guest coordinates into the canonical world:
     * speed-limit in 3D; no teleport, engine actor or physics write.
     */
    boolean reconcileOriginalGuestFeet(RoomStoryWire.Ticket current,int slot,
          RoomCameraEyeWire.Eye sample,long receivedAtNs,long nowNs){
        if(!sameOwner()||!seeded||!scope(current)||
           slot<2||slot>4||!ticket.includes(slot)||sample==null||
           !sample.matches(ticket)||
           !RoomTls.cameraReceiptFresh(receivedAtNs,nowNs))return false;
        Slot p=slots[slot];
        if(p==null||sample.sequence<=p.lastSourceSeq||
           (p.lastSourceReceivedAtNs!=0&&receivedAtNs<=p.lastSourceReceivedAtNs))return false;
        // The speed budget belongs to successive accepted source receipts.
        // Delayed/conflated game-thread polls must not inflate or shrink it.
        final long deltaNs=p.lastSourceReceivedAtNs==0?100000000L:
            Math.min(300000000L,receivedAtNs-p.lastSourceReceivedAtNs);
        final double maxStep=12.0+600.0*(double)deltaNs/1000000000.0;
        final long dx=(long)sample.bodyXcm-p.x;
        final long dy=(long)sample.bodyYcm-p.y;
        final long dz=(long)sample.bodyZcm-p.z;
        final double distance=Math.sqrt((double)dx*dx+(double)dy*dy+
                                        (double)dz*dz);
        final double ratio=distance>maxStep?maxStep/distance:1.0;
        final double stepX=dx*ratio,stepY=dy*ratio,stepZ=dz*ratio;
        long moveX=Math.round(stepX),moveY=Math.round(stepY),moveZ=Math.round(stepZ);
        // Independent rounding can put the integer displacement outside
        // the same 3D speed sphere (for example 42 cm on each axis at a
        // 72 cm budget). Fall back to symmetric truncation toward zero
        // only in that case; never enlarge the receipt-based allowance.
        if((double)moveX*moveX+(double)moveY*moveY+(double)moveZ*moveZ>maxStep*maxStep){
            moveX=(long)stepX;moveY=(long)stepY;moveZ=(long)stepZ;
        }
        final long nx=(long)p.x+moveX;
        final long ny=(long)p.y+moveY;
        final long nz=(long)p.z+moveZ;
        if(nx< -MAX_CM||nx>MAX_CM||ny< -MAX_CM||ny>MAX_CM||
           nz< -MAX_CM||nz>MAX_CM)return false;
        p.x=(int)nx;p.y=(int)ny;p.z=(int)nz;
        p.yaw=sample.yawCentiDeg;
        p.lastSourceSeq=sample.sequence;p.lastSourceReceivedAtNs=receivedAtNs;
        p.sourceActive=true;
        return true;
    }
    List<RoomWorldSnapshotWire.Avatar> remotePoses(RoomStoryWire.Ticket current,long nowMs)
        throws IOException {
        return remotePosesAtNs(current,nowMs*1_000_000L);
    }
    List<RoomWorldSnapshotWire.Avatar> remotePosesAtNs(RoomStoryWire.Ticket current,long nowNs)
        throws IOException {
        final long nowMs=nowNs/1_000_000L;
        if(!sameOwner()||!seeded||!scope(current))
            return java.util.Collections.emptyList();
        List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>(3);
        for(int id=2;id<=4;id++){
            Slot p=slots[id];
            if(p!=null){
                // Retain the last pose and heading, but do not republish stale
                // momentary controls with a new host world tick. Drain time and
                // subsequent eye/feet observations cannot refresh input age.
                final boolean fresh=p.sequence>0&&nowMs>=p.lastInputReceivedAtMs&&
                    nowMs-p.lastInputReceivedAtMs<=RoomTls.INPUT_FRESH_MS;
                avatars.add(new RoomWorldSnapshotWire.Avatar(
                    id,p.x,p.y,p.z,p.yaw,fresh?p.flags:0,
                    p.sourceActive&&nowNs>=p.lastSourceReceivedAtNs&&
                    nowNs-p.lastSourceReceivedAtNs<=300000000L));
            }
        }
        return avatars;
    }
}
