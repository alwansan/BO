#!/usr/bin/env python3
"""Owned loopback TCP complete/truncated/fresh connection framing."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile
import zipfile
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"surface_lifecycle"))
import surface_probe as prior
n=prior.n
w=prior.w
sdk_gate=prior.sdk_gate
need=prior.need
COMPONENT="org.blacklab.streamprobe/.StreamProbe"
FLAGS=("identityVerified","internetPermission","listenerLoopbackVerified","listenerClosed","workerTerminated")
FIELDS=set(FLAGS)|{"outcome","connections","finalGeneration","acceptedCount"}
ROW_FLAGS=("serverEndpointVerified","headerVerified","serverEof","requestPrefixVerified","accepted",
    "serverOutputShutdown","serverClosed","clientEndpointVerified","clientOutputShutdown","clientEof","clientResponseVerified","clientClosed")
ROW_COUNTS=("generation","beforeGeneration","beforeAccepted","serverReadBytes","afterGeneration","afterAccepted",
    "serverResponseBytes","clientWriteBytes","clientWriteCalls","clientReadBytes")
DIGESTS=("serverRequestSha256","serverResponseSha256","clientRequestSha256","clientResponseSha256")
ROW_FIELDS=set(ROW_FLAGS+ROW_COUNTS+DIGESTS)
def expected_digest(gen,kind,length):
    return hashlib.sha256(bytes((gen*37+i*11+kind*79)&255 for i in range(length))).hexdigest()
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and n.integer(r["finalGeneration"],-1,3)
         and n.integer(r["acceptedCount"],-1,3),"app_category")
    rows=r["connections"]
    need(type(rows) is list and len(rows)<=3,"connection_inventory")
    for row in rows:
        need(type(row) is dict and set(row)==ROW_FIELDS and all(type(row[k]) is bool for k in ROW_FLAGS)
            and all(n.integer(row[k],0,64) for k in ROW_COUNTS)
            and all(type(row[k]) is str and re.fullmatch(r"[0-9a-f]{64}",row[k]) for k in DIGESTS),"connection_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
            and r["finalGeneration"]==3 and r["acceptedCount"]==2 and len(r["connections"])==3):return False
    for gen,row in enumerate(r["connections"],1):
        complete=gen!=2
        sent=64 if complete else 23
        received=64 if complete else 0
        before_gen=0 if gen==1 else 1
        before_count=0 if gen==1 else 1
        after_gen=gen if complete else 1
        after_count=before_count+int(complete)
        if not (all(row[k] is (complete if k=="accepted" else True) for k in ROW_FLAGS)
            and [row[k] for k in ROW_COUNTS]==[gen,before_gen,before_count,sent,after_gen,after_count,received,sent,3 if complete else 2,received]
            and row["serverRequestSha256"]==row["clientRequestSha256"]==expected_digest(gen,0,sent)
            and row["serverResponseSha256"]==row["clientResponseSha256"]==expected_digest(gen,1,received)):return False
    return True
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={**{k:True for k in FLAGS},"outcome":"pass","finalGeneration":3,"acceptedCount":2,"connections":[]}
    for gen,counts in enumerate(([1,0,0,64,1,1,64,64,3,64],[2,1,1,23,1,1,0,23,2,0],
                                [3,1,1,64,3,2,64,64,3,64]),1):
        request=expected_digest(gen,0,counts[3]);response=expected_digest(gen,1,counts[6])
        good["connections"].append({**{k:gen!=2 if k=="accepted" else True for k in ROW_FLAGS},
            **dict(zip(ROW_COUNTS,counts)),**dict(zip(DIGESTS,[request,response,request,response]))})
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code)
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k,v in [("finalGeneration",2),("acceptedCount",3),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i in range(3):
        for k in ROW_FLAGS:
            x=deepcopy(good);x["connections"][i][k]=not x["connections"][i][k];cases.append(x)
        for k in ROW_COUNTS:
            x=deepcopy(good);x["connections"][i][k]=(x["connections"][i][k]+1)%65;cases.append(x)
        for k in DIGESTS:
            x=deepcopy(good);x["connections"][i][k]="0"*64;cases.append(x)
    x=deepcopy(good);x["connections"].pop();cases.append(x)
    x=deepcopy(good);x["connections"].reverse();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"acceptedCount": 2','"acceptedCount": 2, "acceptedCount": 2')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",connections=good["connections"][:2],finalGeneration=1,acceptedCount=1)
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "exactShortEofRequired":True,"truncatedStateUnchangedRequired":True,"freshConnectionRequired":True,
        "independentDigestsRequired":True,"loopbackAndHalfCloseRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"StreamProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic TCP Stream"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_loopback_tcp_stream",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "loopbackTcpFramingVerified":False,"truncatedRequestRejected":False,"freshConnectionVerified":False,
            "wlanVerified":False,"crossDeviceVerified":False,"tlsVerified":False,"gameProtocolTested":False,
            "rawPayloadRetained":False,"socketAddressesRetained":False,"packetBoundariesMeasured":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-stream-") as tmp:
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
            stage="synthetic_stream_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_stream",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_stream","-port",serial.split("-")[1],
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
                stage="install_synthetic_stream_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="tcp_stream_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"tcp_stream_framing_oracle_failed")
                report["loopbackTcpFramingVerified"]=True
                report["truncatedRequestRejected"]=True
                report["freshConnectionVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="loopback_tcp_short_eof_rejected_fresh_connection_verified"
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
        raise SystemExit("usage: stream_probe.py REPORT.json | --self-test")
