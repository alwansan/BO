// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/** Real TLS and RoomSession, synthetic original scene and part values; no game. */
public final class NativeObjectAuthorityHarness implements AutoCloseable {
    private static native boolean verify(NativeObjectAuthorityHarness activity,int mode);
    private static native boolean verifyPoll(NativeObjectAuthorityHarness activity);
    private static native boolean verifyCapacity(NativeObjectAuthorityHarness activity,boolean revoke);
    private static native boolean verifyRejectedPoll(NativeObjectAuthorityHarness activity,int fault);
    private static native void retireNativeObjectLaunch(int episode);
    public static void main(String[] args)throws Exception{
        System.load(args[1]);
        for(int mode=0;mode<12;++mode){
            try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
                if(!verify(activity,mode))throw new AssertionError("Native authority result");
                System.out.println("REAL_JNI_TLS_PART_AUTHORITY_PASS mode="+mode);
            }
        }
        System.out.println("REAL_JNI_TLS_PART_LOCAL_AUTHORITY_RECHECK_PASS local admission lost across three real JNI authority queries; no pre-write mutation and post-write quarantine; synthetic only");
        try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
            if(!verifyPoll(activity))throw new AssertionError("Native poll continuity");
            System.out.println("REAL_JNI_TLS_OBJECT_PRECALL_CONTINUITY_PASS");
            System.out.println("REAL_JNI_TLS_OBJECT_SOURCE_PAUSE_CONTINUITY_PASS same ticket pauses without dequeue or authority, exact FIFO resumes; synthetic only");
        }
        for(int fault=1;fault<=4;++fault){
            try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
                if(!verifyRejectedPoll(activity,fault))throw new AssertionError("Native rejected dequeue");
            }
        }
        System.out.println("REAL_JNI_TLS_OBJECT_REJECTED_DEQUEUE_PASS four malformed consumed events quarantine pending prefix and stop further pops; synthetic only");
        try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
            if(!verifyRejectedPoll(activity,5))throw new AssertionError("Native scope lost during dequeue");
        }
        System.out.println("REAL_JNI_TLS_OBJECT_FINAL_NATIVE_SCOPE_PASS real dequeue succeeds, original launch retired before JNI returns, old prefix discarded and next event not popped; synthetic only");
        for(boolean revoke:new boolean[]{false,true}){
            try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
                if(!verifyCapacity(activity,revoke))throw new AssertionError("Native FIFO capacity");
            }
        }
        System.out.println("REAL_JNI_TLS_OBJECT_FIFO_BACKPRESSURE_PASS 64 native events, next event retained in Java, exact ordered resume, source-age pause and ABORT while full; synthetic only");
        System.out.println("REAL_JNI_TLS_OBJECT_STATUS_REPLY_CONTINUITY_PASS full FIFO retains prefix and watermark across status-only exception/null; fresh authority and ordered resume or ABORT; synthetic only");
    }
    private final RoomSession host=RoomSession.create(),guest=RoomSession.create();
    private final int[] scope;
    private final RoomStoryWire.Ticket ticket;
    public int captureFault;
    public boolean throwDuringHostOffer;
    public boolean cancelDuringApply;
    public boolean throwDuringCheck;
    public boolean throwAfterObjectDequeue,waitForObjectPoll,staleObjectSource;
    public int corruptDequeuedObject;
    public void queuePollFixtureEvent(int ordinal)throws Exception{
        host.observeOriginalStageIdentityFromGameThread(55,0,1);
        if(!host.offerOriginalHostPropDepletionFromGameThread(55,0,1,
                RoomObjectEventWire.propKey(7,20,ordinal),1,2,3,
                Float.floatToRawIntBits(35f)))
            throw new AssertionError("Synthetic poll event offer");
    }
    public int objectStatusOnlyCalls,objectStatusReplyFault;
    public int[] coopPollHostObjectEventFromGameThread(int[] expected,boolean allowDequeue)throws Exception{
        // Assert that the actual native marshaling carries the independent
        // fixture launch key, then exercise the production scoped poll.
        if(!java.util.Arrays.equals(expected,scope))
            throw new AssertionError("Native object poll scope changed");
        if(!allowDequeue)++objectStatusOnlyCalls;
        final int[][] received={null};
        until(()->{
            if(staleObjectSource){
                java.lang.reflect.Field stamp=RoomSession.class.getDeclaredField("lastSourceStageAtNs");
                stamp.setAccessible(true);
                stamp.setLong(guest,System.nanoTime()-TimeUnit.SECONDS.toNanos(60));
            }else guest.observeOriginalStageIdentityFromGameThread(61,0,1);
            int[] next=guest.pollOriginalHostObjectEventFrameFromGameThread(expected,allowDequeue);
            if(allowDequeue&&waitForObjectPoll&&next.length==1&&next[0]==0)return false;
            received[0]=next;return true;
        });
        // A real status-only RoomSession query already returned, without a
        // dequeue. Fail the JNI reply only in this synthetic harness.
        if(!allowDequeue){
            if(received[0].length!=1)throw new AssertionError("status-only reply popped event");
            if(objectStatusReplyFault==1)throw new IllegalStateException("Synthetic status reply fault");
            if(objectStatusReplyFault==2)return null;
        }
        if(throwAfterObjectDequeue&&received[0].length==14)
            throw new IllegalStateException("Synthetic failure after dequeue");
        if(received[0].length==14){
            // Only the returned JNI copy is damaged. TLS and the real Java
            // dequeue have already accepted the unmodified event.
            switch(corruptDequeuedObject){
                case 1: received[0][3]^=1;break; // wrong token
                case 2: received[0][8]=0;break; // invalid kind
                case 3: received[0][10]=received[0][11];break; // invalid part
                case 4: received[0][13]=0;break; // invalid prestate
                case 5: retireNativeObjectLaunch(scope[0]);break; // independent native unload
                default: break;
            }
        }
        return received[0];
    }
    private interface Condition { boolean ready() throws Exception; }
    private static void until(Condition condition)throws Exception{
        long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(10);
        while(!condition.ready()){
            if(System.nanoTime()>deadline)throw new AssertionError("Native scope TLS timeout");
            Thread.sleep(10);
        }
    }
    public NativeObjectAuthorityHarness(String identity)throws Exception{
        SSLContext tls=TlsRoomTest.host(Paths.get(identity));
        byte[] fingerprint=TlsRoomTest.fingerprint(Paths.get(identity));
        host.startHost(()->new RoomSession.HostIdentity(tls,fingerprint),
            InetAddress.getLoopbackAddress(),0,"Host","JNI");
        until(()->host.snapshot().phase==RoomSession.Phase.HOSTING);
        guest.join("127.0.0.1:"+host.snapshot().port,host.snapshot().fingerprint,"Guest");
        until(()->guest.snapshot().phase==RoomSession.Phase.JOINED&&
            host.snapshot().roster.players.size()==2);
        if(!host.bindStoryGameThread()||!guest.bindStoryGameThread()||
           !host.requestTwoPhoneFirstStageFromLobby())throw new AssertionError("Setup");
        ticket=host.storyStatus().ticket;
        until(()->guest.storyStatus().ticket!=null);
        // Host-authored fixture values, not obtained from guest native memory.
        final long hostKey=RoomObjectEventWire.propKey(7,20,14);
        final int hostHealth=Float.floatToRawIntBits(35f);
        if(host.offerOriginalHostPropDepletionFromGameThread(55,0,1,
            hostKey,1,2,3,hostHealth))
            throw new AssertionError("Host offer before original readiness");
        host.observeOriginalStageIdentityFromGameThread(55,0,1);
        guest.observeOriginalStageIdentityFromGameThread(61,0,1);
        host.attestOriginalRunningSceneFromGameThread(55,0,1,0,0,0,0,0);
        guest.attestOriginalRunningSceneFromGameThread(61,0,1,ticket.sceneEpoch,
            (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,2);
        until(()->host.storyStatus().committed&&guest.storyStatus().committed);
        if(guest.pollOriginalHostObjectEventFrameFromGameThread()[0]!=0)
            throw new AssertionError("Event without host action");
        // A conflicting guest source cannot manufacture a host transition.
        if(guest.offerOriginalHostPropDepletionFromGameThread(61,0,1,
            RoomObjectEventWire.propKey(8,20,14),0,3,9,Float.floatToRawIntBits(15f))||
            guest.pollOriginalHostObjectEventFrameFromGameThread()[0]!=0)
            throw new AssertionError("Guest source accepted");
        if(host.offerOriginalHostPropDepletionFromGameThread(54,0,1,
            hostKey,1,2,3,hostHealth))
            throw new AssertionError("Stale host episode");
        // The event must now originate from the native host payload builder
        // and the shared pre-call ticket / offer JNI adapter, not Java literals.
        scope=new int[]{61,0,1,ticket.sceneEpoch,(int)ticket.rosterRevision,
            (int)(ticket.token>>>32),(int)ticket.token,2,3};
    }
    public int[] scope(){return scope.clone();}
    public int[] coopCaptureOriginalHostPropTicket(int episode,int level,int stage){
        if(captureFault==1)throw new IllegalStateException("Synthetic capture fault");
        if(captureFault==2)return new int[8];
        if(captureFault==3)return new int[9];
        return host.captureOriginalHostPropTicketFromGameThread(episode,level,stage);
    }
    public boolean coopOfferOriginalHostPropDepletion(int[] expected,int episode,int level,int stage,
            long key,int part,int count,int definition,int healthBits){
        if(throwDuringHostOffer)throw new IllegalStateException("Synthetic offer fault");
        return host.offerScopedOriginalHostPropDepletionFromGameThread(expected,episode,level,stage,
            key,part,count,definition,healthBits);
    }
    public int[] event()throws Exception{
        final int hostHealth=Float.floatToRawIntBits(35f);
        final int[][] received={null};
        until(()->{
            int[] next=guest.pollOriginalHostObjectEventFrameFromGameThread();
            if(next.length==14)received[0]=next;
            return received[0]!=null;
        });
        final int[] event=received[0];
        if(event[0]!=ticket.sceneEpoch||event[1]!=(int)ticket.rosterRevision||
           event[2]!=(int)(ticket.token>>>32)||event[3]!=(int)ticket.token||
           event[4]!=1||event[6]!=7||event[7]!=((20<<16)|14)||
           event[8]!=RoomObjectEventWire.PART_DEPLETED||event[9]!=1||
           event[10]!=1||event[11]!=2||event[12]!=3||event[13]!=hostHealth)
            throw new AssertionError("Host values changed in delivery");
        return event.clone();
    }
    public boolean coopOriginalHostObjectScopeCurrent(int[] key,int sequence){
        if(throwDuringCheck)throw new IllegalStateException("Synthetic JNI failure");
        if(key==null||key.length!=9)return false;
        return guest.isOriginalHostObjectScopeCurrentFromGameThread(key[0],key[1],key[2],
            key[3],key[4],((long)key[5]<<32)|(key[6]&0xffffffffL),key[7],key[8],sequence);
    }
    public void applied()throws Exception{if(cancelDuringApply)cancel();}
    // Same authored stage and committed ticket, but a different guest launch.
    public void reload(){
        if(!guest.observeOriginalStageIdentityFromGameThread(62,0,1)||
           !guest.storyStatus().committed)
            throw new AssertionError("Synthetic reload scope");
    }
    public void cancel()throws Exception{
        if(!host.cancelStoryFromGameThread())throw new AssertionError("Cancel");
        until(()->guest.storyStatus().ticket==null);
    }
    @Override public void close(){guest.close();host.close();}
}
