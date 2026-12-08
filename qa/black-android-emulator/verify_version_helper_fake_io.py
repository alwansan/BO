#!/usr/bin/env python3
"""Exercise pinned version-helper statements with entirely synthetic files and commands."""
import ast
import copy
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "network/direct_wlan.py"
PIN = "3b221730bf615dcdf74d642af1fa74456739804c"
raw = SOURCE.read_bytes()
assert hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()==PIN
tree = ast.parse(raw.decode("utf-8"))
names = ("parse_version","version_failure_category","version")
selected = [n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name in names]
assert [n.name for n in selected]==list(names)
assert all(not n.decorator_list and not n.args.defaults and not n.args.kw_defaults for n in selected)
assert not any(isinstance(n,(ast.Import,ast.ImportFrom)) for f in selected for n in ast.walk(f))
code=compile(ast.Module(body=selected,type_ignores=[]),"<pinned-version-helper-fake-io>","exec")

# Every path below belongs to a fake in-memory filesystem; no real SDK is read.
SDK="/synthetic-sdk"
LAUNCHER=SDK+"/emulator/emulator"
QEMU=SDK+"/emulator/qemu/linux-x86_64/qemu-system-x86_64"
PROPS=SDK+"/emulator/source.properties"
MARKER="SYNTHETIC_UNRETAINED_MARKER"
BANNER="Android emulator version 37.3.10 (build synthetic)"
REASON="emulator_version_command_failed_with_diagnostic"
class Blocked(RuntimeError):
    pass

class Sandbox:
    def __init__(self, case):
        self.case=case
        self.calls=[]
        self.files={LAUNCHER,QEMU,PROPS}
        if not case.get("qemu",True):
            self.files.remove(QEMU)
        if case.get("revision","37.3.10") is None:
            self.files.remove(PROPS)
    def path(self, value):
        return FakePath(self, str(value))
    def which(self, name):
        assert name in ("emulator","ldd")
        if name=="emulator":
            return self.case.get("launcher",LAUNCHER)
        return "/synthetic-bin/ldd" if self.case.get("ldd",True) else None
    def preflight(self,sdk,repair,diagnostic):
        assert str(sdk)==SDK
        self.calls.append("fake_preflight")
        diagnostic["libpulseCheck"]={"before":{"status":self.case.get("dependency","missing")},
                                    "after":None,"outcome":"synthetic_preflight"}
    def run(self,args,timeout,check):
        args=tuple(map(str,args))
        assert check is False
        if args==(LAUNCHER,"-version"):
            assert timeout==25
            self.calls.append("fake_version")
            outcome=self.case["version"]
        elif args in (("ldd",LAUNCHER),("ldd",QEMU)):
            assert timeout==15
            name="launcher" if args[1]==LAUNCHER else "qemu"
            self.calls.append("fake_ldd_"+name)
            outcome=self.case.get(name+"Ldd",(0,"",""))
        else:
            raise AssertionError("unexpected fake command")
        if outcome=="timeout":
            raise subprocess.TimeoutExpired("synthetic command",timeout)
        if outcome=="oserror":
            raise OSError(MARKER)
        exit_code,stdout,stderr=outcome
        return SimpleNamespace(returncode=exit_code,stdout=stdout,stderr=stderr)

class FakePath:
    def __init__(self, fs, text):
        self.fs=fs
        self.value=PurePosixPath(text)
    def __str__(self):
        return str(self.value)
    def __truediv__(self,part):
        return FakePath(self.fs,str(self.value/part))
    def __eq__(self,other):
        return isinstance(other,FakePath) and self.value==other.value
    def resolve(self):
        return self
    def is_file(self):
        return str(self) in self.fs.files
    def open(self,mode):
        assert str(self)==LAUNCHER and mode=="rb"
        h=bytearray(64)
        h[:6]=b"\x7fELF\x02\x01"
        h[18:20]=(62).to_bytes(2,"little")
        return io.BytesIO(h)
    def read_text(self,errors):
        assert str(self)==PROPS and self.is_file() and errors=="replace"
        return "Pkg.Revision="+self.fs.case.get("revision","37.3.10")+"\n"+MARKER

def fixture(case):
    fs=Sandbox(case)
    env={"__builtins__":{"bool":bool,"int":int,"len":len,"map":map,"str":str,"tuple":tuple},
         "re":re,"Blocked":Blocked,"Path":fs.path,"shutil":SimpleNamespace(which=fs.which),
         "run":fs.run,"libpulse_preflight":fs.preflight}
    exec(code,env)
    diag={}
    repair={"attempted":False,"installAttempted":False,"verified":False}
    result=None
    error=None
    try:
        result=env["version"](fs.path(SDK),diag,repair)
    except (Blocked,subprocess.TimeoutExpired,OSError) as exc:
        error=str(exc) if isinstance(exc,Blocked) else type(exc).__name__
    assert error==case["error"],(case["name"],error)
    assert result==case.get("result")
    assert fs.calls==case["calls"],(case["name"],fs.calls)
    assert repair=={"attempted":False,"installAttempted":False,"verified":False}
    if "expectedCategory" in case:
        assert diag["versionErrorCategory"]==case["expectedCategory"]
        assert diag["versionExitCode"]==case["version"][0]
        assert diag["versionErrorMentionsLibpulse"]==case.get("mentionsLibpulse",False)
    if "expectedLoaderChecks" in case:
        assert diag.get("loaderChecks")==case["expectedLoaderChecks"]
    if case.get("bannerRetained"):
        assert diag["runtimeBannerVersion"]=="37.3.10"
    encoded=json.dumps(diag,sort_keys=True)
    assert MARKER not in encoded and SDK not in encoded and "/synthetic-bin/" not in encoded
    assert "libsynthetic-private.so" not in encoded
    return {"error":error,"returnedVersion":list(result) if result else None,
            "fakeCalls":fs.calls,"diagnostic":diag,
            "rawSyntheticMarkerRetained":False,
            "completedLoaderChecksRetained":"loaderChecks" in diag}

