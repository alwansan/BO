// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

public final class RoomLocalPreviewTest {
    private static void check(boolean value){if(!value)throw new AssertionError();}
    public static void main(String[] args)throws Exception{
        try(RoomSession s=RoomSession.create()){
            check(!s.previewActive()&&s.startPreview()&&!s.startPreview());
            check(s.rendererFrameFromGameThread().length==0);
            check(!s.observeOriginalEyeFromGameThread(0,150,0,0,0,0,9000,1,2,0,0));
            int[] frame=s.rendererFrameFromGameThread();
            check(frame.length==10&&frame[0]==-1&&frame[6]==350&&frame[8]==0&&frame[9]==-9000);
            check(s.storyStatus().ticket==null&&s.snapshot().phase==RoomSession.Phase.IDLE);
            check(s.namedOtherHumanPresentationFromGameThread().length==16);
            int[][] other=new int[1][];
            Thread t=new Thread(()->other[0]=s.rendererFrameFromGameThread());
            t.start();t.join();check(other[0].length==0);
            Thread.sleep(370);
            check(s.rendererFrameFromGameThread().length==0);
            s.observeOriginalEyeFromGameThread(0,150,0,800,0,800,0,1,2,0,0);
            int[] next=s.rendererFrameFromGameThread();
            check(next[6]==350&&next[8]<0&&next[8]>=-100);
            s.observeOriginalEyeFromGameThread(0,150,0,0,0,0,0,2,2,0,0);
            check(!s.previewActive()&&s.startPreview());
            s.stopPreview();check(!s.previewActive()&&s.startPreview());
            s.stop();check(!s.previewActive());
            System.out.println("LOCAL_PREVIEW_PASS placement, movement, expiry, scene and room isolation");
        }
    }
}
