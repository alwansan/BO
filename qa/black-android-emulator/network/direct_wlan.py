#!/usr/bin/env python3
"""Version-gated, same-runner direct wlan0 UDP test. No external probe targets."""
import concurrent.futures
import ipaddress
import json
import os
import re
import secrets
import select
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

SERIALS={"host":"emulator-5554","guest":"emulator-5556"}
IMAGE="system-images;android-35;google_apis;x86_64"
SUBNET=ipaddress.IPv4Network("10.0.2.0/24")
PORTS={43183,43184}
NDK="27.2.12479018"
MIN=(36,5,0)

class Blocked(RuntimeError):
    pass

def run(args,timeout=20,check=True,env=None,input_data=None):
    p=subprocess.run([str(a) for a in args],capture_output=True,timeout=timeout,env=env,input=input_data,text=True)
    if check and p.returncode:
        raise Blocked("command_nonzero")
    return p

def adb(serial,*args,timeout=15,env=None,check=True):
    return run(["adb","-s",serial,*args],timeout,check,env)

def sdk_tools():
    # SDK tools are not guaranteed to be preinstalled on every hosted runner.
    # Use one consistent SDK root, including when installing the stable emulator.
    root=Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
              or "/usr/local/lib/android/sdk").resolve()
    os.environ["ANDROID_HOME"]=str(root)
    os.environ["ANDROID_SDK_ROOT"]=str(root)
    cli=root/"cmdline-tools"
    dirs=[root/"emulator",root/"platform-tools",cli/"latest"/"bin"]
    if cli.is_dir():
        dirs.extend(p/"bin" for p in sorted(cli.iterdir(),reverse=True) if p.is_dir() and p.name!="latest")
    dirs.append(root/"tools"/"bin")
    os.environ["PATH"]=os.pathsep.join([*(str(p) for p in dirs),os.environ.get("PATH","")])
    return root

def installed_tools():
    return {name:shutil.which(name) is not None
            for name in ("emulator","sdkmanager","avdmanager","adb")}

def stable_sdk_install(root,packages,timeout):
    if not shutil.which("sdkmanager"):
        raise Blocked("sdkmanager_unavailable")
    return run(["sdkmanager","--sdk_root="+str(root),"--channel=0","--install",*packages],
               timeout=timeout,check=False)

def parse_version(text):
    m=re.search(r"Android emulator version\s+(\d+)\.(\d+)\.(\d+)",text,re.I)
    if not m:
        raise Blocked("emulator_version_unrecognized")
    return tuple(map(int,m.groups()))

def version_failure_category(text):
    t=text.lower()
    if "error while loading shared libraries" in t or "cannot open shared object file" in t:
        return "missing_runtime_library"
    if "glibc_" in t and "not found" in t:
        return "runtime_glibc_version_mismatch"
    if "exec format error" in t or "cannot execute binary file" in t:
        return "binary_architecture_or_format"
    if "permission denied" in t:
        return "runtime_permission_denied"
    if "qt platform plugin" in t or "could not connect to display" in t:
        return "display_or_qt_initialization"
    if "no avd specified" in t or "missing avd name" in t or "please specify an avd" in t:
        return "avd_required_for_command"
    return "unclassified"

def libpulse_status(text,exit_code):
    # Exact soname only: libpulse-simple.so.0, other libraries, or an
    # unsuccessful dependency query cannot authorize a package installation.
    if exit_code!=0:
        return "query_failed"
    matches=re.findall(r"(?m)^\s*libpulse\.so\.0[ \t]*=>[ \t]*(.+?)[ \t]*$",text)
    if not matches:
        return "not_listed"
    if all(x.strip()=="not found" for x in matches):
        return "missing"
    if all(re.fullmatch(r"/\S+[ \t]+\(0x[0-9a-fA-F]+\)",x.strip()) for x in matches):
        return "resolved"
    return "ambiguous"

def libpulse_dependency(sdk):
    qemu=sdk/"emulator"/"qemu"/"linux-x86_64"/"qemu-system-x86_64"
    if not qemu.is_file() or not os.access(qemu,os.X_OK):
        return {"status":"qemu_unavailable"}
    if not shutil.which("ldd"):
        return {"status":"ldd_unavailable"}
    try:
        p=run(["ldd",qemu],timeout=20,check=False)
    except (OSError,subprocess.TimeoutExpired) as e:
        return {"status":"query_error","errorType":type(e).__name__}
    return {"status":libpulse_status(p.stdout+"\n"+p.stderr,p.returncode),
            "lddExitCode":p.returncode}

