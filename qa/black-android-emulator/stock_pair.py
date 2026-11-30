#!/usr/bin/env python3
"""Disposable stock Android pair. No APK, game, private assets, or keys."""
import concurrent.futures
import fcntl
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
import time
import zlib
from pathlib import Path

ROLES = {"host": ("emulator-5554", "black_qa_host", 5554, "android.settings.SETTINGS"),
         "guest": ("emulator-5556", "black_qa_guest", 5556, "android.settings.DISPLAY_SETTINGS")}

def command(args, timeout=15, binary=False, required=True):
    p = subprocess.run(args, capture_output=True, timeout=timeout)
    if required and p.returncode:
        raise RuntimeError("command failed: " + args[0] + " (exit " + str(p.returncode) + ")")
    return p.stdout if binary else p.stdout.decode("utf-8", errors="replace").strip()

def adb(serial, *args, **kwargs):
    return command(["adb", "-s", serial, *args], **kwargs)

def uptime(text):
    return int(round(float(text.split()[0]) * 1000))

def bounded_coverage(beats, start, end, limit=350):
    lo = max((i for i,t in enumerate(beats) if t <= start), default=-1)
    hi = next((i for i,t in enumerate(beats) if t >= end), -1)
    if lo < 0 or hi < lo or end <= start:
        return False
    return all(0 < beats[i]-beats[i-1] <= limit for i in range(lo+1, hi+1))

def png_metrics(blob):
    if not blob.startswith(b"\x89PNG\r\n\x1a\n"):
        raise ValueError("not PNG")
    offset, data, size = 8, [], None
    complete = False
    while offset + 12 <= len(blob):
        n, tag = struct.unpack_from(">I4s", blob, offset)
        if offset+n+12 > len(blob):
            raise ValueError("truncated PNG")
        part = blob[offset+8:offset+8+n]
        crc = struct.unpack_from(">I", blob, offset+8+n)[0]
        if zlib.crc32(tag+part) & 0xffffffff != crc:
            raise ValueError("PNG CRC mismatch")
        if tag == b"IHDR":
            size = struct.unpack(">IIBBBBB", part)
        elif tag == b"IDAT":
            data.append(part)
        elif tag == b"IEND":
            complete = True
            break
        offset += n+12
    if size is None or not complete:
        raise ValueError("incomplete PNG")
    w,h,bits,color,comp,filt,interlace = size
    if not (0<w<=4096 and 0<h<=4096 and bits==8 and color in (2,6)
            and comp==filt==interlace==0):
        raise ValueError("unsupported screenshot PNG layout")
    bpp = 3 if color == 2 else 4
    stride = w*bpp
    raw = zlib.decompress(b"".join(data))
    if len(raw) != (stride+1)*h:
        raise ValueError("PNG size mismatch")
    prev = bytearray(stride)
    colors, count, lo, hi = set(), 0, 255, 0
    sx, sy = max(1,w//32), max(1,h//32)
    for y in range(h):
        pos = y*(stride+1)
        ft = raw[pos]
        row = bytearray(raw[pos+1:pos+1+stride])
        if ft not in range(5):
            raise ValueError("unknown PNG filter")
        if ft:
            for x in range(stride):
                a = row[x-bpp] if x>=bpp else 0
                b = prev[x]
                c = prev[x-bpp] if x>=bpp else 0
                if ft == 1:
                    pred = a
                elif ft == 2:
                    pred = b
                elif ft == 3:
                    pred = (a+b)//2
                else:
                    p = a+b-c
                    pa,pb,pc = abs(p-a),abs(p-b),abs(p-c)
                    pred = a if pa<=pb and pa<=pc else b if pb<=pc else c
                row[x] = (row[x]+pred)&255
        if y%sy==0:
            for x in range(0,w,sx):
                rgb = tuple(row[x*bpp:x*bpp+3])
                colors.add(rgb)
                v = sum(rgb)//3
                lo,hi,count = min(lo,v),max(hi,v),count+1
        prev = row
    return {"width":w,"height":h,"sha256":hashlib.sha256(blob).hexdigest(),
            "sampledPixels":count,"distinctSampledRgb":len(colors),
            "brightnessSpan":hi-lo,"nonuniform":len(colors)>=3 and hi-lo>=12}

def self_test():
    def chunk(tag, value):
        return struct.pack(">I",len(value))+tag+value+struct.pack(">I",zlib.crc32(tag+value)&0xffffffff)
    header = struct.pack(">IIBBBBB",2,2,8,2,0,0,0)
    # black/red, then green/blue with a Sub-filtered second row.
    pixels = b"\x00\x00\x00\x00\xff\x00\x00\x01\x00\xff\x00\x00\x01\xff"
    blob = (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",header)+
            chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))
    m = png_metrics(blob)
    assert m["distinctSampledRgb"]==4 and m["nonuniform"]
    assert bounded_coverage([0,100,200,300],50,250)
    assert not bounded_coverage([0,500],50,250)
    assert not bounded_coverage([100,200],50,150)
    assert not bounded_coverage([0,100,200],150,100)
    assert uptime("123.45 55.01")==123450
    settings="  topResumedActivity=ActivityRecord{1 u0 com.android.settings/.Settings t1}"
    focus="  mCurrentFocus=Window{2 u0 com.android.settings/.Settings}"
    assert foreground_state(settings,focus)["settingsConfirmed"]
    assert foreground_state(" ResumedActivity: ActivityRecord{3 u0 com.android.settings/.Settings}",focus)["settingsConfirmed"]
    assert not foreground_state(settings," mCurrentFocus=Window{4 u0 com.android.systemui/.LockScreen}")["settingsConfirmed"]
    assert not foreground_state(" mLastResumedActivity=ActivityRecord{3 u0 com.android.settings/.Settings}",focus)["settingsConfirmed"]
    assert not foreground_state(settings," mCurrentFocus=Window{4 u0 other.com.android.settings/.Other}")["settingsConfirmed"]
    assert foreground_state(settings," mFocusedWindow=Window{4 u0 com.android.permissioncontroller/.PermissionActivity}")["focusCategory"]=="permission"
    assert not foreground_state(settings," mFocusedApp=ActivityRecord{3 u0 com.android.settings/.Settings} ")["settingsConfirmed"]
    assert not foreground_state(settings,focus+"\n mCurrentFocus=Window{4 u0 com.android.systemui/.LockScreen}")["settingsConfirmed"]
    assert not foreground_state(settings+"\n ResumedActivity: ActivityRecord{5 u0 com.android.systemui/.LockScreen}",focus)["settingsConfirmed"]
    assert foreground_state(settings,focus+"\n mCurrentFocus=Window{6 u0 com.android.settings/.Settings}")["settingsConfirmed"]
    assert cpu_checksum("host")==4142101520
    assert cpu_checksum("guest")==2425424578
    assert cpu_checksum("host")!=cpu_checksum("guest")
    print("STOCK_LAB_SELF_TEST_PASS")

