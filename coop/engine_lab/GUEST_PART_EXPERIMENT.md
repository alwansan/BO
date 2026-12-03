# Exact integrated guest PART experiment (Work62 continuation)

## Work67 connection preflight (2026-12-03)

The retained test identity expired. A connection-only run with that identity
failed TLS (category5); a new private seven-day test identity joined with
roster2/exit0 using unchanged certificate validation. No production identity
or trust policy was changed. `PrivatePartJoinDiagnostic` reports only fixed
certificate-validity and connection-state categories and never prepares or
attests a story. Compile it with the current RoomSession/fixture sources before
replaying an old experiment; do not disable certificate expiry checks.

Use `guest_part_runtime.py --java /absolute/matching/host/java` when PATH would
select a different JVM. In this lab Linux Java could not load the retained
Android `liblog.so` dependency; the existing Termux JVM is the matching host.
Keep private identities out of commits/artifacts. Connection success alone
does not verify engine application, ABORT, host-origin destruction or co-op.

Production remains `BO_COOP_ENABLE_GUEST_PART_APPLY=0`. This runner does not
change that setting, build/instrument a library, manufacture a transition, or
call an original function itself.

## What is already achieved

Work62 records an original-engine run with live JNI/TLS: exit 0, >=1800 frames,
the exact `ApplyOriginalGuestPartOnFrame` body, consumed inbox without poison,
original health depletion and original collision ray hit -> miss. Its private
log remains at
`/tmp/opencode/bo-android-campaign.LRBGg5EP/live-collision-effect-fw8b698o/private-run.log`.
The integrated success and final collision markers were independently located
there during this continuation. The original result's adapter-body SHA256 is
`c62875853a74a6777e2bb6a0b03a79e796ad6650c9f3b67f1fc1b3e827a3eedc`.
No new engine run is implied by finding that log.

## Exact missing runtime evidence

* Guest launch matching was **fixture seeded after scene load**, including 30
  simulated match observations. Native scene qualification was real, but the
  actual guest frontend -> authenticated PREPARE -> original stream -> stable
  running scene chronology was not exercised.
* The same integrated adapter's ABORT-before-write and ABORT-after-readback pair
  did not complete: STATE records a timeout at >=7080 frames without markers.
  Results from the older alternate `PrivatePropPartIO` writer cannot fill this.
* Reload rejection was tested on earlier paths; repeat it for the exact
  integrated adapter before considering any production opt-in.

The writer ABI is not the missing implementation: the current source already
calls `001E5070` with EAX=the freshly resolved local prop and
`(partIndex, healthBits, 1)` under `TryWithGeneration`. It resamples full prestate,
checks depletion inside the lease, and checks room authorization outside the
lease. The publication guard is not a license to replace authored identity.
Keep the existing level/stage/unit publication + authored prop ordinal and part
identity; never transfer a source pointer or substitute pool/index ordering.

## Next bounded original-engine replay

Use the **existing ARM64 Android/Termux JVM host namespace**. This harness was
subsequently checked as aarch64 with `java` resolving to
`/data/data/com.termux/files/usr/bin/java`; ARM64 ELF is not a blocker here.

Supply the existing compiled Work62 TLS fixture, private test identity and
existing transition file (not newly invented JSON). All paths are
private inputs; none is exported in `aggregate.json`.
Important source limit: with live JNI enabled, `ApplyPrivatePropRoomEvent`
calls `PrivatePreparePartAuthority` using the sampled local part; it does not
read that external file. Thus this replay tests original writer/authorization
behavior with a real TLS fixture, NOT independent host-originated destruction.

```sh
python3 coop/engine_lab/guest_part_runtime.py \
  --library "$LAB/private-android-adapter.so" \
  --classes "$WORK62_CLASSES" --identity "$WORK62_IDENTITY" \
  --transition "$WORK62_HOST_TRANSITION" --iso "$OWNER_ISO" \
  --allowed-library-dir "$JVM_ALLOWED_LIBRARY_DIR" \
  --output "$NEW_PRIVATE_TRIAL" --mode abort-before --seconds 125
```

