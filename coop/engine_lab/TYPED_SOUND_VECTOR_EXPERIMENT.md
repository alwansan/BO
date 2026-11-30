# Typed original sound owner vectors — lab only

Extends source-site observation without introducing original calls or writes.
Keep four-byte vector kinds at owner offsets84/144/14C separate from twelve-byte
P1 collection records. A complete retirement requires matched acquisition,
publication, reservation-word clear and record clear within the retained
initialization epoch. Unknown ownership is never silently discarded.

Files: `typed_sound_vector_audit.hpp`, `typed_sound_vector_observer.inc`,
`typed_sound_vector_instrument.py`, `typed_sound_vector_runtime.py` and tests.
The instrumenter checks original source/ABI anchors before staging private copies.
Use its `--help` and the existing disposable natural-init/sound-transition build
recipe. Never overwrite original generated units or prior libraries.

Validation:
```sh
python3 -m unittest discover -s coop/engine_lab -p 'test_typed_sound_vector*.py' -q
```
Seven Python tests passed at handoff; both strict native ASan/UBSan fixtures
passed during implementation. The actual bounded restart trial exited0 after
2400 observed frames. This uses the pre-existing immediate exit path, not proof
of ordinary callback shutdown.

Actual aggregates: vector144 and vector14C each acquired/published/cleared/
retired2; vector84 zero; pool12 acquired/published4, retired0. Two later-owner
reservations and two cross-kind reuses observed. Unknown-held31, rejected113,
readFailures/ambiguities/resourceChanges0. The missing attribution is not
repaired from endpoint snapshots.

P2 ownership, factory capacity and root lifetime remain false. No activation
should follow from these counters alone. See the final Work66 session handoff
for the exact remaining steps and private-output restoration limits.

## Typed owner-address correction — 2026-11-30
The historical schema1 `releaseThenNewOwner=2` counted different (kind,address) pairs; both cross-kind observations may have used the same address. Do not infer two distinct owner addresses, allocation lifetimes, or P2 from that run. V2 emits the same bounded layout under `BO_ANDROID_PRIVATE_TYPED_SOUND_V2`, but counts `releaseThenDifferentOwnerAddress` independently from `crossKindReuse`. Legacy reports remain readable and explicitly labeled; mixed schemas fail closed. No new original observation; the lab-only observer still has no guest calls/writes or factory authorization. The asset-free harness now compiles and executes the typed C++ regression with sanitizers.

## V3 — observed ownerless clears, not owner retirement (2026-11-30)
Work65F already validated the original statement contracts for full-word clears 000BA65D/000BBBCD and timed clear 000B9C4E (expected old & FFFC). Typed instrumentation now reuses these exact source hashes/scopes and ESI slot mapping, including generated unit20. A paired clear of the reservation bit with unchanged resources moves the ledger slot to Quarantined; it does not erase an unknown owner record, produce a typed retirement, grant capacity, or permit reuse. Even a previously model-free slot with an observed untracked reservation is quarantined. Subsequent named acquisition/record-clear stays rejected as unproven retirement until a fresh initialization epoch. V3 reports bounded counts only and preserves V1/V2 historical semantics. No actual new original run or claim about how many of Work66's 31 slots reached these clear sites. Fixtures and wrapper test verify the fail-closed distinction, not engine ownership.

## V4 — partition unknown reservations by private direct caller (2026-11-30)
The previously reviewed saved return-address ABI for BA6B0 remains the only
runtime source. Unknown calls remain unknown owners. V4 adds 66 bounded groups
(0 unreadable/zero, 1 unmapped, 2–65 optional private direct-call census ordinals)
with acquired/held/quarantined counts. Before/after pairs compare the exact local
return address as well as the group; the address never leaves the observer.
The parser reconciles group counts with the aggregate. No lifetime/ownership
or capacity changes. To map groups back to source privately, after staging the
existing private lab, run the authored census over authorized original generated
units and optionally produce a fresh private header in the private probe
directory (outside the repository):

```sh
python3 coop/engine_lab/typed_sound_caller_census.py "$PRIVATE_GENERATED" \\
  --header "$PRIVATE_PROBE_DIR/typed_sound_caller_map.hpp"
```

Then build the existing private lab recipe. Census validates reviewed direct
return sites and scopes, rejects ambiguous or over-bound source; it does not
cover indirect calls. If no header, readable unknowns remain group1. The header
contains source-derived addresses and must never be published. Stdout is counts
only. No authorized original sources available in this chat, so no actual caller
census or attribution of the historical 31 has occurred. Source/fixture CI only.
