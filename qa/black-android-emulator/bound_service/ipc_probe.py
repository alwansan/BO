#!/usr/bin/env python3
"""Actual same-UID cross-process Messenger replies, retired connection and fresh owner."""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import secrets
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
PACKAGE="org.blacklab.ipcprobe"
COMPONENT=PACKAGE+"/.IpcProbe"
TRACE=["bind_keeper_returned","connected_keeper","bind_a_returned","connected_a","activate_a","send_a_value",
       "reply_a_value","send_a_hold","reply_a_held_ack","retire_a","unbind_a_returned","bind_b_returned","connected_b",
       "activate_b","send_b_value","reply_b_value","send_b_release","reply_a_late","send_b_confirm","reply_b_confirm_ack",
       "retire_b","unbind_b_returned","unbind_keeper_returned"]
STAGES=("identity","keeper","first_bind","first_reply","deferred_ack","retire_first","second_bind","second_reply","late_reply","confirm_reply","complete")
FIELDS={"boundary","outcome","clientIdentityVerified","clientUid","clientPid","servicePid","connectedCount",
        "unbindCount","sendCount","unexpected","connectionFailures","staleRejected","cleanupVerified","activeGeneration",
        "finalState","trace","replies"}
REPLY_FIELDS={"kind","endpointGeneration","generation","nonce","ordinal","sequence","value","senderUid","serviceUid",
              "servicePid","clientPidEcho","serviceIdentityVerified","serviceVerifiedRequestUid","sameServiceInstance",
              "activeGeneration","ownerUnbound","before","decision","after"}
STATE_FIELDS={"generation","nonce","value","acceptedCount"}
PLAN=[(11,1,1011,1,1,111,1,False,"accept"),(12,1,1012,2,2,0,1,False,"ack"),
      (11,2,2021,3,3,222,2,False,"accept"),(13,1,1012,2,4,999,2,True,"reject_retired"),
      (14,2,2023,5,5,0,2,False,"ack")]
def state(g=0,nonce=0,value=0,count=0):
    return {"generation":g,"nonce":nonce,"value":value,"acceptedCount":count}
STATES=[state(),state(1,1011,111,1),state(1,1011,111,1),state(2,2021,222,2),
        state(2,2021,222,2),state(2,2021,222,2)]
def state_check(s):
    need(type(s) is dict and set(s)==STATE_FIELDS and all(type(v) is int for v in s.values()),"state_shape")
    need(s in STATES,"state_value")
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in ("clientIdentityVerified","cleanupVerified")),"app_shape")
    need(r["boundary"] in STAGES and r["outcome"] in ("pass","runtime_error","cleanup_unverified","identity_rejected",
         *(x+"_unverified" for x in STAGES[1:-1])),"app_category")
    need(n.integer(r["clientUid"],0,2147483647) and n.integer(r["clientPid"],0,2147483647)
         and n.integer(r["servicePid"],0,2147483647) and n.integer(r["activeGeneration"],0,2),"process_fields")
    need(all(n.integer(r[k],0,32) for k in ("connectedCount","unbindCount","sendCount","unexpected","connectionFailures","staleRejected"))
         and r["connectedCount"]<=3 and r["unbindCount"]<=3 and r["sendCount"]<=5 and r["staleRejected"]<=1,"bounded_counts")
    need(not r["clientIdentityVerified"] or r["clientUid"]>=10000 and r["clientPid"]>0,"client_identity")
    trace=r["trace"];replies=r["replies"]
    need(type(trace) is list and len(trace)<=32 and all(type(x) is str and x in TRACE for x in trace)
         and len(set(trace))==len(trace),"trace_inventory")
    # Partial failure cleanup can skip remaining expected work; do not claim success.
    need(type(replies) is list and len(replies)<=5,"reply_inventory")
    need(not replies or r["clientIdentityVerified"] and r["servicePid"]>0 and r["servicePid"]!=r["clientPid"],"remote_identity")
    for i,q in enumerate(replies):
        kind,g,nonce,ordinal,seq,value,active,unbound,decision=PLAN[i]
        need(type(q) is dict and set(q)==REPLY_FIELDS and all(type(q[k]) is int for k in
            ("kind","endpointGeneration","generation","nonce","ordinal","sequence","value","senderUid","serviceUid",
             "servicePid","clientPidEcho","activeGeneration")),"reply_shape")
        need([q[k] for k in ("kind","endpointGeneration","generation","nonce","ordinal","sequence","value","activeGeneration")]
             ==[kind,g,g,nonce,ordinal,seq,value,active] and q["ownerUnbound"] is unbound and q["decision"]==decision,
             "reply_owner_or_order")
        need(q["senderUid"]==q["serviceUid"]==r["clientUid"] and q["servicePid"]==r["servicePid"]
             and q["clientPidEcho"]==r["clientPid"] and all(q[k] is True for k in
             ("serviceIdentityVerified","serviceVerifiedRequestUid","sameServiceInstance")),"reply_process_identity")
        state_check(q["before"]);state_check(q["after"])
        need(q["before"]==STATES[i] and q["after"]==STATES[i+1],"reply_state_transition")
        need(TRACE[[6,8,15,17,19][i]] in trace,"reply_without_trace")
    state_check(r["finalState"])
    need(r["finalState"]==STATES[len(replies)] and r["staleRejected"]==int(len(replies)>=4),"state_summary")
    need(not r["cleanupVerified"] or r["activeGeneration"]==0 and r["unbindCount"]==3
         and r["unexpected"]==r["connectionFailures"]==0,"cleanup_summary")
    return r
