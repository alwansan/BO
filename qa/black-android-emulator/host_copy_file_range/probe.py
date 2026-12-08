#!/usr/bin/env python3
"""Owned same-filesystem copy_file_range mixed offsets and exact image oracle."""
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

COUNTS=[33,24,33,27,0,12,0]
SIZES=[112,112,124,124,124,124,172,172]
OFFSETS=[[17,29],[17,29],[41,29],[41,62],[68,89],[68,89],[193,172],[193,172]]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def reference():
    src=bytes((43*i+17)%256 for i in range(193))
    initial=bytes((29*i+101)%256 for i in range(112))
    a=initial[:8]+src[41:74]+initial[41:]
    b=a[:100]+src[17:41]
    c=b[:29]+src[160:193]+b[62:]
    d=c[:62]+src[41:68]+c[89:]
    e=d+bytes(36)+src[181:193]
    return src,[initial,a,b,c,d,d,e,e]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(counts,sizes,offsets,images,sources):
    src,expected=reference()
    return (counts==COUNTS and sizes==SIZES and offsets==OFFSETS
            and images==expected and sources==[src,src])

def self_test():
    src,images=reference()
    assert len(src)==193 and list(map(len,images))==SIZES
    assert sum(COUNTS)==129 and sum(SIZES)==1064 and sum(SIZES)+2*len(src)==1450
    assert images[1][:8]==images[0][:8] and images[1][8:41]==src[41:74] and images[1][41:]==images[0][41:]
    assert images[2][100:]==src[17:41] and images[2][:100]==images[1][:100]
    assert images[3][29:62]==src[160:193] and images[3][62:]==images[2][62:]
    assert images[4][62:89]==src[41:68] and images[4][89:]==images[3][89:]
    assert images[4]==images[5] and images[6]==images[5]+bytes(36)+src[181:193] and images[6]==images[7]
    assert matches(COUNTS,SIZES,OFFSETS,images,[src,src])
    assert not matches(COUNTS,SIZES,OFFSETS[:2]+[[17,29]]+OFFSETS[3:],images,[src,src])
    assert not matches(COUNTS,SIZES,OFFSETS,images[:6]+[images[6][:-1]+bytes([images[6][-1]^1])]+images[7:],[src,src])
    assert not matches(COUNTS,SIZES,OFFSETS,images,[src,src[:-1]])
    assert not matches(COUNTS[:4]+[1]+COUNTS[5:],SIZES,OFFSETS,images,[src,src])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,
        "expectedCopyCounts":COUNTS,"expectedDestinationSizes":SIZES,"expectedOffsets":OFFSETS,
        "expectedCopiedBytes":129,"expectedDestinationComparedBytes":1064,"expectedSourceComparedBytes":386,
        "expectedComparedBytes":1450,"expectedEofZeroResults":2,
        "expectedDestinationSha256":[digest(x) for x in images],"expectedSourceSha256":digest(src),
        "hostCopyFileRangeExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(os,k) for k in ("copy_file_range","pread","O_CLOEXEC","O_NOFOLLOW")),"required_api_missing")
    root=os.environ.get("RUNNER_TEMP")
    need(bool(root) and os.path.isabs(root) and os.path.isdir(root),"runner_temp_unavailable")
    src,expected=reference()
    report["expectedDestinationSha256"]=[digest(x) for x in expected]
    report["expectedSourceSha256"]=digest(src)
    tmp=None
    source=dest=None
    images=[]
    sources=[]

    def read_source():
        data=os.pread(source,194,0)
        need(data==src and os.fstat(source).st_size==193,"source_image_mismatch")
        sources.append(data)
        report["observedSourceSha256"].append(digest(data))
        report["sourceComparedBytes"]+=len(data)

    def snapshot(index):
        data=os.pread(dest,SIZES[index]+1,0)
        size=os.fstat(dest).st_size
        offsets=[os.lseek(source,0,os.SEEK_CUR),os.lseek(dest,0,os.SEEK_CUR)]
        report["observedDestinationSizes"].append(size)
        report["observedOffsets"].append(offsets)
        report["observedDestinationSha256"].append(digest(data))
        need(size==SIZES[index] and data==expected[index] and offsets==OFFSETS[index],"destination_image_or_offset_mismatch")
        images.append(data)
        report["destinationComparedBytes"]+=len(data)

    def copy(index,count,off_src=None,off_dst=None):
        result=os.copy_file_range(source,dest,count,offset_src=off_src,offset_dst=off_dst)
        report["observedCopyCounts"].append(result)
        need(result==COUNTS[index],"copy_count_mismatch")
        report["copiedBytes"]+=result
        report["eofZeroResults"]+=int(result==0)
        snapshot(index+1)

    try:
        report["stage"]="owned_files"
        tmp=tempfile.TemporaryDirectory(prefix="black-copy-range-",dir=root)
        flags=os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW
        source=os.open(Path(tmp.name)/"source.bin",flags,0o600)
        dest=os.open(Path(tmp.name)/"destination.bin",flags,0o600)
        a,b=os.fstat(source),os.fstat(dest)
        need(source!=dest and stat.S_ISREG(a.st_mode) and stat.S_ISREG(b.st_mode)
             and a.st_dev==b.st_dev and a.st_ino!=b.st_ino
             and a.st_nlink==b.st_nlink==1 and not os.get_inheritable(source)
             and not os.get_inheritable(dest),"owned_file_identity_or_flags")
        report["distinctSameFilesystemFilesVerified"]=True
        need(os.write(source,src)==193 and os.write(dest,expected[0])==112,"initial_write")
        need(os.lseek(source,17,os.SEEK_SET)==17 and os.lseek(dest,29,os.SEEK_SET)==29,"initial_seek")
        read_source()
        snapshot(0)

        report["stage"]="explicit_offsets"
        copy(0,33,41,8)
        report["bothExplicitOffsetsPreservedVerified"]=True

        report["stage"]="implicit_source_explicit_destination"
        copy(1,24,None,100)
        report["implicitSourceOnlyAdvancedVerified"]=True

        report["stage"]="explicit_source_implicit_destination_tail"
        copy(2,45,160,None)
        report["explicitSourceTailAndImplicitDestinationVerified"]=True

        report["stage"]="both_implicit"
        copy(3,27)
        report["bothImplicitOffsetsAdvancedVerified"]=True

        report["stage"]="explicit_eof"
        copy(4,8,193,160)
        report["explicitEofNoExtensionVerified"]=True

        report["stage"]="gap_and_implicit_tail"
        need(os.lseek(source,181,os.SEEK_SET)==181 and os.lseek(dest,160,os.SEEK_SET)==160,"tail_seek")
        copy(5,32)
        report["implicitTailAndZeroGapVerified"]=True

        report["stage"]="implicit_eof"
        copy(6,8)
        report["implicitEofNoChangeVerified"]=True
        read_source()
        need([os.lseek(source,0,os.SEEK_CUR),os.lseek(dest,0,os.SEEK_CUR)]==OFFSETS[-1],"final_offsets")
        report["sourceUnchangedVerified"]=True
        report["comparedBytes"]=report["sourceComparedBytes"]+report["destinationComparedBytes"]
        need(matches(report["observedCopyCounts"],report["observedDestinationSizes"],report["observedOffsets"],images,sources)
             and report["copiedBytes"]==129 and report["destinationComparedBytes"]==1064
             and report["sourceComparedBytes"]==386 and report["comparedBytes"]==1450
             and report["eofZeroResults"]==2
             and report["observedDestinationSha256"]==report["expectedDestinationSha256"]
             and report["observedSourceSha256"]==[report["expectedSourceSha256"]]*2,"oracle_mismatch")
    finally:
        for fd in (dest,source):
            if fd is not None:
                try:
                    os.close(fd)
                    report["closedDescriptors"]+=1
                except OSError:report["cleanupError"]=True
        if tmp is not None:
            try:
                tmp.cleanup()
                report["temporaryDirectoryRetired"]=not os.path.lexists(tmp.name)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not report["cleanupError"] and report["temporaryDirectoryRetired"] and report["closedDescriptors"]==2
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostCopyFileRangeVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_copy_file_range_offsets",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedCopyCounts":[],"observedDestinationSizes":[],"observedOffsets":[],
        "observedDestinationSha256":[],"observedSourceSha256":[],"expectedDestinationSha256":[],"expectedSourceSha256":None,
        "copiedBytes":0,"destinationComparedBytes":0,"sourceComparedBytes":0,"comparedBytes":0,"eofZeroResults":0,
        "closedDescriptors":0,"distinctSameFilesystemFilesVerified":False,"bothExplicitOffsetsPreservedVerified":False,
        "implicitSourceOnlyAdvancedVerified":False,"explicitSourceTailAndImplicitDestinationVerified":False,
        "bothImplicitOffsetsAdvancedVerified":False,"explicitEofNoExtensionVerified":False,
        "implicitTailAndZeroGapVerified":False,"implicitEofNoChangeVerified":False,"sourceUnchangedVerified":False,
        "temporaryDirectoryRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,"hostCopyFileRangeVerified":False,
        "androidCopyFileRangeExecuted":False,"crossFilesystemCopyTested":False,"overlappingSameFileCopyTested":False,
        "physicalAllocationVerified":False,"zeroCopyPerformanceVerified":False,"concurrentWritersTested":False,
        "crashPersistenceTested":False,"timingPerformanceVerified":False,"rawDescriptorsRetained":False,
        "rawPathsRetained":False,"rawPayloadRetained":False,"privateAssetsUsed":False,"externalNetworkUsed":False,
        "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_copy_file_range_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_copy_file_range_oracle_pass":report["hostCopyFileRangeVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostCopyFileRangeVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
