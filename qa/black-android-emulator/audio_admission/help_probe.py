#!/usr/bin/env python3
"""Metadata-only audio CLI capability observation; no AVD, audio server or app."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"network"))
import direct_wlan as w

# Public documented help commands only. No -avd/@AVD, QEMU device creation,
# SDK image provisioning, audio backend selection, ADB, or app execution.
PROBES={
    "general":("-help",),
    "all":("-help-all",),
    "audio":("-help-audio",),
    "output":("-help-audio-out",),
    "input":("-help-audio-in",),
    "hardware":("-help-hw",),
    "qemu":("-qemu","-h"),
}
BACKENDS=("pa","pulseaudio","none","alsa","oss","sdl","pipewire","coreaudio","dsound","wav","jack","spice")

def classify(code,stdout,stderr):
    # Keep only allowlisted facts, not raw help, paths, identifiers or arbitrary
    # extracted words. Separate token/row recognition from exit success.
    body=stdout+"\n"+stderr
    options={key:bool(re.search(r"(?mi)^[ \t]*-"+re.escape(key)+r"(?=[ \t]|,|=|$)",body))
             for key in ("audio","audio-in","audio-out","no-audio","noaudio","audiodev","audio-help")}
    mentions={key:bool(re.search(r"\b"+re.escape(key)+r"\b",body,re.I))
              for key in ("QEMU_AUDIO_DRV","QEMU_AUDIO_OUT_DRV","QEMU_AUDIO_IN_DRV","hw.audioInput","hw.audioOutput")}
    rows=[t for t in BACKENDS if re.search(r"(?mi)^[ \t]*"+re.escape(t)+r"(?=[ \t]|:|,|$)",body)]
    # Horizontal whitespace only: a description must be on the token's own
    # line, not on another line or across the stdout/stderr separator.
    pa_description=bool(re.search(r"(?mi)^[ \t]*(?:pa|pulseaudio)[ \t:]+[^\r\n]*pulse",body))
    legacy_pa=bool(re.search(r"(?mi)^\s*pa\s+.*pulse",stdout+stderr))
    legacy_none=bool(re.search(r"(?m)^\s*none(?:\s|$)",stdout+stderr))
    unknown=bool(re.search(r"(?i)\b(?:unknown|unrecognized|unsupported|invalid)\s+(?:(?:command.line|help)\s+)?(?:option|argument|parameter|topic)\b",body))
    needs_avd=bool(re.search(r"(?i)(?:no\s+avd\s+specified|no\s+avd\s+name|specify\s+(?:an?\s+)?avd|missing\s+avd|avd\s+name\s+is\s+missing)",body))
    loader_error=w.version_failure_category(body)=="missing_runtime_library"
    if loader_error:category="loader_error"
    elif unknown:category="unknown_option_or_topic"
    elif needs_avd:category="avd_required"
    elif code==0 and body.strip():category="help_returned"
    elif code==0:category="empty_success"
    else:category="other_nonzero"
    return {"exitCode":code,"category":category,"stdoutNonempty":bool(stdout.strip()),
            "stderrNonempty":bool(stderr.strip()),"optionRows":options,"knownBackendRows":rows,
            "pulseRowWithDescription":pa_description,"environmentOrHardwareMentions":mentions,
            "priorOutputRegexMatched":legacy_pa,"priorInputRegexMatched":legacy_none}

def observe(name,args,env,command=w.run):
    try:
        p=command(["emulator",*args],timeout=20,check=False,env=env)
        return classify(p.returncode,p.stdout,p.stderr)
    except subprocess.TimeoutExpired:
        return {"exitCode":None,"category":"timeout"}
    except OSError:
        return {"exitCode":None,"category":"process_error"}

def summarize(probes):
    o=probes["output"];i=probes["input"]
    def admitted(x,key):return x.get("exitCode")==0 and x.get(key) is True
    return {"priorOutputGateWouldPass":admitted(o,"priorOutputRegexMatched"),
            "priorInputGateWouldPass":admitted(i,"priorInputRegexMatched"),
            "legacyOutputTopicReturned":o.get("category")=="help_returned",
            "legacyInputTopicReturned":i.get("category")=="help_returned",
            "anyAudioOutOptionRow":any(x.get("optionRows",{}).get("audio-out") is True for x in probes.values()),
            "anyAudioInOptionRow":any(x.get("optionRows",{}).get("audio-in") is True for x in probes.values()),
            "qemuAudiodevOptionRow":probes["qemu"].get("optionRows",{}).get("audiodev") is True,
            "audioInputHardwareMention":any(x.get("environmentOrHardwareMentions",{}).get("hw.audioInput") is True for x in probes.values()),
            "audioOutputHardwareMention":any(x.get("environmentOrHardwareMentions",{}).get("hw.audioOutput") is True for x in probes.values()),
            "runtimeBackendSupportVerified":False,"safeInputDisabledVerified":False,
            "audioOutputConnectionVerified":False,"audioTrackTested":False}

def self_test():
    normal=classify(0,"  pa       PulseAudio output\n  none     No output","")
    assert normal["category"]=="help_returned" and normal["priorOutputRegexMatched"] and normal["priorInputRegexMatched"]
    alternate=classify(0,"  pulseaudio  PulseAudio\n  none: disabled","")
    assert alternate["pulseRowWithDescription"] and not alternate["priorOutputRegexMatched"] and not alternate["priorInputRegexMatched"]
    split=classify(0,"  pa"," PulseAudio")
    # Preserve the exact old stdout+stderr regex, including its boundary artifact.
    # The new row classifier separates streams with a newline.
    assert not split["pulseRowWithDescription"] and split["priorOutputRegexMatched"]
    assert not classify(0,"  pa\n  PulseAudio output","")["pulseRowWithDescription"]
    assert not classify(0,"  pa\r\n  PulseAudio output","")["pulseRowWithDescription"]
    assert classify(0,"  pa:\tPulseAudio output","")["pulseRowWithDescription"]
    prose=classify(0,"Use pa or none; QEMU_AUDIO_DRV selects a backend.","")
    assert prose["knownBackendRows"]==[] and not prose["priorOutputRegexMatched"] and prose["environmentOrHardwareMentions"]["QEMU_AUDIO_DRV"]
    unknown=classify(1,"","unknown option: -help-audio-out")
    assert unknown["category"]=="unknown_option_or_topic" and not unknown["optionRows"]["audio-out"]
    assert classify(1,"","No AVD specified")["category"]=="avd_required"
    assert classify(0,"","")["category"]=="empty_success"
    assert classify(1,"","unclassified failure")["category"]=="other_nonzero"
    assert classify(127,"","error while loading shared libraries: libpulse.so.0: cannot open shared object file")["category"]=="loader_error"
    opts=classify(0,"  -audio-out <backend>\n  -audio-in <backend>\n  -audiodev driver,id=id\n  hw.audioInput = yes\n  hw.audioOutput = yes","")
    assert all(opts["optionRows"][k] for k in ("audio-in","audio-out","audiodev"))
    assert opts["environmentOrHardwareMentions"]["hw.audioInput"] and opts["environmentOrHardwareMentions"]["hw.audioOutput"]
    probes={key:opts for key in PROBES}
    probes["output"]=dict(normal,exitCode=1);probes["input"]=normal
    result=summarize(probes)
    assert not result["priorOutputGateWouldPass"] and result["priorInputGateWouldPass"]
    assert result["qemuAudiodevOptionRow"] and not result["runtimeBackendSupportVerified"] and not result["safeInputDisabledVerified"]
    def timeout(*a,**kw):raise subprocess.TimeoutExpired("emulator",20)
    assert observe("output",PROBES["output"],{},timeout)=={"exitCode":None,"category":"timeout"}
    print(json.dumps({"helpClassifierSelfTestPassed":True,"fixturesChecked":15,
                      "helpNotPromotedToRuntimeSupport":True,"legacyRegexComparedSeparately":True,
                      "descriptionCannotCrossLineOrStream":True}))

def diagnostic(path):
    report={"schema":1,"evidenceKind":"emulator_audio_help_metadata_only",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "priorBlockedRun":47564659556,"priorHelpExitCodesKnown":False,
            "avdCreated":False,"guestBootAttempted":False,"androidImageInstalled":False,
            "audioServerStarted":False,"audioBackendSelected":False,"audioTrackTested":False,
            "gameApkBuilt":False,"gameApkInstalled":False,"gameAudioPlayed":False,"privateAssetsUsed":False,
            "microphoneUsed":False,"audioSamplesRetained":False,"rawHelpRetained":False,
            "nativeArm64Verified":False,"physicalAudioVerified":False,"sharedGameplayVerified":False,
            "externalProbeTargets":False,"diagnosticCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False},"probes":{}}
    stage="host_admission";rc=1
    try:
        if not w.hosted_repair_allowed():raise w.Blocked("exact_hosted_lab_branch_required")
        sdk=w.sdk_tools();repair=report["libpulseRepair"];version=None;diag={}
        stage="emulator_runtime"
        if w.installed_tools()["emulator"]:
            version=w.version(sdk,diag,repair);report["initialVersionDiagnostic"]=diag
        if version is None or version<w.MIN:
            stage="emulator_package_only"
            report["emulatorProvisionExitCode"]=w.stable_sdk_install(sdk,["emulator"],420).returncode
            if report["emulatorProvisionExitCode"]!=0:raise w.Blocked("emulator_provision_failed")
            stage="emulator_runtime";diag={};version=w.version(sdk,diag,repair)
        report["runtimeDiagnostic"]=diag
        report["emulatorVersion"]=".".join(map(str,version))
        report["sameReportedVersionAsBlockedRun"]=version==(37,3,10)
        if version<w.MIN or diag.get("versionExitCode")!=0 or diag.get("launcherElfMachine")!=62:
            raise w.Blocked("runtime_identity_gate")
        if diag["libpulseCheck"]["before"]["status"]!="resolved" and repair["verified"] is not True:
            raise w.Blocked("libpulse_dependency_not_verified")
        launcher=sdk/"emulator"/"emulator"
        report["launcherSha256"]=hashlib.sha256(launcher.read_bytes()).hexdigest()
        stage="help_metadata"
        # Empty AVD home and no AVD argument. Even the QEMU help probe is a
        # documented help invocation, not a guest launch.
        with tempfile.TemporaryDirectory(prefix="black-audio-help-") as tmp:
            root=Path(tmp);avd=root/"avd";avd.mkdir();emu=root/"emulator-home";emu.mkdir()
            env=dict(os.environ,ANDROID_AVD_HOME=str(avd),ANDROID_EMULATOR_HOME=str(emu))
            for key,args in PROBES.items():
                report["probes"][key]=observe(key,args,env)
            report["isolatedAvdHomeRemainedEmpty"]=not any(avd.iterdir())
            if not report["isolatedAvdHomeRemainedEmpty"]:raise w.Blocked("unexpected_avd_home_mutation")
        report["summary"]=summarize(report["probes"])
        report["diagnosticCompleted"]=True
        report["outcome"]="help_metadata_observed_not_audio_admission"
        rc=0
    except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError,KeyError,TypeError) as e:
        report["failureStage"]=stage;report["outcome"]=str(e) if isinstance(e,w.Blocked) else type(e).__name__
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(report,indent=2)+"\n";path.write_text(data);print(data,end="")
    return rc

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:self_test()
    elif len(sys.argv)==2:raise SystemExit(diagnostic(Path(sys.argv[1])))
    else:raise SystemExit("usage: help_probe.py REPORT.json | --self-test")
