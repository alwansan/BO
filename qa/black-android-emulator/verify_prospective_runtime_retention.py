#!/usr/bin/env python3
"""Prospective retention-only AST candidate. No execution of the actual helper or runner."""
import ast
import copy
import hashlib
import json
from pathlib import Path
from types import SimpleNamespace

root = Path(__file__).resolve().parent
archive = json.loads((root / "evidence/48086393467.json").read_text())
def pinned(path, sha, key):
    data = (root / path).read_bytes()
    actual = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
    assert actual == sha == archive["sourceBlobs"][key]
    return ast.parse(data.decode("utf-8"))

caller = pinned("x86_app_mix_selector_draw/arm_texture_layers_probe.py",
                "03ede8a22b1d66ddc7490fceb91ee06469bedc01", "python")
helper = pinned("network/direct_wlan.py",
                "3b221730bf615dcdf74d642af1fa74456739804c", "helper")
helper_fn = next(n for n in helper.body if isinstance(n, ast.FunctionDef) and n.name == "version")
assert "diagnostic['versionExitCode'] = p.returncode" in ast.unparse(helper_fn)
assert "diagnostic['loaderChecks'] = checks" in ast.unparse(helper_fn)
probe = next(n for n in caller.body if isinstance(n, ast.FunctionDef) and n.name == "probe")
matches = []
for node in ast.walk(probe):
    if isinstance(node, ast.With):
        for i, stmt in enumerate(node.body):
            if isinstance(stmt, ast.If) and ast.unparse(stmt.test) == "w.installed_tools()['emulator']":
                matches.append(node.body[i:i+6])
assert len(matches) == 1 and len(matches[0]) == 6
initial, provision, attach, version_report, version_gate, dependency_gate = matches[0]
assert isinstance(provision, ast.If) and ast.unparse(provision.test) == "version is None or version < w.MIN"
assert len(initial.body) == 2
assert ast.unparse(initial.body[0]) == "version = w.version(sdk, diag, repair)"
assert ast.unparse(initial.body[1]) == "report['initialVersionDiagnostic'] = diag"
assert ast.unparse(provision.body[-1]) == "version = w.version(sdk, diag, repair)"
assert ast.unparse(provision.body[-2]) == "diag = {}"
assert ast.unparse(attach) == "report['runtimeDiagnostic'] = diag"
assert ast.unparse(version_report) == "report['emulatorVersion'] = '.'.join(map(str, version))"
assert ast.unparse(version_gate) == "need(version >= w.MIN and diag.get('versionExitCode') == 0, 'runtime_version_gate')"
assert ast.unparse(dependency_gate) == "need(diag['libpulseCheck']['before']['status'] == 'resolved' or repair['verified'] is True, 'libpulse_dependency_not_verified')"

original = ast.Module(body=copy.deepcopy(matches[0]), type_ignores=[])
candidate = copy.deepcopy(original)
# The only proposed edits: move initial attachment before initial call;
# attach the new diagnostic after resetting it, before post-provision call.
# The trailing attachment stays identical for success with an existing emulator.
candidate.body[0].body.reverse()
candidate.body[1].body.insert(-1, copy.deepcopy(candidate.body[2]))
# Structural reverse-transform equality prevents changed gates or calls.
restored = copy.deepcopy(candidate)
restored.body[0].body.reverse()
del restored.body[1].body[-2]
assert ast.dump(restored, include_attributes=False) == ast.dump(original, include_attributes=False)
old_code = compile(ast.fix_missing_locations(original), "<original-isolated-runtime-gates>", "exec")
new_code = compile(ast.fix_missing_locations(candidate), "<candidate-isolated-runtime-gates>", "exec")
class Blocked(Exception):
    pass

class Fake:
    MIN = (36,5,0)
    def __init__(self, spec):
        self.spec = spec
        self.responses = copy.deepcopy(spec["responses"])
        self.trace = []
        self.diags = []
    def installed_tools(self):
        self.trace.append("installed_tools")
        return {"emulator":self.spec["present"]}
    def stable_sdk_install(self,sdk,packages,timeout):
        assert packages == ["emulator","platform-tools"] and timeout == 420
        self.trace.append("synthetic_provision")
        return SimpleNamespace(returncode=self.spec["provisionExit"])
    def version(self,sdk,diag,repair):
        self.trace.append("synthetic_version")
        self.diags.append(diag)
        response = self.responses.pop(0)
        diag.update(copy.deepcopy(response["diagnostic"]))
        repair.update(response.get("repair",{}))
        error = response.get("error")
        if error:
            if error == "synthetic_os_error":
                raise OSError(error)
            raise Blocked(error)
        return response["version"]
    def need(self,ok,reason):
        self.trace.append(["gate",reason,bool(ok)])
        if not ok:
            raise Blocked(reason)

failure = "emulator_version_command_failed_with_diagnostic"
def good(version=(37,3,10),status="resolved",exit_code=0,repair=None):
    return {"version":version,"diagnostic":{"versionExitCode":exit_code,
            "libpulseCheck":{"before":{"status":status}}},"repair":repair or {}}
def bad(reason,diagnostic=None,repair=None):
    return {"error":reason,"diagnostic":diagnostic or {},"repair":repair or {}}
partial = {"versionExitCode":127,"loaderChecks":{"syntheticOnly":True},
           "libpulseCheck":{"before":{"status":"missing"}}}
