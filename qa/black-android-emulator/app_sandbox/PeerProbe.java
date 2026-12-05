package org.blacklab.wlan;

import android.Manifest;
import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.os.Process;
import android.os.SystemClock;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** Only a bounded synthetic local peer diagnostic; no game code or assets. */
public final class PeerProbe extends Instrumentation {
    private static final int CLIENT_PORT = 43183, SERVER_PORT = 43184, LIMIT = 4;
    private Bundle args;

    @Override public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        args = arguments == null ? new Bundle() : new Bundle(arguments);
        start();
    }

    private static InetAddress ownedRange(String s) throws Exception {
        if (s == null || !s.matches("10\\.0\\.2\\.[0-9]{1,3}"))
            throw new IllegalArgumentException("endpoint");
        int n = Integer.parseInt(s.substring(s.lastIndexOf('.') + 1));
        if (n < 15 || n > 254) throw new IllegalArgumentException("endpoint");
        return InetAddress.getByAddress(new byte[]{10, 0, 2, (byte)n});
    }

    private static byte[] payload(String nonce, boolean ack, int seq) {
        return (nonce + (ack ? ":a:" : ":q:") + seq).getBytes(StandardCharsets.US_ASCII);
    }

    private static boolean exact(DatagramPacket p, InetAddress peer, int port, byte[] expected) {
        return peer.equals(p.getAddress()) && p.getPort() == port
            && p.getLength() == expected.length
            && Arrays.equals(expected, Arrays.copyOfRange(p.getData(), p.getOffset(),
                                                         p.getOffset() + p.getLength()));
    }

    private static DatagramPacket receive(DatagramSocket socket, long deadline) throws Exception {
        long remaining = deadline - SystemClock.elapsedRealtime();
        if (remaining <= 0) throw new SocketTimeoutException("deadline");
        socket.setSoTimeout((int)Math.min(remaining, 35000));
        DatagramPacket p = new DatagramPacket(new byte[128], 128);
        socket.receive(p);
        return p;
    }

    @Override public void onStart() {
        Bundle result = new Bundle();
        int sent=0, valid=0, invalid=0, mask=0, errors=0;
        boolean appUid=false, permission=false, bound=false;
        String outcome="not_started";
        try {
            Context context=getTargetContext();
            int uid=Process.myUid();
            appUid="org.blacklab.wlan".equals(context.getPackageName())
                && uid>=10000 && uid==context.getApplicationInfo().uid;
            permission=context.checkSelfPermission(Manifest.permission.INTERNET)
                ==PackageManager.PERMISSION_GRANTED;
            if (!appUid || !permission) throw new IllegalStateException("app_identity");
            String mode=args.getString("mode"), nonce=args.getString("nonce");
            if (!"server".equals(mode) && !"client".equals(mode))
                throw new IllegalArgumentException("mode");
            if (nonce==null || !nonce.matches("[0-9a-f]{16}"))
                throw new IllegalArgumentException("correlation");
            InetAddress local=ownedRange(args.getString("local")), peer=ownedRange(args.getString("peer"));
            if (local.equals(peer)) throw new IllegalArgumentException("same_endpoint");
            boolean server="server".equals(mode);
            int localPort=server?SERVER_PORT:CLIENT_PORT, peerPort=server?CLIENT_PORT:SERVER_PORT;
            try (DatagramSocket socket=new DatagramSocket(null)) {
                socket.bind(new InetSocketAddress(local, localPort));
                bound=local.equals(socket.getLocalAddress()) && socket.getLocalPort()==localPort;
                if (!bound) throw new IllegalStateException("local_bind");
                long deadline=SystemClock.elapsedRealtime()+(server?35000:20000);
                if (server) {
                    Bundle ready=new Bundle();
                    ready.putInt("ready",1);
                    sendStatus(1,ready);
                }
                for (int i=0;i<LIMIT;i++) {
                    byte[] outgoing=payload(nonce,server,i);
                    if (!server) {
                        socket.send(new DatagramPacket(outgoing,outgoing.length,peer,peerPort));
                        sent++;
                    }
                    DatagramPacket p=receive(socket,Math.min(deadline,
                        SystemClock.elapsedRealtime()+(server&&i==0?35000:4500)));
                    if (!exact(p,peer,peerPort,payload(nonce,!server,i))) {
                        invalid++;
                        break; // no reply to unexpected traffic; no retry
                    }
                    valid++;
                    mask|=1<<i;
                    if (server) {
                        socket.send(new DatagramPacket(outgoing,outgoing.length,peer,peerPort));
                        sent++;
                    }
                }
                outcome=sent==LIMIT&&valid==LIMIT&&invalid==0&&mask==15?"pass":"packet_mismatch";
            }
        } catch (SocketTimeoutException e) {
            errors++; outcome="timeout";
        } catch (SecurityException e) {
            errors++; outcome="security_exception";
        } catch (IllegalArgumentException | IllegalStateException e) {
            errors++; outcome="admission_or_identity";
        } catch (Exception e) {
            errors++; outcome="socket_or_runtime_error";
        }
        result.putInt("sent",sent);
        result.putInt("validReceived",valid);
        result.putInt("invalidReceived",invalid);
        result.putInt("sequenceMask",mask);
        result.putInt("ioErrors",errors);
        result.putInt("appUidVerified",appUid?1:0);
        result.putInt("internetPermissionGranted",permission?1:0);
        result.putInt("boundOwnedAddress",bound?1:0);
        result.putString("outcome",outcome);
        boolean success="pass".equals(outcome)&&errors==0&&appUid&&permission&&bound;
        finish(success?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
    }
}
