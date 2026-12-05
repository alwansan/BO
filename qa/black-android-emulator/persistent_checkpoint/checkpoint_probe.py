#!/usr/bin/env python3
"""Owned app private checkpoint across independently observed process lifetimes."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import struct
import subprocess
import sys
import tempfile
import time
import zipfile

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"surface_lifecycle"))
import surface_probe as prior
n=prior.n
w=prior.w
sdk_gate=prior.sdk_gate
need=prior.need

PACKAGE="org.blacklab.checkpointprobe"
COMPONENT=PACKAGE+"/.CheckpointProbe"
PHASES=("seed","rollback","replace","verify")
SIZE=512
PARTIAL=73
FLAGS=("appUidVerified","processNameVerified","process64Bit","privateDirectoryVerified","initialEmptyVerified",
       "startWriteReturned","finishWriteReturned","failWriteReturned","cleanupFailWriteAttempted")
FIELDS=set(FLAGS)|{"phase","boundary","outcome","uid","pid","primaryAbi","kernelArch","beforeRead","afterRead",
                   "writeMode","writeReturnedBytes","stagedSize","stagedPosition"}
READ_FLAGS=("directoryCleanBefore","directoryCleanAfter","headerVerified","baseReadMatches","expectedBytesMatch")
READ_FIELDS=set(READ_FLAGS)|{"bytes","baseBytes","generation","sha256","baseSha256"}
BOUNDARIES=set("identity directory read_before write read_after complete".split())
OUTCOMES=set("identity_rejected directory_unverified record_before_unverified write_unverified record_after_unverified runtime_error pass".split())

def expected_digest(g):
    # Independent host construction of the public synthetic format.
    data=b"BLCP"+struct.pack(">I",g)+bytes((37*i+19*g+(i>>2))%256 for i in range(8,SIZE))
    assert len(data)==SIZE
    return hashlib.sha256(data).hexdigest()

def read_shape(x):
    need(type(x) is dict and set(x)==READ_FIELDS and all(type(x[k]) is bool for k in READ_FLAGS),
         "read_shape")
    need(all(n.integer(x[k],-1,SIZE) for k in ("bytes","baseBytes"))
         and type(x["generation"]) is int and x["generation"] in (-1,1,2),"read_bounds")
    for k,count in (("sha256","bytes"),("baseSha256","baseBytes")):
        need((x[k] is None and x[count]==-1) or
             (type(x[k]) is str and re.fullmatch(r"[0-9a-f]{64}",x[k]) and x[count]>=0),"read_digest_shape")
    need(not x["baseReadMatches"] or (x["bytes"]==x["baseBytes"]>=0 and x["sha256"]==x["baseSha256"]),
         "base_match_summary")
    need(not x["expectedBytesMatch"] or (x["headerVerified"] and x["generation"] in (1,2)
         and x["bytes"]==SIZE and x["sha256"]==expected_digest(x["generation"])),"expected_match_summary")

def read_pass(x,g):
    return (x is not None and all(x[k] is True for k in READ_FLAGS) and x["bytes"]==x["baseBytes"]==SIZE
            and x["generation"]==g and x["sha256"]==x["baseSha256"]==expected_digest(g))

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["phase"] in (*PHASES,"other") and r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other")
         and n.integer(r["uid"],0,2147483647) and n.integer(r["pid"],1,2147483647)
         and r["writeMode"] in ("none","commit","rollback")
         and n.integer(r["writeReturnedBytes"],-1,SIZE)
         and all(n.integer(r[k],-1,1048576) for k in ("stagedSize","stagedPosition")),"app_bounds")
    need(not r["privateDirectoryVerified"] or (r["appUidVerified"] and r["processNameVerified"] and
         r["process64Bit"] and r["uid"]>=10000 and r["primaryAbi"]==r["kernelArch"]=="x86_64"),"directory_identity")
    for k in ("beforeRead","afterRead"):
        if r[k] is not None:
            need(r["privateDirectoryVerified"],"read_without_directory")
            read_shape(r[k])
    need(not r["initialEmptyVerified"] or (r["phase"]=="seed" and r["privateDirectoryVerified"]),"initial_empty")
    need(r["writeMode"]=="none" or (r["privateDirectoryVerified"] and r["phase"] in PHASES[:3]),"write_admission")
    need(not r["startWriteReturned"] or r["writeMode"]!="none","write_start")
    need(r["writeReturnedBytes"]==-1 or (r["startWriteReturned"] and r["writeReturnedBytes"] in (PARTIAL,SIZE)),
         "write_count")
    need(not (r["finishWriteReturned"] and r["failWriteReturned"]),"write_terminal_exclusive")
    need(not r["finishWriteReturned"] or (r["writeMode"]=="commit" and r["writeReturnedBytes"]==
         r["stagedSize"]==r["stagedPosition"]==SIZE),"commit_summary")
    need(not r["failWriteReturned"] or (r["writeMode"]=="rollback" and r["writeReturnedBytes"]==
         r["stagedSize"]==r["stagedPosition"]==PARTIAL),"rollback_summary")
    need(r["afterRead"] is None or r["finishWriteReturned"] or r["failWriteReturned"],"read_after_without_write")
    return r

def app_pass(r,code,phase):
    if not (code==-1 and r["phase"]==phase and r["boundary"]=="complete" and r["outcome"]=="pass"
            and r["appUidVerified"] and r["processNameVerified"] and r["process64Bit"]
            and r["privateDirectoryVerified"] and not r["cleanupFailWriteAttempted"]):
        return False
    if phase=="seed":
        before=r["initialEmptyVerified"] and r["beforeRead"] is None
    else:
        before=not r["initialEmptyVerified"] and read_pass(r["beforeRead"],2 if phase=="verify" else 1)
    if not before:return False
    if phase=="verify":
        return (r["writeMode"]=="none" and r["afterRead"] is None
                and not any(r[k] for k in ("startWriteReturned","finishWriteReturned","failWriteReturned"))
                and r["writeReturnedBytes"]==r["stagedSize"]==r["stagedPosition"]==-1)
    mode="rollback" if phase=="rollback" else "commit"
    count=PARTIAL if mode=="rollback" else SIZE
    return (r["writeMode"]==mode and r["startWriteReturned"]
            and r["writeReturnedBytes"]==r["stagedSize"]==r["stagedPosition"]==count
            and r["finishWriteReturned"]==(mode=="commit") and r["failWriteReturned"]==(mode=="rollback")
            and read_pass(r["afterRead"],2 if phase=="replace" else 1))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code

def process_inventory(pidof_result,ps_result,prior_pids):
    # Explicit status and known header. Retain no other process names or PIDs.
    need(pidof_result.returncode in (0,1) and not pidof_result.stderr.strip(),"pidof_query_failed")
    body=pidof_result.stdout.strip()
    if pidof_result.returncode==1:
        need(not body,"pidof_nonempty_failure")
        named=[]
    else:
        need(re.fullmatch(r"[1-9]\d*(?:\s+[1-9]\d*)*",body),"pidof_output_unrecognized")
        named=[int(v) for v in body.split()]
        need(len(named)==len(set(named)) and len(named)<=32,"pidof_ambiguous")
    need(ps_result.returncode==0 and not ps_result.stderr.strip(),"process_inventory_failed")
    lines=ps_result.stdout.splitlines()
    need(bool(lines) and lines[0].split()==["PID","NAME"] and 2<=len(lines)<=4096,"process_inventory_header")
    all_pids=set();own_pids=set()
    for line in lines[1:]:
        if not line.strip():continue
        fields=line.strip().split(None,1)
        need(len(fields)==2 and re.fullmatch(r"[1-9]\d*",fields[0]),"process_inventory_row")
        pid=int(fields[0]);name=fields[1]
        need(pid not in all_pids,"process_inventory_duplicate_pid")
        all_pids.add(pid)
        if name==PACKAGE or name.startswith(PACKAGE+":"):own_pids.add(pid)
    # Queries are sequential; disagreement must not promote absence.
    return {"ownedProcessAbsent":not named and not own_pids,
            "priorPidsAbsent":not (all_pids&set(prior_pids))}

def wait_absence(serial,prior_pids):
    result={"samples":0,"consecutiveAbsentSamples":0,"ownedProcessAbsent":False,"priorPidsAbsent":False}
    deadline=time.monotonic()+15
    for _ in range(24):
        if time.monotonic()>=deadline:break
        p=w.adb(serial,"shell","pidof",PACKAGE,timeout=5,check=False)
        q=w.adb(serial,"shell","ps","-A","-o","PID,NAME",timeout=5,check=False)
        evidence=process_inventory(p,q,prior_pids);result.update(evidence);result["samples"]+=1
        if all(evidence.values()):
            result["consecutiveAbsentSamples"]+=1
            if result["consecutiveAbsentSamples"]==2:return result
        else:result["consecutiveAbsentSamples"]=0
        time.sleep(.2)
    return result

def absence_pass(r):
    return (type(r) is dict and set(r)=={"samples","consecutiveAbsentSamples","ownedProcessAbsent","priorPidsAbsent"}
            and n.integer(r["samples"],2,24) and type(r["consecutiveAbsentSamples"]) is int
            and r["consecutiveAbsentSamples"]==2 and r["ownedProcessAbsent"] is True and r["priorPidsAbsent"] is True)

def phase_pass(row,previous):
    if (len(previous)>=len(PHASES) or type(row) is not dict or
        set(row)!={"phase","before","application","instrumentationCode","after"}):return False
    phase=PHASES[len(previous)]
    app=row["application"]
    if (row["phase"]!=phase or not absence_pass(row["before"]) or not absence_pass(row["after"])
        or app is None or not app_pass(app,row["instrumentationCode"],phase)):return False
    return all(app["uid"]==x["application"]["uid"] and app["pid"]!=x["application"]["pid"] for x in previous)

def full_pass(rows):
    return (type(rows) is list and len(rows)==len(PHASES)
            and all(phase_pass(row,rows[:i]) for i,row in enumerate(rows)))

def self_test():
    from copy import deepcopy
    from types import SimpleNamespace
    def read(g):
        sha=expected_digest(g)
        return {**{k:True for k in READ_FLAGS},"bytes":SIZE,"baseBytes":SIZE,"generation":g,
                "sha256":sha,"baseSha256":sha}
    def app(phase,pid):
        commit=phase in ("seed","replace");rollback=phase=="rollback";writing=commit or rollback
        count=SIZE if commit else PARTIAL if rollback else -1
        return {"phase":phase,"boundary":"complete","outcome":"pass","uid":10123,"pid":pid,
                "appUidVerified":True,"processNameVerified":True,"process64Bit":True,"privateDirectoryVerified":True,
                "initialEmptyVerified":phase=="seed","startWriteReturned":writing,"finishWriteReturned":commit,
                "failWriteReturned":rollback,"cleanupFailWriteAttempted":False,"primaryAbi":"x86_64","kernelArch":"x86_64",
                "beforeRead":None if phase=="seed" else read(2 if phase=="verify" else 1),
                "afterRead":None if phase=="verify" else read(2 if phase=="replace" else 1),
                "writeMode":"commit" if commit else "rollback" if rollback else "none",
                "writeReturnedBytes":count,"stagedSize":count,"stagedPosition":count}
    absent={"samples":2,"consecutiveAbsentSamples":2,"ownedProcessAbsent":True,"priorPidsAbsent":True}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    rows=[]
    for i,phase in enumerate(PHASES):
        a,code=parse_result(output(app(phase,2001+i)))
        rows.append({"phase":phase,"before":dict(absent),"application":a,"instrumentationCode":code,"after":dict(absent)})
    assert full_pass(rows) and expected_digest(1)!=expected_digest(2)
    changes=[
        (0,{"initialEmptyVerified":False}),(0,{"appUidVerified":False}),(0,{"processNameVerified":False}),
        (0,{"process64Bit":False}),(0,{"privateDirectoryVerified":False}),(0,{"finishWriteReturned":False}),
        (0,{"stagedSize":511}),(0,{"cleanupFailWriteAttempted":True}),(1,{"failWriteReturned":False}),
        (1,{"writeReturnedBytes":SIZE}),(1,{"afterRead":read(2)}),(1,{"beforeRead":read(2)}),
        (1,{"pid":2001}),(2,{"uid":10124}),(2,{"beforeRead":read(2)}),(2,{"afterRead":read(1)}),
        (3,{"beforeRead":read(1)}),(3,{"writeMode":"commit"}),(3,{"afterRead":read(2)}),
        (3,{"kernelArch":"other"}),(3,{"boundary":"read_before"})]
    negatives=0
    def reject(changed):
        nonlocal negatives
        try:
            for row in changed:validate(row["application"])
            assert not full_pass(changed)
        except w.Blocked:pass
        negatives+=1
    for i,delta in changes:
        bad=deepcopy(rows);bad[i]["application"].update(delta);reject(bad)
    for k,v in (("bytes",511),("baseSha256","0"*64),("sha256","0"*64),("headerVerified",False),
                ("baseReadMatches",False),("directoryCleanBefore",False),("directoryCleanAfter",False),
                ("expectedBytesMatch",False),("generation",2)):
        bad=deepcopy(rows);bad[1]["application"]["afterRead"][k]=v;reject(bad)
    for i,key,k,v in ((0,"before","ownedProcessAbsent",False),(1,"before","priorPidsAbsent",False),
                      (1,"after","priorPidsAbsent",False),(3,"after","consecutiveAbsentSamples",1),
                      (3,"before","samples",1),(2,"after","ownedProcessAbsent",False)):
        bad=deepcopy(rows);bad[i][key][k]=v;reject(bad)
    for bad in (rows[:3],[rows[1],rows[0],*rows[2:]],[rows[0],rows[0],*rows[2:]]):
        reject(bad)
    for malformed in (output(rows[0]["application"],0),output(rows[0]["application"])*2,
                      output(rows[0]["application"]).replace('"pid": 2001','"pid": 2001, "pid": 2001')):
        try:parse_result(malformed)
        except w.Blocked:negatives+=1
        else:raise AssertionError("malformed report accepted")
    def command(code,stdout,stderr=""):
        return SimpleNamespace(returncode=code,stdout=stdout,stderr=stderr)
    gone=command(1,"")
    ps=command(0,"  PID NAME\n    1 init\n   42 system_server\n")
    assert process_inventory(gone,ps,[2001])=={"ownedProcessAbsent":True,"priorPidsAbsent":True}
    assert process_inventory(command(0,"2001\n"),ps,[2001])["ownedProcessAbsent"] is False
    assert process_inventory(gone,command(0,ps.stdout+"2001 other\n"),[2001])["priorPidsAbsent"] is False
    assert process_inventory(gone,command(0,ps.stdout+"2003 "+PACKAGE+":extra\n"),[2001])["ownedProcessAbsent"] is False
    for p,q in ((command(1,"2001"),ps),(command(0,"invalid"),ps),
                (gone,command(0,"USER PID NAME\nroot 1 init\n")),
                (gone,command(0,ps.stdout+"42 other\n"))):
        try:process_inventory(p,q,[])
        except w.Blocked:negatives+=1
        else:raise AssertionError("invalid process inventory accepted")
    partial=app("rollback",2002)
    partial.update(boundary="write",outcome="write_unverified",failWriteReturned=False,afterRead=None,
                   cleanupFailWriteAttempted=True,stagedPosition=PARTIAL-1)
    a,code=parse_result(output(partial,0))
    assert a["beforeRead"]["generation"]==1 and not app_pass(a,code,"rollback")
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":negatives,
        "finishWithoutReadbackNotPromoted":True,"rollbackWithoutFreshProcessNotPromoted":True,
        "samePidOrUidChangeRejected":True,"partialCheckpointNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"CheckpointProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Checkpoint"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_atomic_checkpoint",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "completedPhases":0,"phases":[],"seedCommitVerified":False,"explicitRollbackVerified":False,
            "rollbackPersistedAcrossProcessVerified":False,"replacementCommitVerified":False,
            "replacementPersistedAcrossProcessVerified":False,"distinctProcessLifetimesVerified":False,
            "checkpointLifecycleVerified":False,"appDataCleared":False,"externalStorageUsed":False,
            "rawCheckpointRetained":False,"gameSaveTouched":False,"crashRecoveryVerified":False,
            "powerLossDurabilityVerified":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-checkpoint-") as tmp:
            root=Path(tmp); sdk=w.sdk_tools(); repair=report["libpulseRepair"]
            stage="emulator_runtime"; version=None; diag={}
            if w.installed_tools()["emulator"]:
                version=w.version(sdk,diag,repair)
                report["initialVersionDiagnostic"]=diag
            if version is None or version<w.MIN:
                stage="emulator_provision"
                report["emulatorProvisionExitCode"]=w.stable_sdk_install(sdk,["emulator","platform-tools"],420).returncode
                need(report["emulatorProvisionExitCode"]==0,"emulator_provision_failed")
                stage="emulator_runtime"; diag={}
                version=w.version(sdk,diag,repair)
            report["runtimeDiagnostic"]=diag
            report["emulatorVersion"]=".".join(map(str,version))
            need(version>=w.MIN and diag.get("versionExitCode")==0,"runtime_version_gate")
            need(diag["libpulseCheck"]["before"]["status"]=="resolved" or repair["verified"] is True,
                 "libpulse_dependency_not_verified")
            stage="acceleration"
            acc=w.run(["emulator","-accel-check"],timeout=20,check=False)
            report["accelerationUsable"]=acc.returncode==0 and bool(re.search(
                r"KVM[^\n]*installed and usable",acc.stdout+acc.stderr,re.I))
            need(report["accelerationUsable"],"kvm_acceleration_unavailable")
            stage="public_sdk_inventory"
            report["publicSdkInventory"]={}
            need(sdk_gate.prepare(sdk,report["publicSdkInventory"]),"sdk_inventory_admission_failed")
            stage="synthetic_checkpoint_build"
            apk=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_checkpoint",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_checkpoint","-port",serial.split("-")[1],
                      "-accel","on","-no-window","-gpu","swiftshader_indirect","-no-snapshot",
                      "-wipe-data","-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
                with (root/"boot.log").open("wb") as log:
                    proc=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
                n.wait_boot(serial,proc)
                devices=[l for l in w.run(["adb","devices"]).stdout.splitlines()[1:] if l.strip()]
                need(devices==[serial+"\tdevice"],"single_owned_device_not_confirmed")
                stage="guest_identity"
                abi=w.adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
                kernel=w.adb(serial,"shell","uname","-m").stdout.strip()
                api=w.adb(serial,"shell","getprop","ro.build.version.sdk").stdout.strip()
                with (root/"boot.log").open("rb") as f:
                    banner=w.parse_version(f.read(262144).decode("utf-8",errors="replace"))
                report["guestIdentity"]={"abi":abi if abi=="x86_64" else "other",
                    "kernel":kernel if kernel=="x86_64" else "other",
                    "api":35 if api=="35" else None,"bootRuntimeMatches":banner==version}
                need(abi=="x86_64" and kernel=="x86_64" and api=="35" and banner==version,
                     "guest_abi_runtime_mismatch")
                stage="install_synthetic_checkpoint_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                rows=report["phases"]
                pids=[]
                for i,phase in enumerate(PHASES):
                    stage="checkpoint_"+phase+"_before_process"
                    row={"phase":phase,"before":None,"application":None,"instrumentationCode":None,"after":None}
                    rows.append(row)
                    row["before"]=wait_absence(serial,pids)
                    need(absence_pass(row["before"]),"prior_process_absence_unverified")
                    stage="checkpoint_"+phase+"_instrumentation"
                    result=w.adb(serial,"shell","am","instrument","-w","-r","-e","phase",phase,COMPONENT,
                                 timeout=40,check=False)
                    need(result.returncode==0,"instrumentation_transport_failed")
                    app,code=parse_result(result.stdout)
                    row["application"]=app;row["instrumentationCode"]=code
                    report["appResultObserved"]=True
                    need(app["phase"]==phase and app["appUidVerified"] and app["processNameVerified"],
                         "instrumentation_identity_mismatch")
                    need(app["pid"] not in pids and all(app["uid"]==x["application"]["uid"] for x in rows[:-1]),
                         "process_identity_not_distinct")
                    pids.append(app["pid"])
                    stage="checkpoint_"+phase+"_after_process"
                    row["after"]=wait_absence(serial,pids)
                    need(absence_pass(row["after"]),"completed_process_absence_unverified")
                    stage="checkpoint_"+phase+"_oracle"
                    need(phase_pass(row,rows[:-1]),"checkpoint_phase_oracle_failed")
                    report["completedPhases"]=i+1
                    if phase=="seed":report["seedCommitVerified"]=True
                    if phase=="rollback":report["explicitRollbackVerified"]=True
                    if phase=="replace":
                        report["rollbackPersistedAcrossProcessVerified"]=True
                        report["replacementCommitVerified"]=True
                    if phase=="verify":report["replacementPersistedAcrossProcessVerified"]=True
                need(full_pass(rows),"checkpoint_lifecycle_oracle_failed")
                report["distinctProcessLifetimesVerified"]=True
                report["checkpointLifecycleVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="private_atomic_checkpoint_and_explicit_rollback_across_four_processes_verified"
                rc=0
            finally:
                if proc is not None:
                    w.stop_pair({"a":proc})
    except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError,KeyError,TypeError) as e:
        report["failureStage"]=stage
        report["outcome"]=str(e) if isinstance(e,w.Blocked) else type(e).__name__
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(report,indent=2)+"\n"
        path.write_text(data)
        print(data,end="")
    return rc

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        print(json.dumps(sdk_gate.self_test()))
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(probe(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: checkpoint_probe.py REPORT.json | --self-test")
