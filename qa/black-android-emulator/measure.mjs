function check(ok, message) { if (!ok) throw new Error(message); }

function strictTimes(times) {
  check(Array.isArray(times), "times must be an array");
  let last = -1;
  for (const t of times) {
    check(Number.isSafeInteger(t) && t >= 0 && t > last, "nonmonotonic or invalid timestamp");
    last = t;
  }
}

function scheduleWakeups(wakeups, periodMs) {
  strictTimes(wakeups);
  check(Number.isSafeInteger(periodMs) && periodMs > 0, "invalid period");
  const sampleTimes = [];
  let lastSlot = -1, missedSlots = 0, suppressedWakeups = 0;
  for (const t of wakeups) {
    const slot = Math.floor(t / periodMs);
    if (slot === lastSlot) { suppressedWakeups++; continue; }
    missedSlots += slot - lastSlot - 1;
    sampleTimes.push(t);
    lastSlot = slot;
  }
  return { sampleTimes, missedSlots, suppressedWakeups };
}

function covered(rows, start, end, maxStepMs) {
  let lo = -1, hi = -1;
  for (let i = 0; i < rows.length; i++) {
    if (rows[i].t <= start) lo = i;
    if (rows[i].t >= end && hi < 0) hi = i;
  }
  if (lo < 0 || hi < 0 || hi < lo) return null;
  for (let i = lo + 1; i <= hi; i++) {
    if (rows[i].t - rows[i - 1].t > maxStepMs) return null;
  }
  return rows.slice(lo, hi + 1);
}

function analyzeTrace({ role, wakeups, device, engine, periodMs = 100, gapMs = 350, heartbeatMaxMs = 250 }) {
  check(role === "host" || role === "guest", "invalid role");
  check(Number.isSafeInteger(gapMs) && gapMs > 0 &&
    Number.isSafeInteger(heartbeatMaxMs) && heartbeatMaxMs > 0, "invalid diagnostic threshold");
  strictTimes(device);
  check(Array.isArray(engine), "engine stream must be an array");
  strictTimes(engine.map(x => x.t));
  for (const e of engine) check(Number.isSafeInteger(e.frame) && e.frame >= 0 &&
    typeof e.epoch === "string" && e.epoch.length > 0, "invalid engine sample");
  const { sampleTimes, missedSlots, suppressedWakeups } = scheduleWakeups(wakeups, periodMs);
  const deviceRows = device.map(t => ({ t }));
  const classes = {
    observer_gap_engine_progress: 0,
    engine_counter_stall_candidate: 0,
    engine_signal_missing: 0,
    device_or_observer_unknown: 0,
    epoch_changed: 0,
    counter_reset: 0
  };
  let maxGapMs = 0, gapsOver350Ms = 0, gapsOver1000Ms = 0, diagnosticGaps = 0;
  for (let i = 1; i < sampleTimes.length; i++) {
    const start = sampleTimes[i - 1], end = sampleTimes[i], dt = end - start;
    maxGapMs = Math.max(maxGapMs, dt);
    if (dt > 350) gapsOver350Ms++;
    if (dt > 1000) gapsOver1000Ms++;
    if (dt <= gapMs) continue;
    diagnosticGaps++;
    const d = covered(deviceRows, start, end, heartbeatMaxMs);
    const e = covered(engine, start, end, heartbeatMaxMs);
    if (!d) classes.device_or_observer_unknown++;
    else if (!e) classes.engine_signal_missing++;
    else if (e.some(x => x.epoch !== e[0].epoch)) classes.epoch_changed++;
    else if (e.some((x, j) => j > 0 && x.frame < e[j - 1].frame)) classes.counter_reset++;
    else if (e[e.length - 1].frame > e[0].frame) classes.observer_gap_engine_progress++;
    else classes.engine_counter_stall_candidate++;
  }
  const elapsed = sampleTimes.length > 1 ? sampleTimes[sampleTimes.length - 1] - sampleTimes[0] : 0;
  return {
    role, samples: sampleTimes.length, missedSlots, suppressedWakeups,
    observedSampleHz: elapsed ? Number(((sampleTimes.length - 1) * 1000 / elapsed).toFixed(3)) : null,
    maxGapMs, gapsOver350Ms, gapsOver1000Ms, diagnosticGaps, classes,
    continuityProven: false, sharedGameplayVerified: false
  };
}

function fixtureBeat(lastMs = 1600, frameFn = t => t / 100, epochFn = () => "synthetic-a") {
  const device = [], engine = [];
  for (let t = 0; t <= lastMs; t += 100) {
    device.push(t); engine.push({ t, frame: frameFn(t), epoch: epochFn(t) });
  }
  return { device, engine };
}

function pairedFixture() {
  const host = analyzeTrace({
    role: "host", wakeups: [0, 100, 200, 1500, 1600], ...fixtureBeat()
  });
  const guest = analyzeTrace({
    role: "guest", wakeups: [0, 100, 200, 1400, 1500, 1600],
    ...fixtureBeat(1600, t => t <= 200 ? t / 100 : t <= 1400 ? 2 : t / 100 - 12)
  });
  return { host, guest };
}

