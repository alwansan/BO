#!/usr/bin/env python3
"""Read-only diagnosis of the pinned Batch 212 caller; synthetic version calls only."""
import ast
import hashlib
import json
from pathlib import Path
from types import SimpleNamespace

root = Path(__file__).resolve().parent
record = json.loads((root / "evidence/48086393467.json").read_text())
def pinned(path, key):
    data = (root / path).read_bytes()
    assert hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest() == record["sourceBlobs"][key]
    return ast.parse(data.decode("utf-8"))

caller = pinned("x86_app_mix_selector_draw/arm_texture_layers_probe.py", "python")
helper = pinned("network/direct_wlan.py", "helper")
fn = next(n for n in helper.body if isinstance(n, ast.FunctionDef) and n.name == "version")
helper_source = ast.unparse(fn)
assert "diagnostic['versionExitCode'] = p.returncode" in helper_source
assert "diagnostic['loaderChecks'] = checks" in helper_source
reason = "emulator_version_command_failed_with_diagnostic"
assert "raise Blocked('" + reason + "')" in helper_source
probe = next(n for n in caller.body if isinstance(n, ast.FunctionDef) and n.name == "probe")
matches = []
for n in ast.walk(probe):
    if isinstance(n, ast.With):
        for i, stmt in enumerate(n.body):
            if isinstance(stmt, ast.If) and ast.unparse(stmt.test) == "w.installed_tools()['emulator']":
                matches.append(n.body[i:i+3])
assert len(matches) == 1
initial, provision, attach = matches[0]
assert isinstance(provision, ast.If) and ast.unparse(provision.test) == "version is None or version < w.MIN"
assert ast.unparse(attach) == "report['runtimeDiagnostic'] = diag"
assert ast.unparse(initial.body[0]) == "version = w.version(sdk, diag, repair)"
assert ast.unparse(initial.body[1]) == "report['initialVersionDiagnostic'] = diag"
assert ast.unparse(provision.body[-1]) == "version = w.version(sdk, diag, repair)"
# Only these three pinned statements run; all external calls are fakes.
snippet = compile(ast.Module(body=[initial, provision, attach], type_ignores=[]), "<pinned-synthetic-caller>", "exec")
class Blocked(Exception):
    pass
class Fake:
    MIN = (36, 5, 0)
    def __init__(self, present, results):
        self.present = present
        self.results = list(results)
        self.calls = []
        self.diags = []
    def installed_tools(self):
        return {"emulator": self.present}
    def stable_sdk_install(self, sdk, packages, timeout):
        assert packages == ["emulator", "platform-tools"] and timeout == 420
        self.calls.append("synthetic_provision")
        return SimpleNamespace(returncode=0)
    def version(self, sdk, diag, repair):
        self.calls.append("synthetic_version")
        result = self.results.pop(0)
        diag.update({"versionExitCode": 127 if result is None else 0,
                     "loaderChecks": {"synthetic": True}})
        self.diags.append(diag)
        if result is None:
            raise Blocked(reason)
        return result
def fixture(present, results, calls, failure, retained):
    fake = Fake(present, results)
    report = {}
    env = {"__builtins__": {}, "w": fake, "sdk": object(), "repair": {},
           "report": report, "version": None, "diag": {}, "stage": "emulator_runtime",
           "need": lambda ok, why: None if ok else (_ for _ in ()).throw(Blocked(why))}
    caught = False
    try:
        exec(snippet, env)
    except Blocked as exc:
        assert str(exc) == reason
        caught = True
    assert caught == failure and fake.calls == calls and not fake.results
    assert set(report) == set(retained)
    if failure:
        assert fake.diags[-1]["versionExitCode"] == 127
        assert all(v is not fake.diags[-1] for v in report.values())
    else:
        assert report["runtimeDiagnostic"] is fake.diags[-1]
    return {"failure": caught, "retainedKeys": sorted(report), "simulatedCalls": len(calls)}

v = "synthetic_version"
p = "synthetic_provision"
r = "runtimeDiagnostic"
i = "initialVersionDiagnostic"
cases = {
    "initialFailure": fixture(True, [None], [v], True, []),
    "postProvisionFailure": fixture(False, [None], [p,v], True, ["emulatorProvisionExitCode"]),
    "oldVersionThenFailure": fixture(True, [(35,0,0),None], [v,p,v], True, [i,"emulatorProvisionExitCode"]),
    "existingSuccess": fixture(True, [(37,3,10)], [v], False, [i,r]),
    "postProvisionSuccess": fixture(False, [(37,3,10)], [p,v], False, ["emulatorProvisionExitCode",r]),
}
# The observed aggregate has the post-provision shape, not the simulated exit code.
a = record["aggregate"]
assert a["emulatorProvisionExitCode"] == 0 and i not in a and r not in a
assert record["limitations"]["exactVersionExitCode"] is None
print(json.dumps({"diagnostic":"BATCH212_CALLER_DIAGNOSTIC_RETENTION_SYNTHETIC_PASS",
                  "fixtures":cases,"emulatorExecuted":False,"sdkInstallExecuted":False,
                  "permissionsChanged":False,"historicalRootCauseVerified":False,
                  "shaderExecuted":False}, sort_keys=True))
