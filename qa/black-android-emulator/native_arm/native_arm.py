#!/usr/bin/env python3
"""Native ARM host feasibility, optional clean Android guest. Never use translation."""
import errno
import fcntl
import hashlib
import json
import os
import platform
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

IMAGE="system-images;android-35;google_apis;arm64-v8a"
AVD="black_qa_native_arm"
SERIAL="emulator-5554"
KVM_GET_API_VERSION=0xAE00
KVM_CREATE_VM=0xAE01
ARM_MACHINE=183

def elf_machine(header):
    if len(header)<64 or header[:6]!=b"\x7fELF\x02\x01":
        return None
    return struct.unpack_from("<H",header,18)[0]

def tool(name,*candidates):
    found=shutil.which(name)
    if found:
        return Path(found)
    return next((p for p in candidates if p.is_file() and os.access(p,os.X_OK)),None)

def command(args,timeout=20,env=None,input_data=None):
    return subprocess.run([str(a) for a in args],capture_output=True,timeout=timeout,env=env,input=input_data)

def checked(args,timeout=20,env=None,input_data=None):
    p=command(args,timeout,env,input_data)
    if p.returncode:
        raise RuntimeError("command_failed")
    return p.stdout

def kvm_probe():
    result={"characterDevice":False,"openReadWrite":False,"apiVersion":None,"emptyVmCreated":False}
    try:
        result["characterDevice"]=stat.S_ISCHR(os.stat("/dev/kvm").st_mode)
        if not result["characterDevice"]:
            result["outcome"]="not_character_device"
            return result
        fd=os.open("/dev/kvm",os.O_RDWR|os.O_CLOEXEC)
        try:
            result["openReadWrite"]=True
            result["apiVersion"]=fcntl.ioctl(fd,KVM_GET_API_VERSION,0)
            if result["apiVersion"]!=12:
                result["outcome"]="unexpected_api_version"
                return result
            vm=fcntl.ioctl(fd,KVM_CREATE_VM,0)
            try:
                result["emptyVmCreated"]=True
                result["outcome"]="empty_vm_created"
            finally:
                os.close(vm)
        finally:
            os.close(fd)
    except OSError as e:
        result["errno"]=e.errno
        result["outcome"]={
            errno.ENOENT:"missing_kvm_device",
            errno.EACCES:"kvm_access_denied",
            errno.EPERM:"kvm_operation_not_permitted",
            errno.ENODEV:"kvm_device_unavailable",
            errno.ENOSYS:"kvm_operation_unavailable",
        }.get(e.errno,"kvm_operation_failed")
    return result

def linux_cpu_oracle(report,tmp):
    src=Path(__file__).resolve().parent.parent/"vulkan"/"abi_oracle.c"
    cc=tool("cc")
    if not cc:
        raise RuntimeError("native_host_compiler_missing")
    exe=tmp/"native-arm-host-oracle"
    checked([cc,"-std=c11","-O2","-Wall","-Wextra","-Werror",src,"-o",exe],timeout=60)
    machine=elf_machine(exe.read_bytes()[:64])
    if machine!=ARM_MACHINE:
        raise RuntimeError("host_oracle_not_aarch64")
    data={}
    for role,checksum in (("host",4142101520),("guest",2425424578)):
        d=json.loads(checked([exe,role],timeout=10))
        if d!={"role":role,"compiledArch":"aarch64","pointerBytes":8,"iterations":4096,"checksum":checksum}:
            raise RuntimeError("native_host_cpu_oracle_mismatch")
        data[role]=d
    report["nativeLinuxArmCpu"]={"elfMachine":machine,"oracles":data,"verified":True}

