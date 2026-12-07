package com.racas.black.coop;

import java.io.IOException;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;

/** Synthetic, value-only host-side stand-ins, NEVER rendered game bots. */
public final class RoomHostHumanKinematicsTest {
    static void ok(boolean b){if(!b)throw new AssertionError("host human preview");}
    static RoomStoryWire.Ticket ticket(int epoch,long token,int mask)throws IOException{
        byte[] session=new byte[16];
        Arrays.fill(session,(byte)8);
        return new RoomStoryWire.Ticket(session,token,13,0,0,epoch,mask);
    }
    static RoomHumanInputWire.Input input(RoomStoryWire.Ticket t,int seq,int x,int y,
                                          int yaw,boolean fire,boolean jump)throws IOException{
        return new RoomHumanInputWire.Input(t,seq,x,y,yaw,fire,jump);
    }
    static RoomWorldSnapshotWire.Avatar find(List<RoomWorldSnapshotWire.Avatar> all,int id){
        for(RoomWorldSnapshotWire.Avatar a:all)if(a.playerId==id)return a;
        throw new AssertionError("Missing human "+id);
    }
    // Explicit host monotonic times make the receive-age boundary deterministic.
    static void transientControlsExpire()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        ok(host.acceptAuthenticated(t,2,input(t,1,1000,0,9000,true,false),
            1200000000L,1000L));
        ok(host.acceptAuthenticated(t,3,input(t,1,0,1000,-9000,false,true),
            1240000000L,1240L));
        ok(host.acceptAuthenticated(t,4,input(t,1,-1000,0,4500,true,true),
            1250000000L,1250L));
        RoomWorldSnapshotWire.Avatar last=find(host.remotePoses(t,1250L),2);
        ok(last.flags==1);
        List<RoomWorldSnapshotWire.Avatar> later=host.remotePoses(t,1251L);
        RoomWorldSnapshotWire.Avatar expired=find(later,2);
        ok(later.size()==3&&expired.flags==0&&find(later,3).flags==2&&
            find(later,4).flags==3);
        ok(expired.xCm==last.xCm&&expired.yCm==last.yCm&&
            expired.zCm==last.zCm&&expired.yawCentiDeg==last.yawCentiDeg);
        ok(!host.acceptAuthenticated(t,2,input(t,1,0,0,0,true,true),
            1252000000L,1252L));
        ok(host.observeHostSourceFeet(t,5000,6000,7000));
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,last.xCm+50,last.yCm,last.zCm,0),
            1253000000L,1253000000L));
        ok(find(host.remotePoses(t,1253L),2).flags==0);
        ok(host.acceptAuthenticated(t,2,input(t,2,0,0,-4500,false,true),
            1254000000L,1254L));
        ok(find(host.remotePoses(t,1254L),2).flags==2);
        ok(find(host.remotePoses(t,1490L),3).flags==2);
        later=host.remotePoses(t,1491L);
        ok(find(later,2).flags==2&&find(later,3).flags==0&&find(later,4).flags==3);
        ok(find(host.remotePoses(t,1501L),4).flags==0);
        ok(find(host.remotePoses(t,1505L),2).flags==0);
        RoomStoryWire.Ticket next=ticket(2,2,15);
        ok(host.observeHostSourceFeet(next,100,200,300));
        for(RoomWorldSnapshotWire.Avatar p:host.remotePoses(next,1506L))ok(p.flags==0);
        System.out.println("HOST_TRANSIENT_CONTROLS_RECEIVE_AGE_PASS: per-slot expiry at publication; original receipt clock; pose retained; synthetic values only");
    }
    static void sourceHeadingOwnsPose()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        for(int id=2;id<=4;id++){
            ok(host.acceptAuthenticated(t,id,input(t,1,0,0,1000*id,false,false),
                100000000L,100L));
            ok(find(host.remotePoses(t,100L),id).yawCentiDeg==1000*id);
            int x=find(host.remotePoses(t,100L),id).xCm;
            int yaw=id==2?18000:id==3?-9000:4500;
            ok(host.reconcileOriginalGuestFeet(t,id,new RoomCameraEyeWire.Eye(
                t,1,0,0,0,x,2000,3000,yaw),200000000L,200000000L));
            ok(find(host.remotePoses(t,200L),id).yawCentiDeg==yaw);
            ok(host.acceptAuthenticated(t,id,input(t,2,1000,0,0,true,false),
                225000000L,225L));
            RoomWorldSnapshotWire.Avatar pose=find(host.remotePoses(t,225L),id);
            ok(pose.yawCentiDeg==yaw&&pose.xCm==x&&pose.flags==1);
            ok(!host.reconcileOriginalGuestFeet(t,id,new RoomCameraEyeWire.Eye(
                t,1,0,0,0,x,2000,3000,0),250000000L,250000000L));
            ok(find(host.remotePoses(t,250L),id).yawCentiDeg==yaw);
        }
        // An original turn without a body step changes only that slot.
        int x=find(host.remotePoses(t,300L),2).xCm;
        ok(host.reconcileOriginalGuestFeet(t,2,new RoomCameraEyeWire.Eye(
            t,2,0,0,0,x,2000,3000,-17900),300000000L,300000000L));
        ok(find(host.remotePoses(t,300L),2).yawCentiDeg==-17900);
        ok(find(host.remotePoses(t,300L),3).yawCentiDeg==-9000);
        ok(find(host.remotePoses(t,300L),4).yawCentiDeg==4500);
        RoomStoryWire.Ticket next=ticket(2,2,15);
        ok(host.observeHostSourceFeet(next,1000,2000,3000));
        ok(host.acceptAuthenticated(next,2,input(next,1,0,0,6000,false,false),
            400000000L,400L));
        ok(find(host.remotePoses(next,400L),2).yawCentiDeg==6000);
        System.out.println("HOST_ORIGINAL_POSE_HEADING_PASS: source yaw owns visual heading after feet; independent slots and replay guard; SYNTHETIC SOURCE ONLY");
    }
    // A stalled game thread must not give a recently received pair a larger
    // movement budget. These times are the source receipts, not poll times.
    static void sourceReceiptControlsReconciliation()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        final long first=1000000000L;
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,1075,2000,3000,0),first,first));
        ok(host.reconcileOriginalGuestFeet(t,3,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,1150,2000,3000,0),first,first));
        // Slot 2's receipts are 20ms apart: 12 + 600 * .020 = 24 cm.
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,2,0,0,0,2075,2000,3000,0),first+20000000L,first+20000000L));
        // Slot 3's independently received pair is 200ms apart: 132 cm.
        ok(host.reconcileOriginalGuestFeet(t,3,
            new RoomCameraEyeWire.Eye(t,2,0,0,0,2150,2000,3000,0),first+200000000L,first+200000000L));
        List<RoomWorldSnapshotWire.Avatar> after=host.remotePoses(t,2000L);
        ok(find(after,2).xCm==1099&&find(after,3).xCm==1282&&
           find(after,4).xCm==1225);
        ok(!host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,2,0,0,0,2075,2000,3000,0),first+300000000L,first+300000000L));
        ok(!host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,3,0,0,0,2075,2000,3000,0),first+10000000L,first+10000000L));
        ok(find(host.remotePoses(t,2000L),2).xCm==1099);
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,3,0,0,0,2075,2000,3000,0),first+220000000L,first+220000000L));
        ok(find(host.remotePoses(t,2000L),2).xCm==1231);
        System.out.println("HOST_ORIGINAL_FEET_RECEIVE_CLOCK_PASS: independent receipt intervals, replay/rollback rejection, unchanged clamp; synthetic values only");
    }
    // Quantization of a 3D clamped original pose cannot spend more than
    // the actual receipt interval allows. Test all signs and multiple
    // independent intervals, not just an axis-aligned positive step.
    static void sourceDiagonalStepBudget()throws Exception{
        for(int sx:new int[]{-1,1})for(int sy:new int[]{-1,1})for(int sz:new int[]{-1,1}){
            RoomStoryWire.Ticket t=ticket(1,1,15);
            RoomHostHumanKinematics host=new RoomHostHumanKinematics();
            ok(host.observeHostSourceFeet(t,1000,2000,3000));
            final long first=1000000000L;
            RoomWorldSnapshotWire.Avatar before=find(host.remotePosesAtNs(t,first),2);
            final int tx=before.xCm+sx*1000,ty=before.yCm+sy*1000,tz=before.zCm+sz*1000;
            ok(host.acceptAuthenticated(t,3,input(t,1,1000,0,9000,true,false),first,1000L));
            for(int seq=1;seq<=3;seq++){
                final long now=seq==1?first:seq==2?first+20000000L:first+320000000L;
                final int budget=seq==1?72:seq==2?24:192;
                ok(host.reconcileOriginalGuestFeet(t,2,new RoomCameraEyeWire.Eye(
                    t,seq,0,0,0,tx,ty,tz,-9000),now,now));
                RoomWorldSnapshotWire.Avatar after=find(host.remotePosesAtNs(t,now),2);
                long dx=(long)after.xCm-before.xCm,dy=(long)after.yCm-before.yCm,
                     dz=(long)after.zCm-before.zCm;
                ok(dx*sx>0&&dy*sy>0&&dz*sz>0&&dx*dx+dy*dy+dz*dz<=(long)budget*budget);
                ok(Math.abs(dx)==(seq==1?41:seq==2?13:110)&&
                   Math.abs(dx)==Math.abs(dy)&&Math.abs(dx)==Math.abs(dz));
                ok(after.recentOriginalPose&&after.yawCentiDeg==-9000);
                ok(find(host.remotePosesAtNs(t,now),3).xCm==1158&&
                   find(host.remotePosesAtNs(t,now),4).xCm==1225);
                before=after;
            }
            // Unclamped integer differences are still applied exactly.
            long now=first+340000000L;
            ok(host.reconcileOriginalGuestFeet(t,2,new RoomCameraEyeWire.Eye(
                t,4,0,0,0,before.xCm-sx,before.yCm+2*sy,before.zCm-3*sz,4500),now,now));
            RoomWorldSnapshotWire.Avatar after=find(host.remotePosesAtNs(t,now),2);
            ok(after.xCm==before.xCm-sx&&after.yCm==before.yCm+2*sy&&
               after.zCm==before.zCm-3*sz&&after.yawCentiDeg==4500);
        }
        System.out.println("HOST_ORIGINAL_FEET_INTEGER_STEP_BUDGET_PASS eight octants, 72/24/192cm receipt budgets, exact short steps and independent slots; synthetic only");
    }
    // A detached trusted-eye selection can expire before its game-thread
    // use. Refuse it before changing pose, heading or source sequence.
    static void rejectExpiredReconciliation()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        final long first=1000000000L,limit=300000000L;
        RoomCameraEyeWire.Eye source=new RoomCameraEyeWire.Eye(
            t,1,0,0,0,1175,2000,3000,9000);
        ok(!host.reconcileOriginalGuestFeet(t,2,source,first,first+limit+1));
        ok(!host.reconcileOriginalGuestFeet(t,2,source,first,first-1));
        ok(!host.reconcileOriginalGuestFeet(t,2,source,0,first));
        RoomWorldSnapshotWire.Avatar p=find(host.remotePosesAtNs(t,first+limit+1),2);
        ok(p.xCm==1075&&p.yawCentiDeg==0&&!p.recentOriginalPose);
        // The rejected first sample did not consume its sequence, or turn
        // the pad-only preview into a source-owned pose.
        ok(host.acceptAuthenticated(t,2,input(t,1,1000,0,1234,true,false),first,1000));
        ok(find(host.remotePosesAtNs(t,first),2).xCm==1083);
        ok(host.reconcileOriginalGuestFeet(t,2,source,first,first+limit));
        p=find(host.remotePosesAtNs(t,first+limit),2);
        ok(p.xCm==1155&&p.yawCentiDeg==9000&&p.recentOriginalPose);
        RoomCameraEyeWire.Eye newer=new RoomCameraEyeWire.Eye(
            t,2,0,0,0,2000,2000,3000,-9000);
        final long second=first+20000000L;
        ok(!host.reconcileOriginalGuestFeet(t,2,newer,second,second+limit+1));
        p=find(host.remotePosesAtNs(t,second+limit+1),2);
        ok(p.xCm==1155&&p.yawCentiDeg==9000&&!p.recentOriginalPose);
        // A different peer's fresh source remains independent.
        ok(host.reconcileOriginalGuestFeet(t,3,new RoomCameraEyeWire.Eye(
            t,1,0,0,0,1150,2000,3000,4500),second,second+limit));
        ok(find(host.remotePosesAtNs(t,second+limit),3).recentOriginalPose);
        // Recovery uses receipt delta (20ms -> 24cm), not time of use,
        // and the refused newer sample did not change the watermark.
        ok(host.reconcileOriginalGuestFeet(t,2,newer,second,second+limit));
        p=find(host.remotePosesAtNs(t,second+limit),2);
        ok(p.xCm==1179&&p.yawCentiDeg==-9000&&p.recentOriginalPose);
        ok(find(host.remotePosesAtNs(t,second+limit),4).xCm==1225);
        System.out.println("HOST_GUEST_FEET_RECONCILE_USE_AGE_PASS expiry/future/missing receipt before mutation, same sequence recovery and independent slots; synthetic only");
    }
    static void originalPosePublicationAge()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        for(RoomWorldSnapshotWire.Avatar a:host.remotePoses(t,1000))
            ok(!a.recentOriginalPose);
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,1075,2000,3000,0),1000000000L,1000000000L));
        ok(host.reconcileOriginalGuestFeet(t,3,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,1150,2000,3000,0),1200000000L,1200000000L));
        ok(find(host.remotePoses(t,1300),2).recentOriginalPose);
        List<RoomWorldSnapshotWire.Avatar> later=host.remotePoses(t,1301);
        ok(later.size()==3&&!find(later,2).recentOriginalPose&&
           find(later,3).recentOriginalPose&&!find(later,4).recentOriginalPose);
        ok(find(later,2).xCm==1075);
        ok(host.acceptAuthenticated(t,2,input(t,1,0,0,0,true,false),
            1310000000L,1310L));
        ok(!find(host.remotePoses(t,1310),2).recentOriginalPose);
        ok(host.reconcileOriginalGuestFeet(t,2,
            new RoomCameraEyeWire.Eye(t,2,0,0,0,1075,2000,3000,0),1320000000L,1320000000L));
        ok(find(host.remotePoses(t,1320),2).recentOriginalPose);
        ok(!find(host.remotePoses(t,1319),2).recentOriginalPose);
        RoomStoryWire.Ticket next=ticket(2,2,15);
        ok(host.observeHostSourceFeet(next,1000,2000,3000));
        for(RoomWorldSnapshotWire.Avatar a:host.remotePoses(next,1320))
            ok(!a.recentOriginalPose);
        System.out.println("HOST_ORIGINAL_POSE_PUBLICATION_AGE_PASS: independent source availability, seed/held retained, no pad renewal, synthetic only");
    }
    static void sourcePoseBoundaryControlsIndependent()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        final int bound=RoomHostHumanKinematics.MAX_CM;
        // All seed positions are valid. Slot 4 lies on +X and -Z bounds.
        ok(host.observeHostSourceFeet(t,bound-225,0,-bound));
        RoomWorldSnapshotWire.Avatar seed=find(host.remotePoses(t,100L),4);
        ok(seed.xCm==bound&&seed.zCm== -bound&&!seed.recentOriginalPose);
        // Before source ownership the numerical boundary blocks geometry,
        // not independently authenticated intent. Both axes stay in range.
        ok(host.acceptAuthenticated(t,4,input(t,1,1000,0,0,true,false),
            100000000L,100L));
        ok(host.acceptAuthenticated(t,4,input(t,2,0,-1000,0,false,true),
            110000000L,110L));
        RoomWorldSnapshotWire.Avatar preview=find(host.remotePoses(t,110L),4);
        ok(preview.xCm==bound&&preview.zCm== -bound&&preview.flags==2&&
           !preview.recentOriginalPose);
        // Independent accepted original body position and heading.
        ok(host.reconcileOriginalGuestFeet(t,4,new RoomCameraEyeWire.Eye(
            t,1,0,0,0,bound,0,-bound,9000),120000000L,120000000L));
        ok(host.acceptAuthenticated(t,4,input(t,3,1000,0,0,true,false),
            125000000L,125L));
        RoomWorldSnapshotWire.Avatar active=find(host.remotePoses(t,125L),4);
        ok(active.xCm==bound&&active.yCm==0&&active.zCm== -bound&&
           active.yawCentiDeg==9000&&active.flags==1&&active.recentOriginalPose);
        ok(!host.acceptAuthenticated(t,4,input(t,3,0,-1000,0,false,true),
            130000000L,130L)); // duplicate still rejected
        ok(find(host.remotePoses(t,130L),4).flags==1);
        ok(host.acceptAuthenticated(t,4,input(t,4,0,-1000,0,false,true),
            150000000L,150L));
        ok(find(host.remotePoses(t,150L),4).flags==2);
        ok(host.acceptAuthenticated(t,4,input(t,5,1000,-1000,-9000,false,false),
            175000000L,175L));
        active=find(host.remotePoses(t,175L),4);
        ok(active.xCm==bound&&active.zCm== -bound&&active.yawCentiDeg==9000&&
           active.flags==0);
        // Other slot is still a preview, not permitted to cross its bound.
        ok(host.acceptAuthenticated(t,3,input(t,1,0,-1000,0,true,true),
            175000000L,175L));
        RoomWorldSnapshotWire.Avatar other=find(host.remotePoses(t,175L),3);
        ok(other.zCm== -bound&&other.flags==3&&!other.recentOriginalPose);
        RoomStoryWire.Ticket next=ticket(2,2,15);
        ok(host.observeHostSourceFeet(next,bound-225,0,-bound));
        ok(host.acceptAuthenticated(next,4,input(next,1,1000,0,0,true,false),
            200000000L,200L));
        ok(find(host.remotePoses(next,200L),4).xCm==bound&&
           find(host.remotePoses(next,200L),4).flags==1);
        System.out.println("HOST_SOURCE_POSE_BOUNDARY_CONTROLS_PASS: source-owned pose permits independent button intent/release, preview bounds and replay remain guarded; synthetic only");
    }
    static void previewBoundaryAxesAndRelease()throws Exception{
        final int bound=RoomHostHumanKinematics.MAX_CM;
        // Positive X boundary, both signs of Z. The other axis keeps
        // moving, even if one axis has reached its representable limit.
        for(int sign:new int[]{-1,1}){
            RoomStoryWire.Ticket t=ticket(1,1,15);
            RoomHostHumanKinematics host=new RoomHostHumanKinematics();
            ok(host.observeHostSourceFeet(t,bound-225,0,sign*bound));
            ok(host.acceptAuthenticated(t,4,input(t,1,1000,-sign*1000,100,true,true),
                1000000000L,1000L));
            RoomWorldSnapshotWire.Avatar first=find(host.remotePoses(t,1000),4);
            ok(first.xCm==bound&&first.zCm==sign*(bound-5)&&first.flags==3);
            // Tiny outward steps must not accumulate blocked debt.
            for(int seq=2;seq<=41;seq++){
                long ms=1000L+(seq-1)*25L;
                ok(host.acceptAuthenticated(t,4,input(t,seq,20,0,200,false,false),
                    ms*1000000L,ms));
            }
            RoomWorldSnapshotWire.Avatar held=find(host.remotePoses(t,2000),4);
            ok(held.xCm==bound&&held.zCm==first.zCm&&held.flags==0&&
               held.yawCentiDeg==200&&!held.recentOriginalPose);
            ok(host.acceptAuthenticated(t,4,input(t,42,-1000,0,300,false,true),
                2025000000L,2025L));
            ok(find(host.remotePoses(t,2025),4).xCm==bound-7);
            ok(!host.acceptAuthenticated(t,4,input(t,42,1000,0,0,true,false),
                2050000000L,2050L));
            ok(find(host.remotePoses(t,2050),4).flags==2);
            ok(host.acceptAuthenticated(t,4,input(t,43,0,sign*1000,300,false,false),
                2050000000L,2050L));
            RoomWorldSnapshotWire.Avatar edge=find(host.remotePoses(t,2050),4);
            ok(edge.zCm==sign*bound&&edge.flags==0);
            ok(find(host.remotePoses(t,2050),3).xCm==bound-75);
        }
        // Negative X: walk from the valid seed to the lower bound, then
        // reverse after repeated outward inputs and a release.
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,-bound,0,0));
        for(int seq=1;seq<=20;seq++){
            long ms=3000L+(seq-1)*50L;
            ok(host.acceptAuthenticated(t,2,input(t,seq,-1000,0,0,true,false),
                ms*1000000L,ms));
        }
        ok(find(host.remotePoses(t,3950),2).xCm== -bound);
        ok(host.acceptAuthenticated(t,2,input(t,21,-1000,0,0,false,false),
            4000000000L,4000L));
        ok(find(host.remotePoses(t,4000),2).flags==0);
        ok(host.acceptAuthenticated(t,2,input(t,22,1000,0,0,false,false),
            4025000000L,4025L));
        ok(find(host.remotePoses(t,4025),2).xCm== -bound+8);
        System.out.println("HOST_PAD_PREVIEW_BOUNDARY_AXIS_PASS per-axis saturation, no blocked fractional debt, independent release/reverse and slots; synthetic only");
    }
    // Distinct from original feet reconciliation: this covers the temporary
    // pad-only preview before the first independent source pose arrives.
    static void previewReceiptClock()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        ok(host.acceptAuthenticated(t,2,input(t,1,1000,0,0,true,false),
            1100000000L,1000L));
        ok(host.acceptAuthenticated(t,3,input(t,1,1000,0,0,false,true),
            1100000000L,1000L));
        ok(find(host.remotePoses(t,1100L),2).xCm==1083);
        ok(find(host.remotePoses(t,1100L),3).xCm==1158);
        // Only 5ms elapsed between drains, but slot 3 receipts differ by 60ms.
        ok(host.acceptAuthenticated(t,3,input(t,2,1000,0,0,false,true),
            1105000000L,1060L));
        ok(find(host.remotePoses(t,1105L),3).xCm==1173); // 50ms cap
        // Slot 2's drains differ by 140ms, its receipts by only 20ms.
        ok(host.acceptAuthenticated(t,2,input(t,2,1000,0,0,true,true),
            1240000000L,1020L));
        RoomWorldSnapshotWire.Avatar p=find(host.remotePoses(t,1240L),2);
        ok(p.xCm==1089&&p.flags==3&&!p.recentOriginalPose);
        // Equal clock tick must still admit newer button release and heading.
        ok(host.acceptAuthenticated(t,2,input(t,3,1000,0,9000,false,false),
            1250000000L,1020L));
        p=find(host.remotePoses(t,1250L),2);
        ok(p.xCm==1089&&p.flags==0&&p.yawCentiDeg==9000);
        // None of these refusals consume sequence 4.
        ok(!host.acceptAuthenticated(t,2,input(t,4,1000,0,0,true,false),
            1250000000L,1019L)); // rollback
        ok(!host.acceptAuthenticated(t,2,input(t,4,1000,0,0,true,false),
            1271000000L,1020L)); // expired between transport drain and use
        ok(!host.acceptAuthenticated(t,2,input(t,4,1000,0,0,true,false),
            1300000000L,1301L)); // future receipt
        ok(host.acceptAuthenticated(t,2,input(t,4,1000,0,0,true,false),
            1300000000L,1250L));
        p=find(host.remotePoses(t,1300L),2);
        ok(p.xCm==1104&&p.flags==1);
        ok(find(host.remotePoses(t,1300L),3).xCm==1173);
        ok(find(host.remotePoses(t,1300L),4).xCm==1225);
        RoomStoryWire.Ticket next=ticket(2,2,15);
        ok(host.observeHostSourceFeet(next,1000,2000,3000));
        ok(host.acceptAuthenticated(next,2,input(next,1,1000,0,0,false,false),
            1320000000L,1320L));
        ok(find(host.remotePoses(next,1320L),2).xCm==1083);
        System.out.println("HOST_PAD_PREVIEW_RECEIPT_CLOCK_PASS: independent bounded pad-only preview steps from trusted receipt times, equal-time release, rollback/expiry rejection, new ticket reset; synthetic only");
    }
    static void seedAllGuestSlotsWithinCoordinateRange()throws Exception{
        final int bound=RoomHostHumanKinematics.MAX_CM;
        // Cover every host-inclusive, nonempty guest subset, including
        // sparse fixture tickets. Do not reverse a layout unnecessarily.
        for(int mask=3;mask<=15;mask+=2){
            int last=4;
            while(last>1&&(mask&(1<<(last-1)))==0)--last;
            int span=(last-1)*75;
            int[] hostXs={-bound,-bound+1,0,bound-span,bound-span+1,bound};
            for(int index=0;index<hostXs.length;index++){
                int x=hostXs[index],direction=index>=4?-1:1;
                RoomStoryWire.Ticket t=ticket(1,1,mask);
                RoomHostHumanKinematics host=new RoomHostHumanKinematics();
                ok(host.observeHostSourceFeet(t,x,bound,-bound));
                List<RoomWorldSnapshotWire.Avatar> poses=host.remotePoses(t,100L);
                ok(poses.size()==Integer.bitCount(mask)-1);
                for(int id=2;id<=4;id++){
                    if(!t.includes(id))continue;
                    RoomWorldSnapshotWire.Avatar p=find(poses,id);
                    ok(p.xCm==x+direction*(id-1)*75&&p.xCm>= -bound&&p.xCm<=bound);
                    ok(p.yCm==bound&&p.zCm== -bound&&!p.recentOriginalPose&&p.flags==0);
                }
                // Input and source receipts remain independently accepted.
                ok(host.acceptAuthenticated(t,last,input(t,1,-direction*1000,0,100,true,false),
                    100000000L,100L));
                RoomWorldSnapshotWire.Avatar moved=find(host.remotePoses(t,100L),last);
                ok(moved.xCm==x+direction*(last-1)*75+(int)Math.round(-direction*7.5));
                ok(host.reconcileOriginalGuestFeet(t,last,new RoomCameraEyeWire.Eye(
                    t,1,0,0,0,moved.xCm,0,-bound,9000),110000000L,110000000L));
                RoomWorldSnapshotWire.Avatar source=find(host.remotePoses(t,110L),last);
                ok(source.recentOriginalPose&&source.yawCentiDeg==9000&&source.flags==1);
                // Later host observations do not reseed or teleport guests.
                ok(host.observeHostSourceFeet(t,0,0,0));
                ok(find(host.remotePoses(t,110L),last).xCm==source.xCm);
                // A different committed ticket selects its own valid layout.
                RoomStoryWire.Ticket next=ticket(2,2,mask);
                ok(host.observeHostSourceFeet(next,-bound,0,0));
                ok(host.remotePoses(t,120L).isEmpty());
                RoomWorldSnapshotWire.Avatar reset=find(host.remotePoses(next,120L),last);
                ok(reset.xCm== -bound+span&&!reset.recentOriginalPose&&reset.flags==0);
            }
        }
        System.out.println("HOST_GUEST_SEED_COORDINATE_RANGE_PASS 42 layouts, every host-inclusive guest subset, inward fallback, independent source and ticket reset; synthetic only");
    }
    // Per-slot residuals conserve signed sub-centimeter pad-only motion.
    // No source pose, engine actor, or additional elapsed-time allowance.
    static void previewFractionalMotion()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        for(int seq=1;seq<=40;seq++){
            long ms=1000L+(seq-1)*25L;
            ok(host.acceptAuthenticated(t,2,input(t,seq,1000,0,0,true,false),ms*1000000L,ms));
            ok(host.acceptAuthenticated(t,3,input(t,seq,-1000,0,0,false,true),ms*1000000L,ms));
            ok(host.acceptAuthenticated(t,4,input(t,seq,1000,1000,0,false,false),ms*1000000L,ms));
        }
        List<RoomWorldSnapshotWire.Avatar> poses=host.remotePoses(t,1975L);
        ok(find(poses,2).xCm==1375&&find(poses,2).flags==1);
        ok(find(poses,3).xCm==850&&find(poses,3).flags==2);
        ok(find(poses,4).xCm==1437&&find(poses,4).zCm==3212);
        for(RoomWorldSnapshotWire.Avatar p:poses)ok(!p.recentOriginalPose);
        RoomStoryWire.Ticket tiny=ticket(2,2,15);
        ok(host.observeHostSourceFeet(tiny,1000,2000,3000));
        for(int seq=1;seq<=200;seq++){
            long ms=2000L+(seq-1)*25L;
            ok(host.acceptAuthenticated(tiny,2,input(tiny,seq,2,0,0,false,false),ms*1000000L,ms));
            ok(host.acceptAuthenticated(tiny,3,input(tiny,seq,-2,0,0,false,false),ms*1000000L,ms));
        }
        poses=host.remotePoses(tiny,6975L);
        ok(find(poses,2).xCm==1078&&find(poses,3).xCm==1147&&find(poses,4).xCm==1225);
        RoomStoryWire.Ticket next=ticket(3,3,15);
        ok(host.observeHostSourceFeet(next,1000,2000,3000));
        ok(host.acceptAuthenticated(next,2,input(next,1,1000,0,0,true,false),7000000000L,7000L));
        ok(find(host.remotePoses(next,7000L),2).xCm==1083);
        ok(!host.acceptAuthenticated(next,2,input(next,2,1000,0,0,false,false),7000000000L,7001L));
        ok(host.acceptAuthenticated(next,2,input(next,2,1000,0,0,false,false),7000000000L,7000L));
        ok(find(host.remotePoses(next,7000L),2).xCm==1083&&find(host.remotePoses(next,7000L),2).flags==0);
        ok(!host.acceptAuthenticated(next,2,input(next,2,1000,0,0,true,false),7025000000L,7025L));
        ok(host.acceptAuthenticated(next,2,input(next,3,1000,0,0,false,false),7025000000L,7025L));
        ok(find(host.remotePoses(next,7025L),2).xCm==1090);
        ok(host.acceptAuthenticated(next,2,input(next,4,1000,0,0,false,false),7050000000L,7050L));
        ok(find(host.remotePoses(next,7050L),2).xCm==1098);
        RoomStoryWire.Ticket reset=ticket(4,4,15);
        ok(host.observeHostSourceFeet(reset,1000,2000,3000));
        ok(host.acceptAuthenticated(reset,2,input(reset,1,1000,0,0,false,false),7075000000L,7075L));
        ok(find(host.remotePoses(reset,7075L),2).xCm==1083);
        System.out.println("HOST_PAD_PREVIEW_FRACTIONAL_MOTION_PASS signed 40Hz symmetry, diagonal and small analog movement, no zero-time step, replay/future refusal and ticket reset; synthetic only");
    }
    // A native host drain can happen before the first original feet sample.
    // Preserve only the latest authenticated control per slot, not a
    // backlog, and never refresh its original receipt on first publication.
    static void firstHostFeetConsumesFreshStagedControls()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(host.acceptOrStageAuthenticated(t,4,input(t,1,1000,0,8000,true,true),
            899000000L,899L));
        ok(host.acceptOrStageAuthenticated(t,3,input(t,1,1000,0,9000,false,true),
            900000000L,900L));
        ok(host.acceptOrStageAuthenticated(t,2,input(t,1,1000,0,9000,true,true),
            1000000000L,1000L));
        ok(!host.acceptOrStageAuthenticated(t,2,input(t,1,1000,0,0,true,true),
            1001000000L,1001L));
        ok(!host.acceptOrStageAuthenticated(t,2,input(t,2,0,0,0,false,false),
            1002000000L,999L));
        ok(host.acceptOrStageAuthenticated(t,2,input(t,2,0,0,1234,false,false),
            1010000000L,1010L));
        ok(!host.acceptOrStageAuthenticated(t,2,input(t,3,1000,0,0,true,true),
            1011000000L,1012L));
        ok(!host.acceptOrStageAuthenticated(t,2,input(t,3,1000,0,0,true,true),
            1011000000L,700L));
        AtomicBoolean foreign=new AtomicBoolean(true);
        Thread wrong=new Thread(()->{
            try{
                foreign.set(host.acceptOrStageAuthenticated(t,2,
                    input(t,3,1000,0,0,true,true),1012000000L,1012L));
            }catch(IOException e){throw new AssertionError(e);}
        });
        wrong.start();wrong.join();ok(!foreign.get());
        host.applyStagedAuthenticated(t,1013000000L);
        ok(host.remotePosesAtNs(t,1013000000L).isEmpty());
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        // Actual source pose (not the pad preview) owns geometry and yaw.
        ok(host.reconcileOriginalGuestFeet(t,3,
            new RoomCameraEyeWire.Eye(t,1,0,0,0,1175,2000,3000,-4500),
            1150000000L,1150000000L));
        host.applyStagedAuthenticated(t,1150000000L);
        List<RoomWorldSnapshotWire.Avatar> poses=host.remotePosesAtNs(t,1150000000L);
        RoomWorldSnapshotWire.Avatar two=find(poses,2),three=find(poses,3),four=find(poses,4);
        ok(poses.size()==3&&two.xCm==1075&&two.yawCentiDeg==1234&&two.flags==0);
        ok(three.xCm==1175&&three.yawCentiDeg==-4500&&three.flags==2&&three.recentOriginalPose);
        ok(four.xCm==1225&&four.yawCentiDeg==0&&four.flags==0&&!four.recentOriginalPose);
        // Slot 3 is exactly 250ms old, slot 4 was 251ms old at use.
        ok(find(host.remotePosesAtNs(t,1151000000L),3).flags==0);
        ok(!host.acceptOrStageAuthenticated(t,2,input(t,2,1000,0,0,true,true),
            1151000000L,1151L));
        ok(host.acceptOrStageAuthenticated(t,2,input(t,3,1000,0,3333,true,false),
            1151000000L,1151L));
        host.applyStagedAuthenticated(t,1152000000L);
        two=find(host.remotePosesAtNs(t,1152000000L),2);
        ok(two.xCm==1090&&two.yawCentiDeg==3333&&two.flags==1);
        // A new exact ticket retires the staged values of the old ticket.
        RoomStoryWire.Ticket next=ticket(2,2,15),replacement=ticket(3,3,15);
        ok(host.acceptOrStageAuthenticated(next,4,input(next,1,1000,0,9000,true,true),
            1200000000L,1200L));
        ok(host.acceptOrStageAuthenticated(replacement,3,
            input(replacement,1,1000,0,7777,true,false),1201000000L,1201L));
        ok(host.observeHostSourceFeet(replacement,1000,2000,3000));
        host.applyStagedAuthenticated(next,1202000000L);
        host.applyStagedAuthenticated(replacement,1202000000L);
        poses=host.remotePosesAtNs(replacement,1202000000L);
        ok(find(poses,3).xCm==1158&&find(poses,3).flags==1&&find(poses,3).yawCentiDeg==7777);
        ok(find(poses,4).xCm==1225&&find(poses,4).flags==0);
        host.applyStagedAuthenticated(replacement,1203000000L);
        ok(find(host.remotePosesAtNs(replacement,1203000000L),3).xCm==1158);
        host.resetForNewRoom();
        ok(host.acceptOrStageAuthenticated(t,2,input(t,1,1000,0,9000,true,true),
            1300000000L,1300L));
        host.resetForNewRoom();
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        host.applyStagedAuthenticated(t,1301000000L);
        ok(find(host.remotePosesAtNs(t,1301000000L),2).xCm==1075&&
           find(host.remotePosesAtNs(t,1301000000L),2).flags==0);
        System.out.println("HOST_FIRST_FEET_STAGED_CONTROLS_PASS latest per slot, release and original receipt age, source pose ownership, exact ticket and reset; synthetic only");
    }
    // A slow first peer must not extend another staged receipt budget.
    // Use independent advancing monotonic reads, no timing sleeps.
    static void stagedControlsPerPeerUseClock()throws Exception{
        RoomStoryWire.Ticket t=ticket(1,1,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        for(int id=2;id<=4;id++){
            long receipt=id==4?1002L:1000L;
            ok(host.acceptOrStageAuthenticated(t,id,input(t,1,1000,0,id*1000,true,false),
                receipt*1000000L,receipt));
        }
        ok(host.observeHostSourceFeet(t,1000,2000,3000));
        final long[] times={1250000000L,1251000000L,1252000000L};
        final int[] reads={0};
        host.applyStagedAuthenticated(t,()->times[reads[0]++]);
        ok(reads[0]==3);
        List<RoomWorldSnapshotWire.Avatar> poses=host.remotePosesAtNs(t,1252000000L);
        RoomWorldSnapshotWire.Avatar two=find(poses,2),three=find(poses,3),four=find(poses,4);
        // Slot 2 was 250ms at use, 3 was 251ms, 4 was 250ms.
        // At publication slot 2's intent is already expired, but its
        // earlier accepted preview step is not undone.
        ok(two.xCm==1083&&two.yawCentiDeg==2000&&two.flags==0);
        ok(three.xCm==1150&&three.yawCentiDeg==0&&three.flags==0);
        ok(four.xCm==1233&&four.yawCentiDeg==4000&&four.flags==1);
        host.applyStagedAuthenticated(t,()->{throw new AssertionError("staged replay");});
        ok(host.acceptOrStageAuthenticated(t,3,input(t,2,1000,0,3333,false,true),
            1253000000L,1253L));
        three=find(host.remotePosesAtNs(t,1253000000L),3);
        ok(three.xCm==1158&&three.yawCentiDeg==3333&&three.flags==2);
        System.out.println("HOST_STAGED_CONTROL_PER_PEER_USE_CLOCK_PASS independent 250/251ms receipt checks, no expired preview step, one-shot recovery; synthetic only");
    }
    public static void main(String[]args)throws Exception{
        stagedControlsPerPeerUseClock();
        firstHostFeetConsumesFreshStagedControls();
        seedAllGuestSlotsWithinCoordinateRange();
        previewReceiptClock();
        previewFractionalMotion();
        sourcePoseBoundaryControlsIndependent();
        previewBoundaryAxesAndRelease();
        originalPosePublicationAge();
        transientControlsExpire();
        sourceReceiptControlsReconciliation();
        sourceDiagonalStepBudget();
        rejectExpiredReconciliation();
        sourceHeadingOwnsPose();
        RoomStoryWire.Ticket first=ticket(1,1,15),changed=ticket(2,2,15);
        RoomHostHumanKinematics host=new RoomHostHumanKinematics();
        ok(!host.observeHostSourceFeet(null,100,200,300));
        ok(!host.observeHostSourceFeet(first,RoomHostHumanKinematics.MAX_CM+1,0,0));
        ok(host.observeHostSourceFeet(first,1000,2000,3000));
        List<RoomWorldSnapshotWire.Avatar> all=host.remotePoses(first,100L);
        ok(all.size()==3);
        ok(find(all,2).xCm==1075&&find(all,3).xCm==1150&&find(all,4).xCm==1225);
        ok(find(all,2).yCm==2000&&find(all,2).zCm==3000);
        ok(!host.acceptAuthenticated(changed,2,input(changed,1,1000,0,0,false,false),100000000L,100L));
        ok(!host.acceptAuthenticated(first,1,input(first,1,1000,0,0,false,false),100000000L,100L));
        ok(!host.acceptAuthenticated(first,5,input(first,1,1000,0,0,false,false),100000000L,100L));
        ok(host.acceptAuthenticated(first,2,input(first,1,1000,0,1000,true,false),100000000L,100L));
        int step=find(host.remotePoses(first,100L),2).xCm;
        ok(step>1075&&step<=1083); // 300cm/s * 25ms = max 7.5cm
        ok(find(host.remotePoses(first,100L),2).flags==1);
        ok(!host.acceptAuthenticated(first,2,input(first,1,-1000,0,0,false,true),125000000L,125L));
        ok(find(host.remotePoses(first,125L),2).xCm==step);
        ok(host.acceptAuthenticated(first,2,input(first,2,1000,1000,500,false,true),125000000L,125L));
        RoomWorldSnapshotWire.Avatar two=find(host.remotePoses(first,125L),2);
        ok(two.xCm>step&&two.zCm>3000&&two.flags==2&&two.yawCentiDeg==500);
        int originalX=two.xCm;
        ok(host.acceptAuthenticated(first,2,input(first,3,-1000,0,0,false,false),10000000000L,10000L));
        two=find(host.remotePoses(first,10000L),2);
        ok(originalX-two.xCm<=15); // 50ms upper bound despite long lag
        // The source-sampled ORIGINAL second player's feet now improve host
        // pose accuracy, but are bounded and NEVER copied directly.
        int preSource=find(host.remotePoses(first,10100L),2).xCm;
        RoomCameraEyeWire.Eye realFeet=new RoomCameraEyeWire.Eye(first,1,
            0,0,0,preSource+600,2000,3000,0);
        ok(!host.reconcileOriginalGuestFeet(changed,2,realFeet,10100000000L,10100000000L));
        ok(!host.reconcileOriginalGuestFeet(first,1,realFeet,10100000000L,10100000000L));
        ok(!host.reconcileOriginalGuestFeet(first,5,realFeet,10100000000L,10100000000L));
        ok(host.reconcileOriginalGuestFeet(first,2,realFeet,10100000000L,10100000000L));
        int reconciled=find(host.remotePoses(first,10100L),2).xCm;
        ok(reconciled>preSource&&reconciled-preSource<=73);
        ok(!host.reconcileOriginalGuestFeet(first,2,realFeet,10110000000L,10110000000L));
        // Slot3 is legitimately present in the 4-player ticket. Sender-to-
        // slot identity is asserted by the real TLS server, not the Eye wire.
        ok(host.reconcileOriginalGuestFeet(first,3,realFeet,10110000000L,10110000000L));
        ok(host.acceptAuthenticated(first,2,
            input(first,4,-1000,0,100,false,true),10110000000L,10110L));
        ok(find(host.remotePoses(first,10110L),2).xCm==reconciled);
        ok(find(host.remotePoses(first,10110L),2).flags==2);
        ok(host.reconcileOriginalGuestFeet(first,2,
            new RoomCameraEyeWire.Eye(first,2,0,0,0,
                preSource+700,2000,3000,0),10150000000L,10150000000L));
        ok(find(host.remotePoses(first,10150L),2).xCm>reconciled);
        // A fresh original source from a different scene is always rejected.
        ok(!host.reconcileOriginalGuestFeet(first,2,
            new RoomCameraEyeWire.Eye(changed,3,0,0,0,
                preSource+50,2000,3000,0),10200000000L,10200000000L));
        two=find(host.remotePoses(first,10200L),2);
        // Observing original host actor again must NOT teleport remote people.
        ok(host.observeHostSourceFeet(first,5000,7000,9000));
        ok(find(host.remotePoses(first,10200L),2).xCm==two.xCm);
        AtomicBoolean foreignResult=new AtomicBoolean(true);
        Thread worker=new Thread(()->{
            foreignResult.set(host.observeHostSourceFeet(first,0,0,0));
            try{ok(host.remotePoses(first,10200L).isEmpty());}
            catch(IOException e){throw new AssertionError(e);}
        });
        worker.start();worker.join();
        ok(!foreignResult.get());
        // A new committed story invalidates ALL prior coordinates and sequence.
        ok(host.observeHostSourceFeet(changed,100,200,300));
        all=host.remotePoses(changed,10200L);
        ok(all.size()==3&&find(all,2).xCm==175);
        ok(host.remotePoses(first,10200L).isEmpty());
        ok(host.acceptAuthenticated(changed,2,input(changed,1,0,1000,0,false,false),100000000L,100L));
        host.resetForNewRoom();
        ok(host.remotePoses(changed,100L).isEmpty());
        // Roster includes only host+third human: no other slot may appear.
        RoomStoryWire.Ticket onlyThree=ticket(3,3,5);
        ok(host.observeHostSourceFeet(onlyThree,10,20,30));
        ok(host.remotePoses(onlyThree,100L).size()==1);
        ok(find(host.remotePoses(onlyThree,100L),3).xCm==160);
        System.out.println("HOST_TRUSTED_HUMAN_KINEMATIC_PREVIEW_PASS: 3 host-owned value poses, capped movement, scene/revision reset, foreign-thread rejection, no original NPC/physics");
    }
}