After diagnosing that run (not blindly retrying timeouts), run `abort-readback`
with a distinct output directory and the same source-produced transition.
`matched` replays the prior positive control if fixture timing changes.
The runner requires existing integrated markers and, except before-write abort,
the original scope/collision check. Passing is **lab-only**: neither Android
Activity chronology, two-device world apply nor production readiness is claimed.
It deliberately has no reload mode until that experiment is implemented in the
exact integrated library; an environment flag alone is not a reload proof.

Local checks:

```sh
python3 -m unittest discover -s coop/engine_lab -p test_guest_part_runtime.py -v
```

These four tests validate orchestration/reporting only, not original gameplay.
Parent session owns RESTORE/STATE updates; no sound/eye/stage-resource files
were changed.

## JNI boundary investigation (2026-11-29)

The actual abort-before engine replay terminated with SIGSEGV (`exit=-11`) at
>=1500 frames. Last JNI checkpoint was 3, immediately before `NewObject`; no
checkpoint 4, TLS-delivered or abort-verified marker occurred. This brackets
progress, **not the crashing thread or root cause**. The last scene readback was
`[1,1,1,0,0,0]`. Private evidence:
`/tmp/opencode/bo-guestpart-abort-before-20261129-a/aggregate.json`.

The old library SHA256 is
`e3d37c81c72b3e2c860fd64d836875165deeb28f37d49958f4deed3003af1ea0`.
It lacks the newer Java-hosted-runtime flag, but compiled `InstallAbortTrace`
already checks `BO_HEADLESS_PROP_LIVE_JNI` and returns before either `signal`
call. That flag was set during the failed replay. Its compiled JNI startup
also reuses the existing JavaVM; the signal-reset branch is only for creating
a new VM. Therefore merely rebuilding the host to add the newer flag is not
a source-backed fix for this failure.

Added `GuestPartJniBoundary.java` and `guest_part_jni_boundary.cpp` for an actual
JVM/native-thread diagnostic **without engine entry**. It snapshots SIGSEGV and
SIGABRT disposition, loads the old library, warms the actual Work62 fixture,
then attaches a native thread with the SDK's 64 MiB stack and invokes that
fixture's constructor and close method through JNI. It never installs a handler.
Each `BO_GUEST_PART_SIGNAL` record is:
`phase signalOrdinal dispositionSame isDefault isIgnored`; ordinals 0/1 mean
SIGSEGV/SIGABRT. Phases 0/1/2/3/4 mean baseline/after-library-load/after-warm/
before-NewObject/after-NewObject.

Both actual 15-second-bounded diagnostics exited 0, completed construction,
retained both dispositions at all five boundaries, and had zero JNI warnings
or JVM fatal markers:

* OpenJDK JNI header:
  `/tmp/opencode/bo-guestpart-jni-boundary-u_iok3tv/aggregate.json`
* Android-default JNI header (same as the private bridge):
  `/tmp/opencode/bo-guestpart-android-jni-91wf4sy5/aggregate.json`

Both were compiled with the actual Termux `clang++`, C++17,
`-Wall -Wextra -Werror -pedantic -shared -fPIC -pthread`; the first additionally
uses the installed OpenJDK `include` and `include/linux` directories.
The Java probe is compiled with `javac --release 17 -Xlint:all -Werror`, using
the existing Work62 classes. Run its main with the same JVM flags as the replay,
`BO_HEADLESS_PROP_LIVE_JNI=1`, `BO_HEADLESS_PROP_INTEGRATED_ADAPTER=1`,
the existing identity environment variable, and two private allowed-namespace
library copies: probe first, unchanged integrated adapter second.

This excludes generic fixture construction, JNI-header selection and library
load-time handler replacement as reproduced causes. It does not prove signals
remain unchanged after original engine entry. No engine replay was repeated
and no speculative host/PIC rebuild was made. Next justified diagnostic is
read-only signal/thread observation inside the exact engine process at JNI
entry and immediately around `NewObject`, or a debugger identifying the actual
faulting thread—not a claim that the constructor caused the crash.

