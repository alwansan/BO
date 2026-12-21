// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.cert.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import javax.net.ssl.*;

/** Bounded real TLS lobby. No game objects, engine calls, or simulated players. */
public final class RoomTls {
    private RoomTls() {}
    private static final AtomicInteger THREAD_ID=new AtomicInteger();
    private static final SecureRandom RANDOM=new SecureRandom();
    static final long INPUT_FRESH_MS=250L;
    // The ORIGINAL RoomSession stage observation has a three-second
    // lifetime. Preserve its local monotonic stamp into READY admission;
    // taking a fresh stamp under the TLS lock would renew stale evidence.
    static boolean originalReadySourceFresh(long sourceAtNs,long atNs){
        long age=atNs-sourceAtNs;
        return sourceAtNs!=0&&age>=0&&age<=3000000000L;
    }
    // Host receipt domain; the selection and the eventual reconciliation
    // must both honor the original camera sample's unchanged lifetime.
    static boolean cameraReceiptFresh(long receivedAtNs,long atNs){
        return receivedAtNs>0&&atNs>=receivedAtNs&&
            atNs-receivedAtNs<=300000000L;
    }
    // Same host monotonic millisecond domain as TrustedInput.receivedAtMs.
    // Only a bounded remaining duration crosses JNI, never an absolute
    // timestamp from a different language or a guest-supplied clock.
    static int remainingInputFreshMs(long receivedAtMs,long atMs){
        if(atMs<receivedAtMs)return -1;
        long age=atMs-receivedAtMs;
        return age<0||age>INPUT_FRESH_MS?-1:(int)(INPUT_FRESH_MS-age);
    }
    // Heartbeat replies are control FIFO producers too. Use the same
    // host monitor as roster/PREPARE/COMMIT/event capacity checks and offers.
    // Only the writer removes entries independently; no socket I/O here.
    static boolean offerHostHeartbeat(Object monitor,ArrayBlockingQueue<byte[]> outbound,
                                      byte[] frame){
        synchronized(monitor){return outbound.offer(frame);}
    }
    // Single peer writer. Wake for a new world without spending a control
    // slot or interrupting TLS. Never acquire Server.lock under this monitor.
    static final class HostControlQueue extends ArrayBlockingQueue<byte[]> {
        private static final long serialVersionUID=1L;
        HostControlQueue(){super(8);}
        @Override public synchronized boolean offer(byte[] frame){
            if(!super.offer(frame))return false;
            notifyAll();
            return true;
        }
        synchronized void worldPublished(){notifyAll();}
        synchronized byte[] awaitControl(AtomicReference<?> latest,long timeoutMs)
                throws InterruptedException {
            if(timeoutMs<=0)throw new IllegalArgumentException("Invalid writer timeout");
            if(isEmpty()&&latest.get()==null)wait(timeoutMs);
            // A timeout or spurious wake also permits the normal bounded
            // NPC/objective cycle. Selection under Server.lock rechecks FIFO.
            return poll();
        }
    }
    // Do not consume an unselected human world publication on behalf of
    // a pending control. All control offers and world publication use
    // this monitor; the worker may independently remove control frames.
    static <T> T takeHostWorldFrame(Object monitor,ArrayBlockingQueue<byte[]> outbound,
                                     AtomicReference<T> latest){
        synchronized(monitor){return outbound.isEmpty()?latest.getAndSet(null):null;}
    }
    // A host publication's age is shared across independent peer slots.
    // Replacing/selecting the reference does not start a new local lifetime.
    // For original host world values this includes Java-side preparation
    // since the captured eye/feet callback. For generic transport fixtures
    // it starts at publication. Neither is a bound on TLS socket travel.
    static final class HostWorldPublication {
        final byte[] frame;
        private final long publishedAtNs;
        HostWorldPublication(byte[] frame,long publishedAtNs){
            this.frame=frame;this.publishedAtNs=publishedAtNs;
        }
        boolean freshAt(long atNs){
            long age=atNs-publishedAtNs;
            return age>=0&&age<=TimeUnit.MILLISECONDS.toNanos(350);
        }
    }
    private static long now(){return System.nanoTime()/1_000_000L;}
    // Single writer per lane. Compare consecutive publications on the
    // same local clock only; never infer transit latency from two devices.
    static final class PairWorldCadence {
        private RoomStoryWire.Ticket reported;
        private long lastReport;
        private int reports;
        boolean gap(RoomStoryWire.Ticket ticket,RoomWorldSnapshotWire.Snapshot previous,
                    long previousMs,long currentMs){
            return exceeds(ticket,previous,previousMs,currentMs,350L,2000L);
        }
        // Preserve host capture precision at the same boundary as currentPublishedEyeWorld.
        boolean sourceGapNs(RoomStoryWire.Ticket ticket,RoomWorldSnapshotWire.Snapshot previous,
                            long previousNs,long currentNs){
            return exceeds(ticket,previous,previousNs,currentNs,350_000_000L,2_000_000_000L);
        }
        private boolean exceeds(RoomStoryWire.Ticket ticket,RoomWorldSnapshotWire.Snapshot previous,
                                 long earlier,long later,long limit,long interval){
            if(ticket==null||ticket.participants!=3||
               previous==null||!previous.matches(ticket)||earlier<=0||
               later<=earlier||later-earlier<=limit)return false;
            // A gap during launch must not hide one during movement. Sample
            // only actual consecutive gaps, never refresh the world itself.
            if(ticket.same(reported)){
                if(reports>=360||later-lastReport<interval)return false;
            }else{
                reported=ticket;
                reports=0;
            }
            lastReport=later;
            reports++;
            return true;
        }
    }
    private static byte[] nonce(){byte[] b=new byte[16];RANDOM.nextBytes(b);return b;}
    // Fixed, non-sensitive event codes ONLY; no peer/user/network/secret data.
    private static void safeEvent(java.util.function.Consumer<String> sink,String code){
        if(sink!=null)try{sink.accept(code);}catch(RuntimeException ignored){}
    }
    private static Thread thread(Runnable work){Thread t=new Thread(work,"bo-room-"+THREAD_ID.incrementAndGet());t.setDaemon(true);return t;}
    private static void closeSocket(Socket s){try{s.close();}catch(IOException ignored){}}
    private static String[] protocols(String[] supported)throws IOException{
        List<String> result=new ArrayList<>();
        for(String wanted:new String[]{"TLSv1.3","TLSv1.2"})for(String s:supported)if(s.equals(wanted))result.add(s);
        if(result.isEmpty())throw new IOException("TLS 1.2 or later required");return result.toArray(new String[0]);
    }
    public static SSLContext pinnedContext(byte[] expected)throws GeneralSecurityException{
        if(expected==null||expected.length!=32)throw new IllegalArgumentException("Full SHA-256 certificate pin required");
        final byte[] fingerprint=expected.clone();
        X509TrustManager trust=new X509TrustManager(){
            public X509Certificate[] getAcceptedIssuers(){return new X509Certificate[0];}
            public void checkClientTrusted(X509Certificate[] chain,String auth)throws CertificateException{throw new CertificateException("Not a client CA");}
            public void checkServerTrusted(X509Certificate[] chain,String auth)throws CertificateException{
                if(chain==null||chain.length<1||chain.length>8)throw new CertificateException("Bad certificate chain");
                chain[0].checkValidity();
                try{if(!MessageDigest.isEqual(fingerprint,MessageDigest.getInstance("SHA-256").digest(chain[0].getEncoded())))
                    throw new CertificateException("Host fingerprint mismatch");}
                catch(NoSuchAlgorithmException e){throw new CertificateException(e);}
            }
        };
        SSLContext ctx=SSLContext.getInstance("TLS");ctx.init(null,new TrustManager[]{trust},RANDOM);return ctx;
    }
    public static final class Rejected extends IOException {
        private static final long serialVersionUID=1L;
        public final int reason;
        Rejected(int reason){super("Room rejected request ("+reason+")");this.reason=reason;}
    }
    // One immutable lifecycle observation, not a new wire message.
    static final class StoryProgress {
        final RoomStoryWire.Ticket ticket;
        final boolean committed;
        final int readyMask; // -1: unavailable (including every guest)
        final boolean guestReadyQueued,guestReadyRetired;
        private StoryProgress(RoomStoryWire.Ticket ticket,boolean committed,int readyMask){
            this(ticket,committed,readyMask,false,false);
        }
        private StoryProgress(RoomStoryWire.Ticket ticket,boolean committed,int readyMask,
                              boolean guestReadyQueued,boolean guestReadyRetired){
            this.ticket=ticket;this.committed=committed;this.readyMask=readyMask;
            this.guestReadyQueued=guestReadyQueued;this.guestReadyRetired=guestReadyRetired;
        }
    }
    // Caller holds the transport's lifecycle monitor. No socket I/O:
    // pack a pending plan using one ticket, roster and COMMIT observation.
    private static int[] packPendingFrontendPlan(RoomStoryWire.Ticket ticket,
            boolean committed,RoomWire.State roster,boolean hosting,boolean firstStageOnly){
        final int[] empty=new int[8];
        if(ticket==null||committed||roster==null||ticket.sceneEpoch<=0||
           ticket.mission<0||ticket.mission>7||ticket.stage<0||ticket.stage>15||
           (firstStageOnly&&(ticket.mission!=0||ticket.stage!=1))||
           (ticket.participants!=3&&ticket.participants!=7&&ticket.participants!=15)||
           roster.players.size()!=Integer.bitCount(ticket.participants)||
           roster.revision!=ticket.rosterRevision||
           !MessageDigest.isEqual(roster.session,ticket.session()))return empty;
        int self=RoomWire.storySlot(roster,roster.self);
        if(self<1||self>4||!ticket.includes(self)||
           (hosting?self!=1:self==1))return empty;
        return new int[]{ticket.sceneEpoch,ticket.mission,ticket.stage,
            (int)ticket.rosterRevision,(int)(ticket.token>>>32),
            (int)ticket.token,self,ticket.participants};
    }
    /**
     * Receive-side tombstones for ONE authenticated socket, under Server.lock.
     * A retired packet can never become gameplay or READY. The opposite TLS
     * direction has no ordering with ABORT, so a small, time-bounded history
     * lets previously eligible frames finish in flight without leaving the
     * room. Unknown, replayed or never-eligible frames remain protocol errors.
     */
    static final class RetiredPeerIngress {
        static final int MAX_TICKETS=4;
        static final long GRACE_MS=5000L;
        private static final class Entry {
            final RoomStoryWire.Ticket ticket;
            final boolean committed;
            final long retiredAt;
            boolean readyReceived;
            int inputSequence,eyeSequence;
            Entry(RoomStoryWire.Ticket ticket,boolean committed,boolean readyReceived,
                  int inputSequence,int eyeSequence,long retiredAt){
                this.ticket=ticket;this.committed=committed;this.readyReceived=readyReceived;
                this.inputSequence=inputSequence;this.eyeSequence=eyeSequence;this.retiredAt=retiredAt;
            }
        }
        private final Deque<Entry> entries=new ArrayDeque<>(MAX_TICKETS);
        private void prune(long at){
            for(Iterator<Entry> it=entries.iterator();it.hasNext();){
                Entry e=it.next();
                if(at<e.retiredAt||at-e.retiredAt>GRACE_MS)it.remove();
            }
        }
        void remember(RoomStoryWire.Ticket ticket,boolean committed,boolean readyReceived,
                      int inputSequence,int eyeSequence,long at){
            if(ticket==null)return;
            prune(at);
            for(Entry e:entries)if(e.ticket.same(ticket))return;
            if(entries.size()==MAX_TICKETS)entries.removeFirst();
            entries.addLast(new Entry(ticket,committed,readyReceived,inputSequence,eyeSequence,at));
        }
        boolean discardReady(RoomStoryWire.Ticket ready,long at){
            prune(at);
            for(Entry e:entries)if(e.ticket.same(ready)){
                if(e.committed||e.readyReceived)return false;
                e.readyReceived=true;return true;
            }
            return false;
        }
        boolean discardInput(RoomHumanInputWire.Input input,long at){
            prune(at);
            for(Entry e:entries)if(input.matches(e.ticket)){
                if(!e.committed||input.sequence<=e.inputSequence)return false;
                e.inputSequence=input.sequence;return true;
            }
            return false;
        }
        boolean discardEye(RoomCameraEyeWire.Eye eye,long at){
            prune(at);
            for(Entry e:entries)if(eye.matches(e.ticket)){
                if(!e.committed||eye.sequence<=e.eyeSequence)return false;
                e.eyeSequence=eye.sequence;return true;
            }
            return false;
        }
    }
    public static final class Server implements AutoCloseable {
        private final SSLServerSocket listener;
        private final Thread acceptor;
        private final ThreadPoolExecutor workers;
        private final ScheduledExecutorService ticker;
        private final Set<SSLSocket> sockets=ConcurrentHashMap.newKeySet();
        private final ConcurrentMap<SSLSocket,Long> pending=new ConcurrentHashMap<>();
        private final Map<Integer,Peer> peers=new LinkedHashMap<>();

