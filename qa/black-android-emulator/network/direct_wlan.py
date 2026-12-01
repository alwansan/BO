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

SERIALS={"a":"emulator-5554","b":"emulator-5556"}
LAUNCH_ORDERS=(("a","b"),("b","a"))
SETTLE_SECONDS=12
READINESS_SAMPLE_SECONDS=6
READINESS_WINDOW_SECONDS=60
MAX_ADDITIONAL_READINESS_SAMPLES=5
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
    # Compare the query selector on BOTH devices in all cases. The default
    # lookup is observational only; it cannot authorize a send.
    q=adb(serial,"shell","ip","-4","route","get",str(peer),check=False)
    direct["defaultSourceLookup"]=route_observation(local,peer,q.returncode,q.stdout,q.stderr)
    return direct

def wifi_status(text,code):
    if code:
        return "query_failed"
    enabled=bool(re.search(r"(?im)^\s*wifi is enabled\b",text))
    disabled=bool(re.search(r"(?im)^\s*wifi is disabled\b",text))
    connected=bool(re.search(r"(?im)^\s*wifi is connected to\b",text))
    disconnected=bool(re.search(r"(?im)^\s*wifi is (?:not connected|disconnected)\b",text))
    if enabled and connected and not (disabled or disconnected):
        return "enabled_connected"
    if enabled and disconnected and not (disabled or connected):
        return "enabled_disconnected"
    if disabled and not (enabled or connected):
        return "disabled"
    if enabled and not (disabled or connected or disconnected):
        return "enabled_connection_unknown"
    return "unrecognized"

def link_state(text,code):
    if code:
        return {"outcome":"query_failed"}
    rows=[row for row in text.splitlines() if re.match(r"^\s*\d+:\s+wlan0(?:@[^:\s]+)?:",row)]
    if len(rows)!=1:
        return {"outcome":"unrecognized"}
    m=re.search(r"<([^>]+)>",rows[0])
    state=re.search(r"\bstate\s+([A-Z]+)\b",rows[0])
    if not m:
        return {"outcome":"unrecognized"}
    flags=set(m.group(1).split(","))
    st=state.group(1).lower() if state and state.group(1) in ("UP","DOWN","DORMANT","UNKNOWN","LOWERLAYERDOWN","NOTPRESENT","TESTING") else "unknown"
    return {"outcome":"observed","administrativeUp":"UP" in flags,
            "lowerUp":"LOWER_UP" in flags,"operationalState":st}

def ipv4_prefix(value):
    try:
        return ipaddress.IPv4Network(value,strict=False)
    except ValueError:
        return None

def link_properties(text,code,local,peer):
    """Read only explicitly wlan0 LinkProperties blocks. No raw values leave memory."""
    report={"exitCode":code,"wlanBlockCount":0,"completeRouteListCount":0,
            "ownedAddressMatchCount":0,"peerOnLinkRouteCount":0,"peerViaGatewayCount":0,
            "outcome":"query_failed" if code else "wlan_link_properties_unrecognized"}
    if code:
        return report
    for marker in re.finditer(r"\bInterfaceName:\s*wlan0\b",text):
        report["wlanBlockCount"]+=1
        # One Android LinkProperties text record, not unrelated subsequent networks.
        tail=text[marker.end():]
        boundary=re.search(r"\bInterfaceName:|[{}]\s*[},]|\n\s*NetworkAgentInfo",tail)
        segment=tail[:boundary.start()] if boundary else tail
        segment=segment[:24000]
        addresses=re.search(r"\bLinkAddresses:\s*\[([^\]]*)\]",segment)
        routes=re.search(r"\bRoutes:\s*\[([^\]]*)\]",segment)
        if not addresses or not routes:
            continue
        report["completeRouteListCount"]+=1
        if local is not None:
            for value in re.findall(r"\b(?:\d{1,3}\.){3}\d{1,3}/\d{1,2}\b",addresses.group(1)):
                try:
                    if ipaddress.IPv4Interface(value).ip==local:
                        report["ownedAddressMatchCount"]+=1
                except ValueError:
                    pass
        if peer is not None:
            for route in routes.group(1).split(","):
                m=re.fullmatch(r"\s*((?:\d{1,3}\.){3}\d{1,3}/\d{1,2})\s*->\s*(\S+)\s+wlan0(?:\s+.*)?",route)
                if not m:
                    continue
                prefix=ipv4_prefix(m.group(1))
                if prefix is None or peer not in prefix:
                    continue
                if m.group(2)=="0.0.0.0" and prefix.prefixlen>0:
                    report["peerOnLinkRouteCount"]+=1
                elif m.group(2)!="0.0.0.0":
                    try:
                        ipaddress.IPv4Address(m.group(2))
                        report["peerViaGatewayCount"]+=1
                    except ValueError:
                        pass
    if report["completeRouteListCount"]:
        report["outcome"]="observed"
    return report