def through(r,k):
    return (r["clientIdentityVerified"] and len(r["replies"])>=k
            and r["trace"][:[0,7,9,16,18,20][k]]==TRACE[:[0,7,9,16,18,20][k]])
def app_pass(r,code):
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass" and through(r,5)
         and r["trace"]==TRACE and r["connectedCount"]==3 and r["unbindCount"]==3 and r["sendCount"]==5
         and r["cleanupVerified"] and r["unexpected"]==r["connectionFailures"]==0
         and r["activeGeneration"]==0 and r["staleRejected"]==1)
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=20000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def process_pair(result):
    need(result.returncode==0 and not result.stderr.strip(),"process_inventory_failed")
    rows=result.stdout.splitlines()
    need(2<=len(rows)<=4096 and rows[0].split()==["PID","NAME"],"process_inventory_header")
    names={PACKAGE:[],PACKAGE+":worker":[]};seen=set()
    for line in rows[1:]:
        if not line.strip():continue
        fields=line.strip().split(None,1)
        need(len(fields)==2 and re.fullmatch(r"[1-9]\d*",fields[0]),"process_inventory_row")
        pid=int(fields[0]);need(pid not in seen,"process_inventory_duplicate");seen.add(pid)
        if fields[1] in names:names[fields[1]].append(pid)
    need(all(len(x)<=1 for x in names.values()),"ambiguous_owned_process")
    if all(names.values()):
        return [names[PACKAGE][0],names[PACKAGE+":worker"][0]]
    return None
def host_pass(h,r):
    return (type(h) is dict and set(h)=={"samples","pairSamples","observedPairs","inventoryValid"}
         and h["inventoryValid"] is True and n.integer(h["samples"],2,240)
         and n.integer(h["pairSamples"],2,h["samples"]) and h["observedPairs"]==[[r["clientPid"],r["servicePid"]]]
         and r["clientPid"]!=r["servicePid"])
def observe_instrumentation(serial,h):
    h.update(samples=0,pairSamples=0,observedPairs=[],inventoryValid=True)
    with ThreadPoolExecutor(max_workers=1) as pool:
        future=pool.submit(w.adb,serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
        for _ in range(240):
            if future.done():break
            try:
                q=process_pair(w.adb(serial,"shell","ps","-A","-o","PID,NAME",timeout=5,check=False))
                h["samples"]+=1
                if q is not None:
                    h["pairSamples"]+=1
                    if q not in h["observedPairs"]:
                        need(len(h["observedPairs"])<4,"too_many_owned_process_pairs")
                        h["observedPairs"].append(q)
            except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError):
                h["inventoryValid"]=False;break
            time.sleep(.2)
        return future.result(timeout=155)
