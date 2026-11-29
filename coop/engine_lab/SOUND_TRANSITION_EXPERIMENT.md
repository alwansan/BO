# Paired original sound transition experiment — lab only

## Evidence contract

This extends natural initialization evidence with callbacks bracketing **the
individual original write**, not merely snapshots at function endpoints.
Original generated statements remain unchanged and execute once. The callbacks
take `const X86Context&`, read guest memory only, add no guest/virtual calls,
and do not change local generated flag variables or original register context.

Reviewed sites (public source addresses/contracts only):

| Site | Observation |
|---|---|
| `000BA6DC` | helper reservation-bit mutation; caller owner is unverified, explicitly unattributed |
| `001525A3` | builder-inline reservation; original EBP pool / EDI record identify the ephemeral owner |
| `001523C2` | publish slot into the exact original 12-byte collection record |
| `0014158C` | detach/reset preserving reservation; requires matching owned record in the original row table |
| `00148197` | owner collection's full reservation-word clear after original stop/unbind |
| `0014819E` | clear the same owner collection record after reservation clear |
| `00152390` | sample requested count and unreserved-slot **hint**, without invoking availability |

The patcher validates single-statement SHA256 anchors and named generated
function scopes before any write. The copied alternate generated entry bodies
for the builder are explicitly covered: `00152180`, `001521BD`, `0015233A`,
`0015238D`. There are16 reviewed statement occurrences,32 paired callbacks in
three generated units. No blanket source replacement or guest instruction
disassembly is exported.

The observer is initialized only from the existing natural initializer's valid
37-helper/three-role uniqueness report, then internally retains those resource
identities. Any later resource identity change rejects/quarantines the
initialization epoch. No allocation generation is fabricated.

Owner ordinals are private, bounded to8, and scoped to the current natural
initialization event. They identify a pool-address/record association for these
observed operations, **not a lifetime-proven pool instance**. Undetected address
reuse outside covered paths remains possible; root/pool lifetime and callbacks
are not proven. Neither ordinals, addresses nor resource handles leave the lab.

A successful chain requires:

1. before reservation bit clear; after the original mutation, only bit1 added;
2. same epoch/slot/owner record, empty record before publication and slot after;
3. matching original row table references that owner record; detach preserves bit1;
4. the exact owned reservation word changes reserved→zero at the release site;
5. the same record changes slot→zero at the clear site.

Unpaired endpoints, mismatched thread/slot/record, changed resource identities,
unattributed helpers, unexpected states and read failures cannot create an owned
chain. A helper reservation may be observed but is never silently promoted into
an attributed builder reservation.

Limits:4 natural initialization events inherited from the init observer,
37slots,8owners,1024 callbacks,128 mutation reports plus initialization reports.
The new transition ledger is one bounded, intentionally process-lifetime native
allocation; its mutex is not destroyed during forced JVM/native teardown.
This retains no original engine resource or guest allocation.

`chainComplete` counts reservation-word release after a seen detach;
`recordCleared` separately confirms collection clearing. Neither means voice
resource destruction/quiescence or permission to free/reuse a P2 object.

## Capacity is not activation

`requestedMax` and `unreservedHintMax` are read-only construction evidence.
The latter is an upper-bound hint, **not** original availability and not an
exclusive preallocation reservation. `factoryCapacityProven=0`,
`p2OwnershipProven=0`, `rootLifetimeProven=0` always. A future P2 factory must
obtain a source-backed exclusive reservation transaction; no readiness gate is
changed by this experiment.

## Disposable integration and bounded runtime

Start with a **new copy** of the natural-init authored probe plus its adjacent
`.inc/.hpp` dependencies. Never edit original generated source or prior binaries.

```sh
python3 coop/engine_lab/sound_transition_instrument.py \
  --generated /private/original/generated/game \
  --destination /private/NEW-experiment/generated \
  --probe /private/NEW-experiment/objective-probe.cpp
```

This emits three private generated-unit copies and modifies only the disposable
authored probe/init include. Recompile that probe plus copied units19/34/35
with the existing host-PIC flags. Replace only those four objects in the
private shared-link recipe. Keep every other original object unchanged.

