#!/usr/bin/env python3
"""Owned APK asset compression and bounded descriptor streams."""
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
COMPONENT="org.blacklab.assetprobe/.AssetProbe"
FLAGS=("identityVerified","compressedFdRejected","descriptorVerified","fullEof","tailEof","tailBounded","independentStreams")
FIELDS=set(FLAGS)|{"outcome","compressedError","closes","fdOpens","trace","reads"}
TRACE=["identity","stored_stream","stored_stream_eof","stored_stream_closed","deflated_stream","deflated_stream_eof",
       "deflated_stream_closed","compressed_fd_rejected","stored_fd_open","stored_fd_full","stored_fd_eof","stored_fd_closed",
       "two_fd_open","independent_skips","tail","tail_eof","middle","middle_next","independent_positions_verified","two_fd_closed"]
READS=[("stored_stream",1,0,4096),("deflated_stream",2,0,4096),("stored_fd_full",1,0,4096),
       ("tail",1,3584,512),("middle",1,137,257),("middle_next",1,394,257)]
READ_FIELDS={"label","generation","offset","length","matches","otherBytes","sha256"}
def expected_bytes(g,offset=0,length=4096):
    return bytes((g*67+(i%257)*19+(i//257)*13)&255 for i in range(offset,offset+length))
def expected_digest(g,offset=0,length=4096):
    return hashlib.sha256(expected_bytes(g,offset,length)).hexdigest()
def asset_inventory(apk):
    names=("assets/blacklab/stored.bin","assets/blacklab/deflated.bin")
    with zipfile.ZipFile(apk) as z:
        need(all(z.namelist().count(name)==1 for name in names),"asset_entry_inventory")
        rows=[]
        for g,name,method in zip((1,2),names,(zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED)):
            info=z.getinfo(name);data=z.read(name)
            need(info.compress_type==method and info.file_size==4096 and data==expected_bytes(g),"asset_entry_content")
            rows.append({"generation":g,"method":method,"size":info.file_size,"sha256":hashlib.sha256(data).hexdigest()})
        return rows
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and r["compressedError"] in ("none","FileNotFoundException","IOException")
         and n.integer(r["closes"],0,5) and n.integer(r["fdOpens"],0,3),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=len(TRACE) and all(type(v) is str and v in TRACE for v in tr),"trace_shape")
    rows=r["reads"];need(type(rows) is list and len(rows)<=6,"read_inventory")
    for row in rows:
        need(type(row) is dict and set(row)==READ_FIELDS
            and all(n.integer(row[k],0,4096) for k in ("generation","offset","length","matches","otherBytes"))
            and type(row["label"]) is str and type(row["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",row["sha256"]),"read_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
        and r["compressedError"] in ("FileNotFoundException","IOException") and r["closes"]==5 and r["fdOpens"]==3
        and r["trace"]==TRACE and len(r["reads"])==6):return False
    for row,(label,g,offset,length) in zip(r["reads"],READS):
        if not (row["label"]==label and row["generation"]==g and row["offset"]==offset and row["length"]==row["matches"]==length
                and row["otherBytes"]==0 and row["sha256"]==expected_digest(g,offset,length)):return False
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
    good={**{k:True for k in FLAGS},"outcome":"pass","compressedError":"FileNotFoundException","closes":5,"fdOpens":3,
          "trace":TRACE.copy(),"reads":[dict(label=l,generation=g,offset=o,length=s,matches=s,otherBytes=0,
             sha256=expected_digest(g,o,s)) for l,g,o,s in READS]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    alt=deepcopy(good);alt["compressedError"]="IOException";assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k,v in [("compressedError","none"),("closes",4),("fdOpens",2),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i in range(len(TRACE)):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(6):
        for k,v in [("label","wrong"),("generation",0),("offset",good["reads"][i]["offset"]+1),
                    ("length",1),("matches",0),("otherBytes",1),("sha256","0"*64)]:
            x=deepcopy(good);x["reads"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["reads"].pop();cases.append(x)
    x=deepcopy(good);x["reads"].reverse();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"closes": 5','"closes": 5, "closes": 5')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=TRACE[:7],reads=good["reads"][:2],
        closes=2,fdOpens=0,compressedFdRejected=False,descriptorVerified=False,fullEof=False,tailEof=False,
        tailBounded=False,independentStreams=False,compressedError="none")
    assert not full_pass(*parse_result(output(partial,0)))
    with tempfile.TemporaryDirectory() as tmp:
        apk=Path(tmp)/"fixture.zip"
        for mode in ("good","wrong_method","wrong_bytes","missing"):
            with zipfile.ZipFile(apk,"w") as z:
                z.writestr("assets/blacklab/stored.bin",expected_bytes(1),compress_type=zipfile.ZIP_STORED)
                if mode!="missing":
                    z.writestr("assets/blacklab/deflated.bin",expected_bytes(1 if mode=="wrong_bytes" else 2),
                               compress_type=zipfile.ZIP_STORED if mode=="wrong_method" else zipfile.ZIP_DEFLATED)
            if mode=="good":assert len(asset_inventory(apk))==2
            else:
                try:asset_inventory(apk)
                except w.Blocked:rejected+=1
                else:raise AssertionError("wrong asset inventory accepted")
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "signedPackageAssetInventoryRequired":True,"compressedFdRejectionRequired":True,"boundedTailEofRequired":True,
        "independentPositionsRequired":True,"independentDigestsRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"AssetProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.writestr("assets/blacklab/stored.bin",expected_bytes(1),compress_type=zipfile.ZIP_STORED)
        z.writestr("assets/blacklab/deflated.bin",expected_bytes(2),compress_type=zipfile.ZIP_DEFLATED)
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Asset Streams"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_asset_stream",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "signedAssetInventoryVerified":False,"assetStreamingVerified":False,"boundedDescriptorVerified":False,
            "independentDescriptorPositionsVerified":False,"nativeAssetManagerVerified":False,"assetPerformanceVerified":False,
            "rawAssetBytesRetained":False,"gameAssetsTested":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-asset-") as tmp:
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
            stage="synthetic_asset_build"
            apk=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="signed_asset_inventory"
            report["signedAssetInventory"]=asset_inventory(apk); report["signedAssetInventoryVerified"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_memory",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_memory","-port",serial.split("-")[1],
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
                stage="install_synthetic_asset_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="asset_stream_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"asset_stream_oracle_failed")
                report["assetStreamingVerified"]=True
                report["boundedDescriptorVerified"]=True
                report["independentDescriptorPositionsVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="apk_asset_stream_compression_and_bounded_descriptor_verified"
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
        raise SystemExit("usage: asset_probe.py REPORT.json | --self-test")