def self_test():
    from copy import deepcopy
    from types import SimpleNamespace
    rows=[]
    for i,(kind,g,nonce,ordinal,seq,value,active,unbound,decision) in enumerate(PLAN):
        rows.append({"kind":kind,"endpointGeneration":g,"generation":g,"nonce":nonce,"ordinal":ordinal,"sequence":seq,"value":value,
             "senderUid":10123,"serviceUid":10123,"servicePid":2002,"clientPidEcho":2001,"serviceIdentityVerified":True,
             "serviceVerifiedRequestUid":True,"sameServiceInstance":True,"activeGeneration":active,"ownerUnbound":unbound,
             "before":STATES[i],"decision":decision,"after":STATES[i+1]})
    good={"boundary":"complete","outcome":"pass","clientIdentityVerified":True,"clientUid":10123,"clientPid":2001,
          "servicePid":2002,"connectedCount":3,"unbindCount":3,"sendCount":5,"unexpected":0,"connectionFailures":0,
          "staleRejected":1,"cleanupVerified":True,"activeGeneration":0,"finalState":STATES[5],"trace":TRACE,"replies":rows}
    host={"samples":10,"pairSamples":5,"observedPairs":[[2001,2002]],"inventoryValid":True}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert app_pass(r,code) and host_pass(host,r)
    cases=[]
    for k,v in [("clientIdentityVerified",False),("clientUid",1000),("servicePid",2001),("connectedCount",2),
                ("unbindCount",2),("sendCount",4),("unexpected",1),("connectionFailures",1),("staleRejected",0),
                ("cleanupVerified",False),("activeGeneration",1),("finalState",STATES[1]),("boundary","late_reply")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i,k,v in [(0,"senderUid",10124),(0,"serviceUid",10124),(1,"clientPidEcho",2002),
                  (1,"serviceIdentityVerified",False),(2,"sameServiceInstance",False),(2,"serviceVerifiedRequestUid",False),
                  (2,"sequence",4),(2,"nonce",1011),(3,"kind",11),(3,"endpointGeneration",2),(3,"ownerUnbound",False),
                  (3,"activeGeneration",1),(3,"decision","accept"),(3,"after",STATES[1]),(3,"before",STATES[1]),
                  (4,"ordinal",4),(4,"nonce",2022),(4,"generation",1)]:
        x=deepcopy(good);x["replies"][i][k]=v;cases.append(x)
    for event in ("connected_a","unbind_a_returned","connected_b","reply_a_late","send_b_confirm","unbind_keeper_returned"):
        x=deepcopy(good);x["trace"].remove(event);cases.append(x)
    x=deepcopy(good);x["trace"][10],x["trace"][11]=x["trace"][11],x["trace"][10];cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not app_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"activeGeneration": 0','"activeGeneration": 0, "activeGeneration": 0')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    for k,v in [("inventoryValid",False),("pairSamples",1),("samples",1),("observedPairs",[[2001,2001]]),
                ("observedPairs",[[2001,2002],[2001,2003]])]:
        x=deepcopy(host);x[k]=v;assert not host_pass(x,good);rejected+=1
    def command(stdout,code=0,stderr=""):return SimpleNamespace(stdout=stdout,returncode=code,stderr=stderr)
    valid="PID NAME\n1 init\n2001 "+PACKAGE+"\n2002 "+PACKAGE+":worker\n"
    assert process_pair(command(valid))==[2001,2002]
    assert process_pair(command("PID NAME\n1 init\n")) is None
    for bad in (command(valid,1),command("USER PID NAME\nroot 1 init\n"),
                command(valid+"2001 other\n"),command(valid+"2003 "+PACKAGE+"\n")):
        try:process_pair(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("bad inventory accepted")
    partial=deepcopy(good);partial.update(boundary="late_reply",outcome="late_reply_unverified",
        trace=TRACE[:17]+TRACE[20:],replies=rows[:3],staleRejected=0,cleanupVerified=False,finalState=STATES[3])
    r,code=parse_result(output(partial,0));assert through(r,3) and not app_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "bindReturnWithoutCallbackRejected":True,"unboundWithoutObservedStaleReplyNotPromoted":True,
        "sameUidDistinctProcessEvidenceRequired":True,"staleReplyMutationRejected":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"PrivateService.java",HERE/"IpcProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic IPC"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_bound_service_retirement",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "initialReplyVerified":False,"deferredAckVerified":False,"freshBindingReplyVerified":False,
            "retiredReplyRejectedVerified":False,"allBindingsReleasedVerified":False,"hostProcessPairVerified":False,
            "boundServiceRetirementVerified":False,"binderDeathVerified":False,"serviceRestartVerified":False,
            "serviceProcessExitVerified":False,"externalServiceContacted":False,"gameIpcTested":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-ipc-") as tmp:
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
            stage="synthetic_ipc_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_ipc",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_ipc","-port",serial.split("-")[1],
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
                stage="install_synthetic_ipc_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="bound_service_instrumentation"
                report["hostProcesses"]={}
                result=observe_instrumentation(serial,report["hostProcesses"])
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["initialReplyVerified"]=through(app,1)
                report["deferredAckVerified"]=through(app,2)
                report["freshBindingReplyVerified"]=through(app,3)
                report["retiredReplyRejectedVerified"]=through(app,4) and app["staleRejected"]==1
                report["allBindingsReleasedVerified"]=app["cleanupVerified"] and app["unbindCount"]==3
                report["hostProcessPairVerified"]=host_pass(report["hostProcesses"],app)
                need(app_pass(app,code),"ipc_retirement_app_oracle_failed")
                need(report["hostProcessPairVerified"],"ipc_host_process_pair_unverified")
                report["boundServiceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="same_uid_cross_process_messenger_retired_binding_reply_rejected_verified"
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
        raise SystemExit("usage: ipc_probe.py REPORT.json | --self-test")