## Safe bounded progress summary — Chat Work66, 2026-11-30

The latest corrected abort-before trial in Work66 reached JNI checkpoints 1..4
and all six scene readback bits, then timed out without TLS/application markers.
The Java fixture now already emits bounded GUEST_PART_FIXTURE_PROGRESS changes;
the original runner did not include them in aggregate.json. The report adds
fixtureProgress from exact fixed-field rows: host-start, guest-join-roster,
prepare-attest, both-commit, together with last observed host/guest RoomSession
phase, host roster count and commit booleans. These observations precede each
advance() call and can race with asynchronous RoomSession work. Not a crash
thread, definitive stall diagnosis, or readiness proof. A capped sequence may
be censored; missing or ambiguous/malformed rows are reported explicitly, with
no raw log lines/identities/addresses. The existing acceptance predicates are
unchanged and remain separate. Old reports without this marker remain usable.

The new report and fixture tests do not run the original engine. When the owner
has the existing authorized inputs, compile the updated fixture in fresh private
classes and perform the already prescribed bounded abort-before replay; examine
fixtureProgress first, without extending the timeout or jumping to abort-readback.
The historical local-seeded fixture still cannot prove an independent host action.

## 2026-12-01 — Positive integrated fixture milestones, paired evidence review

The old 32-change report is pre-advance and can be censored before a later phase.
The integrated fixture now emits at most eleven fixed, one-time positive
boundary rows (GUEST_PART_FIXTURE_MILESTONE step=N), separately from that cap:
1 host HOSTING observed; 2 guest JOINED + host roster size two observed;
3 host PREPARE request returned true and ticket captured; 4 exact guest ticket
match; 5/6 host/guest stage observation returned true; 7/8 host/guest attest
returned the expected 1/2; 9/10 first positive host/guest commit observation
(either order); 11 existing advance guard evaluated true. 9/10 are separate,
non-atomic observations, not a simultaneous commitment certificate.
The runner reports lastPositive/firstUnobserved for each role, with invalid or
ambiguous sequences rejected and older captures explicitly not-observed.
An unobserved boundary is not a failed boundary; a hang, lost output or crash
can suppress a row. No acceptance, timeout, fixture preparation/writes,
or game state changes. These are the two RoomSession roles of a local integrated
fixture, NOT two original Android processes, original scene lifetime, or
independent host origin.

Use the existing authorized ARM64 Android/Termux JVM namespace only. Rebuild
the updated Java fixture and its matching RoomSession/TLS dependencies in a
fresh private classes directory, with the already authorized exact integrated
adapter library, test identity, original source-produced transition and owner
ISO retained privately. Check the library is the existing Work62 integrated
adapter, Java resolves in the same compatible namespace, the allowed library
copy directory is writable, output is new/private, and all inputs/handling are
explicitly authorized. Do not create substitute inputs or dispatch private
workflows. Use the existing command above with --mode abort-before --seconds
125; no APK/ISO build/dispatch. The ISO path is a previously authorized input
to the established private engine replay, not permission to obtain an ISO or
run it elsewhere. Review fixtureMilestones first, then fixtureProgress,
integratedCheckpoints, sceneReadbacks and acceptance markers. If malformed,
missing, or contradictory, classify unknown; do not retry blindly. If stage 3
is reached but step 4 is unobserved, prioritize ticket delivery/match; if steps
5..8 stop, inspect the exact first unobserved observe/attest boundary; if one
commit is witnessed, investigate the other role before event delivery. If
step 11 is seen but no TLS delivery, the next boundary is the existing
prepare()/event receive path, not scene acceptance. These are investigation
priorities, not causes. No abort-readback until diagnosis.

For actual paired Android, use the already existing role-specific, same-process
pre-Start/final V2 collector in dual_runner (not the fixture milestones).
V2 gap/entry/post/faults/skips/boundaries/backing may narrow the observer vs
engine gap, but complete original ordinal and lifetime/reuse evidence remain
required; absence or a constant callback counter does not prove continuity.
See [paired review](../../memory/sessions/2026-12-01_chat-work66-paired-gap-milestones.md).
