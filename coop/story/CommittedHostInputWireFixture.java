// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline valid input fixture. No live TLS, Android activity, or engine call.
package com.racas.black.coop;

import java.io.BufferedWriter;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;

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
    }
}
