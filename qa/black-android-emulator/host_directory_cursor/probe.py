#!/usr/bin/env python3
"""Owned Linux getdents64 cursor sharing and independent directory opens."""
import ctypes
import json
import os
from pathlib import Path
import platform
import struct
import sys
import tempfile

CAP=64
GUARD=8
HEADER=struct.Struct("=QqHB")
NAMES=[b".",b".."]+[("entry_%011d"%i).encode("ascii") for i in range(7)]
TAGS=list(range(len(NAMES)))
STATES=[[0,0,0],[1,1,0],[2,2,0],[2,2,2],[0,0,2],[2,2,2]]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def model():
    shared=0;independent=0;states=[]
    for op in ["initial","partial","finish_shared","finish_independent","rewind_shared","finish_shared"]:
        if op=="partial":
            shared=1
        elif op=="finish_shared":
            shared=2
        elif op=="finish_independent":
            independent=2
        elif op=="rewind_shared":
            shared=0
        states.append([shared,shared,independent])
    return states

def valid_scan(tags):
    return sorted(tags)==TAGS

def self_test():
    states=model()
    assert states==STATES
    assert HEADER.size==19
    assert len(NAMES)==len(set(NAMES))==9
    assert len(TAGS)==9
    assert CAP==64 and GUARD==8
    assert all((HEADER.size+len(n)+1+7)//8*8<=CAP for n in NAMES)
    assert sum((HEADER.size+len(n)+1+7)//8*8 for n in NAMES)>CAP
    assert valid_scan(TAGS)
    assert valid_scan(list(reversed(TAGS)))
    assert not valid_scan(TAGS[:-1])
    assert not valid_scan(TAGS[:-1]+[0])
    assert not valid_scan(TAGS+[9])
    assert 3*len(TAGS)==27 and 3+2==5
    assert 7+3==10
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostDirectoryCursorExecuted":False,"expectedBufferCapacity":CAP,
        "expectedCursorStates":states,"expectedScanTags":[TAGS,TAGS,TAGS],
        "expectedEntriesPerScan":9,"expectedEntryComparisons":27,
        "expectedEofChecks":5,"expectedClosedDescriptors":10},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_directory_cursor",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostDirectoryCursorVerified":False,"androidDirectoryCursorExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "concurrentMutationTested":False,"crossFilesystemTested":False,"directoryOrderAssumed":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawInodesRetained":False,
        "rawCookiesRetained":False,"rawPathsRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_directory_cursor_blocked"}
    owned=[];temp=None;calls=0;eof=0;guards=0;entries=0;states=[];scans=[]
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def opened(name,flags,parent=None):
        fd=os.open(name,flags|os.O_CLOEXEC|os.O_NOFOLLOW,dir_fd=parent);owned.append(fd)
        need(not os.get_inheritable(fd),"cloexec")
        return fd
    def pos(fd):
        return os.lseek(fd,0,os.SEEK_CUR)
    def batch(fd):
        nonlocal calls,eof,guards,entries
        storage=ctypes.create_string_buffer(CAP+2*GUARD)
        ctypes.memset(storage,0xa5,len(storage))
        before=pos(fd)
        n=getdents(fd,ctypes.byref(storage,GUARD),CAP);calls+=1
        if n<0:
            raise OSError(ctypes.get_errno(),"getdents64")
        raw=storage.raw
        need(0<=n<=CAP and raw[:GUARD]==raw[-GUARD:]==bytes([0xa5])*GUARD,"buffer_guard")
        guards+=1
        if n==0:
            need(pos(fd)==before,"eof_cookie_changed")
            eof+=1
            return []
        data=raw[GUARD:GUARD+n];off=0;tags=[];cookie=None
        while off<n:
            need(n-off>=HEADER.size,"record_header")
            ino,cookie,reclen,kind=HEADER.unpack_from(data,off)
            need(reclen>=HEADER.size+1 and reclen%8==0 and off+reclen<=n,"record_extent")
            field=data[off+HEADER.size:off+reclen]
            name,sep,_=field.partition(b"\0")
            need(bool(sep) and name in NAMES and ino>0,"record_name")
            tag=NAMES.index(name)
            # Compare actual inode for every entry, including the two owned
            # directory references. No raw names, inode numbers or cookies retained.
            need(ino==expected_inodes[tag],"entry_identity")
            tags.append(tag);off+=reclen;entries+=1
        need(off==n and bool(tags) and pos(fd)==cookie,"record_cookie")
        return tags
    def drain(fd,initial=()):
        tags=list(initial)
        for _ in range(12):
            x=batch(fd)
            if not x:
                need(valid_scan(tags),"exact_scan_set")
                scans.append(sorted(tags))
                return
            tags.extend(x)
            need(len(tags)<=len(TAGS),"scan_overflow")
        raise Blocked("bounded_scan_exhausted")
    def cursor_state(shared_kind,independent_kind):
        row=[pos(root),pos(alias),pos(independent)]
        need(row[0]==row[1],"alias_cookie_disagrees")
        for value,kind in zip(row,[shared_kind,shared_kind,independent_kind]):
            need((value==0) if kind==0 else (value!=0),"cursor_state")
        states.append([shared_kind,shared_kind,independent_kind])
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(sys.byteorder=="little" and ctypes.sizeof(ctypes.c_void_p)==8,"unsupported_abi")
        libc=ctypes.CDLL(None,use_errno=True)
        need(hasattr(libc,"getdents64"),"getdents64_unavailable")
        getdents=libc.getdents64
        getdents.argtypes=[ctypes.c_int,ctypes.c_void_p,ctypes.c_size_t]
        getdents.restype=ctypes.c_ssize_t
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-directory-cursor-",dir=runner)
        path=os.path.join(temp.name,"scan");os.mkdir(path)
        root=opened(path,os.O_RDONLY|os.O_DIRECTORY)
        for name in NAMES[2:]:
            fd=opened(name,os.O_WRONLY|os.O_CREAT|os.O_EXCL,root)
            close(fd)
        expected_inodes=[os.stat(name,dir_fd=root,follow_symlinks=False).st_ino for name in NAMES]
        need(all(x>0 for x in expected_inodes) and len(set(expected_inodes))==9,"fixture_identity")
        alias=os.dup(root);owned.append(alias)
        independent=opened(path,os.O_RDONLY|os.O_DIRECTORY)
        need(len(set(owned))==3 and not os.get_inheritable(alias),"distinct_descriptors")
        need(all(os.fstat(fd).st_ino==expected_inodes[0] for fd in owned),"same_directory_identity")
        cursor_state(0,0)
        scope["stage"]="shared_partial"
        initial=batch(root)
        need(0<len(initial)<len(TAGS) and pos(independent)==0,"partial_scan")
        partial=pos(root)
        cursor_state(1,0)
        scope["stage"]="shared_finish"
        drain(alias,initial)
        shared_end=pos(alias)
        need(shared_end!=partial and pos(independent)==0 and batch(root)==[],"alias_continuation")
        cursor_state(2,0)
        scope["stage"]="independent_scan"
        drain(independent)
        independent_end=pos(independent)
        need(pos(root)==shared_end and pos(alias)==shared_end,"independent_scan_isolation")
        cursor_state(2,2)
        scope["stage"]="shared_rewind"
        need(os.lseek(alias,0,os.SEEK_SET)==0 and pos(root)==0 and pos(independent)==independent_end,"alias_rewind")
        cursor_state(0,2)
        scope["stage"]="rewound_scan"
        drain(root)
        need(batch(alias)==[] and pos(independent)==independent_end,"rewound_scan_isolation")
        cursor_state(2,2)
        need(states==STATES and scans==[TAGS,TAGS,TAGS] and entries==27 and eof==5 and calls==guards,"exact_accounting")
        scope.update({"observedCursorStates":states,"observedScanTags":scans,
            "bufferCapacity":CAP,"firstBatchEntries":len(initial),"getdentsCalls":calls,
            "bufferGuardChecks":guards,"entryComparisons":entries,"eofChecks":eof,
            "sharedContinuationVerified":True,"independentCursorVerified":True,
            "aliasRewindVerified":True,"exactEntryIdentityVerified":True,"cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_directory_api_error";scope["errno"]=ex.errno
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
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==10 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_directory_cursor_oracle_pass",hostDirectoryCursorVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostDirectoryCursorVerified"] else 1)
    else:
        sys.exit(2)
