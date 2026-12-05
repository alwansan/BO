#!/usr/bin/env python3
"""Own-app AudioTrack lifecycle and independent private host-sink connection evidence."""
import concurrent.futures
from contextlib import ExitStack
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
import pulse_gate
n=prior.n
w=prior.w
sdk_gate=prior.sdk_gate
need=prior.need
COMPONENT="org.blacklab.audioprobe/.AudioProbe"
FLAGS=("appUidVerified","process64Bit","ownedForeground","speakerListed","trackConfigured",
       "pcmWriteVerified","initialPlaying","initialRouteVerified","pausedState","pauseStable",
       "resumedPlaying","resumedRouteVerified","sameSpeakerRoute","stoppedState","stopHeadReset",
       "releaseReturned","releasedUninitialized")
HEADS=("initialHead","pauseHead1","pauseHead2","pauseHead3","resumedHead","stopHead")
FIELDS=set(FLAGS)|set(HEADS)|{"boundary","outcome","primaryAbi","kernelArch","sampleRate",
       "requestedFrames","channels","pcmBits","writeSamples","bufferFrames"}
BOUNDARIES=set("identity foreground route_admission track_create pcm_write initial_play pause resume stop release complete".split())
OUTCOMES=set("identity_rejected foreground_unverified speaker_unverified track_unverified write_unverified play_progress_unverified pause_unverified resume_progress_unverified stop_unverified release_unverified runtime_error pass".split())
FRAMES=576000
MIN_ADVANCE=4800

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other")
         and all(type(r[k]) is int for k in ("sampleRate","requestedFrames","channels","pcmBits"))
         and [r[k] for k in ("sampleRate","requestedFrames","channels","pcmBits")]==[48000,FRAMES,1,16]
         and all(n.integer(r[k],-1,0xffffffff) for k in HEADS)
         and n.integer(r["writeSamples"],-100,FRAMES) and n.integer(r["bufferFrames"],-1,FRAMES*4),"app_bounds")
    need(not r["ownedForeground"] or (r["appUidVerified"] and r["process64Bit"]
         and r["primaryAbi"]==r["kernelArch"]=="x86_64"),"app_identity")
    need(not r["trackConfigured"] or (r["ownedForeground"] and r["speakerListed"] and r["bufferFrames"]>=FRAMES),"track_configuration")
    need(not r["pcmWriteVerified"] or (r["trackConfigured"] and r["writeSamples"]==FRAMES),"write_summary")
    need(not r["initialPlaying"] or r["pcmWriteVerified"],"play_without_write")
    need(not r["initialRouteVerified"] or (r["initialPlaying"] and r["speakerListed"]),"initial_route")
    need(not r["pausedState"] or (r["initialPlaying"] and r["initialRouteVerified"] and MIN_ADVANCE<=r["initialHead"]<FRAMES),"pause_without_progress")
    need(not r["pauseStable"] or (r["pausedState"] and r["initialHead"]<=r["pauseHead1"]==r["pauseHead2"]==r["pauseHead3"]<FRAMES),"pause_head")
    need(not r["resumedPlaying"] or r["pauseStable"],"resume_without_pause")
    need(not r["resumedRouteVerified"] or r["resumedPlaying"],"resume_route")
    need(not r["sameSpeakerRoute"] or (r["resumedRouteVerified"] and r["initialRouteVerified"]
         and r["pauseHead3"]+MIN_ADVANCE<=r["resumedHead"]<FRAMES),"resume_progress")
    need(not r["stoppedState"] or r["sameSpeakerRoute"],"stop_without_resume")
    need(not r["stopHeadReset"] or (r["stoppedState"] and r["stopHead"]==0),"stop_head")
    need(not r["releasedUninitialized"] or r["releaseReturned"],"release_state")
    return r

def full_pass(r,code):
    return code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code

