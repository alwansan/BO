package com.racas.black.coop;
import java.net.InetAddress;
import java.nio.file.Paths;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.TimeUnit;
import javax.net.ssl.SSLContext;

/**
 * REAL local TLS sockets, two independent guests -> one host-scoped latest
 * human input per guest. Story loader is SYNTHETIC test attestation only.
 * This is NOT BLACK gameplay, actor movement, crosshair or shared world.
 */
public final class RoomHumanInputTlsTest {
    static void ok(boolean yes){if(!yes)throw new AssertionError("Human TLS input test");}
    interface Condition{boolean ready()throws Exception;}
    static void until(Condition p)throws Exception{
        long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(10);
        while(!p.ready()){
            if(System.nanoTime()>=end)throw new AssertionError("Human TLS timeout");
            Thread.sleep(15);
        }
    }
    // Deterministic test of the same selector used by the TLS worker.
    // Refill the chosen queue before the next selection: both continuously
    // pending, then camera-only / input-only, then both again.
    private static void checkMotionSelector()throws Exception{
        var camera=new java.util.concurrent.ArrayBlockingQueue<byte[]>(1);
        var input=new java.util.concurrent.ArrayBlockingQueue<byte[]>(1);
        var selector=new RoomTls.GuestMotionSelector();
        byte[] c={(byte)1},i={(byte)2};
        ok(camera.offer(c)&&input.offer(i));
        for(int n=0;n<64;n++){
            ok(selector.next(camera,input)==c);
            ok(camera.offer(c)&&!camera.offer(c)); // bounded capacity
            ok(selector.next(camera,input)==i);
            ok(input.offer(i)&&!input.offer(i));
        }
        input.clear();
        ok(selector.next(camera,input)==c);
        ok(camera.offer(c));
        ok(selector.next(camera,input)==c);
        ok(input.offer(i)&&camera.offer(c));
        ok(selector.next(camera,input)==i);
        camera.clear();
        ok(input.offer(i));
        ok(selector.next(camera,input)==i);
        ok(input.offer(i)&&camera.offer(c));
        ok(selector.next(camera,input)==c);
        input.clear();camera.clear();
        ok(selector.next(camera,input)==null);
        System.out.println("GUEST_MOTION_SELECTION_FAIRNESS_PASS continuously pending channels alternate, single channel progresses, bounded latest slots");
    }
    private static void checkQueueAge(){
        byte[] frame={1};
        long t=TimeUnit.SECONDS.toNanos(1);
        RoomTls.QueuedGuestMotion pad=new RoomTls.QueuedGuestMotion(frame,t,false);
        RoomTls.QueuedGuestMotion eye=new RoomTls.QueuedGuestMotion(frame,t,true);
        ok(!pad.freshAt(t-1)&&!eye.freshAt(t-1));
        ok(pad.freshAt(t+TimeUnit.MILLISECONDS.toNanos(250)));
        ok(!pad.freshAt(t+TimeUnit.MILLISECONDS.toNanos(250)+1));
        ok(eye.freshAt(t+TimeUnit.MILLISECONDS.toNanos(300)));
        ok(!eye.freshAt(t+TimeUnit.MILLISECONDS.toNanos(300)+1));
    }
    // Hold the actual writer after a genuine first send. Both ordinary
    // latest-only slots must expire before reaching the host; no replacement
    // offer until the two expiry notifications prove selection took place.
    private static void checkExpiredQueuedMotion(SSLContext hostContext,
            SSLContext guestContext,InetAddress addr)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,addr,0,"Host","Queued motion");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,addr,host.port(),"Guest")){
            until(()->host.snapshot().players.size()==2&&guest.snapshot().players.size()==2);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            until(()->ticket.same(guest.storyTicket()));
            ok(!host.hostSceneLoaded(0,0,1));
            ok(guest.acknowledgeSceneLoaded(0,0,1));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            java.util.concurrent.CountDownLatch held=new java.util.concurrent.CountDownLatch(1),
                release=new java.util.concurrent.CountDownLatch(1),
                expired=new java.util.concurrent.CountDownLatch(2);
            java.util.concurrent.atomic.AtomicBoolean holdFailed=new java.util.concurrent.atomic.AtomicBoolean();
            guest.setSafeEventSink(code->{
                if("HUMAN_INPUT_TLS_FIRST_SENT".equals(code)){
                    held.countDown();
                    try{if(!release.await(5,TimeUnit.SECONDS))holdFailed.set(true);}
                    catch(InterruptedException e){Thread.currentThread().interrupt();holdFailed.set(true);}
                }else if("GUEST_QUEUED_INPUT_EXPIRED".equals(code)||
                         "GUEST_QUEUED_CAMERA_EXPIRED".equals(code))expired.countDown();
            });
            try{
                ok(guest.offerHumanInput(1,0,0,0,false,false));
                ok(held.await(2,TimeUnit.SECONDS));
                ok(guest.offerHumanInput(2,1000,0,0,true,false));
                ok(guest.offerOriginalCameraEye(1,100,200,300,10,20,30,0));
                // Intentionally age both accepted queue entries beyond the
                // larger sender limit, while the writer cannot select them.
                Thread.sleep(350);
                release.countDown();
                ok(expired.await(2,TimeUnit.SECONDS)&&!holdFailed.get());
                ok(host.storyCommitted()&&guest.storyCommitted()&&ticket.same(guest.storyTicket()));
                for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs())
                    ok(input.value.sequence!=2);
                ok(host.latestVerifiedCameraEyes().isEmpty());
                ok(!guest.offerHumanInput(2,0,0,0,false,false));
                ok(!guest.offerOriginalCameraEye(1,100,200,300,10,20,30,0));
                ok(guest.offerHumanInput(3,0,0,0,false,false));
                ok(guest.offerOriginalCameraEye(2,110,210,310,11,21,31,0));
                final boolean[] seen={false,false};
                until(()->{
                    for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                        ok(input.value.sequence!=2);
                        if(input.value.sequence==3)seen[0]=true;
                    }
                    for(RoomTls.Server.TrustedEye eye:host.latestVerifiedCameraEyes()){
                        ok(eye.camera.sequence!=1);
                        if(eye.camera.sequence==2)seen[1]=true;
                    }
                    return seen[0]&&seen[1];
                });
            }finally{release.countDown();guest.setSafeEventSink(null);}
        }
        System.out.println("GUEST_QUEUED_MOTION_EXPIRY_TLS_PASS expired input and feet not sent; newer sequences progress on same COMMIT; synthetic source only");
    }
    // Test the actual TLS writer after dequeue, not just its predicate.
    // The fixture thread owns the output monitor; ThreadMXBean identifies
    // that exact monitor as the worker's wait target before local retirement.
    private static void retireMotionWaitingForOutput(RoomTls.Client guest,
            RoomStoryWire.Ticket ticket,boolean camera)throws Exception{
        java.lang.reflect.Field outField=RoomTls.Client.class.getDeclaredField("out");
        java.lang.reflect.Field writerField=RoomTls.Client.class.getDeclaredField("inputWriter");
        java.lang.reflect.Field queueField=RoomTls.Client.class.getDeclaredField(
            camera?"cameraFrames":"inputFrames");
        outField.setAccessible(true);writerField.setAccessible(true);queueField.setAccessible(true);
        Object output=outField.get(guest);
        Thread writer=(Thread)writerField.get(guest);
        java.util.concurrent.BlockingQueue<?> queue=
            (java.util.concurrent.BlockingQueue<?>)queueField.get(guest);
        java.util.concurrent.CountDownLatch refused=new java.util.concurrent.CountDownLatch(1);
        guest.setSafeEventSink(code->{
            if("GUEST_MOTION_REVOKED_AT_OUTPUT".equals(code))refused.countDown();
        });
        try{
            synchronized(output){
                if(camera)ok(guest.offerOriginalCameraEye(ticket,1,100,200,300,10,20,30,0));
                else ok(guest.offerHumanInput(ticket,1,1000,0,0,0,0,true,false));
                long owner=Thread.currentThread().getId();
                until(()->{
                    java.lang.management.ThreadInfo info=
                        java.lang.management.ManagementFactory.getThreadMXBean().getThreadInfo(writer.getId());
                    return queue.isEmpty()&&info!=null&&info.getThreadState()==Thread.State.BLOCKED&&
                        info.getLockOwnerId()==owner&&info.getLockInfo()!=null&&
                        info.getLockInfo().getIdentityHashCode()==System.identityHashCode(output);
                });
                ok(guest.discardPendingOriginalSource(ticket));
            }
            ok(refused.await(2,TimeUnit.SECONDS));
            ok(guest.isRunning()&&guest.storyCommitted()&&ticket.same(guest.storyTicket()));
        }finally{guest.setSafeEventSink(null);}
    }
    private static void checkRetiredOutputMotion(SSLContext hostContext,
            SSLContext guestContext,InetAddress addr)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,addr,0,"Host","Output motion");
            RoomTls.Client pad=RoomTls.Client.connect(guestContext,addr,host.port(),"Pad");
            RoomTls.Client eye=RoomTls.Client.connect(guestContext,addr,host.port(),"Eye");
            RoomTls.Client live=RoomTls.Client.connect(guestContext,addr,host.port(),"Live")){
            until(()->host.snapshot().players.size()==4&&pad.snapshot().players.size()==4&&
                eye.snapshot().players.size()==4&&live.snapshot().players.size()==4);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            until(()->ticket.same(pad.storyTicket())&&ticket.same(eye.storyTicket())&&
                ticket.same(live.storyTicket()));
            ok(!host.hostSceneLoaded(0,0,1));
            for(RoomTls.Client g:new RoomTls.Client[]{pad,eye,live})
                ok(g.acknowledgeSceneLoaded(0,0,1));
            until(()->host.storyCommitted()&&pad.storyCommitted()&&eye.storyCommitted()&&live.storyCommitted());
            retireMotionWaitingForOutput(pad,ticket,false);
            retireMotionWaitingForOutput(eye,ticket,true);
            ok(host.drainLatestTrustedInputs().isEmpty()&&host.latestVerifiedCameraEyes().isEmpty());
            // An unaffected peer still sends both ordinary channels.
            int liveId=live.snapshot().self;
            ok(live.offerHumanInput(ticket,1,0,0,0,0,0,false,false));
            ok(live.offerOriginalCameraEye(ticket,1,100,200,300,10,20,30,0));
            final boolean[] seen={false,false};
            until(()->{
                for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                    ok(input.peerId==liveId&&input.value.matches(ticket));
                    seen[0]=true;
                }
                for(RoomTls.Server.TrustedEye sample:host.latestVerifiedCameraEyes()){
                    ok(sample.peerId==liveId&&sample.camera.matches(ticket));
                    seen[1]=true;
                }
                return seen[0]&&seen[1];
            });
            ok(host.storyCommitted()&&pad.storyCommitted()&&eye.storyCommitted()&&live.storyCommitted());
            ok(!pad.offerHumanInput(ticket,2,0,0,0,0,0,false,false));
            ok(!eye.offerOriginalCameraEye(ticket,2,100,200,300,10,20,30,0));
        }
        System.out.println("GUEST_MOTION_OUTPUT_RETIREMENT_TLS_PASS selected pad and camera waiting on actual output monitor, retired before final authority, unaffected peer progresses; synthetic only");
    }
    // A real selected input waits on the actual output monitor, then
    // a release replaces it. Camera stays independent and COMMIT survives.
    private static void checkSupersededOutputInput(SSLContext hostContext,
            SSLContext guestContext,InetAddress addr)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,addr,0,"Host","Latest input");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,addr,host.port(),"Guest")){
            until(()->host.snapshot().players.size()==2&&guest.snapshot().players.size()==2);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            until(()->ticket.same(guest.storyTicket()));
            ok(!host.hostSceneLoaded(0,0,1));
            ok(guest.acknowledgeSceneLoaded(0,0,1));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            java.lang.reflect.Field outField=RoomTls.Client.class.getDeclaredField("out");
            java.lang.reflect.Field writerField=RoomTls.Client.class.getDeclaredField("inputWriter");
            java.lang.reflect.Field queueField=RoomTls.Client.class.getDeclaredField("inputFrames");
            outField.setAccessible(true);writerField.setAccessible(true);queueField.setAccessible(true);
            Object output=outField.get(guest);
            Thread writer=(Thread)writerField.get(guest);
            java.util.concurrent.BlockingQueue<?> queue=
                (java.util.concurrent.BlockingQueue<?>)queueField.get(guest);
            java.util.concurrent.CountDownLatch skipped=new java.util.concurrent.CountDownLatch(1);
            guest.setSafeEventSink(code->{
                if("GUEST_INPUT_SUPERSEDED_AT_OUTPUT".equals(code))skipped.countDown();
            });
            try{
                synchronized(output){
                    ok(guest.offerHumanInput(ticket,1,1000,-1000,0,123,-456,true,true));
                    long owner=Thread.currentThread().getId();
                    until(()->{
                        java.lang.management.ThreadInfo info=
                            java.lang.management.ManagementFactory.getThreadMXBean().getThreadInfo(writer.getId());
                        return queue.isEmpty()&&info!=null&&info.getThreadState()==Thread.State.BLOCKED&&
                            info.getLockOwnerId()==owner&&info.getLockInfo()!=null&&
                            info.getLockInfo().getIdentityHashCode()==System.identityHashCode(output);
                    });
                    ok(guest.offerHumanInput(ticket,2,0,0,0,0,0,false,false));
                    ok(guest.offerOriginalCameraEye(ticket,1,100,200,300,10,20,30,0));
                }
                ok(skipped.await(2,TimeUnit.SECONDS));
                final boolean[] seen={false,false};
                until(()->{
                    for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                        ok(input.value.sequence==2&&input.value.matches(ticket)&&
                           input.value.moveX==0&&input.value.moveY==0&&
                           input.value.lookX==0&&input.value.lookY==0&&
                           !input.value.fire&&!input.value.jump);
                        seen[0]=true;
                    }
                    for(RoomTls.Server.TrustedEye eye:host.latestVerifiedCameraEyes()){
                        ok(eye.camera.sequence==1&&eye.camera.matches(ticket));
                        seen[1]=true;
                    }
                    return seen[0]&&seen[1];
                });
                ok(host.storyCommitted()&&guest.storyCommitted()&&ticket.same(guest.storyTicket()));
                ok(!guest.offerHumanInput(ticket,1,0,0,0,0,0,false,false));
                ok(guest.offerHumanInput(ticket,3,100,0,0,0,0,true,false));
                until(()->{
                    for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                        ok(input.value.sequence==3&&input.value.fire);
                        return true;
                    }
                    return false;
                });
            }finally{guest.setSafeEventSink(null);}
        }
        System.out.println("GUEST_INPUT_SUPERSEDED_OUTPUT_TLS_PASS selected press replaced by release before real output admission, camera and next input progress; synthetic only");
    }
    // Camera/feet use their own latest sequence, not the pad's watermark.
    // Observe a selected old camera waiting on the real TLS output monitor.
    private static void checkSupersededOutputCamera(SSLContext hostContext,
            SSLContext guestContext,InetAddress addr)throws Exception{
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,addr,0,"Host","Latest pose");
            RoomTls.Client guest=RoomTls.Client.connect(guestContext,addr,host.port(),"Guest")){
            until(()->host.snapshot().players.size()==2&&guest.snapshot().players.size()==2);
            RoomStoryWire.Ticket ticket=host.prepareStory(0,0,1);
            until(()->ticket.same(guest.storyTicket()));
            ok(!host.hostSceneLoaded(0,0,1));
            ok(guest.acknowledgeSceneLoaded(0,0,1));
            until(()->host.storyCommitted()&&guest.storyCommitted());
            java.lang.reflect.Field outField=RoomTls.Client.class.getDeclaredField("out");
            java.lang.reflect.Field writerField=RoomTls.Client.class.getDeclaredField("inputWriter");
            java.lang.reflect.Field queueField=RoomTls.Client.class.getDeclaredField("cameraFrames");
            outField.setAccessible(true);writerField.setAccessible(true);queueField.setAccessible(true);
            Object output=outField.get(guest);
            Thread writer=(Thread)writerField.get(guest);
            java.util.concurrent.BlockingQueue<?> queue=
                (java.util.concurrent.BlockingQueue<?>)queueField.get(guest);
            java.util.concurrent.CountDownLatch skipped=new java.util.concurrent.CountDownLatch(1);
            guest.setSafeEventSink(code->{
                if("GUEST_CAMERA_SUPERSEDED_AT_OUTPUT".equals(code))skipped.countDown();
            });
            try{
                synchronized(output){
                    ok(guest.offerOriginalCameraEye(ticket,1,100,200,300,10,20,30,0));
                    long owner=Thread.currentThread().getId();
                    until(()->{
                        java.lang.management.ThreadInfo info=
                            java.lang.management.ManagementFactory.getThreadMXBean().getThreadInfo(writer.getId());
                        return queue.isEmpty()&&info!=null&&info.getThreadState()==Thread.State.BLOCKED&&
                            info.getLockOwnerId()==owner&&info.getLockInfo()!=null&&
                            info.getLockInfo().getIdentityHashCode()==System.identityHashCode(output);
                    });
                    ok(guest.offerOriginalCameraEye(ticket,2,-400,500,600,-40,50,60,-9000));
                    // A numerically larger input sequence cannot supersede an eye.
                    ok(guest.offerHumanInput(ticket,7,100,0,0,0,0,false,true));
                }
                ok(skipped.await(2,TimeUnit.SECONDS));
                final boolean[] seen={false,false};
                until(()->{
                    for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                        ok(input.value.sequence==7&&input.value.matches(ticket)&&
                           input.value.moveX==100&&input.value.jump&&!input.value.fire);
                        seen[0]=true;
                    }
                    for(RoomTls.Server.TrustedEye sample:host.latestVerifiedCameraEyes()){
                        RoomCameraEyeWire.Eye eye=sample.camera;
                        ok(eye.sequence==2&&eye.matches(ticket)&&eye.xCm==-400&&
                           eye.yCm==500&&eye.zCm==600&&eye.bodyXcm==-40&&
                           eye.bodyYcm==50&&eye.bodyZcm==60&&eye.yawCentiDeg==-9000);
                        seen[1]=true;
                    }
                    return seen[0]&&seen[1];
                });
                ok(host.storyCommitted()&&guest.storyCommitted()&&ticket.same(guest.storyTicket()));
                ok(!guest.offerOriginalCameraEye(ticket,1,100,200,300,10,20,30,0));
                ok(guest.offerOriginalCameraEye(ticket,3,700,800,900,70,80,90,4500));
                until(()->{
                    for(RoomTls.Server.TrustedEye sample:host.latestVerifiedCameraEyes())
                        if(sample.camera.sequence==3){
                            ok(sample.camera.matches(ticket)&&sample.camera.bodyXcm==70&&
                               sample.camera.yawCentiDeg==4500);
                            return true;
                        }
                    return false;
                });
            }finally{guest.setSafeEventSink(null);}
        }
        System.out.println("GUEST_CAMERA_SUPERSEDED_OUTPUT_TLS_PASS selected old eye replaced by newer feet/eye/yaw before real output admission, independent input and next eye progress; synthetic only");
    }
    public static void main(String[]args)throws Exception{
        checkMotionSelector();
        checkQueueAge();
        ok(RoomTls.remainingInputFreshMs(1000,1000)==250);
        ok(RoomTls.remainingInputFreshMs(1000,1245)==5);
        ok(RoomTls.remainingInputFreshMs(1000,1250)==0);
        ok(RoomTls.remainingInputFreshMs(1000,1251)==-1);
        ok(RoomTls.remainingInputFreshMs(1000,999)==-1);
        System.out.println("HOST_INPUT_RECEIVE_BUDGET_JAVA_PASS same monotonic receipt clock, inclusive boundary and rollback rejection");
        SSLContext hostContext=TlsRoomTest.host(Paths.get(args[0]));
        SSLContext guestContext=RoomTls.pinnedContext(TlsRoomTest.fingerprint(Paths.get(args[0])));
        InetAddress addr=InetAddress.getByName("127.0.0.1");
        checkExpiredQueuedMotion(hostContext,guestContext,addr);
        checkRetiredOutputMotion(hostContext,guestContext,addr);
        checkSupersededOutputInput(hostContext,guestContext,addr);
        checkSupersededOutputCamera(hostContext,guestContext,addr);
        try(RoomTls.Server host=RoomTls.Server.start(hostContext,addr,0,"Host","Same story");
            RoomTls.Client guest2=RoomTls.Client.connect(guestContext,addr,host.port(),"Two");
            RoomTls.Client guest3=RoomTls.Client.connect(guestContext,addr,host.port(),"Three");
            RoomTls.Client guest4=RoomTls.Client.connect(guestContext,addr,host.port(),"Four")){
            until(()->host.snapshot().players.size()==4&&
                    guest2.snapshot().players.size()==4&&
                    guest3.snapshot().players.size()==4&&
                    guest4.snapshot().players.size()==4);
            int id2=guest2.snapshot().self,id3=guest3.snapshot().self,id4=guest4.snapshot().self;
            ok(id2!=id3&&id2!=id4&&id3!=id4&&id2>1&&id3>1&&id4>1);
            ok(!guest2.offerHumanInput(1,100,100,1200,true,false));
            ok(host.drainLatestTrustedInputs().isEmpty());
            RoomStoryWire.Ticket story=host.prepareStory(0,0,13);
            until(()->guest2.storyTicket()!=null&&guest3.storyTicket()!=null&&guest4.storyTicket()!=null);
            ok(!guest2.offerHumanInput(1,100,0,0,false,false));
            ok(!host.hostSceneLoaded(0,0,13));
            ok(guest2.acknowledgeSceneLoaded(0,0,13));
            ok(guest3.acknowledgeSceneLoaded(0,0,13));
            ok(guest4.acknowledgeSceneLoaded(0,0,13));
            until(()->host.storyCommitted()&&guest2.storyCommitted()&&guest3.storyCommitted()&&guest4.storyCommitted());
            ok(story.includes(1)&&story.includes(2)&&story.includes(3)&&story.includes(4));
             // Refuse stale/future source reports without reserving sequence 1.
             ok(!guest2.offerScopedOriginalHumanInput(story,1,1000,0,0,0,0,true,true,
                 System.nanoTime()-TimeUnit.MILLISECONDS.toNanos(251)));
             ok(!guest2.offerScopedOriginalHumanInput(story,1,1000,0,0,0,0,true,true,
                 System.nanoTime()+TimeUnit.SECONDS.toNanos(5)));
             ok(!guest2.offerScopedOriginalHumanInput(null,1,1000,0,0,0,0,true,true,System.nanoTime()));
             ok(host.drainLatestTrustedInputs().isEmpty());
             ok(guest2.offerScopedOriginalHumanInput(story,1,-500,150,-12000,18000,-14000,true,false,
                 System.nanoTime()));
             ok(guest3.offerHumanInput(story,1,1000,-1000,18000,0,-32768,false,true));
             ok(guest4.offerHumanInput(story,1,-200,-200,9000,32767,0,true,true));
            ok(!guest2.offerHumanInput(1,0,0,0,false,false));
            Map<Integer,RoomHumanInputWire.Input> received=new HashMap<>();
            Map<Integer,Integer> compactSlots=new HashMap<>();
            until(()->{
                for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs())
                    {ok(RoomTls.remainingInputFreshMs(input.receivedAtMs,input.receivedAtMs+245L)==5);
                     received.put(input.peerId,input.value);
                     compactSlots.put(input.peerId,input.playerSlot);}
                return received.size()==3;
            });
            ok(received.containsKey(id2)&&received.containsKey(id3)&&received.containsKey(id4));
            ok(compactSlots.get(id2)==RoomWire.storySlot(guest2.snapshot(),id2));
            ok(compactSlots.get(id3)==RoomWire.storySlot(guest3.snapshot(),id3));
            ok(compactSlots.get(id4)==RoomWire.storySlot(guest4.snapshot(),id4));
            ok(received.get(id2).matches(story)&&received.get(id3).matches(story)&&received.get(id4).matches(story));
            ok(received.get(id2).moveX==-500&&received.get(id2).fire);
            ok(received.get(id3).moveX==1000&&received.get(id3).jump);
             ok(received.get(id4).moveX==-200&&received.get(id4).fire&&received.get(id4).jump);
             ok(received.get(id2).lookX==18000&&received.get(id2).lookY==-14000);
             ok(received.get(id3).lookX==0&&received.get(id3).lookY==-32768);
             ok(received.get(id4).lookX==32767&&received.get(id4).lookY==0);
             ok(!received.get(id2).jump&&received.get(id2).moveY==150&&received.get(id2).yaw==-12000);
             System.out.println("GUEST_ORIGINAL_PAD_SOURCE_QUEUE_CLOCK_PASS expired/future/null scope rejected before sequence; fresh same sequence and independent controls reach host; synthetic only");
            ok(host.drainLatestTrustedInputs().isEmpty());
            // Ordinary independent release: each guest in turn releases
            // its controls while the other two continue sending held values.
            // Observe each round before the next; no short-edge guarantee.
            RoomTls.Client[] guests={guest2,guest3,guest4};
            int[] ids={id2,id3,id4};
            int[] yaw={-12000,18000,9000};
            for(int released=0;released<guests.length;released++){
                int sequence=2+released;
                int[][] expected=new int[3][6];
                received.clear();
                for(int p=0;p<guests.length;p++){
                    boolean held=p!=released;
                    expected[p]=new int[]{held?100*(p+1):0,held?-80*(p+1):0,
                        held?1200*(p+1):0,held?-1400*(p+1):0,
                        held&&p!=1?1:0,held&&p!=0?1:0};
                    int[] e=expected[p];
                    ok(guests[p].offerHumanInput(story,sequence,e[0],e[1],yaw[p],
                            e[2],e[3],e[4]!=0,e[5]!=0));
                }
                until(()->{
                    for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs()){
                        if(input.value.sequence==sequence){
                            received.put(input.peerId,input.value);
                            ok(compactSlots.get(input.peerId)==input.playerSlot);
                        }
                    }
                    return received.size()==3;
                });
                for(int p=0;p<guests.length;p++){
                    RoomHumanInputWire.Input input=received.get(ids[p]);
                    int[] e=expected[p];
                    ok(input!=null&&input.matches(story)&&input.sequence==sequence&&
                       input.moveX==e[0]&&input.moveY==e[1]&&input.yaw==yaw[p]&&
                       input.lookX==e[2]&&input.lookY==e[3]&&
                       input.fire==(e[4]!=0)&&input.jump==(e[5]!=0));
                }
            }
            System.out.println("HUMAN_INPUT_INDEPENDENT_RELEASE_PASS: three ordinary per-peer held/released rounds on one TLS ticket; SYNTHETIC SOURCE ONLY");
            // Mixed real TLS traffic: each of the three guests sends an
            // independent source sample and neutral control update together.
            // Selection order is covered deterministically above, not by
            // assuming timing of the OS or TLS socket in this integration.
            received.clear();
            Map<Integer,RoomCameraEyeWire.Eye> mixedEyes=new HashMap<>();
            for(int p=0;p<guests.length;p++){
                ok(guests[p].offerOriginalCameraEye(1,100+p,200+p,300+p,10+p,20+p,30+p,yaw[p]));
                ok(guests[p].offerHumanInput(story,5,0,0,yaw[p],0,0,false,false));
            }
            until(()->{
                for(RoomTls.Server.TrustedInput sample:host.drainLatestTrustedInputs())
                    if(sample.value.sequence==5){
                        ok(compactSlots.get(sample.peerId)==sample.playerSlot);
                        received.put(sample.peerId,sample.value);
                    }
                for(RoomTls.Server.TrustedEye eye:host.latestVerifiedCameraEyes())
                    if(eye.camera.sequence==1){
                        ok(compactSlots.get(eye.peerId)==eye.playerSlot);
                        mixedEyes.put(eye.peerId,eye.camera);
                    }
                return received.size()==3&&mixedEyes.size()==3;
            });
            for(int p=0;p<guests.length;p++){
                RoomHumanInputWire.Input neutral=received.get(ids[p]);
                RoomCameraEyeWire.Eye eye=mixedEyes.get(ids[p]);
                ok(neutral!=null&&neutral.matches(story)&&neutral.moveX==0&&neutral.moveY==0&&
                    neutral.lookX==0&&neutral.lookY==0&&!neutral.fire&&!neutral.jump);
                ok(eye!=null&&eye.matches(story)&&eye.bodyXcm==10+p&&eye.bodyYcm==20+p&&
                    eye.bodyZcm==30+p&&eye.yawCentiDeg==yaw[p]);
            }
            System.out.println("GUEST_MIXED_MOTION_TLS_PASS three peers independent neutral input and original-pose values on one exact committed ticket; synthetic only");
            // Send a high-rate burst through one-slot queue. Only newest
            // samples need survive; no socket writes from the caller thread.
            for(int i=6;i<=15;i++)
                ok(guest2.offerHumanInput(i,i*10,0,0,false,false));
            final java.util.concurrent.atomic.AtomicInteger latest=
                new java.util.concurrent.atomic.AtomicInteger();
            until(()->{
                for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs())
                    if(input.peerId==id2)latest.set(input.value.sequence);
                return latest.get()==15;
            });
            // Model dequeue-to-authorization without relying on scheduling
            // or injecting packets into the socket. Exercise the actual
            // writer predicate on the real Client using owned encodings.
            var selectedInput=RoomWire.decode(RoomHumanInputWire.encode(
                story,16,100,0,0,true,false));
            var selectedEye=RoomWire.decode(RoomCameraEyeWire.encode(
                story,2,100,200,300,10,20,30,0));
            ok(guest2.motionFrameCurrentForWrite(selectedInput)&&
               guest2.motionFrameCurrentForWrite(selectedEye));
            ok(guest2.discardPendingOriginalSource(story));
            ok(!guest2.motionFrameCurrentForWrite(selectedInput)&&
               !guest2.motionFrameCurrentForWrite(selectedEye));
            ok(!guest2.offerHumanInput(story,16,100,0,0,0,0,true,false));
            ok(!guest2.offerOriginalCameraEye(story,2,100,200,300,10,20,30,0));
            ok(guest2.storyCommitted()&&story.same(guest2.storyTicket())&&
               host.storyCommitted()&&host.snapshot().players.size()==4);
            ok(guest3.motionFrameCurrentForWrite(selectedInput)&&
               guest3.motionFrameCurrentForWrite(selectedEye));
            ok(guest3.offerHumanInput(story,6,0,0,0,0,0,false,false));
            until(()->{
                for(RoomTls.Server.TrustedInput sample:host.drainLatestTrustedInputs())
                    if(sample.peerId==id3&&sample.value.sequence==6&&sample.value.matches(story))
                        return true;
                return false;
            });
            ok(host.cancelStory());
            until(()->guest2.storyTicket()==null&&guest3.storyTicket()==null&&guest4.storyTicket()==null);
            ok(!guest2.offerHumanInput(16,0,0,0,false,false));
            ok(host.drainLatestTrustedInputs().isEmpty());
            // Restart story with different epoch: duplicate old input can't
            // be accepted by either endpoint, and sequences restart clean.
            RoomStoryWire.Ticket next=host.prepareStory(1,0,14);
            until(()->guest2.storyTicket()!=null&&guest3.storyTicket()!=null&&guest4.storyTicket()!=null);
            ok(!next.same(story));
            ok(!host.hostSceneLoaded(1,0,14));
            ok(guest2.acknowledgeSceneLoaded(1,0,14));
            ok(guest3.acknowledgeSceneLoaded(1,0,14));
            ok(guest4.acknowledgeSceneLoaded(1,0,14));
             until(()->host.storyCommitted()&&guest2.storyCommitted()&&guest3.storyCommitted()&&guest4.storyCommitted());
             ok(!guest2.motionFrameCurrentForWrite(selectedInput)&&
                !guest2.motionFrameCurrentForWrite(selectedEye));
             ok(!guest2.offerHumanInput(story,16,700,0,0,12,34,false,false));
             ok(guest2.motionFrameCurrentForWrite(RoomWire.decode(
                 RoomHumanInputWire.encode(next,1,700,0,0,false,false))));
             ok(guest2.motionFrameCurrentForWrite(RoomWire.decode(
                 RoomCameraEyeWire.encode(next,1,100,200,300,10,20,30,0))));
             ok(guest2.offerOriginalCameraEye(next,1,100,200,300,10,20,30,0));
             ok(guest2.offerHumanInput(1,700,0,0,false,false));
            until(()->{
                for(RoomTls.Server.TrustedInput input:host.drainLatestTrustedInputs())
                    if(input.peerId==id2&&input.value.matches(next))return true;
                return false;
            });
        }
        System.out.println("GUEST_MOTION_RETIREMENT_WRITE_BOUNDARY_PASS exact lifecycle authorization refuses retired dequeued values and new offers, other guest and next ticket remain eligible; synthetic only");
        System.out.println("HUMAN_INPUT_TLS_PASS: 3 real encrypted guests, 3 distinct authenticated identities, committed story/scene binding, conflated movement, abort/restart");
        System.out.println("NO BLACK gameplay scene, actual player input sampling, NPC model, host actor writes, quest or shared-world motion");
    }
}
