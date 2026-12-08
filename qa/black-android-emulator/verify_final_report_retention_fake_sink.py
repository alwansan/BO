#!/usr/bin/env python3
"""Offline proof of candidate diagnostic serialization through pinned caller finally."""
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
def pinned(path,sha):
    b=(ROOT/path).read_bytes()
    assert hashlib.sha1(b"blob "+str(len(b)).encode()+b"\0"+b).hexdigest()==sha
    return ast.parse(b.decode("utf-8"))

caller=pinned("x86_app_mix_selector_draw/arm_texture_layers_probe.py","03ede8a22b1d66ddc7490fceb91ee06469bedc01")
helper=pinned("network/direct_wlan.py","3b221730bf615dcdf74d642af1fa74456739804c")
harness=pinned("verify_version_helper_fake_io.py","853d17d781095b38ae687bfc2826ccf151528c4e")
composed=pinned("verify_composed_loader_retention.py","d0a2f98dba4d981d133662ac483356fd01ad6226")

# Reuse only the bounded definitions from the already accepted fixture source.
# Never run that script's fixture loop, import the runtime modules or use their I/O.
SDK="/synthetic-sdk"
LAUNCHER=SDK+"/emulator/emulator"
QEMU=SDK+"/emulator/qemu/linux-x86_64/qemu-system-x86_64"
PROPS=SDK+"/emulator/source.properties"
MARKER="SYNTHETIC_UNRETAINED_MARKER"
REASON="emulator_version_command_failed_with_diagnostic"
BANNER="Android emulator version 37.3.10 (build synthetic)"
fake_types=[n for n in harness.body if isinstance(n,ast.ClassDef) and n.name in ("Blocked","Sandbox","FakePath")]
assert [n.name for n in fake_types]==["Blocked","Sandbox","FakePath"]
fake_env={"__name__":"synthetic_only","io":io,"PurePosixPath":PurePosixPath,
          "SDK":SDK,"LAUNCHER":LAUNCHER,"QEMU":QEMU,"PROPS":PROPS,
          "MARKER":MARKER,"subprocess":subprocess,"SimpleNamespace":SimpleNamespace}
exec(compile(ast.Module(body=fake_types,type_ignores=[]),"<pinned-fake-types>","exec"),fake_env)
Blocked=fake_env["Blocked"]
Sandbox=fake_env["Sandbox"]

runner_type=next(n for n in composed.body if isinstance(n,ast.ClassDef) and n.name=="FakeRunner")
runner_env={"__name__":"synthetic_runner","copy":copy,"SimpleNamespace":SimpleNamespace,
            "Sandbox":Sandbox,"Blocked":Blocked,"re":re,"SDK":SDK}
exec(compile(ast.Module(body=[runner_type],type_ignores=[]),"<pinned-fake-runner>","exec"),runner_env)
FakeRunner=runner_env["FakeRunner"]

# Prepare original and prospective helper fragments with the same reversible
# retention-only AST move already checked by the preceding composed proof.
selected=[n for n in helper.body if isinstance(n,ast.FunctionDef)
          and n.name in ("parse_version","version_failure_category","version")]
assert [n.name for n in selected]==["parse_version","version_failure_category","version"]
assert all(not n.decorator_list and not n.args.defaults and not n.args.kw_defaults for n in selected)
assert not any(isinstance(n,(ast.Import,ast.ImportFrom)) for f in selected for n in ast.walk(f))
old_helper=ast.Module(body=copy.deepcopy(selected),type_ignores=[])
new_helper=copy.deepcopy(old_helper)
def loader_body(module):
    found=[n for n in ast.walk(module.body[-1]) if isinstance(n,ast.If) and ast.unparse(n.test)=="p.returncode != 0"]
    assert len(found)==1
    return found[0].body
b=loader_body(new_helper)
assert ast.unparse(b[0])=="checks = {}"
assert ast.unparse(b[-2])=="diagnostic['loaderChecks'] = checks"
b.insert(1,b.pop(-2))
reverse=copy.deepcopy(new_helper)
b=loader_body(reverse)
moved=b.pop(1)
b.insert(-1,moved)
assert ast.dump(reverse,include_attributes=False)==ast.dump(old_helper,include_attributes=False)
helpers=[compile(ast.fix_missing_locations(x),"<isolated-helper>","exec") for x in (old_helper,new_helper)]

probe=next(n for n in caller.body if isinstance(n,ast.FunctionDef) and n.name=="probe")
matches=[]
for node in ast.walk(probe):
    if isinstance(node,ast.With):
        for i,stmt in enumerate(node.body):
            if isinstance(stmt,ast.If) and ast.unparse(stmt.test)=="w.installed_tools()['emulator']":
                matches.append(node.body[i:i+6])
