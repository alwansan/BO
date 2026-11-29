# Exact integrated guest PART experiment (Work62 continuation)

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