        private final Object lock=new Object();
        private volatile java.util.function.Consumer<String> safeEventSink;
        public void setSafeEventSink(java.util.function.Consumer<String> sink){safeEventSink=sink;}
        private void record(String code){safeEvent(safeEventSink,code);}
        private final byte[] session=nonce();
        private final String host,room;
        private int nextId=2;
        private long revision=1;
        private volatile boolean closed;
        // The compact story masks use order within the CURRENT roster rather
        // than RoomWire.Player.id (which never reuses its numeric room ID).
        private RoomStoryWire.Ticket story;
        private final Map<Integer,Integer> storySlots=new HashMap<>();
        private int storyReadyMask;
        private boolean storyCommitted;
        private int lastWorldSnapshotTick,lastNpcSnapshotTick,lastObjectEventSequence,lastObjectEventTick;
        private long lastObjectiveSequence;
        // A maximum-size table takes 158 parts. A bounded burst avoids
        // paying the 20ms control poll for each part, but yields to world
        // and NPC lanes each cycle and rechecks controls for every part.
        static final int OBJECTIVE_PARTS_PER_CYCLE=8;
        // Production uses only the host's monotonic clock. The package-private
        // start overload permits a deterministic queue-age fixture.
        private final java.util.function.LongSupplier objectiveClock;

