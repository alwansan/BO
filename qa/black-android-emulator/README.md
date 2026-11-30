# BLACK Android emulator lab — مختبر مستقل

## Scope / النطاق
Branch: `qa/black-android-emulator` only. Base: `5656cc1b876c69b371bcb987c2b0c93d3044d817`.
This optional lab does not gate the main co-op team. Do not merge or write into `main` or `experiment/black-coop` from here. The main team may consume the lab with or without its author. No game/AI/save changes, APK build, owner ISO/XBE, private logs/screenshots/identity/keys, private CI dispatch, or owner phone test. No force-push.

## Batch 1 — 2026-11-30: evidence replay and synthetic timing
- [Work66 handoff](https://github.com/alwansan/BO/blob/5656cc1b876c69b371bcb987c2b0c93d3044d817/memory/sessions/2026-11-29_work66-final-handoff.md) and [safe aggregate](https://github.com/alwansan/BO/blob/5656cc1b876c69b371bcb987c2b0c93d3044d817/memory/evidence/WORK66_FINAL_MEASURED_BLOCKERS_2026-11-29.json): [paired run 46247006864](https://github.com/alwansan/BO/actions/runs/46247006864), runner 21e384d, HOST/JOIN/Start and stage resources accepted; neither READY/COMMIT nor shared gameplay established. Both reason=1, deltaBucket=4 (>1 s). Raw sample times unavailable to this lab; the historical record is aggregate-only, not an exact temporal replay. No private artifact downloaded.
- [Harness failure 46270458120](https://github.com/alwansan/BO/actions/runs/46270458120/job/141369983215): 106 tests, two errors in test_memory_io and test_restoration_fail_closed in test_sound_pool_continuity.py: TemporaryDirectory(dir="/tmp/opencode") assumed a missing parent. The original-engine job 141370043509 was skipped. Not evidence of an engine failure or intrusion. Recommend that the owning team use a portable temp directory (or explicitly provision a writable parent) and rerun its harness; this branch changes no upstream test.
- Previous visual workflow at 21e384d checked that /dev/kvm is a character device and configured x86_64 and swiftshader_indirect. That is configuration evidence, not a measured guest ABI, Vulkan draw, or proof of native ARM.
- Reviewed the 57 inherited workflow trigger declarations at the base: automatic pushes restricted to experiment/black-coop (one dispatch-only); none target this QA branch. Do not manually dispatch any inherited workflow. New workflow only triggers on changes to the lab and itself on this exact QA branch, uses read-only checkout, sparse paths, no custom secrets, no assets, no APK/ISO steps.

## Reproduce
Requires Node.js (standard library/runtime only). From the repository root:
```sh
node qa/black-android-emulator/measure.mjs > /tmp/black-synthetic-report.json
diff -u qa/black-android-emulator/synthetic-report.json /tmp/black-synthetic-report.json
```
The script runs 17 assertions before emitting a deterministic aggregate. Input times are integer monotonic milliseconds on one role-local clock, relative to the zero-phase scheduler. Device heartbeats and synthetic engine counter/epoch samples are independently generated; do not derive them from the same delayed poll in real acquisition. No cross-device clock subtraction. Absolute slots suppress same-slot wakeups and count missed slots rather than replaying a burst. Sample Hz is (n-1)/elapsed; it is not FPS. Gap thresholds are strictly >350ms and >1000ms and diagnostic only; never alter network freshness or engine readiness. A gap is classified only with bounding heartbeats and no heartbeat interval above 250ms. Progress observed by the independent signal distinguishes a sparse observer from a *continuous* counter stall, not from every intermittent stall. Constant frame is a stall candidate, missing coverage is unknown; epoch changes or rollback prevent a continuity inference. A stable pointer/counter cannot prove engine lifetime. No fabricated READY/COMMIT.

Synthetic pair: host has observer delay (1300ms gap) with counter progression; guest has a different delay (1200ms gap) with a flat counter and device signal present. These are controls, not measurements of the BLACK engine, Android emulator, or actual room. Result: `synthetic-report.json`.

## Next batch
Run stock Android x86_64 AVDs only, with no game APK or ISO. Verify host KVM access and emulator acceleration, each guest ABI via adb getprop, two independent serials, boot and bounded ADB latency, GLES renderer; Vulkan advertised feature versus actual Vulkan execution must be separated. Use controlled stock/synthetic screens (no personal data) for paired screenshot/pixel evidence; collect only aggregate timing and public synthetic evidence. If ARM translation is present label it translated; never infer native ARM or gameplay from boot. If KVM or either AVD fails, retain a bounded failure classification. Feed independently acquired per-role monotonic signals through the timing analyzer, retaining uncertainty for uncovered intervals. No upstream change or phone request.

## Batch 2 — public stock Android pair
Separate push-only workflow for changes to stock_pair.py or its own workflow. It installs only the public Android 35 google_apis x86_64 SDK image, creates two clean temporary AVDs, and uses no game APK, ISO, private artifact, or custom credential. It never dispatches an inherited workflow. The helper checks Linux KVM API version and emulator -accel-check, launches each guest with -accel on, verifies exact ADB serials, primary ABI and kernel machine, native bridge property, SurfaceFlinger GLES string, Vulkan feature advertisement and (if supported) vkjson device enumeration. Vulkan enumeration is not a draw, and no ARM execution is tested. A boot or successful screenshot is not co-op.

Stock Settings and Display Settings are two public, disposable screen fixtures. The helper checks foreground activity, decodes each actual PNG and records dimensions, SHA256, sampled pixel variation; no PNG/raw output/log is uploaded. Two independent device-side shell heartbeat streams and host ADB polls deliberately omit a block of poll slots. ADB RTT/observation rate is not FPS; device-shell progress does not prove engine progress or rule out all short emulator pauses. No cross-device clock subtraction. Uncovered intervals remain unknown. Aggregate-only CI artifact retained 14 days; logs record the same safe aggregate. Failure stages explicit. The existing 17 deterministic synthetic checks remain separate.

Reproduce on a Linux KVM host with SDK emulator, platform-tools, API 35 google_apis x86_64 image, ANDROID_AVD_HOME pointing to dedicated clean AVDs named black_qa_host and black_qa_guest, and free ADB ports 5554/5556 (the script wipes those dedicated AVDs at boot):
```sh
python3 qa/black-android-emulator/stock_pair.py --self-test
python3 qa/black-android-emulator/stock_pair.py /tmp/black-stock-pair/aggregate.json
```
Use dedicated AVDs only, never owner data. Next: inspect exact CI result, preserve bounded aggregate; if needed repair only this harness, then add a separate public synthetic Vulkan execution probe (not an APK).
