# Natural original sound initialization experiment (lab only)

## What a real run can establish

Observe natural `000BDD60` and its natural `000B7F70` calls, each original exactly
once, with unchanged incoming `X86Context` and original return/exception behavior.
No constructor, reservation, virtual availability, cleanup or P2 call is added.
No guest writes are performed by the observer.

The reviewed ABI is checked against private generated source before installation:
`BDD60` receives manager at true entry ESP+4; `B7F70` receives three out-addresses
at true entry ESP+4/+8/+C and the parameter-map destination in ECX. For the
37-entry initialization loop those destinations are entry+38/+3C/+40/+44.
The helper's original EAX/EDX inputs and fourth stack argument are never changed.

The bounded ledger retains four initialization events, 37 slots each, no eviction.
An event ordinal is **not** an allocation generation. Each event records original
root/manager identity and `PrivateRootAllocationGeneration(root,0xD3F8)` from the
existing reviewed root ledger. Zero stays zero; a matching nonzero witness still
does **not** promote `rootLifetimeProven`, which is always false.

Reports count each resource role independently: voice, parameter object, map
handle. Different namespaces may share numeric values, so cross-role equality
is not called aliasing. Same-role duplicates within an event are counted;
same-role matches against retained prior events are counted separately, not
misrepresented as simultaneous ownership or proof of reuse safety.

Success means 37 natural helper completions, 37 distinct nonzero resources in
each role, no duplicate slot, read/context/concurrency failure, and unchanged
root at return. It establishes missing **initialization/resource uniqueness**
evidence for later P2 reservation integration. It does not establish P2 ownership,
reservation transitions, audible sound, resource retirement or root lifetime.

## Install into a disposable private authored lab

Do not edit generated originals. Do not install into Android release staging.
The installer validates pinned XBE metadata, all source ABI anchors, the exact
authored include anchor and destination contents **before writing**. Reapplication
of identical contents is idempotent; any drift/other override fails closed.

```sh
python3 coop/engine_lab/natural_sound_init_instrument.py \
  /private/disposable/objective-probe.cpp \
  --generated /private/generated/game \
  --xbe /private/default.xbe
```

It adds one include immediately after `original_sound_slot_observer.inc` and
copies its two authored headers alongside the probe. This placement already
has the root-ledger declaration used by the existing slot observer. The checked
local authored input is
`/tmp/opencode/bo-android-campaign.LRBGg5EP/objective-probe.cpp`; **not modified
by this work**. Use a disposable copy and the existing private host-PIC build
recipe when the parent is ready; no heavy build was launched here.

No signal registration/guard changes are made. Keep the existing
`BO_HEADLESS_JAVA_HOSTED_RUNTIME` signal policy; do not re-enable native crash
handlers inside the JVM.

## Bounded actual run after the disposable instrumented library is built

Use absolute private paths, a fresh output directory, and the same allowed JVM
library directory proven by Work65. Do not point at a production library.

```sh
python3 coop/engine_lab/natural_sound_init_runtime.py \
  --library /private/instrumented/libmain.so \
  --launcher-source /private/PrivateEngineLauncher.java \
  --iso /private/game.iso \
  --allowed-library-dir /private/allowed-jvm-library-directory \
  --output /tmp/opencode/natural-sound-init-trial-NEW \
  --seconds 120
```

The runner strips unrelated headless modes using the existing stock-only trial
environment, enables natural initialization observation, and retains Xcheck:jni,
Xint, SerialGC and Java signal ownership. FIRE/audio bypass modes are not enabled.
Wall time is bounded at120s plus timeout kill grace3s. The original engine's
normal frame progression is unchanged. Timeout is not an engine success claim.
`aggregate.json` contains counts/booleans only. **Never publish private-run.log**,
classes, the temporary library, ISO, game memory, handles or paths.

Fourteen aggregate columns after `BO_ANDROID_PRIVATE_NATURAL_SOUND_INIT`:
completed, helpers, uniqueVoice, uniqueParams, uniqueMap, nullResources,
duplicateSlots, duplicateResources, priorEpochMatches, invalid, rootSame,
ledgerPresent, ledgerSame, rootLifetimeProven(always0). No address/handle/event ID
is printed.

If no event occurs, report initialization unobserved; do not add a constructor
call to force coverage. If uniqueness fails, retain the private run for root-cause
review and keep P2 disabled. Even a successful run still needs source-backed
reservation-transition instrumentation, P2 owner binding and genuine retirement.

## Local validation (synthetic, not original runtime)

```sh
python3 -m unittest discover -s coop/engine_lab -p 'test_natural_sound_init_*.py' -v
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  coop/engine_lab/test_natural_sound_init.cpp -o /tmp/opencode/natural-init-test
/tmp/opencode/natural-init-test
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  coop/engine_lab/test_natural_sound_init_wrapper.cpp -o /tmp/opencode/natural-wrapper-test
/tmp/opencode/natural-wrapper-test
```

The wrapper fixture executes the **actual authored observer include**, checks
37 original helper calls, unchanged ABI inputs, preserved original result
registers/ESP/flags, disabled behavior and original exception propagation.
Fixtures do not stand in for original-engine resource evidence.

Verified locally 2026-11-29: 9 Python tests PASS; both native fixtures PASS with
ASAN/UBSAN and strict warnings; private generated ABI anchors and the campaign
authored include anchor PASS read-only. No disposable engine was patched, rebuilt
or launched. No runtime uniqueness result is claimed.
