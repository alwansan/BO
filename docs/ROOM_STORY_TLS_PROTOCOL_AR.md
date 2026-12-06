## Work68 — recent original pose at host publication (VERSION/PROFILE 14), 2026-12-06

WORLD_SNAPSHOT keeps its existing 37-byte prefix and 19-byte avatar. The last byte now carries two unchanged control bits (0 fire, 1 jump) and bit 2 (value 4) for an accepted original pose received recently at the host when the host publishes the snapshot. The host's sampled original pose sets bit 2; each guest sets it independently from its last accepted original-source receipt and the existing nominal 300ms bound. A seed or retained pose without a recent source has bit 2 clear. Unknown bits are rejected. The Java Avatar exposes control flags separately from recentOriginalPose; raw canonical JNI body/world frames keep the two control bits. Native presentation schema 2 carries the combined bits. All peers must use the same V14 build; V13 is incompatible. No changes to eye payload or other message sizes.

The active mod-owned marker draw skips a peer without the recent-source bit and rechecks that peer's status on the live scoped presentation before GPU submission. Full canonical roster and last reconciled pose are retained. Bit 2 is **host-publication provenance**, not a claim about exact guest position, current remote simulation, source-to-display latency, collision, AI, original model or shared gameplay.

---

## Work68 — source pose heading (room VERSION/PROFILE 13), 2026-12-06

The source-qualified original guest eye/feet callback already captures the actor's forward yaw. Version 12 dropped that yaw in HUMAN_CAMERA_EYE (type 14); the host used heading from the separate pad-intent stream instead. Version 13 appends one signed int32 centidegree yaw to the previous 60-byte body (64-byte body, 72-byte frame). Range [-18000,18000]. Strict exact length, existing sequence/rate/ticket checks and authenticated socket identity remain. VERSION and PROFILE both 13; old v12 peers are intentionally incompatible. The APK/game image and saved data are unchanged by this protocol decision. Other message bodies, JNI shape, COMMIT, TTLs and engine callbacks are unchanged.

Before original feet are accepted, input-derived heading remains a placeholder. Once a slot has an accepted original source pose, its canonical heading is the yaw of that accepted sample; pad input cannot overwrite it, including on a neutral fallback. This also supports an original source turn without translation. Position reconciliation remains speed-bounded; yaw is a bounded absolute visual value, not a weapon or physics command. Last heading is retained if source samples stop (not proof of current motion). New ticket clears the preview. Wire and deterministic kinematics regressions plus the real four-peer TLS synthetic source test are staged; CI not yet verified. No original actor/rendering or two-phone gameplay proof.

---

## Session42 nonblocking scene READY + asynchronous Android diagnostics — PASS
Guest `RoomTls.Client.acknowledgeSceneLoaded` only encodes and enqueues one READY frame on bounded single background sender, with duplicate, roster and stale ticket checks; it does not synchronously call `RoomWire.write` from a future actual BLACK game callback. `true` indicates queued, **not acknowledged/committed**. JVM real TLS run44960452007 SUCCESS (`STORY_READY_ASYNC_PASS`), Android29 KeyStore/Conscrypt44960451936 SUCCESS (`STORY_READY_ASYNC_ANDROID_PASS`).
Android `RoomDiagnostics.event` now performs validated in-memory nonblocking enqueue to a bounded 2048-event single daemon `bo-diagnostic-io`; only worker opens/writes/rotates disk log. Overload emits one generic `ROOM_LOG_EVENTS_DROPPED` marker; export waits boundedly for drain and validates every line. Android29 run44961110132 SUCCESS with `ROOM_LOG_ASYNC_PASS`, `ROOM_LOG_ROTATION_PASS`, `TLS_PLATFORM_PASS`, `STORY_READY_ASYNC_ANDROID_PASS`; source44961110163 SUCCESS. Prior failures were test prematurity and persistent-vs-transient worker name collision, not game/TLS failure. This transports story **control** only. Actual BLACK stage-loaded game-thread callback, shared host campaign, remote human AllyBody/world/AI/quest remain UNIMPLEMENTED; do not request a small owner trial.

---

