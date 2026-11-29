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

## V2: rejection causality and natural full-word clears

Added exact paired writers `000BA65D` (`000BA640`) and `000BBBCD`
(`000BBBB0`), plus reset-row preserving detach `00141800` (`001417B0`).
All are source-confirmed; no writer is simulated or invoked by the observer.
The updated patch checks19statement occurrences/38callbacks in4generated units.

Rejection events now emit only sequence, reviewed site address and enumerated
reason. The parser groups by site/reason and checks event/count reconciliation.
Reasons distinguish state gaps, already-reserved inputs, nonempty publication
records, wrong owner/record, unexpected mutation, out-of-scope slots, read/resource
failure, and thread/pair ambiguity.

An observed full-word clear may reset a **previously unowned helper reservation**
in the ledger. A full-word clear of an owned entry without a verified caller
owner is counted separately and quarantined; it does not prove owned retirement.
No endpoint-based reset is allowed.

Two bounded native models consume the same original execution: the extended
model, and a legacy-coverage shadow that deliberately ignores the newly covered
clear/reset sites. The latter is a diagnostic counterfactual model, not another
engine call or ownership proof. It can reproduce/classify the old2-versus4 gap
without retrospectively inventing reasons for an older run.

### Source-safe original restart trigger

The existing private stock P1 pad script returns before the already implemented
pause/restart branch. An optional copied-host patch changes only that script's
guard: when `BO_HEADLESS_SOUND_TRANSITION_RESTART` is enabled, it yields after
the original controls-available witness plus120frames. The existing original
pause input, UI checks and `QueuePrivateNativeRestart` implementation are retained
unchanged. No additional guest call, loader or direct teardown is introduced.
Original host source/object are preserved.

Install V2 into another fresh disposable directory, with the optional existing
private host source:

```sh
python3 coop/engine_lab/sound_transition_instrument.py \
  --generated /private/original/generated/game \
  --destination /private/NEW-v2/generated \
  --probe /private/NEW-v2/objective-probe.cpp \
  --host-source /private/original/host.cpp
```

Recompile copied probe+host and generated units19/20/34/35, replacing only those
six link objects. Run `sound_transition_runtime.py` with the usual private paths,
`--seconds 120 --stock-restart`. That mode keeps stock launch observation enabled
and requests the existing restart branch, not an additional cleanup call.

V2 local checks:9Python tests PASS; strict ASAN/UBSAN native fixture PASS, including
uncovered-clear rejection and repair only after the actual paired clear.
Private source hashes and copied-host restart anchors PASS.
New disposable build directory:
`/tmp/opencode/bo-sound-transitions-v2-ml0uyacg`.
Build command:
`python3 /tmp/opencode/bo-sound-transitions-v2-ml0uyacg/build-transitions-v2.py`.
Exact commands are in its `build-commands.json`; verified results follow.

**V2 actual result:** six-unit build/link PASS,0warnings/errors, preserved-input
hashes unchanged. Original stock→pause→restart→relink completed at exit0,
1800frames,0JNI/signal-handler/JVM-fatal/destroyed-mutex warnings.
The existing relink-success driver terminates with `std::_Exit(0)`; this is a
successful bounded lab exit, **not** evidence of normal engine/global teardown.
The legacy shadow reproduced exactly33rejections, all reconciled:
29helper `000BA6DC/stateGap`,2builder `001525A3/stateGap`,
2publication `001523C2/ownerMismatch`. Extended reset-row coverage observed
2owned detaches and4missing-owner rejections at `00141800` (total37);
there were0ambiguities/read failures/resource changes.
Neither `000BA65D` nor `000BBBCD` executed; full-word clears/release/record-clear
counts remain0. The old gap is therefore classified but not repaired by those
two clear helpers. Safe result:
`/tmp/opencode/bo-sound-transitions-v2-ml0uyacg/trial/aggregate.json`.

### V3 single targeted follow-up

Source review found a different, explicitly conditional writer:
`000B9B30` performs original timed-stop processing, and site `000B9C4E`
clears the reservation+timer bits while preserving other flag bits. This is
**not** a full-word clear. Paired coverage was added only at that confirmed
statement, with a separate timed-clear counter. The legacy shadow omits it.
Owned clears without verified caller ownership still quarantine rather than
claim retirement.

All20statement occurrences/40callbacks validate by private source hashes.
9Python tests and strict native ASAN/UBSAN fixture PASS. A new disposable
two-unit rebuild (probe+unit19 only) linked with0warnings/errors, preserving
V2/original inputs. Identical host and units20/34/35 were byte-checked before
reusing their V2 objects. The final targeted stock/restart trial completed
at exit0 after960frames, with restart queued/relink observed and0JNI,
signal-handler, JVM-fatal or destroyed-mutex warnings. No further retry is
scheduled automatically.
This uses the same existing `_Exit(0)` success path. Together with warnings only
after last-frame timeout in the earlier runs, it narrows the warning to a
shutdown-path association; it does not identify the destroyed mutex or prove
general teardown safety.

