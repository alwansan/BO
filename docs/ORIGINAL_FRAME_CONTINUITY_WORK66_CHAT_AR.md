# Chat after Work66 — local frame continuity (2026-11-30)

## Scope and measured starting point

Base: `5656cc1b876c69b371bcb987c2b0c93d3044d817`, branch `experiment/black-coop`.
Read the [Work66 handoff](../memory/sessions/2026-11-29_work66-final-handoff.md)
and [measured blockers](../memory/evidence/WORK66_FINAL_MEASURED_BLOCKERS_2026-11-29.json).
APK [46245843405](https://github.com/alwansan/BO/actions/runs/46245843405)
and dual [46247006864](https://github.com/alwansan/BO/actions/runs/46247006864)
have successful Actions conclusions; the paired result is room/join/Start
and resource acceptance, **NOT shared READY/COMMIT or gameplay**. Both sides
reported continuity reason 1, delta bucket 4 (>1s), then reason 6.
The 350ms rule in level_file_open_contract.hpp and the network/readback
freshness rules are unchanged. No P2, guest writer, AI, local POV or
original asset change.

## What the two paths do

- `room_original_frame_continuity_contract.hpp` contains a detached candidate.
  It consumes independently proved begin/end points of every original full
  frame (ordinal, scene, lifetime serial, correlated resource-pair generation).
  Initial seeding requires a fresh pair. The exact same point must be valid
  at both boundaries; later frames must be strictly consecutive and keep
  scene, lifetime and resource generation. Explicit invalidation, mismatch,
  rollback, skipped/duplicate frame or missing evidence retires the seed.
  A retired resource generation cannot bootstrap again even if wall-clock
  fresh. One consumption per current frame, owner thread only.
  The caller must independently validate the current frame at consumption.
  This is not a network freshness token or a READY decision.
- **No production adapter calls this candidate.** A genuine frame ordinal
  and complete allocation/teardown lifetime coverage are not established
  yet. A pointer, observed callback count, launch episode, file-open
  generation or end-point equality cannot substitute for lifetime proof.
  The synthetic fixture supplies deliberately independent lifetime/frame
  values; its passing result is not evidence of any original engine lifetime.
- Shadow-only `OriginalLocalFrameGapTrace` measures what actually happened
  on the thread between eye-side exact-scope observations. Enter is placed
  immediately before the existing original 1F1080 call; Post is reached
  after that original call, including both existing invalid-span exits.
  The original body still executes once. Post checks the already validated
  running core/P1 identity and compares the core level/stage to the current
  original streaming hint; unreadable or mismatched observations are invalid.
  Existing launch and streaming entry hooks mark a lifecycle boundary.
  These are observed callbacks, not proof of complete lifecycle coverage.
  No output from the trace feeds resourceEvidence, candidateReady, TLS or JNI.

## Safe diagnostic interpretation

New fixed log code (at most 16 changed long-gap categories per process):
`OriginalFrameGap gap=%u entry=%u post=%u faults=%u`.

- gap: 0 clock rollback, 3 >350..1000ms, 4 >1000ms. Short observations reset
  the interval but are not reported.
- entry/post bucket: 0 none, 1 one, 2 two to 29, 3 at least 30 observed
  callbacks **on the eye thread**. An eye callback can occur within a frame,
  so the counts need not be equal. Zero does not prove no other thread ran.
- faults bit 1 invalid post scope, bit 2 changed post scope, bit 4 invalid
  or changed eye endpoint, bit 8 clock rollback, bit 16 observed launch
  or streaming boundary. A zero mask does not prove absence of teardown.
- If >1s and post/entry are nonzero, distinguish missed/throttled eye
  sampling from absence of observed original frame callbacks. If an entry
  has no post, investigate stall/return coverage. If zero callbacks,
  investigate scheduler/frame invocation/ownership before making a claim.
  Neither case justifies renewing a cached scene by itself.

## Reproduction (no assets)

From a fresh source-only checkout:

```sh
g++ -std=c++20 -O1 -g -Wall -Wextra -Werror -pedantic -pthread \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    coop/room_network/test_room_original_frame_continuity_contract.cpp \
    -o /tmp/bo-frame-continuity-test
/tmp/bo-frame-continuity-test
```

Local g++ 14.2.0: ten scenario groups passed with ASan/UBSan. LeakSanitizer
disabled locally. Source Git blob IDs and hashes:
`memory/evidence/CHAT_WORK66_FRAME_CONTINUITY_2026-11-30.json`.
The source preflight includes the test and staging assertions; the asset-free
Android source-units workflow compiles the staged original sources, not an APK.
The parallel source workflow is now sparse /coop/ with LFS off; the pinned
reference/SDK preflight checkout is similarly limited to source directories.
All current workflow push filters were reviewed. No original-engine,
owner-asset APK or private visual lab dispatch is requested here.

## Independent harness 46270458120

Actions: harness-checks job 141369983215 failed, original-engine skipped.
106 tests ran; two errors in test_sound_pool_continuity.py
(test_memory_io, test_restoration_fail_closed): TemporaryDirectory is
hard-coded to /tmp/opencode, which does not exist on the clean runner.
This is a harness portability failure, NOT engine or co-op evidence.
Minimal proposed correction: use the default temporary directory for both
fixtures. This batch leaves engine_lab untouched since changing it would
auto-trigger a workflow that loads owner inputs. Fix in a separately
reviewed asset-free harness-only context; do not wait for that lab.

## Next

Verify source CI and exact staged integration. If an authorized engine/paired
diagnostic build and input/delivery mechanism are available, collect only
aggregate gap categories on BOTH sides of the same APK. Do not publish
raw logs, images, private artifacts or keys. Independently prove original
frame ordinal and all scene teardown/reload invalidation (including same
address reuse, across callbacks/threads); look at the documented original
unload phase path 001EBD60 and actual coverage before installing a lifetime
adapter. Without it keep the existing wall-clock gate and the detached
contract unused in readiness. Preserve the 30-sample stability gates and
350ms network/local freshness. No phone microtests; no shared gameplay claim.