def wlan_route_table(text,code,local,peer):
    """Bounded counts across policy routing tables, not a route admission fallback."""
    result={"exitCode":code,"wlanUnicastRouteCount":0,
            "peerOnLinkRouteCount":0,"peerViaGatewayCount":0,
            "peerOnLinkWithMatchingSourceCount":0}
    if code:
        return result
    for line in text.splitlines():
        words=line.split()
        if not words or words[0] in ("local","broadcast","multicast","unreachable","prohibit","blackhole","throw","anycast"):
            continue
        if words[0]=="unicast":
            words=words[1:]
        if not words:
            continue
        devices=[words[i+1] for i,w in enumerate(words[:-1]) if w=="dev"]
        # Some versions omit dev when a device filter is supplied: keep those
        # rows unclassified rather than assuming wlan0.
        if devices!=["wlan0"]:
            continue
        prefix=ipv4_prefix("0.0.0.0/0" if words[0]=="default" else words[0])
        if prefix is None:
            continue
        result["wlanUnicastRouteCount"]+=1
        if peer is None or peer not in prefix:
            continue
        if "via" in words:
            result["peerViaGatewayCount"]+=1
        elif prefix.prefixlen>0:
            result["peerOnLinkRouteCount"]+=1
            sources=[words[i+1] for i,w in enumerate(words[:-1]) if w=="src"]
            if local is not None and sources==[str(local)]:
                result["peerOnLinkWithMatchingSourceCount"]+=1
    return result

def owned_pair_snapshot():
    # Every address is taken from the two owned AVDs, kept only in memory.
    addresses={slot:wlan_addr(serial) for slot,serial in SERIALS.items()}
    distinct=all(addresses.values()) and len(set(addresses.values()))==2
    report={"bothOwnedWlanAddressesPresent":all(addresses.values()),
            "distinctOwnedWlanAddresses":distinct,"devices":{},"routeDiagnostics":{},
            "bothDirectWlanRoutes":False}
    for slot,serial in SERIALS.items():
        other="b" if slot=="a" else "a"
        local=addresses[slot]
        peer=addresses[other] if distinct else None
        w=adb(serial,"shell","cmd","wifi","status",check=False)
        link=adb(serial,"shell","ip","-o","link","show","dev","wlan0",check=False)
        lp=adb(serial,"shell","dumpsys","connectivity",timeout=25,check=False)
        table=adb(serial,"shell","ip","-4","route","show","table","all","dev","wlan0",check=False)
        report["devices"][slot]={"ownedWlanAddressPresent":local is not None,
            "wifiStatusExitCode":w.returncode,"wifiConnection":wifi_status(w.stdout,w.returncode),
            "wlanLink":link_state(link.stdout,link.returncode),
            "linkProperties":link_properties(lp.stdout,lp.returncode,local,peer),
            "routeTable":wlan_route_table(table.stdout,table.returncode,local,peer)}
        if distinct:
            report["routeDiagnostics"][slot]=route_diagnostic(serial,local,peer)
    report["bothDirectWlanRoutes"]=distinct and set(report["routeDiagnostics"])==set(SERIALS) and all(
        d["direct"] for d in report["routeDiagnostics"].values())
    # Guard a snapshot against an address change during its read-only queries.
    report["addressesUnchangedWithinSnapshot"]=all(
        wlan_addr(serial)==addresses[slot] for slot,serial in SERIALS.items())
    return report,addresses

