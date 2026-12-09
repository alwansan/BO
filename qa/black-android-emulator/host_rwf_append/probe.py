#!/usr/bin/env python3
"""Owned Linux pwritev per-call append versus ordinary positioned writes."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

OPS=[["append",0,7,[13,11]],["position",1,19,[5,8]],["append",1,-1,[17,9]],["position",0,4,[7,3]],["position",0,-1,[6,5]],["append",0,0,[9,12]],["position",1,-1,[4,7]]]
SIZES=[97,121,121,147,147,147,168,168]
OFFSETS=[[11,29,11],[11,29,11],[11,29,11],[11,147,11],[11,147,11],[22,147,22],[22,147,22],[22,158,22]]
COUNTS=[24,13,26,10,11,21,11]
OWNERS=[0,1,0]
COMPARED=3348
APPENDED=71
OVERWRITTEN=45

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def vectors(step,lengths):
    return [payload(59+31*step+17*i,n) for i,n in enumerate(lengths)]

def model():
    image=bytearray(payload(17,97));positions=[11,29]
    images=[bytes(image)];offsets=[[positions[i] for i in OWNERS]]
    counts=[];appended=0;overwritten=0
    for step,(kind,slot,off,lengths) in enumerate(OPS):
        data=b"".join(vectors(step,lengths))
        pos=len(image) if kind=="append" else (positions[slot] if off==-1 else off)
        assert 0<=pos<=len(image)
        image[pos:pos+len(data)]=data
        if off==-1:
            positions[slot]=pos+len(data)
        if kind=="append":
            appended+=len(data)
        else:
            overwritten+=len(data)
        images.append(bytes(image));offsets.append([positions[i] for i in OWNERS])
        counts.append(len(data))
    return images,offsets,counts,appended,overwritten

def matches(sizes,offsets,counts,hashes,compared,appended,overwritten):
    images,*_=model()
    return (sizes==SIZES and offsets==OFFSETS and counts==COUNTS and
            hashes==[[digest(x)]*3 for x in images] and compared==COMPARED and
            appended==APPENDED and overwritten==OVERWRITTEN)

def self_test():
    images,offsets,counts,appended,overwritten=model()
    sizes=list(map(len,images));hashes=[[digest(x)]*3 for x in images]
    assert len(OPS)==7 and len(images)==8
    assert all(len(op[3])==2 and all(n>0 for n in op[3]) for op in OPS)
    assert sizes==SIZES
    assert offsets==OFFSETS
    assert counts==COUNTS
    assert all(row[0]==row[2] for row in offsets)
    assert appended==APPENDED==sizes[-1]-sizes[0]
    assert overwritten==OVERWRITTEN and sum(counts)==116
    assert sum(sizes)*3==COMPARED
    assert offsets[1]==offsets[0] and offsets[3][1]==sizes[3]
    assert offsets[5][0]==22 and offsets[6]==offsets[5]
    assert offsets[-1][1]==158
    assert matches(sizes,offsets,counts,hashes,COMPARED,APPENDED,OVERWRITTEN)
    assert not matches(sizes,offsets,counts,hashes,COMPARED-1,APPENDED,OVERWRITTEN)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostRwfAppendExecuted":False,"expectedOperations":OPS,"expectedSizes":sizes,
        "expectedOffsets":offsets,"expectedWriteCounts":counts,"expectedImageSha256":hashes,
        "expectedComparedBytes":COMPARED,"expectedAppendedBytes":APPENDED,
        "expectedOverwrittenBytes":OVERWRITTEN,"expectedClosedDescriptors":3},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_rwf_append",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostRwfAppendVerified":False,"androidRwfAppendExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "openFlagsChanged":False,"concurrentWritersTested":False,"appendAtomicityTested":False,
        "crashPersistenceTested":False,"crossFilesystemTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawInodesRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_rwf_append_blocked"}
    owned=[];temp=None;sizes=[];offsets=[];counts=[];hashes=[]
    compared=0;appended=0;overwritten=0
    images=model()[0]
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
    def snapshot(step):
        nonlocal compared
        expected=images[step];row=[];hrow=[]
        for slot,fd in enumerate(fds):
            current=os.fstat(fd)
            need(ident(current)==ident(initial) and current.st_mode==initial.st_mode
                 and current.st_uid==initial.st_uid and current.st_gid==initial.st_gid
                 and current.st_size==len(expected),"file_metadata")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==initial_flags[slot],"unchanged_status_flags")
            got=os.pread(fd,len(expected)+1,0)
            need(got==expected,"exact_file_image")
            row.append(os.lseek(fd,0,os.SEEK_CUR))
            hrow.append(digest(got));compared+=len(got)
        need(row==OFFSETS[step],"description_offsets")
        sizes.append(len(expected));offsets.append(row);hashes.append(hrow)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"pwritev") and hasattr(os,"RWF_APPEND"),"rwf_append_unavailable")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-rwf-append-",dir=runner)
        path=os.path.join(temp.name,"file")
        a=acquire(path,os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(a,images[0])==len(images[0]),"fixture_write")
        b=acquire(path,os.O_RDWR)
        alias=os.dup(a);owned.append(alias)
        fds=[a,b,alias]
        initial=os.fstat(a)
        need(stat.S_ISREG(initial.st_mode) and len(set(owned))==3 and
             all(not os.get_inheritable(fd) and ident(os.fstat(fd))==ident(initial) for fd in fds),"owned_identity")
        initial_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(all(not (flags&os.O_APPEND) for flags in initial_flags),"ordinary_open_flags")
        need(os.lseek(a,11,os.SEEK_SET)==11 and os.lseek(b,29,os.SEEK_SET)==29,"initial_offsets")
        snapshot(0)
        for step,(kind,slot,off,lengths) in enumerate(OPS):
            scope["stage"]="write_"+str(step)+"_"+kind
            data=vectors(step,lengths)
            flags=os.RWF_APPEND if kind=="append" else 0
            result=os.pwritev(fds[slot],data,off,flags)
            need(result==COUNTS[step],"exact_write_count")
            counts.append(result)
            if kind=="append":
                appended+=result
            else:
                overwritten+=result
            snapshot(step+1)
        need(matches(sizes,offsets,counts,hashes,compared,appended,overwritten),"exact_accounting")
        scope.update({"observedOperations":OPS,"observedSizes":sizes,"observedOffsets":offsets,
            "observedWriteCounts":counts,"observedImageSha256":hashes,"comparedBytes":compared,
            "appendedBytes":appended,"overwrittenBytes":overwritten,"writtenBytes":sum(counts),
            "fullReadbacks":3*len(sizes),"rwfAppendCalls":3,"ordinaryCalls":4,
            "perCallAppendVerified":True,"explicitOffsetPreservedVerified":True,
            "implicitOffsetAdvancedVerified":True,"ordinaryOverwriteAfterAppendVerified":True,
            "duplicateOffsetSharingVerified":True,"independentOffsetIsolationVerified":True,
            "unchangedStatusFlagsVerified":True,"fileModeOwnerUnchangedVerified":True,
            "cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_pwritev_api_error";scope["errno"]=ex.errno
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
        scope.update(stage="complete",outcome="host_rwf_append_oracle_pass",hostRwfAppendVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostRwfAppendVerified"] else 1)
    else:
        sys.exit(2)