def wait_boot(serial):
    start=time.monotonic()
    while time.monotonic()-start<240:
        try:
            if adb(serial,"shell","getprop","sys.boot_completed",timeout=8)=="1":
                adb(serial,"shell","cmd","package","list","packages",timeout=15)
                return round(time.monotonic()-start,3)
        except (RuntimeError,subprocess.TimeoutExpired):
            pass
        time.sleep(2)
    raise RuntimeError("bounded Android boot/package-manager wait expired")

def identify(serial):
    abi=adb(serial,"shell","getprop","ro.product.cpu.abi")
    abilist=adb(serial,"shell","getprop","ro.product.cpu.abilist").split(",")
    machine=adb(serial,"shell","uname","-m")
    bridge=adb(serial,"shell","getprop","ro.dalvik.vm.native.bridge")
    result={"primaryAbi":abi,"abiList":abilist,"kernelMachine":machine,
            "nativeBridge":bridge or "not_reported","nativeArmVerified":False,
            "nativeX86_64Verified":abi==machine=="x86_64"}
    if not result["nativeX86_64Verified"]:
        raise RuntimeError("expected x86_64 guest ABI and kernel")
    return result

def graphics(serial):
    sf=adb(serial,"shell","dumpsys","SurfaceFlinger",timeout=25)
    gles=next((l.strip()[:300] for l in sf.splitlines() if l.strip().startswith("GLES:")),None)
    features=adb(serial,"shell","pm","list","features")
    vk=[l for l in features.splitlines() if l.startswith("feature:android.hardware.vulkan.")]
    query="unavailable"
    try:
        raw=adb(serial,"shell","cmd","gpu","vkjson",timeout=30)
        d=json.loads(raw)
        if isinstance(d,dict) and isinstance(d.get("devices"),list):
            query="physical_devices_enumerated" if d["devices"] else "no_devices_enumerated"
        else:
            query="json_schema_unrecognized"
    except (ValueError,RuntimeError,subprocess.TimeoutExpired):
        pass
    return {"surfaceFlingerGles":gles,"glesReported":gles is not None,
            "vulkanAdvertisedFeatures":vk,"vulkanEnumeration":query,"vulkanDrawVerified":False}