def android_guest(report,emulator,adb,sdkmanager,avdmanager,sdk,tmp):
    env=dict(os.environ,ANDROID_AVD_HOME=str(tmp/"avds"),
             ANDROID_HOME=str(sdk),ANDROID_SDK_ROOT=str(sdk))
    (tmp/"avds").mkdir()
    g=report["androidGuest"]
    def a(*args,timeout=15):
        return checked([adb,"-s",SERIAL,*args],timeout=timeout,env=env)
    proc=None
    stage="adb_isolation"
    try:
        attached=checked([adb,"devices"],env=env).decode().splitlines()
        if any(line.strip() for line in attached[1:]):
            raise RuntimeError("existing_adb_devices")
        stage="public_arm64_image"
        image=sdk/"system-images"/"android-35"/"google_apis"/"arm64-v8a"
        if not (image/"system.img").is_file():
            if not sdkmanager:
                g["outcome"]="arm64_image_and_sdkmanager_unavailable"
                return
            p=command([sdkmanager,"--install",IMAGE],timeout=300,env=env)
            g["imageInstallExit"]=p.returncode
            if p.returncode or not (image/"system.img").is_file():
                g["outcome"]="public_arm64_image_install_failed"
                return
        if not avdmanager:
            g["outcome"]="avdmanager_unavailable"
            return
        stage="create_clean_avd"
        p=command([avdmanager,"create","avd","--force","--name",AVD,"--package",IMAGE],
                  timeout=60,env=env,input_data=b"no\n")
        g["createAvdExit"]=p.returncode
        if p.returncode:
            g["outcome"]="clean_avd_create_failed"
            return
        stage="launch_arm64"
        with (tmp/"emulator-private-temp.log").open("wb") as log:
            proc=subprocess.Popen([str(emulator),"-avd",AVD,"-port","5554","-accel","on",
                  "-no-window","-gpu","swiftshader_indirect","-no-snapshot","-wipe-data",
                  "-no-audio","-no-boot-anim","-cores","2","-memory","2048","-partition-size","4096"],
                  env=env,stdout=log,stderr=subprocess.STDOUT)
        stage="bounded_boot"
        started=time.monotonic()
        while time.monotonic()-started<180:
            if proc.poll() is not None:
                g["emulatorExit"]=proc.returncode
                g["outcome"]="native_emulator_exited_before_boot"
                return
            try:
                if a("shell","getprop","sys.boot_completed",timeout=6).strip()==b"1":
                    a("shell","cmd","package","list","packages",timeout=12)
                    break
            except (RuntimeError,subprocess.TimeoutExpired):
                pass
            time.sleep(2)
        else:
            g["outcome"]="native_android_boot_timeout"
            return
        g["bootWaitSeconds"]=round(time.monotonic()-started,3)
        stage="guest_abi"
        primary=a("shell","getprop","ro.product.cpu.abi").decode().strip()
        kernel=a("shell","uname","-m").decode().strip()
        g["primaryAbi"]=primary if primary in ("arm64-v8a","x86_64","x86","armeabi-v7a") else "other"
        g["kernelMachine"]=kernel if kernel in ("aarch64","x86_64","armv7l","i686") else "other"
        g["nativeBridgeAbsent"]=a("shell","getprop","ro.dalvik.vm.native.bridge").strip() in (b"",b"0")
        if primary!="arm64-v8a" or kernel!="aarch64":
            g["outcome"]="guest_abi_not_native_arm64"
            return
        stage="native_android_userspace_oracle"
        # Inspect actual Android system ELF, do not save or upload the binary.
        machine=elf_machine(a("exec-out","cat","/system/bin/toybox",timeout=20)[:64])
        g["toyboxElfMachine"]=machine
        challenge=b"black-qa-native-arm"
        digest=hashlib.sha256(challenge).hexdigest()
        actual=a("shell","printf '%s' 'black-qa-native-arm' | /system/bin/toybox sha256sum").decode().split()
        g["toyboxSha256OracleVerified"]=machine==ARM_MACHINE and bool(actual) and actual[0]==digest
        g["nativeArmAndroidBootVerified"]=True
        g["nativeArmAndroidUserspaceVerified"]=g["toyboxSha256OracleVerified"]
        g["outcome"]="native_android_userspace_verified" if g["nativeArmAndroidUserspaceVerified"] else "native_boot_only"
    except subprocess.TimeoutExpired:
        g.update(outcome="bounded_command_timeout",failureStage=stage)
    except (RuntimeError,OSError,ValueError):
        g.update(outcome="bounded_guest_probe_failure",failureStage=stage)
    finally:
        if proc is not None:
            try:
                command([adb,"-s",SERIAL,"emu","kill"],timeout=5,env=env)
            except (OSError,subprocess.TimeoutExpired):
                pass
            try:
                proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