def readiness_complete(snapshot,addresses):
    return (snapshot.get("bothOwnedWlanAddressesPresent") is True and
            snapshot.get("distinctOwnedWlanAddresses") is True and
            snapshot.get("bothDirectWlanRoutes") is True and
            snapshot.get("addressesUnchangedWithinSnapshot") is True and
            set(addresses)==set(SERIALS) and all(addresses.values()) and
            len(set(addresses.values()))==2 and
            all(snapshot.get("devices",{}).get(slot,{}).get("wifiConnection")=="enabled_connected"
                for slot in SERIALS) and
            set(snapshot.get("routeDiagnostics",{}))==set(SERIALS) and
            all(d.get("direct") is True for d in snapshot["routeDiagnostics"].values()))

def stable_ready_pair(previous,previous_addresses,current,current_addresses):
    # The two consecutive observations must BOTH be complete. An address
    # assignment after an incomplete observation is not itself instability.
    # Actual address churn between complete observations still fails closed.
    return (readiness_complete(previous,previous_addresses) and
            readiness_complete(current,current_addresses) and
            previous_addresses==current_addresses)

def observe_readiness():
    started=time.monotonic()
    snapshots={}
    observations=[]
    previous=None
    previous_addresses=None
    latest=None
    addresses=None
    stable=False
    def sample(label):
        nonlocal previous,previous_addresses,latest,addresses,stable
        current,current_addresses=owned_pair_snapshot()
        stable=(previous is not None and stable_ready_pair(
            previous,previous_addresses,current,current_addresses))
        observations.append({"label":label,"elapsedMs":round((time.monotonic()-started)*1000),
            "completeReadiness":readiness_complete(current,current_addresses),
            "sameAddressesAsPrevious":previous_addresses==current_addresses if previous is not None else None,
            "stableCompletePair":stable})
        if label in ("initial","settled"):
            snapshots[label]=current
        else:
            snapshots.setdefault("additional",[]).append(current)
        previous,previous_addresses=current,current_addresses
        latest,addresses=current,current_addresses

    sample("initial")
    time.sleep(SETTLE_SECONDS)
    sample("settled")
    # The first two samples retain the previous baseline. Additional bounded
    # observations change only the passive readiness window, never Wi-Fi,
    # routes, interfaces, AVD identity, feature settings or packet budget.
    for i in range(MAX_ADDITIONAL_READINESS_SAMPLES):
        if stable or time.monotonic()-started+READINESS_SAMPLE_SECONDS>READINESS_WINDOW_SECONDS:
            break
        time.sleep(READINESS_SAMPLE_SECONDS)
        sample("additional_"+str(i+1))
    return snapshots,latest,addresses,{
        "policy":"two_consecutive_complete_stable_route_and_wifi_observations",
        "initialSettledAddressEquality":observations[1]["sameAddressesAsPrevious"],
        "sampleIntervalSeconds":READINESS_SAMPLE_SECONDS,
        "windowStartBudgetSeconds":READINESS_WINDOW_SECONDS,
        "maxAdditionalSamples":MAX_ADDITIONAL_READINESS_SAMPLES,
        "samples":observations,
        "stableCompletePairVerified":stable,
        "outcome":"stable_complete_pair" if stable else "bounded_readiness_not_verified"}

def packet_admission(addresses):
    # A last read-only check of both owned endpoints and exact source-qualified
    # routes. No default-lookup or framework-table fallback can authorize traffic.
    if not no_mappings():
        raise Blocked("forwarding_absence_not_confirmed_before_packets")
    if any(wlan_addr(serial)!=addresses[slot] for slot,serial in SERIALS.items()):
        raise Blocked("wlan_address_changed_before_packets")
    routes={}
    for slot,serial in SERIALS.items():
        peer="b" if slot=="a" else "a"
        p=adb(serial,"shell","ip","-4","route","get",str(addresses[peer]),
              "from",str(addresses[slot]),check=False)
        routes[slot]=route_observation(addresses[slot],addresses[peer],p.returncode,p.stdout,p.stderr)
    return routes

