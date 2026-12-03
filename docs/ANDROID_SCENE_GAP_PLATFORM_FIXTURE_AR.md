# Android platform verification for scene-gap collector — 2026-11-30

## Baseline and limits

Base cfae1d54a7544abe4e969253330b28b14a66e461. The previous V2 source head b33e846519b6bfc30710e83f4ce71bcb1f542d68 completed all four source checks successfully (46347475002, 46347475044, 46347474963, 46347475195). The local six source/test files from the previous partial snapshot matched remote blob IDs; git ls-remote/clone remains DNS-blocked. No old local work was merged over the live head.

Actual scene proof still requires original engine execution on both endpoints. APK46245843405 and dual46247006864 establish room/Start/resources only; no READY/COMMIT or shared gameplay. Do not dispatch the owner-input APK or visual/private engine workflows without explicit authorized input/delivery. No owner image, private key, or verified authorized delivery certificate was available in this environment.

## Source evidence, not a lifetime certificate

- WORK_BATCH20_WORLD_XREFS_PINNED_45843350617.json (blob 1b48fdece1118c034c8c319e24260fcfe6b67b65): pinned static scan found two direct world-root write candidates in the same vicinity (0020BF48/0020BF51), 890 read/address candidates. The scan itself denies global coverage, resolved alias writes, function boundaries and runtime reachability. Root pointer reuse is not ruled out.
- WORK_BATCH43_SAME_UNIT_RELINK_45904704260.json (blob 0c2627986e8d5a57db1fb907eb269d8b83b067d1): actual bounded PC restart observation, two publications/maps/membership checks, one paired unlink/removal and one same-slot republication, zero recorded thread/map/membership/removal contradictions. This positively demonstrates one unit lifecycle path, not lifetime of all original core objects or Android readiness.
- WORK_BATCH46_ANDROID_UNIT_LIFECYCLE_SLICE.json (blob 116f502fc12d4bf1448d7f12638b20a1899a27b2): actual ARM64 original function slice 001EB1F0/001EB7F0/001EB440 and list functions with synthetic unit/game memory and unrelated subsystem stubs. It does not prove full engine/campaign or post-frame observation.
- Existing OriginalUnitPublicationActivity is a publication fence, not proof of arbitrary object lifetime. Timer whole/part steps and frame callback count remain nonqualifying as an independent original full-frame ordinal. Do not install new speculative hooks or activate continuity from these facts.

## Asset-free Android platform test

The prior V2 collector was only tested with synthetic Python bytes, so a real Android platform check is useful before any owner-input runtime. Extend the existing isolated ARM64-only JNI smoke application, not BLACK. The original arithmetic JNI assertion remains intact. Test Activity has only two synthetic phases; it invokes actual detached OriginalFrameGapTrace / OriginalLifetimeGapTrace through AArch64 JNI and liblog. No guest address is dereferenced. The baseline emits one old V2 report plus four fixed anchors. The second phase emits a new V2 report with exact synthetic categories gap4, entry2, post2, faults0, skips66, boundaries4, backing2. The app is then force-stopped and restarted, testing that the actual collector rejects the changed process identity rather than accepting a stale anchor.

The driver reuses the existing scene_gap_summary.py unchanged. Checked ordinary ADB on a clean official Google APIs Android 30 x86_64 emulator with ARM64 native bridge. No additional permission, root or access workaround. No raw logs, PID, start ticks, boot ID, key, or device address in the new result. Only the fixed BO_SCENE_GAP_ANDROID_PASS or a bounded failure category. Tests require the exact one-record delta and restart rejection. If /proc identity or logcat access is not available, fail the new test explicitly; do not infer a successful interval or relax production identity checks. This is ONE synthetic Android app on ONE emulator, not an original game or paired engine run.

## Verification

Local partial source:
- Python 3.13: test_scene_gap_runtime.py 4/4; test_scene_gap_summary.py 9/9. Driver tests mock the ADB layer, including call order, bounded wait and exact report/restart checks.
- Host g++ strict C++20 build of the new native fixture with JDK JNI headers and a minimal stdout liblog shim. Architecture macros supplied only for host fixture compilation; this is NOT Android compilation or ARM64 execution. Expected two markers matched; invalid phase/repeated phase rejected. Actual NDK build and execution are solely the new CI test.
- Four new file blob IDs match the locally verified files. No local Android SDK/ADB available. Existing production source and guard files unchanged.

Reproduce from clean checkout: python3 -m unittest discover -s coop/android_arm64_smoke -p test_scene_gap_runtime.py -v; python3 -m unittest discover -s coop/android_visual_lab -p test_scene_gap_summary.py -v. The asset-free Android workflow invokes bash coop/android_arm64_smoke/run.sh with SDK, NDK, JDK and disposable runner emulator; no BLACK owner inputs. Sparse checkout includes only fixture and exact collector/header dependencies; LFS disabled, no artifact upload. Automatically run this test if the relevant dependencies change. Expected push workflows are isolated UDP and actual ARM64 synthetic runtime only.

## Next

Read actual CI result before claiming Android collector operation. If platform access fails, identify the precise failing prerequisite without relaxing privacy/identity; a fixture pass is only collector/platform evidence. The next substantive original-engine work needs authorized paired runtime and independent original full-frame ordinal and teardown/reload/reuse proof; use the documented root writer and unit lifecycle evidence as bounded leads, not as proof. No further repetitive telemetry-only additions. Keep 350ms, 30 samples, network TTL, readiness, AI, save, local POV, assets unchanged. Continue P2 ownership/guest apply according to Work66 when authorized evidence exists. No partial phone test.