assert len(matches)==1 and len(matches[0])==6
old_body=copy.deepcopy(matches[0])
new_body=copy.deepcopy(old_body)
initial,provision,attach,version_report,version_gate,dependency_gate=new_body
assert len(initial.body)==2 and ast.unparse(initial.body[0])=="version = w.version(sdk, diag, repair)"
assert ast.unparse(initial.body[1])=="report['initialVersionDiagnostic'] = diag"
assert ast.unparse(provision.body[-2])=="diag = {}"
assert ast.unparse(provision.body[-1])=="version = w.version(sdk, diag, repair)"
assert ast.unparse(attach)=="report['runtimeDiagnostic'] = diag"
assert ast.unparse(version_gate)=="need(version >= w.MIN and diag.get('versionExitCode') == 0, 'runtime_version_gate')"
assert ast.unparse(dependency_gate)=="need(diag['libpulseCheck']['before']['status'] == 'resolved' or repair['verified'] is True, 'libpulse_dependency_not_verified')"
initial.body.reverse()
provision.body.insert(-1,copy.deepcopy(attach))
rev=copy.deepcopy(new_body)
rev[0].body.reverse()
del rev[1].body[-2]
assert ast.dump(ast.Module(body=rev,type_ignores=[]),include_attributes=False)==ast.dump(ast.Module(body=old_body,type_ignores=[]),include_attributes=False)

# Extract the exact outer exception/finally statements, not a reimplementation.
outer=[n for n in probe.body if isinstance(n,ast.Try) and n.finalbody and n.handlers]
assert len(outer)==1
outer=outer[0]
assert len(outer.handlers)==1
handler=outer.handlers[0]
assert ast.unparse(handler.type)=="(w.Blocked, subprocess.TimeoutExpired, OSError, ValueError, KeyError, TypeError)"
assert [ast.unparse(n) for n in handler.body]==[
    "report['failureStage'] = stage",
    "report['outcome'] = str(e) if isinstance(e, w.Blocked) else type(e).__name__"]
assert [ast.unparse(n) for n in outer.finalbody]==[
    "path.parent.mkdir(parents=True, exist_ok=True)",
    "data = json.dumps(report, indent=2) + '\\n'",
    "path.write_text(data)",
    "print(data, end='')"]
def wrapped(body):
    # Do not execute any subsequent emulator gate or workload. Successful
    # admission reaches only a synthetic sentinel, not actual acceptance.
    marker=ast.parse("report['syntheticAdmissionReached'] = True").body
    block=ast.Try(body=copy.deepcopy(body)+marker,
                  handlers=copy.deepcopy(outer.handlers),orelse=[],
                  finalbody=copy.deepcopy(outer.finalbody))
    return compile(ast.fix_missing_locations(ast.Module(body=[block],type_ignores=[])),"<isolated-pinned-finalizer>","exec")
callers=[wrapped(x) for x in (old_body,new_body)]

class MemoryReport:
    def __init__(self):
        self.events=[]
        self.contents=None
        self.parent=self
    def mkdir(self,*,parents,exist_ok):
        assert parents is True and exist_ok is True
        self.events.append("mkdir")
    def write_text(self,data):
        assert self.contents is None
        assert isinstance(data,str)
        self.contents=data
        self.events.append("write")
        return len(data)
    def stdout(self,data,*,end):
        assert end==""
        assert data==self.contents
        self.events.append("stdout")

def observe(present,responses,index):
    runner=FakeRunner(present,responses,helpers[index])
    # The original handler catches w.Blocked; the runner exposes that class.
    runner.Blocked=Blocked
    report={"syntheticAdmissionReached":False,"nativeX86MixSelectorDrawVerified":False,
            "probeCompleted":False}
    repair={"attempted":False,"installAttempted":False,"verified":False}
    target=MemoryReport()
    env={"__builtins__":{"str":str,"map":map,"isinstance":isinstance,"type":type,
                         "OSError":OSError,"ValueError":ValueError,"KeyError":KeyError,"TypeError":TypeError},
         "w":runner,"sdk":object(),"report":report,"repair":repair,"diag":{},"version":None,
         "stage":"emulator_runtime","need":runner.need,"path":target,"json":json,
         "subprocess":SimpleNamespace(TimeoutExpired=subprocess.TimeoutExpired),"print":target.stdout}
    exec(callers[index],env)
    assert not runner.responses and runner.trace.count("fake_provision")<=1
    assert target.events==["mkdir","write","stdout"]
    assert target.contents==json.dumps(report,indent=2)+"\n"
    parsed=json.loads(target.contents)
    assert parsed==report
    assert MARKER not in target.contents and SDK not in target.contents and "libsynthetic-private.so" not in target.contents
    assert parsed["nativeX86MixSelectorDrawVerified"] is False and parsed["probeCompleted"] is False
    return {"report":parsed,"trace":runner.trace,"events":target.events,
            "serializedBytes":len(target.contents.encode("utf-8")),"repair":repair}

