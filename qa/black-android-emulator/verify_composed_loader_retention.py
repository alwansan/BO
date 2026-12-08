#!/usr/bin/env python3
"""Compose the prospective caller and loader retention edits using pinned fake IO only."""
import ast
import copy
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
from types import SimpleNamespace

ROOT=Path(__file__).resolve().parent
def pinned(path,expected):
    b=(ROOT/path).read_bytes()
    assert hashlib.sha1(b"blob "+str(len(b)).encode()+b"\0"+b).hexdigest()==expected
    return ast.parse(b.decode("utf-8"))

source=pinned("network/direct_wlan.py","3b221730bf615dcdf74d642af1fa74456739804c")
caller=pinned("x86_app_mix_selector_draw/arm_texture_layers_probe.py","03ede8a22b1d66ddc7490fceb91ee06469bedc01")
harness=pinned("verify_version_helper_fake_io.py","853d17d781095b38ae687bfc2826ccf151528c4e")
# Compile only pinned fake types, never the previous fixture runner or actual helper module.
SDK="/synthetic-sdk"
LAUNCHER=SDK+"/emulator/emulator"
QEMU=SDK+"/emulator/qemu/linux-x86_64/qemu-system-x86_64"
PROPS=SDK+"/emulator/source.properties"
MARKER="SYNTHETIC_UNRETAINED_MARKER"
REASON="emulator_version_command_failed_with_diagnostic"
BANNER="Android emulator version 37.3.10 (build synthetic)"
fake_types=[n for n in harness.body if isinstance(n,ast.ClassDef)
            and n.name in ("Blocked","Sandbox","FakePath")]
assert [n.name for n in fake_types]==["Blocked","Sandbox","FakePath"]
fake_env={"__name__":"synthetic_only","io":io,"PurePosixPath":PurePosixPath,
          "SDK":SDK,"LAUNCHER":LAUNCHER,"QEMU":QEMU,"PROPS":PROPS,
          "MARKER":MARKER,"subprocess":subprocess,"SimpleNamespace":SimpleNamespace}
exec(compile(ast.Module(body=fake_types,type_ignores=[]),"<pinned-fake-types>","exec"),fake_env)
Blocked=fake_env["Blocked"]
Sandbox=fake_env["Sandbox"]

names=("parse_version","version_failure_category","version")
selected=[n for n in source.body if isinstance(n,ast.FunctionDef) and n.name in names]
assert [n.name for n in selected]==list(names)
assert all(not n.decorator_list and not n.args.defaults and not n.args.kw_defaults for n in selected)
assert not any(isinstance(n,(ast.Import,ast.ImportFrom)) for f in selected for n in ast.walk(f))
original_helper=ast.Module(body=copy.deepcopy(selected),type_ignores=[])
candidate_helper=copy.deepcopy(original_helper)
def loader_block(module):
    fn=module.body[-1]
    found=[n for n in ast.walk(fn) if isinstance(n,ast.If) and ast.unparse(n.test)=="p.returncode != 0"]
    assert len(found)==1
    return found[0].body
body=loader_block(candidate_helper)
assert ast.unparse(body[0])=="checks = {}"
assert ast.unparse(body[-2])=="diagnostic['loaderChecks'] = checks"
assert ast.unparse(body[-1])=="raise Blocked('emulator_version_command_failed_with_diagnostic')"
# Move only the attachment. Completed entries become visible even if a later
# nested command throws. An empty dictionary must not mean a successful check.
body.insert(1,body.pop(-2))
restored=copy.deepcopy(candidate_helper)
b=loader_block(restored)
moved=b.pop(1)
b.insert(-1,moved)
assert ast.dump(restored,include_attributes=False)==ast.dump(original_helper,include_attributes=False)
old_helper_code=compile(ast.fix_missing_locations(original_helper),"<pinned-helper>","exec")
new_helper_code=compile(ast.fix_missing_locations(candidate_helper),"<prospective-helper>","exec")

# Independently compose the already verified caller preattachments without
# modifying a tracked source or executing the rest of the original probe.
probe=next(n for n in caller.body if isinstance(n,ast.FunctionDef) and n.name=="probe")
matches=[]
for n in ast.walk(probe):
    if isinstance(n,ast.With):
        for i,stmt in enumerate(n.body):
            if isinstance(stmt,ast.If) and ast.unparse(stmt.test)=="w.installed_tools()['emulator']":
                matches.append(n.body[i:i+6])
