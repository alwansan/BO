package org.blacklab.wlan;

import android.Manifest;
import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.LinkAddress;
import android.net.LinkProperties;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.RouteInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.NetworkOnMainThreadException;
import android.system.ErrnoException;
import android.system.OsConstants;
import java.net.SocketException;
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

    // Bounded snapshot of networks visible to this ordinary app UID. No request
    // for other UIDs' networks, no process-wide binding, VPN bypass, or fallback.
    private static String defaultCategory(ConnectivityManager cm, Network active) {
        if (active == null) return "none";
        NetworkCapabilities caps=cm.getNetworkCapabilities(active);
        if (caps==null) return "unknown";
        if (caps.hasTransport(NetworkCapabilities.TRANSPORT_VPN)) return "vpn";
        return caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)?"wifi":"other";
    }

    private static boolean suitableWifi(ConnectivityManager cm, Network n,
                                        InetAddress local, InetAddress peer) {
        NetworkCapabilities caps=cm.getNetworkCapabilities(n);
        LinkProperties lp=cm.getLinkProperties(n);
        if (caps==null || lp==null || !caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)
            || caps.hasTransport(NetworkCapabilities.TRANSPORT_VPN)
            || !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN)
            || !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_RESTRICTED)
            || !"wlan0".equals(lp.getInterfaceName())) return false;
        boolean owned=false;
        for (LinkAddress address:lp.getLinkAddresses())
            if (local.equals(address.getAddress())) owned=true;
        if (!owned) return false;
        int longest=-1;
        boolean direct=false;
        for (RouteInfo r:lp.getRoutes()) {
            if (!r.matches(peer)) continue;
            int prefix=r.getDestination().getPrefixLength();
            boolean candidate=prefix>0 && "wlan0".equals(r.getInterface())
                && r.getType()==RouteInfo.RTN_UNICAST && !r.hasGateway();
            if (prefix>longest) { longest=prefix; direct=candidate; }
            else if (prefix==longest) direct=direct && candidate;
        }
        return direct;
    }

    private static void confirmSelection(ConnectivityManager cm, Network chosen,
                                         InetAddress local, InetAddress peer) {
        String current=defaultCategory(cm,cm.getActiveNetwork());
        if ("vpn".equals(current)||"unknown".equals(current)||!suitableWifi(cm,chosen,local,peer))
            throw new IllegalStateException("network_changed_or_not_admissible");
    }

    private static String errorCategory(Exception e) {
        Throwable t=e;
        for (int i=0;i<8&&t!=null;i++,t=t.getCause()) {
            if (t instanceof ErrnoException) {
                int n=((ErrnoException)t).errno;
                if (n==OsConstants.ENETUNREACH) return "network_unreachable";
                if (n==OsConstants.EHOSTUNREACH) return "host_unreachable";
                if (n==OsConstants.EACCES || n==OsConstants.EPERM) return "access_denied";
                if (n==OsConstants.EADDRNOTAVAIL) return "address_unavailable";
                if (n==OsConstants.EADDRINUSE) return "address_in_use";
                if (n==OsConstants.ENETDOWN) return "network_down";
                if (n==OsConstants.ECONNREFUSED) return "connection_refused";
                return "other_errno";
            }
        }
        if (e instanceof SocketTimeoutException) return "timeout";
        if (e instanceof NetworkOnMainThreadException) return "main_thread_policy";
        if (e instanceof SecurityException) return "security";
        if (e instanceof SocketException) return "socket_exception";
        if (e instanceof java.io.IOException) return "io_exception";
        if (e instanceof IllegalArgumentException || e instanceof IllegalStateException) return "admission";
        return "other_exception";
    }

    @Override public void onStart() {
        Bundle result = new Bundle();
        int sent=0, valid=0, invalid=0, mask=0, errors=0;
        boolean appUid=false, permission=false, bound=false;
        boolean statePermission=false, networkBound=false, wifiIsDefault=false;
        int matchingWifi=0;
        String defaultNetwork="not_observed", stage="identity", error="none";
        String outcome="not_started";
        try {
            Context context=getTargetContext();
            int uid=Process.myUid();
            appUid="org.blacklab.wlan".equals(context.getPackageName())
                && uid>=10000 && uid==context.getApplicationInfo().uid;
            permission=context.checkSelfPermission(Manifest.permission.INTERNET)
                ==PackageManager.PERMISSION_GRANTED;
            statePermission=context.checkSelfPermission(Manifest.permission.ACCESS_NETWORK_STATE)
                ==PackageManager.PERMISSION_GRANTED;
            if (!appUid || !permission || !statePermission || Build.VERSION.SDK_INT<33)
                throw new IllegalStateException("app_identity_or_api");
            stage="arguments";
            String mode=args.getString("mode"), nonce=args.getString("nonce");
            if (!"server".equals(mode) && !"client".equals(mode))
                throw new IllegalArgumentException("mode");
            if (nonce==null || !nonce.matches("[0-9a-f]{16}"))
                throw new IllegalArgumentException("correlation");
            InetAddress local=ownedRange(args.getString("local")), peer=ownedRange(args.getString("peer"));
            if (local.equals(peer)) throw new IllegalArgumentException("same_endpoint");
            boolean server="server".equals(mode);
            int localPort=server?SERVER_PORT:CLIENT_PORT, peerPort=server?CLIENT_PORT:SERVER_PORT;
            stage="framework_network_selection";
            ConnectivityManager cm=context.getSystemService(ConnectivityManager.class);
            if (cm==null) throw new IllegalStateException("connectivity_unavailable");
            Network active=cm.getActiveNetwork(), chosen=null;
            defaultNetwork=defaultCategory(cm,active);
            if ("vpn".equals(defaultNetwork)||"unknown".equals(defaultNetwork))
                throw new IllegalStateException("default_network_not_admissible");
            for (Network n:cm.getAllNetworks()) {
                if (suitableWifi(cm,n,local,peer)) {
                    matchingWifi=Math.min(2,matchingWifi+1); // 2 means multiple
                    chosen=n;
                }
            }
            if (matchingWifi!=1) throw new IllegalStateException("unique_owned_wifi_not_visible");
            wifiIsDefault=chosen.equals(active);
            stage="network_bind";
            confirmSelection(cm,chosen,local,peer);
            try (DatagramSocket socket=new DatagramSocket(null)) {
                chosen.bindSocket(socket);
                networkBound=true;
                stage="local_bind";
                socket.bind(new InetSocketAddress(local, localPort));
                bound=local.equals(socket.getLocalAddress()) && socket.getLocalPort()==localPort;
                if (!bound) throw new IllegalStateException("local_bind");
                stage="network_recheck";
                confirmSelection(cm,chosen,local,peer);
                long deadline=SystemClock.elapsedRealtime()+(server?35000:20000);
                if (server) {
                    Bundle ready=new Bundle();
                    ready.putInt("ready",1);
                    sendStatus(1,ready);
                }
                for (int i=0;i<LIMIT;i++) {
                    byte[] outgoing=payload(nonce,server,i);
                    if (!server) {
                        stage="network_recheck";
                        confirmSelection(cm,chosen,local,peer);
                        stage="send_request";
                        socket.send(new DatagramPacket(outgoing,outgoing.length,peer,peerPort));
                        sent++;
                    }
                    stage="receive";
                    DatagramPacket p=receive(socket,Math.min(deadline,
                        SystemClock.elapsedRealtime()+(server&&i==0?35000:4500)));
                    if (!exact(p,peer,peerPort,payload(nonce,!server,i))) {
                        invalid++;
                        break; // no reply to unexpected traffic; no retry
                    }
                    valid++;
                    mask|=1<<i;
                    if (server) {
                        stage="network_recheck";
                        confirmSelection(cm,chosen,local,peer);
                        stage="send_ack";
                        socket.send(new DatagramPacket(outgoing,outgoing.length,peer,peerPort));
                        sent++;
                    }
                }
                outcome=sent==LIMIT&&valid==LIMIT&&invalid==0&&mask==15?"pass":"packet_mismatch";
                if ("pass".equals(outcome)) stage="complete";
            }
        } catch (SocketTimeoutException e) {
            errors++; outcome="timeout"; error=errorCategory(e);
        } catch (SecurityException e) {
            errors++; outcome="security_exception"; error=errorCategory(e);
        } catch (IllegalArgumentException | IllegalStateException e) {
            errors++; outcome="admission_or_identity"; error=errorCategory(e);
        } catch (Exception e) {
            errors++; outcome="socket_or_runtime_error"; error=errorCategory(e);
        }
        result.putInt("sent",sent);
        result.putInt("validReceived",valid);
        result.putInt("invalidReceived",invalid);
        result.putInt("sequenceMask",mask);
        result.putInt("ioErrors",errors);
        result.putInt("appUidVerified",appUid?1:0);
        result.putInt("internetPermissionGranted",permission?1:0);
        result.putInt("boundOwnedAddress",bound?1:0);
        result.putInt("networkStatePermissionGranted",statePermission?1:0);
        result.putInt("matchingWifiNetworks",matchingWifi);
        result.putInt("selectedWifiIsDefault",wifiIsDefault?1:0);
        result.putInt("explicitWifiBound",networkBound?1:0);
        result.putString("defaultNetworkCategory",defaultNetwork);
        result.putString("failureBoundary",stage);
        result.putString("errorCategory",error);
        result.putString("outcome",outcome);
        boolean success="pass".equals(outcome)&&errors==0&&appUid&&permission&&bound
            &&statePermission&&matchingWifi==1&&networkBound;
        finish(success?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
    }
}
