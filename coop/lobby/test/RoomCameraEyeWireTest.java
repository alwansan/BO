package com.racas.black.coop;
import java.io.IOException;
import java.util.*;
/** Synthetic camera-eye values; actor/real mission not loaded. */
public final class RoomCameraEyeWireTest {
    static void ok(boolean b){if(!b)throw new AssertionError("camera wire");}
    interface Action{void run()throws Exception;}
    static void bad(Action a)throws Exception{
        try{a.run();throw new AssertionError("Accepted invalid eye");}
        catch(IOException expected){}
    }
    public static void main(String[]args)throws Exception{
        byte[] session=new byte[16];Arrays.fill(session,(byte)11);
        var story=new RoomStoryWire.Ticket(session,99,12,0,0,7,15);
        byte[] frame=RoomCameraEyeWire.encode(story,1,-100,200,300,-200,100,25,-12345);
        ok(frame.length==72&&frame[5]==RoomWire.HUMAN_CAMERA_EYE);
        var eye=RoomCameraEyeWire.parse(RoomWire.decode(frame));
        ok(eye.matches(story)&&eye.sequence==1&&eye.xCm==-100&&eye.yCm==200&&eye.zCm==300&&eye.bodyXcm==-200&&eye.bodyYcm==100&&eye.bodyZcm==25&&eye.yawCentiDeg==-12345);
        session[0]=5;ok(eye.matches(story));
        bad(()->RoomCameraEyeWire.encode(story,2,0,0,0,0,0,0,18001));
        bad(()->RoomCameraEyeWire.encode(story,2,0,0,0,0,0,0,-18001));
        // A v12-sized body disguised by the current envelope is still invalid.
        bad(()->RoomCameraEyeWire.parse(RoomWire.decode(RoomWire.frame(
            RoomWire.HUMAN_CAMERA_EYE,Arrays.copyOfRange(frame,8,68)))));
        byte[] invalidYaw=frame.clone();
        Arrays.fill(invalidYaw,68,72,(byte)127);
        bad(()->RoomCameraEyeWire.parse(RoomWire.decode(invalidYaw)));
        bad(()->RoomCameraEyeWire.encode(story,0,1,2,3,4,5,6,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,20000001,0,0,0,0,0,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,0,-20000001,0,0,0,0,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,0,0,20000001,0,0,0,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,0,0,0,20000001,0,0,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,0,0,0,0,-20000001,0,-12345));
        bad(()->RoomCameraEyeWire.encode(story,1,0,0,0,0,0,20000001,-12345));
        bad(()->RoomCameraEyeWire.parse(RoomWire.decode(RoomStoryWire.encode(RoomWire.STORY_PREPARE,story))));
        byte[] invalidEpoch=frame.clone();Arrays.fill(invalidEpoch,8+16+8+4,8+16+8+4+4,(byte)0);
        bad(()->RoomCameraEyeWire.parse(RoomWire.decode(invalidEpoch)));
        byte[] wrongVersion=frame.clone();wrongVersion[4]=12;
        bad(()->RoomWire.decode(wrongVersion));
        byte[] badTrailing=Arrays.copyOf(frame,frame.length+1);
        bad(()->RoomWire.decode(badTrailing));
        var different=new RoomStoryWire.Ticket(new byte[16],99,12,0,0,7,15);
        ok(!eye.matches(different));
        ok(!eye.matches(new RoomStoryWire.Ticket(story.session(),100,12,0,0,7,15)));
        ok(!eye.matches(new RoomStoryWire.Ticket(story.session(),99,13,0,0,7,15)));
        ok(!eye.matches(new RoomStoryWire.Ticket(story.session(),99,12,0,0,8,15)));
        System.out.println("CAMERA_EYE_WIRE_PASS: strict original eye+body-feet+yaw v14 envelope / unchanged eye schema, independent TLS identity and exact ticket");
        System.out.println("Original body-feet source is separate from camera, no loaded scene or rendered remote actor");
    }
}
