# Guard original guest object-event dequeue by the attested episode and exact ticket — 2026-11-30

Base 607651ba97cc19ea984548aefb8bc9c038487f4e. Previous Android collector fixture on 266261ecfcf544781e598bcc081919f6ca878e3f: Actions 46350275678/job141621969393 completed success. Clean checkout, synthetic driver 4/4 + collector 9/9; actual AArch64 JNI executed through libndk_translation.so; BO_SCENE_GAP_ANDROID_PASS confirms the interval and actual process-restart rejection on the synthetic app. UDP46350275767 success. This is Android platform evidence, NOT original engine or paired gameplay. The last original paired run remains 46247006864, room/Start/resources only, no common READY/COMMIT. No original inputs or authorized APK delivery certificate verified here.

## Independent source defect and fix

At the pinned base, RoomSession.pollOriginalHostObjectEventFrameFromGameThread checked the original ready ticket, stage and 3s source freshness, but did not require lastSourceStage.originalEpisode to equal originalRunningReadyEpisode BEFORE popping the TLS FIFO. A same-stage reload could return zero (no event) or a queued old event instead of -1. The later isOriginalHostObjectScopeCurrentFromGameThread recheck already rejects the mismatched episode; that is not a reason to let old events enter the native FIFO. This is a source-derived defect, not a proven cause of the Work66 engine timeout.

The updated JNI-facing method rejects this mismatch before dequeue. It passes the exact previously checked ticket to RoomTls.Client.pollHostObjectEvent(expected); the lifecycle lock guards the expected-ticket/commit check and the removal together, so a changed ticket cannot lose a new event to a stale caller. A null/mismatched expected ticket or mismatched queue head consumes nothing. The lower-level no-arg TLS poll retains its transport role. After poll, the session rechecks current commit/ticket before returning data or zero. A subsequent abort can still occur; the existing native authority checks remain necessary. No wire format or version change. The transport queue is not silently drained to keep an invalid scene going: the host must cancel/prepare a new ticket and the guest must independently attest a new original scene; transport FIFO bounds still apply. No writer is enabled, and no local 350ms or network freshness limit changed.

## Reproduction and assertions

Existing RoomObjectEventTlsTest, run on actual loopback encrypted sockets and synthetic stage/part inputs, now includes:
- Wrong expected session and null ticket cannot dequeue the first valid event, which remains readable with exact ticket.
- Same authored stage with changed guest original episode and still-committed old TLS ticket returns -1 even before an event; after host sends another part depletion, continued reads remain -1.
- Host cancels, both sides observe new synthetic episodes, fresh ticket is prepared and independently attested. New event sequence 1 with new token/epoch arrives; old scope is refused, new scope accepted.
Expected markers OBJECT_EVENT_EXACT_TICKET_FIFO_PASS, OBJECT_EVENT_RELOAD_SCOPE_REJECTED, OBJECT_EVENT_FRESH_TICKET_PASS, and existing OBJECT_EVENT_REAL_TLS_PASS. The new checks exercise real network transport, not original scene admission or native write. CI real-lobby core compiles production with Java8 API and tests with Java17; source preflight repeats the test through check_objective_tls.py. No original assets.

The source is edited directly from exact pinned GitHub blobs because local clone is DNS-blocked; local prior ten fixture files match remote blob hashes and are preserved, no local current Java checkout. No local execution of the new Java test is claimed. Source candidate must be checked from actual clean CI, and conclusions recorded. Do not assume these regression markers or original gameplay before observed.

## Remaining blockers

Actual Work66 guest-part timeout after JNI checkpoint4/scene readback was not reproduced; this fix is independent. Original host-origin event, original object lifetime, independent full-frame ordinal and paired V2 engine evidence still missing. Keep BO_COOP_ENABLE_GUEST_PART_APPLY=0, 350ms/30 samples/network TTL, AI, original assets, save and local POV unchanged. No additional telemetry-only loop. Owner-input APK/private engine/visual workflows not dispatched here; no partial phone test.