def foreground_state(activities, windows):
    """Bounded categories; never return raw dumps or accept a stale marker."""
    resumed=[l for l in activities.splitlines()
             if re.search(r"(?:^|\s)(?:topResumedActivity|mResumedActivity|ResumedActivity)\s*[:=]",l,re.I)]
    # Prefer the current-focus marker. A focused app is not a focused window.
    focus=[l for l in windows.splitlines() if re.search(r"(?:^|\s)mCurrentFocus\s*[:=]",l,re.I)]
    if not focus:
        focus=[l for l in windows.splitlines() if re.search(r"(?:^|\s)mFocusedWindow\s*[:=]",l,re.I)]
    def line_category(line):
        match=re.search(r"(?<![\w.])([a-zA-Z][\w]*(?:\.[\w]+)+)/[\w.$]+",line)
        package=match.group(1) if match else ""
        if package=="com.android.settings":
            return "settings"
        if package in ("com.google.android.setupwizard","com.android.provision"):
            return "setup"
        if package in ("com.google.android.permissioncontroller","com.android.permissioncontroller"):
            return "permission"
        if package in ("com.google.android.apps.nexuslauncher","com.android.launcher3"):
            return "launcher"
        if package=="com.android.systemui":
            return "systemui"
        return "other_or_missing"
    def category(lines):
        cats={line_category(l) for l in lines}
        return next(iter(cats)) if len(cats)==1 else ("ambiguous" if cats else "other_or_missing")
    state={"resumedMarkerCount":len(resumed),"focusMarkerCount":len(focus),
           "resumedCategory":category(resumed),"focusCategory":category(focus)}
    state["settingsConfirmed"]=state["resumedCategory"]=="settings" and state["focusCategory"]=="settings"
    return state

def read_foreground(serial):
    activities=adb(serial,"shell","dumpsys","activity","activities",timeout=8)
    # Android 35's "windows" selector omits display-level current focus.
    windows=adb(serial,"shell","dumpsys","window","displays",timeout=8)
    state=foreground_state(activities,windows)
    state["windowQuery"]="displays"
    if state["focusMarkerCount"]==0:
        windows=adb(serial,"shell","dumpsys","window",timeout=12)
        state=foreground_state(activities,windows)
        state["windowQuery"]="full"
    return state

def screenshot(serial,action,diagnostic):
    adb(serial,"shell","wm","size","720x1280")
    adb(serial,"shell","wm","density","320")
    adb(serial,"shell","settings","put","system","screen_off_timeout","600000")
    adb(serial,"shell","input","keyevent","KEYCODE_WAKEUP")
    adb(serial,"shell","wm","dismiss-keyguard")
    # Only on disposable stock AVDs: start a fresh Settings activity.
    adb(serial,"shell","am","force-stop","com.android.settings")
    launched=adb(serial,"shell","am","start","--user","0","-a",action,"-p","com.android.settings",timeout=15)
    diagnostic["launchRequestAcknowledged"]="Starting: Intent" in launched
    diagnostic["launchExplicitError"]=bool(re.search(r"(?:^|\n)\s*(?:Error:|Exception|SecurityException)",launched))
    # Non-waiting launch is not activity evidence; the independent foreground gate decides.
    if not diagnostic["launchRequestAcknowledged"] or diagnostic["launchExplicitError"]:
        raise RuntimeError("stock settings launch request not acknowledged")
    deadline=time.monotonic()+25
    diagnostic["observations"]=0
    while time.monotonic()<deadline:
        state=read_foreground(serial)
        diagnostic.update(state)
        diagnostic["observations"]+=1
        if state["settingsConfirmed"]:
            break
        time.sleep(0.5)
    else:
        raise RuntimeError("stock settings foreground not independently confirmed")
    blob=adb(serial,"exec-out","screencap","-p",timeout=20,binary=True)
    after=read_foreground(serial)
    diagnostic["afterCapture"]=after
    if not after["settingsConfirmed"]:
        raise RuntimeError("stock settings foreground changed during capture")
    metrics=png_metrics(blob)
    metrics["stockSettingsForeground"]=True
    metrics["stockIntent"]=action
    if not metrics["nonuniform"]:
        raise RuntimeError("stock screenshot lacks pixel variation")
    return metrics

