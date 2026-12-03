# Work67: pre-world pad pacing source findings

Research only; no runtime, builder, instrumentation, readiness or guest-write
change. Private generated source was inspected locally; no original bytes or
disassembly are reproduced here.

## Source evidence

In the existing private generated `game/x86_recomp.55.cpp`:

- `sub_0020F6A0`, lines 14744–14757, reads the 32-bit original
  `kFrameCount` at `0x002F4368`, adds one modulo 2^32, and stores it at
  static location `0x0020F6A9`. This is before its input-manager path
  (`sub_00207A70`, call site `0x0020F6D7`) and before the state dispatch.
  One branch skips that input-manager call; increment is before either branch.
- Three state-dispatch branches call original UI manager `sub_00124330`
  at `0x0020F702`, `0x0020F7C0`, and `0x0020F7F5`. The last also calls
  original world update `sub_001F1080` at `0x0020F7FF`.
  Thus the counter advance is not restricted to an existing world/player.
  This is source ordering, not runtime proof that any particular title page ran.
- Generated `x86_recomp.23.cpp` has a direct call to `sub_0020F6A0`
  from `sub_000E1A00` at `0x000E1AB7`. This establishes a source caller,
  not complete invocation/thread coverage.
- `x86_recomp.20.cpp`, lines 8852–8861: helper `sub_000BE550`
  increments the same word at `0x000BE550`. No direct generated call to
  this helper was found. Indirect/external calls are not excluded.
- Lines 8863–8890: `sub_000BE560` resets it to zero at `0x000BE580`
  while configuring timing values. No direct generated caller was found.
- `sub_0020BC40` stores EBX there at `0x0020C288`. Its initialization
  paths repeatedly establish zero in EBX, but this note does not certify
  all intervening callee/register effects. Treat it as another reset/store
  boundary, never assume process-global monotonicity.

## Positive contract: input pace only

For a bounded private startup experiment, a **latched update-owned pad report**
is the correct abstraction. Prefer an independently observed, non-reentrant,
owner-thread original update boundary to define the report interval. The
counter can be a read-only discriminator of these intervals, not their
complete identity. All port-0 polls in one such interval must return the same
buttons/analog values; polling must not consume a pulse or advance a schedule.
Ports 1–3 must not consume port-0 schedule state.

If only counter sampling is available, this is a weaker hint contract:
seed with neutral; accept only an observed exact +1 transition; repeat the
cached report while unchanged. Advance by one observed transition, not by
counter delta, poll count, render count, elapsed harness frames, or time.
This needs explicit runtime confirmation that the increment precedes the
relevant polls and does not occur between repeated polls belonging to one
consumer update. Source ordering alone does not supply that confirmation.

Hold a press for the whole accepted update interval. Release on the next
accepted update interval, then require at least one complete neutral interval
before another press. An unchanged counter must not repeatedly consume the
press budget or manufacture alternating press/release edges. A stalled pressed
interval may therefore hold indefinitely: use an independent bounded lab
abort, not a mid-interval timeout release that violates coherence.

On unreadable samples, skipped values, rollback, reset, wrap or owner-thread
loss: cancel the remaining script, neutralize at the next report-interval
boundary, and require explicit neutral re-arming. Do not catch up missed
presses. With counter-only sampling, detection itself defines the fail-closed
interval break; coherence across that break is **not proven**. Reset-to-the-
same-value is invisible to a sampled counter. If strict coherence is required,
an independently observed update boundary is mandatory.

## Negative contract

This clock does not establish full-frame ordinal, completed simulation,
scene identity/allocation lifetime, title/intro/mission readiness, or which UI
page consumed a press. A coherent startup pulse can still be consumed by a
background-menu film. Do not derive readiness, change freshness/stability
gates, replenish press budgets on scene hints, or enable world/P2 callbacks.

## Verification and limits (2026-12-03)

Existing scanner was run against the authorized existing owner XBE, read-only.
It failed closed with `UnsafeImage: Decoder failed or output budget exceeded`;
no successful candidate report or new XBE counts are claimed.
`objdump --version` identifies LLVM 21.1.8 rather than GNU binutils; the
scanner uses GNU binary-input options. Its six existing synthetic tests ran:
four passed; the two tests requiring actual decoder execution errored at the
same check. No scanner changes, downloads, extraction, dispatch or build.

Parent session should incorporate this narrowly scoped finding into its
shared restore/state handoff; this independent research note does not overwrite
those concurrently owned files.
