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
