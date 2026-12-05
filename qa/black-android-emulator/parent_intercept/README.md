# Batch 20 — framework-generated child cancellation on parent interception

[Archive regression 47572264194 / job 145837549695](https://github.com/alwansan/BO/actions/runs/47572264194/job/145837549695) passed: 17 timing tests, 21 archives and 338 negative controls. Reviewed Batch 16a actual receiver and instrumentation source: it explicitly injects CANCEL, not parent interception. New independent Java-only self-target package, one non-exported Activity, one public API35 x86_64 AVD under existing runtime/KVM/libpulse and SDK inventory gates.

Android [ViewGroup.onInterceptTouchEvent contract](https://developer.android.com/reference/android/view/ViewGroup#onInterceptTouchEvent(android.view.MotionEvent)) and [gesture guide](https://developer.android.com/develop/ui/views/touch-and-input/gestures/viewgroup) specify that the child receives cancellation when its parent intercepts, and subsequent events go to the parent. Parent policy uses actual MOVE position at or above 65% of the inset child width and active child ownership; not the injection step number. No manually dispatched event or direct call to a receiver; Activity.dispatchTouchEvent override audits real ingress and calls super exactly once for admitted events. Instrumentation arms only the audit correlation, then calls sendPointerSync for ordinary DOWN/MOVE/UP, with explicit guard against other actions. Compare exact action, source, tool, pointer ID, down/event times, raw coordinates, and ordered actual callbacks; no raw times/coordinates retained. Nested nonzero margins, stable focus, same parent/child objects and geometry. Check local positional coordinates within 4px on every non-CANCEL callback; CANCEL finite and identity/time verified, record actual local match or mismatch without requiring positional equality. Receiver owns separate child/parent active IDs, counts cancels and terminal UP, rejects resumed child work after interception.

| Injected step | Observed callback contract | Active owner afterward |
|---|---|---|
| 1 DOWN id3 | inspect false; child DOWN | child |
| 2 MOVE id3 | inspect false; child MOVE | child |
| 3 MOVE id3 | inspect true; child CANCEL | parent |
| 4 MOVE id3 | parent MOVE | parent |
| 5 UP id3 | parent UP | none |
| 6 DOWN id9 | inspect false; child DOWN | child |
| 7 UP id9 | inspect false; child UP | none |

The trigger MOVE is not also required as parent onTouchEvent delivery; parent handling of later MOVE and UP is required. Exactly one intercept and child CANCEL, one parent MOVE and UP, one fresh child UP, zero injected CANCEL, all seven ingress dispatches handled; no child UP in cancelled stream. Six composed checkpoints at steps 0/2/3/5/6/7, 36 interior RGB points each and zero previous marker points, bounded in-memory screenshots only. Oracle rejects altered callback order, injected CANCEL, positional mismatch, wrong pointer/time/source, missing parent completion, missing fresh child gesture, missing display. Positive fixtures allow both measured CANCEL coordinate outcomes; partial prefix is not success. No retry; stop on failure, retain bounded accepted prefix/rejection category. This tests Android ViewGroup dispatch in an owned hierarchy, not OS window-manager/focus-loss cancellation, physical touch, input latency, general gestures, game input, native ARM64 or co-op. Source-only workflow trigger excludes README; compile/CI/runtime pending.