repair_fail = {"attempted":True,"installAttempted":True,"verified":False}
repair_ok = {"attempted":True,"installAttempted":True,"verified":True}
def spec(present,responses,exit_code=0,reason=None,retain=None,versions=0):
    return {"present":present,"responses":responses,"provisionExit":exit_code,
            "expectedError":reason,"retain":retain,"versionCalls":versions}

cases = {
    "initialNoMutationFailure":spec(True,[bad("emulator_not_discoverable")],
        reason="emulator_not_discoverable",retain="initialVersionDiagnostic",versions=1),
    "initialPartialFailure":spec(True,[bad("emulator_not_from_selected_sdk",{"sdkLauncherSelected":False})],
        reason="emulator_not_from_selected_sdk",retain="initialVersionDiagnostic",versions=1),
    "initialLoaderFailure":spec(True,[bad(failure,partial,repair_fail)],
        reason=failure,retain="initialVersionDiagnostic",versions=1),
    "initialOsFailure":spec(True,[bad("synthetic_os_error",{"sdkLauncherSelected":True})],
        reason="synthetic_os_error",retain="initialVersionDiagnostic",versions=1),
    "provisionedLoaderFailure":spec(False,[bad(failure,partial,repair_fail)],
        reason=failure,retain="runtimeDiagnostic",versions=1),
    "oldThenLoaderFailure":spec(True,[good((35,0,0)),bad(failure,partial,repair_fail)],
        reason=failure,retain="runtimeDiagnostic",versions=2),
    "absentProvisionFailure":spec(False,[],exit_code=42,reason="emulator_provision_failed",versions=0),
    "oldProvisionFailure":spec(True,[good((35,0,0))],exit_code=42,
        reason="emulator_provision_failed",versions=1),
    "existingSuccess":spec(True,[good()],versions=1),
    "newSuccess":spec(False,[good()],versions=1),
    "oldThenSuccess":spec(True,[good((35,0,0)),good()],versions=2),
    "tooOldAfterProvision":spec(False,[good((35,0,0))],reason="runtime_version_gate",versions=1),
    "syntheticNonzeroExitGate":spec(False,[good(exit_code=7)],reason="runtime_version_gate",versions=1),
    "unresolvedDependencyGate":spec(False,[good(status="missing",repair=repair_fail)],
        reason="libpulse_dependency_not_verified",versions=1),
    "verifiedRepairGate":spec(False,[good(status="missing",repair=repair_ok)],versions=1),
}
def execute(code,case):
    fake=Fake(case)
    report={}
    repair={"attempted":False,"installAttempted":False,"verified":False}
    env={"__builtins__":{"map":map,"str":str},"w":fake,"sdk":object(),
         "report":report,"repair":repair,"diag":{},"stage":"emulator_runtime",
         "version":None,"need":fake.need}
    caught=None
    kind=None
    try:
        exec(code,env)
    except (Blocked,OSError) as exc:
        caught=str(exc)
        kind=type(exc).__name__
    assert caught==case["expectedError"]
    assert not fake.responses
    assert fake.trace.count("synthetic_version")==case["versionCalls"]
    assert fake.trace.count("synthetic_provision")<=1
    # Compare all non-diagnostic output and complete fake call/gate history.
    comparable={k:v for k,v in report.items() if k not in ("initialVersionDiagnostic","runtimeDiagnostic")}
    return {"report":report,"comparable":comparable,"trace":fake.trace,"diags":fake.diags,
            "repair":repair,"error":caught,"errorType":kind,"stage":env["stage"],
            "version":env["version"]}

observed={}
retained=0
for name,case in cases.items():
    before,after=execute(old_code,case),execute(new_code,case)
    for key in ("comparable","trace","repair","error","errorType","stage","version"):
        assert before[key]==after[key],(name,key)
    expected=case["retain"]
    if expected:
        assert expected not in before["report"]
        assert after["report"][expected] is after["diags"][-1]
        assert after["diags"][-1]==before["diags"][-1]
        assert all(v is not before["diags"][-1] for v in before["report"].values())
        assert set(after["report"])-set(before["report"])=={expected}
        retained+=1
    else:
        assert before["report"]==after["report"]
    if case["versionCalls"]==2:
        assert after["report"]["initialVersionDiagnostic"] is after["diags"][0]
        assert after["report"]["runtimeDiagnostic"] is after["diags"][1]
        assert after["diags"][0] is not after["diags"][1]
    if name=="existingSuccess":
        assert after["report"]["initialVersionDiagnostic"] is after["report"]["runtimeDiagnostic"]
    observed[name]={"sameControlTrace":True,"sameGateOutcome":True,"sameFailureStage":True,
                    "sameRepairState":True,"versionCalls":case["versionCalls"],
                    "provisionCalls":after["trace"].count("synthetic_provision"),
                    "failureReason":after["error"],"newlyRetainedDiagnostic":expected}
assert len(observed)==15 and retained==6
print(json.dumps({"outcome":"BATCH212_PROSPECTIVE_RETENTION_GATE_PARITY_SYNTHETIC_PASS",
                  "fixtureCount":len(observed),"retainedFailureDiagnostics":retained,
                  "fixtures":observed,"originalSourceChanged":False,"candidateAppliedToRuntime":False,
                  "emulatorExecuted":False,"sdkInstallExecuted":False,"permissionsChanged":False,
                  "historicalRootCauseVerified":False,"androidAcceptance":False},sort_keys=True))