def main(path):
    report={"schema":1,"evidenceKind":"public_native_arm_host_feasibility",
            "hostMachine":platform.machine(),"runnerArch":os.environ.get("RUNNER_ARCH","unknown"),
            "nativeLinuxArmCpu":{"verified":False},"kvm":{},"emulator":{},
            "androidGuest":{"attempted":False,"nativeArmAndroidBootVerified":False,
                            "nativeArmAndroidUserspaceVerified":False,"vulkanDrawVerified":False},
            "gameApkBuilt":False,"privateAssetsUsed":False,"sharedGameplayVerified":False,
            "probeCompleted":False}
    stage="host_arch"
    rc=1
    try:
        if report["hostMachine"]!="aarch64" or report["runnerArch"]!="ARM64":
            raise RuntimeError("unexpected_non_arm_host")
        with tempfile.TemporaryDirectory(prefix="black-arm-feasibility-") as d:
            tmp=Path(d)
            stage="linux_host_cpu"
            linux_cpu_oracle(report,tmp)
            stage="kvm_capability"
            report["kvm"]=kvm_probe()
            sdk=Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT") or "/usr/local/lib/android/sdk")
            emulator=tool("emulator",sdk/"emulator"/"emulator")
            adb=tool("adb",sdk/"platform-tools"/"adb")
            sdkmanager=tool("sdkmanager",sdk/"cmdline-tools"/"latest"/"bin"/"sdkmanager")
            avdmanager=tool("avdmanager",sdk/"cmdline-tools"/"latest"/"bin"/"avdmanager")
            machine=elf_machine(emulator.read_bytes()[:64]) if emulator else None
            report["emulator"]={"installed":bool(emulator),"elfMachine":machine,"nativeAarch64Elf":machine==ARM_MACHINE,
                                "adbInstalled":bool(adb),"sdkmanagerInstalled":bool(sdkmanager),
                                "avdmanagerInstalled":bool(avdmanager),"accelerationUsable":False}
            g=report["androidGuest"]
            if not report["kvm"]["emptyVmCreated"]:
                g["outcome"]="blocked_by_kvm"
            elif not emulator or machine!=ARM_MACHINE:
                g["outcome"]="native_emulator_not_installed"
            elif not adb:
                g["outcome"]="adb_not_installed"
            else:
                stage="native_emulator_accel_check"
                p=command([emulator,"-accel-check"],timeout=30)
                report["emulator"]["accelerationUsable"]=p.returncode==0 and bool(re.search(
                    rb"KVM[^\n]*installed and usable",p.stdout+p.stderr,re.I))
                if not report["emulator"]["accelerationUsable"]:
                    g["outcome"]="native_emulator_acceleration_unavailable"
                else:
                    g["attempted"]=True
                    android_guest(report,emulator,adb,sdkmanager,avdmanager,sdk,tmp)
            report["probeCompleted"]=True
            rc=0
    except (RuntimeError,OSError,ValueError,subprocess.TimeoutExpired) as e:
        report["failureStage"]=stage
        report["failureType"]=type(e).__name__
        if isinstance(e,RuntimeError):
            report["failureReason"]=str(e)
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(json.dumps(report,indent=2)+"\n")
        print(json.dumps(report,indent=2))
    return rc

def self_test():
    h=bytearray(64)
    h[:6]=b"\x7fELF\x02\x01"
    struct.pack_into("<H",h,18,183)
    assert elf_machine(h)==183
    struct.pack_into("<H",h,18,62)
    assert elf_machine(h)==62
    assert elf_machine(b"invalid") is None
    print("NATIVE_ARM_FEASIBILITY_SELF_TEST_PASS")

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: native_arm.py REPORT.json | --self-test")
