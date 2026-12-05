# Batch 16 — owned-app multi-touch dispatch, cancel, reset, and visible state

Archive regression [47560636268 / job 145800834278](https://github.com/alwansan/BO/actions/runs/47560636268/job/145800834278) passed: 17 timing tests, 15 archived reports, 149 rejected archive controls. Move away from the completed Vulkan tests to a distinct Android input prerequisite.

One clean owned Android 35 x86_64 AVD, same verified public SDK inventory/empty-data, emulator/KVM/libpulse and isolated synthetic Java APK build. No native libs or NDK needed. No game/private APK or ISO, external target, real-person input recording, game injection, co-op or ARM runtime. No raw screen, touch trace, raw coordinates/times or APK retained.

## Event and display contract

[Instrumentation.sendPointerSync](https://developer.android.com/reference/android/app/Instrumentation#sendPointerSync(android.view.MotionEvent)) dispatches to an owned instrumented app window; use that API only, not direct View dispatch, shell tap commands or global injection. Require same Activity, focused own view, stable geometry, same app UID, Android x86_64 identity before the sequence and before each injection. [MotionEvent](https://developer.android.com/reference/android/view/MotionEvent) separates pointer IDs from indexes. Use two synthetic IDs 3 and 9 and one event at a time, exact bounded 12-event sequence. Verify actual onTouchEvent action, count, source, finger type, expected synthetic ID/order/changed ID, coordinates within 4 px, stream downTime and monotonic event times, and active-mask transitions computed from received events. The contract deliberately checks actual indexes in this fixed synthetic sequence; it does not assume indexes are stable in arbitrary Android streams.

| Step | Received action | IDs in event | Active mask after (3=1,9=2) |
|---:|---|---|---:|
|1|DOWN|3|1|
|2|POINTER_DOWN|3,9|3|
|3|MOVE|3,9|3|
|4|POINTER_UP (3)|3,9|2|
|5|MOVE|9|2|
|6|UP|9|0|
|7|DOWN|9|2|
|8|POINTER_DOWN|9,3|3|
|9|MOVE|9,3|3|
|10|CANCEL|9,3|0|
|11|fresh DOWN|3|1|
|12|UP|3|0|

No next event unless the actual receiver accepted the preceding event. No retry on unexpected events, wrong coordinates/identity or lost focus; external 180s instrumentation timeout bounds dispatch calls. CANCEL is injected intentionally for this test, not claimed as an OS-initiated interruption. Normal UP and CANCEL clear active IDs and stream time; fresh DOWN must begin a new stream.

View draws two active-mask quadrants and two unique accepted-step marker quadrants only from receiver state. Independently check baseline and steps 3,4,6,9,10,11,12 using composed-screen samples: 36/36 color points per checkpoint (9 per quadrant), zero matches among the preceding checkpoint's 18 marker points, same view/focus/geometry and actual accepted count/mask before and after. No further injection until each scheduled checkpoint is verified. Limit 12 samples and 10s observation window per checkpoint, no saved bitmap. Color sample acceptance is not a display latency/FPS measurement. Exact independently encoded host event/state tuples and checkpoint parser reject contradictory, partial, duplicated or malformed reports. Preserve bounded accepted prefix and rejection category; do not promote a cancellation-only or dispatch-only result to overall success.

Pass proves this injected multi-touch sequence and view-state correlation on one owned x86_64 AVD; not hardware digitizer, physical touch, gestures in BLACK, gameplay, input latency, generalized input handling, ARM64 or production acceptance. Actual CI pending.

## Batch 16a — source-backed cancellation semantics
[47561733669 / job 145804317400](https://github.com/alwansan/BO/actions/runs/47561733669/job/145804317400) on `ea6fd4338cfa0e80c3bf430b77102c74a5dcd192` failed at the receiver's coordinate check during attempted CANCEL (step 10), not SDK, build, injection-call return, or normal multi-touch. SDK/layout self-tests passed and 35 input oracle negative controls rejected. Synthetic APK built/installed, owned Android 35 x86_64 view 912x1752. Injection calls returned 10/10 attempted; 9 events accepted and 1 rejected (coordinates), active mask 3 at stop. Normal 6-event sequence passed, including ID 9 index 1->0 after ID 3 lifted. Second stream DOWN/POINTER_DOWN/MOVE accepted, reverse ID order 9,3; no accepted CANCEL or post-cancel fresh gesture. Five composed checkpoints (0,3,4,6,9), all 36/36 matching (180 points total), zero previous marker points. Instrumentation result 0, overall false; exact rejected event coordinate values/space were not retained. No root-cause proof for the exact guest binary. Archive `evidence/47561733669.json`; [synthetic archive regression 47561733608](https://github.com/alwansan/BO/actions/runs/47561733608) passed.

Batch 16a corrects only the nonpositional CANCEL coordinate contract. Android [MotionEvent ACTION_CANCEL](https://developer.android.com/reference/android/view/MotionEvent#ACTION_CANCEL) specifies aborting the gesture, clearing all down pointers and not carrying out its normal action. In public AOSP [ViewGroup.java at 785ab04d7a45256610e601345c9d0b0828205362, dispatchTransformedTouchEvent](https://android.googlesource.com/platform/frameworks/base/+/785ab04d7a45256610e601345c9d0b0828205362/core/java/android/view/ViewGroup.java), the cancel branch forwards the event before normal child-coordinate transforms/filtering. The owned TouchView has a nonzero margin. This establishes why requiring child-local positional equality for CANCEL is unsound, not the precise offset or transform observed in run 47561733669. Keep exact coordinate matching (4px tolerance) for all 11 non-CANCEL events and require finite coordinates for all 12. For CANCEL only, record the actual local match boolean (true or false) with explicit cancel_nonpositional policy; do not label a mismatch as verified and do not derive a position action from CANCEL. All actual event action/count/IDs/order/index/source/tool/time/active-mask checks unchanged, including same active mask before cancel and zero after, reset of stream time, fresh DOWN/UP and all eight 36-point visible checkpoints. Keep sender, layout, environment, instrumentation timeout and workflow unchanged. New schema 2 preserves separate coordinate policy and measured cancel match; schema 1 partial archive unchanged. Added both matching/mismatching CANCEL positive fixtures and eight targeted negatives rejecting false policy, nonfinite evidence, malformed boolean, missing source/time or pointer identity, alongside the original 35 controls. No unchanged retry, no direct event dispatch, no forced coordinates, no game, physical touch, ARM or co-op claim. Runtime result pending CI.