## Session40 automatic safe TLS story lifecycle diagnostics (2026-11-22)
Android room TLS now emits **hard-coded safe event codes ONLY** through the existing `RoomSession` reporter, independently of the room Dialog visibility. New `RoomTls` server/guest codes: `STORY_HOST_PREPARED`, `STORY_HOST_SCENE_READY` (explicit synthetic/verified caller only; no actual BLACK callback yet), `STORY_HOST_PEER_READY`, `STORY_HOST_COMMITTED`, `STORY_HOST_ABORTED`, `STORY_GUEST_PREPARED`, `STORY_GUEST_READY_SENT`, `STORY_GUEST_COMMITTED`, `STORY_GUEST_ABORTED`, `STORY_GUEST_ROSTER_INVALIDATED`. No user names, IP, PIN, keys or fingerprint data are emitted. Source commits `5c2b82b8`, `8db000a2`, test `6c315af9`; JVM real TLS test **44956473684 SUCCESS** with `STORY_DIAGNOSTICS_PASS` (also PASS 44956904362).
`RoomDiagnostics.read()` now merges the latest rotated event segment and the active event log in one <=128KiB safe export, and rejects lines that are not timestamp plus uppercase safe code. Source `6dc4de0b`, `aa802da8`. New Android29 synthetic instrumentation `b21e0e01` tests log rotation, both markers from one export, and rejection of tampered old log; current run **44957104337** check live. Old Android29 on previous code **44956919973 SUCCESS** (`BO_TLS_ANDROID_PACKAGE_INSTALL_PASS`, `TLS_PLATFORM_PASS`) after cold PackageManager readiness fix; `bash -n` now runs before heavy emulator boot. No owner device trial needed.
Note: These are **TLS story transport** and diagnostics only. No actual BLACK scene load or game/world actor connection exists yet; reported `STORY_HOST_SCENE_READY` reflects a caller asserting its scene, and must not be trusted as proof until a VERIFIED game-thread loader callback is implemented. User prefers a single substantial owner phone trial later; see `docs/MAJOR_DEVICE_TEST_GATE_AR.md`.

---

## Session39 RoomSession facade — verified source, NOT actual engine (2026-11-22)
Original `RoomTls` story transport v3 was isolated from Android `RoomSession`. Commit 86faa014 adds the public fail-closed RoomSession adapter: a per-generation bound game-thread identity, immutable-by-copy `StoryStatus`, host-only `prepareStoryFromGameThread`, `reportSceneLoadedFromGameThread` (host returns all-ready commit gate; client returns whether READY sent) and host `cancelStoryFromGameThread`. Registration resets on any new session/stop. Network threads do not use game API. Commit 5370dcae extends real pinned-TLS `SessionTest` with explicit synthetic game-thread callbacks, wrong mission/stage/epoch, cross-thread denial, no JOIN→READY, abort and second ticket. CI44954581676 SUCCESS with `SESSION_STORY_BRIDGE_PASS` read in job logs. This **does not implement or prove a real BLACK game-thread hook, stage selection, scene loader, scene epoch, scene unload or shared world**. Caller trust is still a limitation: `bindStoryGameThread()` must be invoked exclusively from an independently verified engine callback. Android29 44954581718, lobby APK 44954581624 check current. Only matching v3 apps may interoperate; owner-v2 lobby 2/4 is historical.

---

## Verified current build gates — 2026-11-22
After the initial story transport proof, the host fast-restart test was added. JVM run44953176046 SUCCESS: STORY_WIRE_PASS, STORY_TLS_PASS and ROOM_REHOST_PASS (four immediate same-port TLS Host/Leave/Host iterations, no second simultaneous listener). Android29 emulator run44953176054 SUCCESS: TLS_PLATFORM_PASS explicitly includes host story PREPARE/READY/COMMIT, rapid same-port rehost and Back/host UI. This is an Android emulator running synthetic socket code; it does NOT load real BLACK or test the two owner phones. Source SO_REUSEADDR+bounded 1.5sec retry was prompted by CL ERROR_BINDEXCEPTION; residual owner-device acceptance remains OPEN. Protocol VERSION/PROFILE3 intentionally incompatible with previous owner APK version2. Actual BLACK stage/actor/story synchronization still OPEN.

---