def hosted_repair_allowed():
    # The owner authorized system-package changes only on the disposable
    # GitHub-hosted Ubuntu 24.04 runner for this exact isolated branch.
    return (os.environ.get("GITHUB_ACTIONS")=="true" and
            os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted" and
            os.environ.get("RUNNER_OS")=="Linux" and
            os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator")

def libpulse_preflight(sdk,repair,diagnostic,*,probe=libpulse_dependency,
                       command=run,allowed=hosted_repair_allowed):
    check={"before":probe(sdk),"after":None,"outcome":"not_attempted"}
    diagnostic["libpulseCheck"]=check
    if check["before"]["status"]!="missing":
        check["outcome"]="exact_dependency_not_proven_missing"
        # A previous successful repair may precede an authorized SDK update.
        # It remains usable only if the current SDK's dependency is resolved.
        repair["verified"]=bool(repair["verified"] and check["before"]["status"]=="resolved")
        return
    repair["verified"]=False
    if repair["attempted"]:
        check["outcome"]="single_repair_budget_exhausted"
        return
    if not allowed():
        check["outcome"]="repair_not_authorized_in_this_environment"
        return
    # Consume the one attempt before any apt call, including a failed update.
    repair["attempted"]=True
    check["outcome"]="apt_update_started"
    try:
        p=command(["sudo","-n","apt-get","update","-qq"],timeout=180,check=False)
        check["aptUpdateExitCode"]=p.returncode
        if p.returncode==0:
            check["outcome"]="apt_install_started"
            repair["installAttempted"]=True
            p=command(["sudo","-n","apt-get","install","-y","--no-install-recommends","libpulse0"],
                      timeout=180,check=False)
            check["aptInstallExitCode"]=p.returncode
        else:
            check["outcome"]="apt_update_failed"
    except (OSError,subprocess.TimeoutExpired) as e:
        check["outcome"]="apt_command_failed"
        check["aptErrorType"]=type(e).__name__
    check["after"]=probe(sdk)
    repair["verified"]=(check.get("aptUpdateExitCode")==0 and
                        check.get("aptInstallExitCode")==0 and
                        check["after"]["status"]=="resolved")
    if repair["verified"]:
        check["outcome"]="libpulse_repair_verified"
    elif check.get("aptInstallExitCode") is not None:
        check["outcome"]="libpulse_install_or_resolution_failed"

def version(sdk,diagnostic,repair):
    executable=shutil.which("emulator")
    if not executable:
        raise Blocked("emulator_not_discoverable")
    binary=Path(executable).resolve()
    diagnostic["sdkLauncherSelected"]=binary==(sdk/"emulator"/"emulator").resolve()
    if not diagnostic["sdkLauncherSelected"]:
        raise Blocked("emulator_not_from_selected_sdk")
    with binary.open("rb") as f:
        h=f.read(64)
    diagnostic["launcherElfMachine"]=(int.from_bytes(h[18:20],"little")
         if len(h)>=20 and h[:6]==b"\x7fELF\x02\x01" else None)
    revision=None
    props=sdk/"emulator"/"source.properties"
    if props.is_file():
        m=re.search(r"(?m)^Pkg\.Revision\s*=\s*(\d+)\.(\d+)\.(\d+)(?:\.\d+)?\s*$",
                    props.read_text(errors="replace"))
        if m: revision=tuple(map(int,m.groups()))
    diagnostic["sdkPackageVersion"]=".".join(map(str,revision)) if revision else None
    # Always check the exact dependency before the version command.
    # Even an unsuccessful repair is followed by this one bounded version
    # observation, but never by an AVD/network attempt on a failed result.
    libpulse_preflight(sdk,repair,diagnostic)
    p=run([binary,"-version"],timeout=25,check=False)
    output=p.stdout+"\n"+p.stderr
    diagnostic["versionExitCode"]=p.returncode
    diagnostic["versionErrorCategory"]=version_failure_category(output)
    diagnostic["versionErrorMentionsLibpulse"]=bool(re.search(
        r"error while loading shared libraries:[ \t]*libpulse\.so\.0(?:[:\s]|$)",output,re.I))
    diagnostic["runtimeBannerVersion"]=None
    try:
        banner=parse_version(output)
        diagnostic["runtimeBannerVersion"]=".".join(map(str,banner))
    except Blocked:
        banner=None
    if p.returncode!=0:
        # Read-only loader diagnosis of the trusted, installed SDK binaries.
        # Never emit raw paths, library names, or process output.
        checks={}
        qemu=sdk/"emulator"/"qemu"/"linux-x86_64"/"qemu-system-x86_64"
        for label,exe in (("launcher",binary),("qemu",qemu)):
            if not exe.is_file() or not shutil.which("ldd"):
                checks[label]={"available":False}
                continue
            dep=run(["ldd",exe],timeout=15,check=False)
            checks[label]={"available":True,"exitCode":dep.returncode,
                           "missingLibraryCount":len(re.findall(r"=>\s+not found\b",dep.stdout+"\n"+dep.stderr))}
        diagnostic["loaderChecks"]=checks
        # This owner-authorized attempt is strictly conditional on a
        # successful version command after the targeted dependency check.
        # A banner in an unsuccessful command does not permit boot or UDP.
        raise Blocked("emulator_version_command_failed_with_diagnostic")
    elif banner is None:
        raise Blocked("emulator_version_unrecognized")
    else:
        diagnostic["requiresBootBannerConfirmation"]=False
    if revision is not None and banner!=revision:
        raise Blocked("emulator_banner_package_version_mismatch")
    return banner

def clean_host_ports():
    p=run(["ss","-H","-lnut"])
    for line in p.stdout.splitlines():
        fields=line.split()
        if len(fields)<6:
            raise Blocked("host_listener_query_unrecognized")
        port=fields[4].rsplit(":",1)[-1]
        if port.isdecimal() and int(port) in PORTS:
            return False
    return True

def no_mappings():
    if run(["adb","forward","--list"]).stdout.strip():
        return False
    for serial in SERIALS.values():
        if adb(serial,"reverse","--list").stdout.strip():
            return False
        text=adb(serial,"emu","redir","list").stdout
        # Fail closed: only exact documented empty-list responses.
        lines=[l.strip().lower() for l in text.splitlines() if l.strip()]
        if any(l not in ("ok","no active redirections","no active redirections.") for l in lines):
            return False
        if not lines:
            return False
    return clean_host_ports()

def wait_boot(serial,proc):
    start=time.monotonic()
    while time.monotonic()-start<220:
        if proc.poll() is not None:
            raise Blocked("emulator_exited_before_boot")
        try:
            if adb(serial,"shell","getprop","sys.boot_completed",timeout=6).stdout.strip()=="1":
                adb(serial,"shell","cmd","package","list","packages",timeout=12)
                adb(serial,"shell","svc","wifi","enable",timeout=12)
                return
        except (Blocked,subprocess.TimeoutExpired):
            pass
        time.sleep(2)
    raise Blocked("android_boot_timeout")

def wlan_addr(serial):
    p=adb(serial,"shell","ip","-o","-4","addr","show","dev","wlan0",check=False)
    if p.returncode:
        return None
    vals=re.findall(r"\binet\s+(\d+\.\d+\.\d+\.\d+)/(\d+)\b",p.stdout)
    ips=[]
    for value,prefix in vals:
        i=ipaddress.IPv4Interface(value+"/"+prefix)
        if i.ip in SUBNET and 15<=int(str(i.ip).split(".")[-1])<255:
            ips.append(i.ip)
    return ips[0] if len(ips)==1 else None

def route_observation(local,peer,exit_code,stdout,stderr=""):
    """Return only bounded categories. Never publish addresses or raw output."""
    result={"exitCode":exit_code,"destinationMatches":False,"sourceMatches":False,
            "sourceField":"none","interface":"unknown","gatewayPresent":False,
            "direct":False,"outcome":"unrecognized"}
    if exit_code:
        message=(stdout+"\n"+stderr).lower()
        if "network is unreachable" in message or "no route to host" in message:
            result["outcome"]="unreachable"
        elif "permission denied" in message or "operation not permitted" in message:
            result["outcome"]="permission_denied"
        elif "invalid argument" in message or "usage:" in message or "unknown" in message:
            result["outcome"]="query_unsupported"
        else:
            result["outcome"]="query_failed"
        return result
    lines=[line.strip() for line in stdout.splitlines() if line.strip()]
    if not lines:
        result["outcome"]="empty_output"
        return result
    words=lines[0].split()
    if words[0] in ("local","broadcast","multicast","blackhole","unreachable","prohibit","throw","anycast"):
        result["outcome"]="non_unicast_route"
        return result
    # Additional cache/metadata lines are normal; reject multiple route rows.
    if any(line.split()[0] not in ("cache",) for line in lines[1:]):
        result["outcome"]="ambiguous_output"
        return result
    result["destinationMatches"]=words[0]==str(peer)
    def fields(key):
        return [words[i+1] if i+1<len(words) else ""
                for i,word in enumerate(words) if word==key]
    from_values=fields("from")
    src_values=fields("src")
    sources=from_values+src_values
    result["sourceField"]=("both" if from_values and src_values else
                          "from" if from_values else "src" if src_values else "none")
    result["sourceMatches"]=bool(sources) and all(x==str(local) for x in sources)
    devices=fields("dev")
    result["interface"]=("wlan0" if devices==["wlan0"] else
                         "other" if len(devices)==1 and devices[0] else "unknown")
    result["gatewayPresent"]="via" in words
    if not result["destinationMatches"]:
        result["outcome"]="destination_mismatch"
    elif not result["sourceMatches"]:
        result["outcome"]="source_not_confirmed"
    elif result["interface"]!="wlan0":
        result["outcome"]="non_wlan_route" if result["interface"]=="other" else "interface_unconfirmed"
    elif result["gatewayPresent"]:
        result["outcome"]="gateway_route"
    else:
        result.update(direct=True,outcome="direct_wlan")
    return result

def route_diagnostic(serial,local,peer):
    p=adb(serial,"shell","ip","-4","route","get",str(peer),"from",str(local),check=False)
    direct=route_observation(local,peer,p.returncode,p.stdout,p.stderr)
    # A successful source-qualified query is the only route admission gate.
    # A default-source lookup is diagnostic only and never permits packets.
    if not direct["direct"]:
        q=adb(serial,"shell","ip","-4","route","get",str(peer),check=False)
        direct["defaultSourceLookup"]=route_observation(local,peer,q.returncode,q.stdout,q.stderr)
    return direct

def counts(text):
    d=json.loads(text.strip())
    names={"sent","validReceived","invalidReceived","sequenceMask","ioErrors"}
    if not isinstance(d,dict) or set(d)!=names or any(type(d[k]) is not int or not 0<=d[k]<=16 for k in names):
        raise Blocked("unexpected_diagnostic_counts")
    if d["sent"]>4 or d["validReceived"]>4 or d["sequenceMask"]>15:
        raise Blocked("diagnostic_packet_limit_violation")
    return d

def exact_pass(d):
    return d=={"sent":4,"validReceived":4,"invalidReceived":0,"sequenceMask":15,"ioErrors":0}

def pair_exchange(src,dst,addresses,remote,letter):
    # Random correlation tag is only ephemeral synthetic data; never recorded.
    nonce=secrets.token_hex(8)
    def argv(role,mode,peer):
        return ["adb","-s",SERIALS[role],"shell",remote[role],mode,
                str(addresses[role]),str(addresses[peer]),nonce,letter]
    server=subprocess.Popen(argv(dst,"server",src),stdout=subprocess.PIPE,
                            stderr=subprocess.DEVNULL,text=True)
    try:
        ready,_,_=select.select([server.stdout],[],[],10)
        if not ready or server.stdout.readline().strip()!="READY":
            raise Blocked("diagnostic_listener_not_ready")
        client=run(argv(src,"client",dst),timeout=12)
        output,_=server.communicate(timeout=13)
        if server.returncode:
            raise Blocked("diagnostic_server_nonzero")
        a,b=counts(client.stdout),counts(output)
        return {"client":a,"server":b,"passed":exact_pass(a) and exact_pass(b),
                "zeroPeerPacketsObserved":a["validReceived"]==0 and b["validReceived"]==0}
    finally:
        if server.poll() is None:
            server.kill()
            server.communicate()

def stop_pair(procs):
    for role,p in procs.items():
        # Do not kill an unrelated device; these exact AVDs were launched here.
        if p.poll() is None:
            try:
                adb(SERIALS[role],"emu","kill",timeout=5,check=False)
            except (OSError,subprocess.TimeoutExpired):
                pass
        try:
            p.wait(timeout=12)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()

def phase(mode,root,exe,expected_version,require_boot_banner):
    result={"mode":mode,"bootedBoth":False,"roles":{},"directPacketsAttempted":False,
            "bothDirectionsPassed":False,"noPortMappingsBefore":False,"noPortMappingsAfter":False}
    procs={}
    stage="adb_isolation"
    try:
        devices=run(["adb","devices"]).stdout.splitlines()
        if any(l.strip() for l in devices[1:]):
            raise Blocked("unexpected_existing_adb_devices")
        stage="launch_clean_pair"
        env=dict(os.environ,ANDROID_AVD_HOME=str(root/mode))
        Path(env["ANDROID_AVD_HOME"]).mkdir()
        for role,serial in SERIALS.items():
            name="black_net_"+role
            run(["avdmanager","create","avd","--force","--name",name,"--package",IMAGE,
                 "--device","pixel_2"],timeout=60,env=env,input_data="no\n")
            args=["emulator","-avd",name,"-port",serial.split("-")[1],"-accel","on",
                  "-no-window","-gpu","swiftshader_indirect","-no-snapshot","-wipe-data",
                  "-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
            if mode=="legacy":
                args+=["-feature","-WiFiPacketStream"]
            with (root/(mode+"-"+role+".log")).open("wb") as log:
                procs[role]=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
        stage="boot_pair"
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
            fs=[pool.submit(wait_boot,SERIALS[r],p) for r,p in procs.items()]
            for f in fs: f.result()
        devices=run(["adb","devices"]).stdout.splitlines()
        if {l.split()[0] for l in devices if l.endswith("\tdevice")}!=set(SERIALS.values()):
            raise Blocked("pair_serials_not_confirmed")
        result["bootedBoth"]=True
        stage="boot_runtime_version"
        result["bootRuntimeVersions"]={}
        for role in SERIALS:
            with (root/(mode+"-"+role+".log")).open("rb") as f:
                output=f.read(262144).decode("utf-8",errors="replace")
            try:
                detected=parse_version(output)
            except Blocked:
                detected=None
            result["bootRuntimeVersions"][role]=".".join(map(str,detected)) if detected else None
            if detected is not None and detected!=expected_version:
                raise Blocked("boot_runtime_version_mismatch")
            if detected is None and require_boot_banner:
                raise Blocked("required_boot_runtime_version_missing")
        result["bootRuntimeVersionConfirmed"]=all(
            v==".".join(map(str,expected_version)) for v in result["bootRuntimeVersions"].values())
        stage="abi"
        for role,serial in SERIALS.items():
            abi=adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
            kernel=adb(serial,"shell","uname","-m").stdout.strip()
            result["roles"][role]={"abi":abi if abi in ("x86_64","arm64-v8a","x86","armeabi-v7a") else "other",
                                   "kernel":kernel if kernel in ("x86_64","aarch64","i686","armv7l") else "other"}
            if abi!="x86_64" or kernel!="x86_64":
                raise Blocked("unexpected_guest_abi")
        stage="wlan0"
        deadline=time.monotonic()+35
        addresses={}
        while time.monotonic()<deadline:
            addresses={r:wlan_addr(s) for r,s in SERIALS.items()}
            if all(addresses.values()):
                if len(set(addresses.values()))==2 or mode=="legacy":
                    break
            time.sleep(1)
        result["bothOwnedWlanAddressesPresent"]=all(addresses.values())
        result["distinctOwnedWlanAddresses"]=all(addresses.values()) and len(set(addresses.values()))==2
        stage="no_forwarding_control"
        result["noPortMappingsBefore"]=no_mappings()
        if not result["noPortMappingsBefore"]:
            raise Blocked("forwarding_absence_not_confirmed")
        if not result["distinctOwnedWlanAddresses"]:
            result["outcome"]="wlan_addresses_not_distinct_or_missing"
            result["noPortMappingsAfter"]=no_mappings()
            return result
        stage="direct_routes"
        result["routeDiagnostics"]={r:route_diagnostic(SERIALS[r],addresses[r],addresses[p])
            for r,p in (("host","guest"),("guest","host"))}
        result["bothDirectWlanRoutes"]=all(d["direct"] for d in result["routeDiagnostics"].values())
        if not result["bothDirectWlanRoutes"]:
            result["outcome"]="direct_wlan_routes_not_confirmed"
            result["noPortMappingsAfter"]=no_mappings()
            return result
        stage="owned_diagnostic"
        remote={}
        for role,serial in SERIALS.items():
            path=adb(serial,"shell","mktemp","-d","/data/local/tmp/black-net.XXXXXX").stdout.strip()
            if not re.fullmatch(r"/data/local/tmp/black-net\.[A-Za-z0-9]{6}",path):
                raise Blocked("unexpected_diagnostic_directory")
            remote[role]=path+"/udp"
            adb(serial,"push",exe,remote[role],timeout=30)
            adb(serial,"shell","chmod","700",remote[role])
        try:
            result["directPacketsAttempted"]=True
            result["directions"]={}
            for src,dst,letter in (("host","guest","h"),("guest","host","g")):
                result["directions"][src+"To"+dst.capitalize()]=pair_exchange(src,dst,addresses,remote,letter)
            result["bothDirectionsPassed"]=all(d["passed"] for d in result["directions"].values())
            result["outcome"]="bidirectional_udp_pass" if result["bothDirectionsPassed"] else "udp_not_fully_verified"
        finally:
            for role,path in remote.items():
                adb(SERIALS[role],"shell","rm","-f",path,timeout=10,check=False)
        stage="post_no_forwarding_control"
        result["noPortMappingsAfter"]=no_mappings()
        if not result["noPortMappingsAfter"]:
            result["outcome"]="forwarding_absence_not_confirmed_after"
    except (Blocked,subprocess.TimeoutExpired,OSError,ValueError) as e:
        result["failureStage"]=stage
        result["outcome"]=str(e) if isinstance(e,Blocked) else type(e).__name__
    finally:
        stop_pair(procs)
    return result

def main(path):
    report={"schema":1,"evidenceKind":"owned_same_runner_udp_wlan0",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,
            "externalProbeTargets":False,"sharedGameplayVerified":False,"directWlanUdpVerified":False,
            "legacyControlVerified":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    repair=report["libpulseRepair"]
    stage="sdk_tool_discovery"
    rc=1
    try:
        with tempfile.TemporaryDirectory(prefix="black-net-") as tmp:
            root=Path(tmp)
            sdk=sdk_tools()
            initial=installed_tools()
            report["initialToolsAvailable"]=initial
            report["emulatorProvisionAttempted"]=False
            v=None
            if initial["emulator"]:
                stage="initial_emulator_version"
                report["initialVersionDiagnostic"]={}
                v=version(sdk,report["initialVersionDiagnostic"],repair)
                report["initialEmulatorVersion"]=".".join(map(str,v))
            else:
                report["initialEmulatorVersion"]=None
            if v is None or v<MIN:
                # At most one stable public SDK installation/update attempt.
                stage="public_emulator_provision"
                if not initial["sdkmanager"]:
                    report["toolsAfterProvision"]=initial
                    report["emulatorVersion"]=".".join(map(str,v)) if v is not None else None
                    report["versionAtLeast36_5"]=False
                    raise Blocked("sdkmanager_unavailable_for_emulator")
                report["emulatorProvisionAttempted"]=True
                p=stable_sdk_install(sdk,["emulator","platform-tools"],420)
                report["stableProvisionExitCode"]=p.returncode
                after=installed_tools()
                report["toolsAfterProvision"]=after
                if not after["emulator"]:
                    report["emulatorVersion"]=None
                    report["versionAtLeast36_5"]=False
                    raise Blocked("emulator_unavailable_after_stable_provision")
                stage="provisioned_emulator_version"
                report["provisionedVersionDiagnostic"]={}
                v=version(sdk,report["provisionedVersionDiagnostic"],repair)
            report["emulatorVersion"]=".".join(map(str,v))
            report["versionAtLeast36_5"]=v>=MIN
            diag=report.get("provisionedVersionDiagnostic",report.get("initialVersionDiagnostic",{}))
            require_boot_banner=diag.get("requiresBootBannerConfirmation",False)
            report["runtimeVersionCommandSucceeded"]=diag.get("versionExitCode")==0
            report["toolsAfterProvision"]=installed_tools()
            if v<MIN:
                report.update(outcome="blocked_emulator_version_below_36_5",probeCompleted=True)
                rc=0
            elif not repair["verified"]:
                # No proven missing libpulse fixed in this run: record the
                # bounded capability result and do not repeat the network test.
                report.update(outcome="blocked_targeted_libpulse_repair_not_verified",
                              probeCompleted=True)
                rc=1
            else:
                stage="kvm"
                if not Path("/dev/kvm").is_char_device():
                    raise Blocked("kvm_device_missing")
                acc=run(["emulator","-accel-check"],timeout=20,check=False)
                report["accelerationUsable"]=acc.returncode==0 and bool(re.search(r"KVM[^\n]*installed and usable",acc.stdout+acc.stderr,re.I))
                if not report["accelerationUsable"]:
                    raise Blocked("kvm_acceleration_unavailable")
                stage="public_sdk_provision"
                if not shutil.which("avdmanager"):
                    raise Blocked("avdmanager_unavailable")
                packages=[IMAGE,"ndk;"+NDK]
                if not shutil.which("adb"):
                    packages.append("platform-tools")
                p=stable_sdk_install(sdk,packages,420)
                report["publicSdkInstallExitCode"]=p.returncode
                if p.returncode:
                    raise Blocked("public_sdk_provision_failed")
                if not shutil.which("adb"):
                    raise Blocked("adb_unavailable_after_provision")
                stage="compile_owned_probe"
                clang=sdk/"ndk"/NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
                exe=root/"black-net-udp"
                run([clang,"-std=c11","-O2","-Wall","-Wextra","-Werror",
                     Path(__file__).with_name("udp_peer.c"),"-o",exe],timeout=60)
                h=exe.read_bytes()[:64]
                if h[:6]!=b"\x7fELF\x02\x01" or int.from_bytes(h[18:20],"little")!=62:
                    raise Blocked("diagnostic_elf_not_x86_64")
                run(["adb","start-server"])
                stage="shared_wifi"
                direct=phase("shared",root,exe,v,require_boot_banner)
                report["shared"]=direct
                report["directWlanUdpVerified"]=all(direct.get(k) is True for k in
                    ("bootedBoth","distinctOwnedWlanAddresses","bothDirectWlanRoutes",
                     "bothDirectionsPassed","noPortMappingsBefore","noPortMappingsAfter"))
                # If shared Wi-Fi could not pass, record the boundary and do not
                # boot a second identical pair merely to repeat a failed probe.
                if report["directWlanUdpVerified"]:
                    stage="legacy_control"
                    legacy=phase("legacy",root,exe,v,require_boot_banner)
                    report["legacy"]=legacy
                    # A parser/query failure alone cannot establish legacy
                    # isolation. Only a measured address or route boundary.
                    route_absent=(legacy.get("outcome")=="direct_wlan_routes_not_confirmed" and
                        any(d["outcome"] in ("unreachable","non_unicast_route","non_wlan_route","gateway_route")
                            for d in legacy.get("routeDiagnostics",{}).values()))
                    no_path=legacy.get("outcome")=="wlan_addresses_not_distinct_or_missing" or route_absent
                    zero=legacy.get("directPacketsAttempted") and len(legacy.get("directions",{}))==2 and all(
                        d["zeroPeerPacketsObserved"] and d["client"]["sent"]==4 and
                        d["client"]["ioErrors"]==0 and d["server"]["ioErrors"]==0
                        for d in legacy["directions"].values())
                    report["legacyControlVerified"]=bool(legacy.get("bootedBoth") and
                        legacy.get("noPortMappingsBefore") and legacy.get("noPortMappingsAfter") and
                        not legacy.get("bothDirectionsPassed") and (no_path or zero))
                report["probeCompleted"]=True
                if report["directWlanUdpVerified"] and report["legacyControlVerified"]:
                    report["outcome"]="direct_udp_and_legacy_control_verified"
                    rc=0
                elif report["directWlanUdpVerified"]:
                    report["outcome"]="direct_udp_verified_legacy_control_inconclusive"
                else:
                    report["outcome"]="direct_udp_not_verified"
    except (Blocked,subprocess.TimeoutExpired,OSError,KeyError,ValueError) as e:
        report["failureStage"]=stage
        report["outcome"]=str(e) if isinstance(e,Blocked) else type(e).__name__
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(json.dumps(report,indent=2)+"\n")
        print(json.dumps(report,indent=2))
    return rc

def libpulse_self_test():
    from types import SimpleNamespace
    assert libpulse_status("    libpulse.so.0 => not found\n",0)=="missing"
    assert libpulse_status("    libpulse.so.0 => /lib/x86_64-linux-gnu/libpulse.so.0 (0x123abc)\n",0)=="resolved"
    assert libpulse_status("    libpulse-simple.so.0 => not found\n    libfoo.so => not found\n",0)=="not_listed"
    assert libpulse_status("    libpulse.so.0 => not found\n",1)=="query_failed"
    assert libpulse_status("    libpulse.so.0 => not found\n    libpulse.so.0 => /lib/libpulse.so.0 (0x123)\n",0)=="ambiguous"

    def exercise(statuses,exits,authorized=True,already_attempted=False):
        calls=[]
        states=iter(statuses)
        codes=iter(exits)
        repair={"attempted":already_attempted,"installAttempted":False,"verified":False}
        diag={}
        def probe(_):
            return {"status":next(states)}
        def command(argv,**kwargs):
            calls.append(argv)
            return SimpleNamespace(returncode=next(codes))
        libpulse_preflight(Path("/synthetic"),repair,diag,probe=probe,
                           command=command,allowed=lambda:authorized)
        return calls,repair,diag["libpulseCheck"]

    calls,repair,check=exercise(["missing","resolved"],[0,0])
    assert calls==[["sudo","-n","apt-get","update","-qq"],
                   ["sudo","-n","apt-get","install","-y","--no-install-recommends","libpulse0"]]
    assert repair["verified"] and repair["attempted"] and repair["installAttempted"]
    assert check["outcome"]=="libpulse_repair_verified"
    for status in ("resolved","not_listed","query_failed","ambiguous","qemu_unavailable"):
        calls,repair,check=exercise([status],[])
        assert not calls and not repair["attempted"] and not repair["verified"]
    calls,repair,check=exercise(["missing"],[],authorized=False)
    assert not calls and not repair["attempted"]
    calls,repair,check=exercise(["missing"],[],already_attempted=True)
    assert not calls and not repair["verified"]
    calls,repair,check=exercise(["missing","missing"],[100])
    assert len(calls)==1 and repair["attempted"] and not repair["installAttempted"] and not repair["verified"]
    calls,repair,check=exercise(["missing","missing"],[0,0])
    assert len(calls)==2 and repair["installAttempted"] and not repair["verified"]
    calls,repair,check=exercise(["missing","resolved"],[0,100])
    assert len(calls)==2 and not repair["verified"]
    print("LIBPULSE_CONDITIONAL_REPAIR_SELF_TEST_PASS")

def route_self_test():
    local,peer=ipaddress.IPv4Address("10.0.2.16"),ipaddress.IPv4Address("10.0.2.17")
    def observe(stdout,code=0,stderr=""):
        return route_observation(local,peer,code,stdout,stderr)
    for row in ("10.0.2.17 from 10.0.2.16 dev wlan0 uid 2000\n    cache",
                "10.0.2.17 dev wlan0 src 10.0.2.16 uid 2000",
                "10.0.2.17 from 10.0.2.16 dev wlan0 src 10.0.2.16"):
        assert observe(row)["direct"]
    for row in ("10.0.2.17 dev wlan0",
                "10.0.2.17 from 10.0.2.16 dev wlan0 src 10.0.2.15",
                "10.0.2.17 from 10.0.2.15 dev wlan0",
                "10.0.2.17 from 10.0.2.16 dev eth0",
                "10.0.2.17 from 10.0.2.16 via 10.0.2.2 dev wlan0",
                "10.0.2.18 from 10.0.2.16 dev wlan0",
                "local 10.0.2.17 from 10.0.2.16 dev wlan0",
                "10.0.2.17 from 10.0.2.16 dev wlan0 dev eth0",
                "10.0.2.17 from 10.0.2.16 dev wlan0\n10.0.2.17 dev eth0"):
        assert not observe(row)["direct"]
    assert observe("",2,"RTNETLINK answers: Network is unreachable")["outcome"]=="unreachable"
    assert observe("",2,"RTNETLINK answers: Permission denied")["outcome"]=="permission_denied"
    assert observe("",0)["outcome"]=="empty_output"
    print("DIRECT_ROUTE_DIAGNOSTIC_SELF_TEST_PASS")

def self_test():
    libpulse_self_test()
    route_self_test()
    assert (36,5,0)>=MIN and (36,4,99)<MIN
    assert version_failure_category("error while loading shared libraries: libtest.so")=="missing_runtime_library"
    assert version_failure_category("Exec format error")=="binary_architecture_or_format"
    assert version_failure_category("No AVD specified")=="avd_required_for_command"
    assert version_failure_category("GLIBC_2.39 not found")=="runtime_glibc_version_mismatch"
    assert parse_version("Android emulator version 36.5.0.0 (build_id 1)") == (36,5,0)
    assert parse_version("INFO | Android emulator version 36.4.99.0") < MIN
    try:
        parse_version("unrecognized output")
    except Blocked:
        pass
    else:
        raise AssertionError("version recognition must fail closed")
    good={"sent":4,"validReceived":4,"invalidReceived":0,"sequenceMask":15,"ioErrors":0}
    assert exact_pass(counts(json.dumps(good)))
    assert not exact_pass(dict(good,validReceived=3))
    assert not exact_pass(dict(good,invalidReceived=1))
    try:
        counts(json.dumps(dict(good,sent=5)))
    except Blocked:
        pass
    else:
        raise AssertionError("packet budget failed")
    print("DIRECT_WLAN_SELF_TEST_PASS")

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: direct_wlan.py REPORT.json | --self-test")
