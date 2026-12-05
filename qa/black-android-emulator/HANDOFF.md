# BLACK emulator lab — handoff to co-op team (2026-11-30)

**Available, optional, independent.** Work only on `qa/black-android-emulator` here. Main team may use or ignore the lab, with or without this assistant. Do not merge the lab as a dependency or infer readiness of the game.

| Evidence | Run | What is established |
|---|---|---|
| Earlier actual BLACK pair | [46247006864](https://github.com/alwansan/BO/actions/runs/46247006864) | HOST/JOIN/Start and resources; >1 s observation gaps; no READY/COMMIT |
| Harness failure | [46270458120](https://github.com/alwansan/BO/actions/runs/46270458120/job/141369983215) | Missing temp parent, not engine failure |
| Synthetic scheduler | [46343988357](https://github.com/alwansan/BO/actions/runs/46343988357) | 17 deterministic controls |
| Stock Android pair | [46349480266](https://github.com/alwansan/BO/actions/runs/46349480266/job/141619443654) | KVM, two x86_64 AVDs, ADB, GLES, distinct Settings screenshots, both shell heartbeats during >1 s polling gaps |
| Native x86_64 Vulkan draw | [46351688184](https://github.com/alwansan/BO/actions/runs/46351688184/job/141626453717) | 288 triangle + 736 clear pixels per device, no wrong pixels |
| ARM64 translated CPU/Vulkan | [46353825327](https://github.com/alwansan/BO/actions/runs/46353825327/job/141633163566) | AArch64 ELF direct shell execution and exact readback on x86_64 guests |
| Native ARM Linux feasibility | [46356071421](https://github.com/alwansan/BO/actions/runs/46356071421/job/141640339544) | Native AArch64 CPU arithmetic; missing /dev/kvm, no Android emulator or SDK tools, no guest attempted |

## Reuse
Read README and safe JSONs under evidence/. On this branch with Node.js, run:
```sh
node qa/black-android-emulator/verify_evidence.mjs
node qa/black-android-emulator/measure.mjs
```
The archive verifier checks report consistency and scope, not cryptographic authenticity or fresh execution. Use the linked CI job logs for provenance. Stock emulator/Vulkan tests may be rerun from the instructions in README on a clean dedicated environment, with no private files or APK. The main team may adapt the independent clock/coverage methodology within its own authorized workflow.

Do not interpret shell heartbeats as engine-frame continuity, observer rate as FPS, a missing heartbeat as a proven freeze, or a fixed pointer as proof of lifetime. The actual historical pair has only a safe aggregate, not exact timestamp replay. READY/COMMIT and shared gameplay remain unproved in this lab.

## Next action
No unchanged-infrastructure retries. Native ARM Android is blocked on the tested runner, not universally impossible. Reopen that optional path only if an authorized native ARM host with usable KVM and native emulator becomes available. If the main team requests a specific new diagnostic, scope it to synthetic input and this branch; never start the private ISO/APK workflows or require a partial phone test.

## Optional direct Wi-Fi diagnostic — update 2026-12-01
[Google interconnect documentation](https://developer.android.com/studio/run/emulator-networking-interconnect) requires a running Android Emulator 36.5+ for the shared Wi-Fi experiment. Latest attempt [46585965799 / job 142431810488](https://github.com/alwansan/BO/actions/runs/46585965799/job/142431810488) at `7a1f94312cffa892af442dc8f5fe8f0eeb3c6e50`: SDK package 37.3.10 installed, x86_64 launcher selected, runtime version command failed with exit 127 and missing_runtime_library. No guest boot or packet exchange; direct and legacy comparison are unverified. Prior attempts 46584535518 and 46584987676 failed before boot as well. See README batch 9 and the three archived safe reports. Do not retry unchanged environments or treat this as a game failure. The earlier successful x86_64 pair and translated AArch64 Vulkan results remain separately available. No new co-op acceptance gate.

### Targeted libpulse follow-up (owner-authorized; result pending)
Read-only RAFT reference [run.sh 36–43](https://github.com/alwansan/raf/blob/cabcf6a39767de36e004cb310d6bc126bd2a4d0c/qa/android-visual-validation/fire34/run.sh#L36-L43), successful run 46504440884. BLACK now tests whether the exact SDK QEMU libpulse.so.0 dependency is missing before version interrogation; only then a single libpulse0 repair is permitted on the disposable hosted Ubuntu runner. No repair or network retry without the specified evidence and a successful version/boot. No new co-op gate or game evidence.

### libpulse follow-up result
[46589555346](https://github.com/alwansan/BO/actions/runs/46589555346/job/142443731503) verified the exact missing libpulse.so.0 and the one conditional libpulse0 repair. Runtime 37.3.10 and two stock x86_64 AVD boots verified, unique owned wlan0 addresses and no redirections; direct route predicate unverified, no UDP transmitted. Current next diagnostic is bounded source-qualified route output classification, not an additional dependency hypothesis. No network success yet.

### Direct Wi-Fi route boundary — final observed result
[46591117078 / job 142448906433](https://github.com/alwansan/BO/actions/runs/46591117078/job/142448906433) at `eac819d4c6b3032c668394de51c04b2cb597d98e`: exact libpulse repair, runtime 37.3.10, both clean x86_64 AVD boots, distinct owned wlan0 addresses, no forwarding confirmed. HOST direct source-qualified wlan0 route verified; GUEST route lookup and default-source diagnostic returned exit 2/unreachable. No packets or legacy phase attempted. Disposition BLOCKED_GUEST_DIRECT_ROUTE_UNREACHABLE; UDP and game remain unverified. Do not repeat unchanged or force routes; optional future investigation requires a new justified authorized hypothesis. Safe report `evidence/46591117078.json`.

### Owner-authorized new order/role matrix (pending actual CI)
Previous route asymmetry could not distinguish neutral AVD identity/launch order from the host/guest labels; no game roles had actually executed. See README batch 10. New matrix observes fixed A/B slots before roles, two sequential boot orders on disposable clean AVDs, read-only Wi-Fi/LinkProperties/route-table/route-selector categories at initial and settled snapshots, and logical role projections. UDP is allowed only on two confirmed strict direct routes with stable owned addresses and no forwarding; at most one shared packet phase. No new co-op dependency or acceptance change. Await exact CI aggregate before drawing conclusions.

### Order matrix actual result and new readiness variable
[46669902378 / job 142721944614](https://github.com/alwansan/BO/actions/runs/46669902378/job/142721944614): both orders booted; the second device initially lacked Wi-Fi in both. A->B remained B disconnected at settled check; B->A reached both owned addresses and strict direct routes but first/second address equality failed because A was initially missing its address. Zero packets, legacy untested. The next bounded experiment changes only passive readiness sampling: require two consecutive complete, connected, same-address, direct-route snapshots, then recheck both routes and no forwarding before each direction. No role causation proved. See README batch 10a; safe report `evidence/46669902378.json`.

### Direct Wi-Fi infrastructure diagnostic — SUCCESS (2026-12-01)
[46672207660 / job 142730193997](https://github.com/alwansan/BO/actions/runs/46672207660/job/142730193997), source `e7ae5ba3a4fb135fbecccb2117c6a91893e2f6e2`, safe aggregate `evidence/46672207660.json`. Emulator runtime 37.3.10, KVM, x86_64 guests; exact libpulse repair, stable complete WLAN/address/route readiness in both boot orders at 22.873 s and 30.655 s from observation start. A->B launch order: actual four requests/four matching ACKs in each direction, both peers' counts exact, no errors or unexpected packets, no port mappings. Reversed order: stable routes, packet budget not repeated. WiFiPacketStream-disabled control lacked a distinct owned pair after seven observations; no legacy datagrams. Direct infrastructure verified with structural legacy address control; not game/app/READY/COMMIT proof. Reuse the existing bounded diagnostic and wait for two complete stable Wi-Fi/route observations instead of assuming boot-complete means network-ready. No more unchanged runs; no dependency or acceptance gate on co-op.

### Offline archive regression — 2026-12-05
The existing verifier additionally checks the archived Batch 10b WLAN success (46672207660), including both stable launch orders, one packet-bearing phase, exact request/ACK counts, route and no-forwarding guards, and the structural-only legacy address control. Fourteen targeted mutations must fail at their intended boundary. The six original report checks and eight negative controls remain unchanged. This is archive consistency only; no emulator restart, game evidence, or new co-op gate. No private inputs are needed.

### Owner-directed app-UID diagnostic and ARM64 alternatives — 2026-12-05
Routine isolated lab decisions are authorized; do not wait for ARM64. Previous archive regression passed CI [47460361191 / job 145484114676](https://github.com/alwansan/BO/actions/runs/47460361191/job/145484114676): 17 synthetic tests, six prior archives plus WLAN archive, 8+14 rejected negative controls. New Batch 11 ([scope](app_sandbox/README.md)) tests actual app-UID direct UDP on one stock x86_64 pair using only a locally source-built synthetic instrumentation package. First managed ARM candidate: Firebase Test Lab Arm AVDs; dedicated Apple Silicon/HVF and catalog-selected physical ARM64 Android also conditional alternatives. No external project access/quota or native ARM64 execution established. Read exact app CI aggregate before any result claim; no repeat of unchanged failures, no private ISO/APK or co-op edits.

### Batch 11a — app failure localized; explicit framework Wi-Fi follow-up
[47548109370 / job 145761291446](https://github.com/alwansan/BO/actions/runs/47548109370/job/145761291446): synthetic APK build/install, two x86_64 boots, stable WLAN, shell route admission, app UID/INTERNET/local socket bind verified. Client zero completed sends with generic socket/runtime error; server timeout; reverse not attempted. No root cause or measured packet loss. Archive `evidence/47548109370.json`. One changed app diagnostic now selects unique app-visible owned direct Wi-Fi and explicitly binds the individual UDP socket using public Android API; adds bounded error-stage/category and no-forwarding failure observation. See [Batch 11a scope](app_sandbox/README.md). No VPN/route alteration, no fallback or unchanged retry; app UDP remains unverified pending CI. ARM64 alternatives unchanged and not provisioned.