assert len(matches)==1 and len(matches[0])==6
candidate_caller=ast.Module(body=copy.deepcopy(matches[0]),type_ignores=[])
initial,provision,attach,version_report,version_gate,dependency_gate=candidate_caller.body
assert len(initial.body)==2 and ast.unparse(initial.body[0])=="version = w.version(sdk, diag, repair)"
assert ast.unparse(initial.body[1])=="report['initialVersionDiagnostic'] = diag"
assert ast.unparse(provision.body[-1])=="version = w.version(sdk, diag, repair)"
assert ast.unparse(provision.body[-2])=="diag = {}"
assert ast.unparse(attach)=="report['runtimeDiagnostic'] = diag"
assert ast.unparse(version_gate)=="need(version >= w.MIN and diag.get('versionExitCode') == 0, 'runtime_version_gate')"
assert ast.unparse(dependency_gate)=="need(diag['libpulseCheck']['before']['status'] == 'resolved' or repair['verified'] is True, 'libpulse_dependency_not_verified')"
initial.body.reverse()
provision.body.insert(-1,copy.deepcopy(attach))
restored_caller=copy.deepcopy(candidate_caller)
restored_caller.body[0].body.reverse()
del restored_caller.body[1].body[-2]
assert ast.dump(restored_caller,include_attributes=False)==ast.dump(ast.Module(body=matches[0],type_ignores=[]),include_attributes=False)
caller_code=compile(ast.fix_missing_locations(candidate_caller),"<prospective-caller-only-gates>","exec")

class FakeRunner:
    MIN=(36,5,0)
    def __init__(self,present,responses,helper_code):
        self.present=present
        self.responses=copy.deepcopy(responses)
        self.helper_code=helper_code
        self.trace=[]
        self.diags=[]
    def installed_tools(self):
        self.trace.append("installed_tools")
        return {"emulator":self.present}
    def stable_sdk_install(self,sdk,packages,timeout):
        assert packages==["emulator","platform-tools"] and timeout==420
        self.trace.append("fake_provision")
        return SimpleNamespace(returncode=0)
    def version(self,sdk,diag,repair):
        self.trace.append("helper_call")
        case=self.responses.pop(0)
        fake=Sandbox(case)
        self.diags.append(diag)
        env={"__builtins__":{"bool":bool,"int":int,"len":len,"map":map,"str":str,"tuple":tuple},
             "re":re,"Blocked":Blocked,"Path":fake.path,"shutil":SimpleNamespace(which=fake.which),
             "run":fake.run,"libpulse_preflight":fake.preflight}
        exec(self.helper_code,env)
        try:
            return env["version"](fake.path(SDK),diag,repair)
        finally:
            self.trace.extend(fake.calls)
    def need(self,ok,reason):
        self.trace.append(["gate",reason,bool(ok)])
        if not ok:
            raise Blocked(reason)

def observe(present,responses,helper_code):
    runner=FakeRunner(present,responses,helper_code)
    report={}
    repair={"attempted":False,"installAttempted":False,"verified":False}
    env={"__builtins__":{"str":str,"map":map},"w":runner,"sdk":object(),
         "report":report,"repair":repair,"diag":{},"version":None,
         "stage":"emulator_runtime","need":runner.need}
    error=None
    error_type=None
    try:
        exec(caller_code,env)
    except (Blocked,subprocess.TimeoutExpired,OSError) as exc:
        error=str(exc) if isinstance(exc,Blocked) else type(exc).__name__
        error_type=type(exc).__name__
    assert not runner.responses
    assert runner.trace.count("fake_provision")<=1
    assert repair=={"attempted":False,"installAttempted":False,"verified":False}
    return {"report":report,"trace":runner.trace,"error":error,"errorType":error_type,
            "stage":env["stage"],"version":env["version"],"repair":repair,"diags":runner.diags}

def success(revision="37.3.10"):
    return {"revision":revision,"version":(0,"Android emulator version "+revision+" (synthetic)",MARKER),
            "dependency":"resolved"}

MISSING="error while loading shared libraries: libpulse.so.0: "+MARKER
OTHER="libsynthetic-private.so => not found\n"+MARKER
def nested(label,kind):
    case={"version":(127,"",MISSING),"launcherLdd":(0,OTHER,""),"qemuLdd":(0,"","")}
    case[label+"Ldd"]=kind
    return case