Directory: `/tmp/opencode/bo-sound-transitions-v3-1loaocl7`.
Build: `python3 /tmp/opencode/bo-sound-transitions-v3-1loaocl7/build-transitions-v3.py`.
Exact commands: its `build-commands.json`; safe result: `trial/aggregate.json`.
The V3 aggregate schema adds3timed-clear counters; old saved aggregate JSON
remains authoritative for earlier schema versions.

V3 exactly reproduced V2's2owned reservations/2publications/2detaches and
37rejections. Both full-word and timed-clear counts were0; no owned release or
record clear was observed. All37reason events reconciled, as did the legacy
shadow's original33. Thus the timed-clear **hypothesis was not observed** in this
run and must not be reported as the cause.

What the paired failure predicates do establish: the29helper and2builder
`stateGap` events reached an original clear→reserved-bit mutation successfully,
but the ledger still held a prior reservation. Read/identity/pair failures were0.
That is a missing intervening flag mutation in coverage, not a failed original
reservation or justification to silently reset the ledger. The2publication
`ownerMismatch` events then follow because that rejected acquisition never
changed the retained unowned ledger owner. This explains the causal **ledger
gap**, while the responsible original clearing writer remains unobserved.

The next precise source-backed family to cover is **inline owner-vector cleanup**,
not the two generic clear helpers:

* acquisition `0014D0B0` stores helper-selected slots in descriptor vectors
  +84(count28),+144(count2),+14C(count2);
* cleanup `001530B0` receives the descriptor in ECX and advances its +1B8 state;
  it stops/unbinds those slots, clears their full flag word at
  `00153114`, `0015316C`, `001531CF`, then clears the corresponding vector word;
* these are4-byte owner-vector records, **not** the P1 pool's12-byte records.
  The next paired hook must validate that original vector family/owner explicitly.

These source sites were inspected, not invoked or instrumented by V3. Do not
infer that they executed from matching endpoints or static source alone. The
separate `001554D0` cleanup callback family also contains inline word clears;
its actual invocation/owner family needs dispatch evidence, not a blind call.

### Actual RestartLevel handler resolved statically

The matching private XBE's existing public request name maps to static string
address `00292CB0`. Original registration `00124920` supplies handler
`00124250` to registry method `00112FC0`. That method stores hash/handler pairs;
dispatcher `00112F30` finds the matching hash and invokes the selected entry.
This resolves the previously unidentified indirect handler **from source**,
not by calling it experimentally.

`00124250` updates UI/load state, sets game+2020D to1 and delegates to
`0020DBC0`; it does not directly invoke `001480F0`. The stream entry
`001EDC90` later copies that request value into core+5AF0. Remaining teardown
dispatch is indirect/state-dependent: do not equate successful restart/relink
with a call of the sound-owner destructor or with slot release.
Cleanup entry `001554D0` has a private aligned static callback reference at
`00290180`, but that reference alone does not establish invocation during this
restart. No new invocation or ABI authorization follows from these addresses.

## Candidate genuine P2 reservation transaction — gates, not activation

The concrete original reservation candidate is `000BA6B0`, receiving
EBX=the initialized root+B308 manager and returning EAX=slot-or-zero. Its
availability dispatch and reservation mutation must remain original. The
builder's inline equivalent associates that selected slot with a stable
12-byte owner record and marker initialization; copying P1's record or voice
does not create ownership.

Before a lab factory may invoke it, it needs:

1. A real current root/manager allocator-lifetime lease, not this observation
   epoch or a matching endpoint witness.
2. Original-thread/exclusive reservation authority across the **whole** N-slot
   transaction; a host-only observer mutex is not an engine allocator lock.
3. A stable independently owned P2 pool/record allocation and verified empty
   owner records, with source-backed publication/binding to independent wrappers.
4. Source-backed rollback of each acquired slot before any retry. Stop/reset
   preserving bit1 is not rollback. A full-word clear without owner/callback
   provenance is not permission to release another user's entry.
5. Observed original teardown/record clearing and voice/callback quiescence before
   reuse. Existing initialization uniqueness does not establish those lifetimes.

Partial acquisition, changed epoch/resources, failed readback or uncertain
publication must quarantine the owner; never shallow-free the pool or borrow P1.
Capacity hints7/request4 and endpoint4 do not satisfy these gates. This is the
source-backed integration target for the missing external-entry factory, not a
claim that a P2 factory or production-ready actor has been implemented.
