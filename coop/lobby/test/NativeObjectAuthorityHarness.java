// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/** Real TLS and RoomSession, synthetic original scene and part values; no game. */
public final class NativeObjectAuthorityHarness implements AutoCloseable {
    private static native boolean verify(NativeObjectAuthorityHarness activity,int mode);
    public static void main(String[] args)throws Exception{
        System.load(args[1]);
        for(int mode=0;mode<3;++mode){
            try(NativeObjectAuthorityHarness activity=new NativeObjectAuthorityHarness(args[0])){
                if(!verify(activity,mode))throw new AssertionError("Native authority result");
                System.out.println("REAL_JNI_TLS_PART_AUTHORITY_PASS mode="+mode);
            }
        }
    }
    private final RoomSession host=RoomSession.create(),guest=RoomSession.create();
    private final int[] scope;
    private final int[] event;
    public boolean cancelDuringApply;
    public boolean throwDuringCheck;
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
        RoomStoryWire.Ticket ticket=host.storyStatus().ticket;
        until(()->guest.storyStatus().ticket!=null);
        host.observeOriginalStageIdentityFromGameThread(55,0,1);
        guest.observeOriginalStageIdentityFromGameThread(61,0,1);
        host.attestOriginalRunningSceneFromGameThread(55,0,1,0,0,0,0,0);
        guest.attestOriginalRunningSceneFromGameThread(61,0,1,ticket.sceneEpoch,
            (int)ticket.rosterRevision,(int)(ticket.token>>>32),(int)ticket.token,2);
        until(()->host.storyStatus().committed&&guest.storyStatus().committed);
        if(!host.offerOriginalHostPropDepletionFromGameThread(55,0,1,
            RoomObjectEventWire.propKey(7,20,14),1,2,3,Float.floatToRawIntBits(35f)))
            throw new AssertionError("Part offer");
        final int[][] received={null};
        until(()->{
            int[] next=guest.pollOriginalHostObjectEventFrameFromGameThread();
            if(next.length==14)received[0]=next;
            return received[0]!=null;
        });
        event=received[0];
        scope=new int[]{61,0,1,ticket.sceneEpoch,(int)ticket.rosterRevision,
            (int)(ticket.token>>>32),(int)ticket.token,2,3};
    }
    public int[] scope(){return scope.clone();}
    public int[] event(){return event.clone();}
    public boolean coopOriginalHostObjectScopeCurrent(int[] key,int sequence){
        if(throwDuringCheck)throw new IllegalStateException("Synthetic JNI failure");
        if(key==null||key.length!=9)return false;
        return guest.isOriginalHostObjectScopeCurrentFromGameThread(key[0],key[1],key[2],
            key[3],key[4],((long)key[5]<<32)|(key[6]&0xffffffffL),key[7],key[8],sequence);
    }
    public void applied()throws Exception{if(cancelDuringApply)cancel();}
    public void cancel()throws Exception{
        if(!host.cancelStoryFromGameThread())throw new AssertionError("Cancel");
        until(()->guest.storyStatus().ticket==null);
    }
    @Override public void close(){guest.close();host.close();}
}