def self_test():
    good={**{k:True for k in FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64",
          "kernelArch":"x86_64","sampleRate":48000,"requestedFrames":FRAMES,"channels":1,"pcmBits":16,
          "writeSamples":FRAMES,"bufferFrames":FRAMES,"initialHead":6000,"pauseHead1":8000,
          "pauseHead2":8000,"pauseHead3":8000,"resumedHead":14000,"stopHead":0}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code)
    cases=[dict(good,**{k:False}) for k in FLAGS]
    cases.extend(dict(good,**x) for x in ({"sampleRate":44100},{"primaryAbi":"arm64-v8a"},
        {"writeSamples":FRAMES-1},{"bufferFrames":FRAMES-1},{"initialHead":1},{"pauseHead1":5999},
        {"pauseHead2":8001},{"pauseHead3":9000},{"resumedHead":8000},{"resumedHead":FRAMES},
        {"stopHead":1},{"boundary":"resume"}))
    rejected=0
    for changed in cases:
        try:r,code=parse_result(output(changed))
        except w.Blocked:rejected+=1
        else:
            assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)+output(good),
                output(good).replace('"stopHead": 0','"stopHead": 0, "stopHead": 0')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed result accepted")
    host={k:True for k in ("backendHelpOutputAdmitted","backendHelpInputDisabledAdmitted","privateServerReady",
        "singleNullSinkVerified","emptyPlaybackBeforeBoot","sourceOutputsAbsentAtObservations",
        "ownedStreamsOnlyAtObservations","uncorkedOwnedSinkInputObserved")}
    host.update(observations=2,maxOwnedSinkInputs=1)
    assert pulse_gate.connection_pass(host)
    for key in tuple(host):
        assert not pulse_gate.connection_pass(dict(host,**{key:0}));rejected+=1
    partial=dict(good,boundary="pause",outcome="pause_unverified",pauseHead2=8001,pauseStable=False,
                 resumedPlaying=False,resumedRouteVerified=False,sameSpeakerRoute=False,resumedHead=-1,
                 stoppedState=False,stopHeadReset=False,stopHead=-1)
    r,code=parse_result(output(partial,0));assert r["pcmWriteVerified"] and not full_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "writeWithoutProgressNotPromoted":True,"guestWithoutHostConnectionNotPromoted":True,
        "pauseWithoutResumeNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"AudioActivity.java",HERE/"AudioProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Audio"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_audiotrack_lifecycle",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "pcmWriteVerified":False,"initialPlaybackProgressVerified":False,"pauseStableVerified":False,
            "resumedPlaybackProgressVerified":False,"stopResetVerified":False,"trackReleaseVerified":False,
            "hostOutputConnectionVerified":False,"audioTrackLifecycleVerified":False,
            "physicalAudioVerified":False,"waveformCaptureVerified":False,"audioSamplesRetained":False,
            "microphoneUsed":False,"gameAudioPlayed":False,"hostAudio":{},
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-audio-") as tmp, ExitStack() as stack:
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
            stage="host_audio_admission"
            try:
                audio_env,sink=stack.enter_context(pulse_gate.environment(root,report["hostAudio"]))
            except RuntimeError as e:
                raise w.Blocked(str(e)) from None
            stage="public_sdk_inventory"
            report["publicSdkInventory"]={}
            need(sdk_gate.prepare(sdk,report["publicSdkInventory"]),"sdk_inventory_admission_failed")
            stage="synthetic_audio_build"
            apk=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(audio_env,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_audio",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_audio","-port",serial.split("-")[1],
                      "-accel","on","-no-window","-gpu","swiftshader_indirect","-no-snapshot",
                      "-wipe-data","-audio-out","pa","-audio-in","none","-no-boot-anim","-cores","2","-memory","2048"]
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
                stage="install_synthetic_audio_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="audio_lifecycle_instrumentation"
                # Observe the private host sink while the one owned guest test
                # executes. No sample capture; no claim that a sink input is
                # specific to the generated PCM rather than guest audio mixing.
                host=report["hostAudio"]
                with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
                    future=pool.submit(w.adb,serial,"shell","am","instrument","-w","-r",COMPONENT,
                                       timeout=100,check=False)
                    for _ in range(80):
                        if future.done():break
                        try:pulse_gate.inspect(audio_env,sink,proc.pid,host)
                        except RuntimeError as e:raise w.Blocked(str(e)) from None
                        time.sleep(.25)
                    result=future.result()
                report["hostOutputConnectionVerified"]=pulse_gate.connection_pass(host)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["pcmWriteVerified"]=app["pcmWriteVerified"]
                report["initialPlaybackProgressVerified"]=(app["initialPlaying"] and app["initialRouteVerified"]
                    and MIN_ADVANCE<=app["initialHead"]<FRAMES)
                report["pauseStableVerified"]=app["pauseStable"]
                report["resumedPlaybackProgressVerified"]=app["sameSpeakerRoute"]
                report["stopResetVerified"]=app["stopHeadReset"]
                report["trackReleaseVerified"]=app["releaseReturned"] and app["releasedUninitialized"]
                need(full_pass(app,code),"audio_lifecycle_oracle_failed")
                need(report["hostOutputConnectionVerified"],"host_output_connection_unverified")
                report["audioTrackLifecycleVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="owned_app_audiotrack_lifecycle_and_host_null_sink_connection_verified"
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
        raise SystemExit("usage: audio_probe.py REPORT.json | --self-test")
