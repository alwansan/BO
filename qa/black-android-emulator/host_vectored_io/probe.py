#!/usr/bin/env python3
"""Independent host Linux vectored file I/O offset, guard and short-read oracle."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys

SIZE=192
GUARD=0xE7
def digest(data):
    return hashlib.sha256(data).hexdigest()

def fixture_data():
    initial=bytes((37*i+19)%256 for i in range(SIZE))
    sources=(bytes((13*i+71)%256 for i in range(15)),
             bytes((19*i+31)%256 for i in range(16)),
             bytes((23*i+7)%256 for i in range(15)))
    chunks=(sources[0][2:13],sources[1][1:14],sources[2][3:12])
    overlay=b"".join(chunks)
    # Oracle builds complete immutable images, independently of the kernel I/O.
    positional=initial[:40]+overlay+initial[73:]
    sequential=b"".join((b"ABcd",b"EFghi"))
    final=positional[:36]+sequential+positional[45:]
    return initial,sources,overlay,positional,sequential,final

def self_test():
    initial,sources,overlay,positional,sequential,final=fixture_data()
    assert len(initial)==len(positional)==len(final)==192
    assert [len(sources[0][2:13]),len(sources[1][1:14]),len(sources[2][3:12])]==[11,13,9]
    assert len(overlay)==33 and positional[40:73]==overlay
    assert positional[:40]==initial[:40] and positional[73:]==initial[73:]
    assert len(positional[38:75])==37 and len(positional[187:])==5
    assert len(positional[17:36])==19 and len(sequential)==9
    assert final[:36]==positional[:36] and final[36:45]==sequential and final[45:]==positional[45:]
    assert len({digest(initial),digest(positional),digest(final)})==3
    assert 37+5+19+192==253 and 11+12+8==31
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":9,
        "expectedPayloadComparedBytes":253,"expectedUntouchedBufferBytes":31,
        "expectedFinalSha256":digest(final),"expectedPositionalSha256":digest(positional),
        "hostVectoredIoExecuted":False},sort_keys=True))

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def run(report):
    fd=None
    initial,sources,overlay,positional,sequential,final=fixture_data()
    def offset(expected):
        actual=os.lseek(fd,0,os.SEEK_CUR)
        need(actual==expected,"file_offset_mismatch")
        report["observedOffsets"].append(actual)
    def guarded(length):
        buf=bytearray([GUARD])*(length+4)
        return buf,memoryview(buf)[2:2+length]
    def checked(actual,expected,payload,guards,reason):
        need(len(actual)==len(expected)==payload+guards and bytes(actual)==expected,reason)
        report["payloadComparedBytes"]+=payload
        report["untouchedBufferBytes"]+=guards
    guard=bytes([GUARD])
    try:
        report["stage"]="api_admission"
        need(all(hasattr(os,k) for k in ("memfd_create","MFD_CLOEXEC","preadv","pwritev","readv","writev","pread")),
             "required_vectored_io_api_unavailable")
        report["stage"]="owned_file"
        fd=os.memfd_create("blacklab-vectored-synthetic",os.MFD_CLOEXEC)
        st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and not os.get_inheritable(fd) and
             fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC,"owned_file_identity_or_flags")
        need(os.write(fd,initial)==SIZE and os.fstat(fd).st_size==SIZE,"initial_write_or_size")
        need(os.lseek(fd,17,os.SEEK_SET)==17,"initial_seek_mismatch")
        report["ownedAnonymousFiles"]=1
        report["stage"]="positional_gather_write"
        offset(17)
        written=os.pwritev(fd,[memoryview(sources[0])[2:13],b"",
                              memoryview(sources[1])[1:14],memoryview(sources[2])[3:12]],40)
        need(written==33,"positional_write_count_mismatch")
        report["positionalWriteBytes"]=written
        offset(17)
        need(os.fstat(fd).st_size==SIZE,"positional_write_changed_length")
        report["stage"]="positional_scatter_read"
        a,av=guarded(12)
        b,bv=guarded(25)
        empty=bytearray([GUARD])*3
        got=os.preadv(fd,[av,memoryview(empty)[1:1],bv],38)
        need(got==37,"positional_read_count_mismatch")
        report["positionalReadBytes"]=got
        checked(a,guard*2+positional[38:50]+guard*2,12,4,"first_scatter_buffer_mismatch")
        checked(b,guard*2+positional[50:75]+guard*2,25,4,"second_scatter_buffer_mismatch")
        checked(empty,guard*3,0,3,"zero_length_vector_modified")
        report["zeroLengthVectorPreserved"]=True
        offset(17)
        report["stage"]="short_read_at_eof"
        c,cv=guarded(3)
        d,dv=guarded(6)
        got=os.preadv(fd,[cv,dv],187)
        need(got==5,"short_read_count_mismatch")
        report["shortReadBytes"]=got
        checked(c,guard*2+positional[187:190]+guard*2,3,4,"short_read_first_buffer")
        checked(d,guard*2+positional[190:192]+guard*6,2,8,"short_read_second_buffer")
        need(os.preadv(fd,[cv],SIZE)==0,"exact_eof_read_not_zero")
        # The EOF read must not alter the existing destination.
        need(bytes(c)==guard*2+positional[187:190]+guard*2,"eof_modified_destination")
        report["exactEofZeroVerified"]=True
        offset(17)
        report["positionalOffsetPreserved"]=True
        report["shortReadTailPreserved"]=True
        report["stage"]="sequential_scatter_read"
        e,ev=guarded(7)
        f,fv=guarded(12)
        got=os.readv(fd,[ev,fv])
        need(got==19,"sequential_read_count_mismatch")
        report["sequentialReadBytes"]=got
        checked(e,guard*2+positional[17:24]+guard*2,7,4,"sequential_first_buffer")
        checked(f,guard*2+positional[24:36]+guard*2,12,4,"sequential_second_buffer")
        offset(36)
        report["stage"]="sequential_gather_write"
        got=os.writev(fd,[sequential[:4],b"",sequential[4:]])
        need(got==9,"sequential_write_count_mismatch")
        report["sequentialWriteBytes"]=got
        offset(45)
        report["sequentialOffsetAdvanced"]=True
        report["stage"]="complete_file_readback"
        actual=os.pread(fd,SIZE,0)
        checked(actual,final,SIZE,0,"complete_file_mismatch")
        need(os.fstat(fd).st_size==SIZE and os.pread(fd,1,SIZE)==b"","final_size_or_eof_mismatch")
        offset(45)
        need(report["observedOffsets"]==[17,17,17,17,36,45,45],"final_offset_trace_mismatch")
        need(report["payloadComparedBytes"]==253 and report["untouchedBufferBytes"]==31,
             "comparison_total_mismatch")
        report["finalSize"]=SIZE
        report["observedFinalSha256"]=digest(actual)
        report["expectedFinalSha256"]=digest(final)
        report["completeFileVerified"]=True
        report["stage"]="retirement"
        os.close(fd)
        fd=None
        report["allOwnedObjectsRetired"]=True
        report["hostVectoredIoVerified"]=True
    finally:
        if fd is not None:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        if report["cleanupError"]:report["hostVectoredIoVerified"]=False

def main(output):
    if (os.environ.get("GITHUB_ACTIONS")!="true"
        or os.environ.get("GITHUB_REPOSITORY")!="alwansan/BO"
        or os.environ.get("GITHUB_REF")!="refs/heads/qa/black-android-emulator"
        or os.environ.get("RUNNER_ENVIRONMENT")!="github-hosted"
        or platform.machine()!="x86_64" or os.geteuid()==0):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_owned_memfd_vectored_io",
        "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
        "hostMachine":"x86_64","nonRoot":True,"ownedAnonymousFiles":0,
        "observedOffsets":[],"positionalWriteBytes":0,"positionalReadBytes":0,
        "shortReadBytes":0,"sequentialReadBytes":0,"sequentialWriteBytes":0,
        "payloadComparedBytes":0,"untouchedBufferBytes":0,
        "zeroLengthVectorPreserved":False,"exactEofZeroVerified":False,
        "positionalOffsetPreserved":False,"shortReadTailPreserved":False,
        "sequentialOffsetAdvanced":False,"completeFileVerified":False,
        "finalSize":None,"observedFinalSha256":None,"expectedFinalSha256":None,
        "allOwnedObjectsRetired":False,"hostVectoredIoVerified":False,"cleanupError":False,
        "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
        "permissionsChanged":False,"androidFileIoExecuted":False,"externalNetworkUsed":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"privateAssetsUsed":False,"rawDescriptorsRetained":False,
        "rawPayloadRetained":False,"timingPerformanceVerified":False,"concurrentWritersTested":False,
        "historicalRootCauseVerified":False,"stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_vectored_io_oracle_pass" if report["hostVectoredIoVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):
        report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_vectored_io_oracle_pass":report["hostVectoredIoVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostVectoredIoVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