        // An unstarted NPC publication is latest-only. Once its first
        // part is selected, its remaining part belongs to that peer until
        // sent, expired, or the exact story is retired. Both parts share
        // the immutable local timestamp (original Java source entry, otherwise
        // fixture publication), never a selection time.
        static final class NpcPublication {
            final RoomStoryWire.Ticket ticket;
            final byte[] first, second;
            private final long publishedAtNs;
            NpcPublication(RoomStoryWire.Ticket ticket,byte[] first,byte[] second,long publishedAtNs){
                this.ticket=ticket;this.first=first;this.second=second;
                this.publishedAtNs=publishedAtNs;
            }
            boolean freshAt(long atNs){
                long age=atNs-publishedAtNs;
                return age>=0&&age<=TimeUnit.MILLISECONDS.toNanos(350);
            }
        }
        private static final class NpcPart {
            final NpcPublication publication;
            final byte[] frame;
            final boolean firstOfPair,continuation;
            NpcPart(NpcPublication publication,boolean continuation){
                this.publication=publication;this.continuation=continuation;
                frame=continuation?publication.second:publication.first;
                firstOfPair=!continuation&&publication.second!=null;
            }
        }
        // Caller holds Server.lock. No socket write occurs here. Controls
        // always win before selection, including the story COMMIT/ABORT FIFO.
        private NpcPart selectNpcPartLocked(Peer p,boolean continuationOnly){
            if(closed||story==null||!storyCommitted||revision!=story.rosterRevision||
               p.dead.get()||p.stopRequested||!p.outbound.isEmpty())return null;
            NpcPublication pending=p.npcContinuation;
            if(pending!=null){
                p.npcContinuation=null;
                if(pending.ticket.same(story))return new NpcPart(pending,true);
            }
            if(continuationOnly)return null;
            NpcPublication latest=p.latestNpc;
            p.latestNpc=null;
            if(latest==null||!latest.ticket.same(story))return null;
            if(latest.second!=null)p.npcContinuation=latest;
            return new NpcPart(latest,false);
        }
        // One immutable publication may be shared by three peers. Each peer
        // has its own cursor; parts never occupy the eight-entry control FIFO.
        static final class ObjectivePublication {
            // Independent host queue budget, from original Java source entry
            // or generic fixture publication. Not the receiver assembly or
            // completion-consumption deadline. No renewal by cursor movement.
            static final long QUEUE_TTL_NS=TimeUnit.SECONDS.toNanos(15);
            final RoomStoryWire.Ticket ticket;
            final RoomObjectiveChunks.EncodedSnapshot chunks;
            final long publishedAtNs;
            ObjectivePublication(RoomStoryWire.Ticket ticket,
                                 RoomObjectiveChunks.EncodedSnapshot chunks,long publishedAtNs){
                this.ticket=ticket;this.chunks=chunks;this.publishedAtNs=publishedAtNs;
            }
            boolean freshAt(long atNs){
                long age=atNs-publishedAtNs;
                return age>=0&&age<=QUEUE_TTL_NS;
            }
        }
        // Pre-JOIN handshake diagnostics only; never store PINs or peer identities.
        private volatile String handshakeFailureKind="none";
        public String handshakeFailureKind(){return handshakeFailureKind;}
        // Every identity comes from the TLS socket, never a network payload.
        public static final class TrustedInput {
            public final int peerId; // authenticated socket's raw wire ID
            public final int playerSlot; // story roster ordinal 2..4
            public final RoomHumanInputWire.Input value;
            // Host monotonic receive time, not a guest-supplied timestamp.
            final long receivedAtMs;
            private TrustedInput(int wireId,int slot,RoomHumanInputWire.Input value,long receivedAtMs){
                peerId=wireId;playerSlot=slot;this.value=value;
                this.receivedAtMs=receivedAtMs;
            }
        }
        public static final class TrustedEye {
            public final int peerId;
            public final int playerSlot;
            public final RoomCameraEyeWire.Eye camera;
            // Host monotonic time at validated receive, never the guest clock
            // or the later game-thread poll time.
            final long receivedAtNs;
            private TrustedEye(int wireId,int slot,RoomCameraEyeWire.Eye value,long receivedAtNs){
                peerId=wireId;playerSlot=slot;camera=value;this.receivedAtNs=receivedAtNs;
            }
        }
        /** Non-consuming, fresh source-origin samples from authenticated TLS sockets. */
        public List<TrustedEye> latestVerifiedCameraEyes(){
            synchronized(lock){
                if(closed||story==null||!storyCommitted||
                   revision!=story.rosterRevision)return Collections.emptyList();
                List<TrustedEye> result=new ArrayList<>(3);
                long at=System.nanoTime();
                for(Peer p:peers.values()){
                    RoomCameraEyeWire.Eye eye=p.latestEye;
                    if(eye!=null&&!p.dead.get()&&eye.matches(story)&&
                       storySlots.containsKey(p.id)&&
                       cameraReceiptFresh(p.latestEyeAtNs,at))
                        result.add(new TrustedEye(p.id,storySlots.get(p.id),eye,
                                                  p.latestEyeAtNs));
                }
                return result;
            }
        }
        /**
         * Only a VERIFIED host BLACK game-thread callback can supply real
         * original actor positions. Game thread never writes to a socket.
         */
        public boolean offerWorldSnapshot(int tick,
                 List<RoomWorldSnapshotWire.Avatar> avatars)throws IOException{
            return offerWorldSnapshot(null,tick,avatars);
        }
        boolean offerWorldSnapshot(RoomStoryWire.Ticket expected,int tick,
                 List<RoomWorldSnapshotWire.Avatar> avatars)throws IOException{
            return queueWorldSnapshot(expected,tick,avatars,null)!=null;
        }
        // Original source caller supplies the SAME local monotonic stamp
        // used by its own host presentation. No guest time or wire field.
        RoomWorldSnapshotWire.Snapshot offerOriginalWorldSnapshot(RoomStoryWire.Ticket expected,int tick,
                 List<RoomWorldSnapshotWire.Avatar> avatars,long sourceAtNs)throws IOException{
            return expected==null?null:queueWorldSnapshot(expected,tick,avatars,sourceAtNs);
        }
        private RoomWorldSnapshotWire.Snapshot queueWorldSnapshot(RoomStoryWire.Ticket expected,int tick,
                 List<RoomWorldSnapshotWire.Avatar> avatars,Long sourceAtNs)throws IOException{
            synchronized(lock){
                if(closed||story==null||!storyCommitted||
                   (expected!=null&&!expected.same(story))||
                   revision!=story.rosterRevision||tick<=lastWorldSnapshotTick)
                    return null;
                RoomWorldSnapshotWire.Snapshot snap=
                    RoomWorldSnapshotWire.create(story,tick,avatars);
                // Avatar IDs belong to exact compact story slots, unlike
                // increasing TLS wire IDs after a peer disconnects.
                int seen=0;
                for(RoomWorldSnapshotWire.Avatar a:snap.avatars){
                    if(a.playerId<1||a.playerId>4||
                       !story.includes(a.playerId))
                        throw new IOException("Non-story player in host snapshot");
                    seen|=1<<(a.playerId-1);
                }
                if(seen!=story.participants)
                    throw new IOException("Incomplete compact story snapshot");
                byte[] wire=RoomWorldSnapshotWire.encode(snap);
                final long checkedAt=System.nanoTime();
                HostWorldPublication publication=new HostWorldPublication(wire,
                    sourceAtNs==null?checkedAt:sourceAtNs);
                // Preparation/encoding or waiting for the monitor must not
                // give old original host values a new 350ms queue lifetime.
                if(!publication.freshAt(checkedAt))return null;
                lastWorldSnapshotTick=tick;
                for(Peer peer:peers.values())
                    if(!peer.dead.get()){
                        peer.latestWorldFrame.set(publication);
                        peer.outbound.worldPublished();
                    }
                // Host presentation must use the immutable value encoded above.
                return snap;
            }
        }
        // A real ORIGINAL host-source sample: <=32 NPC values, one or
        // two latest-only TLS chunks. Socket writes stay off game thread.
        public boolean offerNpcWorld(int tick,List<RoomNpcWorldWire.Npc> npcs)
                throws IOException {
            return offerNpcWorld(null,tick,npcs,null);
        }
        // Scoped fixture retains publication-clock semantics.
        boolean offerOriginalNpcWorld(RoomStoryWire.Ticket expected,int tick,
                 List<RoomNpcWorldWire.Npc> npcs)throws IOException{
            return expected!=null&&offerNpcWorld(expected,tick,npcs,null);
        }
        // Original producer supplies one captured local clock for both chunks.
        boolean offerOriginalNpcWorld(RoomStoryWire.Ticket expected,int tick,
                 List<RoomNpcWorldWire.Npc> npcs,long sourceAtNs)throws IOException{
            return expected!=null&&offerNpcWorld(expected,tick,npcs,sourceAtNs);
        }
        private boolean offerNpcWorld(RoomStoryWire.Ticket expected,int tick,
                 List<RoomNpcWorldWire.Npc> npcs,Long sourceAtNs)throws IOException{
            synchronized(lock){
                if(closed||story==null||!storyCommitted||
                   (expected!=null&&!story.same(expected))||
                   revision!=story.rosterRevision||tick<=lastNpcSnapshotTick)
                    return false;
                List<RoomNpcWorldWire.Chunk> chunks=
                    RoomNpcWorldWire.split(story,tick,npcs);
                byte[] first=RoomNpcWorldWire.encode(chunks.get(0));
                byte[] second=chunks.size()==2?
                    RoomNpcWorldWire.encode(chunks.get(1)):null;
                final long checkedAt=System.nanoTime();
                NpcPublication publication=new NpcPublication(story,first,second,
                    sourceAtNs==null?checkedAt:sourceAtNs);
                // Reject before changing the tick or either peer slot.
                // Both chunks keep the same stamp at the writer boundary.
                if(!publication.freshAt(checkedAt))return false;
                lastNpcSnapshotTick=tick;
                for(Peer p:peers.values())if(!p.dead.get()){
                    p.latestNpc=publication;
                }
                return true;
            }
        }
        /**
         * Host-origin detached objective values for this exact COMMIT. This
         * method performs bounded copying/encoding only, never socket I/O.
         * A live producer still needs independent original-engine provenance;
         * the transport test supplies explicitly synthetic records.
         */
        public boolean offerObjectiveSnapshot(RoomStoryWire.Ticket exact,
                  long sequence,byte[] records)throws IOException{
            return offerObjectiveSnapshot(exact,sequence,records,null);
        }
        // The production original adapter supplies a local monotonic stamp.
        boolean offerOriginalObjectiveSnapshot(RoomStoryWire.Ticket exact,
                  long sequence,byte[] records,long sourceAtNs)throws IOException{
            return offerObjectiveSnapshot(exact,sequence,records,sourceAtNs);
        }
        private boolean offerObjectiveSnapshot(RoomStoryWire.Ticket exact,
                  long sequence,byte[] records,Long sourceAtNs)throws IOException{
            synchronized(lock){
                if(closed||story==null||!storyCommitted||exact==null||
                   !story.same(exact)||revision!=story.rosterRevision||
                   sequence<=lastObjectiveSequence)return false;
                for(Peer p:peers.values())
                    if(p.dead.get()||p.stopRequested)return false;
                RoomObjectiveChunks.EncodedSnapshot chunks=
                    RoomObjectiveChunks.encode(story,sequence,records);
                final long checkedAt=objectiveClock.getAsLong();
                ObjectivePublication publication=new ObjectivePublication(story,chunks,
                    sourceAtNs==null?checkedAt:sourceAtNs);
                if(!publication.freshAt(checkedAt))return false;
                lastObjectiveSequence=sequence;
                for(Peer p:peers.values()){
                    // An identical periodic source refresh must not restart
                    // an unfinished multipart transfer. Retain the old serial
                    // and cursor for THIS peer; serials may skip. Once its
                    // last part is selected, a later offer refreshes normally.
                    if(p.objective!=null&&p.objective.ticket.same(story)&&
                       p.objective.freshAt(checkedAt)&&
                       p.objective.chunks.sameRecords(publication.chunks))continue;
                    p.objective=publication;p.objectivePart=0;
                }
                return true;
            }
        }
        /** Host-only, source-ticket-verified event fanout. Never silently
         * drop an event or let a GUEST announce a world mutation. */
        public boolean offerObjectEvent(RoomObjectEventWire.Event evt)throws IOException{
            synchronized(lock){
                if(closed||story==null||!storyCommitted||
                   revision!=story.rosterRevision||evt==null||
                   !evt.matches(story)||lastObjectEventSequence==Integer.MAX_VALUE||
                   (evt.sequence!=lastObjectEventSequence+1||
                   evt.tick<lastObjectEventTick))return false;
                byte[] frame=RoomObjectEventWire.encode(evt);
                for(Peer p:peers.values()){
                    if(p.dead.get()||p.stopRequested||p.outbound.remainingCapacity()<1){
                        abortStoryLocked();
                        throw new IOException("Original object event fanout blocked");
                    }
                }
                for(Peer p:peers.values())if(!p.outbound.offer(frame)){
                    abortStoryLocked();
                    throw new IOException("Original object event fanout failed");
                }
                lastObjectEventSequence=evt.sequence;
                lastObjectEventTick=evt.tick;
                return true;
            }
        }
        boolean offerOriginalPartDepletion(RoomStoryWire.Ticket ticket,long key,int part,
                int count,int definition,int healthBits)throws IOException{
            synchronized(lock){
                if(lastObjectEventSequence==Integer.MAX_VALUE)return false;
                int sequence=lastObjectEventSequence+1;
                // Keep the event stream's tick nondecreasing if a previous
                // publisher supplied a larger original tick.
                return offerObjectEvent(RoomObjectEventWire.depletedPart(
                    ticket,sequence,Math.max(sequence,lastObjectEventTick),key,
                    part,count,definition,healthBits));
            }
        }
        public List<TrustedInput> drainLatestTrustedInputs(){
            return drainLatestTrustedInputs(null);
        }
        List<TrustedInput> drainLatestTrustedInputs(RoomStoryWire.Ticket expected){
            synchronized(lock){
                if(closed||story==null||!storyCommitted||revision!=story.rosterRevision||
                   (expected!=null&&!story.same(expected)))
                    return Collections.emptyList();
                List<TrustedInput> result=new ArrayList<>(3);
                long at=now();
                for(Peer peer:peers.values()){
                    RoomHumanInputWire.Input input=peer.latestInput;
                    peer.latestInput=null;
                    if(input!=null&&!peer.dead.get()&&input.matches(story)&&
                       at>=peer.latestInputAt&&at-peer.latestInputAt<=INPUT_FRESH_MS&&
                       storySlots.containsKey(peer.id))
                        result.add(new TrustedInput(peer.id,storySlots.get(peer.id),input,peer.latestInputAt));
                }
                return result;
            }
        }
        private final class Peer {
            final int id;final String name;final byte[] echo;final SSLSocket socket;
            final HostControlQueue outbound=new HostControlQueue();
            volatile long lastSeen=now();
            volatile Thread writer;
            final AtomicReference<HostWorldPublication> latestWorldFrame=new AtomicReference<>();
            // Writer-owned, at most one coarse expiry notification per socket.
            boolean reportedExpiredWorld,reportedExpiredNpc,reportedExpiredNpcContinuation,
                    reportedExpiredObjective,reportedObjectiveBurst;
            // Both references are guarded by Server.lock: at most one
            // latest unstarted publication and one selected pair remainder.
            NpcPublication latestNpc,npcContinuation;
            // Guarded by Server.lock. A changed offer replaces both as one
            // operation; identical content retains the unfinished cursor.
            // An already-selected frame stays before ABORT on this peer's
            // single writer, never after it.
            ObjectivePublication objective;
            int objectivePart;
            volatile boolean stopRequested;
            // Never shared across sockets or carried into a rejoin.
            final RetiredPeerIngress retiredIngress=new RetiredPeerIngress();
            int lastInputSequence;
            int lastEyeSequence;
            RoomCameraEyeWire.Eye latestEye;
            long latestEyeAtNs;
            RoomHumanInputWire.Input latestInput;
            long latestInputAt;
            final AtomicBoolean dead=new AtomicBoolean();
            Peer(int id,RoomWire.Join join,SSLSocket socket){this.id=id;this.name=join.name;this.echo=join.nonce.clone();this.socket=socket;}
            void send(byte[] data){
                // Called by the reader for PONG, outside Server.lock.
                // Closing a saturated peer must also happen outside that lock.
                if(!dead.get()&&!offerHostHeartbeat(lock,outbound,data))stop();
            }
            void stop(){if(dead.compareAndSet(false,true)){closeSocket(socket);Thread t=writer;if(t!=null)t.interrupt();}}
        }
        public static Server start(SSLContext ctx,InetAddress bind,int port,String host,String room)throws IOException{
            return new Server(ctx,bind,port,host,room,System::nanoTime);
        }
        static Server start(SSLContext ctx,InetAddress bind,int port,String host,String room,
                            java.util.function.LongSupplier objectiveClock)throws IOException{
            return new Server(ctx,bind,port,host,room,objectiveClock);
        }
        private Server(SSLContext ctx,InetAddress bind,int port,String host,String room,
                       java.util.function.LongSupplier objectiveClock)throws IOException{
            this.objectiveClock=Objects.requireNonNull(objectiveClock);
            this.host=RoomWire.name(host);this.room=RoomWire.name(room);
            if(bind==null||port<0||port>65535)throw new IOException("Invalid listener address");
            listener=(SSLServerSocket)ctx.getServerSocketFactory().createServerSocket();
            try{// Rebind quickly after owner Host/Leave/Host without waiting for
                // lingering TCP TIME_WAIT endpoints; still reject concurrent LISTEN.
                listener.setReuseAddress(true);
                listener.setEnabledProtocols(protocols(listener.getSupportedProtocols()));
                // On some Android/Linux TCP stacks a just-stopped room can
                // briefly leave its endpoint non-bindable despite reuseaddr.
                // Retry a FIXED private-room port for at most 1.5s on this
                // worker; never silently downgrade to another host/port.
                for(int attempts=0;;attempts++)try{
                    listener.bind(new InetSocketAddress(bind,port),8);break;
                }catch(BindException occupied){
                    if(port==0||attempts>=30)throw occupied;
                    try{Thread.sleep(50);}
                    catch(InterruptedException interrupt){
                        Thread.currentThread().interrupt();
                        throw new IOException("Host listener bind interrupted",interrupt);
                    }
                }}
            catch(IOException|RuntimeException e){try{listener.close();}catch(IOException ignored){}throw e;}
            workers=new ThreadPoolExecutor(6,6,0,TimeUnit.SECONDS,new ArrayBlockingQueue<>(8),RoomTls::thread);
            ticker=Executors.newSingleThreadScheduledExecutor(RoomTls::thread);
            acceptor=thread(this::accept);acceptor.start();ticker.scheduleAtFixedRate(this::tick,500,500,TimeUnit.MILLISECONDS);
        }
        public int port(){return listener.getLocalPort();}
        public boolean isRunning(){return !closed;}
        public RoomStoryWire.Ticket storyTicket(){synchronized(lock){return story;}}
        public boolean storyCommitted(){synchronized(lock){return story!=null&&storyCommitted;}}
        StoryProgress storyProgress(){
            synchronized(lock){
                if(closed||story==null||revision!=story.rosterRevision)
                    return new StoryProgress(null,false,-1);
                return new StoryProgress(story,storyCommitted,storyReadyMask);
            }
        }
        int[] firstStageFrontendPlan(){
            synchronized(lock){
                // A pending room is not a pending launch for a locally READY host.
                if(closed||story==null||storyCommitted||(storyReadyMask&1)!=0)return new int[8];
                try{return packPendingFrontendPlan(story,storyCommitted,snapshot(),true,true);}
                catch(IOException unavailable){return new int[8];}
            }
        }
        /** A false hostSceneLoaded() may mean WAITING for guests, not
         * rejection. Check the original host READY bit under same lock.
         * Exact ticket identity avoids attributing an old ready after abort.
         */
        public boolean hostLocalStageReady(RoomStoryWire.Ticket exact){
            synchronized(lock){
                return !closed&&story!=null&&exact!=null&&
                    story.same(exact)&&revision==story.rosterRevision&&
                    (storyReadyMask&1)!=0;
            }
        }
        /**
         * Only a future VERIFIED game-thread mission-choice hook may invoke
         * this. The network must never trigger BLACK's scene loader itself.
         */
        public RoomStoryWire.Ticket prepareStory(int mission,int stage,int epoch)throws IOException{
            synchronized(lock){
                if(closed||story!=null||peers.isEmpty()||peers.size()>3)
                    throw new IOException("Story unavailable or already prepared");
                List<RoomWire.Player> roster=players();
                int mask=(1<<roster.size())-1; // host is slot1; 1..3 guests
                long token;
                do{token=RANDOM.nextLong()&Long.MAX_VALUE;}while(token==0);
                RoomStoryWire.Ticket ticket=new RoomStoryWire.Ticket(session,token,revision,
                    mission,stage,epoch,mask);
                byte[] prepare=RoomStoryWire.encode(RoomWire.STORY_PREPARE,ticket);
                // Reserve two frames (fresh roster then prepare) atomically
                // under the same lock as the periodic roster sender.
                for(Peer peer:peers.values())
                    if(peer.dead.get()||peer.stopRequested||peer.outbound.remainingCapacity()<2)
                        throw new IOException("Peer cannot accept story prepare");
                Map<Integer,Integer> slots=new HashMap<>();
                for(int index=1;index<roster.size();index++)
                    slots.put(roster.get(index).id,index+1);
                for(Peer peer:peers.values()){
                    if(!peer.outbound.offer(state(RoomWire.ROSTER,peer.id,peer.echo))||
                       !peer.outbound.offer(prepare))
                        throw new IOException("Peer story prepare queue unexpectedly filled");
                }
                story=ticket;storyReadyMask=0;storyCommitted=false;
                lastWorldSnapshotTick=lastNpcSnapshotTick=lastObjectEventSequence=lastObjectEventTick=0;
                lastObjectiveSequence=0;
                for(Peer p:peers.values()){
                    p.lastInputSequence=0;p.latestInput=null;p.latestWorldFrame.set(null);p.latestNpc=null;p.npcContinuation=null;
                    p.lastEyeSequence=0;p.latestEye=null;p.latestEyeAtNs=0;
                    p.objective=null;p.objectivePart=0;
                }
                storySlots.clear();storySlots.putAll(slots);
                record("STORY_HOST_PREPARED");
                return ticket;
            }
        }
        // A first-stage lobby request is based on one roster snapshot.
        // Reject a changed revision before any PREPARE or fresh roster is
        // queued. The nested monitor is reentrant; membership cannot change
        // between this check and prepareStory's queue admission.
        RoomStoryWire.Ticket prepareStoryForRoster(int mission,int stage,int epoch,
                                                   long expectedRevision)throws IOException{
            synchronized(lock){
                if(expectedRevision<=0||revision!=expectedRevision)
                    throw new IOException("Story roster changed");
                return prepareStory(mission,stage,epoch);
            }
        }
        /** Stage unload, peer departure or owner cancellation. NOT a game reset. */
        public boolean cancelStory(){
            synchronized(lock){
                if(closed||story==null)return false;
                abortStoryLocked();return true;
            }
        }
        // Observed local unload may retire ONLY its previously attested
        // ticket, never a replacement PREPARE on the same connection.
        boolean cancelStoryIfCurrent(RoomStoryWire.Ticket exact){
            synchronized(lock){
                if(closed||story==null||exact==null||!story.same(exact))return false;
                abortStoryLocked();return true;
            }
        }
        // An explicit lobby withdrawal is narrower than engine unload.
        // Test exact identity and pending state atomically with COMMIT.
        boolean cancelPendingStoryIfCurrent(RoomStoryWire.Ticket exact){
            synchronized(lock){
                if(closed||story==null||storyCommitted||exact==null||
                   !story.same(exact)||revision!=story.rosterRevision)return false;
                abortStoryLocked();return true;
            }
        }
        /** Engine callback only, AFTER local host stage is actually loaded. */
        public boolean hostSceneLoaded(int mission,int stage,int epoch)throws IOException{
            return markHostSceneLoaded(null,mission,stage,epoch,null);
        }
        // The original attestor has already captured a signed ticket.
        // Do not let its READY bit migrate to a replacement token, even
        // if mission/stage/epoch and roster numbers happen to match.
        boolean hostOriginalSceneLoaded(RoomStoryWire.Ticket expected,
                                        int mission,int stage,int epoch,long sourceAtNs)throws IOException{
            return expected!=null&&markHostSceneLoaded(expected,mission,stage,epoch,sourceAtNs);
        }
        private boolean markHostSceneLoaded(RoomStoryWire.Ticket expected,
                                            int mission,int stage,int epoch,Long sourceAtNs)throws IOException{
            synchronized(lock){
                if(closed||story==null||storyCommitted||
                   (expected!=null&&!story.same(expected))||
                   mission!=story.mission||stage!=story.stage||epoch!=story.sceneEpoch||
                   (storyReadyMask&1)!=0||revision!=story.rosterRevision)return false;
                if(sourceAtNs!=null&&!originalReadySourceFresh(sourceAtNs,System.nanoTime()))return false;
                storyReadyMask|=1;
                record("STORY_HOST_SCENE_READY");
                return maybeCommitStoryLocked();
            }
        }
        private boolean maybeCommitStoryLocked()throws IOException{
            if(story==null||storyCommitted)return false;
            if(storyReadyMask!=story.participants)return false;
            byte[] commit=RoomStoryWire.encode(RoomWire.STORY_COMMIT,story);
            for(Peer peer:peers.values())
                if(peer.dead.get()||peer.stopRequested||peer.outbound.remainingCapacity()<1){
                    abortStoryLocked();return false;
                }
            for(Peer peer:peers.values())if(!peer.outbound.offer(commit)){
                abortStoryLocked();return false;
            }
            storyCommitted=true;
            record("STORY_HOST_COMMITTED");
            return true;
        }
        private void abortStoryLocked(){
            RoomStoryWire.Ticket old=story;
            if(old!=null){
                final long retiredAt=now();
                for(Peer p:peers.values()){
                    Integer slot=storySlots.get(p.id);
                    if(!p.dead.get()&&slot!=null&&slot>=2&&old.includes(slot))
                        p.retiredIngress.remember(old,storyCommitted,(storyReadyMask&(1<<(slot-1)))!=0,
                            p.lastInputSequence,p.lastEyeSequence,retiredAt);
                }
            }
            story=null;storyReadyMask=0;storyCommitted=false;storySlots.clear();
            lastWorldSnapshotTick=lastNpcSnapshotTick=lastObjectEventSequence=lastObjectEventTick=0;
            lastObjectiveSequence=0;
            for(Peer p:peers.values()){
                p.lastInputSequence=0;p.latestInput=null;p.latestWorldFrame.set(null);p.latestNpc=null;p.npcContinuation=null;
                    p.lastEyeSequence=0;p.latestEye=null;p.latestEyeAtNs=0;
                p.objective=null;p.objectivePart=0;
            }
            if(old!=null)record("STORY_HOST_ABORTED");
            if(old!=null)try{
                byte[] cancel=RoomStoryWire.encode(RoomWire.STORY_ABORT,old);
                for(Peer peer:peers.values())if(!peer.outbound.offer(cancel)){
                    // Never silently lose revocation. The writer closes the
                    // socket outside the roster lock if control cannot queue.
                    peer.stopRequested=true;
                }
            }catch(IOException ignored){}
        }
        // Host-only view. Session, room and player names are final; every
        // insertion/removal advances revision under this same lock. Keep
        // the validated roster private, never a story ticket or pose.
        private RoomWire.State validatedRoster;
        public RoomWire.State snapshot()throws IOException{
            synchronized(lock){
                if(validatedRoster==null||validatedRoster.revision!=revision)
                    validatedRoster=RoomWire.parseState(RoomWire.decode(state(RoomWire.ROSTER,1,new byte[16])));
                return RoomWire.copy(validatedRoster);
            }
        }
        private List<RoomWire.Player> players(){
            List<RoomWire.Player> list=new ArrayList<>();list.add(new RoomWire.Player(1,host));
            for(Peer p:peers.values())list.add(new RoomWire.Player(p.id,p.name));return list;
        }
        // Caller holds lock. Only nonblocking queue offers occur under it.
        private byte[] state(int type,int self,byte[] echo)throws IOException{return RoomWire.state(type,session,echo,self,revision,room,players());}
        private void broadcast(){
            List<Peer> slow=new ArrayList<>();
            synchronized(lock){
                for(Peer p:peers.values())try{
                    // Preserve revision ordering with nonblocking queue offers only.
                    if(!p.dead.get()&&!p.outbound.offer(state(RoomWire.ROSTER,p.id,p.echo)))slow.add(p);
                }catch(IOException e){slow.add(p);}
            }
            for(Peer p:slow)p.stop();
        }
        private void accept(){
            while(!closed)try{
                SSLSocket s=(SSLSocket)listener.accept();
                if(closed||sockets.size()>=12){closeSocket(s);continue;}
                sockets.add(s);pending.put(s,now());
                try{workers.execute(()->serve(s));}catch(RejectedExecutionException e){pending.remove(s);sockets.remove(s);closeSocket(s);}
            }catch(IOException e){if(!closed)close();}
        }
        private void reject(DataOutputStream out,int reason)throws IOException{RoomWire.write(out,RoomWire.reject(reason));}
        private void serve(SSLSocket socket){
            Peer peer=null;
            boolean tlsEstablished=false;
            try{
                socket.setSoTimeout(3000);socket.setTcpNoDelay(true);socket.setSendBufferSize(8192);
                socket.setEnabledProtocols(protocols(socket.getSupportedProtocols()));socket.startHandshake();
                tlsEstablished=true;
                DataInputStream in=new DataInputStream(socket.getInputStream());DataOutputStream out=new DataOutputStream(socket.getOutputStream());
                RoomWire.Join request;
                try{request=RoomWire.parseJoin(RoomWire.decode(RoomWire.read(in)));}
                catch(RoomWire.Incompatible e){reject(out,2);return;}
                int rejection=3; // full or exhausted room
                synchronized(lock){
                    if(closed)return;
                    if(peers.size()<3&&nextId<Integer.MAX_VALUE&&revision<0xffffffffL){
                        // Do not interrupt a committed mission merely to
                        // admit a new socket. Mid-mission catch-up is not
                        // implemented; joining between tickets still works.
                        if(story!=null&&storyCommitted){
                            rejection=RoomWire.REJECT_ACTIVE_STORY;
                        }else{
                            // Preserve existing PREPARE roster-change policy.
                            abortStoryLocked();
                            peer=new Peer(nextId++,request,socket);peers.put(peer.id,peer);revision++;
                            // Fresh queue; no network write occurs under the roster lock.
                            if(!peer.outbound.offer(state(RoomWire.ACCEPT,peer.id,peer.echo)))throw new IOException("Fresh queue full");
                        }
                    }
                }
                if(peer==null){reject(out,rejection);return;}
                pending.remove(socket);
                final Peer owned=peer;
                owned.writer=thread(()->{
                    try{
                        while(!owned.dead.get()&&!owned.stopRequested){
                            byte[] control=owned.outbound.awaitControl(owned.latestWorldFrame,20);
                            if(owned.stopRequested)break;
                            if(control!=null){RoomWire.write(out,control);continue;}
                            HostWorldPublication world;
                            synchronized(lock){
                                if(closed||story==null||!storyCommitted||
                                   revision!=story.rosterRevision||
                                   owned.dead.get()||owned.stopRequested)continue;
                                world=takeHostWorldFrame(lock,owned.outbound,owned.latestWorldFrame);
                                if(world!=null&&!RoomWorldSnapshotWire.parse(
                                       RoomWire.decode(world.frame)).matches(story))continue;
                            }
                            if(world!=null){
                                if(owned.stopRequested)break;
                                // Still outside Server.lock; dropping one old
                                // world value must not skip NPC/objective lanes.
                                if(world.freshAt(System.nanoTime())){
                                    RoomWire.write(out,world.frame);
                                }else if(!owned.reportedExpiredWorld){
                                    owned.reportedExpiredWorld=true;
                                    record("HOST_QUEUED_WORLD_EXPIRED");
                                }
                            }
                            // A bounded data cycle serves world, NPC and objective
                            // lanes. Do not continue after a world sample: a 50Hz
                            // host must not starve a multipart objective snapshot.
                            // Controls that arrived meanwhile get the next turn.
                            if(owned.stopRequested)break;
                            if(!owned.outbound.isEmpty())continue;
                            // At most one NPC publication per cycle. If a
                            // control arrived after part zero, retain part one
                            // for the next eligible cycle instead of dropping it.
                            for(int part=0;part<2;part++){
                                NpcPart selected;
                                synchronized(lock){
                                    selected=selectNpcPartLocked(owned,part!=0);
                                }
                                if(selected==null||owned.stopRequested)break;
                                // Never start or finish a pair after its
                                // shared local queue budget. If part zero
                                // expired before write, discard its own
                                // staged tail too, not a newer publication.
                                if(!selected.publication.freshAt(System.nanoTime())){
                                    synchronized(lock){
                                        if(owned.npcContinuation==selected.publication)
                                            owned.npcContinuation=null;
                                    }
                                    if(selected.continuation){
                                        if(!owned.reportedExpiredNpcContinuation){
                                            owned.reportedExpiredNpcContinuation=true;
                                            record("HOST_QUEUED_NPC_CONTINUATION_EXPIRED");
                                        }
                                    }else if(!owned.reportedExpiredNpc){
                                        owned.reportedExpiredNpc=true;
                                        record("HOST_QUEUED_NPC_EXPIRED");
                                    }
                                    break; // leave the objective lane eligible
                                }
                                RoomWire.write(out,selected.frame);
                                if(selected.firstOfPair)record("NPC_HOST_FIRST_PART_SENT");
                            }
                            for(int objectivePartInCycle=0;
                                objectivePartInCycle<OBJECTIVE_PARTS_PER_CYCLE;
                                ++objectivePartInCycle){
                                byte[] objectiveFrame=null;
                                ObjectivePublication selectedObjective=null;
                                int selectedPart=-1;
                                synchronized(lock){
                                    ObjectivePublication publication=owned.objective;
                                    if(closed||story==null||!storyCommitted||
                                       revision!=story.rosterRevision||owned.dead.get()||
                                       owned.stopRequested||publication==null||
                                       !publication.ticket.same(story)){
                                        owned.objective=null;owned.objectivePart=0;
                                    }else if(owned.outbound.isEmpty()){
                                        // In particular COMMIT must have left the
                                        // FIFO before the first objective is selected.
                                        selectedObjective=publication;
                                        selectedPart=owned.objectivePart++;
                                        objectiveFrame=RoomWire.frame(RoomWire.OBJECTIVE_CHUNK,
                                            publication.chunks.body(selectedPart));
                                        if(owned.objectivePart==publication.chunks.partCount()){
                                            owned.objective=null;owned.objectivePart=0;
                                        }
                                    }
                                }
                                if(owned.stopRequested)break;
                                if(objectiveFrame==null)break;
                                {
                                    // Selection and framing do not renew the queue
                                    // budget. Never erase a newer offer while dropping
                                    // the remainder of an expired selected publication.
                                    if(!selectedObjective.freshAt(objectiveClock.getAsLong())){
                                        synchronized(lock){
                                            if(owned.objective==selectedObjective){
                                                owned.objective=null;owned.objectivePart=0;
                                            }
                                        }
                                        if(!owned.reportedExpiredObjective){
                                            owned.reportedExpiredObjective=true;
                                            record("HOST_QUEUED_OBJECTIVE_EXPIRED");
                                        }
                                        break;
                                    }else{
                                        RoomWire.write(out,objectiveFrame);
                                        // Fixed diagnostic only, outside all state locks.
                                        // Observers must return promptly; they run on this
                                        // network worker, never on a game thread.
                                        if(selectedPart==0)record("OBJECTIVE_HOST_FIRST_PART_SENT");
                                        if(objectivePartInCycle+1==OBJECTIVE_PARTS_PER_CYCLE&&
                                           !owned.reportedObjectiveBurst){
                                            owned.reportedObjectiveBurst=true;
                                            record("OBJECTIVE_HOST_BOUNDED_BURST_SENT");
                                        }
                                    }
                                }
                            }
                        }
                    }catch(IOException e){owned.stop();}
                    catch(InterruptedException e){
                        Thread.currentThread().interrupt();owned.stop();
                    }finally{owned.stop();}
                });owned.writer.start();broadcast();socket.setSoTimeout(5000);
                long lastSequence=0,window=now()/1000;int packets=0,inputPackets=0,eyePackets=0;
                while(!closed&&!owned.dead.get()){
                    byte[] frame=RoomWire.read(in);
                    // Stamp the complete TLS frame before decoding or waiting
                    // for Server.lock. Lock contention must spend, not renew,
                    // the host-side input/eye receipt budget.
                    final long receivedAtNs=System.nanoTime();
                    RoomWire.Packet p=RoomWire.decode(frame);
                    long current=now()/1000;
                    if(current!=window){window=current;packets=0;inputPackets=0;eyePackets=0;}
                    if(p.type==RoomWire.HUMAN_INPUT){
                        if(++inputPackets>60)throw new IOException("Input rate exceeded");
                        RoomHumanInputWire.Input input=RoomHumanInputWire.parse(p);
                        synchronized(lock){
                            if(!closed&&!owned.dead.get()&&!owned.stopRequested&&
                               (story==null||!input.matches(story))&&
                               owned.retiredIngress.discardInput(input,now()))continue;
                            if(closed||story==null||!storyCommitted||
                               revision!=story.rosterRevision||
                               !storySlots.containsKey(owned.id)||!input.matches(story)||
                               input.sequence<=owned.lastInputSequence)
                                throw new IOException("Input before story commit or invalid sequence");
                            owned.lastInputSequence=input.sequence;
                            owned.latestInput=input;owned.latestInputAt=receivedAtNs/1_000_000L;
                        }
                        continue;
                    }
                    if(p.type==RoomWire.HUMAN_CAMERA_EYE){
                        if(++eyePackets>15)throw new IOException("Peer camera sample rate exceeded");
                        RoomCameraEyeWire.Eye eye=RoomCameraEyeWire.parse(p);
                        synchronized(lock){
                            if(!closed&&!owned.dead.get()&&!owned.stopRequested&&
                               (story==null||!eye.matches(story))&&
                               owned.retiredIngress.discardEye(eye,now()))continue;
                            if(closed||story==null||!storyCommitted||
                               revision!=story.rosterRevision||
                               !storySlots.containsKey(owned.id)||!eye.matches(story)||
                               eye.sequence<=owned.lastEyeSequence)
                                throw new IOException("Stale or uncommitted original eye");
                            owned.lastEyeSequence=eye.sequence;
                            owned.latestEye=eye;owned.latestEyeAtNs=receivedAtNs;
                        }
                        continue;
                    }
                    if(++packets>10)throw new IOException("Peer control rate exceeded");
                    if(p.type==RoomWire.LEAVE){RoomWire.parseLeave(p);break;}
                    if(p.type==RoomWire.STORY_READY){
                        RoomStoryWire.Ticket ready=RoomStoryWire.parse(p);
                        synchronized(lock){
                            if(!closed&&!owned.dead.get()&&!owned.stopRequested&&
                               (story==null||!story.same(ready))&&
                               owned.retiredIngress.discardReady(ready,now()))continue;
                            Integer slot=storySlots.get(owned.id);
                            if(story==null||storyCommitted||revision!=story.rosterRevision||
                               slot==null||!story.same(ready)||
                               (storyReadyMask&(1<<(slot-1)))!=0)
                                throw new IOException("Unexpected, stale or repeated story READY");
                            storyReadyMask|=(1<<(slot-1));
                            record("STORY_HOST_PEER_READY");
                            maybeCommitStoryLocked();
                        }
                        continue;
                    }
                    if(p.type!=RoomWire.PING)throw new IOException("Unexpected peer message");
                    long sequence=RoomWire.parsePulse(p);if(sequence<=lastSequence)throw new IOException("Replayed pulse");
                    lastSequence=sequence;owned.lastSeen=now();owned.send(RoomWire.pulse(RoomWire.PONG,sequence));
                }
            }catch(IOException|RuntimeException ignored){
                if(!tlsEstablished){
                    String message=ignored.getMessage();
                    if(message==null)message="";
                    message=message.replaceAll("[^A-Za-z0-9 ._:/-]","?");
                    if(message.length()>100)message=message.substring(0,100);
                    Throwable cause=ignored.getCause();
                    handshakeFailureKind=ignored.getClass().getSimpleName()+
                        (cause==null?"":("/"+cause.getClass().getSimpleName()))+" "+message;
                }
                // Untrusted peers are closed; no incoming JOIN bytes are logged.
            }finally{
                if(peer!=null){peer.stop();synchronized(lock){if(peers.remove(peer.id)!=null){revision++;abortStoryLocked();}}broadcast();}
                pending.remove(socket);sockets.remove(socket);closeSocket(socket);
            }
        }
        private void tick(){
            if(closed)return;
            long time=now();
            for(Map.Entry<SSLSocket,Long> entry:pending.entrySet())
                if(time-entry.getValue()>5000)closeSocket(entry.getKey());
            List<Peer> stale=new ArrayList<>();
            synchronized(lock){for(Peer p:peers.values())if(time-p.lastSeen>5000)stale.add(p);}
            for(Peer p:stale)p.stop();
            broadcast();
        }
        public void close(){
            synchronized(lock){if(closed)return;closed=true;abortStoryLocked();}
            try{listener.close();}catch(IOException ignored){}
            for(SSLSocket s:sockets)closeSocket(s);
            List<Peer> closing;
            synchronized(lock){closing=new ArrayList<>(peers.values());}
            for(Peer p:closing)p.stop();
            ticker.shutdownNow();workers.shutdownNow();acceptor.interrupt();
        }
    }
    // A local publication carries its own immutable timestamp with its bytes.
    // For scoped original eye/feet and pad it starts at the Java source
    // callback; generic fixtures retain the enqueue clock. Selection or
    // waiting for output cannot renew it. Not a remote clock or wire field.
    static final class QueuedGuestMotion {
        final byte[] frame;
        private final long queuedAtNs,ttlNs;
        QueuedGuestMotion(byte[] frame,long queuedAtNs,boolean camera){
            this.frame=frame;this.queuedAtNs=queuedAtNs;
            ttlNs=TimeUnit.MILLISECONDS.toNanos(camera?300L:INPUT_FRESH_MS);
        }
        boolean freshAt(long nowNs){
            long age=nowNs-queuedAtNs;
            return age>=0&&age<=ttlNs;
        }
    }
    /** One writer owns this selection preference. Queues remain independent
     * newest-only slots. Prefer the other channel after every selection, so
     * a persistently pending camera cannot indefinitely precede input (or
     * vice versa). This bounds selection order, not blocked TLS write time. */
    static final class GuestMotionSelector {
        private boolean preferCamera=true;
        <T> T next(ArrayBlockingQueue<T> camera,ArrayBlockingQueue<T> input)
                throws InterruptedException {
            final boolean cameraFirst=preferCamera;
            T frame=(cameraFirst?camera:input).poll();
            if(frame!=null){preferCamera=!cameraFirst;return frame;}
            frame=(cameraFirst?input:camera).poll();
            if(frame!=null){preferCamera=cameraFirst;return frame;}
            // Preserve the existing idle wait. A camera arriving during it
            // can wait up to this poll timeout, not an extra blocking write.
            frame=input.poll(10,TimeUnit.MILLISECONDS);
            if(frame!=null)preferCamera=true;
            return frame;
        }
    }
    public static final class Client implements AutoCloseable {
        private final SSLSocket socket;
        private final DataInputStream in;
        private final DataOutputStream out;
        private final Thread reader;
        // TLS writes must NEVER run on the verified BLACK game thread.
        // READY is a single, bounded, fail-closed task: no per-frame queueing.
        // Heartbeat uses its existing dedicated background scheduler.
        // Conflated newest-input queue, one dedicated TLS output worker.
        private final ArrayBlockingQueue<QueuedGuestMotion> inputFrames=new ArrayBlockingQueue<>(1);
        private final ArrayBlockingQueue<QueuedGuestMotion> cameraFrames=new ArrayBlockingQueue<>(1);
        // Coarse expiry diagnostics, once per channel for this connection.
        private boolean reportedExpiredInput,reportedExpiredCamera,reportedRevokedMotionAtOutput;
        private boolean reportedSupersededInputAtOutput,reportedSupersededCameraAtOutput;
        private final Thread inputWriter;
        private int lastQueuedInputSequence;
        private int lastQueuedEyeSequence;
        private final AtomicBoolean firstCameraEyeSent=new AtomicBoolean();
        private final AtomicBoolean firstHumanInputSent=new AtomicBoolean();
        private final ThreadPoolExecutor readyWriter=new ThreadPoolExecutor(
            1,1,0L,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<>(1),
            RoomTls::thread,new ThreadPoolExecutor.AbortPolicy());
        private final ScheduledExecutorService heartbeat;
        private final AtomicBoolean closed=new AtomicBoolean();
        private final Object lifecycle=new Object();
        private volatile RoomWire.State view;
        private volatile RoomStoryWire.Ticket story;
        private volatile RoomWorldSnapshotWire.Snapshot worldSnapshot;
        private volatile RoomNpcWorldWire.World npcWorld;
        // All objective fields are guarded by lifecycle. Independent IDs bind
        // once before local READY; only the reader creates/uses the assembler.
        private RoomStoryWire.Ticket objectiveIdsTicket;
        private byte[][] objectiveIds;
        private RoomObjectiveChunks.Assembler objectiveAssembler;
        private RoomObjectiveChunks.Snapshot objectiveSnapshot;
        private boolean objectiveSourceRevoked;
        private long objectiveReceivingSequence,objectiveSnapshotAtNs;
        private static final long OBJECTIVE_TTL_NS=3000000000L;
        private final NpcAssembly npcAssembly=new NpcAssembly();
        private int lastNpcTick,lastObjectEventSequence,lastObjectEventTick;
        // FIFO, not latest-only. Overflow rejects the peer rather than
        // dropping a destruction event in a locally eligible scene.
        // Under lifecycle; a positively retired local source cannot resume
        // consumption on the same attested ticket.
        private boolean objectSourceRevoked;
        private final ArrayDeque<RoomObjectEventWire.Event> objectEvents=
            new ArrayDeque<>();
        private volatile long lastNpcAt;
        private volatile long lastWorldSnapshotAt;
        private final PairWorldCadence receiveCadence=new PairWorldCadence();
        private int lastWorldSnapshotTick;
        private volatile boolean storyReadySent,storyCommitted;
        // Guarded by lifecycle. A retired original local source cannot send
        // a READY task or motion frame that has not yet passed the worker's
        // final lifecycle check at output ownership. Do not retract a write or
        // reset the one-shot READY reservation.
        private boolean readySourceRetired;
        private volatile String failure="";
        private volatile java.util.function.Consumer<String> safeEventSink;
        public void setSafeEventSink(java.util.function.Consumer<String> sink){safeEventSink=sink;}
        private void record(String code){safeEvent(safeEventSink,code);}
        private volatile long sequence;
        private volatile long lastPong=now();
        public static Client connect(SSLContext context,InetAddress address,int port,String name)throws IOException{
            return connect(context,address,port,name,()->false);
        }
        static Client connect(SSLContext context,InetAddress address,int port,String name,java.util.function.BooleanSupplier cancelled)throws IOException{
            return new Client(context,address,port,name,cancelled);
        }
        private Client(SSLContext context,InetAddress address,int port,String name,java.util.function.BooleanSupplier cancelled)throws IOException{
            RoomWire.name(name);if(address==null||port<1||port>65535)throw new IOException("Invalid peer address");
            if(cancelled.getAsBoolean())throw new IOException("Join cancelled");
            byte[] echo=nonce();socket=(SSLSocket)context.getSocketFactory().createSocket();
            ScheduledExecutorService deadline=Executors.newSingleThreadScheduledExecutor(RoomTls::thread);
            deadline.schedule(()->closeSocket(socket),5,TimeUnit.SECONDS);
            deadline.scheduleAtFixedRate(()->{if(cancelled.getAsBoolean())closeSocket(socket);},0,50,TimeUnit.MILLISECONDS);
            try{
                socket.setSoTimeout(3000);socket.setTcpNoDelay(true);socket.setSendBufferSize(8192);
                socket.setEnabledProtocols(protocols(socket.getSupportedProtocols()));socket.connect(new InetSocketAddress(address,port),3000);socket.startHandshake();
                in=new DataInputStream(socket.getInputStream());out=new DataOutputStream(socket.getOutputStream());
                if(cancelled.getAsBoolean())throw new IOException("Join cancelled");
                RoomWire.write(out,RoomWire.join(new RoomWire.Join(name,echo)));
                RoomWire.Packet first=RoomWire.decode(RoomWire.read(in));
                if(first.type==RoomWire.REJECT)throw new Rejected(RoomWire.parseReject(first));
                if(first.type!=RoomWire.ACCEPT)throw new IOException("Expected room acceptance");
                view=RoomWire.parseState(first);if(!MessageDigest.isEqual(view.nonce,echo))throw new IOException("Join nonce mismatch");
                socket.setSoTimeout(5000);
            }catch(IOException|RuntimeException e){closeSocket(socket);throw e;}
            finally{deadline.shutdownNow();}
            heartbeat=Executors.newSingleThreadScheduledExecutor(RoomTls::thread);
            reader=thread(this::receive);
            inputWriter=thread(this::writeInputs);
            heartbeat.scheduleAtFixedRate(this::ping,0,1000,TimeUnit.MILLISECONDS);
            reader.start();inputWriter.start();
        }
        public RoomWire.State snapshot(){RoomWire.State value=view;return value==null?null:RoomWire.copy(value);}
        public RoomStoryWire.Ticket storyTicket(){return story;}
        StoryProgress storyProgress(){
            synchronized(lifecycle){
                if(closed.get()||story==null)return new StoryProgress(null,false,-1);
                // Guests never infer other participants' READY from a local queue.
                return new StoryProgress(story,storyCommitted,-1,
                    storyReadySent,readySourceRetired);
            }
        }
        int[] pendingFrontendPlan(boolean firstStageOnly){
            synchronized(lifecycle){
                // A locally queued READY is not delivery or COMMIT, but the
                // same ticket must not authorize another original launch.
                if(closed.get()||storyReadySent||readySourceRetired)return new int[8];
                return packPendingFrontendPlan(story,storyCommitted,view,false,firstStageOnly);
            }
        }
        /**
         * Bind a locally established descriptor table, never IDs copied from
         * network data. Call after PREPARE and before acknowledgeSceneLoaded.
         * Rebinding the same prepared story is forbidden, even before any data,
         * so a caller cannot reset its sequence watermark or change identity.
         */
        public boolean bindObjectiveIds(RoomStoryWire.Ticket exact,
                  byte[][] independentlyExpectedIds)throws IOException{
            synchronized(lifecycle){
                RoomWire.State current=view;
                if(closed.get()||story==null||exact==null||!story.same(exact)||
                   storyReadySent||storyCommitted||objectiveIds!=null||objectiveSourceRevoked||
                   current==null||current.revision!=story.rosterRevision||
                   !MessageDigest.isEqual(current.session,story.session()))return false;
                byte[][] owned=RoomObjectiveChunks.copyExpectedIds(independentlyExpectedIds);
                objectiveIdsTicket=story;objectiveIds=owned;
                return true;
            }
        }
        // Local unload or newer source episode: drop not-yet-selected
        // publications from the exact attested ticket. No sequence or story
        // reset. A writer that already passed final output authorization may
        // still send its frame; merely removing it from a queue is not enough.
        boolean discardPendingOriginalSource(RoomStoryWire.Ticket exact){
            final boolean inputDiscarded,cameraDiscarded;
            synchronized(lifecycle){
                if(closed.get()||story==null||exact==null||!story.same(exact))
                    return false;
                // Each queue has capacity one. poll distinguishes an actual
                // removed publication from one already selected by the writer.
                readySourceRetired=true;
                inputDiscarded=inputFrames.poll()!=null;
                cameraDiscarded=cameraFrames.poll()!=null;
            }
            // Fixed codes only, emitted outside the TLS lifecycle lock.
            if(inputDiscarded)record("ORIGINAL_GUEST_PENDING_INPUT_DISCARDED");
            if(cameraDiscarded)record("ORIGINAL_GUEST_PENDING_CAMERA_DISCARDED");
            return true;
        }
        /** Retire consumption only for the exact locally attested ticket.
         * Keep validating the stream's sequence and tick, even after discard.
         * No wire message or host story cancellation follows. */
        boolean revokeOriginalObjectSource(RoomStoryWire.Ticket exact){
            synchronized(lifecycle){
                if(closed.get()||story==null||exact==null||!story.same(exact)||
                   !storyReadySent)return false;
                objectSourceRevoked=true;objectEvents.clear();
                return true;
            }
        }
        /** A local verified scene change permanently revokes objective
         * values for this ticket; a new PREPARE is required to bind again.
         * In-flight chunks are ignored rather than killing an otherwise valid
         * TLS room. No engine memory is touched. */
        public boolean revokeObjectiveSource(RoomStoryWire.Ticket exact){
            synchronized(lifecycle){
                if(closed.get()||story==null||exact==null||!story.same(exact))
                    return false;
                objectiveSourceRevoked=true;
                clearObjectivesLocked();
                return true;
            }
        }
        /**
         * Complete host-origin values for the independently supplied current
         * ticket, at most three seconds after local complete assembly. The previous
         * completion may stay readable while a newer sequence is assembling.
         * A returned immutable value must be scope-checked again before use.
         */
        public RoomObjectiveChunks.Snapshot latestObjectiveSnapshot(
                  RoomStoryWire.Ticket exact){
            synchronized(lifecycle){
                long age=System.nanoTime()-objectiveSnapshotAtNs;
                return currentCanonicalTicketLocked(exact)&&!objectiveSourceRevoked&&
                    objectiveSnapshot!=null&&objectiveSnapshot.ticket.same(story)&&
                    objectiveSnapshotAtNs!=0&&age>=0&&age<=OBJECTIVE_TTL_NS?
                    objectiveSnapshot:null;
            }
        }
        // Caller holds lifecycle. abort() revokes immediately on the reader;
        // an external close also drops every reference under the same lock.
        // No assembler can be reused across a later PREPARE or reconnect.
        private void clearObjectivesLocked(){
            if(objectiveAssembler!=null)objectiveAssembler.abort();
            objectiveIdsTicket=null;objectiveIds=null;objectiveAssembler=null;
            objectiveSnapshot=null;objectiveReceivingSequence=0;objectiveSnapshotAtNs=0;
        }
        // Caller holds lifecycle, the same lock that publishes, timestamps
        // and revokes each canonical frame. The caller's expected ticket may
        // have been captured before a roster/scene transition.
        private boolean currentCanonicalTicketLocked(RoomStoryWire.Ticket expected){
            RoomWire.State current=view;
            return !closed.get()&&storyCommitted&&story!=null&&expected!=null&&
                story.same(expected)&&current!=null&&
                current.revision==story.rosterRevision&&
                story.matchesSession(current.session);
        }
        /** Host-origin, validated roster/epoch only. No game actor pointer. */
        public RoomWorldSnapshotWire.Snapshot worldSnapshot(){
            return worldSnapshot(story);
        }
        RoomWorldSnapshotWire.Snapshot worldSnapshot(RoomStoryWire.Ticket expected){
            // Final presentation checks need no JNI duration envelope.
            synchronized(lifecycle){
                return matchesWorldLocked(expected)&&worldRemainingMs(lastWorldSnapshotAt,now())>=0
                    ?worldSnapshot:null;
            }
        }
        private boolean matchesWorldLocked(RoomStoryWire.Ticket expected){
            return currentCanonicalTicketLocked(expected)&&worldSnapshot!=null&&
                worldSnapshot.matches(expected);
        }
        // Immutable human completion and remaining receive duration under
        // the same lifecycle lock. A native poll cannot renew its lifetime.
        static final class WorldReceived {
            final RoomWorldSnapshotWire.Snapshot world;
            final int remainingMs;
            final long receivedAtMs;
            WorldReceived(RoomWorldSnapshotWire.Snapshot world,int remainingMs,long receivedAtMs){
                this.world=world;this.remainingMs=remainingMs;this.receivedAtMs=receivedAtMs;
            }
        }
        static int worldRemainingMs(long received,long at){
            if(received<=0||at<received||at-received>350)return -1;
            return 350-(int)(at-received);
        }
        WorldReceived worldReceived(RoomStoryWire.Ticket expected){
            WorldReceived selected=selectWorld(expected);
            return selected==EXPIRED_WORLD?null:selected;
        }
        // A reason only: never retain a stale world or its timestamp.
        private static final WorldReceived EXPIRED_WORLD=new WorldReceived(null,-1,0);
        WorldReceived selectWorld(RoomStoryWire.Ticket expected){
            synchronized(lifecycle){
                if(!matchesWorldLocked(expected))return null;
                long at=now();
                int remaining=worldRemainingMs(lastWorldSnapshotAt,at);
                if(remaining>=0)return new WorldReceived(worldSnapshot,remaining,lastWorldSnapshotAt);
                return lastWorldSnapshotAt>0&&at>lastWorldSnapshotAt?EXPIRED_WORLD:null;
            }
        }
        // Revalidate the exact completion selected before JNI envelope
        // packing; never substitute a newer tick or renew the chosen budget.
        boolean worldReceivedCurrent(RoomStoryWire.Ticket expected,WorldReceived selected){
            synchronized(lifecycle){
                return selected!=null&&matchesWorldLocked(expected)&&worldSnapshot==selected.world&&
                    lastWorldSnapshotAt==selected.receivedAtMs&&worldRemainingMs(lastWorldSnapshotAt,now())>=0;
            }
        }
        /** Read one signed event, only from the guest's original game thread.
         * The native engine is deliberately NOT changed by this method. */
        public RoomObjectEventWire.Event pollHostObjectEvent(){
            synchronized(lifecycle){return pollHostObjectEventLocked(story);}
        }
        /** Never dequeue a newer committed ticket on behalf of a stale
         * game-thread caller. The check and FIFO removal share the reader's
         * lifecycle lock; an empty/mismatched ticket does not consume data. */
        public RoomObjectEventWire.Event pollHostObjectEvent(RoomStoryWire.Ticket expected){
            synchronized(lifecycle){return pollHostObjectEventLocked(expected);}
        }
        private RoomObjectEventWire.Event pollHostObjectEventLocked(RoomStoryWire.Ticket expected){
            if(objectSourceRevoked||!currentCanonicalTicketLocked(expected))return null;
            RoomObjectEventWire.Event event=objectEvents.peekFirst();
            return event!=null&&event.matches(story)?objectEvents.removeFirst():null;
        }
        /** Current signed host NPCs. No guest game-engine mutation. */
        public RoomNpcWorldWire.World npcWorld(){
            return npcWorld(story);
        }
        RoomNpcWorldWire.World npcWorld(RoomStoryWire.Ticket expected){
            NpcReceived value=npcReceived(expected);
            return value==null?null:value.world;
        }
        // Capture the immutable completion and remaining receive lifetime
        // under the same lock. A JNI poll must not renew an old world.
        static final class NpcReceived {
            final RoomNpcWorldWire.World world;
            final int remainingMs;
            final long receivedAtMs;
            NpcReceived(RoomNpcWorldWire.World world,int remainingMs,long receivedAtMs){
                this.world=world;this.remainingMs=remainingMs;this.receivedAtMs=receivedAtMs;
            }
        }
        static int npcRemainingMs(long received,long at){
            return worldRemainingMs(received,at);
        }
        // Reader-owned assembly, guarded by lifecycle. Both chunks belong to
        // one source tick: the continuation cannot renew its receive budget.
        static final class NpcCompletion {
            final RoomNpcWorldWire.World world;
            final long firstReceivedAtMs;
            NpcCompletion(RoomNpcWorldWire.World world,long firstReceivedAtMs){
                this.world=world;this.firstReceivedAtMs=firstReceivedAtMs;
            }
        }
        static final class NpcAssembly {
            private RoomNpcWorldWire.Chunk pending;
            private long firstAtMs;
            void clear(){pending=null;firstAtMs=0;}
            NpcCompletion accept(RoomNpcWorldWire.Chunk part,long at)throws IOException{
                if(part.part==0){
                    // A repeated/older first part must not restart the clock.
                    if(pending!=null&&part.tick<=pending.tick)return null;
                    if(part.parts==1){
                        clear();
                        return new NpcCompletion(RoomNpcWorldWire.complete(part,null),at);
                    }
                    pending=part;firstAtMs=at;return null;
                }
                if(pending==null||pending.tick!=part.tick||pending.parts!=2){
                    clear();return null;
                }
                NpcCompletion completed=new NpcCompletion(
                    RoomNpcWorldWire.complete(pending,part),firstAtMs);
                clear();return completed;
            }
        }
        NpcReceived npcReceived(RoomStoryWire.Ticket expected){
            synchronized(lifecycle){
                int remaining=npcRemainingMs(lastNpcAt,now());
                return currentCanonicalTicketLocked(expected)&&npcWorld!=null&&
                    npcWorld.matches(expected)&&remaining>=0?
                    new NpcReceived(npcWorld,remaining,lastNpcAt):null;
            }
        }
        // Revalidate the exact completion selected before JNI envelope
        // packing; never substitute a newer tick or renew the chosen budget.
        boolean npcReceivedCurrent(RoomStoryWire.Ticket expected,NpcReceived selected){
            synchronized(lifecycle){
                return selected!=null&&currentCanonicalTicketLocked(expected)&&
                    npcWorld!=null&&npcWorld==selected.world&&npcWorld.matches(expected)&&
                    lastNpcAt==selected.receivedAtMs&&npcRemainingMs(lastNpcAt,now())>=0;
            }
        }
        public boolean storyCommitted(){return story!=null&&storyCommitted;}
        /**
         * Must be called ONLY after this phone's actual BLACK game scene
         * loader confirms the host-selected mission/stage/epoch. Merely
         * joining a lobby never calls this and cannot start a solo mission.
         */
        public boolean acknowledgeSceneLoaded(int mission,int stage,int epoch)throws IOException{
            return queueSceneLoaded(null,mission,stage,epoch,false,null);
        }
        // Only the source-attested RoomSession path declares its local
        // objective table optional. Its captured ticket must still be
        // current when the TLS reader's lifecycle admits READY.
        boolean acknowledgeOriginalSceneLoaded(RoomStoryWire.Ticket expected,
                    int mission,int stage,int epoch,long sourceAtNs)throws IOException{
            return expected!=null&&queueSceneLoaded(expected,mission,stage,epoch,true,sourceAtNs);
        }
        private boolean queueSceneLoaded(RoomStoryWire.Ticket expected,int mission,int stage,int epoch,
                                         boolean optionalObjectiveSource,Long sourceAtNs)throws IOException{
            synchronized(lifecycle){
                RoomWire.State state=view;
                RoomStoryWire.Ticket ticket=story;
                if(closed.get()||ticket==null||storyReadySent||storyCommitted||
                   (expected!=null&&!ticket.same(expected))||
                   mission!=ticket.mission||stage!=ticket.stage||epoch!=ticket.sceneEpoch||
                   state==null||state.revision!=ticket.rosterRevision||
                   !MessageDigest.isEqual(state.session,ticket.session()))return false;
                int slot=0;
                for(int i=0;i<state.players.size();i++)
                    if(state.players.get(i).id==state.self){slot=i+1;break;}
                if(slot==0||!ticket.includes(slot)||slot==1)return false;
                // The packet is at most 36 bytes and encoded in memory. Never
                // hold the story or output locks while doing socket I/O here.
                final byte[] ready=RoomStoryWire.encode(RoomWire.STORY_READY,ticket);
                if(sourceAtNs!=null&&!originalReadySourceFresh(sourceAtNs,System.nanoTime()))return false;
                try{
                    readyWriter.execute(()->sendReadyFromNetworkWorker(ticket,ready));
                }catch(RejectedExecutionException unavailable){
                    record("STORY_GUEST_READY_QUEUE_FULL");
                    return false;
                }
                // The original scene may be ready while its optional
                // objective table is unavailable. Keep READY independent:
                // disable objective consumption for this ticket only, before
                // the queued READY can be sent. Do not accept unbound IDs.
                // If queuing failed above, the pre-READY binding stays open.
                if(optionalObjectiveSource&&objectiveIds==null&&!objectiveSourceRevoked){
                    clearObjectivesLocked();
                    objectiveSourceRevoked=true;
                    record("OBJECTIVE_GUEST_SOURCE_UNAVAILABLE_AT_READY");
                }
                storyReadySent=true;
                record("STORY_GUEST_READY_QUEUED");
                return true; // queued, NOT evidence the host received READY
            }
        }
        private void sendReadyFromNetworkWorker(RoomStoryWire.Ticket expected,byte[] ready){
            // Recheck the exact reservation before waiting for output.
            final int selected=readySelectionState(expected);
            if(selected<=0){
                if(selected<0)record("STORY_GUEST_RETIRED_READY_NOT_SELECTED");
                return;
            }
            try{
                final int atOutput;
                synchronized(out){
                    // READY is not authorized merely by worker selection:
                    // a local unload or new ticket may occur while waiting
                    // behind heartbeat or motion. Release lifecycle before IO.
                    atOutput=readySelectionState(expected);
                    if(atOutput>0)RoomWire.write(out,ready);
                }
                if(atOutput<0)record("STORY_GUEST_RETIRED_READY_AT_OUTPUT");
                if(atOutput<=0)return;
                record("STORY_GUEST_READY_SENT");
            }catch(IOException failure){
                this.failure="Connection lost";
                record("STORY_GUEST_READY_SEND_FAILED");
                close();
            }
        }
        // 1 = exact outstanding READY reservation; 0 = no longer current;
        // -1 = same ticket, but positively retired local scene. No requeue.
        // The lifecycle monitor never spans output acquisition or socket IO.
        private int readySelectionState(RoomStoryWire.Ticket expected){
            synchronized(lifecycle){
                RoomWire.State state=view;
                if(closed.get()||expected==null||story==null||!story.same(expected)||
                   !storyReadySent||storyCommitted||state==null||
                   state.revision!=expected.rosterRevision||
                   !MessageDigest.isEqual(state.session,expected.session()))return 0;
                int slot=RoomWire.storySlot(state,state.self);
                if(slot<2||slot>4||!expected.includes(slot))return 0;
                return readySourceRetired?-1:1;
            }
        }
        /** Original native camera update, no socket I/O on caller thread. */
        public boolean offerOriginalCameraEye(int sequence,int x,int y,int z,int bx,int by,int bz,int yaw)
            throws IOException{
            return offerOriginalCameraEye(null,sequence,x,y,z,bx,by,bz,yaw);
        }
        boolean offerOriginalCameraEye(RoomStoryWire.Ticket expected,
                int sequence,int x,int y,int z,int bx,int by,int bz,int yaw)throws IOException{
            return offerOriginalCameraEye(expected,sequence,x,y,z,bx,by,bz,yaw,null);
        }
        // The original RoomSession callback supplies its captured local stamp.
        // The generic fixture overload retains enqueue-clock semantics.
        boolean offerScopedOriginalCameraEye(RoomStoryWire.Ticket expected,
                int sequence,int x,int y,int z,int bx,int by,int bz,int yaw,long sourceAtNs)throws IOException{
            return expected!=null&&offerOriginalCameraEye(expected,sequence,x,y,z,bx,by,bz,yaw,sourceAtNs);
        }
        private boolean offerOriginalCameraEye(RoomStoryWire.Ticket expected,
                int sequence,int x,int y,int z,int bx,int by,int bz,int yaw,Long sourceAtNs)throws IOException{
            synchronized(lifecycle){
                RoomStoryWire.Ticket ticket=story;
                RoomWire.State state=view;
                if(closed.get()||readySourceRetired||!storyCommitted||ticket==null||state==null||
                   (expected!=null&&!expected.same(ticket))||
                   state.revision!=ticket.rosterRevision||
                   !MessageDigest.isEqual(state.session,ticket.session())||
                   sequence<=lastQueuedEyeSequence)return false;
                byte[] frame=RoomCameraEyeWire.encode(ticket,sequence,x,y,z,bx,by,bz,yaw);
                final long checkedAt=System.nanoTime();
                QueuedGuestMotion publication=new QueuedGuestMotion(frame,
                    sourceAtNs==null?checkedAt:sourceAtNs,true);
                // Rejection must not consume the client watermark or evict
                // a valid pending camera. The writer uses this same stamp.
                if(!publication.freshAt(checkedAt))return false;
                lastQueuedEyeSequence=sequence;
                cameraFrames.clear();
                return cameraFrames.offer(publication);
            }
        }
        /** Only the RoomSession verified game-thread adapter should call. */
         public boolean offerHumanInput(int seq,int x,int y,int yaw,
                                        boolean fire,boolean jump)throws IOException {
             return offerHumanInput(null,seq,x,y,yaw,0,0,fire,jump);
         }
         public boolean offerHumanInput(RoomStoryWire.Ticket expected,int seq,int x,int y,int yaw,
                                        int lookX,int lookY,boolean fire,boolean jump)throws IOException {
            return offerHumanInput(expected,seq,x,y,yaw,lookX,lookY,fire,jump,null);
         }
         boolean offerScopedOriginalHumanInput(RoomStoryWire.Ticket expected,int seq,int x,int y,int yaw,
                                        int lookX,int lookY,boolean fire,boolean jump,long sourceAtNs)throws IOException {
            return expected!=null&&offerHumanInput(expected,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs);
         }
         private boolean offerHumanInput(RoomStoryWire.Ticket expected,int seq,int x,int y,int yaw,
                                        int lookX,int lookY,boolean fire,boolean jump,Long sourceAtNs)throws IOException {
            synchronized(lifecycle){
                RoomStoryWire.Ticket ticket=story;
                RoomWire.State state=view;
                 if(closed.get()||readySourceRetired||!storyCommitted||ticket==null||state==null||
                    (expected!=null&&!expected.same(ticket))||
                   state.revision!=ticket.rosterRevision||
                   !MessageDigest.isEqual(state.session,ticket.session())||
                   seq<=lastQueuedInputSequence)return false;
                 byte[] frame=RoomHumanInputWire.encode(ticket,seq,x,y,yaw,lookX,lookY,fire,jump);
                final long checkedAt=System.nanoTime();
                QueuedGuestMotion publication=new QueuedGuestMotion(frame,
                    sourceAtNs==null?checkedAt:sourceAtNs,false);
                if(!publication.freshAt(checkedAt))return false;
                lastQueuedInputSequence=seq;
                inputFrames.clear();
                return inputFrames.offer(publication);
            }
        }
        // Queue removal is not authorization. The original source can
        // retire in the interval between poll() and this lifecycle check.
        // Package-private for deterministic checks of that boundary; no I/O.
        boolean motionFrameCurrentForWrite(RoomWire.Packet packet)throws IOException{
            synchronized(lifecycle){
                RoomStoryWire.Ticket ticket=story;
                if(readySourceRetired||!currentCanonicalTicketLocked(ticket))return false;
                if(packet.type==RoomWire.HUMAN_CAMERA_EYE)
                    return RoomCameraEyeWire.parse(packet).matches(ticket);
                if(packet.type==RoomWire.HUMAN_INPUT)
                    return RoomHumanInputWire.parse(packet).matches(ticket);
                throw new IOException("Invalid local movement packet");
            }
        }
        private void writeInputs(){
            GuestMotionSelector selector=new GuestMotionSelector();
            try{
                while(!closed.get()){
                    QueuedGuestMotion queued=selector.next(cameraFrames,inputFrames);
                    if(queued==null)continue;
                    byte[] frame=queued.frame;
                    RoomWire.Packet packet=RoomWire.decode(frame);
                    boolean camera=packet.type==RoomWire.HUMAN_CAMERA_EYE;
                    if(!motionFrameCurrentForWrite(packet))continue;
                    // A control writer may hold output ownership while this
                    // selected motion waits. Recheck its authority once output
                    // is acquired, without holding lifecycle across socket I/O.
                    // Lifecycle producers never acquire out while holding lifecycle.
                    final boolean eligible,superseded,expired;
                    synchronized(out){
                        if(closed.get())return;
                        synchronized(lifecycle){
                            eligible=motionFrameCurrentForWrite(packet);
                            // Input is a latest-state channel, not a reliable
                            // edge queue. A release accepted while this packet
                            // waited must not be preceded by an obsolete press.
                            // Independently conflate camera/body-feet samples:
                            // a newer eye must not be preceded by an obsolete
                            // selected position still waiting for the output.
                            superseded=eligible&&(camera?
                                RoomCameraEyeWire.parse(packet).sequence<lastQueuedEyeSequence:
                                RoomHumanInputWire.parse(packet).sequence<lastQueuedInputSequence);
                        }
                        expired=eligible&&!superseded&&!queued.freshAt(System.nanoTime());
                        if(eligible&&!superseded&&!expired)RoomWire.write(out,frame);
                    }
                    if(!eligible){
                        if(!reportedRevokedMotionAtOutput){
                            reportedRevokedMotionAtOutput=true;
                            record("GUEST_MOTION_REVOKED_AT_OUTPUT");
                        }
                        continue;
                    }
                    if(superseded){
                        if(camera){
                            if(!reportedSupersededCameraAtOutput){
                                reportedSupersededCameraAtOutput=true;
                                record("GUEST_CAMERA_SUPERSEDED_AT_OUTPUT");
                            }
                        }else if(!reportedSupersededInputAtOutput){
                            reportedSupersededInputAtOutput=true;
                            record("GUEST_INPUT_SUPERSEDED_AT_OUTPUT");
                        }
                        continue;
                    }
                    if(expired){
                        if(camera&&!reportedExpiredCamera){
                            reportedExpiredCamera=true;
                            record("GUEST_QUEUED_CAMERA_EXPIRED");
                        }else if(!camera&&!reportedExpiredInput){
                            reportedExpiredInput=true;
                            record("GUEST_QUEUED_INPUT_EXPIRED");
                        }
                        continue;
                    }
                    if(camera){
                        if(firstCameraEyeSent.compareAndSet(false,true))
                            record("ORIGINAL_EYE_TLS_FIRST_SENT");
                    }else if(firstHumanInputSent.compareAndSet(false,true)){
                        record("HUMAN_INPUT_TLS_FIRST_SENT");
                    }
                }
            }catch(InterruptedException done){
                Thread.currentThread().interrupt();
            }catch(IOException|RuntimeException failure){
                record("HUMAN_INPUT_TLS_FAILED");
                close();
            }
        }
        public String failure(){return failure;}
        public boolean isRunning(){return !closed.get();}
        private void ping(){
            if(closed.get())return;
            try{
                if(now()-lastPong>5000)throw new IOException("Host heartbeat expired");
                if(sequence==Long.MAX_VALUE)throw new IOException("Sequence exhausted");
                synchronized(out){RoomWire.write(out,RoomWire.pulse(RoomWire.PING,++sequence));}
            }
            catch(IOException e){failure="Connection lost";close();}
        }
        // Validate the incoming roster and retire the old story and all
        // its inboxes in the SAME lifecycle transaction.
        // Publish view last, so even a lock-free snapshot cannot observe the
        // new revision before this retirement. The seam also tests late close.
        void publish(RoomWire.State next)throws IOException{
            synchronized(lifecycle){
                if(closed.get())return;
                RoomWire.State old=view;
                if(old==null||next==null||next.self!=old.self||
                   !MessageDigest.isEqual(next.session,old.session)||
                   !MessageDigest.isEqual(next.nonce,old.nonce)||
                   next.revision<old.revision||!next.room.equals(old.room))
                    throw new IOException("Room identity changed");
                // An unchanged revision is only a repeat of the same
                // ordered, named identities. Never let a compact slot
                // refer to a different human under the same story ticket.
                if(next.revision==old.revision){
                    if(next.players.size()!=old.players.size())
                        throw new IOException("Roster changed without revision");
                    for(int i=0;i<old.players.size();i++){
                        RoomWire.Player before=old.players.get(i),after=next.players.get(i);
                        if(before.id!=after.id||!before.name.equals(after.name))
                            throw new IOException("Roster changed without revision");
                    }
                }
                boolean invalidated=story!=null&&story.rosterRevision!=next.revision;
                if(invalidated){
                    story=null;storyReadySent=false;storyCommitted=false;
                    lastQueuedInputSequence=0;inputFrames.clear();firstHumanInputSent.set(false);
                    lastQueuedEyeSequence=0;cameraFrames.clear();firstCameraEyeSent.set(false);
                    worldSnapshot=null;lastWorldSnapshotTick=0;lastWorldSnapshotAt=0;
                    npcWorld=null;npcAssembly.clear();lastNpcTick=0;lastNpcAt=0;objectEvents.clear();lastObjectEventSequence=lastObjectEventTick=0;
                    clearObjectivesLocked();
                }
                view=next;
                if(invalidated)record("STORY_GUEST_ROSTER_INVALIDATED");
            }
        }
        private void receive(){
            try{
                long pong=0;
                while(!closed.get()){
                    byte[] frame=RoomWire.read(in);
                    // The host world/NPC receive budget begins at completed
                    // frame read, not after waiting for the game lifecycle.
                    final long receivedAtMs=now();
                    RoomWire.Packet packet=RoomWire.decode(frame);
                    if(packet.type==RoomWire.PONG){long value=RoomWire.parsePulse(packet);if(value<=pong||value>sequence)throw new IOException("Invalid heartbeat");pong=value;lastPong=now();continue;}
                    if(packet.type==RoomWire.STORY_PREPARE){
                        RoomStoryWire.Ticket incoming=RoomStoryWire.parse(packet);
                        RoomWire.State state=view;
                        if(state==null||story!=null||
                           incoming.rosterRevision!=state.revision||
                           !MessageDigest.isEqual(incoming.session(),state.session)||
                           incoming.participants!=(1<<state.players.size())-1)
                            throw new IOException("Story PREPARE for wrong room or roster");
                        int slot=0;
                        for(int i=0;i<state.players.size();i++)
                            if(state.players.get(i).id==state.self){slot=i+1;break;}
                        if(slot<=1||!incoming.includes(slot))
                            throw new IOException("Story PREPARE omits this guest");
                        synchronized(lifecycle){
                            if(!closed.get()){
                                story=incoming;storyReadySent=false;storyCommitted=false;
                                readySourceRetired=false;
                                lastQueuedInputSequence=0;inputFrames.clear();firstHumanInputSent.set(false);
                                lastQueuedEyeSequence=0;cameraFrames.clear();firstCameraEyeSent.set(false);
                                worldSnapshot=null;lastWorldSnapshotTick=0;lastWorldSnapshotAt=0;
                                npcWorld=null;npcAssembly.clear();lastNpcTick=0;lastNpcAt=0;objectEvents.clear();lastObjectEventSequence=lastObjectEventTick=0;
                                objectSourceRevoked=false;
                                clearObjectivesLocked();objectiveSourceRevoked=false;
                                record("STORY_GUEST_PREPARED");
                            }
                        }
                        continue;
                    }
                    if(packet.type==RoomWire.STORY_COMMIT){
                        RoomStoryWire.Ticket incoming=RoomStoryWire.parse(packet);
                        synchronized(lifecycle){
                            if(story==null||!storyReadySent||storyCommitted||
                               !story.same(incoming))throw new IOException("Untrusted story COMMIT");
                            storyCommitted=true;
                            record("STORY_GUEST_COMMITTED");
                        }
                        continue;
                    }
                    if(packet.type==RoomWire.STORY_ABORT){
                        RoomStoryWire.Ticket incoming=RoomStoryWire.parse(packet);
                        synchronized(lifecycle){
                            if(story!=null&&story.same(incoming)){
                                story=null;storyReadySent=false;storyCommitted=false;
                                lastQueuedInputSequence=0;inputFrames.clear();firstHumanInputSent.set(false);
                                lastQueuedEyeSequence=0;cameraFrames.clear();firstCameraEyeSent.set(false);
                                worldSnapshot=null;lastWorldSnapshotTick=0;lastWorldSnapshotAt=0;
                                npcWorld=null;npcAssembly.clear();lastNpcTick=0;lastNpcAt=0;objectEvents.clear();lastObjectEventSequence=lastObjectEventTick=0;
                                clearObjectivesLocked();
                                record("STORY_GUEST_ABORTED");
                            }
                        }
                        continue;
                    }
                    if(packet.type==RoomWire.OBJECTIVE_CHUNK){
                        RoomObjectiveChunks.Result result;
                        boolean started=false;
                        synchronized(lifecycle){
                            // A revoked local engine scene may still have
                            // queued old host parts. Drop those value-only
                            // frames without disconnecting the lobby.
                            if(objectiveSourceRevoked)continue;
                            RoomWire.State current=view;
                            if(closed.get()||!storyCommitted||story==null||
                               current==null||current.revision!=story.rosterRevision||
                               objectiveIds==null||objectiveIdsTicket==null||
                               !objectiveIdsTicket.same(story))
                                throw new IOException("Objective data without committed independent binding");
                            // Construct and consume on this reader thread only.
                            if(objectiveAssembler==null)
                                objectiveAssembler=new RoomObjectiveChunks.Assembler(story,objectiveIds);
                            DataInputStream body=RoomWire.body(packet,RoomWire.OBJECTIVE_CHUNK);
                            byte[] bytes=new byte[body.available()];body.readFully(bytes);
                            result=objectiveAssembler.accept(story,bytes);
                            if(result!=RoomObjectiveChunks.Result.REJECTED){
                                // accept() has checked the full canonical header;
                                // this bounded read is for diagnostics only.
                                DataInputStream accepted=new DataInputStream(new ByteArrayInputStream(bytes));
                                accepted.skipBytes(36);
                                long serial=accepted.readLong();
                                if(serial>objectiveReceivingSequence){
                                    objectiveReceivingSequence=serial;started=true;
                                }
                            }
                            if(result==RoomObjectiveChunks.Result.COMPLETE){
                                objectiveSnapshot=objectiveAssembler.latest(story);
                                objectiveSnapshotAtNs=System.nanoTime();
                            }
                        }
                        // Diagnostics cannot hold the lifecycle lock or expose
                        // IDs, records, endpoints or other peer information.
                        if(started)record("OBJECTIVE_GUEST_STARTED");
                        if(result==RoomObjectiveChunks.Result.COMPLETE)
                            record("OBJECTIVE_GUEST_COMPLETED");
                        else if(result==RoomObjectiveChunks.Result.REJECTED)
                            record("OBJECTIVE_GUEST_REJECTED");
                        continue;
                    }
                    if(packet.type==RoomWire.WORLD_SNAPSHOT){
                        final boolean receiveGap;
                        RoomWorldSnapshotWire.Snapshot sample=
                            RoomWorldSnapshotWire.parse(packet);
                        synchronized(lifecycle){
                            RoomWire.State current=view;
                            if(closed.get()||!storyCommitted||story==null||
                               current==null||current.revision!=story.rosterRevision||
                               !sample.matches(story)||sample.tick<=lastWorldSnapshotTick)
                                throw new IOException("Uncommitted or replayed host snapshot");
                            if(current.players.size()<2||current.players.size()>4||
                               RoomWire.storySlot(current,current.self)<2)
                                throw new IOException("Invalid snapshot roster");
                            int seen=0;
                            for(RoomWorldSnapshotWire.Avatar a:sample.avatars){
                                if(a.playerId<1||a.playerId>current.players.size()||
                                   !story.includes(a.playerId))
                                    throw new IOException("Snapshot contains unknown slot");
                                seen|=1<<(a.playerId-1);
                            }
                            if(seen!=story.participants)
                                throw new IOException("Incomplete snapshot roster");
                            receiveGap=receiveCadence.gap(story,worldSnapshot,lastWorldSnapshotAt,receivedAtMs);
                            lastWorldSnapshotTick=sample.tick;
                            worldSnapshot=sample;lastWorldSnapshotAt=receivedAtMs;
                        }
                        if(receiveGap)record("PAIR_GUEST_WORLD_RECEIVE_GAP_OVER_350MS");
                        continue;
                    }
                    if(packet.type==RoomWire.OBJECT_EVENT){
                        RoomObjectEventWire.Event event=
                            RoomObjectEventWire.parse(packet);
                        synchronized(lifecycle){
                            RoomWire.State current=view;
                            if(closed.get()||!storyCommitted||story==null||
                               current==null||current.revision!=story.rosterRevision||
                               !event.matches(story)||lastObjectEventSequence==Integer.MAX_VALUE||
                               (event.sequence!=lastObjectEventSequence+1||
                                event.tick<lastObjectEventTick))
                                throw new IOException("Stale or missing original world event");
                            // A retired local scene cannot consume even one
                            // of these events. Do not accumulate them until
                            // overflow disconnects an otherwise valid room.
                            // The exact ticket and sequence checks above
                            // still apply, including after local retirement.
                            if(!objectSourceRevoked){
                                if(objectEvents.size()>=64)
                                    throw new IOException("Original world object FIFO overflow");
                                objectEvents.addLast(event);
                            }
                            lastObjectEventSequence=event.sequence;
                            lastObjectEventTick=event.tick;
                        }
                        continue;
                    }
                    if(packet.type==RoomWire.NPC_WORLD){
                        RoomNpcWorldWire.Chunk part=RoomNpcWorldWire.parse(packet);
                        synchronized(lifecycle){
                            RoomWire.State current=view;
                            if(closed.get()||!storyCommitted||story==null||
                               current==null||
                               current.revision!=story.rosterRevision||
                               !part.matches(story))
                                throw new IOException("Untrusted original host NPC source");
                            if(part.tick<=lastNpcTick)continue;
                            NpcCompletion completed=npcAssembly.accept(part,receivedAtMs);
                            if(completed!=null){
                                npcWorld=completed.world;lastNpcTick=completed.world.tick;
                                lastNpcAt=completed.firstReceivedAtMs;
                            }
                        }
                        continue;
                    }
                    if(packet.type!=RoomWire.ROSTER)throw new IOException("Unexpected host message");
                    RoomWire.State next=RoomWire.parseState(packet);
                    publish(next);
                }
            }catch(IOException|RuntimeException e){if(!closed.get())failure="Disconnected";}
            finally{close();}
        }
        public void close(){
            synchronized(lifecycle){
                if(!closed.compareAndSet(false,true))return;
                view=null;story=null;storyReadySent=false;storyCommitted=false;
                lastQueuedInputSequence=0;inputFrames.clear();firstHumanInputSent.set(false);
                                lastQueuedEyeSequence=0;cameraFrames.clear();firstCameraEyeSent.set(false);
                                worldSnapshot=null;lastWorldSnapshotTick=0;lastWorldSnapshotAt=0;
                                npcWorld=null;npcAssembly.clear();lastNpcTick=0;lastNpcAt=0;objectEvents.clear();lastObjectEventSequence=lastObjectEventTick=0;
                clearObjectivesLocked();
            }
            readyWriter.shutdownNow();
            closeSocket(socket);heartbeat.shutdownNow();reader.interrupt();inputWriter.interrupt();
        }
    }
}
