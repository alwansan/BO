// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package org.bocoop.arm64smoke;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

/** Only the asset-free Android fixture accepts these synthetic phases. */
public final class SceneGapActivity extends Activity {
    private static native boolean emitSceneGap(int phase);
    private int lastPhase;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        System.loadLibrary("bo_arm64_smoke");
        acceptPhase(getIntent());
    }

    @Override public void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        acceptPhase(intent);
    }

    private void acceptPhase(Intent intent) {
        int phase = intent.getIntExtra("scene_gap_phase", 0);
        if (phase != lastPhase + 1 || phase > 2 || !emitSceneGap(phase)) {
            finish();
            return;
        }
        lastPhase = phase;
    }
}
