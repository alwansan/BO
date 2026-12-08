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
    public static void main(String[] args)throws Exception{
        check(args.length==1,"Expected output fixture path");
        final byte[] session=ByteBuffer.allocate(16).putInt(201).putInt(22)
            .putInt(33).putInt(44).array();
        int batches=0,rows=0;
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
                        for(int value:prefix)word(out,value);
                        for(int peer=2;peer<=count;peer++){
                            final boolean active=peer==moving;
                            final byte[] encoded=RoomHumanInputWire.encode(ticket,seq,
                                active?100*peer:0,active?-100*peer:0,active?1000*peer:0,
                                active?800*peer:0,active?-700*peer:0,
                                active&&shortened,active&&!shortened);
                            final RoomHumanInputWire.Input input=RoomHumanInputWire.parse(
                                RoomWire.decode(encoded));
                            check(input.matches(ticket)&&input.sequence==seq,"Exact scoped input");
                            final int[] row={peer,input.sequence,input.moveX,input.moveY,input.yaw,
                                (input.fire?1:0)|(input.jump?2:0),input.lookX,input.lookY,
                                shortened&&peer==2?20:250};
                            for(int value:row)word(out,value);
                            ++rows;
                        }
                        out.newLine();++batches;
                    }
                }
            }
        }
        check(batches==24&&rows==52,"Complete host input fixture");
        System.out.println("ORIGINAL_COMMITTED_HOST_INPUT_JAVA_CODEC_FIXTURE_PASS batches="+
            batches+" rows="+rows+" valid input values; no network");
    }
}
