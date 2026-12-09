// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline valid input fixture. No live TLS, Android activity, or engine call.
package com.racas.black.coop;

import java.io.BufferedWriter;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.atomic.AtomicReference;

public final class CommittedHostInputWireFixture {
    private CommittedHostInputWireFixture(){}
    private static void check(boolean value,String what){
        if(!value)throw new AssertionError(what);
    }
    private static void word(BufferedWriter out,int value)throws java.io.IOException{
        out.write(' ');out.write(Integer.toString(value));
    }
    // Real JVM JNI array transfer to a detached native input inbox.
    // The supplied scope and receipt clocks are independent fixture premises.
    private static native int[] consumeInputBatch(int count,int stage,int sequence,
        int[] envelope,long queryStarted);
    // A synthetic raw port-0 report passes through the existing native
    // guest capture, committed reader and quantizer before wire encoding.
    private static native int[] captureGuestInput(int count,int stage,int sequence,
        int peer,int[] raw,long readAt);
    // A separate ordinary sparse receive stream: no sockets, no malformed
    // inputs, no transport authentication inferred from the fixture.
    private static native int[] pollSparseInputs(int count,int poll,int[] envelope,long queryStarted);
    private static native int[] captureSparseGuestPad(int count,int self,int poll,int[] raw,long readAt);
    private static native int[] consumeSparseGuestWorld(int count,int self,int tick,
        int[] envelope,int[] npcFrame,byte[] objectiveFrame,long objectiveSerial,
        byte[] independentObjectiveFrame,long independentSerial,long queryStarted);
    private static native byte[] captureSparseHostObjectives(int count,int frame,int sequence);
    private static native int prepareSparseSuccessor(int count,int self,int[] prepareScope,long localAt);
    private static native int[] loadSparseSuccessor(int count,int self);
    private static native int acceptSparseSuccessorReady(int count,int self,int[] readyScope);
    private static native int[] issueSparseSuccessorCommit(int count);
    private static native int acceptSparseSuccessorCommit(int count,int self,int[] commitScope);
    private static native int[] captureSuccessorPad(int count,int self,int tick,int[] raw,long localAt);
    private static native int[] pollSuccessorInputs(int count,int tick,int[] envelope,long localAt);
    private static native int[] captureSparseHostPart(int count,int stage,int tick);
    private static native int[] pollSparseObjectValues(int count,int self,int stage,int tick,
        int[] eventFrame,long localAt);
    private static native byte[] captureSparseSuccessorObjectives(int count);
    private static native int[] consumeSparseSuccessor(int count,int self,int tick,
        int[] packed,int[] npcFrame,byte[] objectiveFrame,long localAt);
    private static native int[] abortSparseSuccessor(int count,int self,int[] abortScope,long localAt);
    private static native int prepareSparseRestart(int count,int[] prepareScope);
    private static native int[] captureRestartPad(int count,int self,int poll,int[] raw,long localAt);
    private static native int[] pollRestartInputs(int count,int poll,int[] envelope,long localAt);
    private static native int[] consumeRestartWorld(int count,int self,int poll,int[] packed,int[] npcFrame,long localAt);
    private static native int[] pollRestartObjects(int count,int self,int poll,int[] eventFrame,long localAt);
    private static native int[] captureRestartPart(int count);
    private static native int[] captureRestartSecondPart(int count);
    private static native int[] captureRestartGapPart(int count);
    private static native int[] captureRestartRecovery(int count,int tick);
    private static native int[] captureRestartResumedPad(int count,int self,int phase,int[] raw,long at);
    private static native int[] captureRestartOrdinaryPad(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartOrdinaryPad(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartStaggeredPad(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartStaggeredPad(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartStationaryLookActions(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartStationaryLookActions(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartOrthogonalPadSwitch(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartOrthogonalPadSwitch(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartIndependentActionRelease(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartIndependentActionRelease(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartInterleavedFreshPadReports(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartInterleavedFreshPadReports(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartHeldPadRefresh(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartHeldPadRefresh(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartIndependentLookRecenter(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartIndependentLookRecenter(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartAnalogActionThreshold(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartAnalogActionThreshold(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartAxisBoundary(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartAxisBoundary(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartLookRange(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartLookRange(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartSameMillisecond(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartSameMillisecond(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartQueuedPad(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartQueuedPad(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartMotionAgeSplit(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartMotionAgeSplit(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartPollLimit(int count,int self,int phase,int[] raw,long at);
    private static native int[] pollRestartPollLimit(int count,int phase,int[] envelope,long at);
    private static native int[] captureRestartControlSourceSwitch(int count,int self,int phase,int[] raw,boolean fromTouch,long at);
    private static native int[] pollRestartControlSourceSwitch(int count,int phase,int[] envelope,long at);
    private static native int[] consumeRestartSchedulerGuestReadback(int count,int self,int phase,int[] packed,long receipt);
    private static native int[] pollRestartSchedulerObjectiveCompletion(int count,int self,int phase,byte[] objectiveFrame,long at);
    private static native int[] captureRestartSchedulerSkip(int count,int self,int phase,int[] raw,boolean fromTouch,long at);
    private static native int[] pollRestartSchedulerSkip(int count,int phase,int[] envelope,long at);
    private static native int[] consumeRestartSchedulerSkip(int count,int self,int phase,int[] packed,byte[] objectiveFrame,long at);
    private static native byte[] captureRestartSchedulerHostObjectives(int count);
    private static native int[] pollRestartSchedulerHostObjectiveFanout(int count,int self,int phase,byte[] objectiveFrame,long at);
    private static native int[] captureRestartSchedulerHostNpcs(int count);
    private static native int[] pollRestartSchedulerHostNpcFanout(int count,int self,int phase,int[] npc,int remaining,byte[] objectiveFrame,long at);
    private static native int[] pollRestartSchedulerObjectSuffix(int count,int self,int phase,int[] events,byte[] objectiveFrame,long at);
    private static native int[] captureRestartSchedulerAfterEvents(int count,int self,int phase,int[] raw,boolean fromTouch,long at);
    private static native int[] pollRestartSchedulerAfterEvents(int count,int phase,int[] envelope,long at);
    private static native int[] consumeRestartSchedulerAfterEvents(int count,int self,int phase,int[] packed,byte[] objectiveFrame,long at);
    private static native int[] sampleRestartSchedulerDisplay(int count,int self,int phase,long target,long now);
    private static native int[] captureRestartSchedulerMotionNext(int count,int self,int phase,int[] raw,boolean fromTouch,long at);
    private static native int[] pollRestartSchedulerMotionNext(int count,int phase,int[] envelope,long at);
    private static native int[] consumeRestartSchedulerMotionNext(int count,int self,int phase,int[] packed,byte[] objectiveFrame,long at);
    private static native int[] readRestartSchedulerMotion(int count,int self,int phase,long at);
    private static native int[] readRestartSchedulerMotionGap(int count,int self,int phase,long at);
    private static native int[] pollRestartSchedulerNpcRollover(int count,int self,int phase,int[] packed,int remaining,byte[] objective,long at);
    private static native int[] pollRestartSchedulerPresentationDeadline(int count,int self,int phase,byte[] objective,long at);
    private static native int[] consumeRestartSchedulerRequalification(int count,int self,int phase,int[] packed,byte[] objective,long at);
    private static native int[] pollRestartResumedInput(int count,int phase,int[] envelope,long at);
    private static native int[] consumeRestartResumedWorld(int count,int self,int[] frame,long at);
    private static native int[] pollRestartRecovery(int count,int self,int phase,int[] event,int[] world,int[] npc,long at);
    private static native int[] pollRestartSecondPart(int count,int self,int phase,int[] frame,long localAt);
    private static native int[] pollRestartPart(int count,int self,int phase,int[] frame,long localAt);
    private static native byte[] captureRestartObjectives(int count,int sequence);
    private static native int[] pollRestartProgress(int count,int self,int phase,byte[] objectiveFrame,long localAt);
    private static native int[] pollRestartGapProgress(int count,int self,int phase,byte[] objectiveFrame,long localAt);
    private static native int[] pollRestartNpcOnly(int count,int self,int phase,int[] npcFrame,long at);
    private static native int[] pollRestartNpcApplication(int count,int self,int phase,long at);
    private static native int[] pollRestartNpcRecovery(int count,int self,int phase,int[] source,long at);
    private static native int[] pollRestartCanonicalObjects(int count,int self,int phase,int[] npc,int[] events,long at);
    private static native int[] captureRestartFourthPart(int count);
    private static native int[] pollRestartMixedObjects(int count,int self,int phase,int[] events,long at);
    private static native int[] pollRestartNpcRebind(int count,int self,int phase,int[] frame,long at);
    private static native int[] pollRestartObjectGap(int count,int self,int phase,int[] frame,long at);
    private static native int[] pollRestartObjectSourceAdvance(int count,int self,int phase,int[] events,int[] npc,long at);
    private static native int[] pollRestartFullNpcPool(int count,int self,int phase,int[] frame,long at);
    private static native int[] pollRestartObjectRing(int count,int self,int phase,int[] events,long at);
    private static native int[] pollRestartEmptyNpcObjects(int count,int self,int phase,int[] npc,int[] events,long at);
    private static native int[] pollRestartLateProgress(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartLateMotion(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartNpcGap(int count,int self,int phase,int[] human,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartPreviousPoseExpiry(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartTurnInPlace(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartSameReceipt(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartIndividualMotion(int count,int self,int phase,int[] human,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartNpcAssembly(int count,int self,int phase,int[] human,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartNpcConvergence(int count,int self,int phase,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartObjectiveConvergence(int count,int self,int phase,byte[] objectives,long at);
    private static native int[] pollRestartCrossSourceOrder(int count,int self,int phase,int[] human,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartPendingProgressEvents(int count,int self,int phase,int[] events,byte[] objectives,long at);
    private static native int[] pollRestartObjectiveStateOnly(int count,int self,int phase,byte[] objectives,long at);
    private static native int[] pollRestartNpcHealthOnly(int count,int self,int phase,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartStationaryHumanRefresh(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartHumanFlagsOnly(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartNpcPositionOnly(int count,int self,int phase,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartStationaryNpcRefresh(int count,int self,int phase,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartObjectiveCounterOnly(int count,int self,int phase,byte[] objectives,long at);
    private static native int[] pollRestartPendingProgressHuman(int count,int self,int phase,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartPendingProgressNpc(int count,int self,int phase,int[] npc,byte[] objectives,long at);
    private static native int[] pollRestartOverlappingAssemblies(int count,int self,int phase,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartTripleSourceOverlap(int count,int self,int phase,int[] human,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartPendingDualWorldEvents(int count,int self,int phase,int[] events,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartNpcMembershipEventSuffix(int count,int self,int phase,int[] events,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartHostTurnEventSuffix(int count,int self,int phase,int[] events,int[] human,byte[] objectives,long at);
    private static native int[] pollRestartObjectiveCompletionEventBacklog(int count,int self,int phase,int[] events,byte[] objectives,long at);
    private static native int[] pollRestartFullNpcCompletionEventBacklog(int count,int self,int phase,int[] events,int[] npc,int remaining,byte[] objectives,long at);
    private static native int[] pollRestartSimultaneousGuestMotionEventBacklog(int count,int self,int phase,int[] events,int[] human,byte[] objectives,long at);
    private static int[] storyWords(RoomStoryWire.Ticket ticket){
        final ByteBuffer session=ByteBuffer.wrap(ticket.session());
        return new int[]{session.getInt(),session.getInt(),session.getInt(),session.getInt(),
            (int)(ticket.token>>>32),(int)ticket.token,(int)ticket.rosterRevision,ticket.mission,
            ticket.stage,ticket.sceneEpoch,ticket.participants};
    }
    private static RoomStoryWire.Ticket storyTicket(int[] words)throws Exception{
        check(words!=null&&words.length==11,"Complete native story scope");
        final byte[] session=ByteBuffer.allocate(16).putInt(words[0]).putInt(words[1])
            .putInt(words[2]).putInt(words[3]).array();
        return new RoomStoryWire.Ticket(session,((long)words[4]<<32)|(words[5]&0xffffffffL),
            words[6]&0xffffffffL,words[7],words[8],words[9],words[10]);
    }
    private static byte[][] objectiveIds(){
        final byte[][] ids=new byte[27][8];
        for(int i=0;i<ids.length;i++)
            ids[i]=new byte[]{(byte)(128+i),7,2,5,3,9,1,4};
        return ids;
    }
    private static byte[] objectiveRecords(int sequence){
        final byte[][] ids=objectiveIds();
        final ByteBuffer rows=ByteBuffer.allocate(16*ids.length)
            .order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            rows.put(ids[i]).putInt(100*i+sequence).putInt((i+sequence)%4);
        return rows.array();
    }
    private static byte[] objectiveEnvelope(RoomObjectiveChunks.Snapshot selected){
        final RoomStoryWire.Ticket scope=selected.ticket;
        final byte[] records=selected.records();
        return ByteBuffer.allocate(36+records.length).put(scope.session())
            .putLong(scope.token).putInt((int)scope.rosterRevision)
            .put((byte)scope.mission).putShort((short)scope.stage)
            .putInt(scope.sceneEpoch).put((byte)scope.participants).put(records).array();
    }
    // Independently sampled synthetic NPC values, never derived from
    // the human pad or treated as evidence of a combat outcome.
    private static native int[] captureSparseHostNpcs(int count,int frame,int serial,int stage);
    private static int[] npcFixture(int count,RoomStoryWire.Ticket ticket,int tick)throws Exception{
        final boolean successor=ticket.stage==2,restart=ticket.mission==1&&ticket.stage==0;
        final int[] captured=captureSparseHostNpcs(count,restart?(tick==1?3:tick==2?6:9):1+(successor?3:4)*(tick-1),tick,ticket.stage);
        final int wanted=restart?2:successor?(tick==1?2:1):(tick==1?25:tick==2?2:0);
        check(captured!=null&&captured.length==14+6*wanted&&
            captured[11]==tick&&captured[12]==wanted&&captured[13]==7,
            "Native host NPC capture and retained synthetic source age");
        final byte[] session=ByteBuffer.allocate(16).putInt(captured[0])
            .putInt(captured[1]).putInt(captured[2]).putInt(captured[3]).array();
        final RoomStoryWire.Ticket capturedTicket=new RoomStoryWire.Ticket(session,
            ((long)captured[4]<<32)|(captured[5]&0xffffffffL),
            captured[6]&0xffffffffL,captured[7],captured[8],captured[9],captured[10]);
        check(capturedTicket.same(ticket),"Independent native NPC capture ticket");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int i=0;i<wanted;i++){
            final int at=14+6*i,slot=restart?(tick==3?(i==0?5:17):
                tick==4?(i==0?17:29):(i==0?5:22)):successor?(tick==1&&i==0?3:19):
                (tick==1?i:i==0?0:24);
            final int health=restart?(tick==3&&slot==5?0:
                (tick==4?3800:tick==3?4200:tick==2?5500:6000)-slot):successor?(tick==1?8000-slot:0):
                (tick==1?10000-slot:slot==0?9500:0);
            final int flags=(restart&&tick==3&&slot==5)||(!restart&&tick==2&&slot==(successor?19:24))?1:0;
            final int[] expected={slot,(restart?(tick==4?850:tick==3?800:tick==2?750:700):successor?400:100)+slot,
                (restart?-800:successor?-500:-200)-slot,(restart?900:successor?600:300)+slot,health,flags};
            for(int k=0;k<6;k++)check(captured[at+k]==expected[k],
                "Independent host quantization and NPC inclusion oracle");
            rows.add(new RoomNpcWorldWire.Npc(captured[at],captured[at+1],captured[at+2],
                captured[at+3],captured[at+4],captured[at+5]));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(capturedTicket,tick,rows);
        check(chunks.size()==(!restart&&!successor&&tick==1?2:1),"Actual NPC chunk split");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk second=chunks.size()==2?RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1)))):null;
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(first,second);
        check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==rows.size(),
            "Actual NPC codec and complete world");
        final int[] packed=new int[3+6*world.npcs.size()];
        packed[0]=world.epoch;packed[1]=world.tick;packed[2]=world.npcs.size();
        int at=3;
        for(int i=0;i<rows.size();i++){
            final RoomNpcWorldWire.Npc n=world.npcs.get(i),expected=rows.get(i);
            check(n.slot==expected.slot&&n.xCm==expected.xCm&&n.yCm==expected.yCm&&
                n.zCm==expected.zCm&&n.healthCenti==expected.healthCenti&&n.flags==expected.flags,
                "Exact completed NPC row");
            final int[] fields={n.slot,n.xCm,n.yCm,n.zCm,n.healthCenti,n.flags};
            for(int value:fields)packed[at++]=value;
        }
        return packed;
    }
    private static native int[] intermittentGuestWorld(int count,int tick,
        int[] envelope,long localAt);
    private static int checkIntermittent(int count,int step,int[] expectedFrame,long receipt,int[] result){
        final int[] ticks={1,2,3,3,3,9,10,11};
        final int mask=((1<<count)-1)&~2;
        final boolean shown=step==2||step==3||step==7;
        final int[] header={ticks[step],step==4?0:1,shown?mask:0,
            step==2||step==7?mask:0,step==4?mask:0,0,step==3?0:1,
            shown?ticks[step]:0,step<5?1:2,shown?count-1:0};
        check(result!=null&&result.length==17+(shown?12*(count-1):0),
            "Independent intermittent guest output");
        int at=0;
        for(int value:header)check(result[at++]==value,"Intermittent guest state "+step);
        if(shown){
            check(expectedFrame!=null,"Expected current guest projection");
            for(int id=1;id<=count;id++){
                if(id==2)continue;
                final int start=4+6*(id-1);
                for(int k=0;k<6;k++)
                    check(result[at++]==expectedFrame[start+k],"Intermittent guest current body row");
            }
        }
        final int currentTick=shown?ticks[step]:0;
        final int sampleAt=shown?(int)receipt:0;
        final int[] sampleHeader={currentTick,currentTick,sampleAt,sampleAt,sampleAt,
            shown?count-1:0,step==7?1:0};
        for(int value:sampleHeader)
            check(result[at++]==value,"No expired source in cosmetic display provenance");
        if(shown)for(int id=1;id<=count;id++){
            if(id==2)continue;
            final int start=4+6*(id-1);
            for(int k=0;k<6;k++)
                check(result[at++]==expectedFrame[start+k],"Held exact current display endpoint");
        }
        check(at==result.length,"Complete intermittent guest output");
        return shown?count-1:0;
    }
    private static int expectedPadAxis(int value){
        // Sparse fixture uses zero or magnitude 200, 300, 400 only.
        // Independent expected signed quantization-bin representative.
        if(value==0)return 0;
        check(Math.abs(value)>=200&&Math.abs(value)<=400,"Sparse fixture axis domain");
        return Integer.signum(value)*((Math.abs(value)*32768+999)/1000);
    }
    // Offline peer queue slots: same monitor and actual existing queue
    // selection/heartbeat helpers, no Server/Peer/socket or writer thread.
    private static final class FixtureWorldQueue {
        final Object monitor;
        final ArrayBlockingQueue<byte[]> control=new ArrayBlockingQueue<>(4);
        final AtomicReference<RoomTls.HostWorldPublication> latest=new AtomicReference<>();
        FixtureWorldQueue(Object monitor){this.monitor=monitor;}
        RoomTls.HostWorldPublication offer(RoomTls.HostWorldPublication frame){
            synchronized(monitor){return latest.getAndSet(frame);}
        }
        RoomTls.HostWorldPublication take(){
            return RoomTls.takeHostWorldFrame(monitor,control,latest);
        }
    }
    // Independent integer-domain expected source values. These are
    // deliberately different from the controller's yaw and intent bits.
    private static int sourceHeight(int id,int tick){
        return 100*id+(tick<4?0:tick<10?17:-125);
    }
    private static int sourceYaw(int id,int tick){
        final int[] first={0,-9000,0,9000,18000};
        final int[] second={0,0,-9000,18000,9000};
        return tick<4?900*id:tick<10?first[id]:second[id];
    }
    private static int sourceFlags(int id,int tick){
        return tick<4?0:(id+(tick<10?0:1))%4;
    }
    // Fixed scenario oracle, derived from the planned source displacements
    // rather than received rows or an implementation of the motion helper.
    // Host first baseline at tick 1; guests first visible at tick 3.
    // A one-off X/Z displacement cannot by itself start a walking clip.
    private static int expectedSparseClip(int count,int self,int id,int tick){
        if(id>count||id==self||(self!=1&&tick<3))return 0;
        if(id==1)return 1; // isolated planar changes, no two-sample streak
        final boolean walking=id==2?
            tick>=(self==1?3:7):
            tick>=(self==1?4:5)&&tick<=7;
        return walking?2:1;
    }
    // Compare detached display samples against the independent source
    // coordinate oracle and expected receiver-local interval, not the
    // returned native absolute body rows. Integer division truncates
    // toward zero for signed displacement.
    private static int between(int a,int b,long elapsed,long span){
        return span==0?b:(int)(a+((long)b-a)*elapsed/span);
    }
    private static int betweenYaw(int a,int b,long elapsed,long span){
        if(span==0||elapsed==span)return b;
        int delta=b-a;
        if(Math.abs(delta)>18000)delta-=Integer.signum(delta)*36000;
        int yaw=between(a,a+delta,elapsed,span);
        return yaw>18000?yaw-36000:yaw< -18000?yaw+36000:yaw;
    }
    private static int verifySparseSample(int[] result,int index,int count,int self,
        int tick,long receipt,long previousReceipt,int[] oldX,int[] oldY,
        int[] newX,int[] newY){
        final boolean visible=self==1||tick>=3;
        final boolean first=tick==(self==1?1:3);
        final int from=visible?(first?tick:tick-1):0;
        final long start=visible?(first?receipt:previousReceipt):0;
        final long end=visible?receipt:0;
        final long chosen=visible?(first||tick==11?end:(start+end)/2):0;
        final int[] header={from,visible?tick:0,(int)start,(int)end,
            (int)chosen,visible?count-1:0};
        for(int value:header)
            check(result[index++]==value,"Exact display interval and provenance");
        if(!visible)return index;
        final long elapsed=chosen-start,span=end-start;
        for(int id=1;id<=count;id++){
            if(id==self)continue;
            final int x=id==1?77:newX[id],y=id==1?-88:newY[id];
            final int oldx=first||id==1?x:oldX[id];
            final int oldy=first||id==1?y:oldY[id];
            final int[] row={id,between(oldx,x,elapsed,span),
                between(oldy,y,elapsed,span),
                between(sourceHeight(id,from),sourceHeight(id,tick),elapsed,span),
                betweenYaw(sourceYaw(id,from),sourceYaw(id,tick),elapsed,span),
                sourceFlags(id,chosen==end?tick:from)};
            for(int value:row)
                check(result[index++]==value,"Interpolated display row self="+self+
                    " id="+id+" tick="+tick);
        }
        return index;
    }
    // Valid, separately authored synthetic events; actual object codec
    // then the documented 10/14-word JNI value layout. No TLS reader or
    // native object application is modeled by this detached fixture.
    private static int[] objectWords(int count,RoomStoryWire.Ticket ticket,int tick,
        int[] metrics)throws Exception{
        final int seq=tick==1?1:tick==2?2:tick==4?3:tick==11&&ticket.stage==1?4:0;
        if(seq==0)return null;
        final boolean part=ticket.stage==1?seq==2:seq==1;
        final long key=part?RoomObjectEventWire.propKey(ticket.stage==1?7:9,20,14):
            ((long)(10+ticket.stage)<<32)|(0x80000000L+seq);
        final int kind=part?RoomObjectEventWire.PART_DEPLETED:
            seq==3?RoomObjectEventWire.OBJECTIVE:RoomObjectEventWire.ACTIVATED;
        final int state=part?1:seq==3?3:2;
        final RoomObjectEventWire.Event source;
        if(part){
            // Source is independently captured on the committed host, not
            // reconstructed from guest state or the decoded wire event.
            final boolean next=ticket.stage==2;
            final int[] nativePart=captureSparseHostPart(count,ticket.stage,tick);
            final int[] expected={ (next?270:170)+count,0,ticket.stage,
                ticket.sceneEpoch,43,0,(int)ticket.token,ticket.participants,
                next?9:7,(20<<16)|14,next?0:1,next?3:2,next?8:3,
                next?0x40000000:0x3f800000,seq,tick,
                ((count+ticket.stage)&1)!=0?1:2,0x40800000,91 };
            check(java.util.Arrays.equals(nativePart,expected),
                "Independent committed host part capture oracle");
            final long capturedKey=((long)nativePart[8]<<32)|(nativePart[9]&0xffffffffL);
            check(capturedKey==key,"Exact native authored part identity");
            source=RoomObjectEventWire.depletedPart(ticket,nativePart[14],nativePart[15],
                capturedKey,nativePart[10],nativePart[11],nativePart[12],nativePart[13]);
            ++metrics[5];
            ++metrics[nativePart[16]==1?13:14];
            ++metrics[15];
        }else source=new RoomObjectEventWire.Event(ticket,seq,tick,key,kind,state);
        final RoomObjectEventWire.Event event=RoomObjectEventWire.parse(
            RoomWire.decode(RoomObjectEventWire.encode(source)));
        check(event.matches(ticket)&&event.sequence==seq&&event.tick==tick&&
            event.objectKey==key&&event.kind==kind&&event.state==state&&
            (event.part!=null)==part,"Exact valid object event codec");
        // The ordinary RoomSession guest bridge uses this same pure
        // representation after its existing scope and dequeue checks.
        // Compare against authored test values, not decoded event fields.
        final int[] words=RoomObjectEventWire.nativeFrame(event);
        final int[] base={ticket.sceneEpoch,43,0,(int)ticket.token,seq,tick,
            part?(ticket.stage==1?7:9):10+ticket.stage,
            part?(20<<16)|14:Integer.MIN_VALUE+seq,
            part?4:seq==3?3:2,part?1:seq==3?3:2};
        final int[] expected=part?java.util.Arrays.copyOf(base,14):base;
        if(part){
            check(event.part.index==(ticket.stage==2?0:1)&&
                event.part.count==(ticket.stage==2?3:2)&&event.part.definition==(ticket.stage==2?8:3)&&
                event.part.healthBits==(ticket.stage==2?0x40000000:0x3f800000),
                "Exact valid part payload");
            expected[10]=ticket.stage==2?0:1;
            expected[11]=ticket.stage==2?3:2;
            expected[12]=ticket.stage==2?8:3;
            expected[13]=ticket.stage==2?0x40000000:0x3f800000;
        }
        check(java.util.Arrays.equals(words,expected),"Exact ordinary guest JNI event representation");
        ++metrics[part?17:16];
        return words;
    }

    // Authored opaque events with valid fields; ordinary Java wire codec and
    // the same pure native representation used by RoomSession. No TLS send.
    private static int[] restartObjectFrame(RoomStoryWire.Ticket ticket,int seq,int tick,
        int keyHi,int keyLo,int kind,int state)throws Exception{
        final long key=((long)keyHi<<32)|(keyLo&0xffffffffL);
        final RoomObjectEventWire.Event source=new RoomObjectEventWire.Event(
            ticket,seq,tick,key,kind,state);
        final RoomObjectEventWire.Event parsed=RoomObjectEventWire.parse(
            RoomWire.decode(RoomObjectEventWire.encode(source)));
        check(parsed.matches(ticket)&&parsed.part==null&&parsed.sequence==seq&&
            parsed.tick==tick&&parsed.objectKey==key&&parsed.kind==kind&&parsed.state==state,
            "Exact ordinary restart object wire event");
        final int[] frame=RoomObjectEventWire.nativeFrame(parsed);
        final int[] expected={ticket.sceneEpoch,43,0,(int)ticket.token,seq,tick,
            keyHi,keyLo,kind,state};
        check(java.util.Arrays.equals(frame,expected),"Independent restart object JNI oracle");
        return frame;
    }


    private static int[] restartPartFrame(int count,RoomStoryWire.Ticket ticket,int[] metrics)throws Exception{
        final int[] captured=captureRestartPart(count);
        final int[] expected={370+count,1,0,ticket.sceneEpoch,43,0,(int)ticket.token,
            ticket.participants,12,(20<<16)|16,2,4,12,0x40400000,4,5,1,0x40400000,77};
        check(java.util.Arrays.equals(captured,expected),"Independent host restart part capture oracle");
        final long stable=((long)captured[8]<<32)|(captured[9]&0xffffffffL);
        check(stable==RoomObjectEventWire.propKey(12,20,16),"New authored part key");
        final RoomObjectEventWire.Event source=RoomObjectEventWire.depletedPart(ticket,captured[14],
            captured[15],stable,captured[10],captured[11],captured[12],captured[13]);
        final RoomObjectEventWire.Event parsed=RoomObjectEventWire.parse(
            RoomWire.decode(RoomObjectEventWire.encode(source)));
        check(parsed.matches(ticket)&&parsed.kind==RoomObjectEventWire.PART_DEPLETED&&parsed.part!=null&&
            parsed.part.index==2&&parsed.part.count==4&&parsed.part.definition==12&&
            parsed.part.healthBits==0x40400000,"Valid restart part event codec");
        final int[] frame=RoomObjectEventWire.nativeFrame(parsed);
        final int[] words={ticket.sceneEpoch,43,0,(int)ticket.token,4,5,12,(20<<16)|16,
            4,1,2,4,12,0x40400000};
        check(java.util.Arrays.equals(frame,words),"Exact restart part JNI layout");
        ++metrics[0];
        return frame;
    }

    private static void inspectRestartPart(int count,int self,int[] frame,long at,int[] metrics){
        final boolean natural=((count+self)&1)!=0;
        for(int phase=1;phase<=3;phase++){
            final int[] view=pollRestartPart(count,self,phase,phase==1?frame:null,at+6+phase);
            final boolean ready=phase>=2;
            final int[] header={ready?0:1,phase==1?1:phase==2?(natural?3:2):0,
                ready&&!natural?1:0,ready&&natural?1:0,ready&&natural?1:0,
                ready?7:6,ready?1:0,ready&&!natural?1:0,
                ready?0:0x40400000,ready?-1:12,ready?((self&1)!=0?1:2):0,
                ready?0x40400000:0,ready?77:0,phase==2?1:0,5,1};
            check(view!=null&&view.length==16+(phase==2?14:0),"Restart part native result length");
            int cursor=0;
            for(int word:header)check(view[cursor++]==word,"Independent restart part lifecycle and readback");
            if(phase==1){++metrics[1];++metrics[2];}
            if(phase==2){
                for(int word:frame)check(view[cursor++]==word,"Exact ordered consumed restart part");
                ++metrics[3];++metrics[natural?5:4];++metrics[6];++metrics[7];
            }
            if(phase==3)++metrics[8];
            check(cursor==view.length,"Complete restart part result");
        }
    }


    private static int[] restartSecondPartFrame(int count,RoomStoryWire.Ticket ticket,int[] metrics)throws Exception{
        final int[] captured=captureRestartSecondPart(count);
        final int[] expected={370+count,1,0,ticket.sceneEpoch,43,0,(int)ticket.token,
            ticket.participants,12,(20<<16)|16,0,4,21,0x40a00000,5,5,0,-1,0x40800000,33};
        check(java.util.Arrays.equals(captured,expected),"Independent second host part and preserved first/third");
        final long stable=((long)captured[8]<<32)|(captured[9]&0xffffffffL);
        final RoomObjectEventWire.Event source=RoomObjectEventWire.depletedPart(ticket,captured[14],
            captured[15],stable,captured[10],captured[11],captured[12],captured[13]);
        final RoomObjectEventWire.Event parsed=RoomObjectEventWire.parse(RoomWire.decode(RoomObjectEventWire.encode(source)));
        check(parsed.matches(ticket)&&parsed.sequence==5&&parsed.tick==5&&
            parsed.objectKey==RoomObjectEventWire.propKey(12,20,16)&&parsed.part!=null&&
            parsed.part.index==0&&parsed.part.count==4&&parsed.part.definition==21&&
            parsed.part.healthBits==0x40a00000,"Exact valid second part event");
        final int[] frame=RoomObjectEventWire.nativeFrame(parsed);
        final int[] oracle={ticket.sceneEpoch,43,0,(int)ticket.token,5,5,12,(20<<16)|16,
            4,1,0,4,21,0x40a00000};
        check(java.util.Arrays.equals(frame,oracle),"Same authored key, distinct part and ordered sequence");
        ++metrics[0];
        return frame;
    }

    private static void inspectRestartSecondPart(int count,int self,int[] frame,long at,int[] metrics){
        final int natural=((count+self)&1)!=0?1:0;
        for(int phase=1;phase<=2;phase++){
            final int[] view=pollRestartSecondPart(count,self,phase,phase==1?frame:null,at+10+phase);
            final int[] header={0,phase==1?1:0,2-natural,2-natural,natural,natural,7,1,
                0,-1,0,-1,0x40800000,33,0x40400000,77,5,1};
            check(view!=null&&view.length==18+(phase==1?14:0),"Second part native view length");
            int cursor=0;
            for(int word:header)check(view[cursor++]==word,"Same publication, first/second endpoints and intact third/neighbor");
            if(phase==1){
                for(int word:frame)check(view[cursor++]==word,"Ordered second part readback");
                ++metrics[1];++metrics[2];++metrics[3];++metrics[4];++metrics[5];++metrics[6];
            }else ++metrics[7];
            check(cursor==view.length,"Complete second part result");
        }
    }


    // The second source observation is independent of the part transitions.
    // Select and display only complete snapshots during the interleaving.
    private static RoomObjectiveChunks.EncodedSnapshot restartObjectiveUpdate(int count,
        RoomStoryWire.Ticket ticket,byte[][] ids,int[] metrics)throws Exception{
        final byte[] captured=captureRestartObjectives(count,2);
        check(captured!=null&&captured.length==36+27*16,"Independent second objective capture");
        final ByteBuffer in=ByteBuffer.wrap(captured);
        final byte[] session=new byte[16];in.get(session);
        final RoomStoryWire.Ticket scope=new RoomStoryWire.Ticket(session,in.getLong(),
            in.getInt()&0xffffffffL,in.get()&255,in.getShort()&65535,in.getInt(),in.get()&255);
        final byte[] records=new byte[in.remaining()];in.get(records);
        final ByteBuffer expected=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++){
            final boolean changed=i%3==0;
            final int oldState=(i+1)%4;
            expected.put(ids[i]).putInt(2000+2*i+(changed?7:0))
                .putInt(changed?Math.min(3,oldState+1):oldState);
        }
        check(scope.same(ticket)&&java.util.Arrays.equals(records,expected.array()),
            "Independent second objective counters and descriptors");
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(scope,2,records);
        check(update.partCount()==2,"Valid second multipart objective source");
        ++metrics[0];metrics[1]+=27;
        return update;
    }

    private static void inspectRestartObjectiveUpdate(int count,int self,int phase,
        RoomStoryWire.Ticket ticket,RoomObjectiveChunks.Snapshot snapshot,byte[][] ids,long at,
        int[] metrics){
        final boolean newer=phase==4;
        check(snapshot!=null&&snapshot.ticket.same(ticket)&&snapshot.sequence==(newer?2:1),
            "Complete selected objective sequence while object stream continues");
        final int[] view=pollRestartProgress(count,self,phase,objectiveEnvelope(snapshot),at+(newer?13:10));
        final int[] header={1,1,1,1,1,27,5,1,(int)at,count-1};
        check(view!=null&&view.length==10+27*10,"Complete independent presentation on same canonical pair");
        int cursor=0;
        for(int word:header)check(view[cursor++]==word,"Unchanged eligible battle and body source");
        for(int i=0;i<ids.length;i++){
            final boolean changed=newer&&i%3==0;
            final int oldState=(i+1)%4;
            for(byte value:ids[i])check(view[cursor++]==(value&255),"Same authored objective identity");
            check(view[cursor++]==2000+2*i+(changed?7:0)&&
                view[cursor++]==(changed?Math.min(3,oldState+1):oldState),
                "Atomic complete objective values, never mixed fragment data");
            ++metrics[newer?5:4];
            if(newer)++metrics[changed?6:7];
        }
        check(cursor==view.length,"Complete objective update result");
        ++metrics[newer?3:2];++metrics[8];++metrics[9];
    }



    private static RoomObjectiveChunks.EncodedSnapshot captureGapObjectiveUpdate(int count,
        RoomStoryWire.Ticket ticket,byte[][] ids,int[] metrics)throws Exception{
        final byte[] captured=captureRestartObjectives(count,3);
        check(captured!=null&&captured.length==36+27*16,"New independent objective source during gap");
        final ByteBuffer in=ByteBuffer.wrap(captured);
        final byte[] session=new byte[16];in.get(session);
        final RoomStoryWire.Ticket scope=new RoomStoryWire.Ticket(session,in.getLong(),
            in.getInt()&0xffffffffL,in.get()&255,in.getShort()&65535,in.getInt(),in.get()&255);
        final byte[] records=new byte[in.remaining()];in.get(records);
        final ByteBuffer expected=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            expected.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:0))
                .putInt(i%3!=2?Math.min(3,(i+1)%4+1):(i+1)%4);
        check(scope.same(ticket)&&java.util.Arrays.equals(records,expected.array()),
            "Independent third source changes nine additional records");
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(scope,3,records);
        check(update.partCount()==2,"Valid complete third objective selection");
        ++metrics[0];metrics[1]+=27;
        return update;
    }

    private static void inspectGapProgress(int count,int self,int phase,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Snapshot selected,byte[][] ids,long at,int[] metrics){
        check(selected!=null&&selected.ticket.same(ticket)&&selected.sequence==(phase==1?2:3),
            "Complete selection survives source gap");
        final int[] view=pollRestartGapProgress(count,self,phase,objectiveEnvelope(selected),at+4);
        final boolean visible=phase>=4;
        final int shown=visible?1:0;
        final int human=phase==1?5:phase==5?8:phase==6?9:phase+4,npc=phase==1?1:2;
        final int[] header={shown,shown,shown,shown,shown,visible?27:0,human,npc,
            visible?human:0,visible?npc:0,visible?ticket.participants&~(1<<(self-1)):0,
            visible?(1<<5)|(1<<22):0,visible?0:1,7};
        check(view!=null&&view.length==14+(visible?270:0),"Absolute presentation across receipt gap");
        int pos=0;
        for(int word:header)check(view[pos++]==word,"Objective completion never authorizes stale source");
        if(!visible)++metrics[2];
        else{
            ++metrics[phase==4?4:phase==5?5:6];
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[pos++]==(value&255),"Exact descriptor in recovered presentation");
                check(view[pos++]==2000+2*i+(i%3==0?7:i%3==1?11:0)&&
                    view[pos++]==(i%3!=2?Math.min(3,(i+1)%4+1):(i+1)%4),
                    "Latest complete objective values after recovery, not pre-gap snapshot");
                ++metrics[7];
            }
        }
        check(pos==view.length,"Complete recovered progress result");
        ++metrics[8];
    }

    private static void restartRecovery(int count,RoomStoryWire.Ticket ticket,List<RoomWire.Player> players,
        int[] metrics,int[] appearanceMetrics,int[][][] assignments,RoomObjectiveChunks.Assembler[] readers,
        byte[][] ids,long[] objectiveClock,int[] progressMetrics,RoomObjectiveChunks.Snapshot[] gapSelections)throws Exception{
        final int[] captured=captureRestartGapPart(count);
        final int[] oracle={ticket.sceneEpoch,43,0,(int)ticket.token,6,6,12,(20<<16)|16,
            4,1,1,4,33,0x40800000};
        check(java.util.Arrays.equals(captured,oracle),"Independent third part source after first two consumed");
        final long key=((long)captured[6]<<32)|(captured[7]&0xffffffffL);
        final RoomObjectEventWire.Event event=RoomObjectEventWire.depletedPart(ticket,captured[4],
            captured[5],key,captured[10],captured[11],captured[12],captured[13]);
        final int[] frame=RoomObjectEventWire.nativeFrame(RoomObjectEventWire.parse(
            RoomWire.decode(RoomObjectEventWire.encode(event))));
        check(java.util.Arrays.equals(frame,oracle),"Exact valid third part transport");
        ++metrics[0];
        int[] npcs=null;
        RoomObjectiveChunks.EncodedSnapshot gapUpdate=null;
        for(int phase=1;phase<=5;phase++){
            final int tick=phase+4;
            RoomWorldSnapshotWire.Snapshot snapshot=null;
            int[] host=null;
            final int n=4+6*count;
            if(phase>=2&&phase<=4){
                host=captureRestartRecovery(count,tick);
                check(host!=null&&host.length==3+(count-1)*n&&host[0]==0&&host[1]==tick&&
                    host[2]==7200000+1000*count+10*tick,"Ordinary fresh post-gap host readback without stale controls");
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++){
                    final int i=3+4+6*(id-1);
                    final int x=id==1?77:4*expectedPadAxis(100*id),y=id==1?-88:-x;
                    final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int k=0;k<6;k++)check(host[i+k]==expected[k],"Independent neutral host source pose");
                    rows.add(new RoomWorldSnapshotWire.Avatar(host[i],host[i+1],host[i+2],
                        host[i+3],host[i+4],host[i+5]));
                }
                snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(RoomWorldSnapshotWire.encode(
                    RoomWorldSnapshotWire.create(ticket,tick,rows))));
                check(snapshot.matches(ticket)&&snapshot.tick==tick,"Fresh complete canonical frame");
                ++metrics[1];
            }
            if(phase==2){
                npcs=npcFixture(count,ticket,2);++metrics[2];
                gapUpdate=captureGapObjectiveUpdate(count,ticket,ids,progressMetrics);
            }
            for(int self=2;self<=count;self++){
                int[] packed=null;
                if(snapshot!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                    for(int i=0;i<n;i++)check(packed[i]==host[3+n*(self-2)+i],"Exact new guest perspective");
                }
                final long at=900000L+10000L*count+1000L*self+240+120+10*(phase-1);
                final int[] view=pollRestartRecovery(count,self,phase,phase==1?frame:null,packed,
                    phase==2?npcs:null,at);
                final int natural=((count+self)&1)!=0?1:0;
                final int[] header={phase<=3?1:0,phase>=4?1:0,phase<=3?1:phase==4?2:0,
                    phase==5?8:tick,phase==1?1:2,phase==1?0:1,phase==1?0:1,
                    2-natural+(phase>=4?1:0),7,phase>=4?0:0x40800000,phase>=4?-1:33,
                    0,0,0x40400000,77,1};
                final boolean shown=phase>=4;
                check(view!=null&&view.length==28+(phase==4?14:0)+(shown?10*(count-1):0),
                    "Recovery result and independent display size");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,"Expired or requalified pair, unchanged local publication");
                if(phase==1)++metrics[3];
                if(phase==2||phase==3)++metrics[4];
                if(phase==4){
                    for(int word:frame)check(view[cursor++]==word,"Original retained ordered part applied once");
                    ++metrics[5];++metrics[6];
                }
                if(phase==5)++metrics[7];
                final int others=ticket.participants&~(1<<(self-1));
                final int receipt=shown?(int)(at-(phase==5?10:0)):0;
                final int[] appearance={shown?others:0,phase==1?others:0,phase==4?others:0,0,
                    phase==5?0:1,shown?8:0,shown?8:0,shown?8:0,receipt,shown?count-1:0,
                    shown?1:0,receipt};
                for(int word:appearance)check(view[cursor++]==word,"Retire once, requalify without old interpolation");
                if(phase<=3){++appearanceMetrics[0];if(phase==1)++appearanceMetrics[1];}
                else{
                    ++appearanceMetrics[phase==4?2:3];++appearanceMetrics[4];
                    for(int id=1;id<=count;id++)if(id!=self){
                        final int x=id==1?77:4*expectedPadAxis(100*id),y=id==1?-88:-x;
                        final int[] row={id,x,y,sourceHeight(id,8),sourceYaw(id,8),sourceFlags(id,8),200+11*id};
                        for(int word:row)check(view[cursor++]==word,"Exact recovered current pose and generation");
                        final int blank=view[cursor++],donor=view[cursor++],clip=view[cursor++];
                        check(blank>=0&&blank<32&&donor>=0&&donor<32&&blank!=donor&&clip==1,
                            "Independent pinned appearance and idle baseline");
                        if(phase==4)assignments[self][id]=new int[]{blank,donor};
                        else check(java.util.Arrays.equals(assignments[self][id],new int[]{blank,donor}),
                            "Same pinned resources on quiet poll");
                        ++appearanceMetrics[5];
                    }
                }
                check(cursor==view.length,"Complete recovery result");
                final RoomObjectiveChunks.Assembler reader=readers[self];
                if(phase==2){
                    final RoomObjectiveChunks.Snapshot prior=reader.latest(ticket);
                    check(prior!=null&&prior.sequence==2&&gapUpdate!=null,"Prior completed objective selection");
                    objectiveClock[0]+=1000000L;
                    check(reader.accept(ticket,gapUpdate.body(0))==RoomObjectiveChunks.Result.PENDING&&
                        reader.latest(ticket)==prior,"Partial third source keeps complete previous selection");
                    objectiveClock[0]+=1000000L;
                    check(reader.accept(ticket,gapUpdate.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                        "New complete objective while world still unqualified");
                    gapSelections[self]=reader.latest(ticket);
                    check(gapSelections[self]!=null&&gapSelections[self].sequence==3,"New complete sequence");
                    ++progressMetrics[3];
                }
                if(phase>=2)check(reader.latest(ticket)==gapSelections[self],
                    "No new objective publication required for recovered presentation");
                inspectGapProgress(count,self,phase,ticket,reader.latest(ticket),ids,at,progressMetrics);
            }
        }
    }


    private static void restartResumedInput(int count,RoomStoryWire.Ticket ticket,List<RoomWire.Player> players,
        int[] metrics,int[] appearanceMetrics,int[][][] assignments,RoomObjectiveChunks.Assembler[] readers,
        byte[][] ids,int[] progressMetrics,RoomObjectiveChunks.Snapshot[] gapSelections)throws Exception{
        final int remote=ticket.participants&~1;
        for(int phase=1;phase<=2;phase++){
            final int[] cleared=pollRestartResumedInput(count,phase,null,400000L+1000L*count+690+phase);
            final int[] header={1,0,0,phase==1?remote:0,0,ticket.sceneEpoch,ticket.participants,3};
            check(cleared!=null&&cleared.length==8+9*(count-1),"One expired input clear, then ordinary idle");
            int i=0;
            for(int word:header)check(cleared[i++]==word,"Existing control consumer after elapsed gap");
            while(i<cleared.length)check(cleared[i++]==0,"Missing report is not a synthetic release");
            ++metrics[phase-1];
        }
        final int[] envelope=new int[13+9*(count-1)];
        final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
            ticket.sceneEpoch,count-1};
        System.arraycopy(prefix,0,envelope,0,13);
        int pos=13;
        for(int self=2;self<=count;self++){
            final long at=800000L+10000L*count+1000L*self+600;
            final int[] absent=captureRestartResumedPad(count,self,1,null,at);
            check(absent!=null&&absent.length==10&&absent[0]==0&&absent[2]==-1,
                "Expired old local physical report");
            for(int i=3;i<10;i++)check(absent[i]==0,"No old controls survive");
            ++metrics[2];
            final boolean moving=(self&1)!=0;
            final int[] raw=moving?new int[]{-16384,8192,-700*self,800*self,255,0}:new int[6];
            final int[] fresh=captureRestartResumedPad(count,self,2,raw,at+10);
            final int[] expected={1,absent[1]+1,1,moving?-500:0,moving?250:0,
                moving?-700*self:0,moving?800*self:0,0,moving?1:0,moving?1:0};
            check(java.util.Arrays.equals(fresh,expected),"Independent new local report or explicit connected neutral");
            final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                RoomHumanInputWire.encode(ticket,2,fresh[3],fresh[4],moving?-400*self:0,
                    fresh[5],fresh[6],fresh[7]!=0,fresh[8]!=0)));
            check(input.matches(ticket)&&input.sequence==2&&!input.fire,"Same committed ticket, next sequence");
            final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
            System.arraycopy(row,0,envelope,pos,9);pos+=9;
            ++metrics[3];++metrics[moving?5:4];
        }
        check(pos==envelope.length,"All next sequence rows");
        final int[] view=pollRestartResumedInput(count,3,envelope,400000L+1000L*count+700);
        final int n=4+6*count;
        check(view!=null&&view.length==10+19*(count-1)+n*(count-1),"Resumed host controls and readback size");
        pos=0;
        final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3};
        for(int word:header)check(view[pos++]==word,"All independently fresh peers, same lifecycle");
        for(int id=2;id<=count;id++){
            final boolean moving=(id&1)!=0;
            final int[] row={id,2,ticket.sceneEpoch,moving?-500:0,moving?250:0,moving?-400*id:0,
                moving?2:0,moving?-700*id:0,moving?800*id:0};
            for(int word:row)check(view[pos++]==word,"Exact accepted sequence 2 command");
        }
        for(int id=2;id<=count;id++){
            final boolean moving=(id&1)!=0;
            final int[] pad={1,id-1,2,moving?-16384:0,moving?8192:0,moving?-700*id:0,
                moving?800*id:0,moving?255:0,0,moving?-400*id:0};
            for(int word:pad)check(view[pos++]==word,"Resumed pad does not retain prior trigger or axes");
            ++metrics[6];
        }
        check(view[pos++]==9&&view[pos++]==7200000+1000*count+90,"New scheduler source receipt");
        final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
        final int[][] expected=new int[5][];
        for(int id=1;id<=count;id++){
            final boolean moving=id>1&&(id&1)!=0;
            final int base=id==1?77:4*expectedPadAxis(100*id);
            final int x=base+(moving?-16384:0);
            final int y=id==1?-88:-base+(moving?8192:0);
            expected[id]=new int[]{id,x,y,sourceHeight(id,9),sourceYaw(id,9),sourceFlags(id,9)};
            final int at=pos+4+6*(id-1);
            for(int k=0;k<6;k++)check(view[at+k]==expected[id][k],"Independent scheduler position oracle");
            rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                view[at+3],view[at+4],view[at+5]));
        }
        final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,9,rows))));
        check(snapshot.matches(ticket)&&snapshot.tick==9,"Exact new canonical source");
        ++metrics[7];
        for(int self=2;self<=count;self++){
            final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                ticket.rosterRevision,"Sparse",players)));
            final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
            for(int word:packed)check(view[pos++]==word,"Exact native and Java guest perspective");
            final long at=900000L+10000L*count+1000L*self+410;
            final int[] received=consumeRestartResumedWorld(count,self,packed,at);
            final int[] guestHeader={9,2,(int)at,count-1,2,3-(((count+self)&1)!=0?1:0),7,0,3};
            check(received!=null&&received.length==33+16*(count-1),"New qualified battle and sampled appearance");
            int i=0;
            for(int word:guestHeader)check(received[i++]==word,"Existing coherent source and stable part state");
            for(int id=1;id<=count;id++)if(id!=self){
                for(int word:expected[id])check(received[i++]==word,"Fresh actual host readback, no self row");
                ++metrics[9];
            }
            for(int slot:new int[]{5,22}){
                final int[] npc={slot,750+slot,-800-slot,900+slot,5500-slot,0};
                for(int word:npc)check(received[i++]==word,"Retained independent current NPC source");
            }
            final int others=ticket.participants&~(1<<(self-1));
            final int[] appearance={others,0,0,others&4,0,9,8,9,(int)at-20,(int)at,(int)at-10,count-1};
            for(int word:appearance)check(received[i++]==word,"Same identities and fresh post-gap interpolation window");
            ++appearanceMetrics[6];
            for(int id=1;id<=count;id++)if(id!=self){
                final boolean moving=id==3;
                final int x=id==1?77:4*expectedPadAxis(100*id);
                final int y=id==1?-88:-x;
                final int[] sampled={id,x+(moving?-8192:0),y+(moving?4096:0),
                    sourceHeight(id,8),sourceYaw(id,8),sourceFlags(id,8),200+11*id,
                    assignments[self][id][0],assignments[self][id][1],1};
                for(int word:sampled)check(received[i++]==word,"Exact midpoint, same resources and idle hysteresis");
                ++appearanceMetrics[7];
                if(moving)++appearanceMetrics[8];
            }
            check(i==received.length,"Complete resumed perspective");
            check(readers[self].latest(ticket)==gapSelections[self],"Same complete objective selection during resumed input");
            inspectGapProgress(count,self,6,ticket,readers[self].latest(ticket),ids,at,progressMetrics);
            ++metrics[8];++metrics[10];
        }
        check(pos==view.length,"Complete host resumed input readback");
    }



    private static void inspectRestartNpcApplication(int count,int self,int phase,int[] npc,int[] metrics){
        final int at=900000+10000*count+1000*self+410;
        final boolean eligible=phase<=3,waiting=phase==2||phase==3;
        final int[] view=pollRestartNpcApplication(count,self,phase,at+
            (phase==1?5:phase==2?26:phase==3?71:82));
        final int[] header={waiting?1:0,eligible?1:0,eligible?1:0,eligible?0:1,
            2*Math.min(phase,3),2*Math.min(phase,3),0,9,phase==4?4:phase+1,
            phase==2?17:phase==3?29:255,0,8989,7,0};
        check(view!=null&&view.length==14+(eligible?18:0),"Canonical application result");
        int cursor=0;
        for(int word:header)check(view[cursor++]==word,
            "No partial apply, independent identity wait, exact readback and no repeat");
        if(waiting){++metrics[1];++metrics[2];}
        if(phase==1)++metrics[0];
        if(eligible){
            ++metrics[3];++metrics[4];
            final int[] rows=phase==1?new int[]{5,755,-805,905,5495,0,
                22,772,-822,922,5478,0}:java.util.Arrays.copyOfRange(npc,3,npc.length);
            check(rows.length==12,"Two current NPC records");
            for(int i=0;i<2;i++){
                final int slot=rows[6*i];
                for(int k=0;k<6;k++)check(view[cursor++]==rows[6*i+k],"Exact synthetic local NPC readback");
                check(view[cursor++]==0x700000+self*0x10000+slot*0x100&&
                    view[cursor++]==100+slot+10*self&&view[cursor++]==
                    ((phase==2&&slot==5)||(phase==3&&slot==17)?2:1),
                    "Locally resolved actor and generation, no write to removed slots");
                ++metrics[5];
            }
        }else ++metrics[6];
        check(cursor==view.length,"Full canonical apply result");
        ++metrics[7];
    }

    private static void restartNpcOnly(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics,int[] applyMetrics)throws Exception{
        for(int self=2;self<=count;self++)inspectRestartNpcApplication(count,self,1,null,applyMetrics);
        for(int phase=1;phase<=3;phase++){
            final boolean shown=phase<=2;
            final int[] npc=shown?npcFixture(count,ticket,phase+2):null;
            if(shown){++metrics[0];metrics[1]+=npc[2];}
            for(int self=2;self<=count;self++){
                final int at=900000+10000*count+1000*self+410;
                final int others=ticket.participants&~(1<<(self-1));
                final long now=at+(phase==1?25:phase==2?70:81);
                final int[] view=pollRestartNpcOnly(count,self,phase,npc,now);
                final int[] header={9,phase==1?3:4,shown?1:0,1,shown?1:0,
                    shown?count-1:0,shown?2:0,shown?count-1:0,shown?9:0,shown?at:0,
                    shown?others:0,shown?0:others,0,0,at,shown?count-1:0,phase==1?22:5,
                    phase==1?17:29,7};
                check(view!=null&&view.length==19+(shown?12+7*(count-1):0),
                    "Complete independently refreshed NPC view and retained human source");
                int pos=0;
                for(int word:header)check(view[pos++]==word,"NPC update does not accept or refresh a human frame");
                if(shown){
                    ++metrics[2];++metrics[3];++metrics[4];++metrics[6];
                    for(int i=3;i<npc.length;i++)check(view[pos++]==npc[i],"Exact new NPC membership and values");
                    if(phase==1)++metrics[5];
                    for(int id=1;id<=count;id++)if(id!=self){
                        final boolean moving=id==3;
                        final int base=id==1?77:4*expectedPadAxis(100*id);
                        final int x=base+(moving?-16384:0);
                        final int y=id==1?-88:-base+(moving?8192:0);
                        final int[] row={id,x,y,sourceHeight(id,9),sourceYaw(id,9),sourceFlags(id,9),1};
                        for(int word:row)check(view[pos++]==word,"Same human pose and clip, no manufactured movement");
                        ++metrics[7];
                    }
                }else{++metrics[8];++metrics[9];}
                check(pos==view.length&&readers[self].latest(ticket)==selections[self],
                    "No objective selection or object endpoint changed by NPC-only refresh");
                ++metrics[10];
                inspectRestartNpcApplication(count,self,phase+1,npc,applyMetrics);
            }
        }
    }

    // A separate valid post-expiry sequence. Java owns independently authored
    // synthetic host values; neither an engine capture nor a transport claim.
    private static void restartNpcRecovery(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,
        RoomObjectiveChunks.Snapshot[] selections,int[] metrics)throws Exception{
        for(int phase=1;phase<=5;phase++){
            RoomWorldSnapshotWire.Snapshot human=null;
            int[] npc=null;
            if(phase<=3){
                final int tick=9+phase;
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++)
                    rows.add(new RoomWorldSnapshotWire.Avatar(id,1000+10*id+tick,
                        -1200-10*id-tick,300+id,200*id,0));
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(RoomWorldSnapshotWire.encode(
                    RoomWorldSnapshotWire.create(ticket,tick,rows))));
                check(human.matches(ticket)&&human.tick==tick,"New ordinary scoped human source");
            }else{
                final int tick=phase+1;
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                if(phase==5)for(int slot:new int[]{17,29})
                    rows.add(new RoomNpcWorldWire.Npc(slot,950+slot,-980-slot,
                        1000+slot,3500-slot,0));
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,tick,rows);
                check(chunks.size()==1,"Complete empty or returning NPC source");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(
                    RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==rows.size(),
                    "Actual codec retains complete NPC membership");
                npc=new int[3+6*rows.size()];
                npc[0]=world.epoch;npc[1]=world.tick;npc[2]=world.npcs.size();
                int pos=3;
                for(RoomNpcWorldWire.Npc row:world.npcs){
                    final int[] fields={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
                    for(int word:fields)npc[pos++]=word;
                }
                check(pos==npc.length,"Complete source frame");
            }
            for(int self=2;self<=count;self++){
                final int[] source;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    source=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }else source=npc;
                final long base=900000L+10000L*count+1000L*self+410;
                final long now=base+(phase<=3?80+10*phase:phase==4?115:125);
                final int[] view=pollRestartNpcRecovery(count,self,phase,source,now);
                final boolean coherent=phase>=3,returned=phase==5;
                final int[] header={phase<=3?9+phase:12,phase<=3?4:phase+1,
                    coherent?1:0,coherent?1:0,returned?8:6,returned?8:6,
                    0,7,0,returned?2:0};
                check(view!=null&&view.length==10+(returned?18:0),"Canonical recovery readback");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,
                    "Distinct requalification, no replay or synthetic despawn");
                if(phase<=2)++metrics[0];
                else ++metrics[phase-2];
                ++metrics[4];++metrics[6];
                if(returned)for(int slot:new int[]{17,29}){
                    final int[] expected={slot,950+slot,-980-slot,1000+slot,3500-slot,0,
                        0x700000+self*0x10000+slot*0x100,100+slot+10*self,slot==17?3:2};
                    for(int word:expected)check(view[cursor++]==word,"Exact new local NPC readback");
                    ++metrics[5];
                }
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "Objective selection is independent of canonical NPC recovery");
            }
        }
    }

    // One new valid NPC source and six ordered ordinary world events.
    // Local object identity publication is independent of these wire values.
    private static void restartCanonicalObjects(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        final int[] kinds={2,1,3,2,1,3},states={2,1,3,1,1,2};
        final int[] events=new int[60];
        for(int i=0;i<6;i++){
            final int[] frame=restartObjectFrame(ticket,7+i,7+i,14,
                Integer.MIN_VALUE+256+i,kinds[i],states[i]);
            System.arraycopy(frame,0,events,10*i,10);
        }
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot:new int[]{17,30})
            rows.add(new RoomNpcWorldWire.Npc(slot,1050+slot,-1080-slot,
                1100+slot,3200-slot,0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,7,rows);
        check(chunks.size()==1,"Complete new NPC source");
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
        check(world.matches(ticket)&&world.tick==7&&world.npcs.size()==2,"Ordinary NPC codec");
        final int[] npc=new int[15];
        npc[0]=world.epoch;npc[1]=world.tick;npc[2]=world.npcs.size();
        int pos=3;
        for(RoomNpcWorldWire.Npc row:world.npcs){
            final int[] values={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
            for(int word:values)npc[pos++]=word;
        }
        check(pos==npc.length,"Complete NPC frame");
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartCanonicalObjects(count,self,phase,
                phase==1?npc:null,phase==1?events:null,base+125+phase);
            final int pending=phase<=2?6:phase==3?2:0;
            final int applied=phase<=2?0:phase==3?4:6;
            final int probes=phase==1?0:phase==2?1:phase==3?5:7;
            final int objectRows=phase==3?4:phase==4?2:0,npcRows=phase==2?2:0;
            final int[] header={12,7,phase<=3?1:0,pending,phase==1?8:10,
                phase==1?8:10,applied,applied,probes,7,objectRows,npcRows};
            check(view!=null&&view.length==12+8*objectRows+9*npcRows,
                "Canonical ordered application readback");
            int cursor=0;
            for(int word:header)check(view[cursor++]==word,
                "NPC gate, ordered head wait, four-event budget and exact verification");
            if(phase==1){metrics[0]+=6;++metrics[1];}
            if(phase==2){
                ++metrics[2];
                for(int slot:new int[]{17,30}){
                    final int[] expected={slot,1050+slot,-1080-slot,1100+slot,3200-slot,0,
                        0x700000+self*0x10000+slot*0x100,100+slot+10*self,slot==17?4:1};
                    for(int word:expected)check(view[cursor++]==word,"Exact new local NPC row");
                    ++metrics[3];
                }
            }
            for(int i=applied-objectRows;i<applied;i++){
                final int[] expected={i,14,Integer.MIN_VALUE+256+i,kinds[i],states[i],
                    0x900000+self*0x10000+i*0x100,400+10*self+i,1};
                for(int word:expected)check(view[cursor++]==word,"Exact ordered local object readback");
                ++metrics[phase==3?4:5];
            }
            if(phase==5)++metrics[6];
            check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                "Same complete objective selection, no invented progress");
            ++metrics[7];
        }
    }

    // Independent host fixture part observation and ordinary object values.
    // The same canonical coordinator spends one slot on a natural receipt.
    private static void restartMixedObjects(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        final int[] captured=captureRestartFourthPart(count);
        final int[] expectedPart={ticket.sceneEpoch,43,0,(int)ticket.token,16,16,
            12,(20<<16)|16,4,1,3,4,44,0x40c00000};
        check(java.util.Arrays.equals(captured,expectedPart),"Independent fourth host part observation");
        final long key=((long)captured[6]<<32)|(captured[7]&0xffffffffL);
        final RoomObjectEventWire.Event event=RoomObjectEventWire.depletedPart(ticket,captured[4],
            captured[5],key,captured[10],captured[11],captured[12],captured[13]);
        final int[] part=RoomObjectEventWire.nativeFrame(RoomObjectEventWire.parse(
            RoomWire.decode(RoomObjectEventWire.encode(event))));
        check(java.util.Arrays.equals(part,expectedPart),"Exact fourth part codec");
        final int[] events=new int[54];
        final int[] kinds={2,1,3,2},states={2,1,3,1};
        for(int i=0;i<4;i++){
            final int seq=i==3?17:13+i;
            final int[] row=restartObjectFrame(ticket,seq,seq,15,Integer.MIN_VALUE+512+i,kinds[i],states[i]);
            System.arraycopy(row,0,events,i==3?44:10*i,10);
        }
        System.arraycopy(part,0,events,30,14);
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final boolean natural=((count+self)&1)!=0;
            final int written=natural?2:4,observed=natural?2:0;
            final int[] view=pollRestartMixedObjects(count,self,phase,phase==1?events:null,base+130+phase);
            final int rows=phase==1?3:phase==2?1:0;
            final int[] header={12,7,phase==1?1:0,phase==1?1:0,
                10,10,phase==1?3:4,phase==1?3:4,written,written,observed,observed,
                7,0,-1,rows};
            check(view!=null&&view.length==16+8*rows,"Canonical mixed event readback");
            int cursor=0;
            for(int word:header)check(view[cursor++]==word,
                "Natural or leased part completion spends one ordered budget slot");
            for(int i=phase==1?0:3;i<(phase==1?3:phase==2?4:3);i++){
                final int[] expected={i,15,Integer.MIN_VALUE+512+i,kinds[i],states[i],
                    0xa00000+self*0x10000+i*0x100,500+10*self+i,1};
                for(int word:expected)check(view[cursor++]==word,"Exact ordinary object readback");
            }
            if(phase==1){
                metrics[0]+=5;metrics[1]+=3;++metrics[2];++metrics[natural?4:3];
            }else if(phase==2)++metrics[5];else ++metrics[6];
            check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                "Stable objective selection and no duplicate write");
            ++metrics[7];
        }
    }

    // New valid host ticks are independent of the guest's local identity
    // replacement. Numeric actors and generations remain fixture-only.
    private static void restartNpcRebind(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        for(int phase=1;phase<=5;phase++){
            final int tick=phase==1?7:phase<=3?8:9;
            int[] frame=null;
            if(phase==2||phase==4){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{17,30})
                    rows.add(new RoomNpcWorldWire.Npc(slot,
                        (tick==8?1150:1250)+slot,-(tick==8?1180:1280)-slot,
                        (tick==8?1200:1300)+slot,(tick==8?3000:2800)-slot,0));
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,tick,rows);
                check(chunks.size()==1,"Valid complete NPC source after local identity replacement");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==2,"Current ticket");
                frame=new int[15];frame[0]=world.epoch;frame[1]=world.tick;frame[2]=world.npcs.size();
                int p=3;
                for(RoomNpcWorldWire.Npc row:world.npcs){
                    final int[] fields={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
                    for(int word:fields)frame[p++]=word;
                }
                check(p==frame.length,"Complete NPC codec frame");
            }
            for(int self=2;self<=count;self++){
                final long base=900000L+10000L*count+1000L*self+410;
                final boolean quiet=phase==1||phase==3||phase==5;
                final int writes=phase==1?10:phase<=3?12:14;
                final int retired=phase<=2?1:2;
                final int[] view=pollRestartNpcRebind(count,self,phase,frame,base+134+5L*phase);
                final int[] header={12,tick,writes,writes,0,7,quiet?1:0,retired,2};
                check(view!=null&&view.length==9+9*(2+retired),"Current and retired local NPC identities");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,"No old-tick write after local replacement");
                for(int slot:new int[]{17,30}){
                    final boolean initial=(slot==17&&phase==1)||(slot==30&&phase==3);
                    final int actor=0x700000+self*0x10000+slot*0x100+(slot==17?0x100000:0);
                    final int generation=100+slot+10*self+(slot==17?1000:phase>=3?2000:0);
                    final int localWrites=slot==17?(phase==1?0:phase<=3?1:2):
                        (phase==1?1:phase==2?2:phase==3?0:1);
                    final int[] expected={slot,
                        initial?100+slot:(tick==7?1050:tick==8?1150:1250)+slot,
                        initial?-200-slot:-(tick==7?1080:tick==8?1180:1280)-slot,
                        initial?300+slot:(tick==7?1100:tick==8?1200:1300)+slot,
                        initial?4000+slot:(tick==7?3200:tick==8?3000:2800)-slot,
                        0,actor,generation,localWrites};
                    for(int word:expected)check(view[cursor++]==word,"Exact independently replaced local NPC row");
                    if(!quiet)++metrics[4];
                }
                for(int i=0;i<retired;i++){
                    final int slot=i==0?17:30;
                    final int[] expected={slot,(i==0?1050:1150)+slot,-(i==0?1080:1180)-slot,
                        (i==0?1100:1200)+slot,(i==0?3200:3000)-slot,0,
                        0x700000+self*0x10000+slot*0x100,100+slot+10*self,i==0?4:2};
                    for(int word:expected)check(view[cursor++]==word,"Retired fixture record remains unchanged");
                    ++metrics[5];
                }
                if(phase==1)++metrics[0];
                if(phase==3)++metrics[1];
                ++metrics[quiet?2:3];++metrics[6];
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "No objective replacement or invented progress from identity replacement");
            }
        }
    }

    // A valid pending object suffix survives an ordinary source lull.
    // Distinct human/NPC frames requalify the same committed scope.
    private static void restartObjectGap(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,
        RoomObjectiveChunks.Snapshot[] selections,int[] metrics)throws Exception{
        final int[] kinds={2,1,3,2,3},states={2,1,3,1,2};
        final int[] events=new int[50];
        for(int i=0;i<5;i++){
            final int[] row=restartObjectFrame(ticket,18+i,18+i,16,
                Integer.MIN_VALUE+768+i,kinds[i],states[i]);
            System.arraycopy(row,0,events,10*i,10);
        }
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot:new int[]{17,30})
            rows.add(new RoomNpcWorldWire.Npc(slot,1350+slot,-1380-slot,1400+slot,2600-slot,0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,10,rows);
        check(chunks.size()==1,"Complete NPC source in gap recovery");
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
        check(world.matches(ticket)&&world.tick==10&&world.npcs.size()==2,"Independent valid NPC recovery");
        final int[] npc=new int[15];
        npc[0]=world.epoch;npc[1]=world.tick;npc[2]=world.npcs.size();
        int pos=3;
        for(RoomNpcWorldWire.Npc row:world.npcs){
            final int[] values={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
            for(int word:values)npc[pos++]=word;
        }
        check(pos==npc.length,"Complete NPC frame");
        final int[] times={160,189,190,191,192,193};
        for(int phase=1;phase<=6;phase++){
            RoomWorldSnapshotWire.Snapshot human=null;
            if(phase==3||phase==5){
                final int tick=phase==3?13:14;
                final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
                for(int id=1;id<=count;id++)
                    avatars.add(new RoomWorldSnapshotWire.Avatar(id,1400+10*id+tick,
                        -1600-10*id-tick,400+id,300*id,0));
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(RoomWorldSnapshotWire.encode(
                    RoomWorldSnapshotWire.create(ticket,tick,avatars))));
                check(human.matches(ticket)&&human.tick==tick,"Valid distinct human recovery frame");
            }
            for(int self=2;self<=count;self++){
                int[] frame=phase==1?events:phase==4?npc:null;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartObjectGap(count,self,phase,frame,base+times[phase-1]);
                final int objectRows=phase==1?4:phase==5?1:0,npcRows=phase==5?2:0;
                final int[] header={phase<=2?12:phase<=4?13:14,phase<=3?9:10,
                    phase==2?0:1,phase==1||phase>=5?1:0,phase==1?1:phase<=4?0:2,
                    phase<=4?1:0,phase<=4?14:16,phase<=4?14:16,
                    phase<=4?4:5,phase<=4?4:5,phase<=4?4:5,7,objectRows,npcRows};
                check(view!=null&&view.length==14+8*objectRows+9*npcRows,"Retained suffix and recovery readback");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,"No prefix replay or pending event before recovery");
                if(phase==5)for(int slot:new int[]{17,30}){
                    final int[] expected={slot,1350+slot,-1380-slot,1400+slot,2600-slot,0,
                        0x700000+self*0x10000+slot*0x100+(slot==17?0x100000:0),
                        100+slot+10*self+(slot==17?1000:2000),slot==17?3:2};
                    for(int word:expected)check(view[cursor++]==word,"Fresh NPC readback before retained suffix");
                    ++metrics[4];
                }
                for(int i=phase==1?0:4;i<(phase==1?4:phase==5?5:4);i++){
                    final int[] expected={i,16,Integer.MIN_VALUE+768+i,kinds[i],states[i],
                        0xb00000+self*0x10000+i*0x100,600+10*self+i,1};
                    for(int word:expected)check(view[cursor++]==word,"Exact ordered object completion");
                    ++metrics[phase==1?1:3];
                }
                if(phase==1)metrics[0]+=5;
                if(phase>=2&&phase<=4)++metrics[2];
                if(phase==6)++metrics[5];
                ++metrics[6];
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "Unchanged objective selection throughout valid source gap");
            }
        }
    }

    // Independently authored valid new NPC sources arrive at two ordinary
    // object verification boundaries, including the final queued event.
    private static void restartObjectSourceAdvance(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        final int[] kinds={2,3,1},states={2,3,1};
        final int[] events=new int[30];
        for(int i=0;i<3;i++){
            final int[] row=restartObjectFrame(ticket,23+i,23+i,17,
                Integer.MIN_VALUE+1024+i,kinds[i],states[i]);
            System.arraycopy(row,0,events,10*i,10);
        }
        for(int phase=1;phase<=4;phase++){
            int[] npc=null;
            if(phase<=2){
                final int tick=10+phase;
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{17,30})
                    rows.add(new RoomNpcWorldWire.Npc(slot,1350+100*phase+slot,
                        -1380-100*phase-slot,1400+100*phase+slot,2600-200*phase-slot,0));
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,tick,rows);
                check(chunks.size()==1,"Complete valid source at object verification boundary");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==2,"Exact new source tick");
                npc=new int[15];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=world.npcs.size();
                int p=3;
                for(RoomNpcWorldWire.Npc row:world.npcs){
                    final int[] values={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
                    for(int word:values)npc[p++]=word;
                }
                check(p==npc.length,"Exact NPC codec frame");
            }
            for(int self=2;self<=count;self++){
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartObjectSourceAdvance(count,self,phase,
                    phase==1?events:null,npc,base+193+phase);
                final int objectRows=phase==1?1:phase==2?2:0,npcRows=phase==2||phase==3?2:0;
                final int writes=phase==1?16:phase==2?18:20,applied=phase==1?1:3;
                final int[] header={14,phase==1?11:12,phase<=2?1:2,phase==1?2:0,
                    writes,writes,applied,applied,applied,Math.min(phase,2),7,objectRows,npcRows};
                check(view!=null&&view.length==13+8*objectRows+9*npcRows,"Confirmed prefix and newer source");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,
                    "No false canonical completion after accepted source replacement");
                if(npcRows!=0)for(int slot:new int[]{17,30}){
                    final int advance=phase-1;
                    final int[] expected={slot,1350+100*advance+slot,-1380-100*advance-slot,
                        1400+100*advance+slot,2600-200*advance-slot,0,
                        0x700000+self*0x10000+slot*0x100+(slot==17?0x100000:0),
                        100+slot+10*self+(slot==17?1000:2000),
                        (slot==17?3:2)+advance};
                    for(int word:expected)check(view[cursor++]==word,"Apply newer accepted NPC before suffix");
                    ++metrics[4];
                }
                for(int i=phase==1?0:1;i<(phase==1?1:phase==2?3:1);i++){
                    final int[] expected={i,17,Integer.MIN_VALUE+1024+i,kinds[i],states[i],
                        0xc00000+self*0x10000+i*0x100,700+10*self+i,1};
                    for(int word:expected)check(view[cursor++]==word,"Exact confirmed ordered object row");
                    ++metrics[phase==1?1:2];
                }
                if(phase==1)metrics[0]+=3;
                if(phase<=2)++metrics[3];
                if(phase==4)++metrics[5];
                ++metrics[6];
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "No objective replacement during accepted source advance");
            }
        }
    }

    // Complete maximum-size NPC source, actual two-chunk codec, and
    // independent local identity publication for all 32 fixture slots.
    private static int[] fullNpcPoolRow(int tick,int slot){
        final boolean dead=slot%7==0||tick==14&&(slot==17||slot==31);
        final int step=tick==14&&slot%7!=0?100:0;
        return new int[]{slot,1600+step+slot,-1800-step-slot,1900+step+slot,
            dead?0:2400-step-slot,dead?1:0};
    }
    private static void restartFullNpcPool(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        for(int phase=1;phase<=4;phase++){
            final int tick=phase<=2?13:14;
            int[] frame=null;
            if(phase==1||phase==3){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot=0;slot<32;slot++){
                    final int[] v=fullNpcPoolRow(tick,slot);
                    rows.add(new RoomNpcWorldWire.Npc(v[0],v[1],v[2],v[3],v[4],v[5]));
                }
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,tick,rows);
                check(chunks.size()==2,"Maximum valid NPC membership is two chunks");
                final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
                final RoomNpcWorldWire.Chunk second=RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(first,second);
                check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==32,
                    "Complete maximum-size world, no partial list");
                frame=new int[195];frame[0]=world.epoch;frame[1]=world.tick;frame[2]=32;
                int p=3;
                for(int slot=0;slot<32;slot++){
                    final RoomNpcWorldWire.Npc row=world.npcs.get(slot);
                    final int[] values={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
                    check(java.util.Arrays.equals(values,fullNpcPoolRow(tick,slot)),
                        "Exact two-chunk NPC row");
                    for(int word:values)frame[p++]=word;
                }
                check(p==frame.length,"Complete native frame");
            }
            for(int self=2;self<=count;self++){
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartFullNpcPool(count,self,phase,frame,base+197+phase);
                final boolean updated=phase==2||phase==3;
                final int writes=phase==1?20:phase==2?52:84;
                final int[] header={14,tick,phase==1?1:2,32,phase==4?0:32,
                    updated?32:0,writes,writes,0,7,updated?32:0};
                check(view!=null&&view.length==11+(updated?9*32:0),
                    "Maximum batch preflight and exact local readbacks");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,
                    "Missing last identity blocks the entire NPC batch");
                if(frame!=null)metrics[0]+=2;
                if(phase==1)++metrics[1];
                if(updated){
                    ++metrics[2];
                    for(int slot=0;slot<32;slot++){
                        final int[] expected=fullNpcPoolRow(tick,slot);
                        for(int word:expected)check(view[cursor++]==word,"Exact current NPC state");
                        final int actor=0x700000+self*0x10000+slot*0x100+(slot==17?0x100000:0);
                        final int generation=100+slot+10*self+(slot==17?1000:slot==30?2000:0);
                        check(view[cursor++]==actor&&view[cursor++]==generation&&view[cursor++]==1,
                            "Current local lifetime and one write per row");
                        ++metrics[3];++metrics[expected[5]==1?4:5];
                    }
                }
                if(phase==4)++metrics[6];
                ++metrics[7];
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "Full pool does not replace the independent objective selection");
            }
        }
    }

    // Valid ordinary state changes reuse eight stable object identities.
    // Fill the bounded native FIFO, consume four and refill exactly four.
    private static void restartObjectRing(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        final int[] first=new int[640],refill=new int[40];
        for(int i=0;i<68;i++){
            final int[] event=restartObjectFrame(ticket,26+i,26+i,18,
                Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(event,0,i<64?first:refill,10*(i<64?i:i-64),10);
        }
        for(int phase=1;phase<=18;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartObjectRing(count,self,phase,
                phase==1?first:phase==2?refill:null,base+201+phase);
            final int pending=phase==1?60:Math.max(0,68-4*phase);
            final int applied=Math.min(68,4*phase),rows=phase<=17?4:0;
            final int[] header={14,14,phase<17?1:2,pending,phase==1?64:68,
                applied,applied,84,84,7,phase<=2?1:0,rows};
            check(view!=null&&view.length==12+9*rows,"Bounded ordered event slice");
            int cursor=0;
            for(int word:header)check(view[cursor++]==word,"Exact capacity, refill and ordered completion");
            for(int i=4*(phase-1);i<4*(phase-1)+rows;i++){
                final int slot=i%8;
                final int[] expected={26+i,slot,18,Integer.MIN_VALUE+1280+slot,
                    2,1+(i/8)%2,0xd00000+self*0x10000+slot*0x100,
                    800+10*self+slot,1+i/8};
                for(int word:expected)check(view[cursor++]==word,"Exact successive state readback for same identity");
                ++metrics[2];
                if(i>=8)++metrics[3];
            }
            if(phase<=2){metrics[0]+=phase==1?64:4;++metrics[4];}
            if(phase<=17)++metrics[1];else ++metrics[5];
            ++metrics[6];
            check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                "Independent objective selection unchanged across full ordered FIFO");
        }
    }

    // A valid complete empty NPC world is not a missing source. Objects
    // continue independently; a later sparse source updates only its members.
    private static void restartEmptyNpcObjects(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,RoomObjectiveChunks.Snapshot[] selections,
        int[] metrics)throws Exception{
        final int[] events=new int[50];
        for(int i=68;i<73;i++){
            final int[] event=restartObjectFrame(ticket,26+i,26+i,18,
                Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(event,0,events,10*(i-68),10);
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=phase==1?15:16;
            int[] npc=null;
            if(phase<=2){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                if(phase==2)for(int slot:new int[]{0,17,31})
                    rows.add(new RoomNpcWorldWire.Npc(slot,2000+slot,-2100-slot,
                        2200+slot,slot==31?0:1700-slot,slot==31?1:0));
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,tick,rows);
                check(chunks.size()==1,"Valid complete empty or sparse NPC source");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==tick&&world.npcs.size()==rows.size(),
                    "Complete current NPC membership");
                npc=new int[3+6*rows.size()];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=rows.size();
                int p=3;
                for(RoomNpcWorldWire.Npc row:world.npcs){
                    final int[] values={row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags};
                    for(int word:values)npc[p++]=word;
                }
                check(p==npc.length,"Exact native NPC frame");
            }
            for(int self=2;self<=count;self++){
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartEmptyNpcObjects(count,self,phase,npc,
                    phase==1?events:null,base+219+phase);
                final int npcRows=phase==2?3:0,objectRows=phase==1?4:phase==2?1:0;
                final int[] header={14,tick,phase==1?1:2,phase==1?0:3,phase==1?1:0,
                    phase==1?84:87,phase==1?84:87,phase==1?72:73,phase==1?72:73,
                    7,npcRows,objectRows,phase==2?29:32};
                check(view!=null&&view.length==13+9*(npcRows+objectRows),
                    "Complete empty source and sparse return readback");
                int cursor=0;
                for(int word:header)check(view[cursor++]==word,"Independent NPC and object membership");
                if(phase==2)for(int slot:new int[]{0,17,31}){
                    final int[] expected={slot,2000+slot,-2100-slot,2200+slot,
                        slot==31?0:1700-slot,slot==31?1:0,
                        0x700000+self*0x10000+slot*0x100+(slot==17?0x100000:0),
                        100+slot+10*self+(slot==17?1000:0),1};
                    for(int word:expected)check(view[cursor++]==word,"Exact sparse member applied");
                    ++metrics[3];
                }
                for(int i=phase==1?68:72;i<(phase==1?72:phase==2?73:72);i++){
                    final int slot=i%8;
                    final int[] expected={26+i,slot,18,Integer.MIN_VALUE+1280+slot,
                        2,1+(i/8)%2,0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                    for(int word:expected)check(view[cursor++]==word,"Exact continuing object event");
                    ++metrics[phase==1?1:4];
                }
                if(phase==1){++metrics[0];metrics[2]+=5;}
                if(phase==3)++metrics[5];
                metrics[6]+=phase==2?29:32;
                ++metrics[7];
                check(cursor==view.length&&readers[self].latest(ticket)==selections[self],
                    "No invented objective progress from empty or sparse NPC membership");
            }
        }
    }

    // Independent fourth objective observation. Refresh the ordinary
    // human source once, retain the previous complete selection until
    // both fragments arrive, and compare actual unified scene readback.
    private static void restartLateProgress(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,
        RoomObjectiveChunks.Snapshot[] selections,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final byte[] captured=captureRestartObjectives(count,4);
        check(captured!=null&&captured.length==36+27*16,"Fourth independent objective capture");
        final ByteBuffer in=ByteBuffer.wrap(captured);
        final byte[] session=new byte[16];in.get(session);
        final RoomStoryWire.Ticket scope=new RoomStoryWire.Ticket(session,in.getLong(),
            in.getInt()&0xffffffffL,in.get()&255,in.getShort()&65535,in.getInt(),in.get()&255);
        final byte[] records=new byte[in.remaining()];in.get(records);
        final ByteBuffer expected=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            expected.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13))
                .putInt(Math.min(3,(i+1)%4+1));
        check(scope.same(ticket)&&java.util.Arrays.equals(records,expected.array()),"Exact independent objective observation");
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(scope,4,records);
        check(update.partCount()==2,"Two objective fragments");
        ++metrics[0];
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,1700+10*id,-1900-10*id,500+id,400*id,0));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,15,avatars))));
        check(human.matches(ticket)&&human.tick==15,"New valid human pose source");
        final RoomObjectiveChunks.Snapshot[] complete=new RoomObjectiveChunks.Snapshot[5];
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            int[] frame=null;
            if(phase==1){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(0))==RoomObjectiveChunks.Result.PENDING&&
                    reader.latest(ticket)==selections[self],"Partial update retains prior complete selection");
                ++metrics[1];
            }else if(phase==2){
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                    "Complete fourth objective snapshot");
                complete[self]=reader.latest(ticket);
                check(complete[self]!=null&&complete[self].sequence==4,"Latest complete selection");
                ++metrics[2];
            }
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected==(phase==1?selections[self]:complete[self]),"Exact selected snapshot");
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartLateProgress(count,self,phase,frame,objectiveEnvelope(selected),base+222+phase);
            final int[] header={15,16,ticket.participants&~(1<<(self-1)),(1<<0)|(1<<17)|(1<<31),
                27,count-1,87,73,7,phase==1?3:4};
            check(view!=null&&view.length==10+27*10+3*6,"Current unified scene and exact selected progress");
            int p=0;
            for(int word:header)check(view[p++]==word,"No NPC/object replay during presentation");
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[p++]==(value&255),"Same authored descriptor");
                final boolean changed=i%3!=2||phase>=2;
                check(view[p++]==2000+2*i+(i%3==0?7:i%3==1?11:phase>=2?13:0)&&
                    view[p++]==(changed?Math.min(3,(i+1)%4+1):(i+1)%4),"Atomic objective values");
                ++metrics[3];
                if(phase==2&&i%3==2)++metrics[4];
            }
            for(int slot:new int[]{0,17,31}){
                final int[] row={slot,2000+slot,-2100-slot,2200+slot,slot==31?0:1700-slot,slot==31?1:0};
                for(int word:row)check(view[p++]==word,"Exact current sparse battle row");
                ++metrics[5];
            }
            check(p==view.length,"Complete detached presentation");
            if(phase==1)++metrics[6];
            if(phase==3)++metrics[7];
            ++metrics[8];
        }
    }


    private static void restartLateMotion(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,1700+50*id,-1900-30*id,500+21*id,600*id,0));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,16,avatars))));
        check(human.matches(ticket)&&human.tick==16,"Independent valid motion source");
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==4,"Motion retains complete fourth objective snapshot");
            int[] frame=null;
            if(phase==2){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
            }
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartLateMotion(count,self,phase,frame,objectiveEnvelope(selected),
                base+(phase==1?226:phase==2?243:244));
            final int[] header={phase==1?15:16,16,ticket.participants&~(1<<(self-1)),
                27,87,73,7,phase==1?15:16,phase==1?15:16,phase==1?15:16,
                (int)(base+(phase==1?221:231)),(int)(base+(phase==1?221:241)),
                (int)(base+(phase==1?221:phase==2?231:241)),count-1};
            // The interval retains tick15 as its actual previous endpoint.
            if(phase!=1){header[7]=15;header[10]=(int)(base+221);}
            check(view!=null&&view.length==14+6*(count-1)+27*10+3*6,"Complete independent motion and world readback");
            int p=0;
            for(int word:header)check(view[p++]==word,"Exact motion provenance and no application replay");
            final int step=phase-1;
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,1700+(10+20*step)*id,-1900-(10+10*step)*id,
                    500+(1+10*step)*id,(400+100*step)*id,0};
                for(int word:row)check(view[p++]==word,"Exact endpoint or midpoint, no self body");
                ++metrics[3];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[p++]==(value&255),"Same objective descriptor during motion");
                check(view[p++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                    view[p++]==Math.min(3,(i+1)%4+1),"Same complete objective value during motion");
                ++metrics[4];
            }
            for(int slot:new int[]{0,17,31}){
                final int[] row={slot,2000+slot,-2100-slot,2200+slot,slot==31?0:1700-slot,slot==31?1:0};
                for(int word:row)check(view[p++]==word,"Same sparse battle values during motion");
                ++metrics[5];
            }
            check(p==view.length,"Exact readback length");
            ++metrics[phase-1];++metrics[6];
        }
    }


    // A current human source cannot lend its budget to an expired NPC source.
    private static void restartNpcGap(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        for(int phase=1;phase<=6;phase++){
            final int humanTick=phase<=3?17:18,npcTick=phase<=2?16:phase<=4?17:18;
            final boolean visible=phase==1||phase>=5;
            RoomWorldSnapshotWire.Snapshot human=null;
            int[] npc=null;
            if(phase==1||phase==4){
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++)rows.add(new RoomWorldSnapshotWire.Avatar(id,
                    1800+humanTick*id,-2000-humanTick*id,600+id,700*id,0));
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(
                    RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,humanTick,rows))));
                check(human.matches(ticket)&&human.tick==humanTick,"Valid independent human source");
            }
            if(phase==3||phase==5){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{0,17,31})rows.add(new RoomNpcWorldWire.Npc(slot,
                    2000+slot+10*(npcTick-16),-2100-slot,2200+slot,
                    slot==31?0:1700-slot-10*(npcTick-16),slot==31?1:0));
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,npcTick,rows);
                check(chunks.size()==1,"Complete sparse NPC source");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==npcTick&&world.npcs.size()==3,"Exact sparse source");
                npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
                int q=3;
                for(RoomNpcWorldWire.Npc row:world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[q++]=word;
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==4,"Complete objective selection survives NPC gap");
                int[] frame=null;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] times={300,320,323,325,327,328};
                final int[] view=pollRestartNpcGap(count,self,phase,frame,npc,objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={humanTick,npcTick,1,phase==2?0:1,visible?1:0,visible?1:0,
                    phase>=5?90:87,73,7,visible?count-1:0,visible?27:0,visible?3:0};
                check(view!=null&&view.length==12+(visible?6*(count-1)+27*10+3*6:0),"Exact NPC-only gap readback");
                int q=0;
                for(int word:header)check(view[q++]==word,"Independent NPC freshness and application status");
                if(visible){
                    for(int id=1;id<=count;id++)if(id!=self){
                        for(int word:new int[]{id,1800+humanTick*id,-2000-humanTick*id,600+id,700*id,0})
                            check(view[q++]==word,"Exact live remote endpoint");
                        ++metrics[4];
                    }
                    for(int i=0;i<ids.length;i++){
                        for(byte value:ids[i])check(view[q++]==(value&255),"Same objective identity");
                        check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                            view[q++]==Math.min(3,(i+1)%4+1),"Same complete objective value");
                        ++metrics[5];
                    }
                    for(int slot:new int[]{0,17,31}){
                        for(int word:new int[]{slot,2000+slot+10*(npcTick-16),-2100-slot,2200+slot,
                            slot==31?0:1700-slot-10*(npcTick-16),slot==31?1:0})
                            check(view[q++]==word,"Exact NPC presentation and confirmed local value");
                        if(phase==5)++metrics[3];
                    }
                }
                check(q==view.length&&readers[self].latest(ticket)==selected,"Selection not replaced by battle source");
                if(phase==2)++metrics[0];
                if(phase==3||phase==4)++metrics[1];
                if(phase==5)++metrics[2];
                if(phase==6)++metrics[6];
                ++metrics[7];
            }
        }
    }


    // The previous endpoint can expire while the current human/NPC pair
    // remains coherent. Never hide a live body or renew the old receipt.
    private static void restartPreviousPoseExpiry(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
        for(int id=1;id<=count;id++)
            rows.add(new RoomWorldSnapshotWire.Avatar(id,1800+75*id,-2000-75*id,600+58*id,757*id,id%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,19,rows))));
        check(human.matches(ticket)&&human.tick==19,"Valid independent new human endpoint");
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==4,"Complete objective selection");
            int[] frame=null;
            if(phase==1){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
            }
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartPreviousPoseExpiry(count,self,phase,frame,objectiveEnvelope(selected),
                base+(phase==1?382:phase==2?403:404));
            final boolean past=phase==3;
            final int[] header={19,18,ticket.participants&~(1<<(self-1)),27,90,73,7,
                past?19:18,19,19,(int)(base+(past?380:323)),(int)(base+380),
                (int)(base+(past?380:350)),count-1,past?0:1,1,1};
            check(view!=null&&view.length==17+12*(count-1)+27*10+3*6,"Exact live display after previous endpoint expiry");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact retained receipt budget and current source");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] sampled={id,1800+(past?75:45)*id,-2000-(past?75:45)*id,
                    600+(past?58:28)*id,(past?757:727)*id,past?id%4:0};
                final int[] current={id,1800+75*id,-2000-75*id,600+58*id,757*id,id%4};
                for(int word:sampled)check(view[q++]==word,"Old flags only during eligible interpolation");
                for(int word:current)check(view[q++]==word,"Exact current absolute human state");
                ++metrics[3];
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Stable complete objective value");
                ++metrics[5];
            }
            for(int slot:new int[]{0,17,31}){
                final int[] row={slot,2020+slot,-2100-slot,2200+slot,slot==31?0:1680-slot,slot==31?1:0};
                for(int word:row)check(view[q++]==word,"Stable sparse NPC value");
                ++metrics[6];
            }
            check(q==view.length&&readers[self].latest(ticket)==selected,"Exact selection and readback");
            ++metrics[phase-1];++metrics[7];
        }
    }


    // Valid stationary endpoints cross the signed yaw boundary in both
    // directions. State flags change only at the later sampled endpoint.
    private static void restartTurnInPlace(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        for(int phase=1;phase<=3;phase++){
            final int tick=phase==1?20:21;
            RoomWorldSnapshotWire.Snapshot human=null;
            if(phase<=2){
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++){
                    final int sign=(id%2==1?1:-1);
                    rows.add(new RoomWorldSnapshotWire.Avatar(id,1800+75*id,-2000-75*id,600+58*id,
                        (phase==1?sign:-sign)*17900,(phase==1?id:id+1)%4));
                }
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(
                    RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
                check(human.matches(ticket)&&human.tick==tick,"Valid stationary human source");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==4,"Same complete objective selection");
                int[] frame=null;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartTurnInPlace(count,self,phase,frame,objectiveEnvelope(selected),
                    base+(phase==1?410:phase==2?420:421));
                final int[] header={tick,18,ticket.participants&~(1<<(self-1)),27,90,73,7,
                    phase==1?19:20,tick,tick,(int)(base+(phase==1?380:408)),
                    (int)(base+(phase==1?408:418)),(int)(base+(phase==1?408:phase==2?413:418)),count-1};
                check(view!=null&&view.length==14+12*(count-1)+27*10+3*6,"Complete turn and state readback");
                int q=0;
                for(int word:header)check(view[q++]==word,"Exact independent receiver provenance");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int sign=id%2==1?1:-1;
                    final int[] sampled={id,1800+75*id,-2000-75*id,600+58*id,
                        sign*(phase==1?17900:phase==2?18000:-17900),(phase==3?id+1:id)%4};
                    final int[] current={id,1800+75*id,-2000-75*id,600+58*id,
                        sign*(phase==1?17900:-17900),(phase==1?id:id+1)%4};
                    for(int word:sampled)check(view[q++]==word,"Shortest signed turn and held discrete flags");
                    for(int word:current)check(view[q++]==word,"Absolute source orientation and state");
                    ++metrics[3];++metrics[4];
                    if(phase==2)++metrics[id%2==1?5:6];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                        view[q++]==Math.min(3,(i+1)%4+1),"Stable objective value");
                    ++metrics[7];
                }
                for(int slot:new int[]{0,17,31}){
                    final int[] row={slot,2020+slot,-2100-slot,2200+slot,slot==31?0:1680-slot,slot==31?1:0};
                    for(int word:row)check(view[q++]==word,"Stable sparse NPC value");
                    ++metrics[8];
                }
                check(q==view.length&&readers[self].latest(ticket)==selected,"No objective replacement");
                ++metrics[phase-1];++metrics[9];
            }
        }
    }


    // Distinct valid ticks can have the same local receipt millisecond.
    // Render the newest endpoint without a zero-duration interval, then
    // resume interpolation only from that exact latest endpoint.
    private static void restartSameReceipt(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={422,422,423,424,425};
        final int[] ticks={22,23,23,24,24};
        final int[] from={21,23,23,23,23};
        final int[] fromAt={418,420,420,420,420};
        final int[] toAt={420,420,420,422,422};
        final int[] chosen={420,420,420,421,422};
        final int[] steps={0,2,2,3,4};
        for(int phase=1;phase<=5;phase++){
            final int tick=ticks[phase-1],step=steps[phase-1];
            final int absolute=phase==1?0:phase<=3?2:4;
            RoomWorldSnapshotWire.Snapshot human=null;
            if(phase==1||phase==2||phase==4){
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++)rows.add(new RoomWorldSnapshotWire.Avatar(id,
                    2100+(30+10*absolute)*id,-2200-(40+10*absolute)*id,700+(5+2*absolute)*id,
                    (500+10*absolute)*id,(id+absolute)%4));
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(
                    RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
                check(human.matches(ticket)&&human.tick==tick,"Valid distinct human tick");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==4,"Same complete objective selection");
                int[] frame=null;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartSameReceipt(count,self,phase,frame,objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={tick,18,ticket.participants&~(1<<(self-1)),27,90,73,7,
                    from[phase-1],tick,tick,(int)(base+fromAt[phase-1]),(int)(base+toAt[phase-1]),
                    (int)(base+chosen[phase-1]),count-1};
                check(view!=null&&view.length==14+12*(count-1)+27*10+3*6,"Complete same-receipt motion readback");
                int q=0;
                for(int word:header)check(view[q++]==word,"Exact source interval without timestamp renewal");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] sampled={id,2100+(30+10*step)*id,-2200-(40+10*step)*id,
                        700+(5+2*step)*id,(500+10*step)*id,(id+(phase==4?2:step))%4};
                    final int[] current={id,2100+(30+10*absolute)*id,-2200-(40+10*absolute)*id,
                        700+(5+2*absolute)*id,(500+10*absolute)*id,(id+absolute)%4};
                    for(int word:sampled)check(view[q++]==word,"Newest endpoint or recovered interpolation");
                    for(int word:current)check(view[q++]==word,"Current absolute state");
                    ++metrics[5];++metrics[6];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                        view[q++]==Math.min(3,(i+1)%4+1),"Stable objective value");
                    ++metrics[7];
                }
                for(int slot:new int[]{0,17,31}){
                    final int[] row={slot,2020+slot,-2100-slot,2200+slot,slot==31?0:1680-slot,slot==31?1:0};
                    for(int word:row)check(view[q++]==word,"Stable sparse NPC value");
                    ++metrics[8];
                }
                check(q==view.length&&readers[self].latest(ticket)==selected,"No objective replacement");
                ++metrics[phase-1];++metrics[9];
            }
        }
    }


    // One shared canonical frame per tick; independently selected guest
    // perspectives exclude only themselves and never move another body.
    private static void restartIndividualMotion(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomNpcWorldWire.Npc> npcRows=new ArrayList<>();
        for(int slot:new int[]{0,17,31})npcRows.add(new RoomNpcWorldWire.Npc(slot,
            2030+slot,-2100-slot,2200+slot,slot==31?0:1670-slot,slot==31?1:0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,19,npcRows);
        check(chunks.size()==1,"Valid independent NPC refresh");
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
        check(world.matches(ticket)&&world.tick==19&&world.npcs.size()==3,"Complete sparse NPC source");
        final int[] npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
        int n=3;
        for(RoomNpcWorldWire.Npc row:world.npcs)
            for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
        check(n==npc.length,"Exact NPC source layout");
        for(int phase=1;phase<=count+2;phase++){
            final int advanced=Math.min(count,phase-1),tick=24+advanced;
            final boolean moving=phase>=2&&phase<=count+1;
            RoomWorldSnapshotWire.Snapshot human=null;
            if(moving){
                final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
                for(int id=1;id<=count;id++){
                    final int moved=id<=advanced?1:0;
                    rows.add(new RoomWorldSnapshotWire.Avatar(id,2100+70*id+30*moved,
                        -2200-80*id-20*moved,700+13*id+10*moved,540*id+100*moved,(id+moved)%4));
                }
                human=RoomWorldSnapshotWire.parse(RoomWire.decode(
                    RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
                check(human.matches(ticket)&&human.tick==tick,"One shared exact human source");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==4,"Same complete objective selection");
                int[] frame=null;
                if(human!=null){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int[] view=pollRestartIndividualMotion(count,self,phase,frame,phase==1?npc:null,
                    objectiveEnvelope(selected),base+426+2*phase);
                final int others=ticket.participants&~(1<<(self-1));
                final int changed=moving&&advanced!=self?1<<(advanced-1):0;
                final int[] header={tick,19,others,27,93,73,7,phase==1?1:0,phase==1?others:0,0,changed,
                    count-1,(int)(base+(phase==1?422:moving?424+2*phase:424+2*(count+1)))};
                check(view!=null&&view.length==13+6*(count-1)+27*10+3*6,"Complete independent perspective");
                int q=0;
                for(int word:header)check(view[q++]==word,"Only moved remote ID is reconciled");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int moved=id<=advanced?1:0;
                    final int[] row={id,2100+70*id+30*moved,-2200-80*id-20*moved,
                        700+13*id+10*moved,540*id+100*moved,(id+moved)%4};
                    for(int word:row)check(view[q++]==word,"Exact absolute remote body");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                        view[q++]==Math.min(3,(i+1)%4+1),"Stable objective value");
                    ++metrics[5];
                }
                for(int slot:new int[]{0,17,31}){
                    final int[] row={slot,2030+slot,-2100-slot,2200+slot,slot==31?0:1670-slot,slot==31?1:0};
                    for(int word:row)check(view[q++]==word,"Exact current NPC value");
                    ++metrics[6];
                }
                check(q==view.length&&readers[self].latest(ticket)==selected,"No objective replacement");
                if(phase==1)++metrics[0];
                else if(!moving)++metrics[3];
                else ++metrics[advanced==self?1:2];
                ++metrics[7];
            }
        }
    }


    // Exercise the actual reader-owned NPC assembler, not direct calls to
    // complete() from the fixture. While the tail is pending, humans and
    // the previous complete NPC publication remain independently eligible.
    private static void restartNpcAssembly(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomNpcWorldWire.Npc> npcs=new ArrayList<>();
        for(int slot=0;slot<25;slot++)npcs.add(new RoomNpcWorldWire.Npc(slot,
            3000+slot,-3100-slot,3200+slot,slot%5==0?0:2600-slot,slot%5==0?1:0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,20,npcs);
        check(chunks.size()==2&&chunks.get(0).npcs.size()==24&&chunks.get(1).npcs.size()==1,
            "Valid two-part 25-member NPC publication");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)avatars.add(new RoomWorldSnapshotWire.Avatar(id,
            2130+70*id+(id==1?45:0),-2220-80*id,710+13*id,540*id+100,(id+1)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,25+count,avatars))));
        check(human.matches(ticket)&&human.tick==25+count,"Independent current human source");
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        for(int self=2;self<=count;self++)assemblies[self]=new RoomTls.Client.NpcAssembly();
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==4,"Same complete objective selection");
            int[] frame=null,npc=null;
            int remaining=-1;
            if(phase==1){
                check(assemblies[self].accept(first,base+440)==null,"Actual NPC reader awaits tail");
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
            }else if(phase==2){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+460);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==20&&
                    completed.world.npcs.size()==25&&completed.firstReceivedAtMs==base+440,
                    "Complete actual reader assembly retains first receipt");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+460);
                check(remaining==330&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+790)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+791)==-1,
                    "Original receiver budget is not renewed by tail");
                npc=new int[3+6*25];npc[0]=completed.world.epoch;npc[1]=completed.world.tick;npc[2]=25;
                int n=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
                check(n==npc.length,"Exact assembled JNI layout");
            }
            final int[] view=pollRestartNpcAssembly(count,self,phase,frame,npc,remaining,objectiveEnvelope(selected),
                base+(phase==1?442:phase==2?462:463));
            final int others=ticket.participants&~(1<<(self-1)),members=phase==1?3:25;
            final int[] header={25+count,phase==1?19:20,others,27,phase==1?93:118,73,7,0,0,0,
                phase==1?1:0,count-1,(int)(base+440),members,phase==1?-1:330};
            check(view!=null&&view.length==15+6*(count-1)+27*10+6*members,"Exact complete publication and independent human view");
            int q=0;
            for(int word:header)check(view[q++]==word,"No partial native NPC publication or renewed budget");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0),-2220-80*id,710+13*id,540*id+100,(id+1)%4};
                for(int word:row)check(view[q++]==word,"Independent remote movement remains visible");
                ++metrics[3];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Stable objective value");
                ++metrics[4];
            }
            for(int i=0;i<members;i++){
                final int slot=phase==1?new int[]{0,17,31}[i]:i;
                final int[] row=phase==1?new int[]{slot,2030+slot,-2100-slot,2200+slot,
                    slot==31?0:1670-slot,slot==31?1:0}:new int[]{slot,3000+slot,-3100-slot,3200+slot,
                    slot%5==0?0:2600-slot,slot%5==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact complete canonical NPC and local value");
                ++metrics[5];
                if(phase==2)++metrics[6];
            }
            check(q==view.length&&readers[self].latest(ticket)==selected,"No objective replacement");
            ++metrics[phase-1];++metrics[7];
        }
    }


    // Independent reader assemblies may complete different publications
    // when a writer drops an unsent tail. No out-of-order tail is injected.
    // A newer complete publication restores the same membership in each
    // perspective, followed by a fresh independently assembled pair.
    private static void restartNpcConvergence(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomNpcWorldWire.Npc> full=new ArrayList<>(),sparse=new ArrayList<>(),later=new ArrayList<>();
        for(int slot=0;slot<32;slot++)full.add(new RoomNpcWorldWire.Npc(slot,4000+slot,-4100-slot,4200+slot,
            slot%4==0?0:3600-slot,slot%4==0?1:0));
        for(int slot:new int[]{2,24,31})sparse.add(new RoomNpcWorldWire.Npc(slot,5000+slot,-5100-slot,5200+slot,
            slot==31?0:4600-slot,slot==31?1:0));
        for(int slot=6;slot<32;slot++)later.add(new RoomNpcWorldWire.Npc(slot,6000+slot,-6100-slot,6200+slot,
            slot%3==0?0:5600-slot,slot%3==0?1:0));
        final List<RoomNpcWorldWire.Chunk> a=RoomNpcWorldWire.split(ticket,21,full);
        final List<RoomNpcWorldWire.Chunk> b=RoomNpcWorldWire.split(ticket,22,sparse);
        final List<RoomNpcWorldWire.Chunk> d=RoomNpcWorldWire.split(ticket,23,later);
        check(a.size()==2&&b.size()==1&&d.size()==2,"Three valid independent NPC publications");
        final RoomNpcWorldWire.Chunk[] wire=new RoomNpcWorldWire.Chunk[5];
        int n=0;
        for(List<RoomNpcWorldWire.Chunk> list:java.util.Arrays.asList(a,b,d))
            for(RoomNpcWorldWire.Chunk part:list)
                wire[n++]=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(part)));
        final RoomTls.Client.NpcAssembly[] assembly=new RoomTls.Client.NpcAssembly[count+1];
        for(int self=2;self<=count;self++)assembly[self]=new RoomTls.Client.NpcAssembly();
        final int[] times={466,472,476,482,492,493};
        for(int phase=1;phase<=6;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==4,"Same complete objective selection");
            final boolean completedEarlier=self!=2;
            final boolean publish=(phase==2&&completedEarlier)||phase==3||phase==5;
            final int tick=phase==1?20:phase==2?(completedEarlier?21:20):phase<=4?22:23;
            final int members=tick==20?25:tick==21?32:tick==22?3:26;
            final int writes=118+(phase>=2&&completedEarlier?32:0)+(phase>=3?3:0)+(phase>=5?26:0);
            RoomTls.Client.NpcCompletion completion=null;
            if(phase==1)check(assembly[self].accept(wire[0],base+464)==null,"Partial tick21");
            if(phase==2&&completedEarlier)completion=assembly[self].accept(wire[1],base+470);
            if(phase==3)completion=assembly[self].accept(wire[2],base+474);
            if(phase==4)check(assembly[self].accept(wire[3],base+480)==null,"Partial tick23");
            if(phase==5)completion=assembly[self].accept(wire[4],base+490);
            check((completion!=null)==publish,"Only completed publications are eligible for JNI");
            int[] npc=null;
            int remaining=-1;
            if(publish){
                final long firstAt=base+(phase==2?464:phase==3?474:480);
                check(completion.firstReceivedAtMs==firstAt&&completion.world.matches(ticket)&&
                    completion.world.tick==tick&&completion.world.npcs.size()==members,"Exact receiver completion provenance");
                remaining=RoomTls.Client.npcRemainingMs(firstAt,base+times[phase-1]-2);
                check(remaining==(phase==2?344:phase==3?350:340),"Exact remaining budget");
                npc=new int[3+6*members];npc[0]=completion.world.epoch;npc[1]=tick;npc[2]=members;
                int q=3;
                for(RoomNpcWorldWire.Npc row:completion.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[q++]=word;
                check(q==npc.length,"Complete JNI layout");
            }
            final int[] view=pollRestartNpcConvergence(count,self,phase,npc,remaining,objectiveEnvelope(selected),base+times[phase-1]);
            final int others=ticket.participants&~(1<<(self-1));
            final int[] header={25+count,tick,others,27,writes,73,7,0,0,0,0,count-1,(int)(base+440),members,remaining};
            check(view!=null&&view.length==15+6*(count-1)+27*10+6*members,"Complete converging perspective");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact current membership and application count");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0),-2220-80*id,710+13*id,540*id+100,(id+1)%4};
                for(int word:row)check(view[q++]==word,"Stable current remote body");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Stable objective value");
                ++metrics[7];
            }
            for(int i=0;i<members;i++){
                final int slot=tick==22?new int[]{2,24,31}[i]:tick==23?i+6:i;
                final int[] row=tick==20?new int[]{slot,3000+slot,-3100-slot,3200+slot,slot%5==0?0:2600-slot,slot%5==0?1:0}:
                    tick==21?new int[]{slot,4000+slot,-4100-slot,4200+slot,slot%4==0?0:3600-slot,slot%4==0?1:0}:
                    tick==22?new int[]{slot,5000+slot,-5100-slot,5200+slot,slot==31?0:4600-slot,slot==31?1:0}:
                    new int[]{slot,6000+slot,-6100-slot,6200+slot,slot%3==0?0:5600-slot,slot%3==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact canonical NPC and local readback");
                ++metrics[8];
                if(publish)++metrics[9];
            }
            check(q==view.length&&readers[self].latest(ticket)==selected,"Exact readback, no objective replacement");
            if(phase==1||phase==4)++metrics[0];
            if(phase==2)++metrics[completedEarlier?1:2];
            if(phase==3)++metrics[3];
            if(phase==5)++metrics[4];
            if(phase==6)++metrics[5];
            ++metrics[10];
        }
    }

    private static void restartObjectiveConvergence(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        // Two independently selected, canonical fixture publications; no live host or socket.
        final RoomObjectiveChunks.EncodedSnapshot[] updates=new RoomObjectiveChunks.EncodedSnapshot[2];
        for(int seq=5;seq<=6;seq++){
            final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
            for(int i=0;i<ids.length;i++)
                records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+
                    (i%3==0?17:seq==6&&i%3==1?19:0))
                    .putInt(Math.min(3,(i+1)%4+1));
            updates[seq-5]=RoomObjectiveChunks.encode(ticket,seq,records.array());
            check(updates[seq-5].partCount()==2,"Canonical two-part objective publication");
        }
        final RoomObjectiveChunks.Snapshot[] four=new RoomObjectiveChunks.Snapshot[count+1],
            five=new RoomObjectiveChunks.Snapshot[count+1],six=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            four[self]=readers[self].latest(ticket);
            check(four[self]!=null&&four[self].sequence==4,"Previous complete objective selection");
        }
        final int[] times={497,501,505,509,510};
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            final boolean early=self!=2;
            if(phase==1||phase==3){
                clock[0]+=1000000L;
                check(reader.accept(ticket,updates[phase==1?0:1].body(0))==RoomObjectiveChunks.Result.PENDING,
                    "New head alone must not replace complete objectives");
                ++metrics[0];
            }else if(phase==2&&early){
                clock[0]+=1000000L;
                check(reader.accept(ticket,updates[0].body(1))==RoomObjectiveChunks.Result.COMPLETE,
                    "First complete publication on selected perspective");
                five[self]=reader.latest(ticket);++metrics[1];
            }else if(phase==2){
                // The tail is not sent to this detached lane; no reordering or retry.
                ++metrics[2];
            }else if(phase==4){
                clock[0]+=1000000L;
                check(reader.accept(ticket,updates[1].body(1))==RoomObjectiveChunks.Result.COMPLETE,
                    "Newer complete objective publication on every perspective");
                six[self]=reader.latest(ticket);++metrics[3];
            }else if(phase==5)++metrics[4];
            final int sequence=phase==1?4:phase<=3?(early?5:4):6;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&
                selected==(sequence==4?four[self]:sequence==5?five[self]:six[self]),
                "Only the exact completed snapshot is selected");
            final long base=900000L+10000L*count+1000L*self+410;
            final int writes=147+(early?32:0),others=ticket.participants&~(1<<(self-1));
            final int[] view=pollRestartObjectiveConvergence(count,self,phase,objectiveEnvelope(selected),
                base+times[phase-1]);
            final int[] header={25+count,23,others,27,writes,73,7,0,0,0,0,count-1,(int)(base+440),26,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+26*6,"Complete objective convergence view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Stable battle and exact selected progress");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0),-2220-80*id,710+13*id,540*id+100,(id+1)%4};
                for(int word:row)check(view[q++]==word,"Exact unchanged body");
                ++metrics[5];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Exact descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+
                    (sequence>=5&&i%3==0?17:sequence==6&&i%3==1?19:0)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Atomic complete objective counter and state");
                ++metrics[6];
            }
            for(int slot=6;slot<32;slot++){
                final int[] row={slot,6000+slot,-6100-slot,6200+slot,slot%3==0?0:5600-slot,slot%3==0?1:0};
                for(int word:row)check(view[q++]==word,"Unchanged exact NPC state");
                ++metrics[7];
            }
            check(q==view.length&&reader.latest(ticket)==selected,"No replacement during detached readback");
            ++metrics[8];
        }
    }

    private static void restartCrossSourceOrder(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?45:0)+40*id,
                -2220-80*id-12*id,710+13*id+3*id,540*id+100+20*id,(id+2)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,26+count,avatars))));
        check(human.matches(ticket)&&human.tick==26+count,"One shared valid next human publication");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot:new int[]{2,17,31})rows.add(new RoomNpcWorldWire.Npc(slot,7000+slot,-7100-slot,
            7200+slot,slot==31?0:6600-slot,slot==31?1:0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,24,rows);
        check(chunks.size()==1,"One complete next NPC publication");
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
        check(world.matches(ticket)&&world.tick==24&&world.npcs.size()==3,"Exact complete NPC source");
        final int[] npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
        int n=3;
        for(RoomNpcWorldWire.Npc row:world.npcs)
            for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
        check(n==npc.length,"Exact NPC layout");
        final int[] times={512,516,518};
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final boolean humanFirst=self==2;
            final boolean sendHuman=phase==(humanFirst?1:2),sendNpc=phase==(humanFirst?2:1);
            final boolean newHuman=humanFirst||phase>=2,newNpc=!humanFirst||phase>=2;
            final int humanTick=(newHuman?26:25)+count,npcTick=newNpc?24:23,members=newNpc?3:26;
            int[] frame=null;
            if(sendHuman){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
            }
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==6,"Same latest complete objectives");
            final long base=900000L+10000L*count+1000L*self+410;
            final int others=ticket.participants&~(1<<(self-1)),writes=147+(humanFirst?0:32)+(newNpc?3:0);
            final int[] view=pollRestartCrossSourceOrder(count,self,phase,frame,sendNpc?npc:null,
                objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={humanTick,npcTick,others,27,writes,73,7,0,0,0,sendHuman?others:0,
                count-1,(int)(base+(newHuman?(humanFirst?510:514):440)),members,6};
            check(view!=null&&view.length==15+6*(count-1)+27*10+6*members,"Complete independent source view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Only delivered source advances");
            for(int id=1;id<=count;id++)if(id!=self){
                final int moved=newHuman?1:0;
                final int[] row={id,2130+70*id+(id==1?45:0)+40*id*moved,-2220-80*id-12*id*moved,
                    710+13*id+3*id*moved,540*id+100+20*id*moved,(id+1+moved)%4};
                for(int word:row)check(view[q++]==word,"Exact independent remote body");
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Unchanged descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:0)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Unchanged completed objective values");
                ++metrics[5];
            }
            for(int i=0;i<members;i++){
                final int slot=newNpc?new int[]{2,17,31}[i]:i+6;
                final int[] row=newNpc?new int[]{slot,7000+slot,-7100-slot,7200+slot,slot==31?0:6600-slot,slot==31?1:0}:
                    new int[]{slot,6000+slot,-6100-slot,6200+slot,slot%3==0?0:5600-slot,slot%3==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact accepted NPC state");
                ++metrics[6];if(sendNpc)++metrics[7];
            }
            check(q==view.length&&readers[self].latest(ticket)==selected,"Complete unchanged objective selection");
            if(phase==1)++metrics[humanFirst?0:1];
            else if(phase==2)++metrics[2];else ++metrics[3];
            ++metrics[8];
        }
    }

    private static void restartPendingProgressEvents(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final int[] events=new int[50];
        for(int i=73;i<78;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-73),10);
        }
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23))
                .putInt(Math.min(3,(i+1)%4+1));
        final RoomObjectiveChunks.EncodedSnapshot next=RoomObjectiveChunks.encode(ticket,7,records.array());
        check(next.partCount()==2,"Valid independent objective publication");
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==6,"Existing completed objective source");
        }
        final int[] times={522,526,530,532};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1){
                clock[0]+=1000000L;
                check(reader.accept(ticket,next.body(0))==RoomObjectiveChunks.Result.PENDING,
                    "Partial progress before ordinary event delivery");
                ++metrics[0];metrics[1]+=5;
            }else if(phase==3){
                clock[0]+=1000000L;
                check(reader.accept(ticket,next.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                    "Complete independent progress after event drain");
                ++metrics[3];
            }
            final int sequence=phase<=2?6:7;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&
                (selected==previous[self])==(phase<=2),"Pending progress retains previous complete source");
            final long base=900000L+10000L*count+1000L*self+410;
            final int rows=phase==1?4:phase==2?1:0,applied=phase==1?77:78;
            final int others=ticket.participants&~(1<<(self-1)),writes=150+(self==2?0:32);
            final int[] view=pollRestartPendingProgressEvents(count,self,phase,phase==1?events:null,
                objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={26+count,24,others,27,writes,applied,7,0,0,0,0,count-1,
                (int)(base+(self==2?510:514)),3,sequence,phase==1?1:0,rows};
            check(view!=null&&view.length==17+6*(count-1)+27*10+18+9*rows,"Complete event and progress view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Independent event drain and objective selection");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable body pose");
                ++metrics[5];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Unchanged descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+
                    (i%3==0?17:i%3==1?19:sequence==7?23:0)&&
                    view[q++]==Math.min(3,(i+1)%4+1),"Only complete objective values");
                ++metrics[6];
            }
            for(int slot:new int[]{2,17,31}){
                final int[] row={slot,7000+slot,-7100-slot,7200+slot,slot==31?0:6600-slot,slot==31?1:0};
                for(int word:row)check(view[q++]==word,"Stable exact NPC state");
                ++metrics[7];
            }
            final int start=phase==1?73:77;
            for(int i=start;i<start+rows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact ordinary event readback");
                ++metrics[2];
            }
            if(phase==4)++metrics[4];
            ++metrics[8];
            check(q==view.length&&reader.latest(ticket)==selected,"No unexpected objective replacement");
        }
    }

    // Exercise state changes at fixed counters through the actual
    // assembler and both native absolute presentation consumers.
    private static void restartObjectiveStateOnly(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final RoomObjectiveChunks.EncodedSnapshot[] updates=new RoomObjectiveChunks.EncodedSnapshot[2];
        for(int seq=8;seq<=9;seq++){
            final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
            for(int i=0;i<ids.length;i++)
                records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23))
                    .putInt(Math.min(3,(i+1)%4+1+(seq-7)));
            updates[seq-8]=RoomObjectiveChunks.encode(ticket,seq,records.array());
            check(updates[seq-8].partCount()==2,"Valid state-only objective publication");
        }
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==7,"Existing complete objective source");
        }
        final int[] times={536,540,544,548,550};
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase<=4){
                clock[0]+=1000000L;
                final boolean pending=(phase%2)==1;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,updates[(phase-1)/2].body((phase-1)%2));
                check(outcome==(pending?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Only full state-only publication becomes eligible");
                ++metrics[pending?0:1];
            }
            final int sequence=7+Math.min(2,phase/2);
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            final boolean changed=phase==2||phase==4;
            check(selected!=null&&selected.sequence==sequence&&
                (selected!=previous[self])==changed,"Pending retains previous complete selection");
            final long base=900000L+10000L*count+1000L*self+410;
            final int others=ticket.participants&~(1<<(self-1)),writes=150+(self==2?0:32);
            final int[] view=pollRestartObjectiveStateOnly(count,self,phase,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={26+count,24,others,27,writes,78,7,0,0,0,0,count-1,
                (int)(base+(self==2?510:514)),3,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete state-only view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Stable unrelated presentation and exact sequence");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable body pose");
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Unchanged descriptor identity");
                final int before=Math.min(3,(i+1)%4+1+sequence-7-(changed?1:0));
                final int after=Math.min(3,(i+1)%4+1+sequence-7);
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                    view[q++]==after,"Counter unchanged and exact selected state");
                if(after!=before)++metrics[2];
                ++metrics[5];
            }
            for(int slot:new int[]{2,17,31}){
                final int[] row={slot,7000+slot,-7100-slot,7200+slot,slot==31?0:6600-slot,slot==31?1:0};
                for(int word:row)check(view[q++]==word,"Stable exact NPC state");
                ++metrics[6];
            }
            if(phase==5)++metrics[3];
            ++metrics[7];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"No unexpected replacement");
        }
    }

    private static void restartNpcHealthOnly(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={554,558,560};
        for(int phase=1;phase<=3;phase++){
            final int step=Math.min(phase,2),npcTick=24+step;
            int[] npc=null;
            if(phase<=2){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==2?(step==1?3200:0):slot==17?(step==1?3100:1500):0;
                    rows.add(new RoomNpcWorldWire.Npc(slot,7000+slot,-7100-slot,7200+slot,health,health==0?1:0));
                }
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,npcTick,rows);
                check(chunks.size()==1,"Valid complete health-only NPC publication");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==npcTick&&world.npcs.size()==3,"Exact complete NPC source");
                npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
                int n=3;
                for(RoomNpcWorldWire.Npc row:world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
                check(n==npc.length,"Exact native NPC layout");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==9,"Same complete objective selection");
                final long base=900000L+10000L*count+1000L*self+410;
                final int others=ticket.participants&~(1<<(self-1)),writes=150+(self==2?0:32)+3*step;
                final int[] view=pollRestartNpcHealthOnly(count,self,phase,npc,objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={26+count,npcTick,others,27,writes,78,7,0,0,0,0,count-1,
                    (int)(base+(self==2?510:514)),3,9};
                check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete health-only view");
                int q=0;
                for(int word:header)check(view[q++]==word,"Stable unrelated state and exact NPC tick");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                        710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                    for(int word:row)check(view[q++]==word,"Stable remote body pose");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                        view[q++]==3,"Unchanged completed objective state");
                    ++metrics[5];
                }
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==2?(step==1?3200:0):slot==17?(step==1?3100:1500):0;
                    final int[] row={slot,7000+slot,-7100-slot,7200+slot,health,health==0?1:0};
                    for(int word:row)check(view[q++]==word,"Exact health-only NPC row");
                    ++metrics[6];
                    if(phase<=2){++metrics[2];if(slot!=31)++metrics[1];}
                }
                if(phase<=2)++metrics[0];else ++metrics[3];
                ++metrics[7];
                check(q==view.length&&readers[self].latest(ticket)==selected,"Stable objective selection");
            }
        }
    }

    // Ordinary periodic human publications can carry an unchanged pose.
    // New ticks retain their own receipt, not the old pose's deadline.
    private static void restartStationaryHumanRefresh(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={580,595,650,660,675};
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?45:0)+40*id,
                -2220-80*id-12*id,710+13*id+3*id,540*id+100+20*id,(id+2)%4));
        for(int phase=1;phase<=5;phase++){
            final boolean refresh=phase==1||phase==3;
            final int tick=(phase<=2?27:28)+count;
            final RoomWorldSnapshotWire.Snapshot human=refresh?RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,avatars)))):null;
            if(refresh)check(human.matches(ticket)&&human.tick==tick,"New valid stationary human publication");
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==9,"Same complete objective selection");
                int[] frame=null;
                if(refresh){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int others=ticket.participants&~(1<<(self-1)),writes=156+(self==2?0:32);
                final int[] view=pollRestartStationaryHumanRefresh(count,self,phase,frame,
                    objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={tick,26,others,27,writes,78,7,0,0,0,0,count-1,
                    (int)(base+(phase<=2?578:648)),3,9};
                check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete stationary view");
                int q=0;
                for(int word:header)check(view[q++]==word,"New receipt without motion or reassignment");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                        710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                    for(int word:row)check(view[q++]==word,"Exact unchanged remote pose");
                    ++metrics[3];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                        view[q++]==3,"Unchanged objective state");
                    ++metrics[4];
                }
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    final int[] row={slot,7000+slot,-7100-slot,7200+slot,health,health==0?1:0};
                    for(int word:row)check(view[q++]==word,"Exact unchanged NPC state");
                    ++metrics[5];
                }
                if(refresh)++metrics[0];else ++metrics[1];
                if(phase==2||phase>=4)++metrics[2];
                ++metrics[6];
                check(q==view.length&&readers[self].latest(ticket)==selected,"Stable objective selection");
            }
        }
    }

    // Flags are part of the absolute pose value, not actor assignment.
    // Do not infer actual input or engine animation from these scalars.
    private static void restartHumanFlagsOnly(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={680,684,688,690};
        for(int phase=1;phase<=4;phase++){
            final boolean refresh=phase<=3;
            final int tick=28+count+Math.min(phase,3);
            final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int flags=phase==1?0:phase==2?3:(id+2)%4;
                avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?45:0)+40*id,
                    -2220-80*id-12*id,710+13*id+3*id,540*id+100+20*id,flags));
            }
            final RoomWorldSnapshotWire.Snapshot human=refresh?RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,avatars)))):null;
            if(refresh)check(human.matches(ticket)&&human.tick==tick,"New valid flags-only human publication");
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==9,"Same complete objective selection");
                int[] frame=null;
                if(refresh){
                    final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                        RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                        ticket.rosterRevision,"Sparse",players)));
                    frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                }
                final long base=900000L+10000L*count+1000L*self+410;
                final int others=ticket.participants&~(1<<(self-1)),writes=156+(self==2?0:32);
                int changed=0;
                for(int id=1;id<=count;id++)if(id!=self){
                    final int flags=phase==1?0:phase==2?3:(id+2)%4;
                    final int before=phase==1?(id+2)%4:phase==2?0:phase==3?3:flags;
                    if(flags!=before){changed|=1<<(id-1);++metrics[1];}
                    else ++metrics[2];
                }
                final int[] view=pollRestartHumanFlagsOnly(count,self,phase,frame,
                    objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={tick,26,others,27,writes,78,7,0,0,0,changed,count-1,
                    (int)(base+times[Math.min(phase,3)-1]-2),3,9};
                check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete flags-only view");
                int q=0;
                for(int word:header)check(view[q++]==word,"Exact changed row mask without reassignment");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int flags=phase==1?0:phase==2?3:(id+2)%4;
                    final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                        710+13*id+3*id,540*id+100+20*id,flags};
                    for(int word:row)check(view[q++]==word,"Exact pose with independently updated flags");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                        view[q++]==3,"Unchanged objective state");
                    ++metrics[5];
                }
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    final int[] row={slot,7000+slot,-7100-slot,7200+slot,health,health==0?1:0};
                    for(int word:row)check(view[q++]==word,"Exact unchanged NPC state");
                    ++metrics[6];
                }
                if(refresh)++metrics[0];else ++metrics[3];
                ++metrics[7];
                check(q==view.length&&readers[self].latest(ticket)==selected,"Stable objective selection");
            }
        }
    }

    // The single live NPC changes one coordinate per valid publication; health and membership stay fixed.
    private static void restartNpcPositionOnly(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={694,698,700};
        for(int phase=1;phase<=3;phase++){
            final int step=Math.min(phase,2),npcTick=26+step;
            int[] npc=null;
            if(phase<=2){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    rows.add(new RoomNpcWorldWire.Npc(slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17&&step==2?45:0),7200+slot,health,health==0?1:0));
                }
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,npcTick,rows);
                check(chunks.size()==1,"Valid complete position-only NPC publication");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==npcTick&&world.npcs.size()==3,"Exact complete NPC source");
                npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
                int n=3;
                for(RoomNpcWorldWire.Npc row:world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
                check(n==npc.length,"Exact native NPC layout");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==9,"Same complete objective selection");
                final long base=900000L+10000L*count+1000L*self+410;
                final int others=ticket.participants&~(1<<(self-1)),writes=156+(self==2?0:32)+3*step;
                final int[] view=pollRestartNpcPositionOnly(count,self,phase,npc,objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={31+count,npcTick,others,27,writes,78,7,0,0,0,0,count-1,
                    (int)(base+686),3,9};
                check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete position-only view");
                int q=0;
                for(int word:header)check(view[q++]==word,"Stable unrelated state and exact NPC tick");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                        710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                    for(int word:row)check(view[q++]==word,"Stable remote body pose");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                        view[q++]==3,"Unchanged completed objective state");
                    ++metrics[5];
                }
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    final int[] row={slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17&&step==2?45:0),7200+slot,health,health==0?1:0};
                    for(int word:row)check(view[q++]==word,"Exact position-only NPC row");
                    ++metrics[6];
                    if(phase<=2){++metrics[2];if(slot==17)++metrics[1];}
                }
                if(phase<=2)++metrics[0];else ++metrics[3];
                ++metrics[7];
                check(q==view.length&&readers[self].latest(ticket)==selected,"Stable objective selection");
            }
        }
    }

    // New periodic NPC frames can repeat every value; quiet polling must not renew the source or write again.
    private static void restartStationaryNpcRefresh(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] times={704,720,725};
        for(int phase=1;phase<=3;phase++){
            final int step=Math.min(phase,2),npcTick=28+step;
            int[] npc=null;
            if(phase<=2){
                final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    rows.add(new RoomNpcWorldWire.Npc(slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,health,health==0?1:0));
                }
                final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,npcTick,rows);
                check(chunks.size()==1,"Valid complete stationary NPC publication");
                final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
                    RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
                check(world.matches(ticket)&&world.tick==npcTick&&world.npcs.size()==3,"Exact complete NPC source");
                npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
                int n=3;
                for(RoomNpcWorldWire.Npc row:world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
                check(n==npc.length,"Exact native NPC layout");
            }
            for(int self=2;self<=count;self++){
                final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
                check(selected!=null&&selected.sequence==9,"Same complete objective selection");
                final long base=900000L+10000L*count+1000L*self+410;
                final int others=ticket.participants&~(1<<(self-1)),writes=162+(self==2?0:32)+3*step;
                final int[] view=pollRestartStationaryNpcRefresh(count,self,phase,npc,objectiveEnvelope(selected),base+times[phase-1]);
                final int[] header={31+count,npcTick,others,27,writes,78,7,0,0,0,0,count-1,
                    (int)(base+686),3,9};
                check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete stationary view");
                int q=0;
                for(int word:header)check(view[q++]==word,"Stable unrelated state and exact NPC tick");
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                        710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                    for(int word:row)check(view[q++]==word,"Stable remote body pose");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                    check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)&&
                        view[q++]==3,"Unchanged completed objective state");
                    ++metrics[5];
                }
                for(int slot:new int[]{2,17,31}){
                    final int health=slot==17?1500:0;
                    final int[] row={slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,health,health==0?1:0};
                    for(int word:row)check(view[q++]==word,"Exact stationary NPC row");
                    ++metrics[6];
                    if(phase<=2){++metrics[2];++metrics[1];}
                }
                if(phase<=2)++metrics[0];else ++metrics[3];
                ++metrics[7];
                check(q==view.length&&readers[self].latest(ticket)==selected,"Stable objective selection");
            }
        }
    }

    // Two sparse counter changes exercise both ends of a multipart objective snapshot.
    private static void restartObjectiveCounterOnly(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final RoomObjectiveChunks.EncodedSnapshot[] updates=new RoomObjectiveChunks.EncodedSnapshot[2];
        for(int seq=10;seq<=11;seq++){
            final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
            for(int i=0;i<ids.length;i++)
                records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                    +(i==0?7:0)+(i==26&&seq==11?13:0)).putInt(3);
            updates[seq-10]=RoomObjectiveChunks.encode(ticket,seq,records.array());
            check(updates[seq-10].partCount()==2,"Valid counter-only objective publication");
        }
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==9,"Existing complete objective source");
        }
        final int[] times={730,734,738,742,744};
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase<=4){
                clock[0]+=1000000L;
                final boolean pending=(phase%2)==1;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,updates[(phase-1)/2].body((phase-1)%2));
                check(outcome==(pending?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Only full counter-only publication becomes eligible");
                ++metrics[pending?0:1];
            }
            final int sequence=9+Math.min(2,phase/2);
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            final boolean changed=phase==2||phase==4;
            check(selected!=null&&selected.sequence==sequence&&
                (selected!=previous[self])==changed,"Pending retains previous complete selection");
            final long base=900000L+10000L*count+1000L*self+410;
            final int others=ticket.participants&~(1<<(self-1)),writes=168+(self==2?0:32);
            final int[] view=pollRestartObjectiveCounterOnly(count,self,phase,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={31+count,30,others,27,writes,78,7,0,0,0,0,count-1,
                (int)(base+686),3,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete counter-only view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Stable unrelated presentation and exact sequence");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?45:0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable body pose");
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Unchanged descriptor identity");
                final int baseline=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23);
                final int priorSeq=sequence-(changed?1:0);
                final int before=baseline+(i==0&&priorSeq>=10?7:0)+(i==26&&priorSeq==11?13:0);
                final int after=baseline+(i==0&&sequence>=10?7:0)+(i==26&&sequence==11?13:0);
                check(view[q++]==after&&view[q++]==3,"Exact selected counter and unchanged state");
                if(after!=before)++metrics[2];
                ++metrics[5];
            }
            for(int slot:new int[]{2,17,31}){
                final int[] row={slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,slot==17?1500:0,slot==17?0:1};
                for(int word:row)check(view[q++]==word,"Stable exact NPC state");
                ++metrics[6];
            }
            if(phase==5)++metrics[3];
            ++metrics[7];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"No unexpected replacement");
        }
    }

    // A complete new human source must advance while objective assembly is pending.
    private static void restartPendingProgressHuman(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,12,records.array());
        check(update.partCount()==2,"Valid pending progress publication");
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==11,"Existing complete objective source");
        }
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?80:0)+40*id,
                -2220-80*id-12*id,710+13*id+3*id,540*id+100+20*id,(id+2)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,32+count,avatars))));
        check(human.matches(ticket)&&human.tick==32+count,"Valid independent human update");
        final int[] times={748,752,756,760};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1||phase==3){
                clock[0]+=1000000L;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,update.body(phase==1?0:1));
                check(outcome==(phase==1?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Only complete objective update becomes eligible");
                ++metrics[phase==1?0:2];
            }
            final int sequence=phase<3?11:12,tick=(phase==1?31:32)+count;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&(selected!=previous[self])==(phase==3),
                "Pending retains previous complete selection despite independent human update");
            int[] frame=null;
            if(phase==2){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                ++metrics[1];
            }
            final long base=900000L+10000L*count+1000L*self+410;
            final int others=ticket.participants&~(1<<(self-1)),writes=168+(self==2?0:32);
            final int[] view=pollRestartPendingProgressHuman(count,self,phase,frame,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={tick,30,others,27,writes,78,7,0,0,0,phase==2?1:0,count-1,
                (int)(base+(phase==1?686:750)),3,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete independent human and objective view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact independent source ticks and host-only change mask");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?(phase==1?45:80):0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Exact current human pose");
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13&&sequence==12?5:0)&&view[q++]==3,
                    "Exact selected complete objective values");
                ++metrics[5];
            }
            for(int slot:new int[]{2,17,31}){
                final int[] row={slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,slot==17?1500:0,slot==17?0:1};
                for(int word:row)check(view[q++]==word,"Stable exact NPC state");
                ++metrics[6];
            }
            if(phase==4)++metrics[3];
            ++metrics[7];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"Stable complete selection");
        }
    }

    // A complete new NPC source remains applicable while objective assembly is pending.
    private static void restartPendingProgressNpc(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,13,records.array());
        check(update.partCount()==2,"Valid pending progress publication");
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==12,"Existing complete objective source");
        }
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot:new int[]{2,17,31}){
            final int health=slot==17?900:0;
            rows.add(new RoomNpcWorldWire.Npc(slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,health,health==0?1:0));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,31,rows);
        check(chunks.size()==1,"Valid complete NPC publication");
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0)))),null);
        check(world.matches(ticket)&&world.tick==31&&world.npcs.size()==3,"Exact complete NPC source");
        final int[] npc=new int[21];npc[0]=world.epoch;npc[1]=world.tick;npc[2]=3;
        int packed=3;
        for(RoomNpcWorldWire.Npc row:world.npcs)
            for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[packed++]=word;
        check(packed==npc.length,"Exact native NPC layout");
        final int[] times={764,768,772,776};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1||phase==3){
                clock[0]+=1000000L;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,update.body(phase==1?0:1));
                check(outcome==(phase==1?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Only complete objective update becomes eligible");
                ++metrics[phase==1?0:2];
            }
            final int sequence=phase<3?12:13,npcTick=phase==1?30:31;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&(selected!=previous[self])==(phase==3),
                "Pending retains previous complete selection despite independent NPC update");
            final long base=900000L+10000L*count+1000L*self+410;
            final int others=ticket.participants&~(1<<(self-1)),writes=168+(self==2?0:32)+(phase==1?0:3);
            final int[] view=pollRestartPendingProgressNpc(count,self,phase,phase==2?npc:null,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={32+count,npcTick,others,27,writes,78,7,0,0,0,0,count-1,
                (int)(base+750),3,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+18,"Complete independent NPC and objective view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact independent source ticks and write totals");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Exact stable human pose");
                ++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6&&sequence==13?9:0)&&view[q++]==3,
                    "Exact selected complete objective values");
                ++metrics[5];
            }
            for(int slot:new int[]{2,17,31}){
                final int[] row={slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),7200+slot,
                    slot==17?(phase==1?1500:900):0,slot==17?0:1};
                for(int word:row)check(view[q++]==word,"Exact current NPC value");
                ++metrics[6];
                if(phase==2)++metrics[8];
            }
            if(phase==2)++metrics[1];
            if(phase==4)++metrics[3];
            ++metrics[7];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"Stable complete selection");
        }
    }

    // Independent multipart sources can finish at different times without exposing partial rows.
    private static void restartOverlappingAssemblies(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,14,records.array());
        check(update.partCount()==2,"Valid independent multipart objectives");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int i=0;i<25;i++){
            final int slot=i==24?31:i;
            final int health=slot==2||slot==31||slot%5==0?0:slot==17?800:2800-slot;
            rows.add(new RoomNpcWorldWire.Npc(slot,8000+slot,-8100-slot,8200+slot,health,health==0?1:0));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,32,rows);
        check(chunks.size()==2&&chunks.get(0).npcs.size()==24&&chunks.get(1).npcs.size()==1,
            "Valid 25-member multipart NPC publication");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            assemblies[self]=new RoomTls.Client.NpcAssembly();
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==13,"Existing complete objective source");
        }
        final int[] times={780,784,788,792,796};
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1){
                check(assemblies[self].accept(first,base+778)==null,"NPC head remains pending");
                ++metrics[0];
            }
            if(phase==2||phase==3){
                clock[0]+=1000000L;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,update.body(phase-2));
                check(outcome==(phase==2?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Independent objective completion");
                ++metrics[phase==2?1:2];
            }
            final int sequence=phase<3?13:14,npcTick=phase<4?31:32,members=phase<4?3:25;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&(selected!=previous[self])==(phase==3),
                "Only complete objective selection changes");
            int[] npc=null;
            int remaining=-1;
            if(phase==4){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+790);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==32&&
                    completed.world.npcs.size()==25&&completed.firstReceivedAtMs==base+778,
                    "NPC tail completes the original assembly");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+790);
                check(remaining==338&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1128)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1129)==-1,
                    "Retain first receipt budget");
                npc=new int[3+6*25];npc[0]=completed.world.epoch;npc[1]=32;npc[2]=25;
                int q=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[q++]=word;
                check(q==npc.length,"Exact complete JNI layout");
                ++metrics[3];
            }
            final int others=ticket.participants&~(1<<(self-1)),writes=171+(self==2?0:32)+(phase<4?0:25);
            final int[] view=pollRestartOverlappingAssemblies(count,self,phase,npc,remaining,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={32+count,npcTick,others,27,writes,78,7,0,0,0,0,count-1,(int)(base+750),members,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+6*members,"Exact independently complete view");
            int q=0;
            for(int word:header)check(view[q++]==word,"No partial publication or premature writes");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id,
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable human pose");
                ++metrics[5];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20&&sequence==14?11:0)&&view[q++]==3,
                    "Exact selected objective values");
                ++metrics[6];
            }
            for(int i=0;i<members;i++){
                final int slot=phase<4?new int[]{2,17,31}[i]:i==24?31:i;
                final int health=slot==2||slot==31||slot%5==0?0:slot==17?800:2800-slot;
                final int[] row=phase<4?new int[]{slot,7000+slot+(slot==17?60:0),-7100-slot-(slot==17?45:0),
                    7200+slot,slot==17?900:0,slot==17?0:1}:new int[]{slot,8000+slot,-8100-slot,8200+slot,health,health==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact complete canonical NPC and local readback");
                ++metrics[7];
                if(phase==4)++metrics[8];
            }
            if(phase==5)++metrics[4];
            ++metrics[9];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"Stable complete selection");
        }
    }

    // Human movement remains independent while two multipart publications await their tails.
    private static void restartTripleSourceOverlap(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,15,records.array());
        check(update.partCount()==2,"Valid independent multipart objectives");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int i=0;i<25;i++){
            final int slot=i==24?31:i;
            final int health=slot==2||slot==31||slot%5==0?0:slot==17?500:2800-slot;
            rows.add(new RoomNpcWorldWire.Npc(slot,8000+slot,-8100-slot,8200+slot,health,health==0?1:0));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,33,rows);
        check(chunks.size()==2&&chunks.get(0).npcs.size()==24&&chunks.get(1).npcs.size()==1,
            "Valid 25-member multipart NPC publication");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            assemblies[self]=new RoomTls.Client.NpcAssembly();
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==14,"Existing complete objective source");
        }
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?80:0)+40*id,
                -2220-80*id-12*id-(id==2?30:0),710+13*id+3*id,540*id+100+20*id,(id+2)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,33+count,avatars))));
        check(human.matches(ticket)&&human.tick==33+count,"Valid independent guest motion");
        final int[] times={800,804,808,812,816,820};
        for(int phase=1;phase<=6;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1){
                check(assemblies[self].accept(first,base+798)==null,"NPC head remains pending");
                ++metrics[0];
            }
            if(phase==2||phase==5){
                clock[0]+=1000000L;
                final RoomObjectiveChunks.Result outcome=reader.accept(ticket,update.body(phase==2?0:1));
                check(outcome==(phase==2?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Independent objective completion");
                ++metrics[phase==2?1:6];
            }
            final int sequence=phase<5?14:15,npcTick=phase<4?32:33,members=25;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&(selected!=previous[self])==(phase==5),
                "Only complete objective selection changes");
            int[] frame=null,npc=null;
            if(phase==3){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                ++metrics[2];++metrics[self==2?3:4];
            }
            int remaining=-1;
            if(phase==4){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+810);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==33&&
                    completed.world.npcs.size()==25&&completed.firstReceivedAtMs==base+798,
                    "NPC tail completes the original assembly");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+810);
                check(remaining==338&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1148)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1149)==-1,
                    "Retain first receipt budget");
                npc=new int[3+6*25];npc[0]=completed.world.epoch;npc[1]=33;npc[2]=25;
                int q=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[q++]=word;
                check(q==npc.length,"Exact complete JNI layout");
                ++metrics[5];
            }
            final int others=ticket.participants&~(1<<(self-1)),writes=196+(self==2?0:32)+(phase<4?0:25);
            final int[] view=pollRestartTripleSourceOverlap(count,self,phase,frame,npc,remaining,objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={(phase<3?32:33)+count,npcTick,others,27,writes,78,7,0,0,0,
                phase==3&&self!=2?2:0,count-1,(int)(base+(phase<3?750:806)),members,sequence};
            check(view!=null&&view.length==15+6*(count-1)+27*10+6*members,"Exact independently complete view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact source selection and remote motion mask");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(phase>=3&&id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Exact human pose");
                ++metrics[8];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4&&sequence==15?6:0)&&view[q++]==3,
                    "Exact selected objective values");
                ++metrics[9];
            }
            for(int i=0;i<members;i++){
                final int slot=i==24?31:i;
                final int health=slot==2||slot==31||slot%5==0?0:slot==17?(phase<4?800:500):2800-slot;
                final int[] row={slot,8000+slot,-8100-slot,8200+slot,health,health==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact complete canonical NPC and local readback");
                ++metrics[10];
                if(phase==4)++metrics[11];
            }
            if(phase==6)++metrics[7];
            ++metrics[12];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"Stable complete selection");
        }
    }

    // Ordinary event FIFO must keep draining while two multipart sources await tails.
    private static void restartPendingDualWorldEvents(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final int[] events=new int[50];
        for(int i=78;i<83;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-78),10);
        }
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9?8:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,16,records.array());
        check(update.partCount()==2,"Valid multipart objectives");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int i=0;i<25;i++){
            final int slot=i==24?31:i;
            final int health=slot==2||slot==31||slot%5==0?0:slot==17?500:2800-slot;
            rows.add(new RoomNpcWorldWire.Npc(slot,8000+slot+(slot==17?20:0),-8100-slot,8200+slot,health,health==0?1:0));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,34,rows);
        check(chunks.size()==2&&chunks.get(0).npcs.size()==24&&chunks.get(1).npcs.size()==1,
            "Valid multipart NPC publication");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            assemblies[self]=new RoomTls.Client.NpcAssembly();
            previous[self]=readers[self].latest(ticket);
            check(previous[self]!=null&&previous[self].sequence==15,"Existing complete objective source");
        }
        final int[] times={824,828,832,836,840,844,848};
        for(int phase=1;phase<=7;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1){
                check(assemblies[self].accept(first,base+822)==null,"NPC head remains pending");
                ++metrics[0];
            }
            if(phase==2||phase==5){
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(phase==2?0:1))==
                    (phase==2?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Objective publication independent of event drain");
                ++metrics[phase==2?1:4];
            }
            final int sequence=phase<5?15:16,npcTick=phase<6?33:34,members=25;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==sequence&&(selected!=previous[self])==(phase==5),
                "Only complete objective selection changes");
            int[] npc=null;
            int remaining=-1;
            if(phase==3)metrics[2]+=5;
            if(phase==6){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+842);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==34&&
                    completed.world.npcs.size()==25&&completed.firstReceivedAtMs==base+822,
                    "NPC tail completes the original assembly");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+842);
                check(remaining==330&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1172)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1173)==-1,
                    "Retain first receipt budget");
                npc=new int[3+6*25];npc[0]=completed.world.epoch;npc[1]=34;npc[2]=25;
                int q=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[q++]=word;
                check(q==npc.length,"Exact complete JNI layout");
                ++metrics[5];
            }
            final int others=ticket.participants&~(1<<(self-1)),writes=221+(self==2?0:32)+(phase<6?0:25);
            final int eventRows=phase==3?4:phase==4?1:0,applied=phase<3?78:phase==3?82:83;
            final int[] view=pollRestartPendingDualWorldEvents(count,self,phase,phase==3?events:null,npc,remaining,
                objectiveEnvelope(selected),base+times[phase-1]);
            final int[] header={33+count,npcTick,others,27,writes,applied,7,0,0,0,0,count-1,
                (int)(base+806),members,sequence,phase==3?1:0,eventRows};
            check(view!=null&&view.length==17+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact independent event and world view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact event drain and stable source selection");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[7];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9&&sequence==16?8:0)&&view[q++]==3,"Exact complete objective values");
                ++metrics[8];
            }
            for(int i=0;i<members;i++){
                final int slot=i==24?31:i;
                final int health=slot==2||slot==31||slot%5==0?0:slot==17?500:2800-slot;
                final int[] row={slot,8000+slot+(phase>=6&&slot==17?20:0),-8100-slot,8200+slot,health,health==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact complete NPC and local readback");
                ++metrics[9];
                if(phase==6)++metrics[10];
            }
            final int start=phase==3?78:82;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact object readback");
                ++metrics[3];
            }
            if(phase==7)++metrics[6];
            ++metrics[11];previous[self]=selected;
            check(q==view.length&&reader.latest(ticket)==selected,"Stable complete selection");
        }
    }

    // A nonempty membership replacement must not strand the ordinary event suffix.
    private static void restartNpcMembershipEventSuffix(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] events=new int[50];
        for(int i=83;i<88;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-83),10);
        }
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot:new int[]{2,17,30})
            rows.add(new RoomNpcWorldWire.Npc(slot,8400+slot,-8500-slot,8600+slot,
                slot==2?0:2400-slot,slot==2?1:0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,35,rows);
        check(chunks.size()==1,"Valid complete smaller NPC membership");
        final RoomNpcWorldWire.Chunk parsed=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.World world=RoomNpcWorldWire.complete(parsed,null);
        check(world.matches(ticket)&&world.tick==35&&world.npcs.size()==3,"Current complete NPC source");
        final int[] npc=new int[21];npc[0]=world.epoch;npc[1]=35;npc[2]=3;
        int n=3;
        for(RoomNpcWorldWire.Npc row:world.npcs)
            for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})npc[n++]=word;
        check(n==npc.length,"Exact complete NPC JNI layout");
        final RoomObjectiveChunks.Snapshot[] selected=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            selected[self]=readers[self].latest(ticket);
            check(selected[self]!=null&&selected[self].sequence==16,"Existing complete objective source");
        }
        final int[] times={852,856,860};
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int members=phase==1?25:3,others=ticket.participants&~(1<<(self-1));
            final int writes=246+(self==2?0:32)+(phase==1?0:3),eventRows=phase==1?4:phase==2?1:0;
            if(phase==1)metrics[0]+=5;
            final int[] view=pollRestartNpcMembershipEventSuffix(count,self,phase,phase==1?events:null,
                phase==2?npc:null,phase==2?350:-1,objectiveEnvelope(selected[self]),base+times[phase-1]);
            final int[] header={33+count,phase==1?34:35,others,27,writes,phase==1?87:88,7,0,0,0,0,
                count-1,(int)(base+806),members,16,phase==1?1:0,eventRows,phase==2?29:32};
            check(view!=null&&view.length==18+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact membership and event suffix view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact selected membership, writes and suffix");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id,(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9?8:0)&&view[q++]==3,"Stable exact objective values");
                ++metrics[7];
            }
            for(int i=0;i<members;i++){
                final int slot=phase==1?(i==24?31:i):new int[]{2,17,30}[i];
                final int health=phase==1?(slot==2||slot==31||slot%5==0?0:slot==17?500:2800-slot):
                    (slot==2?0:2400-slot);
                final int[] row={slot,phase==1?8000+slot+(slot==17?20:0):8400+slot,
                    phase==1?-8100-slot:-8500-slot,phase==1?8200+slot:8600+slot,health,health==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact complete canonical NPC membership");
                ++metrics[8];
                if(phase==2)++metrics[3];
            }
            final int start=phase==1?83:87;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact event suffix readback");
                ++metrics[1];
            }
            if(phase==2){++metrics[2];metrics[4]+=header[17];}
            if(phase==3)++metrics[5];
            ++metrics[9];
            check(q==view.length&&readers[self].latest(ticket)==selected[self],"Objective selection unchanged");
        }
    }

    // Host turn-only publication while an ordinary object event remains pending.
    private static void restartHostTurnEventSuffix(int count,RoomStoryWire.Ticket ticket,List<RoomWire.Player> players,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] events=new int[50];
        for(int i=88;i<93;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-88),10);
        }
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?80:0)+40*id,
                -2220-80*id-12*id-(id==2?30:0),710+13*id+3*id,540*id+100+20*id+(id==1?90:0),(id+2)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,34+count,avatars))));
        check(human.matches(ticket)&&human.tick==34+count,"Valid host turn-only publication");
        final RoomObjectiveChunks.Snapshot[] selected=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            selected[self]=readers[self].latest(ticket);
            check(selected[self]!=null&&selected[self].sequence==16,"Existing complete objective source");
        }
        final int[] times={864,868,872};
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int members=3,others=ticket.participants&~(1<<(self-1));
            final int writes=249+(self==2?0:32),eventRows=phase==1?4:phase==2?1:0;
            if(phase==1)metrics[0]+=5;
            int[] frame=null;
            if(phase==2){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                ++metrics[2];
            }
            final int[] view=pollRestartHostTurnEventSuffix(count,self,phase,phase==1?events:null,
                frame,objectiveEnvelope(selected[self]),base+times[phase-1]);
            final int[] header={(phase==1?33:34)+count,35,others,27,writes,phase==1?92:93,7,0,0,0,phase==2?1:0,
                count-1,(int)(base+(phase==1?806:866)),members,16,phase==1?1:0,eventRows,32};
            check(view!=null&&view.length==18+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact membership and event suffix view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact selected membership, writes and suffix");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id+(phase>=2&&id==1?90:0),(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[6];
                if(phase==2&&id==1)++metrics[3];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9?8:0)&&view[q++]==3,"Stable exact objective values");
                ++metrics[7];
            }
            for(int slot:new int[]{2,17,30}){
                final int[] row={slot,8400+slot,-8500-slot,8600+slot,slot==2?0:2400-slot,slot==2?1:0};
                for(int word:row)check(view[q++]==word,"Stable exact canonical NPC state");
                ++metrics[8];
            }
            final int start=phase==1?88:92;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact event suffix readback");
                ++metrics[1];
            }
            metrics[4]+=header[17];
            if(phase==3)++metrics[5];
            ++metrics[9];
            check(q==view.length&&readers[self].latest(ticket)==selected[self],"Objective selection unchanged");
        }
    }

    // A newly complete objective remains visible before the event FIFO finishes draining.
    private static void restartObjectiveCompletionEventBacklog(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final int[] events=new int[90];
        for(int i=93;i<102;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-93),10);
        }
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++)
            records.put(ids[i]).putInt(2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                +(i==9?8:0)+(i==22?12:0)).putInt(3);
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,17,records.array());
        check(update.partCount()==2,"Valid independent multipart objective source");
        final RoomObjectiveChunks.Snapshot[] selected=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            selected[self]=readers[self].latest(ticket);
            check(selected[self]!=null&&selected[self].sequence==16,"Existing complete objective source");
        }
        final int[] times={876,880,884,888};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int members=3,others=ticket.participants&~(1<<(self-1));
            final int writes=249+(self==2?0:32),eventRows=phase<=2?4:phase==3?1:0;
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase<=2){
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(phase-1))==
                    (phase==1?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                    "Independent objective completion while event backlog remains");
                ++metrics[phase==1?2:3];
            }
            final int sequence=phase==1?16:17;
            final RoomObjectiveChunks.Snapshot latest=reader.latest(ticket);
            check(latest!=null&&latest.sequence==sequence&&(latest==selected[self])==(phase!=2),
                "Only a complete objective replaces the previous selection");
            if(phase==1)metrics[0]+=9;
            final int[] view=pollRestartObjectiveCompletionEventBacklog(count,self,phase,phase==1?events:null,
                objectiveEnvelope(latest),base+times[phase-1]);
            final int[] header={34+count,35,others,27,writes,phase==1?97:phase==2?101:102,7,0,0,0,0,
                count-1,(int)(base+866),members,sequence,phase==1?5:phase==2?1:0,eventRows,32};
            check(view!=null&&view.length==18+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact membership and event suffix view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact selected membership, writes and suffix");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id+(id==1?90:0),(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9?8:0)+(i==22&&sequence==17?12:0)&&view[q++]==3,"Exact independently selected objective values");
                ++metrics[7];
            }
            for(int slot:new int[]{2,17,30}){
                final int[] row={slot,8400+slot,-8500-slot,8600+slot,slot==2?0:2400-slot,slot==2?1:0};
                for(int word:row)check(view[q++]==word,"Stable exact canonical NPC state");
                ++metrics[8];
            }
            final int start=phase==1?93:phase==2?97:101;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact event suffix readback");
                ++metrics[1];
            }
            metrics[4]+=header[17];
            if(phase==4)++metrics[5];
            ++metrics[9];
            selected[self]=latest;
            check(q==view.length&&reader.latest(ticket)==latest,"Complete objective selection remains stable");
        }
    }

    // Maximum NPC membership must complete before the next slice of an ordinary event backlog.
    private static void restartFullNpcCompletionEventBacklog(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] events=new int[90];
        for(int i=102;i<111;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-102),10);
        }
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot=0;slot<32;slot++){
            final int health=slot%7==0?0:2300-slot;
            rows.add(new RoomNpcWorldWire.Npc(slot,8800+slot,-8900-slot,9000+slot,health,health==0?1:0));
        }
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,36,rows);
        check(chunks.size()==2&&chunks.get(0).npcs.size()==24&&chunks.get(1).npcs.size()==8,
            "Valid maximum-size multipart NPC source");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] selected=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            selected[self]=readers[self].latest(ticket);
            check(selected[self]!=null&&selected[self].sequence==17,"Existing complete objective source");
            assemblies[self]=new RoomTls.Client.NpcAssembly();
        }
        final int[] times={892,900,904,908};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int members=phase==1?3:32,others=ticket.participants&~(1<<(self-1));
            final int writes=249+(self==2?0:32)+(phase==1?0:32),eventRows=phase<=2?4:phase==3?1:0;
            int[] frame=null;
            int remaining=-1;
            if(phase==1){
                check(assemblies[self].accept(first,base+890)==null,"Full NPC head remains pending");
                ++metrics[2];metrics[0]+=9;
            }
            if(phase==2){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+898);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==36&&
                    completed.world.npcs.size()==32&&completed.firstReceivedAtMs==base+890,
                    "Complete full NPC source while event backlog remains");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+898);
                check(remaining==342&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1240)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1241)==-1,
                    "Preserve first fragment receipt budget");
                frame=new int[3+6*32];frame[0]=completed.world.epoch;frame[1]=36;frame[2]=32;
                int n=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})frame[n++]=word;
                check(n==frame.length,"Exact full native NPC layout");
                ++metrics[3];
            }
            final int[] view=pollRestartFullNpcCompletionEventBacklog(count,self,phase,phase==1?events:null,
                frame,remaining,objectiveEnvelope(selected[self]),base+times[phase-1]);
            final int[] header={34+count,phase==1?35:36,others,27,writes,phase==1?106:phase==2?110:111,7,0,0,0,0,
                count-1,(int)(base+866),members,17,phase==1?5:phase==2?1:0,eventRows,phase==2?0:32};
            check(view!=null&&view.length==18+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact membership and event suffix view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact selected membership, writes and suffix");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id,-2220-80*id-12*id-(id==2?30:0),
                    710+13*id+3*id,540*id+100+20*id+(id==1?90:0),(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9?8:0)+(i==22?12:0)&&view[q++]==3,"Exact independently selected objective values");
                ++metrics[7];
            }
            for(int i=0;i<members;i++){
                final int slot=phase==1?new int[]{2,17,30}[i]:i;
                final int health=phase==1?(slot==2?0:2400-slot):(slot%7==0?0:2300-slot);
                final int[] row={slot,phase==1?8400+slot:8800+slot,phase==1?-8500-slot:-8900-slot,
                    phase==1?8600+slot:9000+slot,health,health==0?1:0};
                for(int word:row)check(view[q++]==word,"Exact selected canonical NPC and local readback");
                ++metrics[8];
                if(phase==2)++metrics[4];
            }
            final int start=phase==1?102:phase==2?106:110;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact event suffix readback");
                ++metrics[1];
            }
            metrics[10]+=header[17];
            if(phase==4)++metrics[5];
            ++metrics[9];
            check(q==view.length&&readers[self].latest(ticket)==selected[self],"Complete objective selection remains stable");
        }
    }

    // Independent opposing guest motion is presented per local identity before an ordinary event backlog finishes.
    private static void restartSimultaneousGuestMotionEventBacklog(int count,RoomStoryWire.Ticket ticket,List<RoomWire.Player> players,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] events=new int[90];
        for(int i=111;i<120;i++){
            final int[] row=restartObjectFrame(ticket,26+i,26+i,18,Integer.MIN_VALUE+1280+i%8,2,1+(i/8)%2);
            System.arraycopy(row,0,events,10*(i-111),10);
        }
        final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
        for(int id=1;id<=count;id++)
            avatars.add(new RoomWorldSnapshotWire.Avatar(id,2130+70*id+(id==1?80:0)+40*id+(id==2?120:id==3?-140:0),
                -2220-80*id-12*id-(id==2?30:0)+(id==2?-65:id==3?95:0),
                710+13*id+3*id,540*id+100+20*id+(id==1?90:0),(id+2)%4));
        final RoomWorldSnapshotWire.Snapshot human=RoomWorldSnapshotWire.parse(RoomWire.decode(
            RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,35+count,avatars))));
        check(human.matches(ticket)&&human.tick==35+count,"Valid simultaneous independent guest motion publication");
        final RoomObjectiveChunks.Snapshot[] selected=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            selected[self]=readers[self].latest(ticket);
            check(selected[self]!=null&&selected[self].sequence==17,"Existing complete objective source");
        }
        final int[] times={912,916,920,924};
        for(int phase=1;phase<=4;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int members=32,others=ticket.participants&~(1<<(self-1));
            final int writes=281+(self==2?0:32),eventRows=phase<=2?4:phase==3?1:0;
            if(phase==1)metrics[0]+=9;
            int[] frame=null;
            if(phase==2){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                frame=RoomGuestHostWorldSource.pack(ticket,human,roster);
                ++metrics[2];
                if(self<=3)++metrics[3];
            }
            final int[] view=pollRestartSimultaneousGuestMotionEventBacklog(count,self,phase,phase==1?events:null,
                frame,objectiveEnvelope(selected[self]),base+times[phase-1]);
            final int[] header={(phase==1?34:35)+count,36,others,27,writes,phase==1?115:phase==2?119:120,7,0,0,0,
                phase==2?others&6:0,count-1,(int)(base+(phase==1?866:914)),members,17,
                phase==1?5:phase==2?1:0,eventRows,32};
            check(view!=null&&view.length==18+6*(count-1)+27*10+6*members+9*eventRows,
                "Exact membership and event suffix view");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact selected membership, writes and suffix");
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] row={id,2130+70*id+(id==1?80:0)+40*id+(phase>=2?(id==2?120:id==3?-140:0):0),
                    -2220-80*id-12*id-(id==2?30:0)+(phase>=2?(id==2?-65:id==3?95:0):0),
                    710+13*id+3*id,540*id+100+20*id+(id==1?90:0),(id+2)%4};
                for(int word:row)check(view[q++]==word,"Stable exact human pose");
                ++metrics[7];
                if(phase==2&&(id==2||id==3))++metrics[4];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable descriptor identity");
                check(view[q++]==2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
                    (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
                    (i==9?8:0)+(i==22?12:0)&&view[q++]==3,"Stable exact objective values");
                ++metrics[8];
            }
            for(int slot=0;slot<32;slot++){
                final int[] row={slot,8800+slot,-8900-slot,9000+slot,slot%7==0?0:2300-slot,slot%7==0?1:0};
                for(int word:row)check(view[q++]==word,"Stable exact canonical NPC state");
                ++metrics[9];
            }
            final int start=phase==1?111:phase==2?115:119;
            for(int i=start;i<start+eventRows;i++){
                final int slot=i%8;
                final int[] row={26+i,slot,18,Integer.MIN_VALUE+1280+slot,2,1+(i/8)%2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,1+i/8};
                for(int word:row)check(view[q++]==word,"Ordered exact event suffix readback");
                ++metrics[1];
            }
            metrics[5]+=header[17];
            if(phase==4)++metrics[6];
            ++metrics[10];
            check(q==view.length&&readers[self].latest(ticket)==selected[self],"Objective selection unchanged");
        }
    }

    // Continue the actual committed input lane after the detached world checks.
    // No new pose is fabricated from the Java input: the scheduler publishes its own readback.
    private static void restartOrdinaryPadReleaseContinuity(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Unchanged objective selection");
        }
        for(int phase=1;phase<=3;phase++){
            final int sequence=phase+1,tick=9+phase;
            int[] envelope=null;
            if(phase>=2){
                envelope=new int[13+9*(count-1)];
                final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                    ticket.sceneEpoch,count-1};
                System.arraycopy(prefix,0,envelope,0,13);
                int pos=13;
                for(int self=2;self<=count;self++){
                    final boolean a=self==2&&phase==2,b=self==3;
                    final int[] raw={a?16384:b?-16384:0,a?-8192:b?8192:0,
                        a?600:b?-900:0,a?-700:b?1100:0,b&&phase==2?255:0,a?255:0};
                    final long at=800000L+10000L*count+1000L*self+1000+10L*phase;
                    final int[] captured=captureRestartOrdinaryPad(count,self,phase,raw,at);
                    check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                        (phase==2||captured[1]==serials[self]+1),"Fresh independent physical sample");
                    serials[self]=captured[1];
                    final int[] expected={1,serials[self],1,a?500:b?-500:0,a?-250:b?250:0,
                        raw[2],raw[3],a?1:0,b&&phase==2?1:0,(self&1)!=0?1:0};
                    check(java.util.Arrays.equals(captured,expected),"Exact quantized physical sample");
                    final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                        RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],a?500:b?-900:0,
                            captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                    check(input.matches(ticket)&&input.sequence==sequence,"Same committed scope with next sequence");
                    final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                        (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                    System.arraycopy(row,0,envelope,pos,9);pos+=9;
                    ++metrics[1];++metrics[a||b?2:3];
                    if(phase==3&&self==2)++metrics[4];
                    if(phase==3&&self==3)++metrics[5];
                }
                check(pos==envelope.length,"Complete ordinary input envelope");
            }
            final int[] view=pollRestartOrdinaryPad(count,phase,envelope,400000L+1000L*count+1000+10L*phase);
            final int n=4+6*count;
            check(view!=null&&view.length==10+19*(count-1)+n*(count-1),"Complete scheduled readback");
            int pos=0;
            final int[] header={1,0,phase==1?0:remote,phase==1?remote:0,phase==1?0:remote,
                ticket.sceneEpoch,ticket.participants,3};
            for(int word:header)check(view[pos++]==word,"Exact connected versus expired control state");
            for(int id=2;id<=count;id++){
                final boolean a=id==2&&phase==2,b=id==3&&phase>=2;
                final int[] row=phase==1?new int[9]:new int[]{id,sequence,ticket.sceneEpoch,a?500:b?-500:0,
                    a?-250:b?250:0,a?500:b?-900:0,a?1:b&&phase==2?2:0,a?600:b?-900:0,a?-700:b?1100:0};
                for(int word:row)check(view[pos++]==word,"Exact fresh control row or absent zero row");
                if(phase==1)++metrics[0];
            }
            for(int id=2;id<=count;id++){
                final boolean a=id==2&&phase==2,b=id==3&&phase>=2;
                final int[] pad=phase==1?new int[10]:new int[]{1,id-1,sequence,a?16384:b?-16384:0,
                    a?-8192:b?8192:0,a?600:b?-900:0,a?-700:b?1100:0,b&&phase==2?255:0,a?255:0,a?500:b?-900:0};
                for(int word:pad)check(view[pos++]==word,"Independent reserved port and trigger/axis release");
                ++metrics[6];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"New scheduled publication receipt");
            ++metrics[7];
            final int[][] oracle=new int[5][];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2&&phase>=2?16384:0)-(id==3?16384*phase:0);
                final int y=(id==1?-88:-initial)-(id==2&&phase>=2?8192:0)+(id==3?8192*phase:0);
                oracle[id]=new int[]{id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==oracle[id][k],"Independent scheduled position readback");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[9];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Actual scheduler publication roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed per-guest publication");
                metrics[8]+=count;
                check(readers[self].latest(ticket)==objectives[self],"No objective replacement from pad input");
            }
            check(pos==view.length,"Complete native host and guest wire readback");
        }
    }

    // Keep each peer's real receive deadline independent within one committed lifetime.
    private static void restartStaggeredPadExpiryResume(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        final int[] offsets={1040,1080,1090};
        for(int phase=1;phase<=3;phase++){
            final int tick=12+phase,offered=phase==1?count-1:phase==3?1:0;
            int[] envelope=null;
            if(offered!=0){
                envelope=new int[13+9*offered];
                final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                    ticket.sceneEpoch,offered};
                System.arraycopy(prefix,0,envelope,0,13);
                int pos=13;
                for(int self=2;self<=count;self++){
                    if(phase==3&&self!=2)continue;
                    final boolean a=self==2,b=self==3;
                    final int sign=phase==1?1:-1,sequence=phase==1?5:6;
                    final int[] raw={a?sign*8192:b?16384:0,a?-sign*16384:b?-8192:0,
                        a?sign*400:b?700:0,a?-sign*600:b?-800:0,b?255:0,a&&phase==1?255:0};
                    final long at=800000L+10000L*count+1000L*self+offsets[phase-1];
                    final int[] captured=captureRestartStaggeredPad(count,self,phase,raw,at);
                    check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                        (phase==1||captured[1]==serials[self]+1),"Fresh independent physical report");
                    serials[self]=captured[1];
                    final int[] expected={1,serials[self],1,a?sign*250:b?500:0,a?-sign*500:b?-250:0,
                        raw[2],raw[3],a&&phase==1?1:0,b?1:0,(self&1)!=0?1:0};
                    check(java.util.Arrays.equals(captured,expected),"Exact quantized physical sample");
                    final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                        RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],a?sign*700:b?-800:0,
                            captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                    check(input.matches(ticket)&&input.sequence==sequence,"Valid next sequence in same committed scope");
                    final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                        (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,a&&phase==1?40:249};
                    System.arraycopy(row,0,envelope,pos,9);pos+=9;
                    ++metrics[0];
                }
                check(pos==envelope.length,"Exact sparse report envelope");
            }
            final int[] view=pollRestartStaggeredPad(count,phase,envelope,400000L+1000L*count+offsets[phase-1]);
            final int n=4+6*count,mask=phase==2?remote&~2:remote;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete scheduled readback");
            int pos=0;
            final int[] header={1,0,phase==1?remote:phase==3?2:0,phase==2?2:0,mask,
                ticket.sceneEpoch,ticket.participants,3,phase==1?1:0};
            for(int word:header)check(view[pos++]==word,"Exact independent deadline and control transition");
            if(phase==1)++metrics[10];
            if(phase==2)++metrics[1];
            if(phase==3)++metrics[2];
            for(int id=2;id<=count;id++){
                final boolean a=id==2,b=id==3,absent=a&&phase==2;
                final int sign=phase==3?-1:1,sequence=a&&phase==3?6:5;
                final int[] row=absent?new int[9]:new int[]{id,sequence,ticket.sceneEpoch,
                    a?sign*250:b?500:0,a?-sign*500:b?-250:0,a?sign*700:b?-800:0,
                    a&&phase==1?1:b?2:0,a?sign*400:b?700:0,a?-sign*600:b?-800:0};
                for(int word:row)check(view[pos++]==word,"No expired row or renewed sequence");
                if(phase>=2&&!a)++metrics[3];
            }
            for(int id=2;id<=count;id++){
                final boolean a=id==2,b=id==3,absent=a&&phase==2;
                final int sign=phase==3?-1:1,sequence=a&&phase==3?6:5;
                final int[] pad=absent?new int[10]:new int[]{1,id-1,sequence,a?sign*8192:b?16384:0,
                    a?-sign*16384:b?-8192:0,a?sign*400:b?700:0,a?-sign*600:b?-800:0,
                    b?255:0,a&&phase==1?255:0,a?sign*700:b?-800:0};
                for(int word:pad)check(view[pos++]==word,"Exact independent port and trigger state");
                ++metrics[absent?6:a||b?4:5];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"New source readback receipt");
            ++metrics[7];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?16384+(phase<=2?8192:0):id==3?16384*(phase-3):0);
                final int y=(id==1?-88:-initial)+(id==2?-8192-(phase<=2?16384:0):id==3?8192*(3-phase):0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh input moves its lane");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[9];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Actual scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[8]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
            }
            check(pos==view.length,"Complete native and Java readback");
        }
    }


    // Fresh right-stick and action reports need no translational input.
    // This uses the same committed tap, inbox, scheduler and source publication.
    private static void restartStationaryLookActions(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=15+phase,offset=1090+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final boolean fire=phase==2&&self!=3,jump=phase==2&&self!=2;
                final int sequence=(self==2?6:5)+phase;
                final int[] raw={0,0,1000*self,-1200*self,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartStationaryLookActions(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"New stationary physical report");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,0,0,raw[2],raw[3],
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact stationary look and actions");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],-700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid independent next report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete stationary report envelope");
            final int[] view=pollRestartStationaryLookActions(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete stationary scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Fresh controls without retirement or rebind");
            for(int id=2;id<=count;id++){
                final boolean fire=phase==2&&id!=3,jump=phase==2&&id!=2;
                final int sequence=(id==2?6:5)+phase;
                final int[] row={id,sequence,ticket.sceneEpoch,0,0,-700*id,
                    (fire?1:0)|(jump?2:0),1000*id,-1200*id};
                for(int word:row)check(view[pos++]==word,"Independent look and action command");
            }
            for(int id=2;id<=count;id++){
                final boolean fire=phase==2&&id!=3,jump=phase==2&&id!=2;
                final int sequence=(id==2?6:5)+phase;
                final int[] pad={1,id-1,sequence,0,0,1000*id,-1200*id,
                    jump?255:0,fire?255:0,-700*id};
                for(int word:pad)check(view[pos++]==word,"Exact separate port, look and action state");
                ++metrics[phase];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh stationary source publication");
            ++metrics[3];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?16384:0);
                final int y=(id==1?-88:-initial)+(id==2?-8192:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"No synthetic displacement or pose change from look/actions");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[5];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[4]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[6];
            }
            check(pos==view.length,"Complete stationary native and Java readback");
        }
    }

    // Switch movement axes without dropping held look/actions or other lanes.
    private static void restartOrthogonalPadSwitch(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=17+phase,offset=1170+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final boolean fire=self!=3,jump=self!=2;
                final int sequence=(self==2?8:7)+phase;
                final int mx=self==2&&phase==1?250:self==3&&phase==2?-250:0;
                final int my=self==2&&phase==2?250:self==3&&phase==1?-250:0;
                final int[] raw={mx==0?0:mx>0?8192:-8192,my==0?0:my>0?8192:-8192,
                    1000*self,-1200*self,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartOrthogonalPadSwitch(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh physical report with independent axes");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,raw[2],raw[3],
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact quantized orthogonal movement and held actions");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],-700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid independent next report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete orthogonal report envelope");
            final int[] view=pollRestartOrthogonalPadSwitch(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete orthogonal scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Fresh controls without retirement or rebind");
            for(int id=2;id<=count;id++){
                final boolean fire=id!=3,jump=id!=2;
                final int sequence=(id==2?8:7)+phase;
                final int mx=id==2&&phase==1?250:id==3&&phase==2?-250:0;
                final int my=id==2&&phase==2?250:id==3&&phase==1?-250:0;
                final int[] row={id,sequence,ticket.sceneEpoch,mx,my,-700*id,
                    (fire?1:0)|(jump?2:0),1000*id,-1200*id};
                for(int word:row)check(view[pos++]==word,"Exact independently switched movement axis and held look/actions");
            }
            for(int id=2;id<=count;id++){
                final boolean fire=id!=3,jump=id!=2;
                final int sequence=(id==2?8:7)+phase;
                final int lx=id==2&&phase==1?8192:id==3&&phase==2?-8192:0;
                final int ly=id==2&&phase==2?8192:id==3&&phase==1?-8192:0;
                final int[] pad={1,id-1,sequence,lx,ly,1000*id,-1200*id,
                    jump?255:0,fire?255:0,-700*id};
                for(int word:pad)check(view[pos++]==word,"Exact active axis, released axis, and independent held controls");
                ++metrics[lx!=0?1:ly!=0?2:3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh orthogonal source publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?24576:id==3&&phase==2?-8192:0);
                final int y=(id==1?-88:-initial)+(id==2&&phase==1?-8192:id==3?-8192:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only the selected movement axis accumulates, with stable other source fields");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete orthogonal native and Java readback");
        }
    }

    // A release of one action must not neutralize other held controls.
    private static void restartIndependentActionRelease(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=19+phase,offset=1250+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final boolean fire=phase==1||phase==2&&self!=2||phase==3&&self==2,
                    jump=phase==1||phase==2&&self!=3||phase==3&&self==3;
                final int sequence=(self==2?10:9)+phase;
                final int mx=self==2?250:self==3?-250:0;
                final int my=self==2?-250:self==3?250:0;
                final int[] raw={mx==0?0:mx>0?8192:-8192,my==0?0:my>0?8192:-8192,
                    1000*self,-1200*self,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartIndependentActionRelease(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh physical report with independent action state");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,raw[2],raw[3],
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact diagonal movement and independently held/released actions");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],-700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid independent next report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete action release report envelope");
            final int[] view=pollRestartIndependentActionRelease(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete action release scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Fresh controls without retirement or rebind");
            for(int id=2;id<=count;id++){
                final boolean fire=phase==1||phase==2&&id!=2||phase==3&&id==2,
                    jump=phase==1||phase==2&&id!=3||phase==3&&id==3;
                final int sequence=(id==2?10:9)+phase;
                final int mx=id==2?250:id==3?-250:0;
                final int my=id==2?-250:id==3?250:0;
                final int[] row={id,sequence,ticket.sceneEpoch,mx,my,-700*id,
                    (fire?1:0)|(jump?2:0),1000*id,-1200*id};
                for(int word:row)check(view[pos++]==word,"Exact independent action bits with unchanged axes and look");
            }
            for(int id=2;id<=count;id++){
                final boolean fire=phase==1||phase==2&&id!=2||phase==3&&id==2,
                    jump=phase==1||phase==2&&id!=3||phase==3&&id==3;
                final int sequence=(id==2?10:9)+phase;
                final int lx=id==2?8192:id==3?-8192:0;
                final int ly=id==2?-8192:id==3?8192:0;
                final int[] pad={1,id-1,sequence,lx,ly,1000*id,-1200*id,
                    jump?255:0,fire?255:0,-700*id};
                for(int word:pad)check(view[pos++]==word,"Exact independent trigger state and retained movement/look");
                ++metrics[fire&&jump?1:fire||jump?2:3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh action release source publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?24576+8192*phase:id==3?-8192-8192*phase:0);
                final int y=(id==1?-88:-initial)+(id==2?-8192*phase:id==3?-8192+8192*phase:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Both intended axes accumulate independently of action bits");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete action release native and Java readback");
        }
    }

    // Valid sparse reports in one committed lifetime, without any expiry or rebind.
    private static void restartInterleavedFreshPadReports(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=22+phase,offset=1370+20*phase;
            final int sender=phase==1?2:phase==2&&count>=3?3:0;
            final int offered=sender==0?0:1;
            final int changed=sender==0?0:1<<(sender-1);
            int[] envelope=null;
            if(sender!=0){
                final int sequence=sender==2?14:13;
                final int[] raw={sender==3?8192:0,sender==2?8192:0,-1000*sender,
                    1200*sender,sender==2?255:0,sender==3?255:0};
                final long at=800000L+10000L*count+1000L*sender+offset;
                final int[] captured=captureRestartInterleavedFreshPadReports(count,sender,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1,"New independent physical report");
                final int[] expected={1,captured[1],1,sender==3?250:0,sender==2?250:0,
                    raw[2],raw[3],sender==3?1:0,sender==2?1:0,(sender&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact sparse fresh physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],700*sender,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid next sequence in same committed scope");
                envelope=new int[]{370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                    ticket.sceneEpoch,offered,sender,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                ++metrics[0];
            }
            final int[] view=pollRestartInterleavedFreshPadReports(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete interleaved scheduler readback");
            int pos=0;
            final int[] header={1,0,changed,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"No false change or expired row");
            if(sender==0)++metrics[2];
            for(int id=2;id<=count;id++){
                final boolean updated=id==2||id==3&&phase>=2;
                final int sequence=id==2?14:updated?13:12;
                final int mx=id==3?(updated?250:-250):0;
                final int my=id==2?250:id==3&&!updated?250:0;
                final boolean fire=id==3&&updated,jump=id==2||id==3&&!updated;
                final int[] row={id,sequence,ticket.sceneEpoch,mx,my,updated?700*id:-700*id,
                    (fire?1:0)|(jump?2:0),updated?-1000*id:1000*id,updated?1200*id:-1200*id};
                for(int word:row)check(view[pos++]==word,"Exact new or still-fresh previous report");
                if(id!=sender)++metrics[1];
            }
            for(int id=2;id<=count;id++){
                final boolean updated=id==2||id==3&&phase>=2;
                final int sequence=id==2?14:updated?13:12;
                final int lx=id==3?(updated?8192:-8192):0;
                final int ly=id==2?8192:id==3&&!updated?8192:0;
                final boolean fire=id==3&&updated,jump=id==2||id==3&&!updated;
                final int[] pad={1,id-1,sequence,lx,ly,updated?-1000*id:1000*id,
                    updated?1200*id:-1200*id,jump?255:0,fire?255:0,updated?700*id:-700*id};
                for(int word:pad)check(view[pos++]==word,"Exact port with independently retained sequence");
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source without forced input renewal");
            ++metrics[3];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?49152:id==3?-40960+8192*(phase-1):0);
                final int y=(id==1?-88:-initial)+(id==2?-24576+8192*phase:id==3?24576:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Independent motion continues from fresh retained commands");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[5];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[4]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[6];
            }
            check(pos==view.length,"Complete interleaved native and Java readback");
        }
    }

    // A genuinely new capture of the same held controls renews only its own report.
    private static void restartHeldPadRefresh(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=25+phase,offset=phase==1?1440:1500,offered=phase==1?count-1:0;
            int[] envelope=null;
            if(offered!=0){
                envelope=new int[13+9*offered];
                final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                    ticket.sceneEpoch,offered};
                System.arraycopy(prefix,0,envelope,0,13);
                int pos=13;
                for(int self=2;self<=count;self++){
                    final boolean a=self==2,b=self==3,moving=a||b;
                    final int sequence=a?15:b?14:13;
                    final int[] raw={b?8192:0,a?8192:0,moving?-1000*self:1000*self,
                        moving?1200*self:-1200*self,a?255:0,b?255:0};
                    final long at=800000L+10000L*count+1000L*self+offset;
                    final int[] captured=captureRestartHeldPadRefresh(count,self,phase,raw,at);
                    check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1,"New physical capture of identical controls");
                    final int[] expected={1,captured[1],1,b?250:0,a?250:0,raw[2],raw[3],
                        b?1:0,a?1:0,(self&1)!=0?1:0};
                    check(java.util.Arrays.equals(captured,expected),"Exact unchanged control values");
                    final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                        RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],moving?700*self:-700*self,
                            captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                    check(input.matches(ticket)&&input.sequence==sequence,"Fresh sequence for unchanged physical sample");
                    final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                        (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                    System.arraycopy(row,0,envelope,pos,9);pos+=9;
                    ++metrics[0];
                }
                check(pos==envelope.length,"Complete refresh report envelope");
            }
            final int[] view=pollRestartHeldPadRefresh(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete held-control scheduler readback");
            int pos=0;
            final int[] header={1,0,phase==1?remote:0,0,remote,ticket.sceneEpoch,ticket.participants,3,count-1};
            for(int word:header)check(view[pos++]==word,"Exact fresh sequence and boundary evidence");
            if(phase==2){++metrics[2];metrics[7]+=count-1;}
            for(int id=2;id<=count;id++){
                final boolean a=id==2,b=id==3,moving=a||b;
                final int sequence=a?15:b?14:13;
                final int[] row={id,sequence,ticket.sceneEpoch,b?250:0,a?250:0,moving?700*id:-700*id,
                    (b?1:0)|(a?2:0),moving?-1000*id:1000*id,moving?1200*id:-1200*id};
                for(int word:row)check(view[pos++]==word,"Identical held command, independent new sequence");
                if(phase==2)++metrics[1];
            }
            for(int id=2;id<=count;id++){
                final boolean a=id==2,b=id==3,moving=a||b;
                final int sequence=a?15:b?14:13;
                final int[] pad={1,id-1,sequence,b?8192:0,a?8192:0,moving?-1000*id:1000*id,
                    moving?1200*id:-1200*id,a?255:0,b?255:0,moving?700*id:-700*id};
                for(int word:pad)check(view[pos++]==word,"Exact renewed port with unchanged values");
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source without invented input");
            ++metrics[3];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?49152:id==3?-24576+8192*phase:0);
                final int y=(id==1?-88:-initial)+(id==2?8192*phase:id==3?24576:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Exactly one independent fixture update per frame");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[5];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[4]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[6];
            }
            check(pos==view.length,"Complete held-control native and Java readback");
        }
    }

    // Recenter right-stick axes without neutralizing locomotion, actions or heading metadata.
    private static void restartIndependentLookRecenter(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=27+phase,offset=1500+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final boolean fire=self==3,jump=self==2;
                final int sequence=(self==2?15:self==3?14:13)+phase;
                final int mx=self==3?250:0;
                final int my=self==2?250:0;
                final int rx=self==4?4000:self==3&&phase==1?-3000:0;
                final int ry=self==4?-4800:self==2&&phase==1?2400:0;
                final int[] raw={mx==0?0:8192,my==0?0:8192,rx,ry,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartIndependentLookRecenter(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh physical report of independent right-stick recenter");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,raw[2],raw[3],
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact recentered look axes with held movement/actions");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],self==4?-700*self:700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid independent next report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete look recenter report envelope");
            final int[] view=pollRestartIndependentLookRecenter(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete look recenter scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Fresh controls without retirement or rebind");
            for(int id=2;id<=count;id++){
                final boolean fire=id==3,jump=id==2;
                final int sequence=(id==2?15:id==3?14:13)+phase;
                final int mx=id==3?250:0;
                final int my=id==2?250:0;
                final int rx=id==4?4000:id==3&&phase==1?-3000:0;
                final int ry=id==4?-4800:id==2&&phase==1?2400:0;
                final int[] row={id,sequence,ticket.sceneEpoch,mx,my,id==4?-700*id:700*id,
                    (fire?1:0)|(jump?2:0),rx,ry};
                for(int word:row)check(view[pos++]==word,"Exact independent look recenter without changing movement or actions");
            }
            for(int id=2;id<=count;id++){
                final boolean fire=id==3,jump=id==2;
                final int sequence=(id==2?15:id==3?14:13)+phase;
                final int lx=id==3?8192:0;
                final int ly=id==2?8192:0;
                final int rx=id==4?4000:id==3&&phase==1?-3000:0;
                final int ry=id==4?-4800:id==2&&phase==1?2400:0;
                final int[] pad={1,id-1,sequence,lx,ly,rx,ry,
                    jump?255:0,fire?255:0,id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Exact released look axes, retained left stick and actions");
                ++metrics[rx!=0&&ry!=0?3:rx!=0||ry!=0?1:2];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh look recenter source publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?49152:id==3?-8192+8192*phase:0);
                final int y=(id==1?-88:-initial)+(id==2?16384+8192*phase:id==3?24576:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Movement accumulates independently of look axes and source heading stays stable");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete look recenter native and Java readback");
        }
    }

    // Quantize analog A/RT pressure independently across the real guest-to-host fixture path.
    private static void restartAnalogActionThreshold(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1];
        for(int self=2;self<=count;self++){
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==17,"Existing complete objective");
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=29+phase,offset=1580+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int a=self==2?126+phase:self==3?(phase==1?128:127):(phase==2?128:127);
                final int rt=self==2?(phase==1?128:phase==2?127:129):
                    self==3?(phase==2?128:127):(phase==2?128:127);
                final boolean fire=rt>=128,jump=a>=128;
                final int sequence=(self==2?17:self==3?16:15)+phase;
                final int mx=self==3?250:0;
                final int my=self==2?250:0;
                final int rx=self==4?4000:0;
                final int ry=self==4?-4800:0;
                final int[] raw={mx==0?0:8192,my==0?0:8192,rx,ry,a,rt};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartAnalogActionThreshold(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh analog pressure report");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,raw[2],raw[3],
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact pressure-to-action conversion at threshold");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],self==4?-700*self:700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid independent next report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete analog pressure report envelope");
            final int[] view=pollRestartAnalogActionThreshold(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete analog pressure scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Fresh controls without retirement or rebind");
            for(int id=2;id<=count;id++){
                final boolean fire=id==2?phase!=2:phase==2,
                    jump=id==2?phase>=2:id==3?phase==1:phase==2;
                final int sequence=(id==2?17:id==3?16:15)+phase;
                final int mx=id==3?250:0;
                final int my=id==2?250:0;
                final int rx=id==4?4000:0;
                final int ry=id==4?-4800:0;
                final int[] row={id,sequence,ticket.sceneEpoch,mx,my,id==4?-700*id:700*id,
                    (fire?1:0)|(jump?2:0),rx,ry};
                for(int word:row)check(view[pos++]==word,"Exact independently quantized action bits");
            }
            for(int id=2;id<=count;id++){
                final boolean fire=id==2?phase!=2:phase==2,
                    jump=id==2?phase>=2:id==3?phase==1:phase==2;
                final int sequence=(id==2?17:id==3?16:15)+phase;
                final int lx=id==3?8192:0;
                final int ly=id==2?8192:0;
                final int rx=id==4?4000:0;
                final int ry=id==4?-4800:0;
                final int[] pad={1,id-1,sequence,lx,ly,rx,ry,
                    jump?255:0,fire?255:0,id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Exact independent digital host actions from valid analog pressure");
                ++metrics[fire&&jump?1:fire||jump?2:3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh analog pressure source publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?49152:id==3?8192+8192*phase:0);
                final int y=(id==1?-88:-initial)+(id==2?32768+8192*phase:id==3?24576:0);
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Movement accumulates independently of action threshold and source heading stays stable");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete analog pressure native and Java readback");
        }
    }

    // Valid physical movement reports at the dead-zone boundary and both
    // signed full-scale endpoints. Keep independent look and action intent.
    private static void restartAxisBoundary(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        // Literal raw and wire-value oracle, independent of native conversion.
        final int[][][] samples={
            {{4096,-4096,0,0},{4097,-4097,125,-125},{-32768,32767,-1000,1000}},
            {{4097,-4097,125,-125},{-32768,32767,-1000,1000},{-4096,4096,0,0}},
            {{32767,-32768,1000,-1000},{-4096,4096,0,0},{-4097,4097,-125,125}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?49152:id==3?32768:0);
            y[id]=(id==1?-88:-initial)+(id==2?57344:id==3?24576:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=32+phase,offset=1700+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int[] sample=samples[self-2][phase-1];
                final boolean fire=self!=2,jump=self!=3;
                final int sequence=(self==2?20:self==3?19:18)+phase;
                final int rx=1000*self,ry=-1200*self;
                final int[] raw={sample[0],sample[1],rx,ry,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartAxisBoundary(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh axis boundary report");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,sample[2],sample[3],rx,ry,
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact dead-zone and full-scale wire values");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],self==4?-700*self:700*self,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence&&
                    input.moveX==sample[2]&&input.moveY==sample[3],"Valid scoped axis boundary report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete axis boundary envelope");
            final int[] view=pollRestartAxisBoundary(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete axis boundary scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Connected neutral is not input expiry");
            for(int id=2;id<=count;id++){
                final int[] sample=samples[id-2][phase-1];
                final int sequence=(id==2?20:id==3?19:18)+phase;
                final int[] row={id,sequence,ticket.sceneEpoch,sample[2],sample[3],id==4?-700*id:700*id,
                    (id!=2?1:0)|(id!=3?2:0),1000*id,-1200*id};
                for(int word:row)check(view[pos++]==word,"Exact independent normalized controls");
            }
            for(int id=2;id<=count;id++){
                final int[] sample=samples[id-2][phase-1];
                final int sequence=(id==2?20:id==3?19:18)+phase;
                final int lx=sample[2]==0?0:sample[0],ly=sample[3]==0?0:sample[1];
                final int[] pad={1,id-1,sequence,lx,ly,1000*id,-1200*id,
                    id!=3?255:0,id!=2?255:0,id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Host pad preserves first nonzero bin and exact endpoints");
                x[id]+=lx;y[id]+=ly;
                ++metrics[sample[2]==0?1:Math.abs(sample[2])==125?2:3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh axis boundary publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Exact independent synthetic pose accumulation");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete axis boundary native and Java readback");
        }
    }

    // Independent exact right-stick endpoints and one-count deflection.
    private static void restartLookRange(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        // Right-stick values are exact signed raw values, not movement
        // bins. Heading metadata independently crosses the signed limits.
        final int[][][] samples={
            {{1,-1,18000},{32767,-32768,-18000},{-32768,32767,0}},
            {{32767,-32768,-18000},{-32768,32767,0},{1,-1,18000}},
            {{-32768,32767,0},{1,-1,18000},{32767,-32768,-18000}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?20481:id==3?4097:id==4?28670:0);
            y[id]=(id==1?-88:-initial)+(id==2?86014:id==3?53246:id==4?-28671:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=3;phase++){
            final int tick=35+phase,offset=1820+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int[] sample=samples[self-2][phase-1];
                final boolean fire=self!=2,jump=self!=3;
                final int sequence=(self==2?23:self==3?22:21)+phase;
                final int mx=self==2?250:0,my=self==3?-250:0;
                final int rx=sample[0],ry=sample[1],yaw=sample[2];
                final int[] raw={self==2?8192:0,self==3?-8192:0,rx,ry,jump?255:0,fire?255:0};
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartLookRange(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh look range report");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,rx,ry,
                    fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact signed look values, independent movement bins and actions");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence&&
                    input.moveX==mx&&input.moveY==my&&input.lookX==rx&&input.lookY==ry&&input.yaw==yaw,"Valid scoped look range report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete look range envelope");
            final int[] view=pollRestartLookRange(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete look range scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"All independent look reports remain fresh");
            for(int id=2;id<=count;id++){
                final int[] sample=samples[id-2][phase-1];
                final int sequence=(id==2?23:id==3?22:21)+phase;
                final int[] row={id,sequence,ticket.sceneEpoch,id==2?250:0,id==3?-250:0,sample[2],
                    (id!=2?1:0)|(id!=3?2:0),sample[0],sample[1]};
                for(int word:row)check(view[pos++]==word,"Exact independent normalized controls");
            }
            for(int id=2;id<=count;id++){
                final int[] sample=samples[id-2][phase-1];
                final int sequence=(id==2?23:id==3?22:21)+phase;
                final int lx=id==2?8192:0,ly=id==3?-8192:0;
                final int[] pad={1,id-1,sequence,lx,ly,sample[0],sample[1],
                    id!=3?255:0,id!=2?255:0,sample[2]};
                for(int word:pad)check(view[pos++]==word,"Host look keeps signed raw values and separate yaw metadata");
                x[id]+=lx;y[id]+=ly;
                ++metrics[sample[0]==1?1:sample[0]==32767?2:3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh look range publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Exact independent synthetic pose accumulation");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete look range native and Java readback");
        }
    }


    // Two successive legitimate reports may share one millisecond.
    // Only the last captured report is published; no extra original Poll.
    private static void restartSameMillisecond(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        // Each row has two complete, independently valid pad reports.
        // [lx,ly,rx,ry,A,RT] followed by the latest six values.
        final int[][][] pairs={
            {{8192,0,500,-600,0,255, 0,0,0,-600,0,0},
             {8192,0,500,-600,255,255, -8192,0,-500,600,255,0}},
            {{0,-8192,700,800,255,0, 0,-8192,0,0,0,0},
             {0,-8192,700,-800,0,0, 0,8192,0,0,0,255}},
            {{0,0,-900,1000,0,0, 0,8192,-900,1000,255,255},
             {0,8192,-900,1000,255,255, 0,0,0,0,0,0}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?45057:id==3?4097:id==4?28670:0);
            y[id]=(id==1?-88:-initial)+(id==2?86014:id==3?28670:id==4?-28671:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=38+phase,offset=1940+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int[] pair=pairs[self-2][phase-1];
                final int sequence=(self==2?26:self==3?25:24)+phase;
                final int mx=pair[6]/8192*250,my=pair[7]/8192*250;
                final int rx=pair[8],ry=pair[9],yaw=self==4?-700*self:700*self;
                final boolean fire=pair[11]==255,jump=pair[10]==255;
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartSameMillisecond(count,self,phase,pair,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+2),"Both equal-clock captures advance the serial");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,mx,my,rx,ry,fire?1:0,jump?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Only complete latest report is selected");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Exactly one next wire sequence per selected report");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                metrics[0]+=2;
                ++metrics[1];
                if((pair[4]==255&&!jump)||(pair[5]==255&&!fire))++metrics[2];
            }
            check(pos==envelope.length,"Complete latest-report envelope");
            final int[] view=pollRestartSameMillisecond(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete latest-report scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"No stale first report or false retirement");
            for(int id=2;id<=count;id++){
                final int[] pair=pairs[id-2][phase-1];
                final int sequence=(id==2?26:id==3?25:24)+phase;
                final int[] row={id,sequence,ticket.sceneEpoch,pair[6]/8192*250,pair[7]/8192*250,
                    id==4?-700*id:700*id,(pair[11]==255?1:0)|(pair[10]==255?2:0),pair[8],pair[9]};
                for(int word:row)check(view[pos++]==word,"Exact latest independent control row");
            }
            for(int id=2;id<=count;id++){
                final int[] pair=pairs[id-2][phase-1];
                final int sequence=(id==2?26:id==3?25:24)+phase;
                final int[] pad={1,id-1,sequence,pair[6],pair[7],pair[8],pair[9],pair[10],pair[11],
                    id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only latest report reaches reserved port");
                x[id]+=pair[6];y[id]+=pair[7];
                ++metrics[3];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh latest-report publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only selected report contributes to synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
            }
            check(pos==view.length,"Complete latest-report native and Java readback");
        }
    }

    // Two distinct legitimate captures and encoded inputs before a writer
    // selection. Exercise the actual selector with fixture-owned one-slot
    // queues; no Client, Server, output lock or socket is constructed.
    private static void restartQueuedPad(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final RoomTls.GuestMotionSelector[] selectors=new RoomTls.GuestMotionSelector[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] pairs={
            {{8192,0,123,-456,0,255, 0,8192,123,-456,255,0},
             {0,8192,123,-456,255,0, -8192,0,-123,456,0,255}},
            {{0,8192,789,-987,255,0, 8192,0,-789,987,0,255},
             {8192,0,-789,987,0,255, 0,-8192,789,-987,0,0}},
            {{0,0,111,-222,255,255, 0,0,-111,222,0,0},
             {0,0,-111,222,0,0, 8192,-8192,111,-222,255,255}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?36865:id==3?4097:id==4?28670:0);
            y[id]=(id==1?-88:-initial)+(id==2?86014:id==3?28670:id==4?-20479:0);
            if(id!=1){
                selectors[id]=new RoomTls.GuestMotionSelector();
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=40+phase,offset=2020+40*phase,offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int[] pair=pairs[self-2][phase-1];
                final int sequence=(self==2?28:self==3?27:26)+2*phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartQueuedPad(count,self,phase,pair,at);
                check(captured!=null&&captured.length==20&&captured[0]==1&&captured[10]==1&&
                    captured[11]==captured[1]+1&&(phase==1||captured[1]==serials[self]+1),
                    "Both distinct captures independently read");
                serials[self]=captured[11];
                final ArrayBlockingQueue<RoomTls.QueuedGuestMotion> inputQueue=new ArrayBlockingQueue<>(1),
                    cameraQueue=new ArrayBlockingQueue<>(1);
                final long clock=at*1000000L;
                RoomTls.QueuedGuestMotion latest=null;
                for(int k=0;k<2;k++){
                    final int base=6*k,from=10*k;
                    final int[] expected={1,captured[from+1],1,pair[base]/8192*250,pair[base+1]/8192*250,
                        pair[base+2],pair[base+3],pair[base+5]==255?1:0,pair[base+4]==255?1:0,(self&1)!=0?1:0};
                    for(int a=0;a<10;a++)check(captured[from+a]==expected[a],"Exact independent capture");
                    final int seq=sequence-1+k;
                    final byte[] frame=RoomHumanInputWire.encode(ticket,seq,captured[from+3],captured[from+4],yaw,
                        captured[from+5],captured[from+6],captured[from+7]!=0,captured[from+8]!=0);
                    final RoomHumanInputWire.Input decoded=RoomHumanInputWire.parse(RoomWire.decode(frame));
                    check(decoded.matches(ticket)&&decoded.sequence==seq,"Both valid encoded sequences");
                    final RoomTls.QueuedGuestMotion queued=new RoomTls.QueuedGuestMotion(frame,clock-(k==0?3000000L:0L),false);
                    check(queued.freshAt(clock),"Valid pending input");
                    if(k!=0){
                        check(inputQueue.peek()==latest,"Older encoded report pending before replacement");
                        inputQueue.clear();
                        ++metrics[1];
                    }
                    check(inputQueue.offer(queued),"Newest-only fixture queue");
                    latest=queued;
                    ++metrics[0];
                }
                final int eyeSeq=10*phase+self;
                final RoomTls.QueuedGuestMotion eye=new RoomTls.QueuedGuestMotion(
                    RoomCameraEyeWire.encode(ticket,eyeSeq,100*self,200*self,170,100*self,200*self,0,900*self),clock,true);
                check(cameraQueue.offer(eye),"Independent pending eye");
                final RoomTls.GuestMotionSelector selector=selectors[self];
                if(phase==1){
                    final RoomTls.QueuedGuestMotion first=selector.next(cameraQueue,inputQueue);
                    check(first==eye&&first.freshAt(clock)&&
                        RoomCameraEyeWire.parse(RoomWire.decode(first.frame)).sequence==eyeSeq,
                        "First selection uses independent eye");
                    ++metrics[3];
                    final RoomTls.QueuedGuestMotion nextEye=new RoomTls.QueuedGuestMotion(
                        RoomCameraEyeWire.encode(ticket,eyeSeq+1,100*self+1,200*self,170,100*self+1,200*self,0,900*self),clock,true);
                    check(cameraQueue.offer(nextEye),"Eye remains continuously pending");
                    final RoomTls.QueuedGuestMotion selected=selector.next(cameraQueue,inputQueue);
                    check(selected==latest&&cameraQueue.peek()==nextEye,"Pending input selected before next eye");
                    check(selector.next(cameraQueue,inputQueue)==nextEye,"Second eye retained independently");
                    ++metrics[3];
                }else{
                    check(selector.next(cameraQueue,inputQueue)==latest&&cameraQueue.peek()==eye,
                        "Input selected first after last eye");
                    check(selector.next(cameraQueue,inputQueue)==eye,"Pending eye follows input");
                    ++metrics[3];
                    ++metrics[4];
                }
                check(inputQueue.isEmpty()&&cameraQueue.isEmpty(),"Both independent queues drained");
                check(latest!=null&&latest.freshAt(clock+250000000L)&&!latest.freshAt(clock+251000000L),
                    "Queue selection did not renew original input stamp");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(latest.frame));
                check(input.matches(ticket)&&input.sequence==sequence&&input.moveX==pair[6]/8192*250&&
                    input.moveY==pair[7]/8192*250&&input.lookX==pair[8]&&input.lookY==pair[9]&&
                    input.fire==(pair[11]==255)&&input.jump==(pair[10]==255),"Only latest selected input enters native envelope");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[2];
            }
            check(pos==envelope.length,"Complete selected input envelope");
            final int[] view=pollRestartQueuedPad(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete queued pad scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Sequence gaps are not releases or scene retirement");
            for(int id=2;id<=count;id++){
                final int[] pair=pairs[id-2][phase-1];
                final int sequence=(id==2?28:id==3?27:26)+2*phase;
                final int[] row={id,sequence,ticket.sceneEpoch,pair[6]/8192*250,pair[7]/8192*250,
                    id==4?-700*id:700*id,(pair[11]==255?1:0)|(pair[10]==255?2:0),pair[8],pair[9]};
                for(int word:row)check(view[pos++]==word,"Exact selected control, no discarded sequence");
            }
            for(int id=2;id<=count;id++){
                final int[] pair=pairs[id-2][phase-1];
                final int sequence=(id==2?28:id==3?27:26)+2*phase;
                final int[] pad={1,id-1,sequence,pair[6],pair[7],pair[8],pair[9],pair[10],pair[11],
                    id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only selected report reaches its reserved port");
                x[id]+=pair[6];y[id]+=pair[7];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh selected-input source publication");
            ++metrics[5];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only selected pad contributes to synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[7];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[6]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[8];
            }
            check(pos==view.length,"Complete queued-pad native and Java readback");
        }
    }

    // Independent source-age limits after selector removal, with a
    // fixture-owned output gate using the real immutable age predicate.
    private static void restartMotionAgeSplit(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final RoomTls.GuestMotionSelector[] selectors=new RoomTls.GuestMotionSelector[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] samples={
            {{8192,8192,111,-222,255,255},{0,-8192,333,-444,0,0}},
            {{-8192,0,555,-666,0,255},{8192,0,-555,666,255,0}},
            {{0,8192,777,-888,255,0},{-8192,0,-777,888,0,255}}
        };
        final int[] offsets={2442,2783};
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?28673:id==3?12289:id==4?36862:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?20478:id==4?-28671:0);
            if(id!=1){
                selectors[id]=new RoomTls.GuestMotionSelector();
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=42+phase,offset=offsets[phase-1],offered=count-1-(phase==1?1:0);
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            for(int self=2;self<=count;self++){
                final int[] raw=samples[self-2][phase-1];
                final boolean discard=phase==1&&self==2;
                final int sequence=(self==2?32:self==3?31:30)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long outputAt=800000L+10000L*count+1000L*self+offset;
                final long readAt=outputAt-(discard?250:0);
                final int[] captured=captureRestartMotionAgeSplit(count,self,phase,raw,readAt);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh independent capture before queue delay");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact captured values");
                final byte[] frame=RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                    captured[5],captured[6],captured[7]!=0,captured[8]!=0);
                final RoomHumanInputWire.Input decoded=RoomHumanInputWire.parse(RoomWire.decode(frame));
                check(decoded.matches(ticket)&&decoded.sequence==sequence,"Valid scoped input before selection");
                final long now=outputAt*1000000L;
                final RoomTls.QueuedGuestMotion pad=new RoomTls.QueuedGuestMotion(frame,(readAt-1)*1000000L,false);
                final int eyeSeq=40+2*phase+self;
                final RoomTls.QueuedGuestMotion eye=new RoomTls.QueuedGuestMotion(
                    RoomCameraEyeWire.encode(ticket,eyeSeq,100*self,200*self,170,100*self,200*self,0,900*self),
                    now-(phase==1?300000000L:301000000L),true);
                check(pad.freshAt((readAt-1)*1000000L)&&eye.freshAt(now-(phase==1?300000000L:301000000L)),
                    "Both reports start eligible");
                final ArrayBlockingQueue<RoomTls.QueuedGuestMotion> inputQueue=new ArrayBlockingQueue<>(1),
                    cameraQueue=new ArrayBlockingQueue<>(1);
                check(inputQueue.offer(pad)&&cameraQueue.offer(eye),"Independent pending reports");
                final RoomTls.GuestMotionSelector selector=selectors[self];
                final RoomTls.QueuedGuestMotion first=selector.next(cameraQueue,inputQueue),
                    second=selector.next(cameraQueue,inputQueue);
                check(first==eye&&second==pad&&inputQueue.isEmpty()&&cameraQueue.isEmpty(),
                    "Each selected once without renewing its stamp");
                check(eye.freshAt(now)==(phase==1)&&pad.freshAt(now)==!discard,
                    "Independent 250ms input and 300ms eye freshness");
                final RoomCameraEyeWire.Eye parsedEye=RoomCameraEyeWire.parse(RoomWire.decode(eye.frame));
                check(parsedEye.matches(ticket)&&parsedEye.sequence==eyeSeq,"Exact independent eye packet");
                ++metrics[0];
                ++metrics[phase==1?3:4];
                // This is a detached output-age decision, not a call to the
                // production socket writer or its final scope/sequence check.
                if(!pad.freshAt(now)){++metrics[1];continue;}
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(pad.frame));
                check(input.matches(ticket)&&input.sequence==sequence,"Selected eligible input");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,249};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[2];
            }
            check(pos==envelope.length,"Only eligible selected pads reach fixture bridge");
            final int[] view=pollRestartMotionAgeSplit(count,phase,envelope,400000L+1000L*count+offset);
            final int n=4+6*count,mask=phase==1?remote&~2:remote;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete split-age scheduler readback");
            pos=0;
            final int[] header={1,0,mask,phase==1?2:0,mask,ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Only expired peer loses control");
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?32:id==3?31:30)+phase;
                final boolean absent=phase==1&&id==2;
                final int[] row=absent?new int[9]:new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact eligible controls, no expired row");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?32:id==3?31:30)+phase;
                final boolean absent=phase==1&&id==2;
                final int[] pad=absent?new int[10]:new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Expired pad absent, eligible pad exact");
                if(!absent){x[id]+=raw[0];y[id]+=raw[1];}
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[5];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only eligible pad changes synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[7];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[6]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[8];
            }
            check(pos==view.length,"Complete split-age native and Java readback");
        }
    }

    // Poll-count expiry is independent of the 75ms hold and 250ms
    // receipt clocks. Use real scoped empty replies when only peer2 is present.
    private static void restartPollLimit(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] samples={
            {{8192,0,111,-222,0,255},{-8192,8192,-111,222,255,0}},
            {{0,-8192,333,-444,255,0},{0,-8192,333,-444,255,0}},
            {{-8192,0,-555,666,255,255},{-8192,0,-555,666,255,255}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?28673:id==3?12289:id==4?28670:0);
            y[id]=(id==1?-88:-initial)+(id==2?86014:id==3?20478:id==4?-20479:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=6;phase++){
            final int tick=44+phase,offset=2813+10*phase;
            final boolean newPeer2=phase==1||phase==6;
            final int offered=count-2+(newPeer2?1:0);
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            final long hostAt=400000L+1000L*count+offset;
            for(int self=2;self<=count;self++){
                if(self==2&&!newPeer2)continue;
                final int[] raw=samples[self-2][phase==6?1:0];
                final int sequence=self==2?(phase==6?36:35):(self==3?33:32)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                final int[] captured=captureRestartPollLimit(count,self,phase,raw,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh capture only for offered peers");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,(self&1)!=0?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid committed input");
                final int remaining=RoomTls.remainingInputFreshMs(hostAt-1,hostAt);
                check(remaining==249,"Independent receipt budget not limiting");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete scoped reply including idle");
            final int[] view=pollRestartPollLimit(count,phase,envelope,hostAt);
            final int n=4+6*count,mask=phase==5?remote&~2:remote;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete poll-count scheduler readback");
            pos=0;
            final int[] header={1,0,newPeer2?remote:remote&~2,phase==5?2:0,mask,
                ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Exact poll-count transition without clock expiry");
            if(phase>=2&&phase<=4)++metrics[1];
            if(phase==5)++metrics[2];
            if(phase==6)++metrics[3];
            if(offered==0)++metrics[4];
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase==6?1:0];
                final int sequence=id==2?(phase==6?36:35):(id==3?33:32)+phase;
                final boolean absent=phase==5&&id==2;
                final int[] row=absent?new int[9]:new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact retained, renewed or expired control");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase==6?1:0];
                final int sequence=id==2?(phase==6?36:35):(id==3?33:32)+phase;
                final boolean absent=phase==5&&id==2;
                final int[] pad=absent?new int[10]:new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only independently fresh pad reaches its port");
                if(!absent){x[id]+=raw[0];y[id]+=raw[1];}
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[5];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh control advances synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[7];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[6]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[8];
            }
            check(pos==view.length,"Complete poll-count native and Java readback");
        }
    }

    private static void restartControlSourceSwitch(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,int[] metrics,int[] guestMetrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] samples={
            {{-8192,8192,-111,222,255,0},{0,0,0,0,0,0}},
            {{0,-8192,333,-444,255,0},{8192,0,-333,444,0,255}},
            {{-8192,0,-555,666,255,255},{0,8192,555,-666,0,255}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?53249:id==3?12289:id==4?-20482:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-20479:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==17,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=50+phase,offset=2900+10*phase;
            final int offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            final long hostAt=400000L+1000L*count+offset;
            for(int self=2;self<=count;self++){
                final int[] raw=samples[self-2][phase-1];
                final int sequence=(self==2?36:self==3?39:38)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                // Local input provenance is metadata; the wire identity stays the guest.
                final boolean fromTouch=(self&1)==0&&!(phase==2&&self==2);
                final int[] captured=captureRestartControlSourceSwitch(count,self,phase,raw,fromTouch,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh capture only for offered peers");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,fromTouch?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid committed input");
                final int remaining=RoomTls.remainingInputFreshMs(hostAt-1,hostAt);
                check(remaining==249,"Independent receipt budget not limiting");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
                if(phase==1||self==2)++metrics[1];
                if(phase==1)++metrics[2];
                if(phase==2&&self==2)++metrics[3];
            }
            check(pos==envelope.length,"Complete scoped reply with all connected peers");
            final int[] view=pollRestartControlSourceSwitch(count,phase,envelope,hostAt);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete source-switch scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,
                ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Exact source-switch transition without retirement");
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?36:id==3?39:38)+phase;
                final int[] row=new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact new report with unchanged guest identity");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?36:id==3?39:38)+phase;
                final int[] pad=new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only independently fresh pad reaches its port");
                x[id]+=raw[0];y[id]+=raw[1];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[4];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh control advances synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[6];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[5]+=count;
                check(readers[self].latest(ticket)==objectives[self],"Objective selection unchanged");
                ++metrics[7];
                // Deliver the actual scheduler-backed codec projection to
                // the existing receiver inbox, not an authored avatar frame.
                final long receipt=900000L+10000L*count+1000L*self+410+918+10L*phase;
                final int[] received=consumeRestartSchedulerGuestReadback(count,self,phase,packed,receipt);
                final int others=ticket.participants&~(1<<(self-1));
                check(received!=null&&received.length==8+12*(count-1)+32*6,
                    "Full native receiver battle and pinned pose readback");
                final int[] guestHeader={tick,36,(int)receipt,others,count-1,32,1,0};
                int q=0;
                for(int word:guestHeader)check(received[q++]==word,"Exact receiver scope and source clocks");
                ++guestMetrics[0];
                ++guestMetrics[1];
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] want={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int word:want)check(received[q++]==word,"Native guest battle uses actual scheduler pose");
                    ++guestMetrics[2];
                }
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] want={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int word:want)check(received[q++]==word,"Pinned guest appearance uses same exact remote pose");
                    ++guestMetrics[3];
                    if(id==1)++guestMetrics[4];
                }
                for(int slot=0;slot<32;slot++){
                    final int[] want={slot,8800+slot,-8900-slot,9000+slot,slot%7==0?0:2300-slot,slot%7==0?1:0};
                    for(int word:want)check(received[q++]==word,"Independent NPC source unchanged");
                    ++guestMetrics[5];
                }
                check(q==received.length&&readers[self].latest(ticket)==objectives[self],
                    "Complete receiver readback and unchanged objective selection");
                ++guestMetrics[6];
            }
            check(pos==view.length,"Complete source-switch native and Java readback");
        }
    }

    // Complete a new independent objective source while the last actual
    // scheduler-derived world remains accepted, without renewing its age.
    private static void restartSchedulerObjectiveCompletion(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final int[] baseline=new int[27];
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++){
            baseline[i]=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                +(i==9?8:0)+(i==22?12:0);
            records.put(ids[i]).putInt(baseline[i]+(i==1?4:i==25?6:0)).putInt(3);
        }
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(ticket,18,records.array());
        check(update.partCount()==2,"New independent complete objective values");
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] x=new int[count+1],y=new int[count+1];
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?45057:id==3?20481:id==4?-28674:0);
            y[id]=(id==1?-88:-initial)+(id==2?102398:id==3?-36866:id==4?-12287:0);
            if(id!=1){
                previous[id]=readers[id].latest(ticket);
                check(previous[id]!=null&&previous[id].sequence==17,"Previous complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            clock[0]+=1000000L;
            check(reader.accept(ticket,update.body(phase-1))==
                (phase==1?RoomObjectiveChunks.Result.PENDING:RoomObjectiveChunks.Result.COMPLETE),
                "Both valid parts are needed before replacing progress");
            ++metrics[phase-1];
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==16+phase&&
                (selected==previous[self])==(phase==1),"Pending keeps the exact prior complete selection");
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartSchedulerObjectiveCompletion(count,self,phase,objectiveEnvelope(selected),
                base+942+4L*phase);
            final int others=ticket.participants&~(1<<(self-1));
            check(view!=null&&view.length==8+6*(count-1)+27*10+32*6,
                "Complete unified presentation");
            final int[] header={52,36,others,27,32,(int)(base+938),1,0};
            int q=0;
            for(int word:header)check(view[q++]==word,"Independent current source and original receipt");
            ++metrics[2];
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] want={id,x[id],y[id],sourceHeight(id,52),sourceYaw(id,52),sourceFlags(id,52)};
                for(int word:want)check(view[q++]==word,"Same actual scheduler-derived remote body");
                ++metrics[3];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Exact descriptor identity");
                final int delta=phase==2?(i==1?4:i==25?6:0):0;
                check(view[q++]==baseline[i]+delta&&view[q++]==3,"Only complete new counters appear");
                ++metrics[4];
                if(delta!=0)++metrics[5];
            }
            for(int slot=0;slot<32;slot++){
                final int[] row={slot,8800+slot,-8900-slot,9000+slot,slot%7==0?0:2300-slot,slot%7==0?1:0};
                for(int word:row)check(view[q++]==word,"Unchanged independent NPC source");
                ++metrics[6];
            }
            check(q==view.length&&reader.latest(ticket)==selected,"Exact complete current presentation");
        }
    }

    private static void restartSchedulerSkip(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[] priorX=new int[count+1],priorY=new int[count+1];
        final int[][][] samples={
            {{8192,0,222,-111,0,255},{8192,-8192,-222,111,255,0}},
            {{0,8192,-444,333,255,0},{-8192,0,444,-333,0,255}},
            {{8192,-8192,666,-555,0,255},{0,8192,-666,555,255,255}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?45057:id==3?20481:id==4?-28674:0);
            y[id]=(id==1?-88:-initial)+(id==2?102398:id==3?-36866:id==4?-12287:0);
            priorX[id]=x[id];priorY[id]=y[id];
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==18,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++){
            final int tick=52+phase,offset=2920+20*phase;
            final int offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            final long hostAt=400000L+1000L*count+offset;
            for(int self=2;self<=count;self++){
                final int[] raw=samples[self-2][phase-1];
                final int sequence=(self==2?38:self==3?41:40)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                // Local input provenance is metadata; the wire identity stays the guest.
                final boolean fromTouch=self==4;
                final int[] captured=captureRestartSchedulerSkip(count,self,phase,raw,fromTouch,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh capture only for offered peers");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,fromTouch?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid committed input");
                final int remaining=RoomTls.remainingInputFreshMs(hostAt-1,hostAt);
                check(remaining==249,"Independent receipt budget not limiting");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete scoped reply with all connected peers");
            final int[] view=pollRestartSchedulerSkip(count,phase,envelope,hostAt);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete receiver-skip scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,
                ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Exact receiver-skip transition without retirement");
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?38:id==3?41:40)+phase;
                final int[] row=new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact new report with unchanged guest identity");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?38:id==3?41:40)+phase;
                final int[] pad=new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only independently fresh pad reaches its port");
                x[id]+=raw[0];y[id]+=raw[1];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[1];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh control advances synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[2];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[3]+=count;
                final boolean held=phase==1&&self==2;
                final int selectedTick=held?52:tick;
                final long base=900000L+10000L*count+1000L*self+410;
                final long at=base+958+20L*(phase-1);
                final int[] received=consumeRestartSchedulerSkip(count,self,phase,held?null:packed,
                    objectiveEnvelope(objectives[self]),at);
                final int others=ticket.participants&~(1<<(self-1));
                check(received!=null&&received.length==8+6*(count-1)+27*10+32*6,
                    "Complete receiver-specific presentation");
                final int[] expectedHeader={selectedTick,36,others,27,32,(int)(held?base+938:at),held?0:1,0};
                int q=0;
                for(int word:expectedHeader)check(received[q++]==word,"Exact independently selected world and receipt");
                ++metrics[held?4:5];
                if(phase==2&&self==2)++metrics[6];
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] want={id,held?priorX[id]:x[id],held?priorY[id]:y[id],
                        sourceHeight(id,selectedTick),sourceYaw(id,selectedTick),sourceFlags(id,selectedTick)};
                    for(int word:want)check(received[q++]==word,"Only actually delivered world becomes visible");
                    ++metrics[7];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(received[q++]==(value&255),"Unchanged descriptor identity");
                    final int expected=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                        +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                        +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0);
                    check(received[q++]==expected&&received[q++]==3,"Completed objective source remains exact");
                    ++metrics[8];
                }
                for(int slot=0;slot<32;slot++){
                    final int[] want={slot,8800+slot,-8900-slot,9000+slot,slot%7==0?0:2300-slot,slot%7==0?1:0};
                    for(int word:want)check(received[q++]==word,"Independent NPC values remain exact");
                    ++metrics[9];
                }
                check(q==received.length&&readers[self].latest(ticket)==objectives[self],
                    "Complete readback with unchanged objective selection");
            }
            check(pos==view.length,"Complete receiver-skip native and Java readback");
        }
    }

    private static void restartSchedulerHostObjectiveFanout(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,long[] clock,int[] metrics)throws Exception{
        final byte[] captured=captureRestartSchedulerHostObjectives(count);
        check(captured!=null&&captured.length==36+27*16,"New committed host objective capture");
        final ByteBuffer in=ByteBuffer.wrap(captured);
        final byte[] session=new byte[16];in.get(session);
        final RoomStoryWire.Ticket scope=new RoomStoryWire.Ticket(session,in.getLong(),
            in.getInt()&0xffffffffL,in.get()&255,in.getShort()&65535,in.getInt(),in.get()&255);
        final byte[] capturedRecords=new byte[in.remaining()];in.get(capturedRecords);
        final int[] baseline=new int[27];
        final ByteBuffer records=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++){
            baseline[i]=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0);
            records.put(ids[i]).putInt(baseline[i]+(i==2?9:i==24?11:0)).putInt(3);
        }
        check(scope.same(ticket)&&java.util.Arrays.equals(capturedRecords,records.array()),
            "Native capture is the exact independently expected scoped objective record set");
        ++metrics[0];metrics[1]+=ids.length;
        final RoomObjectiveChunks.EncodedSnapshot update=RoomObjectiveChunks.encode(scope,19,capturedRecords);
        check(update.partCount()==2,"New independent complete objective values");
        final RoomObjectiveChunks.Snapshot[] previous=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] x=new int[count+1],y=new int[count+1];
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?61441:id==3?12289:id==4?-20482:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0);
            if(id!=1){
                previous[id]=readers[id].latest(ticket);
                check(previous[id]!=null&&previous[id].sequence==18,"Previous complete objective");
            }
        }
        for(int phase=1;phase<=2;phase++)for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            if(phase==1){
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(0))==RoomObjectiveChunks.Result.PENDING,
                    "First valid fragment cannot replace complete progress");
                ++metrics[2];
            }
            final boolean completing=phase==1?self==2:self!=2;
            if(completing){
                clock[0]+=1000000L;
                check(reader.accept(ticket,update.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                    "Second fragment independently completes the native capture");
                ++metrics[3];
            }
            final boolean newer=phase==2||self==2;
            final RoomObjectiveChunks.Snapshot selected=reader.latest(ticket);
            check(selected!=null&&selected.sequence==(newer?19:18)&&
                (selected==previous[self])==!newer,"Recipient selects only its own completed source");
            if(!newer)++metrics[4];
            if(phase==2&&self==2)++metrics[5];
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartSchedulerHostObjectiveFanout(count,self,phase,objectiveEnvelope(selected),
                base+978+8L*phase);
            final int others=ticket.participants&~(1<<(self-1));
            check(view!=null&&view.length==8+6*(count-1)+27*10+32*6,
                "Complete unified presentation");
            final int[] header={54,36,others,27,32,(int)(base+978),newer?19:18,0};
            int q=0;
            for(int word:header)check(view[q++]==word,"Independent current source and original receipt");
            ++metrics[6];
            for(int id=1;id<=count;id++)if(id!=self){
                final int[] want={id,x[id],y[id],sourceHeight(id,54),sourceYaw(id,54),sourceFlags(id,54)};
                for(int word:want)check(view[q++]==word,"Same actual scheduler-derived remote body");
                ++metrics[7];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Exact descriptor identity");
                final int delta=newer?(i==2?9:i==24?11:0):0;
                check(view[q++]==baseline[i]+delta&&view[q++]==3,"Only complete new counters appear");
                ++metrics[8];
                if(delta!=0)++metrics[9];
            }
            for(int slot=0;slot<32;slot++){
                final int[] row={slot,8800+slot,-8900-slot,9000+slot,slot%7==0?0:2300-slot,slot%7==0?1:0};
                for(int word:row)check(view[q++]==word,"Unchanged independent NPC source");
                ++metrics[10];
            }
            check(q==view.length&&reader.latest(ticket)==selected,"Exact complete current presentation");
            if(completing)++metrics[11];
        }
    }

    private static void restartSchedulerHostNpcFanout(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[] captured=captureRestartSchedulerHostNpcs(count);
        check(captured!=null&&captured.length==14+32*6&&captured[11]==37&&
            captured[12]==32&&captured[13]==7,"Complete current native NPC capture");
        final byte[] session=ByteBuffer.allocate(16).putInt(captured[0]).putInt(captured[1])
            .putInt(captured[2]).putInt(captured[3]).array();
        final RoomStoryWire.Ticket scope=new RoomStoryWire.Ticket(session,
            ((long)captured[4]<<32)|(captured[5]&0xffffffffL),captured[6]&0xffffffffL,
            captured[7],captured[8],captured[9],captured[10]);
        check(scope.same(ticket),"Native NPC capture retains committed ticket");
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot=0;slot<32;slot++){
            final int at=14+6*slot;
            final int[] expected={slot,8800+slot+(slot==3?50:0),-8900-slot,9000+slot,
                slot%7==0?0:2300-slot-(slot==17?100:0),slot%7==0?1:0};
            for(int k=0;k<6;k++)check(captured[at+k]==expected[k],"Independent capture quantization oracle");
            rows.add(new RoomNpcWorldWire.Npc(captured[at],captured[at+1],captured[at+2],
                captured[at+3],captured[at+4],captured[at+5]));
        }
        ++metrics[0];metrics[1]+=rows.size();
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(scope,37,rows);
        check(chunks.size()==2,"Full native NPC membership requires both fragments");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(
            RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] x=new int[count+1],y=new int[count+1];
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?61441:id==3?12289:id==4?-20482:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0);
            if(id!=1){
                assemblies[id]=new RoomTls.Client.NpcAssembly();
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==19,"Previously captured objectives stay complete");
            }
        }
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            int[] packed=null;
            int remaining=-1;
            if(phase==1){
                check(assemblies[self].accept(first,base+1000)==null,
                    "Actual NPC assembly holds incomplete publication");
                ++metrics[2];
            }else if(phase==2){
                final RoomTls.Client.NpcCompletion completed=assemblies[self].accept(last,base+1008);
                check(completed!=null&&completed.world.matches(ticket)&&completed.world.tick==37&&
                    completed.world.npcs.size()==32&&completed.firstReceivedAtMs==base+1000,
                    "Native-captured frame completes using original first receipt");
                remaining=RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1008);
                check(remaining==342&&RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1350)==0&&
                    RoomTls.Client.npcRemainingMs(completed.firstReceivedAtMs,base+1351)==-1,
                    "Tail does not renew the first-receipt budget");
                packed=new int[3+32*6];packed[0]=completed.world.epoch;packed[1]=37;packed[2]=32;
                int n=3;
                for(RoomNpcWorldWire.Npc row:completed.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})packed[n++]=word;
                check(n==packed.length,"Exact complete NPC JNI frame");
                for(int k=0;k<32*6;k++)check(packed[k+3]==captured[k+14],"Wire preserves all captured fields");
                ++metrics[3];
            }else ++metrics[4];
            final int others=ticket.participants&~(1<<(self-1));
            final boolean newer=phase!=1;
            final int[] view=pollRestartSchedulerHostNpcFanout(count,self,phase,packed,remaining,
                objectiveEnvelope(objectives[self]),base+(phase==1?1002:phase==2?1010:1014));
            check(view!=null&&view.length==8+6*(count-1)+27*10+32*6,"Complete independent NPC presentation");
            final int[] header={54,newer?37:36,others,27,32,(int)(base+978),19,phase==2?32:0};
            int q=0;
            for(int word:header)check(view[q++]==word,"Independent sources and application delta");
            ++metrics[5];metrics[10]+=view[7];
            for(int id=1;id<=count;id++)if(id!=self){
                for(int word:new int[]{id,x[id],y[id],sourceHeight(id,54),sourceYaw(id,54),sourceFlags(id,54)})
                    check(view[q++]==word,"Stable scheduler-derived human body");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective descriptor");
                final int counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                    +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                    +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                check(view[q++]==counter&&view[q++]==3,"Captured objective remains exact");
                ++metrics[7];
            }
            for(int slot=0;slot<32;slot++){
                final int[] want={slot,8800+slot+(newer&&slot==3?50:0),-8900-slot,9000+slot,
                    slot%7==0?0:2300-slot-(newer&&slot==17?100:0),slot%7==0?1:0};
                for(int word:want)check(view[q++]==word,"Exact complete NPC and canonical local value");
                ++metrics[8];if(newer&&(slot==3||slot==17))++metrics[9];
            }
            check(q==view.length&&readers[self].latest(ticket)==objectives[self],"No unrelated selection replacement");
        }
    }

    // Valid ordinary object events after the host-captured NPC source completes.
    // Different receiver batch sizes, same order and exact final local state.
    private static void restartSchedulerObjectSuffix(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int[][] events=new int[5][];
        for(int i=0;i<5;i++){
            final int slot=i;
            events[i]=restartObjectFrame(ticket,146+i,146+i,18,Integer.MIN_VALUE+1280+slot,2,2);
        }
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] x=new int[count+1],y=new int[count+1];
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?61441:id==3?12289:id==4?-20482:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==19,"Same complete captured objective");
            }
        }
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final int first=phase==1?0:phase==2?(self==2?5:2):5;
            final int delivered=phase==1?(self==2?5:2):phase==2?(self==2?0:3):0;
            final int previous=phase==1?0:phase==2?(self==2?4:2):5;
            final int applied=phase==1?(self==2?4:2):5;
            int[] packed=null;
            if(delivered>0){
                packed=new int[10*delivered];
                for(int i=0;i<delivered;i++)System.arraycopy(events[first+i],0,packed,10*i,10);
            }
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] view=pollRestartSchedulerObjectSuffix(count,self,phase,packed,objectiveEnvelope(objectives[self]),
                base+1014+4L*phase);
            final int others=ticket.participants&~(1<<(self-1));
            final int pending=phase==1&&self==2?1:0;
            final int[] header={54,37,others,27,32,(int)(base+978),19,applied-previous,
                120+applied,pending,120+first+delivered};
            check(view!=null&&view.length==11+6*(count-1)+27*10+32*6+9*(applied-previous),
                "Complete scheduler-backed event presentation");
            int q=0;
            for(int word:header)check(view[q++]==word,"Exact independent event receipt and bounded application");
            metrics[0]+=delivered;metrics[1]+=applied-previous;
            if(pending!=0)++metrics[2];
            if(phase==2)++metrics[3];
            if(phase==3)++metrics[4];
            ++metrics[5];
            for(int id=1;id<=count;id++)if(id!=self){
                for(int word:new int[]{id,x[id],y[id],sourceHeight(id,54),sourceYaw(id,54),sourceFlags(id,54)})
                    check(view[q++]==word,"Stable scheduler-derived body");
                ++metrics[6];
            }
            for(int i=0;i<ids.length;i++){
                for(byte value:ids[i])check(view[q++]==(value&255),"Stable objective descriptor");
                final int counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                    +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                    +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                check(view[q++]==counter&&view[q++]==3,"Unchanged captured objective");
                ++metrics[7];
            }
            for(int slot=0;slot<32;slot++){
                final int[] want={slot,8800+slot+(slot==3?50:0),-8900-slot,9000+slot,
                    slot%7==0?0:2300-slot-(slot==17?100:0),slot%7==0?1:0};
                for(int word:want)check(view[q++]==word,"Unchanged captured NPC value");
                ++metrics[8];
            }
            for(int slot=previous;slot<applied;slot++){
                final int[] want={146+slot,slot,18,Integer.MIN_VALUE+1280+slot,2,2,
                    0xd00000+self*0x10000+slot*0x100,800+10*self+slot,16};
                for(int word:want)check(view[q++]==word,"Exact ordinary local event readback");
                ++metrics[9];
            }
            check(q==view.length&&readers[self].latest(ticket)==objectives[self],"No unrelated source replacement");
        }
    }

    private static void restartSchedulerAfterEvents(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] samples={
            {{-8192,8192,320,-160,0,255}},
            {{8192,0,-640,480,255,0}},
            {{-8192,-8192,960,-800,255,255}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?61441:id==3?12289:id==4?-20482:0);
            y[id]=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0);
            if(id!=1){
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==19,"Existing complete objective");
            }
        }
        for(int phase=1;phase<=1;phase++){
            final int tick=54+phase,offset=2960+20*phase;
            final int offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            final long hostAt=400000L+1000L*count+offset;
            for(int self=2;self<=count;self++){
                final int[] raw=samples[self-2][phase-1];
                final int sequence=(self==2?40:self==3?43:42)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                // Local input provenance is metadata; the wire identity stays the guest.
                final boolean fromTouch=self==4;
                final int[] captured=captureRestartSchedulerAfterEvents(count,self,phase,raw,fromTouch,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==1||captured[1]==serials[self]+1),"Fresh capture only for offered peers");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,fromTouch?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid committed input");
                final int remaining=RoomTls.remainingInputFreshMs(hostAt-1,hostAt);
                check(remaining==249,"Independent receipt budget not limiting");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete scoped reply with all connected peers");
            final int[] view=pollRestartSchedulerAfterEvents(count,phase,envelope,hostAt);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1),"Complete post-event scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,
                ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Exact post-event transition without retirement");
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?40:id==3?43:42)+phase;
                final int[] row=new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact new report with unchanged guest identity");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?40:id==3?43:42)+phase;
                final int[] pad=new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only independently fresh pad reaches its port");
                x[id]+=raw[0];y[id]+=raw[1];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[1];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh control advances synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[2];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[3]+=count;
                final int selectedTick=tick;
                final long base=900000L+10000L*count+1000L*self+410;
                final long at=base+1040;
                final int[] received=consumeRestartSchedulerAfterEvents(count,self,phase,packed,
                    objectiveEnvelope(objectives[self]),at);
                final int others=ticket.participants&~(1<<(self-1));
                check(received!=null&&received.length==8+6*(count-1)+27*10+32*6,
                    "Complete receiver-specific presentation");
                final int[] expectedHeader={selectedTick,37,others,27,32,(int)at,19,125};
                int q=0;
                for(int word:expectedHeader)check(received[q++]==word,"Exact independently selected world and receipt");
                ++metrics[4];++metrics[5];
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] want={id,x[id],y[id],
                        sourceHeight(id,selectedTick),sourceYaw(id,selectedTick),sourceFlags(id,selectedTick)};
                    for(int word:want)check(received[q++]==word,"Fresh post-event world becomes visible");
                    ++metrics[7];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(received[q++]==(value&255),"Unchanged descriptor identity");
                    final int expected=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                        +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                        +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                    check(received[q++]==expected&&received[q++]==3,"Completed objective source remains exact");
                    ++metrics[8];
                }
                for(int slot=0;slot<32;slot++){
                    final int[] want={slot,8800+slot+(slot==3?50:0),-8900-slot,9000+slot,slot%7==0?0:2300-slot-(slot==17?100:0),slot%7==0?1:0};
                    for(int word:want)check(received[q++]==word,"Independent NPC values remain exact");
                    ++metrics[9];
                }
                check(q==received.length&&readers[self].latest(ticket)==objectives[self],
                    "Complete readback with unchanged objective selection");
            }
            check(pos==view.length,"Complete post-event native and Java readback");
        }
    }


    // Sample the real detached scheduler publications on their original receiver clocks.
    // No invented intermediate network frame and no extension of either endpoint budget.
    private static void restartSchedulerDisplaySample(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,int phase,int[] metrics){
        for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Snapshot selected=readers[self].latest(ticket);
            check(selected!=null&&selected.sequence==19,"Complete objective selection remains available");
            final long base=900000L+10000L*count+1000L*self+410;
            final long now=base+(phase==1?1030:phase==2?1044:phase==3?1058:1059);
            final long target=base+(phase==1?978:1009);
            final int[] view=sampleRestartSchedulerDisplay(count,self,phase,target,now);
            final boolean midpoint=phase==2||phase==3;
            final int from=phase<=3?54:55,to=phase==1?54:55;
            final int fromReceipt=(int)(base+(phase<=3?978:1040));
            final int toReceipt=(int)(base+(phase==1?978:1040));
            final int sample=(int)(base+(phase==1?978:midpoint?1009:1040));
            final int[] header={from,to,fromReceipt,toReceipt,sample,count-1,ticket.sceneEpoch,
                (int)ticket.token,37,125};
            check(view!=null&&view.length==10+6*(count-1),"Exact cosmetic display sample");
            int q=0;
            for(int word:header)check(view[q++]==word,"Independent interpolation and original endpoint provenance");
            ++metrics[0];
            if(midpoint)++metrics[1];else ++metrics[2];
            if(phase==3)++metrics[3];
            if(phase==4)++metrics[4];
            for(int id=1;id<=count;id++)if(id!=self){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?61441:id==3?12289:id==4?-20482:0);
                final int y=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0);
                final int dx=id==2||id==4?-8192:id==3?8192:0;
                final int dy=id==2?8192:id==4?-8192:0;
                final int divisor=midpoint?2:1;
                final int[] row={id,x+(phase==1?0:dx/divisor),y+(phase==1?0:dy/divisor),
                    sourceHeight(id,to),sourceYaw(id,to),sourceFlags(id,to)};
                for(int word:row)check(view[q++]==word,"Exact interpolated or held human coordinate");
                ++metrics[5];if(midpoint)++metrics[6];
            }
            check(q==view.length&&readers[self].latest(ticket)==selected,"No objective replacement by sampling");
        }
    }

    private static void restartSchedulerMotionNext(int count,RoomStoryWire.Ticket ticket,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics,
        int firstPhase,int lastPhase,int[] switchDisplayMetrics)throws Exception{
        final int remote=ticket.participants&~1;
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        final int[] serials=new int[count+1],x=new int[count+1],y=new int[count+1];
        final int[][][] samples={
            {{8192,0,-320,160,255,0},{0,8192,111,-222,0,255},{0,-8192,-333,444,255,0},{8192,0,200,-300,0,255},{8192,0,-210,310,255,0},{-8192,8192,220,-320,0,255},{8192,0,230,-330,255,0},{8192,0,-240,340,0,255},{-8192,8192,250,-350,255,0}},
            {{0,-8192,640,-480,0,255},{8192,0,-555,666,255,0},{-8192,0,777,-888,0,255},{-8192,8192,-400,500,255,0},{-8192,0,410,-510,0,255},{8192,-8192,-420,520,255,0},{-8192,0,430,-530,0,255},{-8192,8192,-440,540,255,0},{8192,0,450,-550,0,255}},
            {{8192,8192,-960,800,0,255},{8192,0,999,-1100,0,255},{-8192,8192,-1222,1333,255,0},{8192,-8192,600,-700,0,255},{0,8192,-610,710,255,0},{0,-8192,620,-720,0,255},{0,8192,-630,730,255,0},{0,-8192,640,-740,0,255},{0,8192,-650,750,255,0}}
        };
        for(int id=1;id<=count;id++){
            final int initial=id==1?77:4*expectedPadAxis(100*id);
            x[id]=initial+(id==2?53249:id==3?20481:id==4?-28674:0);
            y[id]=(id==1?-88:-initial)+(id==2?102398:id==3?-28674:id==4?-20479:0);
            if(id!=1){
                for(int earlier=1;earlier<firstPhase;earlier++){
                    x[id]+=samples[id-2][earlier-1][0];y[id]+=samples[id-2][earlier-1][1];
                }
                objectives[id]=readers[id].latest(ticket);
                check(objectives[id]!=null&&objectives[id].sequence==19,"Existing complete objective");
            }
        }
        for(int phase=firstPhase;phase<=lastPhase;phase++){
            final int tick=55+phase,offset=2980+20*phase;
            final int offered=count-1;
            final int[] envelope=new int[13+9*offered];
            final int[] prefix={370+count,1,0,43,0,(int)ticket.token,ticket.participants,301+count,72,83,94,
                ticket.sceneEpoch,offered};
            System.arraycopy(prefix,0,envelope,0,13);
            int pos=13;
            final long hostAt=400000L+1000L*count+offset;
            for(int self=2;self<=count;self++){
                final int[] raw=samples[self-2][phase-1];
                final int sequence=(self==2?41:self==3?44:43)+phase;
                final int yaw=self==4?-700*self:700*self;
                final long at=800000L+10000L*count+1000L*self+offset;
                // Local input provenance is metadata; the wire identity stays the guest.
                final boolean fromTouch=self==4;
                final int[] captured=captureRestartSchedulerMotionNext(count,self,phase,raw,fromTouch,at);
                check(captured!=null&&captured.length==10&&captured[0]==1&&captured[2]==1&&
                    (phase==firstPhase||captured[1]==serials[self]+1),"Fresh capture only for offered peers");
                serials[self]=captured[1];
                final int[] expected={1,serials[self],1,raw[0]/8192*250,raw[1]/8192*250,raw[2],raw[3],
                    raw[5]==255?1:0,raw[4]==255?1:0,fromTouch?1:0};
                check(java.util.Arrays.equals(captured,expected),"Exact physical sample");
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(ticket,sequence,captured[3],captured[4],yaw,
                        captured[5],captured[6],captured[7]!=0,captured[8]!=0)));
                check(input.matches(ticket)&&input.sequence==sequence,"Valid committed input");
                final int remaining=RoomTls.remainingInputFreshMs(hostAt-1,hostAt);
                check(remaining==249,"Independent receipt budget not limiting");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                System.arraycopy(row,0,envelope,pos,9);pos+=9;
                ++metrics[0];
            }
            check(pos==envelope.length,"Complete scoped reply with all connected peers");
            final int[] view=pollRestartSchedulerMotionNext(count,phase,envelope,hostAt);
            final int n=4+6*count;
            check(view!=null&&view.length==11+19*(count-1)+n*(count-1)+(phase>=5?count-1:0),"Complete post-event scheduler readback");
            pos=0;
            final int[] header={1,0,remote,0,remote,
                ticket.sceneEpoch,ticket.participants,3,offered};
            for(int word:header)check(view[pos++]==word,"Exact post-event transition without retirement");
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?41:id==3?44:43)+phase;
                final int[] row=new int[]{id,sequence,ticket.sceneEpoch,raw[0]/8192*250,
                    raw[1]/8192*250,id==4?-700*id:700*id,(raw[5]==255?1:0)|(raw[4]==255?2:0),raw[2],raw[3]};
                for(int word:row)check(view[pos++]==word,"Exact new report with unchanged guest identity");
            }
            for(int id=2;id<=count;id++){
                final int[] raw=samples[id-2][phase-1];
                final int sequence=(id==2?41:id==3?44:43)+phase;
                final int[] pad=new int[]{1,id-1,sequence,raw[0],raw[1],raw[2],raw[3],
                    raw[4],raw[5],id==4?-700*id:700*id};
                for(int word:pad)check(view[pos++]==word,"Only independently fresh pad reaches its port");
                x[id]+=raw[0];y[id]+=raw[1];
            }
            check(view[pos++]==tick&&view[pos++]==7200000+1000*count+10*tick,"Fresh source publication");
            ++metrics[1];
            final List<RoomWorldSnapshotWire.Avatar> rows=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int[] expected={id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                final int at=pos+4+6*(id-1);
                for(int k=0;k<6;k++)check(view[at+k]==expected[k],"Only independently fresh control advances synthetic position");
                rows.add(new RoomWorldSnapshotWire.Avatar(view[at],view[at+1],view[at+2],
                    view[at+3],view[at+4],view[at+5]));
                ++metrics[2];
            }
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(
                RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(ticket,tick,rows))));
            check(snapshot.matches(ticket)&&snapshot.tick==tick,"Scheduler source roundtrip");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,ticket.session(),new byte[16],players.get(self-1).id,
                    ticket.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,roster);
                for(int word:packed)check(view[pos++]==word,"Exact source-backed guest projection");
                metrics[3]+=count;
                final int selectedTick=tick;
                final long base=900000L+10000L*count+1000L*self+410;
                final long at=base+(phase>=4?1260+30L*(phase-4):1084+44L*(phase-1));
                if(phase>=7){
                    restartSchedulerRequalification(count,self,phase,ticket,packed,objectives[self],ids,x,y,base,metrics);
                    check(readers[self].latest(ticket)==objectives[self],"Requalification preserves objective selection");
                    continue;
                }
                final int[] received=consumeRestartSchedulerMotionNext(count,self,phase,packed,
                    objectiveEnvelope(objectives[self]),at);
                final int others=ticket.participants&~(1<<(self-1));
                check(received!=null&&received.length==8+6*(count-1)+27*10+32*6,
                    "Complete receiver-specific presentation");
                final int[] expectedHeader={selectedTick,37,others,27,32,(int)at,19,125};
                int q=0;
                for(int word:expectedHeader)check(received[q++]==word,"Exact independently selected world and receipt");
                ++metrics[4];++metrics[5];
                for(int id=1;id<=count;id++)if(id!=self){
                    final int[] want={id,x[id],y[id],
                        sourceHeight(id,selectedTick),sourceYaw(id,selectedTick),sourceFlags(id,selectedTick)};
                    for(int word:want)check(received[q++]==word,"Fresh post-event world becomes visible");
                    ++metrics[7];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte value:ids[i])check(received[q++]==(value&255),"Unchanged descriptor identity");
                    final int expected=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                        +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                        +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                    check(received[q++]==expected&&received[q++]==3,"Completed objective source remains exact");
                    ++metrics[8];
                }
                for(int slot=0;slot<32;slot++){
                    final int[] want={slot,8800+slot+(slot==3?50:0),-8900-slot,9000+slot,slot%7==0?0:2300-slot-(slot==17?100:0),slot%7==0?1:0};
                    for(int word:want)check(received[q++]==word,"Independent NPC values remain exact");
                    ++metrics[9];
                }
                check(q==received.length&&readers[self].latest(ticket)==objectives[self],
                    "Complete readback with unchanged objective selection");
            }
            if(phase>=5)for(int id=2;id<=count;id++){
                final int clip=phase>=6&&id==4?1:2;
                check(view[pos++]==clip,"Host uninterrupted clip oracle");++metrics[6];
            }
            check(pos==view.length,"Complete post-event native and Java readback");
            if(phase>=2&&phase<=3)restartSchedulerMotionDisplay(count,ticket,readers,phase+3,switchDisplayMetrics);
            if(phase==5){
                restartSchedulerMotionResume(count,ticket,readers,5,switchDisplayMetrics);
                restartSchedulerMotionResume(count,ticket,readers,6,switchDisplayMetrics);
            }else if(phase==6)restartSchedulerMotionResume(count,ticket,readers,7,switchDisplayMetrics);
        }
    }


    // Observe actual accepted sources, not input flags or repeated UI reads.
    private static void restartSchedulerMotionDisplay(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,int phase,int[] metrics){
        for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final long now=base+(phase==1?1030:phase==2?1060:phase==3?1086:phase==4?1090:1086+44*(phase-4));
            final int tick=phase==1?54:phase==2?55:phase<=4?56:phase+52;
            final int receipt=(int)(base+(phase==1?978:phase==2?1040:phase<=4?1084:1084+44*(phase-4)));
            final int mask=ticket.participants&~(1<<(self-1));
            final int moved=phase==2||phase==3||phase>=5?mask&~1:0;
            final int[] view=readRestartSchedulerMotion(count,self,phase,now);
            final int[] header={tick,receipt,mask,phase==1?mask:0,0,moved,phase==1?1:0,37,125};
            check(view!=null&&view.length==9+7*(count-1),"Exact independent motion display");
            int q=0;
            for(int word:header)check(view[q++]==word,"Stable visible assignments and exact change hints");
            ++metrics[0];if(phase==4)++metrics[3];
            for(int id=1;id<=count;id++)if(id!=self){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?61441:id==3?12289:id==4?-20482:0)
                    +(phase>=2?(id==2||id==4?-8192:id==3?8192:0):0)
                    +(phase>=3&&(id==2||id==4)?8192:0)
                    +(phase==5&&(id==3||id==4)?8192:0);
                final int y=(id==1?-88:-initial)+(id==2?94206:id==3?-28674:id==4?-12287:0)
                    +(phase>=2?(id==2?8192:id==4?-8192:0):0)
                    +(phase>=3?(id==3?-8192:id==4?8192:0):0)
                    +(phase==5&&id==2?8192:0)+(phase==6&&id==4?8192:0);
                final int clip=(phase==6?(id==3||id==4):phase>=3&&(id==2||id==4))?2:1;
                final int[] expected={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick),clip};
                for(int word:expected)check(view[q++]==word,"Independent feet-X/Z clip oracle");
                ++metrics[1];if(clip==2)++metrics[2];
                if(((phase>=3&&phase<=4)||phase==6)&&id==3)++metrics[4];
                if(phase==6&&id==2)++metrics[5];
            }
            check(q==view.length&&readers[self].latest(ticket)!=null&&readers[self].latest(ticket).sequence==19,
                "Motion presentation never replaces objective selection");
        }
    }

    // Read-only absence at the exact old source budget, followed by one
    // new scheduler publication while historical quorum is still eligible.
    private static void restartSchedulerMotionGap(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,int phase,int[] metrics){
        for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] offsets={1252,1253,1254,1262};
            final boolean visible=phase==1||phase==4;
            final int sourceTick=phase==4?59:58;
            final int receipt=visible?(int)(base+(phase==4?1260:1172)):0;
            final int mask=ticket.participants&~(1<<(self-1));
            final int[] view=readRestartSchedulerMotionGap(count,self,phase,base+offsets[phase-1]);
            final int[] header={visible?sourceTick:0,receipt,visible?mask:0,phase==4?mask:0,
                phase==2?mask:0,0,phase==1?0:1,37,125,visible?1:0,sourceTick,1};
            check(view!=null&&view.length==12+(visible?7*(count-1):0),"Exact budget gap readback");
            int q=0;
            for(int word:header)check(view[q++]==word,"Hide once, preserve source and restore absolute rows");
            ++metrics[0];++metrics[phase];
            metrics[6]+=Integer.bitCount(view[4]);metrics[7]+=Integer.bitCount(view[3]);
            if(visible)for(int id=1;id<=count;id++)if(id!=self){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?61441:id==3?20481:id==4?-20482:0)
                    +(phase==4?(id==2||id==4?8192:id==3?-8192:0):0);
                final int y=(id==1?-88:-initial)+(id==2?102398:id==3?-36866:id==4?-4095:0)
                    +(phase==4?(id==3?8192:id==4?-8192:0):0);
                final int clip=phase==1&&(id==3||id==4)?2:1;
                final int[] row={id,x,y,sourceHeight(id,sourceTick),sourceYaw(id,sourceTick),sourceFlags(id,sourceTick),clip};
                for(int word:row)check(view[q++]==word,"Independent recovered body and reset motion baseline");
                ++metrics[5];
            }
            check(q==view.length&&readers[self].latest(ticket)!=null&&readers[self].latest(ticket).sequence==19,
                "Read-only display gap does not replace objective selection");
        }
    }

    private static void restartSchedulerMotionResume(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,int phase,int[] metrics){
        for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int tick=phase==7?61:60,receipt=(int)(base+(phase==7?1320:1290));
            final long now=base+(phase==5?1292:phase==6?1293:1322);
            final int mask=ticket.participants&~(1<<(self-1));
            final int[] view=readRestartSchedulerMotionGap(count,self,phase,now);
            final int[] header={tick,receipt,mask,0,0,phase==6?0:mask&~1,0,37,125,1,tick,1};
            check(view!=null&&view.length==12+7*(count-1),"Exact resumed presentation");
            int q=0;
            for(int word:header)check(view[q++]==word,"Unchanged assignment, source receipt and change hints");
            ++metrics[0];++metrics[phase-4];
            for(int id=1;id<=count;id++)if(id!=self){
                final int initial=id==1?77:4*expectedPadAxis(100*id);
                final int x=initial+(id==2?77825:id==3?4097:id==4?-12290:0)
                    +(phase==7?(id==2?-8192:id==3?8192:0):0);
                final int y=(id==1?-88:-initial)+(id==2?102398:id==3?-28674:id==4?-4095:0)
                    +(phase==7?(id==2?8192:id==3||id==4?-8192:0):0);
                final int clip=phase==7&&(id==2||id==3)?2:1;
                final int[] row={id,x,y,sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick),clip};
                for(int word:row)check(view[q++]==word,"Guest requires two new feet observations after hiding");
                ++metrics[4];if(clip==2)++metrics[5];
                if(phase==6&&clip==1)++metrics[6];
            }
            check(q==view.length&&readers[self].latest(ticket)!=null&&readers[self].latest(ticket).sequence==19,
                "Resumed motion preserves selected progress");
        }
    }

    // A complete new NPC publication may arrive on opposite sides of the
    // prior source's expiry while the genuine scheduler human tick stays fresh.
    private static void restartSchedulerNpcRollover(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics)throws Exception{
        final List<RoomNpcWorldWire.Npc> rows=new ArrayList<>();
        for(int slot=0;slot<32;slot++)rows.add(new RoomNpcWorldWire.Npc(slot,
            8800+slot+(slot==3?50:0)+(slot==5?25:0),-8900-slot,9000+slot,
            slot%7==0?0:2300-slot-(slot==17?100:0)-(slot==11?75:0),slot%7==0?1:0));
        final List<RoomNpcWorldWire.Chunk> chunks=RoomNpcWorldWire.split(ticket,38,rows);
        check(chunks.size()==2,"New valid complete NPC publication");
        final RoomNpcWorldWire.Chunk first=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(0))));
        final RoomNpcWorldWire.Chunk last=RoomNpcWorldWire.parse(RoomWire.decode(RoomNpcWorldWire.encode(chunks.get(1))));
        final RoomTls.Client.NpcAssembly[] assemblies=new RoomTls.Client.NpcAssembly[count+1];
        final RoomObjectiveChunks.Snapshot[] objectives=new RoomObjectiveChunks.Snapshot[count+1];
        for(int self=2;self<=count;self++){
            assemblies[self]=new RoomTls.Client.NpcAssembly();
            objectives[self]=readers[self].latest(ticket);
            check(objectives[self]!=null&&objectives[self].sequence==19,"Current complete objective");
        }
        for(int phase=1;phase<=5;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final int[] offsets={1342,1350,1351,1356,1360};
            final boolean early=self==2,complete=phase==(early?2:4);
            final boolean newer=phase>=(early?2:4),visible=early||phase!=3;
            int[] packed=null;int remaining=-1;
            if(phase==1)check(assemblies[self].accept(first,base+1340)==null,"First fragment stays pending");
            if(complete){
                final long tail=base+(early?1348:1354);
                final RoomTls.Client.NpcCompletion done=assemblies[self].accept(last,tail);
                check(done!=null&&done.world.matches(ticket)&&done.world.tick==38&&
                    done.world.npcs.size()==32&&done.firstReceivedAtMs==base+1340,"Independent completion retains original receipt");
                remaining=RoomTls.Client.npcRemainingMs(done.firstReceivedAtMs,tail);
                check(remaining==(early?342:336),"Neither tail renews source budget");
                packed=new int[3+32*6];packed[0]=done.world.epoch;packed[1]=38;packed[2]=32;int q=3;
                for(RoomNpcWorldWire.Npc row:done.world.npcs)
                    for(int word:new int[]{row.slot,row.xCm,row.yCm,row.zCm,row.healthCenti,row.flags})packed[q++]=word;
                check(q==packed.length,"Exact complete NPC JNI frame");
                ++metrics[3];
            }
            final int mask=ticket.participants&~(1<<(self-1));
            final int retired=!early&&phase==3?mask:0,added=!early&&phase==4?mask:0;
            final int[] view=pollRestartSchedulerNpcRollover(count,self,phase,packed,remaining,
                objectiveEnvelope(objectives[self]),base+offsets[phase-1]);
            final int[] header={visible?1:0,newer?38:37,complete?32:0,visible?mask:0,added,retired,
                !early&&(phase==3||phase==4)?1:0,visible?(int)(base+1320):0,61,125,1,visible?1:0};
            check(view!=null&&view.length==12+(visible?7*(count-1)+27*10+32*6:0),"Exact NPC rollover presentation");
            int q=0;for(int word:header)check(view[q++]==word,"Independent eligibility, write and appearance changes");
            ++metrics[0];++metrics[visible?1:2];metrics[4]+=view[2];
            metrics[8]+=Integer.bitCount(view[5]);metrics[9]+=Integer.bitCount(view[4]);
            if(visible){
                for(int id=1;id<=count;id++)if(id!=self){
                    final int initial=id==1?77:4*expectedPadAxis(100*id);
                    final int x=initial+(id==2?69633:id==3?12289:id==4?-12290:0);
                    final int y=(id==1?-88:-initial)+(id==2?110590:id==3?-36866:id==4?-12287:0);
                    final int clip=(early||phase<=2)&&(id==2||id==3)?2:1;
                    for(int word:new int[]{id,x,y,sourceHeight(id,61),sourceYaw(id,61),sourceFlags(id,61),clip})
                        check(view[q++]==word,"Same scheduler human pose; only hidden recipient resets clip");
                    ++metrics[5];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte v:ids[i])check(view[q++]==(v&255),"Unchanged objective descriptor");
                    final int counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                        +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                        +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                    check(view[q++]==counter&&view[q++]==3,"Unchanged objective values");++metrics[6];
                }
                for(int slot=0;slot<32;slot++){
                    for(int word:new int[]{slot,8800+slot+(slot==3?50:0)+(newer&&slot==5?25:0),
                        -8900-slot,9000+slot,slot%7==0?0:2300-slot-(slot==17?100:0)-(newer&&slot==11?75:0),
                        slot%7==0?1:0})check(view[q++]==word,"Exact current and applied NPC values");
                    ++metrics[7];
                }
            }
            check(q==view.length&&readers[self].latest(ticket)==objectives[self],"No objective source replacement");
        }
    }

    // The same valid selected snapshot and source pair can expire during
    // composition. Check the final clock of each independent presentation.
    private static void restartSchedulerPresentationDeadline(int count,RoomStoryWire.Ticket ticket,
        RoomObjectiveChunks.Assembler[] readers,byte[][] ids,int[] metrics){
        for(int phase=1;phase<=3;phase++)for(int self=2;self<=count;self++){
            final long base=900000L+10000L*count+1000L*self+410;
            final long at=base+(phase==1?1398:phase==2?1400:1402);
            final boolean visible=phase==1,unifiedFirst=self==2;
            final int mask=ticket.participants&~(1<<(self-1));
            final RoomObjectiveChunks.Snapshot objective=readers[self].latest(ticket);
            check(objective!=null&&objective.sequence==19,"Same complete objective throughout");
            final int[] view=pollRestartSchedulerPresentationDeadline(count,self,phase,objectiveEnvelope(objective),at);
            final int[] header={visible?1:0,visible?1:0,visible?1:0,visible?1:0,visible?mask:0,
                phase==2?mask:0,0,0,visible?0:1,61,38,125,phase==2?(unifiedFirst?2:6):visible?6:2,
                phase==2?(unifiedFirst?3:1):visible?3:1,(int)(base+(phase==2?1401:phase==1?1398:1402)),
                1,1};
            check(view!=null&&view.length==17+(visible?7*(count-1)+27*10+32*6:0),"Exact preparation deadline result");
            int q=0;for(int word:header)check(view[q++]==word,"No stale partial or unified output on final expiry");
            ++metrics[0];++metrics[phase];metrics[5]+=Integer.bitCount(view[5]);
            if(phase==2)++metrics[unifiedFirst?6:7];
            if(visible){
                for(int id=1;id<=count;id++)if(id!=self){
                    final int initial=id==1?77:4*expectedPadAxis(100*id);
                    final int x=initial+(id==2?69633:id==3?12289:id==4?-12290:0);
                    final int y=(id==1?-88:-initial)+(id==2?110590:id==3?-36866:id==4?-12287:0);
                    final int clip=unifiedFirst&&(id==2||id==3)?2:1;
                    for(int word:new int[]{id,x,y,sourceHeight(id,61),sourceYaw(id,61),sourceFlags(id,61),clip})
                        check(view[q++]==word,"Exact last eligible body");
                    ++metrics[4];
                }
                for(int i=0;i<ids.length;i++){
                    for(byte v:ids[i])check(view[q++]==(v&255),"Exact selected descriptor");
                    final int counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                        +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                        +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                    check(view[q++]==counter&&view[q++]==3,"Exact selected progress");++metrics[8];
                }
                for(int slot=0;slot<32;slot++){
                    for(int word:new int[]{slot,8800+slot+(slot==3?50:0)+(slot==5?25:0),-8900-slot,9000+slot,
                        slot%7==0?0:2300-slot-(slot==17?100:0)-(slot==11?75:0),slot%7==0?1:0})
                        check(view[q++]==word,"Exact current NPC38");++metrics[9];
                }
            }
            check(q==view.length&&readers[self].latest(ticket)==objective,"No objective replacement during expiry");
        }
    }

    private static void restartSchedulerRequalification(int count,int self,int phase,RoomStoryWire.Ticket ticket,
        int[] packed,RoomObjectiveChunks.Snapshot objective,byte[][] ids,int[] x,int[] y,long base,int[] metrics){
        final long receipt=base+1465+30L*(phase-7);
        final int tick=55+phase,mask=ticket.participants&~(1<<(self-1));
        final boolean visible=phase==9;
        final int[] result=consumeRestartSchedulerRequalification(count,self,phase,packed,objectiveEnvelope(objective),receipt);
        final int[] header={tick,38,visible?1:0,visible?1:0,visible?1:0,visible?mask:0,visible?mask:0,
            0,0,1,(int)receipt,125,1,1};
        check(result!=null&&result.length==14+(visible?7*(count-1)+27*10+32*6:0),"Exact distinct-frame requalification");
        int q=0;for(int word:header)check(result[q++]==word,"No early visibility or quorum from repeated observation");
        ++metrics[4];
        if(visible){
            ++metrics[5];
            for(int id=1;id<=count;id++)if(id!=self){
                for(int word:new int[]{id,x[id],y[id],sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick),1})
                    check(result[q++]==word,"Restored exact independent pose with idle baseline");
                ++metrics[7];
            }
            for(int i=0;i<ids.length;i++){
                for(byte v:ids[i])check(result[q++]==(v&255),"Exact existing descriptor");
                final int counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)
                    +(i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)
                    +(i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
                check(result[q++]==counter&&result[q++]==3,"Existing objective values");++metrics[8];
            }
            for(int slot=0;slot<32;slot++){
                for(int word:new int[]{slot,8800+slot+(slot==3?50:0)+(slot==5?25:0),-8900-slot,9000+slot,
                    slot%7==0?0:2300-slot-(slot==17?100:0)-(slot==11?75:0),slot%7==0?1:0})
                    check(result[q++]==word,"Existing complete NPC38");
                ++metrics[9];
            }
        }
        check(q==result.length,"Complete requalification readback");
    }

    private static void inspectObjectValues(int count,int self,RoomStoryWire.Ticket ticket,
        int tick,int[] offered,long at,int[] metrics){
        final int[] result=pollSparseObjectValues(count,self,ticket.stage,tick,offered,at);
        final boolean next=ticket.stage==2;
        final int pending=tick==1?1:tick==2?2:tick==3?(next?2:1):
            !next&&tick==11?1:0;
        final int read=tick==3&&!next?1:tick==4?(next?3:2):0;
        final int retired=next&&tick==1?1:0;
        // A guest's independent local observation can precede remote
        // consumption. Alternate which guest/stage naturally converges.
        final boolean natural=((count+self+ticket.stage)&1)!=0;
        final int writes=tick>=4&&!natural?1:0;
        final int observed=tick>=4&&natural?1:0;
        final boolean depleted=tick>=4;
        final int packedSlot=depleted?(((self+ticket.stage)&1)!=0?1:2):0;
        final int beforeGeneration=ticket.stage==1?2:4;
        final int liveGeneration=beforeGeneration+(depleted?1:0);
        check(result!=null&&result.length==17+14*read&&result[0]==pending&&
            result[1]==read&&result[2]==retired&&result[3]==(tick==3?1:0)&&
            result[4]==(tick==4&&!natural?1:0)&&result[5]==writes&&
            result[6]==(depleted?0:next?0x40000000:0x3f800000)&&
            result[7]==(depleted?-1:next?8:3)&&result[8]==observed&&
            result[9]==(tick==4&&natural?1:0)&&result[10]==observed&&
            result[11]==packedSlot&&result[12]==(depleted?0x40400000:0)&&
            result[13]==(depleted?77:0)&&result[14]==liveGeneration&&
            result[15]==(depleted?1:0)&&result[16]==writes,
            "Independent event, local publication generation and leased write endpoint");
        if(tick==4){metrics[18]+=result[15];metrics[19]+=result[16];}
        if(tick==4){
            ++metrics[packedSlot==1?10:11];
            ++metrics[12];
        }
        metrics[6]+=result[3];metrics[7]+=result[4];
        metrics[8]+=result[9];
        if(tick==4)metrics[9]+=result[8];
        if(offered!=null)++metrics[0];
        if(tick<=2)++metrics[1];
        metrics[2]+=read;metrics[3]+=retired;
        for(int i=0;i<read;i++){
            final int seq=tick==3?1:(next?1:2)+i;
            final int sourceTick=seq==3?4:seq;
            final boolean part=ticket.stage==1?seq==2:seq==1;
            // Independent literal oracle, not the decoded event frame.
            final int[] expected={ticket.sceneEpoch,43,0,(int)ticket.token,
                seq,sourceTick,part?(ticket.stage==1?7:9):10+ticket.stage,
                part?(20<<16)|14:Integer.MIN_VALUE+seq,
                part?4:seq==3?3:2,part?1:seq==3?3:2,
                part?(ticket.stage==2?0:1):0,part?(ticket.stage==2?3:2):0,
                part?(ticket.stage==2?8:3):0,part?(ticket.stage==2?0x40000000:0x3f800000):0};
            for(int k=0;k<expected.length;k++)
                check(result[17+14*i+k]==expected[k],"Exact native ordered object value");
            if(part)++metrics[4];
        }
    }
    private static int inspectAppearance(int[] values,int pos,int count,int self,int stage,
        int tick,boolean progress,int[] metrics){
        final boolean coherent=tick>=3;
        final boolean retired=stage==1&&tick>=6;
        final boolean body=coherent&&!retired;
        final int others=((1<<count)-1)&~(1<<(self-1));
        final boolean hideNow=stage==1&&tick==6;
        final int[] expected={coherent?count-1:0,body?count-1:0,progress?27:0,
            retired?1:0,body?(stage==1?301:401):0,body?tick:0,
            body?others:0,hideNow?others:0,tick==3?others:0,body?count-1:0,
            body?count-1:0,body?(tick==3?3:tick-1):0,body?tick:0,
            tick==3?count-1:0,hideNow?1:0};
        for(int value:expected)
            check(values[pos++]==value,"Independent appearance lifetime and current source lanes");
        if(stage==1&&tick==6)++metrics[0];
        if(stage==1&&tick==7)++metrics[1];
        if(retired&&progress)++metrics[2];
        if(stage==2&&tick==3){++metrics[3];metrics[4]+=count-1;}
        if(stage==2&&tick==4)++metrics[5];
        if(hideNow){++metrics[6];metrics[7]+=count-1;}
        if(retired)++metrics[8];
        if(stage==2&&tick==3){++metrics[9];metrics[10]+=count-1;}
        if(stage==2&&tick==4)++metrics[11];
        return pos;
    }
    // Ordinary continuation of the SAME previously exercised guest states.
    // The new scene/descriptor values are independent synthetic inputs;
    // human rows now come from the accepted successor scheduler readback.
    private static void sparseSuccessor(int count,RoomStoryWire.Ticket previous,
        List<RoomWire.Player> players,RoomObjectiveChunks.Assembler[] oldReaders,
        int[] metrics,int[] npcMetrics,int[] objectMetrics,int[] appearanceMetrics,
        int[] inputMetrics,int[] schedulerMetrics,int[] deliveryMetrics,int[] hostAppearanceMetrics,
        int[] primaryMotionMetrics,int[] abortMetrics,int[] handshakeMetrics,int[] restartMetrics,int[] restartWorldMetrics,int[] restartBattleMetrics,int[] restartObjectiveMetrics,int[] restartObjectMetrics,int[] restartPartMetrics,int[] restartSecondPartMetrics,int[] restartUpdateMetrics,int[] restartRecoveryMetrics,int[] restartResumedMetrics,int[] restartGapAppearanceMetrics,int[] restartGapProgressMetrics,int[] restartNpcOnlyMetrics,int[] restartNpcApplyMetrics,int[] restartNpcRecoveryMetrics,int[] restartCanonicalObjectMetrics,int[] restartMixedObjectMetrics,int[] restartNpcRebindMetrics,int[] restartObjectGapMetrics,int[] restartObjectSourceAdvanceMetrics,int[] restartFullNpcPoolMetrics,int[] restartObjectRingMetrics,int[] restartEmptyNpcObjectsMetrics,int[] restartLateProgressMetrics,int[] restartLateMotionMetrics,int[] restartNpcGapMetrics,int[] restartPreviousPoseExpiryMetrics,int[] restartTurnInPlaceMetrics,int[] restartSameReceiptMetrics,int[] restartIndividualMotionMetrics,int[] restartNpcAssemblyMetrics,int[] restartNpcConvergenceMetrics,int[] restartObjectiveConvergenceMetrics,int[] restartCrossSourceOrderMetrics,int[] restartPendingProgressEventsMetrics,int[] restartObjectiveStateOnlyMetrics,int[] restartNpcHealthOnlyMetrics,int[] restartStationaryHumanRefreshMetrics,int[] restartHumanFlagsOnlyMetrics,int[] restartNpcPositionOnlyMetrics,int[] restartStationaryNpcRefreshMetrics,int[] restartObjectiveCounterOnlyMetrics,int[] restartPendingProgressHumanMetrics,int[] restartPendingProgressNpcMetrics,int[] restartOverlappingAssembliesMetrics,int[] restartTripleSourceOverlapMetrics,int[] restartPendingDualWorldEventsMetrics,int[] restartNpcMembershipEventSuffixMetrics,int[] restartHostTurnEventSuffixMetrics,int[] restartObjectiveCompletionEventBacklogMetrics,int[] restartFullNpcCompletionEventBacklogMetrics,int[] restartSimultaneousGuestMotionEventBacklogMetrics,int[] restartOrdinaryPadReleaseContinuityMetrics,int[] restartStaggeredPadExpiryResumeMetrics,int[] restartStationaryLookActionsMetrics,int[] restartOrthogonalPadSwitchMetrics,int[] restartIndependentActionReleaseMetrics,int[] restartInterleavedFreshPadReportsMetrics,int[] restartHeldPadRefreshMetrics,int[] restartIndependentLookRecenterMetrics,int[] restartAnalogActionThresholdMetrics,int[] restartAxisBoundaryMetrics,int[] restartLookRangeMetrics,int[] restartSameMillisecondMetrics,int[] restartQueuedPadMetrics,int[] restartMotionAgeSplitMetrics,int[] restartPollLimitMetrics,int[] restartControlSourceSwitchMetrics,int[] restartSchedulerGuestMetrics,int[] restartSchedulerObjectiveMetrics,int[] restartSchedulerSkipMetrics,int[] restartSchedulerHostObjectiveMetrics,int[] restartSchedulerHostNpcMetrics,int[] restartSchedulerObjectSuffixMetrics,int[] restartSchedulerAfterEventsMetrics,int[] restartSchedulerDisplayMetrics,int[] restartSchedulerMotionNextMetrics,int[] restartSchedulerMotionDisplayMetrics,int[] restartSchedulerSwitchNextMetrics,int[] restartSchedulerSwitchDisplayMetrics,int[] restartSchedulerGapNextMetrics,int[] restartSchedulerGapDisplayMetrics,int[] restartSchedulerResumeNextMetrics,int[] restartSchedulerResumeDisplayMetrics,int[] restartSchedulerNpcRolloverMetrics,int[] restartSchedulerDeadlineMetrics,int[] restartSchedulerRequalificationMetrics)throws Exception{
        final int mask=(1<<count)-1;
        final RoomStoryWire.Ticket next=new RoomStoryWire.Ticket(previous.session(),
            2400+count,43,0,2,2410+count,mask);
        final RoomStoryWire.Ticket prepared=RoomStoryWire.parse(RoomWire.decode(
            RoomStoryWire.encode(RoomWire.STORY_PREPARE,next)));
        check(prepared.same(next),"New stage prepare ticket");
        final byte[][] ids=new byte[27][8];
        final ByteBuffer expected=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<ids.length;i++){
            ids[i]=new byte[]{(byte)(160+i),7,2,5,3,9,1,4};
            expected.put(ids[i]).putInt(1000+i).putInt((i+2)%4);
        }
        final RoomObjectiveChunks.Assembler[] readers=new RoomObjectiveChunks.Assembler[5];
        final long[] clock={2000000L};
        for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Snapshot old=oldReaders[self].latest(previous);
            check(old!=null&&old.sequence==3,"Previously complete objective still selected");
            final long lastAt=900000L+10000L*count+1000L*self+125;
            final int retired=prepareSparseSuccessor(count,self,storyWords(prepared),lastAt+10);
            ++handshakeMetrics[0];
            check(retired==27,"Native fresh old-stage objectives retired by PREPARE");
            // Ordinary local retirement, not an injected conflicting packet.
            oldReaders[self].abort();
            check(oldReaders[self].latest(previous)==null,"Old assembler revoked");
            readers[self]=new RoomObjectiveChunks.Assembler(prepared,ids,()->clock[0]);
            check(readers[self].latest(prepared)==null,"Independent new descriptor binding");
            ++metrics[0];metrics[1]+=retired;
        }
        // Delay P2's independently modeled local load; all peers get the
        // valid PREPARE, then READY in reverse compact-slot order.
        int readyMask=1;
        ++handshakeMetrics[3]; // Native host checked initial incomplete quorum.
        for(int self=count;self>=2;self--){
            final RoomStoryWire.Ticket loaded=storyTicket(loadSparseSuccessor(count,self));
            check(loaded.same(prepared),"Local loaded successor scope");
            ++handshakeMetrics[1];
            final RoomWire.Packet readyPacket=RoomWire.decode(RoomStoryWire.encode(RoomWire.STORY_READY,loaded));
            final RoomStoryWire.Ticket ready=RoomStoryWire.parse(readyPacket);
            check(readyPacket.type==RoomWire.STORY_READY&&ready.same(prepared),"Valid scoped READY");
            readyMask|=1<<(self-1);
            check(acceptSparseSuccessorReady(count,self,storyWords(ready))==readyMask,
                "Independent sender slot and cumulative host quorum");
            ++handshakeMetrics[2];
            if(readyMask!=mask)++handshakeMetrics[3];
        }
        check(readyMask==mask,"All locally loaded guests accounted for");
        final RoomStoryWire.Ticket issued=storyTicket(issueSparseSuccessorCommit(count));
        check(issued.same(prepared),"Host-issued complete successor ticket");
        final RoomWire.Packet commitPacket=RoomWire.decode(RoomStoryWire.encode(RoomWire.STORY_COMMIT,issued));
        final RoomStoryWire.Ticket committed=RoomStoryWire.parse(commitPacket);
        check(commitPacket.type==RoomWire.STORY_COMMIT&&committed.same(prepared),"Valid scoped COMMIT");
        ++handshakeMetrics[4];
        for(int self=2;self<=count;self++){
            check(acceptSparseSuccessorCommit(count,self,storyWords(committed))==(1<<(self-1)),
                "Each independently ready guest consumes decoded host COMMIT");
            ++handshakeMetrics[5];
        }
        final byte[] captured=captureSparseSuccessorObjectives(count);
        check(captured!=null&&captured.length==36+27*16,"New committed host objective capture");
        final ByteBuffer bytes=ByteBuffer.wrap(captured);
        final byte[] session=new byte[16];bytes.get(session);
        final RoomStoryWire.Ticket capturedTicket=new RoomStoryWire.Ticket(session,
            bytes.getLong(),bytes.getInt()&0xffffffffL,bytes.get()&255,
            bytes.getShort()&65535,bytes.getInt(),bytes.get()&255);
        check(capturedTicket.same(prepared),"Exact new native committed objective scope");
        final byte[] records=new byte[bytes.remaining()];bytes.get(records);
        check(java.util.Arrays.equals(records,expected.array()),"New descriptor/counter oracle");
        final RoomObjectiveChunks.EncodedSnapshot parts=RoomObjectiveChunks.encode(capturedTicket,1,records);
        check(parts.partCount()==2,"New stage multipart publication");
        ++metrics[2];
        int[] currentNpcs=null;
        final int[] sourceSerial=new int[5];
        final int[][] retained=new int[5][9];
        final int[] stageX=new int[5],stageY=new int[5],stageConnected=new int[5];
        final Object successorMonitor=new Object();
        final FixtureWorldQueue[] successorQueues=new FixtureWorldQueue[5];
        for(int self=2;self<=count;self++)successorQueues[self]=new FixtureWorldQueue(successorMonitor);
        for(int self=2;self<=count;self++)sourceSerial[self]=self==2?4:2;
        for(int tick=1;tick<=4;tick++){
            // First tick is a fresh signed scope with no new capture.
            // The old local report and old host P2 row have not expired.
            final int n=tick==2?count-1:tick==4?1:0;
            final int[] envelope=new int[13+9*n];
            final int[] prefix={270+count,0,2,43,0,(int)prepared.token,mask,
                301+count,72,83,94,prepared.sceneEpoch,n};
            System.arraycopy(prefix,0,envelope,0,13);
            int cursor=13;
            for(int self=2;self<=count;self++){
                final boolean offered=tick==2||(tick==4&&self==2);
                final boolean neutral=tick==4&&self==2;
                final int axis=new int[]{0,0,6554,9831,13108}[self];
                final int[] raw=!offered?null:neutral?new int[6]:
                    new int[]{-axis,axis,-800*self,700*self,255,0};
                final int[] capturedPad=captureSuccessorPad(count,self,tick,raw,
                    800000L+10000L*count+1000L*self+140+10*tick);
                if(offered)++sourceSerial[self];
                final boolean absent=tick==1;
                final int[] want={offered?1:0,sourceSerial[self],
                    absent?-1:offered?1:tick==3?11:21,
                    absent||neutral?0:-100*self,absent||neutral?0:100*self,
                    absent||neutral?0:-800*self,absent||neutral?0:700*self,
                    0,absent||neutral?0:1,absent?0:self&1};
                check(java.util.Arrays.equals(capturedPad,want),"New stage source capture and serial");
                if(absent)++inputMetrics[0];
                if(!offered&&!absent)++inputMetrics[1];
                if(!offered)continue;
                final int sequence=neutral?2:1,yaw=neutral?0:-700*self;
                final RoomHumanInputWire.Input value=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(prepared,sequence,capturedPad[3],capturedPad[4],
                        yaw,capturedPad[5],capturedPad[6],capturedPad[7]!=0,capturedPad[8]!=0)));
                check(value.matches(prepared)&&value.sequence==sequence,"Exact successor input scope");
                final int flags=(value.fire?1:0)|(value.jump?2:0);
                final int[] row={self,value.sequence,value.moveX,value.moveY,value.yaw,flags,
                    value.lookX,value.lookY,250};
                System.arraycopy(row,0,envelope,cursor,row.length);cursor+=row.length;
                retained[self]=new int[]{self,sequence,prepared.sceneEpoch,
                    neutral?0:-100*self,neutral?0:100*self,yaw,neutral?0:2,
                    neutral?0:-800*self,neutral?0:700*self};
                if(neutral)++inputMetrics[3];else ++inputMetrics[2];
            }
            check(cursor==envelope.length,"Complete successor input batch");
            final int[] hostInput=pollSuccessorInputs(count,tick,envelope,
                400000L+1000L*count+140+10*tick);
            final int[] controlHeader={1,tick==1?1:0,tick==2?mask&~1:tick==4?2:0,
                0,tick==1?0:mask&~1,prepared.sceneEpoch,mask};
            final int projectionLength=4+6*count;
            check(hostInput!=null&&hostInput.length==39+27*(count-1)+(count-1)*projectionLength+(tick==1?6:0),
                "Successor host input, scheduler and readback frame");
            int inputAt=0;
            for(int word:controlHeader)check(hostInput[inputAt++]==word,"Successor host control scope");
            for(int self=2;self<=count;self++)
                for(int word:retained[self])check(hostInput[inputAt++]==word,"Independent successor host controls");
            if(tick==1)++inputMetrics[4];
            if(tick==3)inputMetrics[5]+=count-1;
            check(hostInput[inputAt++]==5+tick&&hostInput[inputAt++]==(mask&~1)&&
                hostInput[inputAt++]==2,"Fresh successor scheduler scope and lifecycle");
            ++schedulerMetrics[0];
            final int[] oldStageX=stageX.clone(),oldStageY=stageY.clone();
            for(int id=2;id<=count;id++){
                final boolean present=tick>1;
                final int[] row=retained[id];
                final int lx=expectedPadAxis(row[3]),ly=expectedPadAxis(row[4]);
                stageX[id]+=lx;stageY[id]+=ly;
                if(present){++stageConnected[id];++schedulerMetrics[2];}
                else ++schedulerMetrics[3];
                if(present&&tick==4&&id==2)++schedulerMetrics[4];
                ++schedulerMetrics[1];
                final int[] pad={present?1:0,present?id-1:0,row[1],lx,ly,row[7],row[8],
                    (row[6]&2)!=0?255:0,(row[6]&1)!=0?255:0,row[5],row[2],
                    tick,stageX[id],stageY[id],stageConnected[id]};
                for(int word:pad)check(hostInput[inputAt++]==word,"Successor port and fresh fixture accumulators");
            }
            // Read the accepted scheduler source, not a second Java pose fixture.
            final List<RoomWorldSnapshotWire.Avatar> scheduledAvatars=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int start=inputAt+4+6*(id-1);
                scheduledAvatars.add(new RoomWorldSnapshotWire.Avatar(hostInput[start],hostInput[start+1],
                    hostInput[start+2],hostInput[start+3],hostInput[start+4],hostInput[start+5]));
            }
            final byte[] scheduledWire=RoomWorldSnapshotWire.encode(
                RoomWorldSnapshotWire.create(prepared,tick,scheduledAvatars));
            final RoomWorldSnapshotWire.Snapshot scheduledSnapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(scheduledWire));
            check(scheduledSnapshot.matches(prepared)&&scheduledSnapshot.tick==tick&&
                scheduledSnapshot.avatars.size()==count,"Successor scheduler readback codec");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,session,new byte[16],players.get(self-1).id,
                    prepared.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(prepared,scheduledSnapshot,roster);
                check(packed.length==projectionLength&&packed[0]==prepared.sceneEpoch&&
                    packed[1]==tick&&packed[2]==self&&packed[3]==count,"Successor scheduler perspective");
                for(int word:packed)check(hostInput[inputAt++]==word,"Native and Java successor projection");
                for(int id=1;id<=count;id++){
                    final int start=4+6*(id-1);
                    final int[] pose={id,id==1?77:stageX[id],id==1?-88:stageY[id],
                        sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int k=0;k<pose.length;k++)check(packed[start+k]==pose[k],"Independent successor actor row");
                    ++schedulerMetrics[6];
                }
                ++schedulerMetrics[5];
            }
            final int[] evidence={count,2*count,10*count,4};
            for(int word:evidence)check(hostInput[inputAt++]==word,"Successor actor evidence");
            schedulerMetrics[7]+=count;
            final int[] offer={tick,5+tick,1901+count,43,7100000+1000*count+10*tick,
                301+count,2400+count,prepared.mission,prepared.stage,prepared.sceneEpoch,mask,tick};
            final int offerAt=inputAt;
            for(int word:offer)check(hostInput[inputAt++]==word,"Independent successor offer scope and capture stamp");
            if(tick==1){
                final int[] retired={mask&~1,mask&~1,0,0,count-1,11};
                for(int word:retired)check(hostInput[inputAt++]==word,"Host old fresh appearance retires once at PREPARE");
                ++hostAppearanceMetrics[0];hostAppearanceMetrics[1]+=count-1;
            }
            final int receipt=7100000+1000*count+10*tick;
            final int from=tick==1?receipt:receipt-10;
            final int[] appearance={mask&~1,tick==1?mask&~1:0,0,tick==1?1:0,tick,receipt,
                5000+count,tick==1?1:tick-1,tick,from,receipt,tick==1?receipt:receipt-5,count-1};
            for(int word:appearance)check(hostInput[inputAt++]==word,"Same host consumer, fresh stage appearance and history");
            for(int id=2;id<=count;id++){
                final int[] row={id,1000+101*id,tick<=2?1:2};
                for(int word:row)check(hostInput[inputAt++]==word,"New generation and independent host motion");
                ++hostAppearanceMetrics[3];
                if(tick==1)++hostAppearanceMetrics[2];
            }
            if(tick==1)++hostAppearanceMetrics[4];else ++hostAppearanceMetrics[5];
            check(inputAt==hostInput.length,"Complete successor scheduler, publication and host appearance");
            final long sourceNs=1000000L*hostInput[offerAt+4];
            final RoomTls.HostWorldPublication publication=new RoomTls.HostWorldPublication(scheduledWire,sourceNs);
            check(publication.freshAt(sourceNs+2000000L),"Successor original capture age");
            for(int self=2;self<=count;self++)
                check(successorQueues[self].offer(publication)==null,"Empty independent successor queue");
            ++deliveryMetrics[0];
            clock[0]+=10000000L;
            final boolean npcRefresh=tick==1||tick==4;
            if(npcRefresh){
                currentNpcs=npcFixture(count,prepared,tick==1?1:2);
                ++npcMetrics[0];npcMetrics[1]+=currentNpcs[2];
            }
            check(currentNpcs!=null,"Current new-stage NPC publication");
            final int[] objectFrame=objectWords(count,prepared,tick,objectMetrics);
            for(int self=2;self<=count;self++){
                final FixtureWorldQueue queue=successorQueues[self];
                final RoomTls.HostWorldPublication chosen=queue.take();
                check(chosen==publication&&queue.latest.get()==null&&queue.control.isEmpty()&&
                    chosen.freshAt(sourceNs+1000000L*(10+self)),"Successor queue selects original publication and age");
                ++deliveryMetrics[1];
                final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(chosen.frame));
                check(snapshot.matches(prepared)&&snapshot.tick==tick&&snapshot.avatars.size()==count,
                    "Successor queued canonical human frame");
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,session,new byte[16],players.get(self-1).id,
                    prepared.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(prepared,snapshot,roster);
                final RoomObjectiveChunks.Assembler reader=readers[self];
                if(tick==3)
                    check(reader.accept(prepared,parts.body(0))==RoomObjectiveChunks.Result.PENDING,
                        "New descriptor first part only");
                if(tick==4)
                    check(reader.accept(prepared,parts.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                        "New complete objective publication");
                final RoomObjectiveChunks.Snapshot complete=reader.latest(prepared);
                check((complete!=null)==(tick==4),"No old or partial objective selection");
                if(complete!=null)
                    check(complete.sequence==1&&complete.ticket.same(prepared)&&
                        java.util.Arrays.equals(complete.records(),expected.array()),
                        "New stage can restart serial with new scope");
                final long at=900000L+10000L*count+1000L*self+140+10*tick;
                final int[] view=consumeSparseSuccessor(count,self,tick,packed,
                    npcRefresh?currentNpcs:null,complete==null?null:objectiveEnvelope(complete),at);
                if(npcRefresh)++npcMetrics[2];
                final int visible=tick>=3?count-1:0;
                final int visibleNpcs=tick>=3?currentNpcs[2]:0;
                final int[] header={prepared.sceneEpoch,tick,self,visible,tick>=3?1:0,
                    tick==4?1:0,tick==4?1:0,tick==4?27:0,
                    tick>=3?currentNpcs[1]:0,visibleNpcs};
                check(view!=null&&view.length==44+12*visible+6*visibleNpcs+(tick==4?270:0)+6*(count-1)+(tick==1?4:0),
                    "Exact successor view and ingress size");
                if(visible==0)++deliveryMetrics[2];else ++deliveryMetrics[3];
                int pos=0;
                for(int value:header)check(view[pos++]==value,"New independent display availability");
                if(visible!=0)for(int id=1;id<=count;id++){
                    if(id==self)continue;
                    final int[] row={id,id==1?77:stageX[id],id==1?-88:stageY[id],
                        sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int value:row)check(view[pos++]==value,"Scheduled successor scoped body row");
                    ++metrics[3];++deliveryMetrics[5];
                }
                if(visibleNpcs!=0){
                    for(int i=3;i<currentNpcs.length;i++)
                        check(view[pos++]==currentNpcs[i],"Exact new-stage NPC display row");
                    npcMetrics[3]+=visibleNpcs;
                }
                if(tick==3)++metrics[4];
                if(tick==4){
                    check(visibleNpcs==1&&currentNpcs[3]==19&&currentNpcs[7]==0&&
                        currentNpcs[8]==1,"Retired slot and changed independent NPC value");
                    ++npcMetrics[4];++npcMetrics[5];
                    for(int i=0;i<ids.length;i++){
                        for(byte value:ids[i])check(view[pos++]==(value&255),"New objective ID");
                        check(view[pos++]==1000+i&&view[pos++]==(i+2)%4,"New objective value");
                        ++metrics[5];
                    }
                    ++metrics[6];++deliveryMetrics[6];
                }
                pos=inspectAppearance(view,pos,count,self,2,tick,tick==4,appearanceMetrics);
                final int[] ingressHeader={tick,(int)at,count-1};
                for(int word:ingressHeader)check(view[pos++]==word,"Successor native receipt and remote count");
                for(int id=1;id<=count;id++){
                    if(id==self)continue;
                    final int[] row={id,id==1?77:stageX[id],id==1?-88:stageY[id],
                        sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int word:row)check(view[pos++]==word,"Successor native inbox row even before coherence");
                    ++deliveryMetrics[4];
                }
                final int others=mask&~(1<<(self-1));
                if(tick==1){
                    final int[] retirement={others,others,0,0};
                    for(int word:retirement)check(view[pos++]==word,"Primary guest appearance retires once at PREPARE");
                    ++primaryMotionMetrics[0];primaryMotionMetrics[1]+=count-1;
                }
                final int[] display={visible==0?0:others,tick==3?others:0,0,tick<=3?1:0,
                    visible==0?0:tick,visible==0?0:2};
                for(int word:display)check(view[pos++]==word,"Same primary guest consumer new stage scope");
                for(int id=1;id<=4;id++){
                    final boolean show=visible!=0&&id<=count&&id!=self;
                    check(view[pos++]==(show?1:0),"Primary guest motion starts independently");
                    if(show)++primaryMotionMetrics[6];
                }
                pos=verifySparseSample(view,pos,count,self,tick,at,at-10,
                    oldStageX,oldStageY,stageX,stageY);
                if(visible==0)++primaryMotionMetrics[2];
                else{
                    ++primaryMotionMetrics[3];
                    primaryMotionMetrics[tick==3?4:5]+=visible;
                }
                check(pos==view.length,"Complete successor result, native ingress and primary motion");
                inspectObjectValues(count,self,prepared,tick,objectFrame,at,objectMetrics);
            }
        }
        final RoomWire.Packet abortPacket=RoomWire.decode(RoomStoryWire.encode(RoomWire.STORY_ABORT,prepared));
        final RoomStoryWire.Ticket abort=RoomStoryWire.parse(abortPacket);
        check(abortPacket.type==RoomWire.STORY_ABORT&&abort.same(prepared),"Ordinary scoped ABORT codec");
        final ByteBuffer abortSession=ByteBuffer.wrap(abort.session());
        final int[] abortScope={abortSession.getInt(),abortSession.getInt(),abortSession.getInt(),abortSession.getInt(),
            (int)(abort.token>>>32),(int)abort.token,(int)abort.rosterRevision,abort.mission,abort.stage,
            abort.sceneEpoch,abort.participants};
        ++abortMetrics[0];
        // One ordinary valid event is deliberately left pending in each
        // existing native inbox before ABORT. No actual object is applied.
        final int[] oldObject=restartObjectFrame(prepared,4,4,29,
            Integer.MIN_VALUE+256+count,RoomObjectEventWire.ACTIVATED,2);
        for(int self=2;self<=count;self++){
            final long at=900000L+10000L*count+1000L*self+185;
            check(java.util.Arrays.equals(pollRestartObjects(count,self,0,oldObject,at),
                new int[]{1,0,0,1}),"Retained old mission event before ABORT");
            ++restartObjectMetrics[0];
        }
        for(int self=2;self<=count;self++){
            final RoomObjectiveChunks.Assembler reader=readers[self];
            check(reader.latest(prepared)!=null,"Complete objective remains selected before ABORT");
            final long at=900000L+10000L*count+1000L*self+185;
            final int[] revoked=abortSparseSuccessor(count,self,abortScope,at);
            final int others=mask&~(1<<(self-1));
            final int[] wanted={self==2?mask&~1:0,self==2?mask&~1:0,0,0,self==2?count-1:0,self==2?4:0,
                others,others,0,1,1,1,27,0,0};
            check(java.util.Arrays.equals(revoked,wanted),"Exact fresh host and guest revocation at ABORT");
            reader.abort();
            check(reader.latest(prepared)==null&&successorQueues[self].take()==null,
                "Local completed objectives retired and world slot empty");
            if(self==2)abortMetrics[1]+=count-1;
            ++abortMetrics[2];abortMetrics[3]+=count-1;
            abortMetrics[4]+=27;++abortMetrics[5];
        }
        // Same room, different original mission and stage zero. Model the
        // existing local tombstone/restart and new source baseline, not a
        // live TLS restart or an actual new engine scene.
        final RoomStoryWire.Ticket restart=new RoomStoryWire.Ticket(prepared.session(),
            2600+count,43,1,0,2610+count,mask);
        final RoomStoryWire.Ticket restartPrepare=RoomStoryWire.parse(RoomWire.decode(
            RoomStoryWire.encode(RoomWire.STORY_PREPARE,restart)));
        check(restartPrepare.same(restart)&&prepareSparseRestart(count,storyWords(restartPrepare))==mask,
            "New mission after scoped ABORT and uncommitted inbox tombstone");
        ++restartMetrics[0];++restartMetrics[1];
        final Object restartMonitor=new Object();
        final FixtureWorldQueue[] restartQueues=new FixtureWorldQueue[5];
        for(int self=2;self<=count;self++)restartQueues[self]=new FixtureWorldQueue(restartMonitor);
        final byte[][] restartIds=new byte[27][8];
        final ByteBuffer restartOracle=ByteBuffer.allocate(27*16).order(java.nio.ByteOrder.LITTLE_ENDIAN);
        for(int i=0;i<restartIds.length;i++){
            restartIds[i]=new byte[]{(byte)(192+i),4,3,2,1,9,8,7};
            restartOracle.put(restartIds[i]).putInt(2000+2*i).putInt((i+1)%4);
        }
        final RoomObjectiveChunks.Assembler[] restartReaders=new RoomObjectiveChunks.Assembler[5];
        final long[] restartClock={3000000L};
        for(int self=2;self<=count;self++){
            check(readers[self].latest(prepared)==null,"Prior mission reader remains retired");
            restartReaders[self]=new RoomObjectiveChunks.Assembler(restart,restartIds,()->restartClock[0]);
            check(restartReaders[self].latest(restart)==null,"New mission has no selected objectives");
        }
        final int[][] restartObjectFrames=new int[4][];
        restartObjectFrames[1]=restartObjectFrame(restart,1,1,30+count,
            Integer.MIN_VALUE+101,RoomObjectEventWire.ACTIVATED,2);
        restartObjectFrames[2]=restartObjectFrame(restart,2,3,30+count,
            Integer.MIN_VALUE+102,RoomObjectEventWire.DESTROYED,1);
        restartObjectFrames[3]=restartObjectFrame(restart,3,5,30+count,
            Integer.MIN_VALUE+103,RoomObjectEventWire.OBJECTIVE,3);
        RoomObjectiveChunks.EncodedSnapshot restartParts=null;
        int[] restartNpcs=null;
        for(int poll=1;poll<=5;poll++){
            final int[] envelope=new int[13+(poll==2?9*(count-1):0)];
            final int[] prefix={370+count,1,0,43,0,(int)restart.token,mask,
                301+count,72,83,94,restart.sceneEpoch,poll==2?count-1:0};
            System.arraycopy(prefix,0,envelope,0,13);
            int cursor=13;
            for(int self=2;self<=count;self++){
                final int axis=new int[]{0,0,6554,9831,13108}[self];
                final boolean fresh=poll==2;
                final int[] raw=fresh?new int[]{axis,-axis,500*self,-600*self,0,255}:null;
                final int[] capturedPad=captureRestartPad(count,self,poll,raw,
                    800000L+10000L*count+1000L*self+180+10*poll);
                if(fresh)++sourceSerial[self];
                final boolean qualified=poll>=2;
                final int[] wanted={fresh?1:0,sourceSerial[self],qualified?1+10*(poll-2):-1,
                    qualified?100*self:0,qualified?-100*self:0,qualified?500*self:0,
                    qualified?-600*self:0,qualified?1:0,0,qualified?self&1:0};
                check(java.util.Arrays.equals(capturedPad,wanted),"Restart pad baseline or new physical capture");
                if(!fresh){if(poll==1)++restartMetrics[2];continue;}
                ++restartMetrics[3];
                final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(RoomWire.decode(
                    RoomHumanInputWire.encode(restart,1,capturedPad[3],capturedPad[4],
                        300*self,capturedPad[5],capturedPad[6],capturedPad[7]!=0,capturedPad[8]!=0)));
                check(input.matches(restart)&&input.sequence==1,"Exact restart input scope and sequence");
                final int[] row={self,input.sequence,input.moveX,input.moveY,input.yaw,
                    (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,250};
                System.arraycopy(row,0,envelope,cursor,row.length);cursor+=row.length;
            }
            check(cursor==envelope.length,"Complete restart envelope");
            final int[] view=pollRestartInputs(count,poll,envelope,400000L+1000L*count+190+10*poll);
            final int remote=mask&~1;
            final int[] header={1,poll==1?1:0,poll==2?remote:0,0,poll==1?0:remote,
                restart.sceneEpoch,mask,3};
            final int projectionLength=4+6*count;
            check(view!=null&&view.length==34+22*(count-1)+(count-1)*projectionLength,
                "Restart control and native world readback size");
            int pos=0;
            for(int word:header)check(view[pos++]==word,"Independent restart control lifecycle");
            for(int id=2;id<=count;id++){
                final int[] row=poll==1?new int[9]:new int[]{id,1,restart.sceneEpoch,
                    100*id,-100*id,300*id,1,500*id,-600*id};
                for(int word:row)check(view[pos++]==word,"Restart exact native host input row");
                if(poll==2)++restartMetrics[5];
            }
            if(poll==1)++restartMetrics[4];
            final int[] batch={5+poll,remote,3};
            for(int word:batch)check(view[pos++]==word,"Restart independent scheduler scope");
            if(poll<=2)++restartWorldMetrics[0];else ++restartBattleMetrics[0];
            final int[][] oracle=new int[5][];
            oracle[1]=new int[]{1,77,-88,sourceHeight(1,poll),sourceYaw(1,poll),sourceFlags(1,poll)};
            for(int id=2;id<=count;id++){
                final int x=(poll-1)*expectedPadAxis(100*id),y=-x;
                final int[] pad={poll==1?0:1,poll==1?0:id-1,poll==1?0:1,x,y};
                for(int word:pad)check(view[pos++]==word,"Restart scheduler new port and pose");
                oracle[id]=new int[]{id,x,y,sourceHeight(id,poll),sourceYaw(id,poll),sourceFlags(id,poll)};
                if(poll<=2)++restartWorldMetrics[poll==1?1:2];
            }
            final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
            for(int id=1;id<=count;id++){
                final int start=pos+4+6*(id-1);
                avatars.add(new RoomWorldSnapshotWire.Avatar(view[start],view[start+1],view[start+2],
                    view[start+3],view[start+4],view[start+5]));
            }
            final byte[] wire=RoomWorldSnapshotWire.encode(RoomWorldSnapshotWire.create(restart,poll,avatars));
            final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(RoomWire.decode(wire));
            check(snapshot.matches(restart)&&snapshot.tick==poll,"Restart canonical world codec");
            for(int self=2;self<=count;self++){
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,restart.session(),new byte[16],players.get(self-1).id,
                    restart.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(restart,snapshot,roster);
                check(packed.length==projectionLength,"Restart native projection length");
                for(int word:packed)check(view[pos++]==word,"Restart actual native and Java perspective");
                for(int id=1;id<=count;id++)for(int k=0;k<6;k++)
                    check(packed[4+6*(id-1)+k]==oracle[id][k],"Restart independent source pose");
            }
            final int[] evidence={count,2*count,10*count,4};
            for(int word:evidence)check(view[pos++]==word,"Restart actor evidence");
            final int stamp=7200000+1000*count+10*poll;
            final int[] offer={poll,5+poll,2901+count,43,stamp,301+count,2600+count,1,0,
                restart.sceneEpoch,mask,poll};
            final int offerAt=pos;
            for(int word:offer)check(view[pos++]==word,"Restart exact accepted publication provenance");
            final int[] hostHeader={remote,poll==1?remote:0,0,poll==1?1:0,poll,stamp,6000+count};
            for(int word:hostHeader)check(view[pos++]==word,"Same host appearance consumer new lifetime");
            for(int id=2;id<=count;id++){
                for(int word:oracle[id])check(view[pos++]==word,"Restart host body from accepted readback");
                check(view[pos++]==2000+101*id&&view[pos++]==(poll<=2?1:2),"New host generation and motion");
                if(poll<=2)++restartWorldMetrics[3];
            }
            check(pos==view.length,"Complete restart scheduler and offer");
            final long sourceNs=1000000L*view[offerAt+4];
            final RoomTls.HostWorldPublication publication=new RoomTls.HostWorldPublication(wire,sourceNs);
            if(poll==3){restartNpcs=npcFixture(count,restart,1);++restartBattleMetrics[1];
                restartBattleMetrics[2]+=restartNpcs[2];}
            if(poll==4){
                final byte[] nativeObjectives=captureRestartObjectives(count,1);
                check(nativeObjectives!=null&&nativeObjectives.length==36+27*16,"New host objective capture");
                final ByteBuffer bytesRestart=ByteBuffer.wrap(nativeObjectives);
                final byte[] sessionRestart=new byte[16];bytesRestart.get(sessionRestart);
                final RoomStoryWire.Ticket capturedRestart=new RoomStoryWire.Ticket(sessionRestart,
                    bytesRestart.getLong(),bytesRestart.getInt()&0xffffffffL,bytesRestart.get()&255,
                    bytesRestart.getShort()&65535,bytesRestart.getInt(),bytesRestart.get()&255);
                final byte[] recordsRestart=new byte[bytesRestart.remaining()];bytesRestart.get(recordsRestart);
                check(capturedRestart.same(restart)&&java.util.Arrays.equals(recordsRestart,restartOracle.array()),
                    "New mission objective descriptors and counter oracle");
                restartParts=RoomObjectiveChunks.encode(capturedRestart,1,recordsRestart);
                check(restartParts.partCount()==2,"New mission multipart objective publication");
                ++restartObjectiveMetrics[0];restartObjectiveMetrics[1]+=27;
            }
            final int[] restartPart=poll==5?restartPartFrame(count,restart,restartPartMetrics):null;
            final int[] restartSecondPart=poll==5?restartSecondPartFrame(count,restart,restartSecondPartMetrics):null;
            final RoomObjectiveChunks.EncodedSnapshot update=poll==5?
                restartObjectiveUpdate(count,restart,restartIds,restartUpdateMetrics):null;
            for(int self=2;self<=count;self++){
                final FixtureWorldQueue queue=restartQueues[self];
                check(queue.offer(publication)==null,"Independent restart queue slot");
                final RoomTls.HostWorldPublication chosen=queue.take();
                check(chosen==publication&&chosen.freshAt(sourceNs+1000000L*(10+self)),
                    "Selected restart publication retains original age");
                final RoomWorldSnapshotWire.Snapshot selected=RoomWorldSnapshotWire.parse(RoomWire.decode(chosen.frame));
                final RoomWire.State roster=RoomWire.parseState(RoomWire.decode(RoomWire.state(
                    RoomWire.ROSTER,restart.session(),new byte[16],players.get(self-1).id,
                    restart.rosterRevision,"Sparse",players)));
                final int[] packed=RoomGuestHostWorldSource.pack(restart,selected,roster);
                final long at=900000L+10000L*count+1000L*self+190+10*poll;
                final boolean visible=poll==5;
                final int[] received=consumeRestartWorld(count,self,poll,packed,poll==3?restartNpcs:null,at);
                check(received!=null&&received.length==5+6*(count-1)+(poll>=3?7:0)+
                    (visible?8*(count-1)+12:0),"Restart native guest ingress and qualified battle size");
                int index=0;
                final int[] ingress={poll,(int)at,count-1,1,visible?1:0};
                for(int word:ingress)check(received[index++]==word,"Restart human and NPC qualification");
                if(poll<=2)++restartWorldMetrics[4];else ++restartBattleMetrics[3];
                for(int id=1;id<=count;id++)if(id!=self){
                    for(int word:oracle[id])check(received[index++]==word,"Restart exact native guest row");
                    if(poll<=2)++restartWorldMetrics[5];
                }
                if(poll<=2)++restartWorldMetrics[6];
                else{
                    final int[] battleHeader={1,1,visible?1:0,visible?count-1:0,visible?2:0,
                        visible?5:0,visible?5:0};
                    for(int word:battleHeader)check(received[index++]==word,"Distinct current source confirmations and new endpoint");
                    if(!visible)++restartBattleMetrics[4];
                    else{
                        ++restartBattleMetrics[5];
                        for(int id=1;id<=count;id++)if(id!=self){
                            for(int word:oracle[id])check(received[index++]==word,"Restart eligible battle ally");
                            check(received[index++]==200+11*id&&received[index++]==1,"New guest appearance and idle endpoint");
                            ++restartBattleMetrics[6];
                        }
                        for(int i=3;i<restartNpcs.length;i++)check(received[index++]==restartNpcs[i],"Restart current NPC battle row");
                        restartBattleMetrics[7]+=2;
                    }
                }
                check(index==received.length,"Complete restart battle readback");
                final int eventSeq=poll==1?1:poll==3?2:poll==5?3:0;
                final int[] objectView=pollRestartObjects(count,self,poll,
                    restartObjectFrames[eventSeq],at);
                final int pendingObjects=poll<=2?1:poll<=4?2:0;
                final int rows=poll==5?3:0;
                final int[] objectHeader={pendingObjects,rows,poll==1?1:0,poll==5?1:0};
                check(objectView!=null&&objectView.length==4+10*rows,
                    "Exact new mission event queue size");
                int objectAt=0;
                for(int word:objectHeader)check(objectView[objectAt++]==word,
                    "Old pending retirement and current canonical event hold");
                if(eventSeq!=0)++restartObjectMetrics[2];
                if(poll==1)++restartObjectMetrics[1];
                if(poll<5)++restartObjectMetrics[3];
                if(rows!=0)for(int seq=1;seq<=3;seq++){
                    for(int word:restartObjectFrames[seq])
                        check(objectView[objectAt++]==word,"Ordered current mission event, no retired row");
                    ++restartObjectMetrics[4];
                }
                check(objectAt==objectView.length,"Complete new mission object rows");
                final RoomObjectiveChunks.Assembler restartReader=restartReaders[self];
                if(poll==4){
                    check(restartParts!=null&&restartReader.accept(restart,restartParts.body(0))==RoomObjectiveChunks.Result.PENDING&&
                        restartReader.latest(restart)==null,"New partial objective cannot replace absent selection");
                    ++restartObjectiveMetrics[2];
                }
                if(poll==5){
                    check(restartReader.latest(restart)==null,"Battle ready before objective completion");
                    final int[] pending=pollRestartProgress(count,self,1,null,at+4);
                    final int[] pendingExpected={1,1,0,0,0,0,5,1,(int)at,count-1};
                    check(java.util.Arrays.equals(pending,pendingExpected),"Battle stays eligible while objectives pending");
                    ++restartObjectiveMetrics[3];
                    check(restartParts!=null&&restartReader.accept(restart,restartParts.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                        "Complete current objective assembly");
                    final RoomObjectiveChunks.Snapshot complete=restartReader.latest(restart);
                    check(complete!=null&&complete.sequence==1&&complete.ticket.same(restart)&&
                        java.util.Arrays.equals(complete.records(),restartOracle.array()),"Exact new mission completed selection");
                    final int[] completeView=pollRestartProgress(count,self,2,objectiveEnvelope(complete),at+5);
                    final int[] completeHeader={1,1,1,1,1,27,5,1,(int)at,count-1};
                    check(completeView!=null&&completeView.length==10+27*10,"Complete unified restart progress");
                    int progressAt=0;
                    for(int word:completeHeader)check(completeView[progressAt++]==word,"Unchanged canonical pair and complete progress");
                    for(int i=0;i<restartIds.length;i++){
                        for(byte value:restartIds[i])check(completeView[progressAt++]==(value&255),"Independent new descriptor");
                        check(completeView[progressAt++]==2000+2*i&&completeView[progressAt++]==(i+1)%4,
                            "New objective counter and state");
                        ++restartObjectiveMetrics[5];
                    }
                    check(progressAt==completeView.length,"Complete new objective rows");
                    ++restartObjectiveMetrics[4];++restartObjectiveMetrics[6];
                    check(java.util.Arrays.equals(pollRestartObjects(count,self,6,null,at+6),
                        new int[]{0,0,0,1}),"Same coherent pair cannot repeat drained events");
                    ++restartObjectMetrics[5];
                    inspectRestartPart(count,self,restartPart,at,restartPartMetrics);
                    restartClock[0]+=1000000L;
                    check(update!=null&&restartReader.accept(restart,update.body(0))==RoomObjectiveChunks.Result.PENDING&&
                        restartReader.latest(restart)==complete,"Partial replacement retains previous complete snapshot");
                    inspectRestartObjectiveUpdate(count,self,3,restart,restartReader.latest(restart),restartIds,at,restartUpdateMetrics);
                    inspectRestartSecondPart(count,self,restartSecondPart,at,restartSecondPartMetrics);
                    check(restartReader.latest(restart)==complete,"Object consumption cannot replace objective selection");
                    restartClock[0]+=1000000L;
                    check(restartReader.accept(restart,update.body(1))==RoomObjectiveChunks.Result.COMPLETE,
                        "Second fragment completes independently observed objective update");
                    inspectRestartObjectiveUpdate(count,self,4,restart,restartReader.latest(restart),restartIds,at,restartUpdateMetrics);
                }
            }
        }
        final int[][][] recoveredAssignments=new int[5][5][];
        final RoomObjectiveChunks.Snapshot[] gapSelections=new RoomObjectiveChunks.Snapshot[5];
        restartRecovery(count,restart,players,restartRecoveryMetrics,restartGapAppearanceMetrics,recoveredAssignments,
            restartReaders,restartIds,restartClock,restartGapProgressMetrics,gapSelections);
        restartResumedInput(count,restart,players,restartResumedMetrics,restartGapAppearanceMetrics,recoveredAssignments,
            restartReaders,restartIds,restartGapProgressMetrics,gapSelections);
        restartNpcOnly(count,restart,restartReaders,gapSelections,restartNpcOnlyMetrics,restartNpcApplyMetrics);
        restartNpcRecovery(count,restart,players,restartReaders,gapSelections,restartNpcRecoveryMetrics);
        restartCanonicalObjects(count,restart,restartReaders,gapSelections,restartCanonicalObjectMetrics);
        restartMixedObjects(count,restart,restartReaders,gapSelections,restartMixedObjectMetrics);
        restartNpcRebind(count,restart,restartReaders,gapSelections,restartNpcRebindMetrics);
        restartObjectGap(count,restart,players,restartReaders,gapSelections,restartObjectGapMetrics);
        restartObjectSourceAdvance(count,restart,restartReaders,gapSelections,restartObjectSourceAdvanceMetrics);
        restartFullNpcPool(count,restart,restartReaders,gapSelections,restartFullNpcPoolMetrics);
        restartObjectRing(count,restart,restartReaders,gapSelections,restartObjectRingMetrics);
        restartEmptyNpcObjects(count,restart,restartReaders,gapSelections,restartEmptyNpcObjectsMetrics);
        restartLateProgress(count,restart,players,restartReaders,gapSelections,restartIds,restartClock,restartLateProgressMetrics);
        restartLateMotion(count,restart,players,restartReaders,restartIds,restartLateMotionMetrics);
        restartNpcGap(count,restart,players,restartReaders,restartIds,restartNpcGapMetrics);
        restartPreviousPoseExpiry(count,restart,players,restartReaders,restartIds,restartPreviousPoseExpiryMetrics);
        restartTurnInPlace(count,restart,players,restartReaders,restartIds,restartTurnInPlaceMetrics);
        restartSameReceipt(count,restart,players,restartReaders,restartIds,restartSameReceiptMetrics);
        restartIndividualMotion(count,restart,players,restartReaders,restartIds,restartIndividualMotionMetrics);
        restartNpcAssembly(count,restart,players,restartReaders,restartIds,restartNpcAssemblyMetrics);
        restartNpcConvergence(count,restart,restartReaders,restartIds,restartNpcConvergenceMetrics);
        restartObjectiveConvergence(count,restart,restartReaders,restartIds,restartClock,restartObjectiveConvergenceMetrics);
        restartCrossSourceOrder(count,restart,players,restartReaders,restartIds,restartCrossSourceOrderMetrics);
        restartPendingProgressEvents(count,restart,restartReaders,restartIds,restartClock,restartPendingProgressEventsMetrics);
        restartObjectiveStateOnly(count,restart,restartReaders,restartIds,restartClock,restartObjectiveStateOnlyMetrics);
        restartNpcHealthOnly(count,restart,restartReaders,restartIds,restartNpcHealthOnlyMetrics);
        restartStationaryHumanRefresh(count,restart,players,restartReaders,restartIds,restartStationaryHumanRefreshMetrics);
        restartHumanFlagsOnly(count,restart,players,restartReaders,restartIds,restartHumanFlagsOnlyMetrics);
        restartNpcPositionOnly(count,restart,restartReaders,restartIds,restartNpcPositionOnlyMetrics);
        restartStationaryNpcRefresh(count,restart,restartReaders,restartIds,restartStationaryNpcRefreshMetrics);
        restartObjectiveCounterOnly(count,restart,restartReaders,restartIds,restartClock,restartObjectiveCounterOnlyMetrics);
        restartPendingProgressHuman(count,restart,players,restartReaders,restartIds,restartClock,restartPendingProgressHumanMetrics);
        restartPendingProgressNpc(count,restart,restartReaders,restartIds,restartClock,restartPendingProgressNpcMetrics);
        restartOverlappingAssemblies(count,restart,restartReaders,restartIds,restartClock,restartOverlappingAssembliesMetrics);
        restartTripleSourceOverlap(count,restart,players,restartReaders,restartIds,restartClock,restartTripleSourceOverlapMetrics);
        restartPendingDualWorldEvents(count,restart,restartReaders,restartIds,restartClock,restartPendingDualWorldEventsMetrics);
        restartNpcMembershipEventSuffix(count,restart,restartReaders,restartIds,restartNpcMembershipEventSuffixMetrics);
        restartHostTurnEventSuffix(count,restart,players,restartReaders,restartIds,restartHostTurnEventSuffixMetrics);
        restartObjectiveCompletionEventBacklog(count,restart,restartReaders,restartIds,restartClock,restartObjectiveCompletionEventBacklogMetrics);
        restartFullNpcCompletionEventBacklog(count,restart,restartReaders,restartIds,restartFullNpcCompletionEventBacklogMetrics);
        restartSimultaneousGuestMotionEventBacklog(count,restart,players,restartReaders,restartIds,restartSimultaneousGuestMotionEventBacklogMetrics);
        restartOrdinaryPadReleaseContinuity(count,restart,players,restartReaders,restartOrdinaryPadReleaseContinuityMetrics);
        restartStaggeredPadExpiryResume(count,restart,players,restartReaders,restartStaggeredPadExpiryResumeMetrics);
        restartStationaryLookActions(count,restart,players,restartReaders,restartStationaryLookActionsMetrics);
        restartOrthogonalPadSwitch(count,restart,players,restartReaders,restartOrthogonalPadSwitchMetrics);
        restartIndependentActionRelease(count,restart,players,restartReaders,restartIndependentActionReleaseMetrics);
        restartInterleavedFreshPadReports(count,restart,players,restartReaders,restartInterleavedFreshPadReportsMetrics);
        restartHeldPadRefresh(count,restart,players,restartReaders,restartHeldPadRefreshMetrics);
        restartIndependentLookRecenter(count,restart,players,restartReaders,restartIndependentLookRecenterMetrics);
        restartAnalogActionThreshold(count,restart,players,restartReaders,restartAnalogActionThresholdMetrics);
        restartAxisBoundary(count,restart,players,restartReaders,restartAxisBoundaryMetrics);
        restartLookRange(count,restart,players,restartReaders,restartLookRangeMetrics);
        restartSameMillisecond(count,restart,players,restartReaders,restartSameMillisecondMetrics);
        restartQueuedPad(count,restart,players,restartReaders,restartQueuedPadMetrics);
        restartMotionAgeSplit(count,restart,players,restartReaders,restartMotionAgeSplitMetrics);
        restartPollLimit(count,restart,players,restartReaders,restartPollLimitMetrics);
        restartControlSourceSwitch(count,restart,players,restartReaders,restartControlSourceSwitchMetrics,restartSchedulerGuestMetrics);
        restartSchedulerObjectiveCompletion(count,restart,restartReaders,restartIds,restartClock,restartSchedulerObjectiveMetrics);
        restartSchedulerSkip(count,restart,players,restartReaders,restartIds,restartSchedulerSkipMetrics);
        restartSchedulerHostObjectiveFanout(count,restart,restartReaders,restartIds,restartClock,restartSchedulerHostObjectiveMetrics);
        restartSchedulerHostNpcFanout(count,restart,restartReaders,restartIds,restartSchedulerHostNpcMetrics);
        restartSchedulerObjectSuffix(count,restart,restartReaders,restartIds,restartSchedulerObjectSuffixMetrics);
        restartSchedulerDisplaySample(count,restart,restartReaders,1,restartSchedulerDisplayMetrics);
        restartSchedulerMotionDisplay(count,restart,restartReaders,1,restartSchedulerMotionDisplayMetrics);
        restartSchedulerAfterEvents(count,restart,players,restartReaders,restartIds,restartSchedulerAfterEventsMetrics);
        for(int phase=2;phase<=4;phase++)restartSchedulerDisplaySample(count,restart,restartReaders,phase,restartSchedulerDisplayMetrics);
        restartSchedulerMotionDisplay(count,restart,restartReaders,2,restartSchedulerMotionDisplayMetrics);
        restartSchedulerMotionNext(count,restart,players,restartReaders,restartIds,restartSchedulerMotionNextMetrics,1,1,null);
        for(int phase=3;phase<=4;phase++)restartSchedulerMotionDisplay(count,restart,restartReaders,phase,restartSchedulerMotionDisplayMetrics);
        // Independent stop/start hysteresis on two new valid world publications.
        restartSchedulerMotionNext(count,restart,players,restartReaders,restartIds,restartSchedulerSwitchNextMetrics,2,3,restartSchedulerSwitchDisplayMetrics);
        for(int phase=1;phase<=3;phase++)restartSchedulerMotionGap(count,restart,restartReaders,phase,restartSchedulerGapDisplayMetrics);
        restartSchedulerMotionNext(count,restart,players,restartReaders,restartIds,restartSchedulerGapNextMetrics,4,4,null);
        restartSchedulerMotionGap(count,restart,restartReaders,4,restartSchedulerGapDisplayMetrics);
        restartSchedulerMotionNext(count,restart,players,restartReaders,restartIds,restartSchedulerResumeNextMetrics,5,6,restartSchedulerResumeDisplayMetrics);
        restartSchedulerNpcRollover(count,restart,restartReaders,restartIds,restartSchedulerNpcRolloverMetrics);
        restartSchedulerPresentationDeadline(count,restart,restartReaders,restartIds,restartSchedulerDeadlineMetrics);
        restartSchedulerMotionNext(count,restart,players,restartReaders,restartIds,restartSchedulerRequalificationMetrics,7,9,null);
    }
    private static void sparsePolls()throws Exception{
        int polls=0,idle=0,rows=0,visits=0,connected=0;
        int worldFrames=0,guestViews=0,remoteRows=0,displayViews=0,bodyRows=0;
        int intermittentSamples=0,intermittentPolls=0,recoveries=0,continuingOtherViews=0;
        int gapDisplayRows=0,gapHidden=0,gapExpiredHistory=0;
        int npcViews=0,npcRows=0,npcTransfers=0;
        int objectiveTransfers=0,objectiveViews=0,objectiveRows=0,pendingViews=0;
        int splitBattleViews=0,splitObjectiveViews=0,splitMissingViews=0,splitRevokedViews=0;
        final int[] successorMetrics=new int[7],successorNpcMetrics=new int[6],objectMetrics=new int[20],appearanceMetrics=new int[12],successorInputMetrics=new int[6],successorSchedulerMetrics=new int[8],successorDeliveryMetrics=new int[7],successorHostAppearanceMetrics=new int[6],successorPrimaryMotionMetrics=new int[7],successorAbortMetrics=new int[6],successorHandshakeMetrics=new int[6],restartMetrics=new int[6],restartWorldMetrics=new int[7],restartBattleMetrics=new int[8],restartObjectiveMetrics=new int[7],restartObjectMetrics=new int[6],restartPartMetrics=new int[9],restartSecondPartMetrics=new int[8],restartUpdateMetrics=new int[10],restartRecoveryMetrics=new int[8],restartResumedMetrics=new int[11],restartGapAppearanceMetrics=new int[9],restartGapProgressMetrics=new int[9],restartNpcOnlyMetrics=new int[11],restartNpcApplyMetrics=new int[8],restartNpcRecoveryMetrics=new int[7],restartCanonicalObjectMetrics=new int[8],restartMixedObjectMetrics=new int[8],restartNpcRebindMetrics=new int[7],restartObjectGapMetrics=new int[7],restartObjectSourceAdvanceMetrics=new int[7],restartFullNpcPoolMetrics=new int[8],restartObjectRingMetrics=new int[7],restartEmptyNpcObjectsMetrics=new int[8],restartLateProgressMetrics=new int[9],restartLateMotionMetrics=new int[7],restartNpcGapMetrics=new int[8],restartPreviousPoseExpiryMetrics=new int[8],restartTurnInPlaceMetrics=new int[10],restartSameReceiptMetrics=new int[10],restartIndividualMotionMetrics=new int[8],restartNpcAssemblyMetrics=new int[8],restartNpcConvergenceMetrics=new int[11],restartObjectiveConvergenceMetrics=new int[9],restartCrossSourceOrderMetrics=new int[9],restartPendingProgressEventsMetrics=new int[9],restartObjectiveStateOnlyMetrics=new int[8],restartNpcHealthOnlyMetrics=new int[8],restartStationaryHumanRefreshMetrics=new int[7],restartHumanFlagsOnlyMetrics=new int[8],restartNpcPositionOnlyMetrics=new int[8],restartStationaryNpcRefreshMetrics=new int[8],restartObjectiveCounterOnlyMetrics=new int[8],restartPendingProgressHumanMetrics=new int[8],restartPendingProgressNpcMetrics=new int[9],restartOverlappingAssembliesMetrics=new int[10],restartTripleSourceOverlapMetrics=new int[13],restartPendingDualWorldEventsMetrics=new int[12],restartNpcMembershipEventSuffixMetrics=new int[10],restartHostTurnEventSuffixMetrics=new int[10],restartObjectiveCompletionEventBacklogMetrics=new int[10],restartFullNpcCompletionEventBacklogMetrics=new int[11],restartSimultaneousGuestMotionEventBacklogMetrics=new int[11],restartOrdinaryPadReleaseContinuityMetrics=new int[10],restartStaggeredPadExpiryResumeMetrics=new int[11],restartStationaryLookActionsMetrics=new int[7],restartOrthogonalPadSwitchMetrics=new int[8],restartIndependentActionReleaseMetrics=new int[8],restartInterleavedFreshPadReportsMetrics=new int[7],restartHeldPadRefreshMetrics=new int[8],restartIndependentLookRecenterMetrics=new int[8],restartAnalogActionThresholdMetrics=new int[8],restartAxisBoundaryMetrics=new int[8],restartLookRangeMetrics=new int[8],restartSameMillisecondMetrics=new int[8],restartQueuedPadMetrics=new int[9],restartMotionAgeSplitMetrics=new int[9],restartPollLimitMetrics=new int[9],restartControlSourceSwitchMetrics=new int[8],restartSchedulerGuestMetrics=new int[7],restartSchedulerObjectiveMetrics=new int[7],restartSchedulerSkipMetrics=new int[10],restartSchedulerHostObjectiveMetrics=new int[12],restartSchedulerHostNpcMetrics=new int[11],restartSchedulerObjectSuffixMetrics=new int[10],restartSchedulerAfterEventsMetrics=new int[10],restartSchedulerDisplayMetrics=new int[7],restartSchedulerMotionNextMetrics=new int[10],restartSchedulerMotionDisplayMetrics=new int[5],restartSchedulerSwitchNextMetrics=new int[10],restartSchedulerSwitchDisplayMetrics=new int[6],restartSchedulerGapNextMetrics=new int[10],restartSchedulerGapDisplayMetrics=new int[8],restartSchedulerResumeNextMetrics=new int[10],restartSchedulerResumeDisplayMetrics=new int[7],restartSchedulerNpcRolloverMetrics=new int[10],restartSchedulerDeadlineMetrics=new int[10],restartSchedulerRequalificationMetrics=new int[10];
        int hostObjectiveCaptures=0,hostObjectiveRecords=0;
        int hostNpcCaptures=0,hostNpcRecords=0;
        int hostPoseRows=0,hostPoseReads=0,hostPoseChecks=0,hostFrameChecks=0;
        int hostViews=0,hostBodyRows=0;
        int hostClipRows=0,guestClipRows=0,hostWalkRows=0,guestWalkRows=0;
        int hostSampleRows=0,guestSampleRows=0,midRows=0,endpointRows=0,hiddenSamples=0;
        int independentPoseFrames=0,fullyIdlePoseFrames=0,independentHostRows=0,independentGuestRows=0;
        int queuedPublications=0,regularTakes=0,gapTakes=0,blockedTakes=0,replacedFrames=0;
        int nativeOffers=0,nativeOfferRows=0;
        int sourceCaptures=0,sourceQuiet=0,sourceCached=0,sourceNeutral=0,sourceEmpty=0;
        final int[] offsets={0,5,10,21,30,35,40,45,111,123,125};
        for(int count=2;count<=4;count++){
            final int mask=(1<<count)-1,remote=mask&~1,rest=remote&~2;
            final byte[] session=ByteBuffer.allocate(16).putInt(301+count)
                .putInt(72).putInt(83).putInt(94).array();
            final RoomStoryWire.Ticket ticket=new RoomStoryWire.Ticket(
                session,2300+count,43,0,1,2310+count,mask);
            final int[] incoming={2,0,rest,0,2,2,0,rest,0,0,2};
            final int[] fresh={2,2,remote,rest,remote,remote,2,remote,rest,0,2};
            final int[] cleared={0,0,0,2,0,0,rest,0,2,rest,0};
            final List<RoomWire.Player> players=new ArrayList<>();
            for(int id=1;id<=count;id++)
                players.add(new RoomWire.Player(id==1?1:id*3+1,"Sparse"+id));
            final int[] sequence=new int[5];
            final long[] lastCapture=new long[5];
            final int[][] lastCommand=new int[5][7];
            final int[][] expected=new int[5][9];
            final int[] totalX=new int[5],totalY=new int[5],connectedFrames=new int[5];
            final Object queueMonitor=new Object();
            final List<FixtureWorldQueue> regularQueues=new ArrayList<>();
            for(int self=2;self<=count;self++)
                regularQueues.add(new FixtureWorldQueue(queueMonitor));
            final FixtureWorldQueue gapQueue=new FixtureWorldQueue(queueMonitor);
            int[] lastBeforeGap=null;
            long lastBeforeGapAt=0;
            int[] currentNpcs=null;
            final long[] objectiveClock={1000000L};
            final RoomObjectiveChunks.Assembler[] objectiveReaders=
                new RoomObjectiveChunks.Assembler[5];
            final RoomObjectiveChunks.Assembler[] delayedReaders=
                new RoomObjectiveChunks.Assembler[5];
            for(int self=2;self<=count;self++){
                objectiveReaders[self]=new RoomObjectiveChunks.Assembler(ticket,
                    objectiveIds(),()->objectiveClock[0]);
                delayedReaders[self]=new RoomObjectiveChunks.Assembler(ticket,
                    objectiveIds(),()->objectiveClock[0]);
            }
            RoomObjectiveChunks.EncodedSnapshot pendingObjective=null;
            for(int p=0;p<offsets.length;p++){
                final int selected=incoming[p],n=Integer.bitCount(selected);
                final int[] envelope=new int[13+9*n];
                final int[] prefix={170+count,ticket.mission,ticket.stage,
                    (int)ticket.rosterRevision,0,(int)ticket.token,mask,
                    301+count,72,83,94,ticket.sceneEpoch,n};
                System.arraycopy(prefix,0,envelope,0,13);
                int at=13;
                final long hostAt=600000L+1000L*count+offsets[p];
                for(int peer=2;peer<=count;peer++){
                    final boolean offered=(selected&(1<<(peer-1)))!=0;
                    final boolean moving=p!=4&&p!=7;
                    final int x=moving?100*peer:0,y=-x,yaw=moving?700*peer:0;
                    final int rx=moving?800*peer:0,ry=moving?-700*peer:0;
                    final boolean fire=p==0||p==2,jump=p==5||p==10;
                    // Independent physical pad fixture, not a host row.
                    final int axis=moving?new int[]{0,0,6554,9831,13108}[peer]:0;
                    final int[] raw=offered?new int[]{axis,-axis,rx,ry,jump?255:0,fire?255:0}:null;
                    final long readAt=800000L+10000L*count+1000L*peer+offsets[p];
                    final int[] capture=captureSparseGuestPad(count,peer,p,raw,readAt);
                    if(offered){
                        ++sequence[peer];lastCapture[peer]=readAt-1;
                        lastCommand[peer]=new int[]{x,y,rx,ry,fire?1:0,jump?1:0,peer&1};
                        ++sourceCaptures;
                        if(!moving&&!fire&&!jump)++sourceNeutral;
                    }else{
                        ++sourceQuiet;
                        if(lastCapture[peer]==0)++sourceEmpty;else ++sourceCached;
                    }
                    check(capture!=null&&capture.length==10&&capture[0]==(offered?1:0)&&
                        capture[1]==sequence[peer]&&
                        capture[2]==(lastCapture[peer]==0?-1:(int)(readAt-lastCapture[peer])),
                        "Independent sparse native capture serial and age");
                    for(int k=0;k<7;k++)
                        check(capture[3+k]==lastCommand[peer][k],"Exact current port-zero report");
                    if(!offered)continue;
                    final int seq=sequence[peer];
                    final RoomHumanInputWire.Input value=RoomHumanInputWire.parse(
                        RoomWire.decode(RoomHumanInputWire.encode(ticket,seq,capture[3],capture[4],
                            yaw,capture[5],capture[6],capture[7]!=0,capture[8]!=0)));
                    check(value.matches(ticket)&&value.sequence==seq,"Sparse scoped input");
                    final int remaining=RoomTls.remainingInputFreshMs(
                        hostAt-(p==0?230:0),hostAt);
                    check(remaining==(p==0?20:250),"Sparse receipt budget");
                    final int[] row={peer,value.sequence,value.moveX,value.moveY,value.yaw,
                        (value.fire?1:0)|(value.jump?2:0),value.lookX,value.lookY,remaining};
                    System.arraycopy(row,0,envelope,at,9);at+=9;
                    expected[peer]=new int[]{peer,seq,ticket.sceneEpoch,x,y,yaw,
                        (fire?1:0)|(jump?2:0),rx,ry};
                    ++rows;
                }
                check(at==envelope.length,"Complete sparse envelope");
                final int[] view=pollSparseInputs(count,p,envelope,
                    400000L+1000L*count+offsets[p]);
                check(view!=null&&view.length==43+40*(count-1)+(count-1)*(4+6*count)&&view[0]==1&&
                    view[1]==(p==0?1:0)&&view[2]==selected&&view[3]==cleared[p]&&
                    view[4]==fresh[p]&&view[5]==ticket.sceneEpoch&&view[6]==mask,
                    "Sparse native control changes at room "+count+" poll "+p);
                int readAt=7;
                for(int peer=2;peer<=count;peer++){
                    if((fresh[p]&(1<<(peer-1)))==0)expected[peer]=new int[9];
                    for(int value:expected[peer])
                        check(view[readAt++]==value,"Sparse independent current control row");
                }
                check(view[readAt++]==6+p&&view[readAt++]==remote,
                    "Exact scheduled original frame and reserved ports");
                final int[] previousX=totalX.clone(),previousY=totalY.clone();
                int moved=0;
                for(int peer=2;peer<=count;peer++){
                    final boolean present=(fresh[p]&(1<<(peer-1)))!=0;
                    final int[] row=expected[peer];
                    final int lx=expectedPadAxis(row[3]),ly=expectedPadAxis(row[4]);
                    totalX[peer]+=lx;totalY[peer]+=ly;
                    if(lx!=0||ly!=0)moved|=1<<(peer-1);
                    if(present){++connectedFrames[peer];++connected;}
                    ++visits;
                    final int[] pad={present?1:0,present?peer-1:0,row[1],lx,ly,row[7],row[8],
                        (row[6]&2)!=0?255:0,(row[6]&1)!=0?255:0,row[5],row[2],
                        p+1,totalX[peer],totalY[peer],connectedFrames[peer]};
                    for(int value:pad)
                        check(view[readAt++]==value,"Sparse scheduler port and fixture accumulator");
                }
                // Read native post-update source rows, not a second Java
                // simulation. Verify all members even without fresh input.
                final int projectionLength=4+6*count,projectionStart=readAt;
                final List<RoomWorldSnapshotWire.Avatar> avatars=new ArrayList<>();
                for(int id=1;id<=count;id++){
                    final int start=projectionStart+4+6*(id-1);
                    avatars.add(new RoomWorldSnapshotWire.Avatar(view[start],view[start+1],
                        view[start+2],view[start+3],view[start+4],view[start+5]));
                }
                final int tick=p+1;
                final boolean independentPoseChange=tick==4||tick==10;
                if(independentPoseChange){
                    check(selected==0,"Independent source change without incoming controls");
                    ++independentPoseFrames;
                    if(tick==10){
                        check(fresh[p]==0&&view[4]==0,"Independent pose change without fresh controls");
                        ++fullyIdlePoseFrames;
                    }
                    // Every participant's source height changes; yaw and
                    // status may change independently as well. Includes P1.
                    moved|=mask;
                }
                final boolean npcRefresh=tick==1||tick==5||tick==9;
                if(npcRefresh){
                    currentNpcs=npcFixture(count,ticket,tick==1?1:tick==5?2:3);
                    ++hostNpcCaptures;hostNpcRecords+=currentNpcs[2];
                }
                check(currentNpcs!=null,"Selected independent NPC frame");
                // Objective records have an independent synthetic source,
                // serial and delivery cadence; no pad/NPC-derived progress.
                objectiveClock[0]=1000000L+1000000L*offsets[p];
                if(tick==1||tick==5||tick==9){
                    final int serial=tick==1?1:tick==5?2:3;
                    // Only records captured through the native committed
                    // host gate may enter the actual Java assembler path.
                    final byte[] captured=captureSparseHostObjectives(count,tick,serial);
                    check(captured!=null&&captured.length==36+27*16,
                        "Native committed host objective capture");
                    final ByteBuffer source=ByteBuffer.wrap(captured);
                    final byte[] capturedSession=new byte[16];
                    source.get(capturedSession);
                    final RoomStoryWire.Ticket capturedTicket=new RoomStoryWire.Ticket(
                        capturedSession,source.getLong(),source.getInt()&0xffffffffL,
                        source.get()&255,source.getShort()&65535,source.getInt(),source.get()&255);
                    check(capturedTicket.same(ticket),"Independent host capture ticket");
                    final byte[] records=new byte[source.remaining()];
                    source.get(records);
                    check(java.util.Arrays.equals(records,objectiveRecords(serial)),
                        "Independent native host capture oracle");
                    pendingObjective=RoomObjectiveChunks.encode(capturedTicket,serial,records);
                    check(pendingObjective.partCount()==2,"Two-part objective fixture");
                    ++hostObjectiveCaptures;hostObjectiveRecords+=records.length/16;
                }
                // The staged offer's accepted scope/tick/stamp now
                // supplies the Java world publication. The independently
                // bound 128-bit session remains Java's fixture premise;
                // the native room64 is not promoted to a TLS session.
                final int offerAt=view.length-12;
                final int[] offerHeader={tick,6+p,901+count,43,
                    7000000+1000*count+10*tick,301+count,2300+count,
                    ticket.mission,ticket.stage,ticket.sceneEpoch,mask,tick};
                for(int i=0;i<offerHeader.length;i++)
                    check(view[offerAt+i]==offerHeader[i],"Accepted native publication provenance");
                final int wireTick=view[offerAt];
                final long sourceNs=1000000L*view[offerAt+4];
                final int hostReceiptIndex=projectionStart+(count-1)*projectionLength+4+6;
                check(view[hostReceiptIndex]==view[offerAt+4],
                    "Host display and accepted offer retain same capture stamp");
                ++nativeOffers;nativeOfferRows+=avatars.size();
                final byte[] wire=RoomWorldSnapshotWire.encode(
                    RoomWorldSnapshotWire.create(ticket,wireTick,avatars));
                final RoomTls.HostWorldPublication publication=
                    new RoomTls.HostWorldPublication(wire,sourceNs);
                check(publication.freshAt(sourceNs+2000000L),
                    "Original source age includes fixture encoding cost");
                for(FixtureWorldQueue queue:regularQueues)
                    check(queue.offer(publication)==null,"Independent normal queue slot");
                final RoomTls.HostWorldPublication previous=gapQueue.offer(publication);
                check((previous!=null)==(tick>=5&&tick<=9),
                    "Only undelivered gap frames are superseded");
                if(previous!=null){
                    final RoomWorldSnapshotWire.Snapshot superseded=
                        RoomWorldSnapshotWire.parse(RoomWire.decode(previous.frame));
                    check(superseded.matches(ticket)&&superseded.tick==tick-1,
                        "Superseded exact prior complete frame");
                    ++replacedFrames;
                }
                ++queuedPublications;
                // One writer selection opportunity per fixture tick.
                // Real control priority, not a manually skipped JNI call.
                final boolean blocked=tick>=4&&tick<=8;
                RoomTls.HostWorldPublication gapSelected=null;
                if(blocked){
                    final byte[] heartbeat=RoomWire.pulse(RoomWire.PONG,tick);
                    check(RoomTls.offerHostHeartbeat(queueMonitor,gapQueue.control,heartbeat),
                        "Valid pending host control");
                    check(gapQueue.take()==null&&gapQueue.latest.get()==publication,
                        "Pending control does not consume latest world");
                    final byte[] selectedControl=gapQueue.control.poll();
                    check(selectedControl==heartbeat&&
                        RoomWire.parsePulse(RoomWire.decode(selectedControl))==tick,
                        "Consume valid control without consuming world");
                    ++blockedTakes;
                }else{
                    gapSelected=gapQueue.take();
                    check(gapSelected==publication&&gapQueue.latest.get()==null&&
                        gapSelected.freshAt(sourceNs+40000000L),
                        "Gap writer selects only latest publication with original age");
                    ++gapTakes;
                }
                final int[] objectFrame=objectWords(count,ticket,tick,objectMetrics);
                for(int self=2;self<=count;self++){
                    final FixtureWorldQueue queue=regularQueues.get(self-2);
                    final RoomTls.HostWorldPublication selectedWorld=queue.take();
                    check(selectedWorld==publication&&queue.latest.get()==null&&
                        selectedWorld.freshAt(sourceNs+1000000L*(10+self)),
                        "Independent normal world selection retains source stamp");
                    ++regularTakes;
                    final RoomWorldSnapshotWire.Snapshot snapshot=RoomWorldSnapshotWire.parse(
                        RoomWire.decode(selectedWorld.frame));
                    check(snapshot.matches(ticket)&&snapshot.tick==tick&&snapshot.avatars.size()==count,
                        "Queued post-update Java wire round trip");
                    final RoomWire.State state=RoomWire.parseState(RoomWire.decode(
                        RoomWire.state(RoomWire.ROSTER,session,new byte[16],players.get(self-1).id,
                            ticket.rosterRevision,"Sparse",players)));
                    final int[] packed=RoomGuestHostWorldSource.pack(ticket,snapshot,state);
                    check(packed.length==projectionLength&&packed[0]==ticket.sceneEpoch&&
                        packed[1]==tick&&packed[2]==self&&packed[3]==count,
                        "Compact guest perspective");
                    for(int word:packed)
                        check(view[readAt++]==word,"Exact native and Java sparse world projection");
                    for(int id=1;id<=count;id++){
                        final int start=4+6*(id-1);
                        final int[] pose={id,id==1?77:totalX[id],id==1?-88:totalY[id],
                            sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                        for(int k=0;k<pose.length;k++)
                            check(packed[start+k]==pose[k],"Independent current fixture world row");
                    }
                    final int[] guestEnvelope=new int[packed.length+9];
                    final int[] scope={5000+10*count+self,(int)ticket.rosterRevision,
                        0,(int)ticket.token,ticket.mission,ticket.stage,self,mask};
                    System.arraycopy(scope,0,guestEnvelope,0,8);
                    System.arraycopy(packed,0,guestEnvelope,8,packed.length);
                    guestEnvelope[guestEnvelope.length-1]=60+10*self;
                    final long guestAt=900000L+10000L*count+1000L*self+offsets[p];
                    final RoomObjectiveChunks.Assembler objectives=objectiveReaders[self];
                    final boolean objectiveComplete=tick==1||tick==6||tick==10;
                    if(tick==1||tick==5||tick==9){
                        check(pendingObjective!=null&&
                            objectives.accept(ticket,pendingObjective.body(0))==
                                RoomObjectiveChunks.Result.PENDING,"First objective part");
                    }
                    if(objectiveComplete){
                        check(pendingObjective!=null&&
                            objectives.accept(ticket,pendingObjective.body(1))==
                                RoomObjectiveChunks.Result.COMPLETE,"Complete objective part");
                    }
                    final int objectiveSequence=tick<6?1:tick<10?2:3;
                    final RoomObjectiveChunks.Snapshot selectedObjective=objectives.latest(ticket);
                    check(selectedObjective!=null&&selectedObjective.ticket.same(ticket)&&
                        selectedObjective.sequence==objectiveSequence&&
                        java.util.Arrays.equals(selectedObjective.records(),
                            objectiveRecords(objectiveSequence)),"Last complete objective selection");
                    if(tick==5||tick==9)++pendingViews;
                    // Independent receiver did not receive the first valid
                    // objective publication. It gets complete later snapshots
                    // while canonical human and NPC delivery never stops.
                    final RoomObjectiveChunks.Assembler delayed=delayedReaders[self];
                    if(tick==5||tick==9)
                        check(delayed.accept(ticket,pendingObjective.body(0))==
                            RoomObjectiveChunks.Result.PENDING,"Delayed objective pending");
                    if(tick==6||tick==10)
                        check(delayed.accept(ticket,pendingObjective.body(1))==
                            RoomObjectiveChunks.Result.COMPLETE,"Delayed objective complete");
                    if(tick==11)delayed.abort(); // independent local source withdrawal
                    final RoomObjectiveChunks.Snapshot independent=delayed.latest(ticket);
                    final int independentExpected=tick<6||tick==11?0:tick<10?2:3;
                    check((independent!=null)==(independentExpected!=0),
                        "Current independently selected objective availability");
                    if(independent!=null)
                        check(independent.sequence==independentExpected&&independent.ticket.same(ticket)&&
                            java.util.Arrays.equals(independent.records(),objectiveRecords(independentExpected)),
                            "Exact complete independent objective selection");
                    final int[] received=consumeSparseGuestWorld(count,self,tick,guestEnvelope,
                        npcRefresh?currentNpcs:null,
                        objectiveComplete?objectiveEnvelope(selectedObjective):null,
                        objectiveComplete?selectedObjective.sequence:0,
                        independent==null?null:objectiveEnvelope(independent),
                        independent==null?0:independent.sequence,guestAt);
                    if(npcRefresh)++npcTransfers;
                    if(objectiveComplete)++objectiveTransfers;
                    final boolean shown=tick>=3;
                    final int others=mask&~(1<<(self-1));
                    check(received!=null&&received.length==47+6*(count-1)*(shown?3:1)+
                        (shown?6*currentNpcs[2]+270:0)&&
                        received[0]==ticket.sceneEpoch&&received[1]==tick&&received[2]==self&&
                        received[3]==count-1,"Guest scoped value inbox");
                    int atRow=4;
                    for(int id=1;id<=count;id++){
                        if(id==self)continue;
                        final int start=4+6*(id-1);
                        for(int k=0;k<6;k++)
                            check(received[atRow++]==packed[start+k],"Guest excludes only self");
                        ++remoteRows;
                    }
                    // Existing display consumer must not retire or reassign
                    // a body when its source player's controller is absent.
                    final int[] changes={shown?others:0,tick==3?others:0,0,
                        tick>3?moved&others:0,tick<=3?1:0,shown?tick:0};
                    for(int value:changes)
                        check(received[atRow++]==value,"Sparse guest body reconciliation");
                    if(shown){
                        for(int id=1;id<=count;id++){
                            if(id==self)continue;
                            final int start=4+6*(id-1);
                            for(int k=0;k<6;k++)
                                check(received[atRow++]==packed[start+k],"Current detached body row");
                            ++bodyRows;
                            if(independentPoseChange)++independentGuestRows;
                        }
                        ++displayViews;
                    }
                    check(received[atRow++]==(shown?currentNpcs[1]:0)&&
                        received[atRow++]==(shown?currentNpcs[2]:0),"Independent battle NPC tick and count");
                    if(shown){
                        for(int k=3;k<currentNpcs.length;k++)
                            check(received[atRow++]==currentNpcs[k],"Exact current detached battle NPC row");
                        ++npcViews;npcRows+=currentNpcs[2];
                    }
                    check(received[atRow++]==(shown?objectiveSequence:0)&&
                        received[atRow++]==(shown?27:0),"Current complete objective serial and count");
                    if(shown){
                        final ByteBuffer expectedObjective=ByteBuffer.wrap(
                            objectiveRecords(objectiveSequence)).order(java.nio.ByteOrder.LITTLE_ENDIAN);
                        for(int i=0;i<27;i++){
                            for(int k=0;k<8;k++)
                                check(received[atRow++]==(expectedObjective.get()&255),
                                    "Independent objective descriptor");
                            check(received[atRow++]==expectedObjective.getInt()&&
                                received[atRow++]==expectedObjective.getInt(),
                                "Exact current detached objective value");
                            ++objectiveRows;
                        }
                        ++objectiveViews;
                    }
                    // Current clip decisions from the same native gated
                    // display, including zero before guest coherence.
                    for(int id=1;id<=4;id++){
                        final int clip=received[atRow++];
                        check(clip==expectedSparseClip(count,self,id,tick),
                            "Guest source-based clip count="+count+" self="+self+
                            " id="+id+" tick="+tick+" clip="+clip);
                        if(clip!=0)++guestClipRows;
                        if(clip==2)++guestWalkRows;
                    }
                    atRow=verifySparseSample(received,atRow,count,self,tick,
                        guestAt,p==0?0:guestAt-offsets[p]+offsets[p-1],
                        previousX,previousY,totalX,totalY);
                    if(shown){
                        guestSampleRows+=count-1;
                        if(tick==3||tick==11)endpointRows+=count-1;
                        else midRows+=count-1;
                    }else ++hiddenSamples;
                    final boolean independentShown=shown&&independentExpected!=0;
                    final int[] splitHeader={shown?1:0,shown?1:0,independentShown?1:0,
                        shown?tick:0,shown?currentNpcs[1]:0,shown?count-1:0,
                        shown?currentNpcs[2]:0,independentShown?27:0};
                    for(int value:splitHeader)
                        check(received[atRow++]==value,"Independent battle and objective presentation");
                    if(shown){
                        ++splitBattleViews;
                        if(independentShown)++splitObjectiveViews;
                        else ++splitMissingViews;
                        if(tick==11)++splitRevokedViews;
                    }
                    atRow=inspectAppearance(received,atRow,count,self,1,tick,independentShown,appearanceMetrics);
                    check(atRow==received.length,"Complete detached guest display");
                    inspectObjectValues(count,self,ticket,tick,objectFrame,guestAt,objectMetrics);
                    // Separate P2 receive history consumes the actual
                    // selected queue frame; a control-priority turn leaves
                    // its latest value pending. Normal streams continue.
                    if(self==2){
                        if(tick==3){lastBeforeGap=packed.clone();lastBeforeGapAt=guestAt;}
                        if(tick==9){
                            check(lastBeforeGapAt>0,"Retained original guest receipt");
                            gapDisplayRows+=checkIntermittent(count,3,lastBeforeGap,lastBeforeGapAt,
                                intermittentGuestWorld(count,0,null,lastBeforeGapAt+80));
                            gapDisplayRows+=checkIntermittent(count,4,null,0,
                                intermittentGuestWorld(count,0,null,lastBeforeGapAt+81));
                            ++gapHidden;
                            intermittentPolls+=2;
                        }
                        if(gapSelected!=null){
                            final RoomWorldSnapshotWire.Snapshot gapSnapshot=
                                RoomWorldSnapshotWire.parse(RoomWire.decode(gapSelected.frame));
                            check(gapSnapshot.matches(ticket)&&gapSnapshot.tick==tick,
                                "Selected gap frame carries exact committed scope and tick");
                            final int[] gapPacked=RoomGuestHostWorldSource.pack(ticket,gapSnapshot,state);
                            check(java.util.Arrays.equals(gapPacked,packed),
                                "Latest selected gap frame equals independent normal perspective");
                            final int[] gapEnvelope=guestEnvelope.clone();
                            System.arraycopy(gapPacked,0,gapEnvelope,8,gapPacked.length);
                            final int step=tick<=3?tick-1:tick-4;
                            gapDisplayRows+=checkIntermittent(count,step,gapPacked,guestAt,
                                intermittentGuestWorld(count,gapSnapshot.tick,gapEnvelope,guestAt));
                            if(step!=2&&step!=7)++gapHidden;
                            ++intermittentSamples;
                            if(tick==11){++recoveries;++gapExpiredHistory;}
                        }else check(blocked,"Only control priority interrupts gap delivery");
                    }else if(tick>=4&&tick<=8){
                        check(shown,"Other guest remains current through P2 gap");
                        ++continuingOtherViews;
                    }
                    ++guestViews;
                }
                // Metrics come from the exact native readback that
                // produced the compared Java and guest values.
                final int actorRows=view[readAt++],actorReads=view[readAt++],
                    actorChecks=view[readAt++],frameChecks=view[readAt++];
                check(actorRows==count&&actorReads==2*count&&actorChecks==10*count&&
                    frameChecks==4,"Complete native actor-frame readback evidence");
                hostPoseRows+=actorRows;hostPoseReads+=actorReads;
                hostPoseChecks+=actorChecks;hostFrameChecks+=frameChecks;
                // Host uses the same complete actor frame but independently
                // pinned local appearance. Compare every host body with
                // the canonical guest projection and independent oracle.
                final int[] hostHeader={remote,tick==1?remote:0,0,
                    tick==1?0:(moved&remote),tick==1?1:0,tick,
                    7000000+1000*count+10*tick,4000+count};
                for(int value:hostHeader)
                    check(view[readAt++]==value,"Current reciprocal host display");
                for(int id=2;id<=count;id++){
                    final int start=projectionStart+4+6*(id-1);
                    final int[] pose={id,totalX[id],totalY[id],
                        sourceHeight(id,tick),sourceYaw(id,tick),sourceFlags(id,tick)};
                    for(int k=0;k<pose.length;k++){
                        final int value=view[readAt++];
                        check(value==pose[k]&&value==view[start+k],
                            "Host body equals same frame guest source and oracle");
                    }
                    final int[] appearance={33-id,6,731+count,101*id};
                    for(int value:appearance)
                        check(view[readAt++]==value,"Independent pinned host appearance");
                    ++hostBodyRows;
                    if(independentPoseChange)++independentHostRows;
                }
                for(int id=1;id<=4;id++){
                    final int clip=view[readAt++];
                    check(clip==expectedSparseClip(count,1,id,tick),
                        "Host source-based clip count="+count+" id="+id+
                        " tick="+tick+" clip="+clip);
                    if(clip!=0)++hostClipRows;
                    if(clip==2)++hostWalkRows;
                }
                final long hostReceipt=7000000L+1000L*count+10L*tick;
                readAt=verifySparseSample(view,readAt,count,1,tick,hostReceipt,
                    hostReceipt-10,previousX,previousY,totalX,totalY);
                hostSampleRows+=count-1;
                if(tick==1||tick==11)endpointRows+=count-1;
                else midRows+=count-1;
                ++hostViews;
                check(readAt==offerAt,"Complete scheduler, readback and offer boundary");
                readAt+=offerHeader.length;
                check(readAt==view.length,"Complete scheduler and world readback");
                ++worldFrames;
                ++polls;if(n==0)++idle;
            }
            check(gapQueue.latest.get()==null&&gapQueue.control.isEmpty(),
                "Gap slot drained on recovery");
            for(FixtureWorldQueue queue:regularQueues)
                check(queue.latest.get()==null&&queue.control.isEmpty(),"Normal slots drained");
            sparseSuccessor(count,ticket,players,objectiveReaders,successorMetrics,successorNpcMetrics,objectMetrics,appearanceMetrics,successorInputMetrics,successorSchedulerMetrics,successorDeliveryMetrics,successorHostAppearanceMetrics,successorPrimaryMotionMetrics,successorAbortMetrics,successorHandshakeMetrics,restartMetrics,restartWorldMetrics,restartBattleMetrics,restartObjectiveMetrics,restartObjectMetrics,restartPartMetrics,restartSecondPartMetrics,restartUpdateMetrics,restartRecoveryMetrics,restartResumedMetrics,restartGapAppearanceMetrics,restartGapProgressMetrics,restartNpcOnlyMetrics,restartNpcApplyMetrics,restartNpcRecoveryMetrics,restartCanonicalObjectMetrics,restartMixedObjectMetrics,restartNpcRebindMetrics,restartObjectGapMetrics,restartObjectSourceAdvanceMetrics,restartFullNpcPoolMetrics,restartObjectRingMetrics,restartEmptyNpcObjectsMetrics,restartLateProgressMetrics,restartLateMotionMetrics,restartNpcGapMetrics,restartPreviousPoseExpiryMetrics,restartTurnInPlaceMetrics,restartSameReceiptMetrics,restartIndividualMotionMetrics,restartNpcAssemblyMetrics,restartNpcConvergenceMetrics,restartObjectiveConvergenceMetrics,restartCrossSourceOrderMetrics,restartPendingProgressEventsMetrics,restartObjectiveStateOnlyMetrics,restartNpcHealthOnlyMetrics,restartStationaryHumanRefreshMetrics,restartHumanFlagsOnlyMetrics,restartNpcPositionOnlyMetrics,restartStationaryNpcRefreshMetrics,restartObjectiveCounterOnlyMetrics,restartPendingProgressHumanMetrics,restartPendingProgressNpcMetrics,restartOverlappingAssembliesMetrics,restartTripleSourceOverlapMetrics,restartPendingDualWorldEventsMetrics,restartNpcMembershipEventSuffixMetrics,restartHostTurnEventSuffixMetrics,restartObjectiveCompletionEventBacklogMetrics,restartFullNpcCompletionEventBacklogMetrics,restartSimultaneousGuestMotionEventBacklogMetrics,restartOrdinaryPadReleaseContinuityMetrics,restartStaggeredPadExpiryResumeMetrics,restartStationaryLookActionsMetrics,restartOrthogonalPadSwitchMetrics,restartIndependentActionReleaseMetrics,restartInterleavedFreshPadReportsMetrics,restartHeldPadRefreshMetrics,restartIndependentLookRecenterMetrics,restartAnalogActionThresholdMetrics,restartAxisBoundaryMetrics,restartLookRangeMetrics,restartSameMillisecondMetrics,restartQueuedPadMetrics,restartMotionAgeSplitMetrics,restartPollLimitMetrics,restartControlSourceSwitchMetrics,restartSchedulerGuestMetrics,restartSchedulerObjectiveMetrics,restartSchedulerSkipMetrics,restartSchedulerHostObjectiveMetrics,restartSchedulerHostNpcMetrics,restartSchedulerObjectSuffixMetrics,restartSchedulerAfterEventsMetrics,restartSchedulerDisplayMetrics,restartSchedulerMotionNextMetrics,restartSchedulerMotionDisplayMetrics,restartSchedulerSwitchNextMetrics,restartSchedulerSwitchDisplayMetrics,restartSchedulerGapNextMetrics,restartSchedulerGapDisplayMetrics,restartSchedulerResumeNextMetrics,restartSchedulerResumeDisplayMetrics,restartSchedulerNpcRolloverMetrics,restartSchedulerDeadlineMetrics,restartSchedulerRequalificationMetrics);
        }
        check(java.util.Arrays.equals(restartSchedulerMotionNextMetrics,new int[]{6,3,9,20,6,6,0,14,162,192})&&
            java.util.Arrays.equals(restartSchedulerMotionDisplayMetrics,new int[]{24,56,10,6,6}),
            "Two genuine scheduler motion observations and independent stationary axes select each remote clip");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_MOTION_CLIPS_JVM_JNI_PASS"+
            " captures="+restartSchedulerMotionNextMetrics[0]+" publications="+restartSchedulerMotionNextMetrics[1]+
            " samples="+restartSchedulerMotionDisplayMetrics[0]+" bodyRows="+restartSchedulerMotionDisplayMetrics[1]+
            " walking="+restartSchedulerMotionDisplayMetrics[2]+" quiet="+restartSchedulerMotionDisplayMetrics[3]+
            " yOnlyIdle="+restartSchedulerMotionDisplayMetrics[4]+" objectiveRows="+restartSchedulerMotionNextMetrics[8]+
            " npcRows="+restartSchedulerMotionNextMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerSwitchNextMetrics,new int[]{12,6,18,40,12,12,0,28,324,384})&&
            java.util.Arrays.equals(restartSchedulerSwitchDisplayMetrics,new int[]{12,28,10,0,3,3}),
            "Independent stop and start after exactly two fresh scheduler observations");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_CLIP_SWITCH_JVM_JNI_PASS"+
            " captures="+restartSchedulerSwitchNextMetrics[0]+" publications="+restartSchedulerSwitchNextMetrics[1]+
            " samples="+restartSchedulerSwitchDisplayMetrics[0]+" bodyRows="+restartSchedulerSwitchDisplayMetrics[1]+
            " walking="+restartSchedulerSwitchDisplayMetrics[2]+" started="+restartSchedulerSwitchDisplayMetrics[4]+
            " stopped="+restartSchedulerSwitchDisplayMetrics[5]+" objectiveRows="+restartSchedulerSwitchNextMetrics[8]+
            " npcRows="+restartSchedulerSwitchNextMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerGapNextMetrics,new int[]{6,3,9,20,6,6,0,14,162,192})&&
            java.util.Arrays.equals(restartSchedulerGapDisplayMetrics,new int[]{24,6,6,6,6,28,14,14}),
            "Exact receive budget hide, quiet repeat and scheduler-backed full recovery");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_MOTION_GAP_JVM_JNI_PASS"+
            " captures="+restartSchedulerGapNextMetrics[0]+" publications="+restartSchedulerGapNextMetrics[1]+
            " samples="+restartSchedulerGapDisplayMetrics[0]+" boundary="+restartSchedulerGapDisplayMetrics[1]+
            " hidden="+restartSchedulerGapDisplayMetrics[2]+" quiet="+restartSchedulerGapDisplayMetrics[3]+
            " recovered="+restartSchedulerGapDisplayMetrics[4]+" bodyRows="+restartSchedulerGapDisplayMetrics[5]+
            " retired="+restartSchedulerGapDisplayMetrics[6]+" added="+restartSchedulerGapDisplayMetrics[7]+
            " objectiveRows="+restartSchedulerGapNextMetrics[8]+" npcRows="+restartSchedulerGapNextMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerResumeNextMetrics,new int[]{12,6,18,40,12,12,12,28,324,384})&&
            java.util.Arrays.equals(restartSchedulerResumeDisplayMetrics,new int[]{18,6,6,6,42,6,14}),
            "Host continuity and independent guest two-sample resumption");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_MOTION_RESUME_JVM_JNI_PASS"+
            " captures="+restartSchedulerResumeNextMetrics[0]+" publications="+restartSchedulerResumeNextMetrics[1]+
            " hostClips="+restartSchedulerResumeNextMetrics[6]+" samples="+restartSchedulerResumeDisplayMetrics[0]+
            " first="+restartSchedulerResumeDisplayMetrics[1]+" repeated="+restartSchedulerResumeDisplayMetrics[2]+
            " second="+restartSchedulerResumeDisplayMetrics[3]+" bodyRows="+restartSchedulerResumeDisplayMetrics[4]+
            " walking="+restartSchedulerResumeDisplayMetrics[5]+" duplicateIdle="+restartSchedulerResumeDisplayMetrics[6]+
            " objectiveRows="+restartSchedulerResumeNextMetrics[8]+" npcRows="+restartSchedulerResumeNextMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerNpcRolloverMetrics,new int[]{30,27,3,6,192,62,729,864,8,8}),
            "Independent NPC receipt rollover while human scheduler source stays fresh");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_NPC_ROLLOVER_JVM_JNI_PASS"+
            " polls="+restartSchedulerNpcRolloverMetrics[0]+" visible="+restartSchedulerNpcRolloverMetrics[1]+
            " hidden="+restartSchedulerNpcRolloverMetrics[2]+" completed="+restartSchedulerNpcRolloverMetrics[3]+
            " writes="+restartSchedulerNpcRolloverMetrics[4]+" bodyRows="+restartSchedulerNpcRolloverMetrics[5]+
            " objectiveRows="+restartSchedulerNpcRolloverMetrics[6]+" npcRows="+restartSchedulerNpcRolloverMetrics[7]+
            " retired="+restartSchedulerNpcRolloverMetrics[8]+" added="+restartSchedulerNpcRolloverMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerDeadlineMetrics,new int[]{18,6,6,6,14,14,3,3,162,192}),
            "Exact final-clock expiry in both detached presentation lanes");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_PRESENTATION_DEADLINE_JVM_JNI_PASS"+
            " polls="+restartSchedulerDeadlineMetrics[0]+" visible="+restartSchedulerDeadlineMetrics[1]+
            " expired="+restartSchedulerDeadlineMetrics[2]+" repeated="+restartSchedulerDeadlineMetrics[3]+
            " bodyRows="+restartSchedulerDeadlineMetrics[4]+" retired="+restartSchedulerDeadlineMetrics[5]+
            " unifiedLate="+restartSchedulerDeadlineMetrics[6]+" splitLate="+restartSchedulerDeadlineMetrics[7]+
            " objectiveRows="+restartSchedulerDeadlineMetrics[8]+" npcRows="+restartSchedulerDeadlineMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerRequalificationMetrics,new int[]{18,9,27,60,18,6,18,14,162,192}),
            "Three distinct actual scheduler publications requalify each committed guest");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_REQUALIFICATION_JVM_JNI_PASS"+
            " captures="+restartSchedulerRequalificationMetrics[0]+" publications="+restartSchedulerRequalificationMetrics[1]+
            " observations="+restartSchedulerRequalificationMetrics[4]+" repeated="+restartSchedulerRequalificationMetrics[4]+
            " hidden="+(restartSchedulerRequalificationMetrics[4]-restartSchedulerRequalificationMetrics[5])+
            " recovered="+restartSchedulerRequalificationMetrics[5]+" hostClips="+restartSchedulerRequalificationMetrics[6]+
            " bodyRows="+restartSchedulerRequalificationMetrics[7]+" objectiveRows="+restartSchedulerRequalificationMetrics[8]+
            " npcRows="+restartSchedulerRequalificationMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerDisplayMetrics,new int[]{24,12,12,6,6,56,28}),
            "Actual scheduler endpoints interpolate only within both retained receiver budgets");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_DISPLAY_SAMPLE_JVM_JNI_PASS"+
            " samples="+restartSchedulerDisplayMetrics[0]+" interpolated="+restartSchedulerDisplayMetrics[1]+
            " endpoints="+restartSchedulerDisplayMetrics[2]+" boundary="+restartSchedulerDisplayMetrics[3]+
            " fallback="+restartSchedulerDisplayMetrics[4]+" bodyRows="+restartSchedulerDisplayMetrics[5]+
            " midpointRows="+restartSchedulerDisplayMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerAfterEventsMetrics,new int[]{6,3,9,20,6,6,0,14,162,192}),
            "Normal scheduler publication continues after captured NPC/objective and event application");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_AFTER_EVENTS_JVM_JNI_PASS"+
            " captures="+restartSchedulerAfterEventsMetrics[0]+" publications="+restartSchedulerAfterEventsMetrics[1]+
            " hostRows="+restartSchedulerAfterEventsMetrics[2]+" wireRows="+restartSchedulerAfterEventsMetrics[3]+
            " receptions="+restartSchedulerAfterEventsMetrics[4]+" stable="+restartSchedulerAfterEventsMetrics[5]+
            " bodyRows="+restartSchedulerAfterEventsMetrics[7]+" objectiveRows="+restartSchedulerAfterEventsMetrics[8]+
            " npcRows="+restartSchedulerAfterEventsMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerObjectSuffixMetrics,new int[]{30,30,3,6,6,18,42,486,576,30}),
            "Independent valid ordinary event suffix and stable captured NPC/objective sources");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_OBJECT_SUFFIX_JVM_JNI_PASS"+
            " delivered="+restartSchedulerObjectSuffixMetrics[0]+" applied="+restartSchedulerObjectSuffixMetrics[1]+
            " pending="+restartSchedulerObjectSuffixMetrics[2]+" converged="+restartSchedulerObjectSuffixMetrics[3]+
            " quiet="+restartSchedulerObjectSuffixMetrics[4]+" presentations="+restartSchedulerObjectSuffixMetrics[5]+
            " bodyRows="+restartSchedulerObjectSuffixMetrics[6]+" objectiveRows="+restartSchedulerObjectSuffixMetrics[7]+
            " npcRows="+restartSchedulerObjectSuffixMetrics[8]+" readbacks="+restartSchedulerObjectSuffixMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerHostNpcMetrics,new int[]{3,96,6,6,6,18,42,486,576,24,192}),
            "Complete captured NPC assembly, application and independent presentation");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_HOST_NPC_FANOUT_JVM_JNI_PASS"+
            " captures="+restartSchedulerHostNpcMetrics[0]+" capturedRows="+restartSchedulerHostNpcMetrics[1]+
            " pending="+restartSchedulerHostNpcMetrics[2]+" completed="+restartSchedulerHostNpcMetrics[3]+
            " quiet="+restartSchedulerHostNpcMetrics[4]+" presentations="+restartSchedulerHostNpcMetrics[5]+
            " bodyRows="+restartSchedulerHostNpcMetrics[6]+" objectiveRows="+restartSchedulerHostNpcMetrics[7]+
            " npcRows="+restartSchedulerHostNpcMetrics[8]+" changedReads="+restartSchedulerHostNpcMetrics[9]+
            " appliedRows="+restartSchedulerHostNpcMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerHostObjectiveMetrics,new int[]{3,81,6,6,3,3,12,28,324,18,384,6}),
            "Host captured objective values independently complete across scheduler-backed recipients");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_HOST_OBJECTIVE_FANOUT_JVM_JNI_PASS"+
            " captures="+restartSchedulerHostObjectiveMetrics[0]+
            " capturedRows="+restartSchedulerHostObjectiveMetrics[1]+
            " fragmentsPending="+restartSchedulerHostObjectiveMetrics[2]+
            " completed="+restartSchedulerHostObjectiveMetrics[3]+
            " held="+restartSchedulerHostObjectiveMetrics[4]+
            " stable="+restartSchedulerHostObjectiveMetrics[5]+
            " presentations="+restartSchedulerHostObjectiveMetrics[6]+
            " bodyRows="+restartSchedulerHostObjectiveMetrics[7]+
            " objectiveRows="+restartSchedulerHostObjectiveMetrics[8]+
            " changedReads="+restartSchedulerHostObjectiveMetrics[9]+
            " npcRows="+restartSchedulerHostObjectiveMetrics[10]+
            " transitions="+restartSchedulerHostObjectiveMetrics[11]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerSkipMetrics,new int[]{12,6,18,40,3,9,3,28,324,384}),
            "A single skipped actual scheduler publication does not renew that recipient or delay others");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_RECEIVER_SKIP_JVM_JNI_PASS"+
            " captures="+restartSchedulerSkipMetrics[0]+
            " publications="+restartSchedulerSkipMetrics[1]+
            " hostRows="+restartSchedulerSkipMetrics[2]+
            " wireRows="+restartSchedulerSkipMetrics[3]+
            " held="+restartSchedulerSkipMetrics[4]+
            " delivered="+restartSchedulerSkipMetrics[5]+
            " recovered="+restartSchedulerSkipMetrics[6]+
            " bodyRows="+restartSchedulerSkipMetrics[7]+
            " objectiveRows="+restartSchedulerSkipMetrics[8]+
            " npcRows="+restartSchedulerSkipMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerObjectiveMetrics,new int[]{6,6,12,28,324,12,384}),
            "Complete objective progress with unchanged scheduler world and NPC sources");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_OBJECTIVE_COMPLETION_JVM_JNI_PASS"+
            " pending="+restartSchedulerObjectiveMetrics[0]+
            " completed="+restartSchedulerObjectiveMetrics[1]+
            " presentations="+restartSchedulerObjectiveMetrics[2]+
            " bodyRows="+restartSchedulerObjectiveMetrics[3]+
            " objectiveRows="+restartSchedulerObjectiveMetrics[4]+
            " changed="+restartSchedulerObjectiveMetrics[5]+
            " npcRows="+restartSchedulerObjectiveMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartSchedulerGuestMetrics,new int[]{12,12,28,28,12,384,12}),
            "Scheduler source reaches every actual guest inbox with self exclusion and stable NPCs");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SCHEDULER_GUEST_READBACK_JVM_JNI_PASS"+
            " receptions="+restartSchedulerGuestMetrics[0]+
            " selfExcluded="+restartSchedulerGuestMetrics[1]+
            " allyRows="+restartSchedulerGuestMetrics[2]+
            " bodyRows="+restartSchedulerGuestMetrics[3]+
            " hostRows="+restartSchedulerGuestMetrics[4]+
            " npcRows="+restartSchedulerGuestMetrics[5]+
            " objectiveViews="+restartSchedulerGuestMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartControlSourceSwitchMetrics,new int[]{12,9,6,3,6,40,18,12}),"Independent local control source switch while committed");
        System.out.println("ORIGINAL_COMMITTED_RESTART_CONTROL_SOURCE_SWITCH_JVM_JNI_PASS"+
            " captures="+restartControlSourceSwitchMetrics[0]+
            " switches="+restartControlSourceSwitchMetrics[1]+
            " held="+restartControlSourceSwitchMetrics[2]+
            " neutral="+restartControlSourceSwitchMetrics[3]+
            " publications="+restartControlSourceSwitchMetrics[4]+
            " wireRows="+restartControlSourceSwitchMetrics[5]+
            " hostRows="+restartControlSourceSwitchMetrics[6]+
            " objectiveViews="+restartControlSourceSwitchMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartPollLimitMetrics,new int[]{24,9,3,3,4,18,120,54,36}),"Independent poll-count expiry with valid scoped replies and resume");
        System.out.println("ORIGINAL_COMMITTED_RESTART_POLL_LIMIT_JVM_JNI_PASS"+
            " captures="+restartPollLimitMetrics[0]+
            " retained="+restartPollLimitMetrics[1]+
            " cleared="+restartPollLimitMetrics[2]+
            " resumed="+restartPollLimitMetrics[3]+
            " idleReplies="+restartPollLimitMetrics[4]+
            " publications="+restartPollLimitMetrics[5]+
            " wireRows="+restartPollLimitMetrics[6]+
            " hostRows="+restartPollLimitMetrics[7]+
            " objectiveViews="+restartPollLimitMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartMotionAgeSplitMetrics,new int[]{12,3,9,6,6,6,40,18,12}),"Independent queued input and eye expiry with resumed input");
        System.out.println("ORIGINAL_COMMITTED_RESTART_MOTION_AGE_SPLIT_JVM_JNI_PASS"+
            " captures="+restartMotionAgeSplitMetrics[0]+
            " expiredPads="+restartMotionAgeSplitMetrics[1]+
            " eligiblePads="+restartMotionAgeSplitMetrics[2]+
            " eligibleEyes="+restartMotionAgeSplitMetrics[3]+
            " expiredEyes="+restartMotionAgeSplitMetrics[4]+
            " publications="+restartMotionAgeSplitMetrics[5]+
            " wireRows="+restartMotionAgeSplitMetrics[6]+
            " hostRows="+restartMotionAgeSplitMetrics[7]+
            " objectiveViews="+restartMotionAgeSplitMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartQueuedPadMetrics,new int[]{24,12,12,18,6,6,40,18,12}),"Queued input selection with independent pending eye and sequence gaps");
        System.out.println("ORIGINAL_COMMITTED_RESTART_QUEUED_PAD_JVM_JNI_PASS"+
            " captures="+restartQueuedPadMetrics[0]+
            " superseded="+restartQueuedPadMetrics[1]+
            " selected="+restartQueuedPadMetrics[2]+
            " eyeSelections="+restartQueuedPadMetrics[3]+
            " inputFirst="+restartQueuedPadMetrics[4]+
            " publications="+restartQueuedPadMetrics[5]+
            " wireRows="+restartQueuedPadMetrics[6]+
            " hostRows="+restartQueuedPadMetrics[7]+
            " objectiveViews="+restartQueuedPadMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartSameMillisecondMetrics,new int[]{24,12,9,12,6,40,18,12}),"Only latest equal-clock pad report is published");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SAME_MILLISECOND_PAD_JVM_JNI_PASS"+
            " captures="+restartSameMillisecondMetrics[0]+
            " selected="+restartSameMillisecondMetrics[1]+
            " actionReleases="+restartSameMillisecondMetrics[2]+
            " portRows="+restartSameMillisecondMetrics[3]+
            " publications="+restartSameMillisecondMetrics[4]+
            " wireRows="+restartSameMillisecondMetrics[5]+
            " hostRows="+restartSameMillisecondMetrics[6]+
            " objectiveViews="+restartSameMillisecondMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartLookRangeMetrics,new int[]{18,6,6,6,9,60,27,18}),"Independent signed look range and yaw metadata coverage");
        System.out.println("ORIGINAL_COMMITTED_RESTART_LOOK_RANGE_JVM_JNI_PASS"+
            " captures="+restartLookRangeMetrics[0]+
            " oneCount="+restartLookRangeMetrics[1]+
            " positiveXLimit="+restartLookRangeMetrics[2]+
            " negativeXLimit="+restartLookRangeMetrics[3]+
            " publications="+restartLookRangeMetrics[4]+
            " wireRows="+restartLookRangeMetrics[5]+
            " hostRows="+restartLookRangeMetrics[6]+
            " objectiveViews="+restartLookRangeMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartAxisBoundaryMetrics,new int[]{18,6,6,6,9,60,27,18}),"Independent signed axis boundary coverage");
        System.out.println("ORIGINAL_COMMITTED_RESTART_AXIS_BOUNDARY_JVM_JNI_PASS"+
            " captures="+restartAxisBoundaryMetrics[0]+
            " deadZone="+restartAxisBoundaryMetrics[1]+
            " firstBin="+restartAxisBoundaryMetrics[2]+
            " fullScale="+restartAxisBoundaryMetrics[3]+
            " publications="+restartAxisBoundaryMetrics[4]+
            " wireRows="+restartAxisBoundaryMetrics[5]+
            " hostRows="+restartAxisBoundaryMetrics[6]+
            " objectiveViews="+restartAxisBoundaryMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartAnalogActionThresholdMetrics,new int[]{18,4,10,4,9,60,27,18}),"Independent analog action threshold while moving");
        System.out.println("ORIGINAL_COMMITTED_RESTART_ANALOG_ACTION_THRESHOLD_JVM_JNI_PASS"+
            " captures="+restartAnalogActionThresholdMetrics[0]+
            " bothActions="+restartAnalogActionThresholdMetrics[1]+
            " singleAction="+restartAnalogActionThresholdMetrics[2]+
            " noActions="+restartAnalogActionThresholdMetrics[3]+
            " publications="+restartAnalogActionThresholdMetrics[4]+
            " wireRows="+restartAnalogActionThresholdMetrics[5]+
            " hostRows="+restartAnalogActionThresholdMetrics[6]+
            " objectiveViews="+restartAnalogActionThresholdMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartIndependentLookRecenterMetrics,new int[]{12,5,5,2,6,40,18,12}),"Independent recenter with continuing movement and actions");
        System.out.println("ORIGINAL_COMMITTED_RESTART_INDEPENDENT_LOOK_RECENTER_JVM_JNI_PASS"+
            " captures="+restartIndependentLookRecenterMetrics[0]+
            " singleLookAxis="+restartIndependentLookRecenterMetrics[1]+
            " centeredLook="+restartIndependentLookRecenterMetrics[2]+
            " bothLookAxes="+restartIndependentLookRecenterMetrics[3]+
            " publications="+restartIndependentLookRecenterMetrics[4]+
            " wireRows="+restartIndependentLookRecenterMetrics[5]+
            " hostRows="+restartIndependentLookRecenterMetrics[6]+
            " objectiveViews="+restartIndependentLookRecenterMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartHeldPadRefreshMetrics,new int[]{6,6,3,6,40,18,12,6}),"Independent renewal of identical held controls");
        System.out.println("ORIGINAL_COMMITTED_RESTART_HELD_PAD_REFRESH_JVM_JNI_PASS"+
            " captures="+restartHeldPadRefreshMetrics[0]+
            " retained="+restartHeldPadRefreshMetrics[1]+
            " quiet="+restartHeldPadRefreshMetrics[2]+
            " publications="+restartHeldPadRefreshMetrics[3]+
            " wireRows="+restartHeldPadRefreshMetrics[4]+
            " hostRows="+restartHeldPadRefreshMetrics[5]+
            " objectiveViews="+restartHeldPadRefreshMetrics[6]+
            " deadlineChecks="+restartHeldPadRefreshMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartInterleavedFreshPadReportsMetrics,new int[]{5,13,4,9,60,27,18}),"Interleaved fresh input without renewal of retained peer reports");
        System.out.println("ORIGINAL_COMMITTED_RESTART_INTERLEAVED_FRESH_PAD_REPORTS_JVM_JNI_PASS"+
            " captures="+restartInterleavedFreshPadReportsMetrics[0]+
            " retained="+restartInterleavedFreshPadReportsMetrics[1]+
            " quiet="+restartInterleavedFreshPadReportsMetrics[2]+
            " publications="+restartInterleavedFreshPadReportsMetrics[3]+
            " wireRows="+restartInterleavedFreshPadReportsMetrics[4]+
            " hostRows="+restartInterleavedFreshPadReportsMetrics[5]+
            " objectiveViews="+restartInterleavedFreshPadReportsMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartIndependentActionReleaseMetrics,new int[]{18,7,10,1,9,60,27,18}),"Independent action release with continuing movement and look");
        System.out.println("ORIGINAL_COMMITTED_RESTART_INDEPENDENT_ACTION_RELEASE_JVM_JNI_PASS"+
            " captures="+restartIndependentActionReleaseMetrics[0]+
            " bothActions="+restartIndependentActionReleaseMetrics[1]+
            " singleAction="+restartIndependentActionReleaseMetrics[2]+
            " noActions="+restartIndependentActionReleaseMetrics[3]+
            " publications="+restartIndependentActionReleaseMetrics[4]+
            " wireRows="+restartIndependentActionReleaseMetrics[5]+
            " hostRows="+restartIndependentActionReleaseMetrics[6]+
            " objectiveViews="+restartIndependentActionReleaseMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartOrthogonalPadSwitchMetrics,new int[]{12,5,5,2,6,40,18,12}),"Independent orthogonal axis release and held controls");
        System.out.println("ORIGINAL_COMMITTED_RESTART_ORTHOGONAL_PAD_SWITCH_JVM_JNI_PASS"+
            " captures="+restartOrthogonalPadSwitchMetrics[0]+
            " xOnlyPorts="+restartOrthogonalPadSwitchMetrics[1]+
            " yOnlyPorts="+restartOrthogonalPadSwitchMetrics[2]+
            " stationaryPorts="+restartOrthogonalPadSwitchMetrics[3]+
            " publications="+restartOrthogonalPadSwitchMetrics[4]+
            " wireRows="+restartOrthogonalPadSwitchMetrics[5]+
            " hostRows="+restartOrthogonalPadSwitchMetrics[6]+
            " objectiveViews="+restartOrthogonalPadSwitchMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartStationaryLookActionsMetrics,new int[]{12,6,6,6,40,18,12}),"Independent stationary look and action controls");
        System.out.println("ORIGINAL_COMMITTED_RESTART_STATIONARY_LOOK_ACTIONS_JVM_JNI_PASS"+
            " captures="+restartStationaryLookActionsMetrics[0]+
            " lookOnlyPorts="+restartStationaryLookActionsMetrics[1]+
            " actionPorts="+restartStationaryLookActionsMetrics[2]+
            " publications="+restartStationaryLookActionsMetrics[3]+
            " wireRows="+restartStationaryLookActionsMetrics[4]+
            " stationaryRows="+restartStationaryLookActionsMetrics[5]+
            " objectiveViews="+restartStationaryLookActionsMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartStaggeredPadExpiryResumeMetrics,new int[]{9,3,3,6,12,3,3,9,60,27,3}),"Independent input deadlines and next-sequence resume");
        System.out.println("ORIGINAL_COMMITTED_RESTART_STAGGERED_PAD_EXPIRY_RESUME_JVM_JNI_PASS"+
            " captures="+restartStaggeredPadExpiryResumeMetrics[0]+
            " expired="+restartStaggeredPadExpiryResumeMetrics[1]+
            " resumed="+restartStaggeredPadExpiryResumeMetrics[2]+
            " retained="+restartStaggeredPadExpiryResumeMetrics[3]+
            " activePorts="+restartStaggeredPadExpiryResumeMetrics[4]+
            " neutralPorts="+restartStaggeredPadExpiryResumeMetrics[5]+
            " absentPorts="+restartStaggeredPadExpiryResumeMetrics[6]+
            " publications="+restartStaggeredPadExpiryResumeMetrics[7]+
            " wireRows="+restartStaggeredPadExpiryResumeMetrics[8]+
            " hostRows="+restartStaggeredPadExpiryResumeMetrics[9]+
            " deadlineChecks="+restartStaggeredPadExpiryResumeMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartOrdinaryPadReleaseContinuityMetrics,new int[]{6,12,7,5,3,2,18,9,60,27}),"Ordinary independent pad release and continuing remote motion");
        System.out.println("ORIGINAL_COMMITTED_RESTART_ORDINARY_PAD_RELEASE_CONTINUITY_JVM_JNI_PASS"+
            " idleClears="+restartOrdinaryPadReleaseContinuityMetrics[0]+
            " captures="+restartOrdinaryPadReleaseContinuityMetrics[1]+
            " activeRows="+restartOrdinaryPadReleaseContinuityMetrics[2]+
            " neutralRows="+restartOrdinaryPadReleaseContinuityMetrics[3]+
            " released="+restartOrdinaryPadReleaseContinuityMetrics[4]+
            " continuing="+restartOrdinaryPadReleaseContinuityMetrics[5]+
            " ports="+restartOrdinaryPadReleaseContinuityMetrics[6]+
            " publications="+restartOrdinaryPadReleaseContinuityMetrics[7]+
            " wireRows="+restartOrdinaryPadReleaseContinuityMetrics[8]+
            " hostRows="+restartOrdinaryPadReleaseContinuityMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSimultaneousGuestMotionEventBacklogMetrics,new int[]{54,54,6,5,6,768,6,56,648,768,24}),"Independent guest motion before event backlog drains");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SIMULTANEOUS_GUEST_MOTION_EVENT_BACKLOG_JVM_JNI_PASS"+
            " transfers="+restartSimultaneousGuestMotionEventBacklogMetrics[0]+
            " readbacks="+restartSimultaneousGuestMotionEventBacklogMetrics[1]+
            " humanUpdates="+restartSimultaneousGuestMotionEventBacklogMetrics[2]+
            " selfSuppressed="+restartSimultaneousGuestMotionEventBacklogMetrics[3]+
            " remoteMoved="+restartSimultaneousGuestMotionEventBacklogMetrics[4]+
            " npcStable="+restartSimultaneousGuestMotionEventBacklogMetrics[5]+
            " quiet="+restartSimultaneousGuestMotionEventBacklogMetrics[6]+
            " bodyRows="+restartSimultaneousGuestMotionEventBacklogMetrics[7]+
            " objectiveRows="+restartSimultaneousGuestMotionEventBacklogMetrics[8]+
            " npcRows="+restartSimultaneousGuestMotionEventBacklogMetrics[9]+
            " stable="+restartSimultaneousGuestMotionEventBacklogMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartFullNpcCompletionEventBacklogMetrics,new int[]{54,54,6,6,192,6,56,648,594,24,576}),"Full NPC source before event backlog drains");
        System.out.println("ORIGINAL_COMMITTED_RESTART_FULL_NPC_COMPLETION_EVENT_BACKLOG_JVM_JNI_PASS"+
            " transfers="+restartFullNpcCompletionEventBacklogMetrics[0]+
            " readbacks="+restartFullNpcCompletionEventBacklogMetrics[1]+
            " npcPending="+restartFullNpcCompletionEventBacklogMetrics[2]+
            " completedWithBacklog="+restartFullNpcCompletionEventBacklogMetrics[3]+
            " npcWrites="+restartFullNpcCompletionEventBacklogMetrics[4]+
            " quiet="+restartFullNpcCompletionEventBacklogMetrics[5]+
            " bodyRows="+restartFullNpcCompletionEventBacklogMetrics[6]+
            " objectiveRows="+restartFullNpcCompletionEventBacklogMetrics[7]+
            " npcRows="+restartFullNpcCompletionEventBacklogMetrics[8]+
            " stable="+restartFullNpcCompletionEventBacklogMetrics[9]+
            " unchanged="+restartFullNpcCompletionEventBacklogMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartObjectiveCompletionEventBacklogMetrics,new int[]{54,54,6,6,768,6,56,648,72,24}),"Complete objective source before event backlog drains");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECTIVE_COMPLETION_EVENT_BACKLOG_JVM_JNI_PASS"+
            " transfers="+restartObjectiveCompletionEventBacklogMetrics[0]+
            " readbacks="+restartObjectiveCompletionEventBacklogMetrics[1]+
            " pendingProgress="+restartObjectiveCompletionEventBacklogMetrics[2]+
            " completedWithBacklog="+restartObjectiveCompletionEventBacklogMetrics[3]+
            " npcStable="+restartObjectiveCompletionEventBacklogMetrics[4]+
            " quiet="+restartObjectiveCompletionEventBacklogMetrics[5]+
            " bodyRows="+restartObjectiveCompletionEventBacklogMetrics[6]+
            " objectiveRows="+restartObjectiveCompletionEventBacklogMetrics[7]+
            " npcRows="+restartObjectiveCompletionEventBacklogMetrics[8]+
            " stable="+restartObjectiveCompletionEventBacklogMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartHostTurnEventSuffixMetrics,new int[]{30,30,6,6,576,6,42,486,54,18}),"Host turn-only publication before ordinary event suffix");
        System.out.println("ORIGINAL_COMMITTED_RESTART_HOST_TURN_EVENT_SUFFIX_JVM_JNI_PASS"+
            " transfers="+restartHostTurnEventSuffixMetrics[0]+
            " readbacks="+restartHostTurnEventSuffixMetrics[1]+
            " humanUpdates="+restartHostTurnEventSuffixMetrics[2]+
            " remoteTurns="+restartHostTurnEventSuffixMetrics[3]+
            " npcStable="+restartHostTurnEventSuffixMetrics[4]+
            " quiet="+restartHostTurnEventSuffixMetrics[5]+
            " bodyRows="+restartHostTurnEventSuffixMetrics[6]+
            " objectiveRows="+restartHostTurnEventSuffixMetrics[7]+
            " npcRows="+restartHostTurnEventSuffixMetrics[8]+
            " stable="+restartHostTurnEventSuffixMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartNpcMembershipEventSuffixMetrics,new int[]{30,30,6,18,174,6,42,486,186,18}),"Nonempty membership replacement before event suffix");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_MEMBERSHIP_EVENT_SUFFIX_JVM_JNI_PASS"+
            " transfers="+restartNpcMembershipEventSuffixMetrics[0]+
            " readbacks="+restartNpcMembershipEventSuffixMetrics[1]+
            " membershipChanges="+restartNpcMembershipEventSuffixMetrics[2]+
            " npcWrites="+restartNpcMembershipEventSuffixMetrics[3]+
            " excludedStable="+restartNpcMembershipEventSuffixMetrics[4]+
            " quiet="+restartNpcMembershipEventSuffixMetrics[5]+
            " bodyRows="+restartNpcMembershipEventSuffixMetrics[6]+
            " objectiveRows="+restartNpcMembershipEventSuffixMetrics[7]+
            " npcRows="+restartNpcMembershipEventSuffixMetrics[8]+
            " stable="+restartNpcMembershipEventSuffixMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartPendingDualWorldEventsMetrics,new int[]{6,6,30,30,6,6,6,98,1134,1050,150,42}),"Ordinary event FIFO during two pending world sources");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PENDING_DUAL_WORLD_EVENTS_JVM_JNI_PASS"+
            " npcPending="+restartPendingDualWorldEventsMetrics[0]+
            " objectivePending="+restartPendingDualWorldEventsMetrics[1]+
            " transfers="+restartPendingDualWorldEventsMetrics[2]+
            " readbacks="+restartPendingDualWorldEventsMetrics[3]+
            " objectiveComplete="+restartPendingDualWorldEventsMetrics[4]+
            " npcComplete="+restartPendingDualWorldEventsMetrics[5]+
            " quiet="+restartPendingDualWorldEventsMetrics[6]+
            " bodyRows="+restartPendingDualWorldEventsMetrics[7]+
            " objectiveRows="+restartPendingDualWorldEventsMetrics[8]+
            " npcRows="+restartPendingDualWorldEventsMetrics[9]+
            " npcWrites="+restartPendingDualWorldEventsMetrics[10]+
            " stable="+restartPendingDualWorldEventsMetrics[11]+" fixture only");
        check(java.util.Arrays.equals(restartTripleSourceOverlapMetrics,new int[]{6,6,6,3,3,6,6,6,84,972,900,150,36}),
            "Independent human motion during two pending multipart sources");
        System.out.println("ORIGINAL_COMMITTED_RESTART_TRIPLE_SOURCE_OVERLAP_JVM_JNI_PASS npcPending="+
            restartTripleSourceOverlapMetrics[0]+" objectivePending="+restartTripleSourceOverlapMetrics[1]+
            " human="+restartTripleSourceOverlapMetrics[2]+" selfSuppressed="+restartTripleSourceOverlapMetrics[3]+
            " remoteMoved="+restartTripleSourceOverlapMetrics[4]+" npcComplete="+restartTripleSourceOverlapMetrics[5]+
            " objectiveComplete="+restartTripleSourceOverlapMetrics[6]+" quiet="+restartTripleSourceOverlapMetrics[7]+
            " bodyRows="+restartTripleSourceOverlapMetrics[8]+" objectiveRows="+restartTripleSourceOverlapMetrics[9]+
            " npcRows="+restartTripleSourceOverlapMetrics[10]+" writes="+restartTripleSourceOverlapMetrics[11]+
            " stable="+restartTripleSourceOverlapMetrics[12]+" fixture only");
        check(java.util.Arrays.equals(restartOverlappingAssembliesMetrics,new int[]{6,6,6,6,6,70,810,354,150,30}),
            "Independent overlapping multipart NPC and objective assembly");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OVERLAPPING_ASSEMBLIES_JVM_JNI_PASS npcPending="+
            restartOverlappingAssembliesMetrics[0]+" objectivePending="+restartOverlappingAssembliesMetrics[1]+
            " objectiveComplete="+restartOverlappingAssembliesMetrics[2]+" npcComplete="+restartOverlappingAssembliesMetrics[3]+
            " quiet="+restartOverlappingAssembliesMetrics[4]+" bodyRows="+restartOverlappingAssembliesMetrics[5]+
            " objectiveRows="+restartOverlappingAssembliesMetrics[6]+" npcRows="+restartOverlappingAssembliesMetrics[7]+
            " writes="+restartOverlappingAssembliesMetrics[8]+" stable="+restartOverlappingAssembliesMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartPendingProgressNpcMetrics,new int[]{6,6,6,6,56,648,72,24,18}),
            "Complete independent NPC application during pending progress");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PENDING_PROGRESS_NPC_JVM_JNI_PASS pending="+
            restartPendingProgressNpcMetrics[0]+" npc="+restartPendingProgressNpcMetrics[1]+
            " completed="+restartPendingProgressNpcMetrics[2]+" quiet="+restartPendingProgressNpcMetrics[3]+
            " bodyRows="+restartPendingProgressNpcMetrics[4]+" objectiveRows="+restartPendingProgressNpcMetrics[5]+
            " npcRows="+restartPendingProgressNpcMetrics[6]+" stable="+restartPendingProgressNpcMetrics[7]+
            " writes="+restartPendingProgressNpcMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartPendingProgressHumanMetrics,new int[]{6,6,6,6,56,648,72,24}),
            "Complete independent human publication during pending progress");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PENDING_PROGRESS_HUMAN_JVM_JNI_PASS pending="+
            restartPendingProgressHumanMetrics[0]+" human="+restartPendingProgressHumanMetrics[1]+
            " completed="+restartPendingProgressHumanMetrics[2]+" quiet="+restartPendingProgressHumanMetrics[3]+
            " bodyRows="+restartPendingProgressHumanMetrics[4]+" objectiveRows="+restartPendingProgressHumanMetrics[5]+
            " npcRows="+restartPendingProgressHumanMetrics[6]+" stable="+restartPendingProgressHumanMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartObjectiveCounterOnlyMetrics,new int[]{12,12,12,6,70,810,90,30}),
            "Complete sparse counter-only objective transitions");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECTIVE_COUNTER_ONLY_JVM_JNI_PASS pending="+
            restartObjectiveCounterOnlyMetrics[0]+" completed="+restartObjectiveCounterOnlyMetrics[1]+
            " transitions="+restartObjectiveCounterOnlyMetrics[2]+" quiet="+restartObjectiveCounterOnlyMetrics[3]+
            " bodyRows="+restartObjectiveCounterOnlyMetrics[4]+" objectiveRows="+restartObjectiveCounterOnlyMetrics[5]+
            " npcRows="+restartObjectiveCounterOnlyMetrics[6]+" stable="+restartObjectiveCounterOnlyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartStationaryNpcRefreshMetrics,new int[]{12,36,36,6,42,486,54,18}),
            "Complete new stationary NPC receipts and quiet polls");
        System.out.println("ORIGINAL_COMMITTED_RESTART_STATIONARY_NPC_REFRESH_JVM_JNI_PASS refreshes="+
            restartStationaryNpcRefreshMetrics[0]+" unchanged="+restartStationaryNpcRefreshMetrics[1]+
            " writes="+restartStationaryNpcRefreshMetrics[2]+" quiet="+restartStationaryNpcRefreshMetrics[3]+
            " bodyRows="+restartStationaryNpcRefreshMetrics[4]+" objectiveRows="+restartStationaryNpcRefreshMetrics[5]+
            " npcRows="+restartStationaryNpcRefreshMetrics[6]+" stable="+restartStationaryNpcRefreshMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartNpcPositionOnlyMetrics,new int[]{12,12,36,6,42,486,54,18}),
            "Complete single-live-NPC coordinate-only updates");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_POSITION_ONLY_JVM_JNI_PASS publications="+
            restartNpcPositionOnlyMetrics[0]+" transitions="+restartNpcPositionOnlyMetrics[1]+
            " writes="+restartNpcPositionOnlyMetrics[2]+" quiet="+restartNpcPositionOnlyMetrics[3]+
            " bodyRows="+restartNpcPositionOnlyMetrics[4]+" objectiveRows="+restartNpcPositionOnlyMetrics[5]+
            " npcRows="+restartNpcPositionOnlyMetrics[6]+" stable="+restartNpcPositionOnlyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartHumanFlagsOnlyMetrics,new int[]{18,33,23,6,56,648,72,24}),
            "Complete flags-only human transitions without reassignment");
        System.out.println("ORIGINAL_COMMITTED_RESTART_HUMAN_FLAGS_ONLY_JVM_JNI_PASS publications="+
            restartHumanFlagsOnlyMetrics[0]+" changed="+restartHumanFlagsOnlyMetrics[1]+
            " unchanged="+restartHumanFlagsOnlyMetrics[2]+" quiet="+restartHumanFlagsOnlyMetrics[3]+
            " bodyRows="+restartHumanFlagsOnlyMetrics[4]+" objectiveRows="+restartHumanFlagsOnlyMetrics[5]+
            " npcRows="+restartHumanFlagsOnlyMetrics[6]+" stable="+restartHumanFlagsOnlyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartStationaryHumanRefreshMetrics,new int[]{12,18,18,70,810,90,30}),
            "Complete new stationary human receipts without motion");
        System.out.println("ORIGINAL_COMMITTED_RESTART_STATIONARY_HUMAN_REFRESH_JVM_JNI_PASS refreshes="+
            restartStationaryHumanRefreshMetrics[0]+" quiet="+restartStationaryHumanRefreshMetrics[1]+
            " pastPreviousDeadline="+restartStationaryHumanRefreshMetrics[2]+
            " bodyRows="+restartStationaryHumanRefreshMetrics[3]+" objectiveRows="+restartStationaryHumanRefreshMetrics[4]+
            " npcRows="+restartStationaryHumanRefreshMetrics[5]+" stable="+restartStationaryHumanRefreshMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartNpcHealthOnlyMetrics,new int[]{12,24,36,6,42,486,54,18}),
            "Complete independently published NPC health-only transitions");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_HEALTH_ONLY_JVM_JNI_PASS publications="+
            restartNpcHealthOnlyMetrics[0]+" transitions="+restartNpcHealthOnlyMetrics[1]+
            " writes="+restartNpcHealthOnlyMetrics[2]+" quiet="+restartNpcHealthOnlyMetrics[3]+
            " bodyRows="+restartNpcHealthOnlyMetrics[4]+" objectiveRows="+restartNpcHealthOnlyMetrics[5]+
            " npcRows="+restartNpcHealthOnlyMetrics[6]+" stable="+restartNpcHealthOnlyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartObjectiveStateOnlyMetrics,new int[]{12,12,114,6,70,810,90,30}),
            "Complete independently published objective state-only transitions");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECTIVE_STATE_ONLY_JVM_JNI_PASS pending="+
            restartObjectiveStateOnlyMetrics[0]+" completed="+restartObjectiveStateOnlyMetrics[1]+
            " transitions="+restartObjectiveStateOnlyMetrics[2]+" quiet="+restartObjectiveStateOnlyMetrics[3]+
            " bodyRows="+restartObjectiveStateOnlyMetrics[4]+" objectiveRows="+restartObjectiveStateOnlyMetrics[5]+
            " npcRows="+restartObjectiveStateOnlyMetrics[6]+" stable="+restartObjectiveStateOnlyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartPendingProgressEventsMetrics,new int[]{6,30,30,6,6,56,648,72,24}),
            "Complete independent ordinary events during pending progress");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PENDING_PROGRESS_EVENTS_JVM_JNI_PASS pending="+
            restartPendingProgressEventsMetrics[0]+" transfers="+restartPendingProgressEventsMetrics[1]+
            " readbacks="+restartPendingProgressEventsMetrics[2]+" completed="+restartPendingProgressEventsMetrics[3]+
            " quiet="+restartPendingProgressEventsMetrics[4]+" bodyRows="+restartPendingProgressEventsMetrics[5]+
            " objectiveRows="+restartPendingProgressEventsMetrics[6]+" npcRows="+restartPendingProgressEventsMetrics[7]+
            " stable="+restartPendingProgressEventsMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartCrossSourceOrderMetrics,new int[]{3,3,6,6,42,486,123,18,18}),
            "Complete independently ordered source coverage");
        System.out.println("ORIGINAL_COMMITTED_RESTART_CROSS_SOURCE_ORDER_JVM_JNI_PASS humanFirst="+
            restartCrossSourceOrderMetrics[0]+" npcFirst="+restartCrossSourceOrderMetrics[1]+
            " converged="+restartCrossSourceOrderMetrics[2]+" quiet="+restartCrossSourceOrderMetrics[3]+
            " bodyRows="+restartCrossSourceOrderMetrics[4]+" objectiveRows="+restartCrossSourceOrderMetrics[5]+
            " npcRows="+restartCrossSourceOrderMetrics[6]+" writes="+restartCrossSourceOrderMetrics[7]+
            " stable="+restartCrossSourceOrderMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartObjectiveConvergenceMetrics,new int[]{12,3,3,6,6,70,810,780,30}),
            "Complete objective convergence across detached perspectives");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECTIVE_CONVERGENCE_JVM_JNI_PASS pending="+
            restartObjectiveConvergenceMetrics[0]+" early="+restartObjectiveConvergenceMetrics[1]+
            " missed="+restartObjectiveConvergenceMetrics[2]+" converged="+restartObjectiveConvergenceMetrics[3]+
            " quiet="+restartObjectiveConvergenceMetrics[4]+" bodyRows="+restartObjectiveConvergenceMetrics[5]+
            " objectiveRows="+restartObjectiveConvergenceMetrics[6]+" npcRows="+restartObjectiveConvergenceMetrics[7]+
            " stable="+restartObjectiveConvergenceMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartNpcConvergenceMetrics,new int[]{12,3,3,6,6,6,84,972,669,270,36}),
            "Independent readers converge after an unsent tail, without partial application or replay");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_CONVERGENCE_JVM_JNI_PASS pending="+
            restartNpcConvergenceMetrics[0]+" early="+restartNpcConvergenceMetrics[1]+" missed="+restartNpcConvergenceMetrics[2]+
            " converged="+restartNpcConvergenceMetrics[3]+" later="+restartNpcConvergenceMetrics[4]+
            " quiet="+restartNpcConvergenceMetrics[5]+" bodyRows="+restartNpcConvergenceMetrics[6]+
            " objectiveRows="+restartNpcConvergenceMetrics[7]+" npcRows="+restartNpcConvergenceMetrics[8]+
            " writes="+restartNpcConvergenceMetrics[9]+" stable="+restartNpcConvergenceMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartNpcAssemblyMetrics,new int[]{6,6,6,42,486,318,150,18}),
            "Actual reader assembly and native publication retain first-part age and complete membership");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_ASSEMBLY_JVM_JNI_PASS pending="+
            restartNpcAssemblyMetrics[0]+" complete="+restartNpcAssemblyMetrics[1]+
            " quiet="+restartNpcAssemblyMetrics[2]+" bodyRows="+restartNpcAssemblyMetrics[3]+
            " objectiveRows="+restartNpcAssemblyMetrics[4]+" npcRows="+restartNpcAssemblyMetrics[5]+
            " writes="+restartNpcAssemblyMetrics[6]+" stable="+restartNpcAssemblyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartIndividualMotionMetrics,new int[]{6,6,14,6,78,864,96,32}),
            "Each valid shared source changes only the selected remote body, never its own perspective");
        System.out.println("ORIGINAL_COMMITTED_RESTART_INDIVIDUAL_MOTION_JVM_JNI_PASS baseline="+
            restartIndividualMotionMetrics[0]+" selfOnly="+restartIndividualMotionMetrics[1]+
            " remoteOnly="+restartIndividualMotionMetrics[2]+" quiet="+restartIndividualMotionMetrics[3]+
            " bodyRows="+restartIndividualMotionMetrics[4]+" objectiveRows="+restartIndividualMotionMetrics[5]+
            " npcRows="+restartIndividualMotionMetrics[6]+" stable="+restartIndividualMotionMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartSameReceiptMetrics,new int[]{6,6,6,6,6,70,70,810,90,30}),
            "Distinct same-receipt tick renders exact newest body then resumes from latest valid endpoint");
        System.out.println("ORIGINAL_COMMITTED_RESTART_SAME_RECEIPT_JVM_JNI_PASS primed="+
            restartSameReceiptMetrics[0]+" sameReceipt="+restartSameReceiptMetrics[1]+
            " held="+restartSameReceiptMetrics[2]+" midpoint="+restartSameReceiptMetrics[3]+
            " endpoint="+restartSameReceiptMetrics[4]+" sampled="+restartSameReceiptMetrics[5]+
            " absolute="+restartSameReceiptMetrics[6]+" objectiveRows="+restartSameReceiptMetrics[7]+
            " npcRows="+restartSameReceiptMetrics[8]+" stable="+restartSameReceiptMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartTurnInPlaceMetrics,new int[]{6,6,6,42,42,9,5,486,54,18}),
            "Signed stationary turns through actual codec and current source without changing discrete flags early");
        System.out.println("ORIGINAL_COMMITTED_RESTART_TURN_IN_PLACE_JVM_JNI_PASS primed="+
            restartTurnInPlaceMetrics[0]+" midpoint="+restartTurnInPlaceMetrics[1]+
            " endpoint="+restartTurnInPlaceMetrics[2]+" sampled="+restartTurnInPlaceMetrics[3]+
            " absolute="+restartTurnInPlaceMetrics[4]+" positive="+restartTurnInPlaceMetrics[5]+
            " negative="+restartTurnInPlaceMetrics[6]+" objectiveRows="+restartTurnInPlaceMetrics[7]+
            " npcRows="+restartTurnInPlaceMetrics[8]+" stable="+restartTurnInPlaceMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartPreviousPoseExpiryMetrics,new int[]{6,6,6,42,42,486,54,18}),
            "Current display remains eligible when the retained earlier endpoint expires");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PREVIOUS_POSE_EXPIRY_JVM_JNI_PASS before="+
            restartPreviousPoseExpiryMetrics[0]+" boundary="+restartPreviousPoseExpiryMetrics[1]+
            " expired="+restartPreviousPoseExpiryMetrics[2]+" sampled="+restartPreviousPoseExpiryMetrics[3]+
            " absolute="+restartPreviousPoseExpiryMetrics[4]+" objectiveRows="+restartPreviousPoseExpiryMetrics[5]+
            " npcRows="+restartPreviousPoseExpiryMetrics[6]+" stable="+restartPreviousPoseExpiryMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartNpcGapMetrics,new int[]{6,12,6,18,42,486,6,36}),
            "Expired NPC source cannot borrow current human freshness; qualified recovery applies latest NPCs once");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_GAP_JVM_JNI_PASS expired="+
            restartNpcGapMetrics[0]+" waiting="+restartNpcGapMetrics[1]+" recovered="+restartNpcGapMetrics[2]+
            " npcReadbacks="+restartNpcGapMetrics[3]+" humanRows="+restartNpcGapMetrics[4]+
            " objectiveRows="+restartNpcGapMetrics[5]+" quiet="+restartNpcGapMetrics[6]+
            " stable="+restartNpcGapMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartLateMotionMetrics,new int[]{6,6,6,42,486,54,18}),
            "Independent current pose and midpoint after completed objective update");
        System.out.println("ORIGINAL_COMMITTED_RESTART_LATE_MOTION_JVM_JNI_PASS primed="+
            restartLateMotionMetrics[0]+" midpoint="+restartLateMotionMetrics[1]+
            " endpoint="+restartLateMotionMetrics[2]+" humanRows="+restartLateMotionMetrics[3]+
            " objectiveRows="+restartLateMotionMetrics[4]+" npcRows="+restartLateMotionMetrics[5]+
            " stable="+restartLateMotionMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartLateProgressMetrics,new int[]{3,6,6,486,54,54,6,6,18}),
            "Atomic fourth objective snapshot on current human and sparse NPC source");
        System.out.println("ORIGINAL_COMMITTED_RESTART_LATE_PROGRESS_JVM_JNI_PASS captures="+
            restartLateProgressMetrics[0]+" pending="+restartLateProgressMetrics[1]+
            " completed="+restartLateProgressMetrics[2]+" objectiveRows="+restartLateProgressMetrics[3]+
            " changed="+restartLateProgressMetrics[4]+" npcRows="+restartLateProgressMetrics[5]+
            " human="+restartLateProgressMetrics[6]+" quiet="+restartLateProgressMetrics[7]+
            " stable="+restartLateProgressMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartEmptyNpcObjectsMetrics,new int[]{6,24,30,18,6,6,558,18}),
            "A complete empty NPC source admits objects, a sparse return changes only present members");
        System.out.println("ORIGINAL_COMMITTED_RESTART_EMPTY_NPC_OBJECTS_JVM_JNI_PASS empty="+
            restartEmptyNpcObjectsMetrics[0]+" emptyEvents="+restartEmptyNpcObjectsMetrics[1]+
            " transfers="+restartEmptyNpcObjectsMetrics[2]+" npcReadbacks="+restartEmptyNpcObjectsMetrics[3]+
            " suffix="+restartEmptyNpcObjectsMetrics[4]+" quiet="+restartEmptyNpcObjectsMetrics[5]+
            " untouched="+restartEmptyNpcObjectsMetrics[6]+" stable="+restartEmptyNpcObjectsMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartObjectRingMetrics,new int[]{408,102,408,360,12,6,108}),
            "Bounded full object FIFO and refill preserve ordered repeated identity state changes");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_RING_JVM_JNI_PASS transfers="+
            restartObjectRingMetrics[0]+" slices="+restartObjectRingMetrics[1]+
            " readbacks="+restartObjectRingMetrics[2]+" repeated="+restartObjectRingMetrics[3]+
            " full="+restartObjectRingMetrics[4]+" quiet="+restartObjectRingMetrics[5]+
            " stable="+restartObjectRingMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartFullNpcPoolMetrics,new int[]{24,6,12,384,72,312,6,24}),
            "Complete maximum-size NPC batch waits for the final identity and verifies every current row");
        System.out.println("ORIGINAL_COMMITTED_RESTART_FULL_NPC_POOL_JVM_JNI_PASS chunks="+
            restartFullNpcPoolMetrics[0]+" waiting="+restartFullNpcPoolMetrics[1]+
            " batches="+restartFullNpcPoolMetrics[2]+" readbacks="+restartFullNpcPoolMetrics[3]+
            " dead="+restartFullNpcPoolMetrics[4]+" live="+restartFullNpcPoolMetrics[5]+
            " quiet="+restartFullNpcPoolMetrics[6]+" stable="+restartFullNpcPoolMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartObjectSourceAdvanceMetrics,new int[]{18,6,12,12,24,6,24}),
            "A confirmed object does not certify the newly advanced source, even at the last event");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_SOURCE_ADVANCE_JVM_JNI_PASS transfers="+
            restartObjectSourceAdvanceMetrics[0]+" prefix="+restartObjectSourceAdvanceMetrics[1]+
            " suffix="+restartObjectSourceAdvanceMetrics[2]+" advances="+restartObjectSourceAdvanceMetrics[3]+
            " npcReadbacks="+restartObjectSourceAdvanceMetrics[4]+" quiet="+restartObjectSourceAdvanceMetrics[5]+
            " stable="+restartObjectSourceAdvanceMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartObjectGapMetrics,new int[]{30,24,18,6,12,6,36}),
            "Retained ordered suffix after source expiry and fresh NPC application");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_GAP_JVM_JNI_PASS transfers="+
            restartObjectGapMetrics[0]+" prefix="+restartObjectGapMetrics[1]+
            " waiting="+restartObjectGapMetrics[2]+" suffix="+restartObjectGapMetrics[3]+
            " npcReadbacks="+restartObjectGapMetrics[4]+" quiet="+restartObjectGapMetrics[5]+
            " stable="+restartObjectGapMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartNpcRebindMetrics,new int[]{6,6,18,12,24,48,30}),
            "Local NPC identity replacement does not replay old ticks and new ticks use current generations");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_REBIND_JVM_JNI_PASS newActor="+
            restartNpcRebindMetrics[0]+" newGeneration="+restartNpcRebindMetrics[1]+
            " quiet="+restartNpcRebindMetrics[2]+" batches="+restartNpcRebindMetrics[3]+
            " readbacks="+restartNpcRebindMetrics[4]+" retired="+restartNpcRebindMetrics[5]+
            " stable="+restartNpcRebindMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartMixedObjectMetrics,new int[]{30,18,6,4,2,6,6,18}),
            "Mixed canonical events include verified natural completion in the existing budget");
        System.out.println("ORIGINAL_COMMITTED_RESTART_MIXED_OBJECTS_JVM_JNI_PASS transfers="+
            restartMixedObjectMetrics[0]+" firstOrdinary="+restartMixedObjectMetrics[1]+
            " parts="+restartMixedObjectMetrics[2]+" leased="+restartMixedObjectMetrics[3]+
            " natural="+restartMixedObjectMetrics[4]+" suffix="+restartMixedObjectMetrics[5]+
            " quiet="+restartMixedObjectMetrics[6]+" stable="+restartMixedObjectMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartCanonicalObjectMetrics,new int[]{36,6,6,12,24,12,6,30}),
            "Canonical object application cannot bypass NPC readiness or the ordered head and budget");
        System.out.println("ORIGINAL_COMMITTED_RESTART_CANONICAL_OBJECTS_JVM_JNI_PASS transfers="+
            restartCanonicalObjectMetrics[0]+" npcWaiting="+restartCanonicalObjectMetrics[1]+
            " headWaiting="+restartCanonicalObjectMetrics[2]+" npcReadbacks="+restartCanonicalObjectMetrics[3]+
            " firstSlice="+restartCanonicalObjectMetrics[4]+" secondSlice="+restartCanonicalObjectMetrics[5]+
            " quiet="+restartCanonicalObjectMetrics[6]+" partsStable="+restartCanonicalObjectMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartNpcRecoveryMetrics,new int[]{12,6,6,6,30,12,30}),
            "Canonical application resumes only after three current sources, empty and returning NPC frames");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_RECOVERY_JVM_JNI_PASS rejected="+
            restartNpcRecoveryMetrics[0]+" retained="+restartNpcRecoveryMetrics[1]+
            " empty="+restartNpcRecoveryMetrics[2]+" returned="+restartNpcRecoveryMetrics[3]+
            " quiet="+restartNpcRecoveryMetrics[4]+" readbacks="+restartNpcRecoveryMetrics[5]+
            " partsStable="+restartNpcRecoveryMetrics[6]+" fixture only");
        check(java.util.Arrays.equals(restartNpcApplyMetrics,new int[]{6,12,12,18,18,36,6,24}),
            "Canonical NPC application waits for independent identities and never reapplies consumed ticks");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_APPLICATION_JVM_JNI_PASS baseline="+
            restartNpcApplyMetrics[0]+" waiting="+restartNpcApplyMetrics[1]+" published="+restartNpcApplyMetrics[2]+
            " batches="+restartNpcApplyMetrics[3]+" quiet="+restartNpcApplyMetrics[4]+" readbacks="+restartNpcApplyMetrics[5]+
            " rejected="+restartNpcApplyMetrics[6]+" partsStable="+restartNpcApplyMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartNpcOnlyMetrics,new int[]{6,12,12,12,12,6,12,28,6,6,18}),
            "Independent NPC replacement cannot renew the existing human source");
        System.out.println("ORIGINAL_COMMITTED_RESTART_NPC_ONLY_JVM_JNI_PASS captures="+
            restartNpcOnlyMetrics[0]+" sourceRows="+restartNpcOnlyMetrics[1]+" transfers="+restartNpcOnlyMetrics[2]+
            " removed="+restartNpcOnlyMetrics[3]+" added="+restartNpcOnlyMetrics[4]+" dead="+restartNpcOnlyMetrics[5]+
            " sameHuman="+restartNpcOnlyMetrics[6]+" bodyRows="+restartNpcOnlyMetrics[7]+
            " hidden="+restartNpcOnlyMetrics[8]+" retired="+restartNpcOnlyMetrics[9]+
            " partsStable="+restartNpcOnlyMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartGapProgressMetrics,new int[]{3,81,18,6,6,6,6,486,36}),
            "Latest complete objective selection stays independent of stale and recovered battle source");
        System.out.println("ORIGINAL_COMMITTED_RESTART_GAP_PROGRESS_JVM_JNI_PASS captures="+
            restartGapProgressMetrics[0]+" records="+restartGapProgressMetrics[1]+" hidden="+restartGapProgressMetrics[2]+
            " completedDuringGap="+restartGapProgressMetrics[3]+" restored="+restartGapProgressMetrics[4]+
            " held="+restartGapProgressMetrics[5]+" resumed="+restartGapProgressMetrics[6]+
            " rows="+restartGapProgressMetrics[7]+" partsStable="+restartGapProgressMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartGapAppearanceMetrics,new int[]{18,6,6,6,12,28,6,14,3}),
            "Complete same-assignment hide, recover and post-gap interpolation");
        System.out.println("ORIGINAL_COMMITTED_RESTART_GAP_APPEARANCE_JVM_JNI_PASS hidden="+
            restartGapAppearanceMetrics[0]+" retired="+restartGapAppearanceMetrics[1]+" restored="+restartGapAppearanceMetrics[2]+
            " held="+restartGapAppearanceMetrics[3]+" oldHistoryExcluded="+restartGapAppearanceMetrics[4]+
            " recoveredRows="+restartGapAppearanceMetrics[5]+" newWindows="+restartGapAppearanceMetrics[6]+
            " interpolated="+restartGapAppearanceMetrics[7]+" moving="+restartGapAppearanceMetrics[8]+" fixture only");
        check(java.util.Arrays.equals(restartResumedMetrics,new int[]{3,3,6,6,4,2,6,3,6,14,6}),
            "Complete same-scope input expiry, explicit neutral and resumed scheduler readback");
        System.out.println("ORIGINAL_COMMITTED_RESTART_RESUMED_INPUT_JVM_JNI_PASS clear="+
            restartResumedMetrics[0]+" quiet="+restartResumedMetrics[1]+" absent="+restartResumedMetrics[2]+
            " reports="+restartResumedMetrics[3]+" neutral="+restartResumedMetrics[4]+" moving="+restartResumedMetrics[5]+
            " pads="+restartResumedMetrics[6]+" host="+restartResumedMetrics[7]+" guests="+restartResumedMetrics[8]+
            " rows="+restartResumedMetrics[9]+" partsStable="+restartResumedMetrics[10]+" fixture only");
        check(java.util.Arrays.equals(restartRecoveryMetrics,new int[]{3,9,3,6,12,6,6,6}),
            "Complete ordinary receipt gap and distinct source recovery with pending part");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_GAP_RECOVERY_JVM_JNI_PASS captures="+
            restartRecoveryMetrics[0]+" human="+restartRecoveryMetrics[1]+" npc="+restartRecoveryMetrics[2]+
            " expired="+restartRecoveryMetrics[3]+" held="+restartRecoveryMetrics[4]+" applied="+restartRecoveryMetrics[5]+
            " stableParts="+restartRecoveryMetrics[6]+" empty="+restartRecoveryMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartUpdateMetrics,new int[]{3,81,6,6,162,162,54,108,12,12}),
            "Complete atomic objective replacement across independently consumed object events");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_PROGRESS_JVM_JNI_PASS captures="+
            restartUpdateMetrics[0]+" records="+restartUpdateMetrics[1]+" retained="+restartUpdateMetrics[2]+
            " updated="+restartUpdateMetrics[3]+" oldRows="+restartUpdateMetrics[4]+" newRows="+restartUpdateMetrics[5]+
            " changed="+restartUpdateMetrics[6]+" unchanged="+restartUpdateMetrics[7]+
            " samePair="+restartUpdateMetrics[8]+" partStable="+restartUpdateMetrics[9]+" fixture only");
        check(java.util.Arrays.equals(restartSecondPartMetrics,new int[]{3,6,6,6,6,6,6,6}),
            "Complete independent second part, preserved first, untouched third and neighbor");
        System.out.println("ORIGINAL_COMMITTED_RESTART_MULTI_PART_JVM_JNI_PASS captures="+
            restartSecondPartMetrics[0]+" transfers="+restartSecondPartMetrics[1]+" applied="+restartSecondPartMetrics[2]+
            " first="+restartSecondPartMetrics[3]+" untouched="+restartSecondPartMetrics[4]+
            " neighbor="+restartSecondPartMetrics[5]+" samePublication="+restartSecondPartMetrics[6]+
            " empty="+restartSecondPartMetrics[7]+" fixture only");
        check(java.util.Arrays.equals(restartPartMetrics,new int[]{3,6,6,6,4,2,6,6,6}),
            "Complete restart part source, publication, scoped application and independent convergence");
        System.out.println("ORIGINAL_COMMITTED_RESTART_PART_JVM_JNI_PASS captures="+
            restartPartMetrics[0]+" transfers="+restartPartMetrics[1]+" waiting="+restartPartMetrics[2]+
            " publications="+restartPartMetrics[3]+" applied="+restartPartMetrics[4]+
            " converged="+restartPartMetrics[5]+" neighbor="+restartPartMetrics[6]+
            " rows="+restartPartMetrics[7]+" empty="+restartPartMetrics[8]+" same FIFO; fixture only");
        check(java.util.Arrays.equals(restartObjectMetrics,new int[]{6,6,18,24,18,6}),
            "Complete restart object inbox lifetime and ordered new events");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECT_EVENTS_JVM_JNI_PASS oldPending="+
            restartObjectMetrics[0]+" retired="+restartObjectMetrics[1]+" transfers="+restartObjectMetrics[2]+
            " held="+restartObjectMetrics[3]+" rows="+restartObjectMetrics[4]+" empty="+
            restartObjectMetrics[5]+" same native inbox; fixture only");
        check(java.util.Arrays.equals(restartObjectiveMetrics,new int[]{3,81,6,6,6,162,6}),
            "Complete restart objective publication and unified presentation");
        System.out.println("ORIGINAL_COMMITTED_RESTART_OBJECTIVES_JVM_JNI_PASS captures="+
            restartObjectiveMetrics[0]+" records="+restartObjectiveMetrics[1]+" partial="+restartObjectiveMetrics[2]+
            " battleOnly="+restartObjectiveMetrics[3]+" unified="+restartObjectiveMetrics[4]+" rows="+
            restartObjectiveMetrics[5]+" samePair="+restartObjectiveMetrics[6]+" same guest consumers; fixture only");
        check(java.util.Arrays.equals(restartBattleMetrics,new int[]{9,3,6,18,12,6,14,12}),
            "Complete restart NPC source and independently requalified battle view");
        System.out.println("ORIGINAL_COMMITTED_RESTART_BATTLE_JVM_JNI_PASS frames="+
            restartBattleMetrics[0]+" captures="+restartBattleMetrics[1]+" records="+restartBattleMetrics[2]+
            " pairs="+restartBattleMetrics[3]+" pending="+restartBattleMetrics[4]+" visible="+restartBattleMetrics[5]+
            " allies="+restartBattleMetrics[6]+" npcs="+restartBattleMetrics[7]+" same guest source and display; fixture only");
        check(java.util.Arrays.equals(restartWorldMetrics,new int[]{6,6,6,12,12,28,12}),
            "Complete restart scheduler readback and guest ingress");
        System.out.println("ORIGINAL_COMMITTED_RESTART_WORLD_JVM_JNI_PASS frames="+
            restartWorldMetrics[0]+" absent="+restartWorldMetrics[1]+" connected="+restartWorldMetrics[2]+
            " hostRows="+restartWorldMetrics[3]+" selections="+restartWorldMetrics[4]+" guestRows="+
            restartWorldMetrics[5]+" hidden="+restartWorldMetrics[6]+" new detached scheduler; same guest human inbox; fixture only");
        check(java.util.Arrays.equals(restartMetrics,new int[]{3,3,6,6,3,6}),
            "Complete committed restart control source and tombstone");
        System.out.println("ORIGINAL_COMMITTED_RESTART_INPUT_JVM_JNI_PASS restarts="+
            restartMetrics[0]+" tombstones="+restartMetrics[1]+" baselines="+restartMetrics[2]+" newCaptures="+
            restartMetrics[3]+" emptyHost="+restartMetrics[4]+" newSequenceOne="+restartMetrics[5]+" same inbox and pad readers; fixture only");
        check(java.util.Arrays.equals(successorHandshakeMetrics,new int[]{6,6,6,6,3,6}),
            "Complete successor handshake codec and native quorum");
        System.out.println("ORIGINAL_COMMITTED_SUCCESSOR_HANDSHAKE_JVM_JNI_PASS prepares="+
            successorHandshakeMetrics[0]+" loads="+successorHandshakeMetrics[1]+" ready="+
            successorHandshakeMetrics[2]+" incomplete="+successorHandshakeMetrics[3]+" commits="+
            successorHandshakeMetrics[4]+" accepted="+successorHandshakeMetrics[5]+" same staged barriers; fixture only");
        check(java.util.Arrays.equals(successorAbortMetrics,new int[]{3,6,6,14,162,6}),
            "Complete ordinary committed abort across active source consumers");
        System.out.println("ORIGINAL_COMMITTED_SUCCESSOR_ABORT_JVM_JNI_PASS aborts="+
            successorAbortMetrics[0]+" hostRows="+successorAbortMetrics[1]+" guests="+
            successorAbortMetrics[2]+" guestRows="+successorAbortMetrics[3]+" objectives="+
            successorAbortMetrics[4]+" freshRevocations="+successorAbortMetrics[5]+" local reset; fixture only");
        check(java.util.Arrays.equals(successorPrimaryMotionMetrics,new int[]{6,14,12,12,14,14,28}),
            "Complete primary guest motion and exact successor interpolation");
        System.out.println("ORIGINAL_COMMITTED_GUEST_PRIMARY_MOTION_SUCCESSOR_JVM_JNI_PASS transitions="+
            successorPrimaryMotionMetrics[0]+" retiredRows="+successorPrimaryMotionMetrics[1]+" hidden="+
            successorPrimaryMotionMetrics[2]+" visible="+successorPrimaryMotionMetrics[3]+" endpointRows="+
            successorPrimaryMotionMetrics[4]+" midpointRows="+successorPrimaryMotionMetrics[5]+" idleRows="+
            successorPrimaryMotionMetrics[6]+" same primary guest consumer and sampler; fixture only");
        check(java.util.Arrays.equals(successorHostAppearanceMetrics,new int[]{3,6,6,24,3,9}),
            "Complete host appearance retirement and requalification");
        System.out.println("ORIGINAL_COMMITTED_HOST_APPEARANCE_SUCCESSOR_JVM_JNI_PASS transitions="+
            successorHostAppearanceMetrics[0]+" retiredRows="+successorHostAppearanceMetrics[1]+" idleRows="+
            successorHostAppearanceMetrics[2]+" newRows="+successorHostAppearanceMetrics[3]+" endpoints="+
            successorHostAppearanceMetrics[4]+" history="+successorHostAppearanceMetrics[5]+
            " same detached host consumer; independent successor source and gate; fixture only");
        check(java.util.Arrays.equals(successorDeliveryMetrics,new int[]{12,24,12,12,56,28,6}),
            "Complete successor readback through current guest ingress and presentation");
        System.out.println("ORIGINAL_COMMITTED_SUCCESSOR_GUEST_READBACK_JVM_JNI_PASS publications="+
            successorDeliveryMetrics[0]+" selections="+successorDeliveryMetrics[1]+" hidden="+
            successorDeliveryMetrics[2]+" visible="+successorDeliveryMetrics[3]+" ingressRows="+
            successorDeliveryMetrics[4]+" bodyRows="+successorDeliveryMetrics[5]+" progress="+
            successorDeliveryMetrics[6]+" same scheduler readback to same guest states; fixture only");
        check(java.util.Arrays.equals(successorSchedulerMetrics,new int[]{12,24,18,6,3,24,80,36}),
            "Complete successor scheduler and readback coverage");
        System.out.println("ORIGINAL_COMMITTED_SUCCESSOR_SCHEDULER_READBACK_JVM_JNI_PASS frames="+
            successorSchedulerMetrics[0]+" visits="+successorSchedulerMetrics[1]+" connected="+
            successorSchedulerMetrics[2]+" absent="+successorSchedulerMetrics[3]+" neutral="+
            successorSchedulerMetrics[4]+" perspectives="+successorSchedulerMetrics[5]+" projectedRows="+
            successorSchedulerMetrics[6]+" actorRows="+successorSchedulerMetrics[7]+
            " new detached scheduler lanes, same host inbox, Java codec; fixture only");
        check(java.util.Arrays.equals(successorInputMetrics,new int[]{6,9,6,3,3,6}),
            "Complete successor pad qualification and retained host scope");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_SUCCESSOR_INPUT_JVM_JNI_PASS retiredReports="+
            successorInputMetrics[0]+" quiet="+successorInputMetrics[1]+" newSequenceOne="+
            successorInputMetrics[2]+" neutral="+successorInputMetrics[3]+" emptyHostScopes="+
            successorInputMetrics[4]+" retainedHostRows="+successorInputMetrics[5]+
            " same guest reader and host inbox; detached only");
        check(java.util.Arrays.equals(appearanceMetrics,new int[]{6,6,30,6,14,6,6,14,36,6,14,6}),
            "Complete independent appearance retirement and new-stage qualification");
        System.out.println("ORIGINAL_COMMITTED_APPEARANCE_RETIREMENT_JVM_JNI_PASS hidden="+
            appearanceMetrics[0]+" restoredStillHidden="+appearanceMetrics[1]+
            " continuingProgress="+appearanceMetrics[2]+" recovered="+appearanceMetrics[3]+
            " recoveredRows="+appearanceMetrics[4]+" recoveredProgress="+appearanceMetrics[5]+
            " local fixture resource lifetime; no renderer");
        System.out.println("ORIGINAL_COMMITTED_DISPLAY_RESOURCE_RETIREMENT_JVM_JNI_PASS sameSource="+
            appearanceMetrics[6]+" retiredRows="+appearanceMetrics[7]+" hiddenPolls="+appearanceMetrics[8]+
            " newEndpoints="+appearanceMetrics[9]+" newIdleRows="+appearanceMetrics[10]+
            " newHistory="+appearanceMetrics[11]+" actual display and motion consumers; detached only");
        check(java.util.Arrays.equals(objectMetrics,new int[]{42,24,36,6,12,6,12,6,6,6,6,6,12,3,3,6,15,6,12,6}),
            "Complete detached ordered object stage lifetime");
        System.out.println("ORIGINAL_COMMITTED_OBJECT_EVENT_STAGE_JVM_JNI_PASS transfers="+
            objectMetrics[0]+" preCoherencePolls="+objectMetrics[1]+" orderedReads="+
            objectMetrics[2]+" retiredPending="+objectMetrics[3]+" partRows="+objectMetrics[4]+
            " actual Java codec, scoped native FIFO, same guest stage lifetimes; detached only");
        System.out.println("ORIGINAL_COMMITTED_HOST_PART_SOURCE_JVM_JNI_PASS captures="+
            objectMetrics[5]+" deliveredPartRows="+objectMetrics[4]+
            " checked native before/after payload, actual Java codec, detached native FIFO; synthetic only");
        System.out.println("ORIGINAL_COMMITTED_GUEST_PART_APPLICATION_JVM_JNI_PASS waiting="+
            objectMetrics[6]+" applied="+objectMetrics[7]+" orderedReads="+objectMetrics[2]+
            " independent guest fixture state, existing transactional consumer; no engine");
        System.out.println("ORIGINAL_COMMITTED_NATURAL_PART_RECEIPT_JVM_JNI_PASS recorded="+
            objectMetrics[9]+" converged="+objectMetrics[8]+" directWrites="+objectMetrics[7]+
            " orderedReads="+objectMetrics[2]+" independent local observations, existing receipts; no engine");
        System.out.println("ORIGINAL_COMMITTED_PART_RESOLUTION_JVM_JNI_PASS firstSlot="+
            objectMetrics[10]+" secondSlot="+objectMetrics[11]+" intactNeighbors="+objectMetrics[12]+
            " waiting="+objectMetrics[6]+" actual native resolver and sampler over synthetic bytes; no engine");
        System.out.println("ORIGINAL_COMMITTED_HOST_PART_IDENTITY_JVM_JNI_PASS firstSlot="+
            objectMetrics[13]+" secondSlot="+objectMetrics[14]+" intactNeighbors="+objectMetrics[15]+
            " deliveredPartRows="+objectMetrics[4]+" reverse identity and sampled endpoints; synthetic only");
        System.out.println("ORIGINAL_COMMITTED_OBJECT_NATIVE_FRAME_JVM_JNI_PASS base="+
            objectMetrics[16]+" part="+objectMetrics[17]+" transfers="+objectMetrics[0]+
            " retiredPending="+objectMetrics[3]+" shared RoomSession frame representation; isolated only");
        System.out.println("ORIGINAL_COMMITTED_PART_PUBLICATION_LEASE_JVM_JNI_PASS publications="+
            objectMetrics[18]+" leasedWrites="+objectMetrics[19]+" converged="+objectMetrics[8]+
            " waiting="+objectMetrics[6]+" actual generation lease, fixture-owned bytes only");
        check(java.util.Arrays.equals(successorNpcMetrics,new int[]{6,9,12,18,6,6}),
            "Complete new stage NPC source lifetime");
        System.out.println("ORIGINAL_COMMITTED_NPC_STAGE_LIFETIME_JVM_JNI_PASS captures="+
            successorNpcMetrics[0]+" records="+successorNpcMetrics[1]+" transfers="+
            successorNpcMetrics[2]+" displayRows="+successorNpcMetrics[3]+" retiredSlots="+
            successorNpcMetrics[4]+" updatedSlots="+successorNpcMetrics[5]+
            " new committed host source, Java codec and same guest battle state; fixture only");
        check(java.util.Arrays.equals(successorMetrics,new int[]{6,162,3,28,6,162,6}),
            "Complete objective stage lifetime integration");
        System.out.println("ORIGINAL_COMMITTED_OBJECTIVE_STAGE_LIFETIME_JVM_JNI_PASS transitions="+
            successorMetrics[0]+" retiredRows="+successorMetrics[1]+" captures="+successorMetrics[2]+
            " newBodyRows="+successorMetrics[3]+" pendingViews="+successorMetrics[4]+
            " newObjectiveRows="+successorMetrics[5]+" restoredViews="+successorMetrics[6]+
            " same native guest instances, new committed descriptor scope and Java assembly; fixture only");
        check(sourceCaptures==18&&sourceQuiet==48&&sourceCached==42&&sourceEmpty==6&&
            sourceNeutral==6,"Complete sparse independent local input capture coverage");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_GUEST_PAD_SOURCE_JVM_JNI_PASS captures="+
            sourceCaptures+" quiet="+sourceQuiet+" cached="+sourceCached+" empty="+sourceEmpty+
            " neutral="+sourceNeutral+" native port-zero report through existing codec and sparse host scheduler; fixture only");
        check(polls==33&&idle==17&&rows==18,"Complete sparse poll coverage");
        check(nativeOffers==33&&nativeOfferRows==99&&regularTakes==66,
            "Complete accepted native offer to Java queue coverage");
        System.out.println("ORIGINAL_COMMITTED_HOST_READBACK_OFFER_JVM_JNI_PASS publications="+
            nativeOffers+" sourceRows="+nativeOfferRows+" normalRecipients="+regularTakes+
            " actual staged offer, copied fixture mailbox, original capture stamp and Java queue; fixture only");
        check(queuedPublications==33&&regularTakes==66&&gapTakes==18&&
            blockedTakes==15&&replacedFrames==15,"Complete queue-to-guest chain");
        System.out.println("ORIGINAL_COMMITTED_HOST_WORLD_QUEUE_JVM_JNI_PASS publications="+
            queuedPublications+" normalTakes="+regularTakes+" gapTakes="+gapTakes+
            " controlBlocked="+blockedTakes+" replaced="+replacedFrames+
            " actual latest-only selection and original synthetic source age, no sockets; fixture only");
        check(visits==66&&connected==42,"Complete sparse scheduler coverage");
        check(worldFrames==33&&guestViews==66&&remoteRows==154,"Complete sparse guest world coverage");
        check(hostPoseRows==99&&hostPoseReads==198&&hostPoseChecks==990&&hostFrameChecks==132,
            "Complete host actor source chain");
        System.out.println("ORIGINAL_COMMITTED_HOST_ACTOR_JVM_JNI_CHAIN_PASS frames="+worldFrames+
            " actorRows="+hostPoseRows+" reads="+hostPoseReads+" actorChecks="+hostPoseChecks+
            " frameChecks="+hostFrameChecks+" guestViews="+guestViews+" remoteRows="+remoteRows+
            " bounded synthetic actor fields, existing native actor-frame reader and Java/JNI guest values; fixture only");
        check(displayViews==54&&bodyRows==126,"Complete sparse body display coverage");
        check(hostViews==33&&hostBodyRows==66,"Complete reciprocal host display coverage");
        check(gapDisplayRows==18&&gapHidden==15&&gapExpiredHistory==3,
            "Complete shortened-budget recovery display coverage");
        System.out.println("ORIGINAL_COMMITTED_GUEST_DISPLAY_GAP_JVM_JNI_PASS heldRows="+
            gapDisplayRows+" hiddenPolls="+gapHidden+" expiredHistory="+gapExpiredHistory+
            " shortened source budget preserved through recovery; cosmetic values only");
        check(hostSampleRows==66&&guestSampleRows==126&&midRows==152&&
            endpointRows==40&&hiddenSamples==12,"Complete receiver-local sample coverage");
        System.out.println("ORIGINAL_COMMITTED_RECIPROCAL_DISPLAY_SAMPLE_JVM_JNI_PASS hostRows="+
            hostSampleRows+" guestRows="+guestSampleRows+" midpointRows="+midRows+
            " endpointRows="+endpointRows+" hiddenSamples="+hiddenSamples+
            " accepted gate history, exact local clocks and no extrapolation; cosmetic values only");
        check(hostClipRows==66&&guestClipRows==126&&hostWalkRows==39&&guestWalkRows==30,
            "Complete current reciprocal cosmetic clip coverage");
        System.out.println("ORIGINAL_COMMITTED_RECIPROCAL_MOTION_JVM_JNI_PASS hostRows="+
            hostClipRows+" guestRows="+guestClipRows+" hostWalk="+hostWalkRows+
            " guestWalk="+guestWalkRows+
            " same accepted source frames, per-view motion history and no self clip; cosmetic values only");
        check(independentPoseFrames==6&&fullyIdlePoseFrames==3&&
            independentHostRows==12&&independentGuestRows==28,
            "Independent post-update pose changes through the same display chain");
        System.out.println("ORIGINAL_COMMITTED_INDEPENDENT_SOURCE_POSE_JVM_JNI_PASS frames="+
            independentPoseFrames+" fullyIdle="+fullyIdlePoseFrames+
            " hostRows="+independentHostRows+" guestRows="+independentGuestRows+
            " independent synthetic height, heading and status changes through actual source readback, codec, queue and detached display; fixture only");
        System.out.println("ORIGINAL_COMMITTED_HOST_GUEST_RECIPROCAL_JVM_JNI_PASS hostViews="+hostViews+
            " hostRows="+hostBodyRows+" guestViews="+guestViews+" guestBodyRows="+bodyRows+
            " same captured frame, independent host and guest local display values; fixture only");
        check(intermittentSamples==18&&intermittentPolls==6&&recoveries==3&&
            continuingOtherViews==15,"Complete independent guest delivery gap coverage");
        check(npcTransfers==18&&npcViews==54&&npcRows==348,"Complete NPC battle coverage");
        check(hostNpcCaptures==9&&hostNpcRecords==81,"Complete native host NPC source chain");
        System.out.println("ORIGINAL_COMMITTED_HOST_NPC_JVM_JNI_CHAIN_PASS captures="+
            hostNpcCaptures+" records="+hostNpcRecords+" guestTransfers="+npcTransfers+
            " guestRows="+npcRows+
            " synthetic pool values, existing checked native readback, Java codec and guest battle; fixture only");
        check(hostObjectiveCaptures==9&&hostObjectiveRecords==243,
            "Complete committed host objective source capture");
        System.out.println("ORIGINAL_COMMITTED_HOST_OBJECTIVE_JVM_JNI_CHAIN_PASS captures="+
            hostObjectiveCaptures+" records="+hostObjectiveRecords+
            " guestTransfers="+objectiveTransfers+" guestRows="+objectiveRows+
            " native committed capture, actual Java chunk assembly and native guest scene; fixture only");
        check(splitBattleViews==54&&splitObjectiveViews==30&&splitMissingViews==24&&
            splitRevokedViews==6,"Independent objective availability coverage");
        System.out.println("ORIGINAL_COMMITTED_INDEPENDENT_OBJECTIVE_PRESENTATION_JVM_JNI_PASS battleViews="+
            splitBattleViews+" objectiveViews="+splitObjectiveViews+" unavailable="+splitMissingViews+
            " revoked="+splitRevokedViews+" actual independent assembly, current battle without invented progress; detached only");
        check(objectiveTransfers==18&&objectiveViews==54&&objectiveRows==1458&&pendingViews==12,
            "Complete sparse objective assembly and unified display coverage");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_OBJECTIVE_SCENE_JVM_JNI_PASS transfers="+
            objectiveTransfers+" perspectives="+objectiveViews+" objectiveRows="+objectiveRows+
            " pendingViews="+pendingViews+
            " actual Java objective assembly, JNI records, unified detached scene; fixture only");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_NPC_BATTLE_JVM_JNI_PASS transfers="+
            npcTransfers+" perspectives="+npcViews+" npcRows="+npcRows+
            " actual chunk codec, scoped JNI NPC inbox and same accepted human battle pair; fixture only");
        System.out.println("ORIGINAL_COMMITTED_INTERMITTENT_GUEST_WORLD_JVM_JNI_PASS samples="+
            intermittentSamples+" idlePolls="+intermittentPolls+" recoveries="+recoveries+
            " otherGuestViews="+continuingOtherViews+
            " independent valid snapshot gaps, exact expiry and three new confirmations; fixture only");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_BODY_DISPLAY_JVM_JNI_PASS perspectives="+
            displayViews+" bodyRows="+bodyRows+
            " same guest inbox, distinct human/NPC source qualification and pinned display values; fixture only");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_WORLD_JVM_JNI_PASS frames="+worldFrames+
            " perspectives="+guestViews+" remoteRows="+remoteRows+
            " post-update synthetic pose rows, actual Java world codec and guest JNI inbox; fixture only");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_PAD_SCHEDULER_JNI_PASS frames="+polls+
            " visits="+visits+" connected="+connected+
            " same accepted JNI inbox and current lane proofs, serial synthetic updates and independent port accumulators; fixture only");
        System.out.println("ORIGINAL_COMMITTED_SPARSE_INPUT_JVM_JNI_PASS polls="+polls+
            " idle="+idle+" rows="+rows+
            " independent peer arrivals, explicit neutral, receipt and poll expiry; fixture only");
    }
    public static void main(String[] args)throws Exception{
        check(args.length==2,"Expected output fixture path and JNI library");
        System.load(args[1]);
        final byte[] session=ByteBuffer.allocate(16).putInt(201).putInt(22)
            .putInt(33).putInt(44).array();
        int batches=0,rows=0,jniBatches=0,jniRows=0,transitions=0;
        int guestReports=0,guestTransitions=0;
        try(BufferedWriter out=Files.newBufferedWriter(Paths.get(args[0]),StandardCharsets.UTF_8)){
            for(int count=2;count<=4;count++){
                final int mask=(1<<count)-1;
                for(int stage=1;stage<=2;stage++){
                    final RoomStoryWire.Ticket ticket=new RoomStoryWire.Ticket(
                        session,1299+stage,42,0,stage,1309+stage,mask);
                    for(int seq=1;seq<=count+1;seq++){
                        final int moving=seq<count?seq+1:seq==count?2:0;
                        final boolean shortened=seq==count;
                        out.write(Integer.toString(count));word(out,stage);word(out,seq);
                        word(out,13+9*(count-1));
                        // Fixture model of the existing JNI prefix. The
                        // full session is explicit; peer slots and receipt
                        // budgets are independently selected fixture inputs.
                        final int[] prefix={90+stage,ticket.mission,ticket.stage,
                            (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,
                            ticket.participants,201,22,33,44,ticket.sceneEpoch,count-1};
                        final int[] envelope=new int[13+9*(count-1)];
                        System.arraycopy(prefix,0,envelope,0,prefix.length);
                        int at=prefix.length;
                        for(int value:prefix)word(out,value);
                        // Host-side receipt clock, not a guest or native timestamp.
                        final long hostPollAt=500000L+1000L*count+100L*stage+seq;
                        for(int peer=2;peer<=count;peer++){
                            final boolean active=peer==moving;
                            // Independently selected raw stick values in the
                            // expected quantization bins; no host pad inverse.
                            final int rawAxis=active?(32768*peer+9)/10:0;
                            final int[] raw={rawAxis,-rawAxis,active?800*peer:0,
                                active?-700*peer:0,active&&!shortened?255:0,
                                active&&shortened?255:0};
                            final long guestAt=800000L+10000L*count+1000L*peer+
                                10L*((stage-1)*(count+1)+seq);
                            final int[] captured=captureGuestInput(count,stage,seq,peer,raw,guestAt);
                            check(captured!=null&&captured.length==8&&
                                captured[0]==(active?100*peer:0)&&
                                captured[1]==(active?-100*peer:0)&&
                                captured[2]==raw[2]&&captured[3]==raw[3]&&
                                captured[4]==(active&&shortened?1:0)&&
                                captured[5]==(active&&!shortened?1:0)&&captured[6]==1&&
                                captured[7]==(peer&1),"Current guest pad report and quantized intent");
                            ++guestReports;
                            if(stage==2&&seq==1)++guestTransitions;
                            // Yaw is independent fixture metadata, not a
                            // camera observation or an invented pad field.
                            final byte[] encoded=RoomHumanInputWire.encode(ticket,seq,
                                captured[0],captured[1],active?1000*peer:0,
                                captured[2],captured[3],captured[4]!=0,captured[5]!=0);
                            final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(
                                RoomWire.decode(encoded));
                            check(input.matches(ticket)&&input.sequence==seq,"Exact scoped input");
                            final long receiptAt=hostPollAt-(shortened&&peer==2?230:0);
                            final int remaining=RoomTls.remainingInputFreshMs(receiptAt,hostPollAt);
                            check(remaining==(shortened&&peer==2?20:250),"Actual host receipt budget");
                            final int[] row={peer,input.sequence,input.moveX,input.moveY,input.yaw,
                                (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,remaining};
                            for(int value:row){word(out,value);envelope[at++]=value;}
                            ++rows;
                        }
                        check(at==envelope.length,"Complete JNI envelope");
                        // Distinct native query clock: no conversion of the Java
                        // receipt stamp, only the existing remaining duration.
                        final long queryAt=100000L*count+10L*((stage-1)*(count+1)+seq);
                        final int[] readback=consumeInputBatch(count,stage,seq,envelope,queryAt);
                        final int remote=mask&~1;
                        final int late=shortened?remote&~2:remote;
                        check(readback!=null&&readback.length==7+9*(count-1)&&
                            readback[0]==ticket.sceneEpoch&&readback[1]==mask&&
                            readback[2]==remote&&readback[3]==remote&&readback[4]==late&&
                            readback[5]==late&&readback[6]==0,"Native per-peer receipt and hold boundaries");
                        int readAt=7;
                        for(int peer=2;peer<=count;peer++){
                            final int rowAt=13+9*(peer-2);
                            final int[] expected={peer,seq,ticket.sceneEpoch,
                                envelope[rowAt+2],envelope[rowAt+3],envelope[rowAt+4],
                                envelope[rowAt+5],envelope[rowAt+6],envelope[rowAt+7]};
                            for(int value:expected)
                                check(readback[readAt++]==value,"Native detached control word");
                            ++jniRows;
                        }
                        if(stage==2&&seq==1)++transitions;
                        ++jniBatches;
                        out.newLine();++batches;
                    }
                }
            }
        }
        check(batches==24&&rows==52&&jniBatches==24&&jniRows==52&&transitions==3,
            "Complete host input fixture and JNI stage coverage");
        check(guestReports==52&&guestTransitions==6,"Complete guest report and lifetime coverage");
        System.out.println("ORIGINAL_COMMITTED_GUEST_PAD_JVM_JNI_ROUNDTRIP_PASS reports="+
            guestReports+" transitions="+guestTransitions+
            " native capture, Java codec, host JNI and native control readback; fixture only");
        System.out.println("ORIGINAL_COMMITTED_HOST_INPUT_JVM_JNI_PASS batches="+jniBatches+
            " rows="+jniRows+" transitions="+transitions+
            " actual JNI array transfer, host receipt duration and independent native control readback; fixture only");
        System.out.println("ORIGINAL_COMMITTED_HOST_INPUT_JAVA_CODEC_FIXTURE_PASS batches="+
            batches+" rows="+rows+" valid input values; no network");
        sparsePolls();
    }
}
