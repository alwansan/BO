// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package org.bocoop.paircollectorfixture;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Log;
import android.widget.TextView;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;

/** Standalone synthetic fixture, never packaged with or linked to BLACK. */
public final class PairActivity extends Activity {
    private static final int PORT = 43183;
    private final CountDownLatch start = new CountDownLatch(1);
    private final AtomicBoolean startSeen = new AtomicBoolean();
    private File journal;
    private boolean host;

    private synchronized void event(String code) throws IOException {
        if (!code.matches("[A-Z0-9_]{1,70}")) throw new IOException("fixture_code");
        String line = String.format(Locale.ROOT, "%013d %s\n", System.currentTimeMillis(), code);
        try (FileOutputStream out = new FileOutputStream(journal, true)) {
            out.write(line.getBytes(StandardCharsets.US_ASCII));
        }
    }

    private void blocked() {
        try { event("FIXTURE_BLOCKED"); } catch (Exception ignored) { /* no private logs */ }
        Log.i("BLACK", "BOFixturePair blocked");
    }

    private void anchors() throws IOException {
        for (int n = 1; n <= 4; ++n) {
            event("FIXTURE_ANCHOR_" + n);
            Log.i("BLACK", "BOFixturePair anchor=" + n);
        }
    }

    private static InetAddress ownedAddress(String text) throws IOException {
        if (text == null || !text.matches("10\\.0\\.2\\.(?:[1-9][0-9]{1,2})"))
            throw new IOException("fixture_address");
        int last = Integer.parseInt(text.substring(text.lastIndexOf('.') + 1));
        if (last < 15 || last > 254) throw new IOException("fixture_address");
        return InetAddress.getByAddress(new byte[]{10, 0, 2, (byte) last});
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        TextView label = new TextView(this);
        label.setText("Synthetic pair collector (no game)");
        setContentView(label);
        try {
            File root = getExternalFilesDir(null);
            if (root == null) throw new IOException("fixture_storage");
            File logs = new File(root, "logs");
            if (!logs.isDirectory() && !logs.mkdirs()) throw new IOException("fixture_storage");
            journal = new File(logs, "coop_room_events.log");
            try (FileOutputStream out = new FileOutputStream(journal, false)) { out.flush(); }
            Intent intent = getIntent();
            String command = intent.getStringExtra("command");
            if ("control".equals(command)) {
                event("FIXTURE_RESTART_CONTROL");
                anchors();
                return;
            }
            if (!"init".equals(command)) throw new IOException("fixture_command");
            String role = intent.getStringExtra("role");
            if (!"host".equals(role) && !"guest".equals(role)) throw new IOException("fixture_role");
            host = "host".equals(role);
            InetAddress local = ownedAddress(intent.getStringExtra("local"));
            InetAddress peer = ownedAddress(intent.getStringExtra("peer"));
            String nonce = intent.getStringExtra("nonce");
            if (local.equals(peer) || nonce == null || !nonce.matches("[0-9a-f]{32}"))
                throw new IOException("fixture_identity");
            new Thread(() -> {
                try { exchange(local, peer, nonce); } catch (Exception ignored) { blocked(); }
            }, "synthetic-transport").start();
        } catch (Exception ignored) {
            blocked();
        }
    }

    @Override public void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        if (host && "start".equals(intent.getStringExtra("command")) &&
                startSeen.compareAndSet(false, true)) {
            start.countDown();
        } else {
            blocked();
        }
    }

    private static void send(DataOutputStream out, String value) throws IOException {
        out.writeUTF(value);
        out.flush();
    }

    private static void expect(DataInputStream in, String value) throws IOException {
        if (!value.equals(in.readUTF())) throw new IOException("fixture_protocol");
    }

    // A single bound TCP connection and exact per-phase challenge/reply/ack.
    // This is NOT game TLS or a story protocol implementation.
    private void round(DataInputStream in, DataOutputStream out, String nonce, String phase)
            throws IOException {
        String challenge = "H:" + nonce + ":" + phase;
        String reply = "G:" + nonce + ":" + phase;
        String ack = "A:" + nonce + ":" + phase;
        if (host) {
            send(out, challenge);
            expect(in, reply);
            send(out, ack);
        } else {
            expect(in, challenge);
            send(out, reply);
            expect(in, ack);
        }
        event("FIXTURE_TRANSPORT_" + phase);
    }

    private void exchange(InetAddress local, InetAddress peer, String nonce) throws Exception {
        if (host) {
            try (ServerSocket server = new ServerSocket()) {
                server.bind(new InetSocketAddress(local, PORT), 1);
                server.setSoTimeout(45000);
                event("FIXTURE_LISTENING");
                try (Socket socket = server.accept()) {
                    runSession(socket, local, peer, nonce);
                }
            }
        } else {
            try (Socket socket = new Socket()) {
                socket.bind(new InetSocketAddress(local, 0));
                socket.connect(new InetSocketAddress(peer, PORT), 15000);
                runSession(socket, local, peer, nonce);
            }
        }
    }

    private void runSession(Socket socket, InetAddress local, InetAddress peer, String nonce)
            throws Exception {
        if (!socket.getLocalAddress().equals(local) || !socket.getInetAddress().equals(peer) ||
                (host ? socket.getLocalPort() : socket.getPort()) != PORT)
            throw new IOException("fixture_socket_identity");
        socket.setSoTimeout(60000);
        try (DataInputStream in = new DataInputStream(socket.getInputStream());
             DataOutputStream out = new DataOutputStream(socket.getOutputStream())) {
            round(in, out, nonce, "PRE");
            anchors();
            if (host && !start.await(60, TimeUnit.SECONDS)) throw new IOException("fixture_start");
            round(in, out, nonce, "START");
            event(host ? "STORY_HOST_PREPARED" : "STORY_GUEST_PREPARED");
            // This worker is independent of the observer AND the TCP worker.
            // Its four measured local increments are synthetic, not engine frames.
            AtomicBoolean progressOK = new AtomicBoolean();
            Thread progress = new Thread(() -> {
                try {
                    long began = SystemClock.elapsedRealtime();
                    for (int n = 1; n <= 4; ++n) {
                        SystemClock.sleep(450);
                        event("FIXTURE_PROGRESS_" + n);
                    }
                    if (SystemClock.elapsedRealtime() - began <= 1000)
                        throw new IOException("fixture_progress_duration");
                    event("FIXTURE_PROGRESS_OVER_1000MS");
                    // Deliberately injected diagnostic categories for collector
                    // compatibility, not a native engine lifetime measurement.
                    Log.i("BLACK", "OriginalSceneGapV2 gap=4 entry=2 post=2 faults=0 skips=" +
                            (host ? "2" : "8") + " boundaries=0 backing=0");
                    progressOK.set(true);
                } catch (Exception ignored) { blocked(); }
            }, "synthetic-progress");
            progress.start();
            SystemClock.sleep(500);
            round(in, out, nonce, "DURING_1");
            SystemClock.sleep(500);
            round(in, out, nonce, "DURING_2");
            progress.join(7000);
            if (!progressOK.get() || progress.isAlive()) throw new IOException("fixture_progress");
            // Different incomplete synthetic checklists despite a healthy link.
            event("ORIGINAL_LOCAL_RUNNING_SCENE_QUALIFIED");
            event(host ? "STORY_HOST_SCENE_READY" : "STORY_GUEST_READY_QUEUED");
            round(in, out, nonce, "POST");
            event("FIXTURE_DONE");
            Log.i("BLACK", "BOFixturePair final=1");
        }
    }
}