function runTests() {
  let passed = 0;
  const eq = (actual, expected) => check(JSON.stringify(actual) === JSON.stringify(expected),
    "expected " + JSON.stringify(expected) + "; got " + JSON.stringify(actual));
  const test = (name, fn) => { try { fn(); passed++; } catch (e) { throw new Error(name + ": " + e.message); } };
  const base = { role: "host", wakeups: [0, 100, 200, 1500, 1600], ...fixtureBeat() };
  const classify = changes => analyzeTrace({ ...base, ...changes });
  const throws = fn => { let thrown = false; try { fn(); } catch (_) { thrown = true; } check(thrown, "expected rejection"); };
  test("absolute slots, no catch-up burst", () => eq(scheduleWakeups([0, 100, 110, 990, 1000, 1001], 100),
    { sampleTimes: [0, 100, 990, 1000], missedSlots: 7, suppressedWakeups: 2 }));
  test("first late wakeup counts missed slots", () => eq(scheduleWakeups([305, 410], 100).missedSlots, 3));
  test("normal cadence", () => { const r = classify({ wakeups: [0, 100, 200, 300] }); eq(r.observedSampleHz, 10); eq(r.diagnosticGaps, 0); });
  test("strict 350ms edge", () => { eq(classify({ wakeups: [0, 350] }).diagnosticGaps, 0); eq(classify({ wakeups: [0, 351] }).diagnosticGaps, 1); });
  test("strict 1000ms edge", () => { eq(classify({ wakeups: [0, 1000] }).gapsOver1000Ms, 0); eq(classify({ wakeups: [0, 1001] }).gapsOver1000Ms, 1); });
  test("observer gap with independent progress", () => { const r = classify({}); eq(r.classes.observer_gap_engine_progress, 1); eq(r.maxGapMs, 1300); eq(r.observedSampleHz, 2.5); eq(r.missedSlots, 12); });
  test("constant counter is candidate only", () => { const r = classify(fixtureBeat(1600, () => 7)); eq(r.classes.engine_counter_stall_candidate, 1); eq(r.continuityProven, false); });
  test("device response absent", () => eq(classify({ device: [0, 100, 200, 1600] }).classes.device_or_observer_unknown, 1));
  test("engine signal absent but device alive", () => eq(classify({ engine: [] }).classes.engine_signal_missing, 1));
  test("engine missing end boundary", () => eq(classify({ engine: base.engine.filter(x => x.t <= 1400) }).classes.engine_signal_missing, 1));
  test("engine interior gap is not coverage", () => eq(classify({ engine: base.engine.filter(x => x.t < 300 || x.t > 900) }).classes.engine_signal_missing, 1));
  test("epoch change wins over frame progression", () => eq(classify(fixtureBeat(1600, t => t / 100, t => t < 900 ? "a" : "b")).classes.epoch_changed, 1));
  test("counter rollback", () => eq(classify(fixtureBeat(1600, t => t < 900 ? t / 100 : t / 100 - 9)).classes.counter_reset, 1));
  test("invalid clocks fail closed", () => { throws(() => classify({ wakeups: [0, 200, 100] })); throws(() => classify({ device: [0, 100, 100] })); });
  test("invalid counters fail closed", () => throws(() => classify({ engine: [{ t: 0, frame: -1, epoch: "a" }] })));
  test("no sample rate fabricated from one sample", () => eq(classify({ wakeups: [0] }).observedSampleHz, null));
  test("pair retains distinct roles and causes", () => { const {host, guest} = pairedFixture(); eq(host.classes.observer_gap_engine_progress, 1); eq(guest.classes.engine_counter_stall_candidate, 1); eq(guest.maxGapMs, 1200); eq(host.sharedGameplayVerified, false); eq(guest.sharedGameplayVerified, false); });
  return {
    schema: 1, evidenceKind: "deterministic_synthetic_only", testsPassed: passed,
    historicalSummary: {
      pairedRun: 46247006864, hostJoinStartAndResourcesAccepted: true,
      bothContinuityReason: 1, bothDeltaBucket: 4, bothGapsGreaterThanOneSecond: true,
      readyCommitProven: false, exactPollTimesAvailable: false,
      harnessRun: 46270458120, harnessJob: 141369983215, testsRun: 106,
      harnessErrors: 2, cause: "missing /tmp/opencode parent for TemporaryDirectory",
      originalEngineJob: "skipped"
    },
    syntheticPair: pairedFixture(),
    androidRuntimeVerified: false, abiMeasured: false, kvmMeasured: false,
    glesMeasured: false, vulkanMeasured: false, adbMeasured: false,
    screenshotsCaptured: false, readyCommitProven: false, sharedGameplayVerified: false
  };
}

console.log(JSON.stringify(runTests(), null, 2));