def role_projection(snapshot):
    # No game or app role changes the already observed kernel route.
    # These are projections of the same observation, not new measurements.
    routes=snapshot.get("routeDiagnostics",{})
    return {label:{"hostSlot":host,"guestSlot":guest,
                   "hostRouteOutcome":routes.get(host,{}).get("outcome","not_measured"),
                   "guestRouteOutcome":routes.get(guest,{}).get("outcome","not_measured")}
            for label,host,guest in (("a_host","a","b"),("b_host","b","a"))}

def matrix_outcome(phases):
    if len(phases)!=2:
        return "incomplete_matrix"
    if [p.get("launchOrder") for p in phases]!=[["a","b"],["b","a"]]:
        return "unexpected_matrix_order"
    if any(p.get("bootReadyOrder")!=p.get("launchOrder") or not p.get("preRoleSnapshots")
           for p in phases):
        return "incomplete_matrix"
    def failed_slot(p):
        routes=p.get("routeDiagnostics",{})
        if set(routes)!={"a","b"}:
            return None
        failed=[slot for slot,d in routes.items() if d["outcome"]=="unreachable"]
        if len(failed)==1 and routes["b" if failed[0]=="a" else "a"]["direct"]:
            return failed[0]
        return None
    bad=[failed_slot(p) for p in phases]
    if all(bad):
        if bad[0]==bad[1]:
            return "unreachable_tracks_fixed_device_slot"
        positions=[p["launchOrder"].index(slot) for p,slot in zip(phases,bad)]
        if positions[0]==positions[1]:
            return "unreachable_tracks_first_launch" if positions[0]==0 else "unreachable_tracks_second_launch"
    if all(p.get("bothDirectWlanRoutes") for p in phases):
        return "both_orders_direct_routes_verified"
    if any(p.get("bothDirectWlanRoutes") for p in phases):
        return "route_availability_varies_by_phase"
    return "route_boundary_not_localized_by_matrix"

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