cases=[]
for present in (True,False):
    for label in ("launcher","qemu"):
        for kind,error in (("timeout","TimeoutExpired"),("oserror","OSError")):
            cases.append({"name":("initial" if present else "provisioned")+"_"+label+"_"+kind,
                          "present":present,"responses":[nested(label,kind)],"error":error,
                          "retained":{} if label=="launcher" else
                            {"launcher":{"available":True,"exitCode":0,"missingLibraryCount":1}},
                          "key":"initialVersionDiagnostic" if present else "runtimeDiagnostic"})
cases.append({"name":"old_then_qemu_timeout","present":True,
              "responses":[success("35.0.0"),nested("qemu","timeout")],
              "error":"TimeoutExpired","key":"runtimeDiagnostic",
              "retained":{"launcher":{"available":True,"exitCode":0,"missingLibraryCount":1}}})
cases.extend([
 {"name":"existing_success","present":True,"responses":[success()],"error":None},
 {"name":"provisioned_success","present":False,"responses":[success()],"error":None},
 {"name":"completed_nonzero_queries","present":False,
  "responses":[{"version":(127,BANNER,MISSING),"launcherLdd":(0,OTHER,""),
                "qemuLdd":(0,"libpulse.so.0 => not found\n","")}],"error":REASON}
])

observed={}
for case in cases:
    before=observe(case["present"],case["responses"],old_helper_code)
    after=observe(case["present"],case["responses"],new_helper_code)
    for key in ("trace","error","errorType","stage","version","repair"):
        assert before[key]==after[key],(case["name"],key)
    assert after["error"]==case["error"],case["name"]
    extra=None
    if "retained" in case:
        k=case["key"]
        old=before["report"][k]
        new=after["report"][k]
        assert old is before["diags"][-1] and new is after["diags"][-1]
        assert old["versionExitCode"]==127 and new["versionExitCode"]==127
        assert "loaderChecks" not in old and new["loaderChecks"]==case["retained"]
        assert set(new)-set(old)=={"loaderChecks"}
        comparable=copy.deepcopy(after["report"])
        del comparable[k]["loaderChecks"]
        assert comparable==before["report"]
        if len(case["responses"])==2:
            assert after["report"]["initialVersionDiagnostic"] is after["diags"][0]
            assert after["diags"][0] is not new
        extra=new["loaderChecks"]
    else:
        assert before["report"]==after["report"]
    assert after["trace"].count("helper_call")==len(case["responses"])
    if case["error"]:
        assert not any(isinstance(t,list) and t[0]=="gate" and t[1]=="libpulse_dependency_not_verified" for t in after["trace"])
    else:
        assert ["gate","runtime_version_gate",True] in after["trace"]
        assert ["gate","libpulse_dependency_not_verified",True] in after["trace"]
    serialized=json.dumps(after["report"],sort_keys=True)
    assert MARKER not in serialized and SDK not in serialized and "libsynthetic-private.so" not in serialized
    observed[case["name"]]={"sameControlTrace":True,"sameErrorAndStage":True,
                            "sameNonDiagnosticReport":True,"sameRepairState":True,
                            "error":after["error"],"helperCalls":after["trace"].count("helper_call"),
                            "fakeProvisionCalls":after["trace"].count("fake_provision"),
                            "newlyAttachedLoaderChecks":extra,
                            "completedCheckCount":len(extra) if extra is not None else None}
assert len(observed)==12
assert sum(v["newlyAttachedLoaderChecks"] is not None for v in observed.values())==9
assert sum(v["completedCheckCount"]==1 for v in observed.values())==5
assert sum(v["completedCheckCount"]==0 for v in observed.values())==4
print(json.dumps({"outcome":"BATCH212_COMPOSED_RETENTION_LOADER_PARITY_SYNTHETIC_PASS",
                  "fixtureCount":12,"nestedFailureDictionariesRetained":9,
                  "completedPartialChecksRetained":5,"emptyIncompleteChecksRetained":4,
                  "fixtures":observed,"actualHelperImported":False,"realCommandsExecuted":False,
                  "runtimeCandidateApplied":False,"pinnedSourcesChanged":False,
                  "sdkInstallExecuted":False,"emulatorExecuted":False,"permissionsChanged":False,
                  "historicalRootCauseVerified":False,"androidAcceptance":False},sort_keys=True))