```sh
python3 coop/engine_lab/sound_transition_runtime.py \
  --library /private/NEW-experiment/sound-transitions.so \
  --launcher-source /private/PrivateEngineLauncher.java \
  --iso /private/game.iso \
  --allowed-library-dir /data/data/com.termux/files/usr/tmp \
  --output /private/NEW-experiment/trial \
  --seconds 120 --stock-only
```

`--stock-only` uses the already-proven stock-only stage launch/input mode.
Without it, the runner uses the existing original pause/menu restart mode;
this mode does not by itself guarantee reaching a stage or queueing restart.
No direct cleanup call or artificial release is added. Audio bypass/P2 FIRE
experiments are off; stock-only mode retains its existing original P1 pad script.
Existing JVM
Xcheck:jni/Xint/SerialGC and Java-owned signal policy are unchanged. Timeout is
bounded120s plus3s kill grace, not a clean engine-exit claim. If natural release
does not occur, report it as unobserved; never force a guest release to fill it.

Only fixed aggregate counts/booleans may leave the private run. Do not publish
generated copies, build/runtime logs, ISO, resources, addresses or handles.

## Validation and actual experiment location

2026-11-29:6 Python tests PASS; strict C++17 native fixture PASS with
ASAN/UBSAN, `-Wall -Wextra -Werror -pedantic -pthread`. Private source hashes and
all16 scope-qualified sites matched. The four-unit private build linked with
0warnings/0errors and preserved original input hashes.

Actual new disposable directory:
`/tmp/opencode/bo-sound-transitions-iy8nfped`.
Exact compiler/link commands:
`/tmp/opencode/bo-sound-transitions-iy8nfped/build-commands.json`.
Build driver:
`python3 /tmp/opencode/bo-sound-transitions-iy8nfped/build-transitions.py`.
Its first bounded restart-mode trial completed at exit124 after5820frames:
37/37 resource sets unique,28 paired helper reservations, all28unattributed,
0builder/capacity/publication/detach/release observations,0rejections/ambiguities/
read failures/resource changes. No sound-pool snapshots, restart queued or
restart relink were observed. This is a measured **coverage blocker**, not an
owned lifecycle result.

That run had0JNI/signal-handler/JVM-fatal warnings and4destroyed-mutex warnings,
all after the last observed frame. Its aggregate is
`/tmp/opencode/bo-sound-transitions-iy8nfped/trial/aggregate.json`.
A second authorized bounded stock-only run, same library/no rebuild, completed
in `stock-trial` at exit124 after4680frames:

* natural initialization37/37/37 unique resource roles,0invalid;
* 4capacity samples, requestedMax4, unreservedHintMax7;
* **2 paired owner-bound reservations and2 matching empty→slot publications**;
* 35helper reservations explicitly unattributed;
* 0detach/release/record-clear/full-chain observations;
* 33rejections,0ambiguities,0read failures,0resource changes.

The existing endpoint audit independently sees4populated/reserved/bound records.
The paired ledger accepts only2of them; **do not promote endpoint4 into four
proved transitions**. Current rejection counters do not identify exact reasons.
A plausible coverage gap is unobserved clears of previously unowned helper
reservations, but that is not established by these counts. The next concrete
patch should split rejection reasons by reviewed site and audit the relevant
natural full-word-clear writers (e.g. `000BBBB0`), without guessing owners or
resetting the ledger from endpoints. Include reset-row detach `00141800` if that
natural teardown path is exercised; current detach coverage is `0014158C` only.

The stock-only run had0JNI/signal-handler/JVM-fatal warnings, no recorded native
signals, and2destroyed-mutex warnings after the last observed frame. No restart
was queued or relinked. This establishes bounded **P1** owner-bound construction
events, not P2 construction, complete lifecycle coverage or factory capacity.
Safe aggregate:
`/tmp/opencode/bo-sound-transitions-iy8nfped/stock-trial/aggregate.json`.
No new guest calls or production activation occurred.

## Destroyed-mutex warning scope

The earlier natural-init trial had2destroyed-mutex warnings after the last
observed frame and timeout exit124. A pre-existing Work65 joined-audio trial
also had2warnings/exit124 **before** these observers existed; the Work65 pool
continuity trial exited0 with0warnings. This is a teardown association, not
proof of cause and not grounds for unrelated runtime rewrites. Private warning
windows contained no symbolic stack/explicit SIGTERM attribution. The new
transition mutex is not destructed at exit; callback concurrency and the older
runtime/global teardown remain unproven.
