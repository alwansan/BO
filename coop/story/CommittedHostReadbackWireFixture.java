// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline positive integration fixture, NOT an authenticated sender or TLS test.
package com.racas.black.coop;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Scanner;

public final class CommittedHostReadbackWireFixture {
    private CommittedHostReadbackWireFixture(){}
    private static void check(boolean value,String what){
        if(!value)throw new AssertionError(what);
    }
    // Actual JVM JNI boundary, not Android's live activity/receive poll.
    private static native int prepareStage(int count,int stage,int self,
        int[] prepared,long observedAt);
    private static native int[] consumePacked(int count,int stage,int self,
        int[] envelope,long queryStarted);
    public static void main(String[] args)throws Exception{
        check(args.length==2,"Expected native fixture path and JNI library");
        System.load(args[1]);
        final List<String> lines=Files.readAllLines(Paths.get(args[0]),StandardCharsets.UTF_8);
        final int[][] ticks=new int[5][3];
        final long[][] stamps=new long[5][3];
        int perspectives=0,frames=0,visibleBodies=0,transitions=0;
        for(String line:lines){
            try(Scanner in=new Scanner(line).useLocale(Locale.ROOT)){
                final int count=in.nextInt();
                final long room=in.nextLong(),token=in.nextLong();
                final int mission=in.nextInt(),stage=in.nextInt(),epoch=in.nextInt();
                final long revision=in.nextLong();
                final int tick=in.nextInt(),frame=in.nextInt();
                final long capturedAt=in.nextLong();
                check(count>=2&&count<=4&&stage>=1&&stage<=2,"Fixture scope");
                check(room==201&&mission==0&&revision==42&&token==1299+stage&&
                      epoch==1309+stage,"Fixture ticket identity");
                check(tick==++ticks[count][stage]&&frame==tick+5&&
                      capturedAt>stamps[count][stage],"Fixture sequence");
                stamps[count][stage]=capturedAt;
                // Full 128-bit session is independently supplied by this
                // fixture; never derive a live TLS session from a room64.
                final byte[] session=java.nio.ByteBuffer.allocate(16).putInt(201)
                    .putInt(22).putInt(33).putInt(44).array();
                final byte[] echo=new byte[16];
                final int mask=(1<<count)-1;
                final RoomStoryWire.Ticket ticket=new RoomStoryWire.Ticket(
                    session,token,revision,mission,stage,epoch,mask);
                final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
                final List<RoomWire.Player> players=new ArrayList<>();
                for(int slot=1;slot<=count;slot++){
                    final int id=in.nextInt(),x=in.nextInt(),y=in.nextInt(),z=in.nextInt();
                    final int yaw=in.nextInt(),flags=in.nextInt();
                    check(id==slot,"Fixture compact roster");
                    // Do not assert RECENT_ORIGINAL_POSE for synthetic IO.
                    avatars.add(new RoomWorldSnapshotWire.Avatar(id,x,y,z,yaw,flags));
                    // Valid noncontiguous wire IDs; the actual packer must
                    // select the correct compact story slot for each guest.
                    players.add(new RoomWire.Player(slot==1?1:slot*3+1,"Player"+slot));
                }
                final byte[] bytes=RoomWorldSnapshotWire.encode(
                    RoomWorldSnapshotWire.create(ticket,tick,avatars));
                final RoomWorldSnapshotWire.Snapshot decoded=RoomWorldSnapshotWire.parse(
                    RoomWire.decode(bytes));
                check(decoded.matches(ticket)&&decoded.tick==tick&&
                      decoded.avatars.size()==count,"Actual Java wire round trip");
                for(int self=2;self<=count;self++){
                    final RoomWire.State state=RoomWire.parseState(RoomWire.decode(
                        RoomWire.state(RoomWire.ROSTER,session,echo,players.get(self-1).id,
                                       revision,"Fixture",players)));
                    final int[] packed=RoomGuestHostWorldSource.pack(ticket,decoded,state);
                    final int n=in.nextInt();
                    check(n==4+6*count&&packed.length==n,"Native projection length");
                    check(packed[2]==self,"Independent compact recipient");
                    for(int i=0;i<n;i++)
                        check(packed[i]==in.nextInt(),"Exact native/Java word "+i);
                    // Model the existing JNI-only envelope, using an
                    // independently selected guest local episode and a
                    // shortened receive budget. Neither is a wire field.
                    final int[] envelope=new int[packed.length+9];
                    envelope[0]=139+stage;envelope[1]=(int)revision;
                    envelope[2]=(int)(token>>>32);envelope[3]=(int)token;
                    envelope[4]=mission;envelope[5]=stage;
                    envelope[6]=self;envelope[7]=mask;
                    System.arraycopy(packed,0,envelope,8,packed.length);
                    envelope[envelope.length-1]=40+10*self;
                    // Distinct guest query clock, not capturedAt or sender time.
                    final long queryStarted=100000L*count+10000L*stage+1000L*self+10L*tick;
                    if(tick==1){
                        final RoomStoryWire.Ticket prepared=RoomStoryWire.parse(RoomWire.decode(
                            RoomStoryWire.encode(RoomWire.STORY_PREPARE,ticket)));
                        check(prepared.same(ticket),"Exact fixture PREPARE");
                        final int[] plan={prepared.sceneEpoch,prepared.mission,prepared.stage,
                            (int)prepared.rosterRevision,(int)(prepared.token>>>32),
                            (int)prepared.token,self,prepared.participants};
                        final int retired=prepareStage(count,stage,self,plan,queryStarted-4);
                        check(retired==(stage==1?0:mask&~(1<<(self-1))),
                              "Same native guest retires prior display during PREPARE");
                        if(stage==2)++transitions;
                    }
                    final int[] nativeView=consumePacked(count,stage,self,envelope,queryStarted);
                    final int visible=tick>=3?count-1:0;
                    check(nativeView!=null&&nativeView.length==4+6*visible&&
                          nativeView[0]==epoch&&nativeView[1]==tick&&
                          nativeView[2]==self&&nativeView[3]==visible,
                          "JNI guest display quorum");
                    if(visible!=0){
                        int at=4;
                        for(int slot=1;slot<=count;slot++){
                            if(slot==self)continue;
                            final int rawAt=4+6*(slot-1);
                            for(int word=0;word<6;word++)
                                check(nativeView[at++]==packed[rawAt+word],
                                      "Actual JNI native body readback word");
                        }
                        ++visibleBodies;
                    }
                    ++perspectives;
                }
                check(!in.hasNext(),"Trailing fixture words");
                ++frames;
            }
        }
        for(int count=2;count<=4;count++)
            for(int stage=1;stage<=2;stage++)
                check(ticks[count][stage]==count+2,"Complete stage coverage");
        check(frames==30&&perspectives==64&&visibleBodies==40&&transitions==6,
              "Complete publication and same-guest transition coverage");
        System.out.println("ORIGINAL_COMMITTED_READBACK_JAVA_WIRE_ROUNDTRIP_PASS frames="+frames+
            " perspectives="+perspectives+" actual codec and guest packing; offline synthetic only");
        System.out.println("ORIGINAL_COMMITTED_READBACK_JVM_JNI_GUEST_PASS perspectives="+perspectives+
            " visibleBatches="+visibleBodies+" actual JVM JNI array transfer and native scoped body values; fixture only");
        System.out.println("ORIGINAL_COMMITTED_READBACK_JVM_JNI_STAGE_LIFETIME_PASS transitions="+transitions+
            " same guest mission/inbox/display instances, prepared launch correlation and retirement; fixture only");
    }
}