def timing(serial):
    # Independent device-side shell heartbeat and host ADB polling streams.
    # Compare guest uptime within a role, not across devices or with host clocks.
    heartbeat=subprocess.Popen(["adb","-s",serial,"shell",
        "i=0; while [ \"$i\" -lt 45 ]; do cat /proc/uptime; i=$((i+1)); sleep 0.10; done"],
        stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
    samples=[]
    try:
        time.sleep(0.35)
        origin=time.monotonic()
        # Deliberately omit slots between 0.4 s and 1.8 s.
        for slot in (0,1,2,9,10,11,12,13):
            deadline=origin+slot*0.2
            now=time.monotonic()
            if now>deadline+0.2:
                continue
            time.sleep(max(0,deadline-now))
            a=time.monotonic()
            guest=uptime(adb(serial,"shell","cat","/proc/uptime",timeout=5))
            b=time.monotonic()
            samples.append((round((a-origin)*1000),round((b-a)*1000),guest))
        out,_=heartbeat.communicate(timeout=12)
        if heartbeat.returncode:
            raise RuntimeError("device heartbeat failed")
    finally:
        if heartbeat.poll() is None:
            heartbeat.kill()
            heartbeat.communicate()
    beats=[uptime(l) for l in out.decode().splitlines() if l.strip()]
    if len(samples)<3 or len(beats)<3:
        raise RuntimeError("insufficient independent timing observations")
    if any(b<=a for a,b in zip(beats,beats[1:])):
        raise RuntimeError("device heartbeat timestamps not strictly increasing")
    gaps=[]
    for a,b in zip(samples,samples[1:]):
        host_gap=b[0]-a[0]
        if host_gap>350:
            gaps.append({"hostObservationGapMs":host_gap,"guestPollIntervalMs":b[2]-a[2],
                         "deviceShellHeartbeatCovered":bounded_coverage(beats,a[2],b[2])})
    elapsed=samples[-1][0]-samples[0][0]
    return {"pollCount":len(samples),"heartbeatCount":len(beats),
            "observedPollHz":round((len(samples)-1)*1000/elapsed,3) if elapsed>0 else None,
            "maxAdbRttMs":max(x[1] for x in samples),
            "maxDeviceHeartbeatGapMs":max(b-a for a,b in zip(beats,beats[1:])),
            "deliberateObserverPause":True,"gaps":gaps,
            "deviceShellProgressDuringLongObserverGap":any(g["hostObservationGapMs"]>1000 and
                    g["deviceShellHeartbeatCovered"] for g in gaps),
            "engineSignalAvailable":False,"engineContinuityProven":False}

def cpu_checksum(role):
    x={"host":0x12345678,"guest":0x87654321}[role]
    for _ in range(4096):
        x^=(x<<13)&0xffffffff
        x^=x>>17
        x^=(x<<5)&0xffffffff
    return x

def elf_machine(path):
    h=Path(path).read_bytes()[:64]
    if len(h)!=64 or h[:6]!=b"\x7fELF\x02\x01":
        raise RuntimeError("expected a little-endian ELF64 executable")
    return struct.unpack_from("<H",h,18)[0]

def cpu_probe(serial,role,executable,arch):
    """Direct shell execution only. Do not change bridge, SELinux, or binfmt."""
    machine={"x86_64":62,"aarch64":183}[arch]
    if elf_machine(executable)!=machine:
        raise RuntimeError("CPU probe ELF architecture mismatch")
    remote=adb(serial,"shell","mktemp","-d","/data/local/tmp/black-qa-cpu.XXXXXX")
    if not re.fullmatch(r"/data/local/tmp/black-qa-cpu\.[A-Za-z0-9]{6}",remote):
        raise RuntimeError("unexpected disposable CPU directory")
    result={"requestedArch":arch,"elfMachine":machine,"verified":False}
    try:
        dest=remote+"/probe"
        adb(serial,"push",str(executable),dest,timeout=20)
        adb(serial,"shell","chmod","700",dest)
        try:
            p=subprocess.run(["adb","-s",serial,"shell",dest,role],capture_output=True,timeout=30)
        except subprocess.TimeoutExpired:
            result["outcome"]="shell_execution_timeout"
            return result
        result["exitCode"]=p.returncode
        if p.returncode!=0:
            # Classify only known failure categories; never retain arbitrary stderr.
            message=(p.stdout+p.stderr).decode("utf-8",errors="replace").lower()
            if "exec format error" in message or "cannot execute binary file" in message or "not executable: " in message:
                outcome="direct_shell_exec_format_rejected"
            elif "permission denied" in message:
                outcome="direct_shell_permission_denied"
            elif "no such file or directory" in message or "not found" in message:
                outcome="direct_shell_loader_or_file_unavailable"
            else:
                outcome="direct_shell_nonzero_unclassified"
            result["outcome"]=outcome
            return result
        try:
            data=json.loads(p.stdout.decode().strip())
        except (ValueError,UnicodeError):
            result["outcome"]="invalid_oracle_output"
            return result
        expected={"role":role,"compiledArch":arch,"pointerBytes":8,"iterations":4096,"checksum":cpu_checksum(role)}
        if not isinstance(data,dict) or data!=expected or any(type(data[k]) is not int for k in ("pointerBytes","iterations","checksum")):
            result["outcome"]="oracle_mismatch"
            return result
        result.update(expected)
        result["verified"]=True
        result["outcome"]="oracle_pass"
        return result
    finally:
        adb(serial,"shell","rm","-rf",remote,timeout=10)

def vulkan_probe(serial,role,executable):
    # Disposable AVD only. No package installation, no network inputs, no raw images.
    remote=adb(serial,"shell","mktemp","-d","/data/local/tmp/black-qa-vk.XXXXXX")
    if not re.fullmatch(r"/data/local/tmp/black-qa-vk\.[A-Za-z0-9]{6}",remote):
        raise RuntimeError("unexpected disposable Vulkan directory")
    try:
        dest=remote+"/probe"
        adb(serial,"push",str(executable),dest,timeout=20)
        adb(serial,"shell","chmod","700",dest)
        p=subprocess.run(["adb","-s",serial,"shell",dest,role],capture_output=True,timeout=45)
        try:
            result=json.loads(p.stdout.decode().strip())
        except (ValueError,UnicodeError):
            raise RuntimeError("Vulkan executable did not return bounded JSON")
        keys={"role","stage","vkResult","apiVersion","width","height","trianglePixels","clearPixels",
              "otherPixels","centerMatches","cornersClear","drawReadbackVerified"}
        if not isinstance(result,dict) or set(result)!=keys or result["role"]!=role:
            raise RuntimeError("unexpected Vulkan evidence schema or role")
        # Whitelist all output rather than publishing arbitrary process strings.
        stages={"init","instance","enumerate_count","physical_count","physical_alloc","enumerate_devices",
                "graphics_queue_and_format","device","image","image_memory_type","image_memory","bind_image",
                "image_view","readback_buffer","readback_memory_type","readback_memory","bind_readback",
                "render_pass","framebuffer","vertex_shader","fragment_shader","pipeline_layout","graphics_pipeline",
                "command_pool","command_buffer","begin_commands","end_commands","fence","submit","fence_wait",
                "map_readback","invalidate_readback","pixel_oracle","pixel_oracle_pass"}
        if result["stage"] not in stages or any(type(result[k]) is not int for k in
                ("vkResult","apiVersion","width","height","trianglePixels","clearPixels","otherPixels")):
            raise RuntimeError("invalid Vulkan stage or counters")
        if any(type(result[k]) is not bool for k in ("centerMatches","cornersClear","drawReadbackVerified")):
            raise RuntimeError("invalid Vulkan flags")
        result["exitCode"]=p.returncode
        result["verified"]=(p.returncode==0 and result["stage"]=="pixel_oracle_pass" and result["vkResult"]==0
            and result["apiVersion"]>=4194304 and result["width"]==32 and result["height"]==32
            and 260<=result["trianglePixels"]<=310
            and result["trianglePixels"]+result["clearPixels"]==1024 and result["otherPixels"]==0
            and result["centerMatches"] and result["cornersClear"] and result["drawReadbackVerified"])
        return result
    finally:
        adb(serial,"shell","rm","-rf",remote,timeout=10)

def main(path):
    report={"schema":1,"evidenceKind":"clean_stock_avds_only",
            "expectedImage":"system-images;android-35;google_apis;x86_64",
            "roles":{},"gameApkBuilt":False,"gameApkInstalled":False,
            "privateAssetsUsed":False,"readyCommitProven":False,"sharedGameplayVerified":False,
            "success":False}
    procs=[]
    stage="host_kvm"
    try:
        with tempfile.TemporaryDirectory(prefix="black-stock-") as tmp:
            try:
                fd=os.open("/dev/kvm",os.O_RDWR)
                try:
                    version=fcntl.ioctl(fd,0xAE00,0)
                finally:
                    os.close(fd)
                report["hostKvmApiVersion"]=version
                if version!=12:
                    raise RuntimeError("KVM_GET_API_VERSION != 12")
                acc=command(["emulator","-accel-check"])
                report["emulatorAccelerationUsable"]=bool(re.search(r"KVM[^\n]*installed and usable",acc,re.I))
                if not report["emulatorAccelerationUsable"]:
                    raise RuntimeError("emulator acceleration not reported usable")
                stage="launch_pair"
                if not os.environ.get("ANDROID_AVD_HOME"):
                    raise RuntimeError("ANDROID_AVD_HOME must point to dedicated clean AVD directory")
                command(["adb","start-server"])
                if len(command(["adb","devices"]).splitlines())!=1:
                    raise RuntimeError("ADB already has attached devices; refuse launch")
                for role,(serial,name,port,action) in ROLES.items():
                    log=open(Path(tmp)/f"{role}.log","wb")
                    try:
                        p=subprocess.Popen(["emulator","-avd",name,"-port",str(port),
                            "-accel","on","-no-window","-gpu","swiftshader_indirect",
                            "-no-snapshot","-wipe-data","-no-audio","-no-boot-anim",
                            "-cores","2","-memory","2048","-partition-size","4096"],
                            stdout=log,stderr=subprocess.STDOUT)
                        procs.append((serial,p))
                    finally:
                        log.close()
                stage="boot_pair"
                with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
                    futures={r:pool.submit(wait_boot,x[0]) for r,x in ROLES.items()}
                    for role,future in futures.items():
                        report["roles"][role]={"serial":ROLES[role][0],"bootWaitSeconds":future.result()}
                devices=command(["adb","devices"]).splitlines()
                online={line.split()[0] for line in devices if line.endswith("\tdevice")}
                report["twoDistinctOnlineSerials"]=online=={x[0] for x in ROLES.values()}
                if not report["twoDistinctOnlineSerials"]:
                    raise RuntimeError("ADB did not identify exactly two intended online devices")
                errors=[]
                def observe(role,key,fn):
                    try:
                        report["roles"][role][key]=fn()
                    except Exception as e:
                        error={"role":role,"stage":key,"type":type(e).__name__}
                        if isinstance(e,RuntimeError):
                            error["reason"]=str(e)
                        errors.append(error)
                stage="pair_observations"
                for role,(serial,name,port,action) in ROLES.items():
                    observe(role,"abi",lambda:identify(serial))
                    observe(role,"graphics",lambda:graphics(serial))
                with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
                    futures={r:pool.submit(timing,x[0]) for r,x in ROLES.items()}
                    for role,future in futures.items():
                        observe(role,"timing",future.result)
                for role,(serial,name,port,action) in ROLES.items():
                    diagnostic={}
                    report["roles"][role]["foregroundDiagnostic"]=diagnostic
                    observe(role,"screenshotMetrics",lambda:screenshot(serial,action,diagnostic))
                if all("screenshotMetrics" in report["roles"][r] for r in ROLES):
                    report["distinctScreenshotDigests"]=(report["roles"]["host"]["screenshotMetrics"]["sha256"]
                        !=report["roles"]["guest"]["screenshotMetrics"]["sha256"])
                    if not report["distinctScreenshotDigests"]:
                        errors.append({"stage":"screenshot_pair","reason":"stock role screenshot digests identical"})
                else:
                    report["distinctScreenshotDigests"]=None
                executable=os.environ.get("BLACK_QA_VULKAN_PROBE")
                report["vulkanDrawRequested"]=bool(executable)
                if executable:
                    executable=Path(executable)
                    for role,(serial,name,port,action) in ROLES.items():
                        observe(role,"vulkanDraw",lambda:vulkan_probe(serial,role,executable))
                        result=report["roles"][role].get("vulkanDraw",{})
                        if not result.get("verified",False):
                            errors.append({"role":role,"stage":"vulkanDraw","reason":"draw/readback oracle not verified"})
                        elif "graphics" in report["roles"][role]:
                            report["roles"][role]["graphics"]["vulkanDrawVerified"]=True
                    report["bothVulkanDrawsVerified"]=all(report["roles"][r].get("vulkanDraw",{}).get("verified",False) for r in ROLES)
                else:
                    report["bothVulkanDrawsVerified"]=False
                abi_dir=os.environ.get("BLACK_QA_ABI_DIR")
                report["abiExecutionRequested"]=bool(abi_dir)
                if abi_dir:
                    abi_dir=Path(abi_dir)
                    for role,(serial,name,port,action) in ROLES.items():
                        row=report["roles"][role]
                        observe(role,"x86Cpu",lambda:cpu_probe(serial,role,abi_dir/"black-qa-cpu-x86_64","x86_64"))
                        if not row.get("x86Cpu",{}).get("verified",False):
                            errors.append({"role":role,"stage":"x86Cpu","reason":"native control not verified"})
                        # An optional direct-shell compatibility observation; not an app NativeBridge test.
                        try:
                            arm=cpu_probe(serial,role,abi_dir/"black-qa-cpu-arm64","aarch64")
                            row["arm64Cpu"]=arm
                            row["arm64CpuExecutionViaTranslationVerified"]=(arm["verified"] and
                                row.get("abi",{}).get("nativeX86_64Verified",False))
                        except (RuntimeError,subprocess.TimeoutExpired,OSError) as e:
                            row["arm64Cpu"]={"outcome":"probe_infrastructure_error","type":type(e).__name__,"verified":False}
                            row["arm64CpuExecutionViaTranslationVerified"]=False
                        row["arm64VulkanViaTranslationVerified"]=False
                        row["arm64VulkanAttempted"]=False
                        if row["arm64CpuExecutionViaTranslationVerified"]:
                            row["arm64VulkanAttempted"]=True
                            try:
                                arm_vk=abi_dir/"black-qa-vulkan-arm64"
                                if elf_machine(arm_vk)!=183:
                                    raise RuntimeError("ARM64 Vulkan ELF mismatch")
                                row["arm64Vulkan"]=vulkan_probe(serial,role,arm_vk)
                                row["arm64VulkanViaTranslationVerified"]=row["arm64Vulkan"]["verified"]
                            except (RuntimeError,subprocess.TimeoutExpired,OSError) as e:
                                row["arm64Vulkan"]={"outcome":"draw_not_verified","type":type(e).__name__,"verified":False}
                    report["bothX86CpuOraclesVerified"]=all(report["roles"][r].get("x86Cpu",{}).get("verified",False) for r in ROLES)
                    report["bothArm64CpuViaTranslationVerified"]=all(report["roles"][r]["arm64CpuExecutionViaTranslationVerified"] for r in ROLES)
                    report["bothArm64VulkanViaTranslationVerified"]=all(report["roles"][r]["arm64VulkanViaTranslationVerified"] for r in ROLES)
                report["nativeArmExecutionVerified"]=False
                report["observationErrors"]=errors
                if errors:
                    raise RuntimeError("one or more independent stock observations failed")
                report["success"]=True
            finally:
                for serial,proc in procs:
                    try:
                        adb(serial,"emu","kill",timeout=5,required=False)
                    except (RuntimeError,subprocess.TimeoutExpired):
                        pass
                    try:
                        proc.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait()
    except Exception as e:
        report["failureStage"]=stage
        report["failureType"]=type(e).__name__
        if isinstance(e,RuntimeError):
            report["failureReason"]=str(e)
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(json.dumps(report,indent=2)+"\n")
        print(json.dumps(report,indent=2))
    return 0 if report["success"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: stock_pair.py REPORT.json | --self-test")