# BO-COOP — TLS story-control handoff, Session38 (2026-11-22)

Scope: real sockets carrying control signals ONLY. NO BLACK engine scene load, bodies, gameplay, shared world, combat or new accepted Android APK.

## Compatibility and fields
- Existing names-only TLS lobby gains four frames: STORY_PREPARE=8, STORY_READY=9, STORY_COMMIT=10, STORY_ABORT=11. RoomWire VERSION/PROFILE raised from 2 to 3. Mixing old v2 app and new v3 app must fail closed; old owner-tested 2/4 proves prior lobby only.
- RoomStoryWire.Ticket fixed 36-byte body bound to the current TLS session (16 bytes), random positive 64-bit token, current roster revision, mission ID 0..7, stage index 0..65535 (format maximum; actual stage mapping unproven), positive scene epoch and compact 4-bit human participant mask (host+one or more guests). No source assets or keys ever sent.
- Player IDs in RoomWire are monotonic and may exceed 4 after repeated disconnects. The STORY participant mask uses CURRENT roster order: host is slot1, guests slots2..4, not raw permanent player IDs. Exact session/roster revision and a new token fence stale/mismatched tickets.
- Host sends PREPARE ONLY when a future game-thread stage-choice hook proves actual mission selection. Host confirms the actual local loaded scene through hostSceneLoaded. Guest can call acknowledgeSceneLoaded ONLY after its real scene loader reports the same mission/stage/epoch. Guest TCP socket does NOT get to choose mission, send a fake COMMIT, or cause game code to run from the network worker.
- COMMIT is emitted ONLY when host + every expected guest sends READY for the exact same ticket. Host cancel/peer departure or roster revision resets/ABORTs. New stage requires new token. No game Start has been wired.
- Current auto-discovery uses TCP24872 and presence UDP1511, no manual PIN/fingerprint/port. TLS certificate is taken from discovered host automatically. This is NOT proven protection from impersonation on untrusted LAN: first-use spoof/MITM risk exists.

## Verification state
- Source-only viewpoint-aware remote ally roster and host mission barrier C++ strict ASAN/UBSAN: CI44951984399 SUCCESS. FIRST mission ID0 and stage0 fixed and tested.
- New RoomStoryWire.java strict malformed/version/session-bound codec and RoomTls.java real TLS host PREPARE/guest READY/host COMMIT integration: CI44952690463 SUCCESS. Job log contained literal STORY_WIRE_PASS and STORY_TLS_PASS. It exercised an actual JVM loopback TLS socket, not Android campaign gameplay.
- Follow-on second mission transition test, Android29 Conscrypt/opaque KeyStore mission handshake test and full Android source/build were added after the preceding successful run; check their NEWEST CI run statuses, do not extrapolate old PASS.
- Exact project adapter for Android packaging includes RoomStoryWire.java via coop/prepare_room_network.py. No new playable APK. Future socket-to-game bridge must run on game thread and never write guest actor memory from socket workers.
- Real remote ally body rendering (host visible to guest), NPC/AI brain independence, actual BLACK engine mission load, movement/combat/quest and one shared world remain OPEN.

## Next engine research
Pinned upstream RanggaCasper/Black-Android v1.5.0 src/game/difficulty.cpp documents eight ZERO-BASED missions (0..7). The previous first mission rejection was a bug fixed in code and tests. The wrapper sub_00124CF0 is an observation candidate for mission entry on selected difficulty. sub_0011B890 and sub_00124F30 are level/difficulty menu bindings. They are NOT a proved callable explicit Start mission API on owner's c5 XBE. kMissionOpen 0x2D0D9E is progression/save data, not a Start switch; do not modify to bypass story flow. Read docs/BLACK_STORY_ENTRY_AUDIT_AR.md and docs/superpowers/plans/2026-11-22-host-story-remote-ally.md.

Owner's current appearance requirement: original local first-person on each phone, independent fullbody ALLY LOOK for every OTHER connected human. This is NOT NPC AI; must prove separate renderer/rig/cleanup before wiring to world. portingpete/Black-2006-Recomp is MIT PC split-screen research, not Android story multiplayer. Protect main, original ISO and user saves; no ISO reupload request.
