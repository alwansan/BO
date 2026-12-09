#!/usr/bin/env python3
"""Owned Linux futimens explicit nanoseconds and UTIME_OMIT."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

OMIT=(1<<30)-2
TIMES=[[1700000000,123456789],[1700000037,123464708],[1700000074,123472627],[1700000111,123480546],[1700000148,123488465],[1700000185,123496384],[1700000222,123504303],[1700000259,123512222],[1700000296,123520141],[1700000333,123528060]]
OPS=[[[0,0,1],[2,2,3]],[[1,4,-1]],[[0,-1,5]],[[2,-1,6]],[[1,-1,-1]],[[2,7,-1]],[[0,8,9]]]
ROWS=[[[0,1],[0,1],[2,3]],[[4,1],[4,1],[2,3]],[[4,5],[4,5],[2,3]],[[4,5],[4,5],[2,6]],[[4,5],[4,5],[2,6]],[[4,5],[4,5],[7,6]],[[8,9],[8,9],[7,6]]]
OWNERS=[0,0,1]
OFFSETS=[11,19,23]
FILE_LENGTHS=[97,83]
COMPARED=554

class Timespec(ctypes.Structure):
    _fields_=[("tv_sec",ctypes.c_long),("tv_nsec",ctypes.c_long)]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    store=[[-2,-2],[-2,-2]];rows=[];explicit=0;omitted=0;calls=0
    for phase in OPS:
        for slot,at,mt in phase:
            calls+=1
            for k,v in enumerate((at,mt)):
                if v==-1:
                    assert store[OWNERS[slot]][k]>=0
                    omitted+=1
                else:
                    store[OWNERS[slot]][k]=v
                    explicit+=1
        rows.append([list(store[o]) for o in OWNERS])
    return rows,calls,explicit,omitted

def timestamp_ns(index):
    sec,ns=TIMES[index]
    return sec*1000000000+ns

def matches(rows,calls,explicit,omitted,compared,checks):
    return (rows==ROWS and calls==8 and explicit==10 and omitted==6
            and compared==COMPARED and checks==21)

def self_test():
    rows,calls,explicit,omitted=model()
    assert ctypes.sizeof(Timespec)==16 and Timespec.tv_nsec.offset==8
    assert OMIT==1073741822
    assert len(TIMES)==10 and len(set(map(tuple,TIMES)))==10
    assert all(sec>0 and 0<=ns<1000000000 for sec,ns in TIMES)
    assert len({timestamp_ns(i) for i in range(len(TIMES))})==10
    assert rows==ROWS and len(rows)==7
    assert all(row[0]==row[1] for row in rows)
    assert rows[1][0][1]==rows[0][0][1] and rows[2][0][0]==rows[1][0][0]
    assert rows[4]==rows[3]
    assert rows[5][0]==rows[4][0] and rows[6][2]==rows[5][2]
    assert calls==8 and explicit==10 and omitted==6
    assert 2*(97+97+83)==COMPARED and sum(map(len,rows))==21
    assert matches(rows,calls,explicit,omitted,COMPARED,21)
    assert not matches(rows,calls,explicit,omitted-1,COMPARED,21)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostFutimensOmitExecuted":False,"expectedTimes":TIMES,"expectedOperations":OPS,
        "expectedRows":rows,"expectedCalls":calls,"expectedExplicitFields":explicit,
        "expectedOmittedFields":omitted,"expectedTimestampPairs":21,
        "expectedFileComparedBytes":COMPARED,"expectedOffsets":OFFSETS,
        "expectedClosedDescriptors":3},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_futimens_omit",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostFutimensOmitVerified":False,"androidFutimensOmitExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "currentTimeUsed":False,"ctimeCompared":False,"crashPersistenceTested":False,
        "concurrentMutationTested":False,"crossFilesystemTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,
        "rawPathsRetained":False,"rawInodesRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,
        "closedDescriptors":0,"stage":"admission","outcome":"host_futimens_omit_blocked"}
    owned=[];temp=None;rows=[];file_hashes=[]
    calls=0;explicit=0;omitted=0;compared=0;checks=0
    def ident(st):
        return (st.st_dev,st.st_ino)
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def acquire(path,flags):
        fd=os.open(path,flags|os.O_CLOEXEC|os.O_NOFOLLOW)
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec")
        return fd
    def unchanged_metadata(fd,slot):
        st=os.fstat(fd);base=stats[slot]
        need(ident(st)==ident(base) and st.st_mode==base.st_mode and
             st.st_uid==base.st_uid and st.st_gid==base.st_gid and
             st.st_size==base.st_size and os.lseek(fd,0,os.SEEK_CUR)==OFFSETS[slot],
             "unchanged_identity_mode_size_offset")
        return st
    def readback():
        nonlocal compared
        digests=[]
        for slot,fd in enumerate(fds):
            wanted=images[OWNERS[slot]]
            got=os.pread(fd,len(wanted)+1,0)
            need(got==wanted,"unchanged_file_image")
            unchanged_metadata(fd,slot)
            compared+=len(got);digests.append(digest(got))
        file_hashes.append(digests)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(ctypes.sizeof(ctypes.c_long)==8 and ctypes.sizeof(Timespec)==16 and
             Timespec.tv_nsec.offset==8,"unsupported_timespec_abi")
        libc=ctypes.CDLL(None,use_errno=True)
        need(hasattr(libc,"futimens"),"futimens_unavailable")
        futimens=libc.futimens
        futimens.argtypes=[ctypes.c_int,ctypes.POINTER(Timespec)]
        futimens.restype=ctypes.c_int
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-futimens-omit-",dir=runner)
        paths=[os.path.join(temp.name,n) for n in ("a","b")]
        images=[payload(17,97),payload(59,83)]
        a=acquire(paths[0],os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(a,images[0])==97,"fixture_a")
        alias=acquire(paths[0],os.O_RDWR)
        b=acquire(paths[1],os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(b,images[1])==83,"fixture_b")
        fds=[a,alias,b];stats=[os.fstat(fd) for fd in fds]
        need(all(stat.S_ISREG(st.st_mode) for st in stats) and
             ident(stats[0])==ident(stats[1])!=ident(stats[2]),"fixture_identity")
        for fd,off in zip(fds,OFFSETS):
            need(os.lseek(fd,off,os.SEEK_SET)==off,"initial_offset")
        # Reads occur before explicit initialization and after final timestamp
        # snapshot; do not rely on filesystem atime update policy.
        readback()
        for step,phase in enumerate(OPS):
            scope["stage"]="phase_"+str(step)
            for slot,at,mt in phase:
                values=[]
                for index in (at,mt):
                    if index==-1:
                        values.append(Timespec(0,OMIT));omitted+=1
                    else:
                        sec,ns=TIMES[index]
                        values.append(Timespec(sec,ns));explicit+=1
                pair=(Timespec*2)(*values)
                rc=futimens(fds[slot],pair)
                if rc!=0:
                    raise OSError(ctypes.get_errno(),"futimens")
                calls+=1
            row=[]
            for slot,fd in enumerate(fds):
                st=unchanged_metadata(fd,slot)
                expected=ROWS[step][slot]
                actual=[st.st_atime_ns,st.st_mtime_ns]
                need(actual==[timestamp_ns(i) for i in expected],"exact_timestamp_pair")
                row.append(expected[:]);checks+=1
            rows.append(row)
        scope["stage"]="final_file_readback"
        readback()
        need(matches(rows,calls,explicit,omitted,compared,checks),"exact_accounting")
        scope.update({"observedRows":rows,"observedOperations":OPS,"fixedTimes":TIMES,
            "futimensCalls":calls,"explicitFields":explicit,"omittedFields":omitted,
            "timestampPairs":checks,"fileComparedBytes":compared,"observedFileSha256":file_hashes,
            "offsets":OFFSETS,"exactNanosecondValuesVerified":True,
            "singleFieldOmitPreservationVerified":True,"bothOmittedNoChangeVerified":True,
            "sameFileVisibilityVerified":True,"independentFileIsolationVerified":True,
            "fileImageAndOffsetsUnchangedVerified":True,"fileModeOwnerUnchangedVerified":True,
            "cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_futimens_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==3 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_futimens_omit_oracle_pass",hostFutimensOmitVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostFutimensOmitVerified"] else 1)
    else:
        sys.exit(2)