def phase(mode,root,exe,expected_version,require_boot_banner,launch_order,allow_packets):
    tag=mode+"-"+"".join(launch_order)
    result={"mode":mode,"launchOrder":list(launch_order),"bootReadyOrder":[],
            "deviceSlots":{slot:{"consolePort":int(serial.split("-")[1]),
                                 "avdLabel":"black_net_"+slot} for slot,serial in SERIALS.items()},
            "bootedBoth":False,"devices":{},"directPacketsAttempted":False,
            "bothDirectionsPassed":False,"noPortMappingsBefore":False,"noPortMappingsAfter":False,
            "logicalRolesAssignedBeforeSnapshots":False}
    procs={}
    stage="adb_isolation"
    try:
        # A bounded cleanup observation between our own disposable pairs.
        deadline=time.monotonic()+20
        while True:
            devices=run(["adb","devices"]).stdout.splitlines()
            if not any(l.strip() for l in devices[1:]):
                break
            if time.monotonic()>=deadline:
                raise Blocked("unexpected_existing_adb_devices")
            time.sleep(2)
        stage="create_clean_pair"
        env=dict(os.environ,ANDROID_AVD_HOME=str(root/tag))
        Path(env["ANDROID_AVD_HOME"]).mkdir()
        # Create both with identical settings in fixed identity order.
        # Only the launch/readiness order is changed between shared phases.
        for slot in SERIALS:
            run(["avdmanager","create","avd","--force","--name","black_net_"+slot,
                 "--package",IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
        stage="sequential_boot_pair"
        for slot in launch_order:
            serial=SERIALS[slot]
            args=["emulator","-avd","black_net_"+slot,"-port",serial.split("-")[1],"-accel","on",
                  "-no-window","-gpu","swiftshader_indirect","-no-snapshot","-wipe-data",
                  "-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
            if mode=="legacy":
                args+=["-feature","-WiFiPacketStream"]
            with (root/(tag+"-"+slot+".log")).open("wb") as log:
                procs[slot]=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
            # Wait for the first AVD's boot/package readiness and Wi-Fi enable
            # acknowledgement BEFORE launching the second. Same policy both orders.
            wait_boot(serial,procs[slot])
            result["bootReadyOrder"].append(slot)
        devices=run(["adb","devices"]).stdout.splitlines()
        if {l.split()[0] for l in devices if l.endswith("\tdevice")}!=set(SERIALS.values()):
            raise Blocked("pair_serials_not_confirmed")
        result["bootedBoth"]=True
        stage="boot_runtime_version"
        result["bootRuntimeVersions"]={}
        for slot in SERIALS:
            with (root/(tag+"-"+slot+".log")).open("rb") as f:
                output=f.read(262144).decode("utf-8",errors="replace")
            try:
                detected=parse_version(output)
            except Blocked:
                detected=None
            result["bootRuntimeVersions"][slot]=".".join(map(str,detected)) if detected else None
            if detected is not None and detected!=expected_version:
                raise Blocked("boot_runtime_version_mismatch")
            if detected is None and require_boot_banner:
                raise Blocked("required_boot_runtime_version_missing")
        result["bootRuntimeVersionConfirmed"]=all(
            v==".".join(map(str,expected_version)) for v in result["bootRuntimeVersions"].values())
        stage="abi"
        for slot,serial in SERIALS.items():
            abi=adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
            kernel=adb(serial,"shell","uname","-m").stdout.strip()
            result["devices"][slot]={"abi":abi if abi in ("x86_64","arm64-v8a","x86","armeabi-v7a") else "other",
                                   "kernel":kernel if kernel in ("x86_64","aarch64","i686","armv7l") else "other"}
            if abi!="x86_64" or kernel!="x86_64":
                raise Blocked("unexpected_guest_abi")
        stage="no_forwarding_control"
        result["noPortMappingsBefore"]=no_mappings()
        if not result["noPortMappingsBefore"]:
            raise Blocked("forwarding_absence_not_confirmed")
        stage="pre_role_readiness_observation"
        snapshots,settled,addresses,readiness=observe_readiness()
        result["preRoleSnapshots"]=snapshots
        result["readinessObservation"]=readiness
        result["settleSeconds"]=SETTLE_SECONDS
        result["addressStability"]=readiness["stableCompletePairVerified"]
        result["bothOwnedWlanAddressesPresent"]=settled["bothOwnedWlanAddressesPresent"]
        result["distinctOwnedWlanAddresses"]=settled["distinctOwnedWlanAddresses"]
        result["routeDiagnostics"]=settled["routeDiagnostics"]
        result["bothDirectWlanRoutes"]=settled["bothDirectWlanRoutes"]
        # Projection only, performed after both snapshots. No kernel route
        # is re-labeled as a real change in app state.
        result["roleProjection"]=role_projection(settled)
        if not result["distinctOwnedWlanAddresses"]:
            result["outcome"]="wlan_addresses_not_distinct_or_missing"
        elif not result["bothDirectWlanRoutes"]:
            result["outcome"]="direct_wlan_routes_not_confirmed"
        elif not result["addressStability"]:
            result["outcome"]="bounded_complete_readiness_not_verified"
        elif not allow_packets:
            result["outcome"]="direct_routes_verified_packet_budget_already_used"
        else:
            stage="pre_packet_admission"
            # The two stable full snapshots authorize setup only. Check exact
            # routes again after executable transfer, before each direction.
            result["diagnosticRoleAssignment"]={"hostSlot":"a","guestSlot":"b"}
            stage="owned_diagnostic"
            remote={}
            try:
                for slot,serial in SERIALS.items():
                    path=adb(serial,"shell","mktemp","-d","/data/local/tmp/black-net.XXXXXX").stdout.strip()
                    if not re.fullmatch(r"/data/local/tmp/black-net\.[A-Za-z0-9]{6}",path):
                        raise Blocked("unexpected_diagnostic_directory")
                    remote[slot]=path+"/udp"
                    adb(serial,"push",exe,remote[slot],timeout=30)
                    adb(serial,"shell","chmod","700",remote[slot])
                result["directions"]={}
                result["packetAdmissionRoutes"]={}
                # Swap sender/receiver on the same physical pair, exactly
                # the existing four-request oracle each direction. Never
                # send when either source-qualified route is no longer valid.
                for source,target,letter in (("a","b","h"),("b","a","g")):
                    direction=source+"To"+target.upper()
                    stage="pre_packet_admission"
                    checks=packet_admission(addresses)
                    result["packetAdmissionRoutes"][direction]=checks
                    if not all(d["direct"] for d in checks.values()):
                        raise Blocked("direct_route_changed_before_packets")
                    stage="owned_diagnostic"
                    result["directPacketsAttempted"]=True
                    result["directions"][direction]=pair_exchange(source,target,addresses,remote,letter)
                result["bothDirectionsPassed"]=all(d["passed"] for d in result["directions"].values())
                result["outcome"]="bidirectional_udp_pass" if result["bothDirectionsPassed"] else "udp_not_fully_verified"
            finally:
                for slot,path in remote.items():
                    adb(SERIALS[slot],"shell","rm","-f",path,timeout=10,check=False)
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
                stage="shared_wifi_order_matrix"
                phases=[]
                report["orderMatrix"]={"fixedDeviceSlots":True,"sameBootPolicy":True,
                    "roleProjectionOnly":True,"maxSharedPacketPhases":1,
                    "readinessPolicy":"two_consecutive_complete_stable_observations",
                    "phases":phases}
                packet_used=False
                for order in LAUNCH_ORDERS:
                    phase_result=phase("shared",root,exe,v,require_boot_banner,order,not packet_used)
                    phases.append(phase_result)
                    packet_used=packet_used or phase_result["directPacketsAttempted"]
                    # The reversed order tests a new variable only once both
                    # initial devices reached an actual route/state observation.
                    if "settled" not in phase_result.get("preRoleSnapshots",{}):
                        break
                    if not phase_result.get("noPortMappingsAfter"):
                        break
                report["orderMatrix"]["outcome"]=matrix_outcome(phases)
                report["orderMatrix"]["sharedPacketPhasesAttempted"]=sum(
                    int(p["directPacketsAttempted"]) for p in phases)
                report["orderMatrix"]["completedBothOrders"]=(len(phases)==2 and all(
                    "settled" in p.get("preRoleSnapshots",{}) for p in phases))
                # Retain the actual packet-bearing phase, if any, as the
                # shared evidence. Otherwise keep the last boundary observation.
                direct=next((p for p in phases if p["directPacketsAttempted"]),phases[-1])
                report["shared"]=direct
                report["directWlanUdpVerified"]=all(direct.get(k) is True for k in
                    ("bootedBoth","distinctOwnedWlanAddresses","bothDirectWlanRoutes","addressStability",
                     "bothDirectionsPassed","noPortMappingsBefore","noPortMappingsAfter"))
                # A legacy control is a different feature setting, not a third
                # unchanged shared run. Only if the full matrix and UDP pass.
                if report["directWlanUdpVerified"] and report["orderMatrix"]["completedBothOrders"]:
                    stage="legacy_control"
                    legacy=phase("legacy",root,exe,v,require_boot_banner,tuple(direct["launchOrder"]),True)
                    report["legacy"]=legacy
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

def matrix_self_test():
    a=ipaddress.IPv4Address("10.0.2.16")
    b=ipaddress.IPv4Address("10.0.2.17")
    assert wifi_status('Wifi is enabled\nWifi is connected to "synthetic"',0)=="enabled_connected"
    assert wifi_status("Wifi is enabled\nWifi is not connected",0)=="enabled_disconnected"
    assert wifi_status("Wifi is disabled",0)=="disabled"
    assert wifi_status("",2)=="query_failed"
    assert link_state("7: wlan0: <BROADCAST,UP,LOWER_UP> mtu 1500 state UP",0)=={
        "outcome":"observed","administrativeUp":True,"lowerUp":True,"operationalState":"up"}
    lp=link_properties("lp{{InterfaceName: wlan0 LinkAddresses: [ 10.0.2.16/24 ] "
        "DnsAddresses: [ ] Routes: [ 10.0.2.0/24 -> 0.0.0.0 wlan0 mtu 0, "
        "0.0.0.0/0 -> 10.0.2.2 wlan0 mtu 0 ]}}",0,a,b)
    assert lp["outcome"]=="observed" and lp["ownedAddressMatchCount"]==1
    assert lp["peerOnLinkRouteCount"]==1 and lp["peerViaGatewayCount"]==1
    assert link_properties("lp{{InterfaceName: eth0 LinkAddresses: [ 10.0.2.16/24 ] "
        "Routes: [ 10.0.2.0/24 -> 0.0.0.0 eth0 ]}}",0,a,b)["wlanBlockCount"]==0
    assert link_properties("InterfaceName: wlan0 LinkAddresses: [ 10.0.2.16/24 ] }}, "
        "InterfaceName: eth0 Routes: [ 10.0.2.0/24 -> 0.0.0.0 wlan0 ]",0,a,b)["completeRouteListCount"]==0
    table=wlan_route_table("10.0.2.0/24 dev wlan0 table 1021 scope link src 10.0.2.16\n"
        "default via 10.0.2.2 dev wlan0 table 1021\n"
        "local 10.0.2.16 dev wlan0 table local\n"
        "10.0.2.0/24 dev eth0",0,a,b)
    assert table["wlanUnicastRouteCount"]==2 and table["peerOnLinkRouteCount"]==1
    assert table["peerViaGatewayCount"]==1 and table["peerOnLinkWithMatchingSourceCount"]==1
    ok={"direct":True,"outcome":"direct_wlan"}
    bad={"direct":False,"outcome":"unreachable"}
    def phase_example(order,failed):
        return {"launchOrder":list(order),"bootReadyOrder":list(order),
                "preRoleSnapshots":{"settled":{}},"routeDiagnostics":{slot:bad if slot==failed else ok for slot in SERIALS},
                "bothDirectWlanRoutes":failed is None}
    x=phase_example(("a","b"),"b")
    y=phase_example(("b","a"),"a")
    assert matrix_outcome([x,y])=="unreachable_tracks_second_launch"
    assert matrix_outcome([x,phase_example(("b","a"),"b")])=="unreachable_tracks_fixed_device_slot"
    assert matrix_outcome([phase_example(("a","b"),"a"),phase_example(("b","a"),"b")])=="unreachable_tracks_first_launch"
    assert matrix_outcome([phase_example(("a","b"),None),phase_example(("b","a"),None)])=="both_orders_direct_routes_verified"
    assert matrix_outcome([x])=="incomplete_matrix"
    p=role_projection(x)
    assert p["a_host"]["guestRouteOutcome"]=="unreachable"
    assert p["b_host"]["hostRouteOutcome"]=="unreachable"
    print("DIRECT_WLAN_ORDER_MATRIX_SELF_TEST_PASS")

def readiness_self_test():
    import copy
    addresses={"a":ipaddress.IPv4Address("10.0.2.16"),"b":ipaddress.IPv4Address("10.0.2.17")}
    ready={"bothOwnedWlanAddressesPresent":True,"distinctOwnedWlanAddresses":True,
           "bothDirectWlanRoutes":True,"addressesUnchangedWithinSnapshot":True,
           "devices":{slot:{"wifiConnection":"enabled_connected"} for slot in SERIALS},
           "routeDiagnostics":{slot:{"direct":True} for slot in SERIALS}}
    assert readiness_complete(ready,addresses)
    assert stable_ready_pair(ready,addresses,ready,addresses)
    incomplete=copy.deepcopy(ready)
    incomplete["bothOwnedWlanAddressesPresent"]=False
    missing=dict(addresses,b=None)
    assert not stable_ready_pair(incomplete,missing,ready,addresses)
    changed=dict(addresses,b=ipaddress.IPv4Address("10.0.2.18"))
    assert not stable_ready_pair(ready,addresses,ready,changed)
    for key in ("bothOwnedWlanAddressesPresent","distinctOwnedWlanAddresses",
                "bothDirectWlanRoutes","addressesUnchangedWithinSnapshot"):
        bad=copy.deepcopy(ready)
        bad[key]=False
        assert not readiness_complete(bad,addresses)
    bad=copy.deepcopy(ready)
    bad["devices"]["b"]["wifiConnection"]="enabled_disconnected"
    assert not readiness_complete(bad,addresses)
    bad=copy.deepcopy(ready)
    bad["routeDiagnostics"]["b"]["direct"]=False
    assert not stable_ready_pair(ready,addresses,bad,addresses)
    assert not readiness_complete(ready,dict(addresses,b=addresses["a"]))
    print("DIRECT_WLAN_READINESS_SELF_TEST_PASS")

def self_test():
    libpulse_self_test()
    route_self_test()
    matrix_self_test()
    readiness_self_test()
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
