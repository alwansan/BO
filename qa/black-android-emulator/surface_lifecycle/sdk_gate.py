"""Inventory-first public SDK admission, only for the new surface test.

No repeat of the failed bundled install. Only a package proved absent by
local inventory may receive one individual stable-channel install attempt.
No repair/deletion of incomplete installs, mirrors, or license acceptance.
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile

PACKAGE_SPECS={
    "platforms;android-35":("platforms/android-35",("android.jar",),()),
    "build-tools;35.0.0":("build-tools/35.0.0",
                           ("aapt2","d8","zipalign","apksigner","lib/d8.jar","lib/apksigner.jar"),
                           ("aapt2","d8","zipalign","apksigner")),
    "system-images;android-35;google_apis;x86_64":(
        "system-images/android-35/google_apis/x86_64",
        ("system.img","ramdisk.img","kernel-ranchu"),()),
}

def initial_data(root,target,revision):
    # Public QEMU AVD_IMAGE_LIST maps INITDATA to userdata.img and INITZIP
    # to data. createUserData supports generating ext4 from that directory;
    # creatUserDataExt4Img selects an empty image when empty_data_disk exists.
    # Narrow alternate to the actual observed Android 35 r09 package.
    # The empty-data sentinel may legitimately have length zero.
    raw=target/"userdata.img"
    data=target/"data"
    marker=data/"empty_data_disk"
    try:
        if (raw.is_file() and not raw.is_symlink()
            and raw.resolve().is_relative_to(target.resolve()) and raw.stat().st_size>0
            and not data.exists() and not data.is_symlink()):
            return "userdata_image"
        if (revision==[9,0,0] and not raw.exists() and not raw.is_symlink()
            and data.is_dir() and not data.is_symlink()
            and data.resolve().is_relative_to(target.resolve())
            and data.resolve().is_relative_to(root.resolve())
            and marker.is_file() and not marker.is_symlink()
            and marker.resolve().is_relative_to(data.resolve())):
            return "official_empty_data_marker"
    except OSError:
        pass
    return "unverified_or_ambiguous"

def inventory(root,package):
    relative,required,executables=PACKAGE_SPECS[package]
    target=root/relative
    result={"state":"absent","metadataMatches":False,"revision":None,
            "missingRequiredFiles":[],"nonExecutableTools":[],"platformJarReadable":None,
            "initialDataLayout":None}
    # A broken symlink or a non-directory is incomplete, not absence.
    if not target.exists() and not target.is_symlink():
        return result
    result["state"]="incomplete"
    if not target.is_dir() or not target.resolve().is_relative_to(root.resolve()):
        return result
    try:
        tree=ET.parse(target/"package.xml")
        local=[el for el in tree.iter() if el.tag.split("}")[-1]=="localPackage"]
        if len(local)==1 and local[0].get("path")==package:
            revisions=[el for el in local[0] if el.tag.split("}")[-1]=="revision"]
            if len(revisions)==1:
                parts={el.tag.split("}")[-1]:el.text for el in revisions[0]}
                if ("major" in parts and all(re.fullmatch(r"[0-9]{1,6}",parts.get(key,"0") or "")
                    for key in ("major","minor","micro")) and "preview" not in parts):
                    result["revision"]=[int(parts.get(key,"0")) for key in ("major","minor","micro")]
                    result["metadataMatches"]=True
    except (ET.ParseError,OSError,ValueError):
        pass
    for name in required:
        file=target/name
        try:
            present=file.is_file() and file.resolve().is_relative_to(root.resolve()) and file.stat().st_size>0
        except OSError:
            present=False
        if not present: result["missingRequiredFiles"].append(name)
    result["nonExecutableTools"]=[name for name in executables if not os.access(target/name,os.X_OK)]
    if package=="platforms;android-35":
        result["platformJarReadable"]=False
        try:
            with zipfile.ZipFile(target/"android.jar") as jar:
                result["platformJarReadable"]="android/app/Activity.class" in jar.namelist()
        except (OSError,zipfile.BadZipFile):
            pass
    if package=="system-images;android-35;google_apis;x86_64":
        result["initialDataLayout"]=initial_data(root,target,result["revision"])
        if result["initialDataLayout"]=="unverified_or_ambiguous":
            result["missingRequiredFiles"].append("initial_data_layout")
    exact_revision=(package!="build-tools;35.0.0" or result["revision"]==[35,0,0])
    if (result["metadataMatches"] and exact_revision and not result["missingRequiredFiles"]
        and not result["nonExecutableTools"] and result["platformJarReadable"] is not False):
        result["state"]="present"
    return result

def classify(text):
    """Fixed categories only, never retain the raw SDK output."""
    text=text.lower()
    rules=(
        ("license_not_accepted",r"licenses? (?:have |has )?not (?:been )?accepted|license.*not accepted|license.*acceptance"),
        ("disk_space",r"no space left on device|not enough (?:disk )?space|insufficient (?:disk )?space|disk full"),
        ("checksum_or_integrity",r"checksum|hash mismatch|digest mismatch"),
        ("archive_or_unpack",r"not in gzip format|zip exception|zipexception|invalid zip|unexpected end of (?:file|archive)|error (?:while )?unpacking"),
        ("permission_denied",r"permission denied|access is denied|read-only file system"),
        ("dns",r"unknownhostexception|unknown host|temporary failure in name resolution|name or service not known"),
        ("tls",r"sslhandshakeexception|certificate|pkix|tls handshake"),
        ("timeout",r"timed out|timeoutexception"),
        ("http_429",r"(?:http(?: response)?(?: code| status)?|response code|status code)\s*[:=]?\s*429\b|429 too many requests"),
        ("http_403",r"(?:http(?: response)?(?: code| status)?|response code|status code)\s*[:=]?\s*403\b|403 forbidden"),
        ("http_404",r"(?:http(?: response)?(?: code| status)?|response code|status code)\s*[:=]?\s*404\b|404 not found"),
        ("http_5xx",r"(?:http(?: response)?(?: code| status)?|response code|status code)\s*[:=]?\s*5[0-9]{2}\b"),
        ("connection",r"connection reset|connection refused|network is unreachable|connection aborted"),
        ("package_unavailable",r"failed to find package|package.*not found|failed to find.*package"),
    )
    matches=[name for name,pattern in rules if re.search(pattern,text)]
    return matches if matches else ["unclassified"]

def install_absent(root,package,timeout=420):
    # No input/yes pipe: EOF, never accept licenses. One exact stable package.
    sdkmanager=shutil.which("sdkmanager")
    if not sdkmanager:
        return {"attempted":False,"exitCode":None,"categories":["sdkmanager_unavailable"]}
    try:
        result=subprocess.run([sdkmanager,"--sdk_root="+str(root),"--channel=0","--install",package],
                              input="",capture_output=True,text=True,errors="replace",timeout=timeout)
    except subprocess.TimeoutExpired:
        return {"attempted":True,"exitCode":None,"categories":["command_timeout"]}
    except OSError:
        return {"attempted":True,"exitCode":None,"categories":["command_launch_failed"]}
    return {"attempted":True,"exitCode":result.returncode,
            "categories":classify(result.stdout+"\n"+result.stderr) if result.returncode else []}

def prepare(root,report,*,observe=inventory,install=install_absent):
    report["policy"]="inventory_first_verified_initial_data_layout_no_retry"
    report["previousBundledInstallRepeated"]=False
    report["availableGiBAtStart"]=shutil.disk_usage(root).free//(1024**3)
    entries=report["packages"]={}
    for package in PACKAGE_SPECS:
        entries[package]={"before":observe(root,package),"install":None,"after":None}
    if any(entry["before"]["state"] not in ("present","absent") for entry in entries.values()):
        report["outcome"]="incomplete_local_package"
        return False
    if not any(entry["before"]["state"]=="present" for entry in entries.values()):
        # No evidence that any part of the failed bundle can be skipped.
        report["outcome"]="no_verified_existing_package"
        return False
    for package,entry in entries.items():
        if entry["before"]["state"]=="present":
            continue
        entry["install"]=install(root,package)
        entry["after"]=observe(root,package)
        if entry["install"]["exitCode"]!=0 or entry["after"]["state"]!="present":
            report["outcome"]="individual_missing_package_not_admitted"
            return False
    report["finalInventory"]={package:observe(root,package) for package in PACKAGE_SPECS}
    if any(v["state"]!="present" for v in report["finalInventory"].values()):
        report["outcome"]="final_inventory_incomplete"
        return False
    report["outcome"]="existing_and_individually_verified_packages"
    return True

def self_test():
    with tempfile.TemporaryDirectory(prefix="sdk-gate-oracle-") as tmp:
        root=Path(tmp)
        platform,tools,image=PACKAGE_SPECS
        def populate(package):
            relative,required,executables=PACKAGE_SPECS[package]
            target=root/relative;target.mkdir(parents=True,exist_ok=True)
            rev="<major>35</major><minor>0</minor><micro>0</micro>"
            (target/"package.xml").write_text('<root><localPackage path="'+package+'"><revision>'+rev+
                '</revision></localPackage></root>')
            for name in required:
                file=target/name;file.parent.mkdir(parents=True,exist_ok=True)
                if name=="android.jar":
                    with zipfile.ZipFile(file,"w") as jar:jar.writestr("android/app/Activity.class",b"fixture")
                else:file.write_bytes(b"fixture")
                if name in executables:file.chmod(0o700)
            if package==image:
                (target/"userdata.img").write_bytes(b"fixture")
        calls=[]
        def fake_install(path,package):
            assert path==root and package not in calls
            calls.append(package);populate(package)
            return {"attempted":True,"exitCode":0,"categories":[]}
        report={}
        assert not prepare(root,report,install=fake_install) and not calls
        assert report["outcome"]=="no_verified_existing_package"
        populate(platform);populate(tools)
        assert inventory(root,platform)["state"]=="present"
        assert inventory(root,tools)["state"]=="present"
        assert inventory(root,image)["state"]=="absent"
        assert prepare(root,report,install=fake_install) and calls==[image]
        assert all(v["state"]=="present" for v in report["finalInventory"].values())
        calls.clear()
        assert prepare(root,{},install=fake_install) and not calls
        image_dir=root/PACKAGE_SPECS[image][0]
        assert inventory(root,image)["initialDataLayout"]=="userdata_image"
        (image_dir/"userdata.img").unlink()
        assert inventory(root,image)["state"]=="incomplete"
        data=image_dir/"data"
        data.mkdir()
        marker=data/"empty_data_disk"
        marker.touch()
        # Wrong revision must not authorize this narrow alternate.
        assert inventory(root,image)["state"]=="incomplete"
        package_xml=image_dir/"package.xml"
        package_xml.write_text(package_xml.read_text().replace("<major>35</major>","<major>9</major>"))
        assert inventory(root,image)["state"]=="present"
        assert inventory(root,image)["initialDataLayout"]=="official_empty_data_marker"
        assert prepare(root,{},install=fake_install) and not calls
        marker.unlink()
        assert inventory(root,image)["state"]=="incomplete"
        marker.symlink_to(root/PACKAGE_SPECS[platform][0]/"android.jar")
        assert inventory(root,image)["state"]=="incomplete"
        marker.unlink(); marker.touch()
        (image_dir/"userdata.img").write_bytes(b"fixture")
        assert inventory(root,image)["state"]=="incomplete" # ambiguous layout
        (image_dir/"userdata.img").unlink()
        marker.unlink(); data.rmdir()
        (image_dir/"userdata.img").write_bytes(b"fixture")
        assert inventory(root,image)["state"]=="present"
        (root/PACKAGE_SPECS[tools][0]/"aapt2").chmod(0o600)
        assert not prepare(root,report,install=fake_install) and not calls
        assert report["outcome"]=="incomplete_local_package"
        (root/PACKAGE_SPECS[tools][0]/"aapt2").chmod(0o700)
        shutil.rmtree(root/PACKAGE_SPECS[image][0])
        def failure(path,package):
            calls.append(package)
            return {"attempted":True,"exitCode":1,"categories":["http_429"]}
        assert not prepare(root,report,install=failure) and calls==[image]
        assert report["outcome"]=="individual_missing_package_not_admitted"
        assert report["packages"][image]["after"]["state"]=="absent"
        assert classify("HTTP response code: 429")==["http_429"]
        assert classify("No space left on device")==["disk_space"]
        assert classify("License not accepted")==["license_not_accepted"]
        assert classify("opaque failure")==["unclassified"]
    return {"inventoryOraclePassed":True,"noBundledRetry":True,"incompletePackageRejected":True,
            "missingPackageFailureStops":True,"rawSdkOutputRetained":False,
            "initialDataLayoutOraclePassed":True,"missingOrAmbiguousDataRejected":True}