MISSING="error while loading shared libraries: libpulse.so.0: "+MARKER
OTHER="libsynthetic-private.so => not found\n"+MARKER
def version_success(revision="37.3.10",dependency="resolved"):
    return {"revision":revision,"version":(0,"Android emulator version "+revision+" (synthetic)",MARKER),
            "dependency":dependency}
def nested(which,kind):
    return {"version":(127,"",MISSING),"launcherLdd":kind if which=="launcher" else (0,OTHER,""),
            "qemuLdd":kind if which=="qemu" else (0,"","")}

cases=[
 {"name":"initial_completed_nonzero","present":True,
  "responses":[{"version":(127,BANNER,MISSING),"launcherLdd":(0,OTHER,""),"qemuLdd":(0,"","")}],
  "outcome":REASON,"newKey":"initialVersionDiagnostic","checks":2},
 {"name":"provisioned_completed_nonzero","present":False,
  "responses":[{"version":(127,BANNER,MISSING),"launcherLdd":(0,OTHER,""),"qemuLdd":(0,"","")}],
  "outcome":REASON,"newKey":"runtimeDiagnostic","checks":2},
 {"name":"initial_launcher_oserror","present":True,"responses":[nested("launcher","oserror")],
  "outcome":"OSError","newKey":"initialVersionDiagnostic","checks":0},
 {"name":"provisioned_qemu_timeout","present":False,"responses":[nested("qemu","timeout")],
  "outcome":"TimeoutExpired","newKey":"runtimeDiagnostic","checks":1},
 {"name":"old_then_qemu_timeout","present":True,"responses":[version_success("35.0.0"),nested("qemu","timeout")],
  "outcome":"TimeoutExpired","newKey":"runtimeDiagnostic","checks":1},
 {"name":"version_timeout","present":False,"responses":[{"version":"timeout"}],
  "outcome":"TimeoutExpired","newKey":"runtimeDiagnostic","checks":None},
 {"name":"dependency_rejection","present":False,"responses":[version_success(dependency="missing")],
  "outcome":"libpulse_dependency_not_verified"},
 {"name":"existing_admission","present":True,"responses":[version_success()],"outcome":None},
 {"name":"provisioned_admission","present":False,"responses":[version_success()],"outcome":None},
]
observations={}
for case in cases:
    old,new=[observe(case["present"],case["responses"],i) for i in (0,1)]
    assert old["trace"]==new["trace"] and old["repair"]==new["repair"]
    before,after=old["report"],new["report"]
    assert before.get("outcome")==after.get("outcome")==case["outcome"]
    assert before.get("failureStage")==after.get("failureStage")
    assert after["syntheticAdmissionReached"]==(case["outcome"] is None)
    key=case.get("newKey")
    if key:
        assert key not in before and key in after
        comparable=copy.deepcopy(after)
        d=comparable.pop(key)
        assert comparable==before
        if case["checks"] is None:
            assert "versionExitCode" not in d and "loaderChecks" not in d
        else:
            assert d["versionExitCode"]==127
            assert len(d["loaderChecks"])==case["checks"]
            if case["checks"]==1:
                assert d["loaderChecks"]=={"launcher":{"available":True,"exitCode":0,"missingLibraryCount":1}}
            if case["checks"]==0:
                assert d["loaderChecks"]=={}
        assert new["serializedBytes"]>old["serializedBytes"]
    else:
        assert before==after and old["serializedBytes"]==new["serializedBytes"]
    observations[case["name"]]={"sameControlTrace":True,"sameOutcome":True,
        "sameNonDiagnosticReport":True,"stdoutMatchesWrittenJson":True,
        "jsonRoundTripExact":True,"syntheticAdmissionReached":after["syntheticAdmissionReached"],
        "newSerializedDiagnosticKey":key,"completedLoaderEntries":case.get("checks"),
        "oldSerializedBytes":old["serializedBytes"],"candidateSerializedBytes":new["serializedBytes"]}
assert len(observations)==9
assert sum(x["newSerializedDiagnosticKey"] is not None for x in observations.values())==6
assert sum(x["syntheticAdmissionReached"] for x in observations.values())==2
print(json.dumps({"outcome":"BATCH212_FINAL_REPORT_RETENTION_FAKE_SINK_PASS",
    "fixtureCount":9,"newSerializedDiagnosticReports":6,"syntheticAdmissionCount":2,
    "fixtures":observations,"realReportFileWritten":False,"realCommandsExecuted":False,
    "runtimeCandidateApplied":False,"permissionsChanged":False,"androidAcceptance":False,
    "historicalRootCauseVerified":False},sort_keys=True))