V=["fake_preflight","fake_version"]
L=V+["fake_ldd_launcher","fake_ldd_qemu"]
MISSING="error while loading shared libraries: libpulse.so.0: "+MARKER
OTHER="libsynthetic-private.so => not found\n"+MARKER
cases=[
 {"name":"missing_exact_libpulse","version":(127,BANNER,MISSING),"error":REASON,
  "calls":L,"expectedCategory":"missing_runtime_library","mentionsLibpulse":True,
  "launcherLdd":(0,OTHER,""),"qemuLdd":(0,"libpulse.so.0 => not found\n"+OTHER,""),
  "expectedLoaderChecks":{"launcher":{"available":True,"exitCode":0,"missingLibraryCount":1},
                           "qemu":{"available":True,"exitCode":0,"missingLibraryCount":2}},
  "bannerRetained":True},
 {"name":"nonzero_banner_still_blocked","version":(1,BANNER,MARKER),"error":REASON,
  "calls":L,"expectedCategory":"unclassified","bannerRetained":True,
  "expectedLoaderChecks":{"launcher":{"available":True,"exitCode":0,"missingLibraryCount":0},
                           "qemu":{"available":True,"exitCode":0,"missingLibraryCount":0}}},
 {"name":"no_qemu_file","version":(1,"","permission denied "+MARKER),"error":REASON,
  "calls":V+["fake_ldd_launcher"],"expectedCategory":"runtime_permission_denied","qemu":False,
  "expectedLoaderChecks":{"launcher":{"available":True,"exitCode":0,"missingLibraryCount":0},
                           "qemu":{"available":False}}},
 {"name":"no_ldd_available","version":(1,"","exec format error "+MARKER),"error":REASON,
  "calls":V,"ldd":False,"expectedCategory":"binary_architecture_or_format",
  "expectedLoaderChecks":{"launcher":{"available":False},"qemu":{"available":False}}},
 {"name":"launcher_ldd_nonzero","version":(1,"","GLIBC_2.99 not found "+MARKER),"error":REASON,
  "calls":L,"expectedCategory":"runtime_glibc_version_mismatch","launcherLdd":(3,OTHER,""),
  "expectedLoaderChecks":{"launcher":{"available":True,"exitCode":3,"missingLibraryCount":1},
                           "qemu":{"available":True,"exitCode":0,"missingLibraryCount":0}}},
 {"name":"qemu_ldd_timeout","version":(127,"",MISSING),"error":"TimeoutExpired",
  "calls":L,"expectedCategory":"missing_runtime_library","mentionsLibpulse":True,
  "launcherLdd":(0,OTHER,""),"qemuLdd":"timeout","expectedLoaderChecks":None},
 {"name":"launcher_ldd_oserror","version":(127,"",MISSING),"error":"OSError",
  "calls":V+["fake_ldd_launcher"],"expectedCategory":"missing_runtime_library",
  "mentionsLibpulse":True,"launcherLdd":"oserror","expectedLoaderChecks":None},
 {"name":"version_command_timeout","version":"timeout","error":"TimeoutExpired","calls":V,
  "expectedLoaderChecks":None},
 {"name":"zero_without_banner","version":(0,MARKER,""),"error":"emulator_version_unrecognized",
  "calls":V,"expectedCategory":"unclassified","expectedLoaderChecks":None},
 {"name":"package_banner_mismatch","version":(0,BANNER,MARKER),"error":"emulator_banner_package_version_mismatch",
  "calls":V,"revision":"37.3.9","expectedCategory":"unclassified","bannerRetained":True},
 {"name":"matching_success","version":(0,BANNER,MARKER),"error":None,
  "calls":V,"dependency":"resolved","result":(37,3,10),"expectedCategory":"unclassified",
  "bannerRetained":True,"expectedLoaderChecks":None},
 {"name":"launcher_not_discoverable","launcher":None,"version":(0,BANNER,""),
  "error":"emulator_not_discoverable","calls":[]},
]
observed={case["name"]:fixture(case) for case in cases}
assert len(observed)==12
# This is an independent helper-level finding. Even with caller preattachment,
# the helper itself does not attach partial loader checks before a nested failure.
for name in ("qemu_ldd_timeout","launcher_ldd_oserror"):
    d=observed[name]["diagnostic"]
    assert d["versionExitCode"]==127 and "loaderChecks" not in d
assert "versionExitCode" not in observed["version_command_timeout"]["diagnostic"]
assert observed["missing_exact_libpulse"]["diagnostic"]["loaderChecks"]["qemu"]["missingLibraryCount"]==2
print(json.dumps({"outcome":"BATCH212_PINNED_VERSION_HELPER_FAKE_IO_PASS",
                  "fixtureCount":len(observed),"nestedLoaderFailureLostChecks":2,
                  "fixtures":observed,"actualHelperImported":False,"realCommandsExecuted":False,
                  "realSdkAccessed":False,"emulatorExecuted":False,"permissionsChanged":False,
                  "historicalRootCauseVerified":False,"androidAcceptance":False},sort_keys=True))
