#!/usr/bin/env python3
"""Owned Linux fork inheritance of anonymous private and shared mappings."""
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import sys

SIZE=4096
PATCHES=[[113,37,149],[211,53,193]]
COMPARED=32768
PARENT_BYTES=16384
CHILD_BYTES=16384

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def reference():
    original=[payload(17,SIZE),payload(59,SIZE)]
    child=[]
    for data,(start,length,seed) in zip(original,PATCHES):
        child.append(data[:start]+payload(seed,length)+data[start+length:])
    parent=[original[0],child[1]]
    return original,child,parent

def expected_hashes():
    orig,child,parent=reference()
    return [[digest(x) for x in pair] for pair in [orig,orig,child,parent]]

def matches(hashes,parent_bytes,child_bytes,exit_code,child_closed):
    return (hashes==expected_hashes() and parent_bytes==PARENT_BYTES and
            child_bytes==CHILD_BYTES and exit_code==0 and child_closed==2)

def self_test():
    orig,child,parent=reference()
    hashes=expected_hashes()
    assert len(orig)==len(child)==len(parent)==2
    assert all(len(x)==SIZE for pair in [orig,child,parent] for x in pair)
    assert all(0<=off<off+n<=SIZE for off,n,seed in PATCHES)
    assert sum(n for off,n,seed in PATCHES)==90
    assert all(orig[i]!=child[i] for i in range(2))
    assert parent[0]==orig[0] and parent[0]!=child[0]
    assert parent[1]==child[1] and parent[1]!=orig[1]
    assert all(orig[i][:PATCHES[i][0]]==child[i][:PATCHES[i][0]] for i in range(2))
    assert all(orig[i][PATCHES[i][0]+PATCHES[i][1]:]==child[i][PATCHES[i][0]+PATCHES[i][1]:] for i in range(2))
    assert 4*SIZE==PARENT_BYTES==CHILD_BYTES
    assert PARENT_BYTES+CHILD_BYTES==COMPARED==8*SIZE
    assert matches(hashes,PARENT_BYTES,CHILD_BYTES,0,2)
    assert not matches(hashes[:3]+[hashes[2]],PARENT_BYTES,CHILD_BYTES,0,2)
    assert not matches(hashes,PARENT_BYTES,CHILD_BYTES,1,2)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostForkMappingIsolationExecuted":False,"expectedPageSize":SIZE,
        "expectedPatches":PATCHES,"expectedImageSha256":hashes,
        "expectedParentComparedBytes":PARENT_BYTES,"expectedChildComparedBytes":CHILD_BYTES,
        "expectedComparedBytes":COMPARED,"expectedSnapshots":8,
        "expectedChildClosedMappings":2,"expectedParentClosedMappings":2},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_fork_mapping_isolation",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostForkMappingIsolationVerified":False,"androidForkMappingIsolationExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "concurrentWritesTested":False,"fileBackedMappingTested":False,"physicalCopyMeasured":False,
        "execInheritanceTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPidsRetained":False,"rawAddressesRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "parentClosedMappings":0,"parentClosedPipeDescriptors":0,"childReaped":False,
        "stage":"admission","outcome":"host_fork_mapping_isolation_blocked"}
    maps=[];owned=[];pid=None;reaped=False
    orig,child_expected,parent_expected=reference()
    def snapshot(wanted):
        observed=[obj[:] for obj in maps]
        need(observed==wanted,"mapping_image_mismatch")
        return [digest(data) for data in observed]
    def close_pipe(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["parentClosedPipeDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def reap():
        nonlocal reaped
        found,status=os.waitpid(pid,0)
        reaped=True;scope["childReaped"]=found==pid
        need(found==pid,"child_identity")
        return os.waitstatus_to_exitcode(status)
    def child_main(reader,writer):
        # Only this owned child executes this branch. Exit status and exact
        # bounded aggregate are required; never emit raw mapping bytes or IDs.
        try:
            os.close(reader)
            before=snapshot(orig)
            for obj,(start,length,seed) in zip(maps,PATCHES):
                obj[start:start+length]=payload(seed,length)
            after=snapshot(child_expected)
            for obj in reversed(maps):
                obj.close()
            result={"before":before,"after":after,"comparedBytes":CHILD_BYTES,
                    "closedMappings":2,"closedPipeReader":True}
            encoded=json.dumps(result,sort_keys=True,separators=(",",":")).encode("ascii")
            need(len(encoded)<1024 and os.write(writer,encoded)==len(encoded),"child_report_write")
            os.close(writer)
            os._exit(0)
        except BaseException:
            # OS retires any remaining owned child objects on failure.
            os._exit(1)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(mmap.PAGESIZE==SIZE and os.sysconf("SC_PAGE_SIZE")==SIZE,"unsupported_page_size")
        need(hasattr(os,"fork") and hasattr(os,"pipe2") and hasattr(mmap,"MAP_ANONYMOUS"),"required_api_unavailable")
        scope["stage"]="owned_setup"
        for flag,data in zip((mmap.MAP_PRIVATE,mmap.MAP_SHARED),orig):
            obj=mmap.mmap(-1,SIZE,flags=flag|mmap.MAP_ANONYMOUS,
                          prot=mmap.PROT_READ|mmap.PROT_WRITE)
            maps.append(obj);obj[:]=data
        before=snapshot(orig)
        reader,writer=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC);owned.extend([reader,writer])
        need(all(not os.get_inheritable(fd) and not os.get_blocking(fd) for fd in owned),"pipe_flags")
        scope["stage"]="fork_child"
        pid=os.fork()
        if pid==0:
            child_main(reader,writer)
        close_pipe(writer)
        exit_code=reap()
        need(exit_code==0,"child_exit")
        scope["stage"]="child_report"
        data=os.read(reader,1024)
        need(0<len(data)<1024 and os.read(reader,1)==b"","bounded_report_and_eof")
        report=json.loads(data.decode("ascii"))
        expected={"before":[digest(x) for x in orig],"after":[digest(x) for x in child_expected],
                  "comparedBytes":CHILD_BYTES,"closedMappings":2,"closedPipeReader":True}
        need(report==expected,"child_report_mismatch")
        close_pipe(reader)
        scope["stage"]="parent_after_child"
        after=snapshot(parent_expected)
        hashes=[before,report["before"],report["after"],after]
        need(matches(hashes,PARENT_BYTES,report["comparedBytes"],exit_code,report["closedMappings"]),"reference_trace_mismatch")
        scope.update({"pageSize":SIZE,"observedPatches":PATCHES,"observedImageSha256":hashes,
            "parentComparedBytes":PARENT_BYTES,"childConfirmedComparedBytes":report["comparedBytes"],
            "comparedBytes":PARENT_BYTES+report["comparedBytes"],"snapshots":8,
            "childExitCode":exit_code,"childClosedMappings":report["closedMappings"],
            "childClosedPipeReader":report["closedPipeReader"],"childPipeEofVerified":True,
            "childInitialInheritanceVerified":True,"childBothWritesVerified":True,
            "parentPrivateIsolationVerified":True,"parentSharedVisibilityVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except (ValueError,UnicodeError) as ex:
        scope["failureCategory"]="child_report_decode_error"
    except OSError as ex:
        scope["failureCategory"]="owned_mapping_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):
            try:
                close_pipe(fd)
            except OSError:
                scope["cleanupError"]=True
        if pid is not None and pid>0 and not reaped:
            try:
                reap()
            except (OSError,Blocked):
                scope["cleanupError"]=True
        for obj in reversed(maps):
            try:
                obj.close();scope["parentClosedMappings"]+=1
            except (OSError,BufferError):
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["parentClosedMappings"]==2 and
            scope["parentClosedPipeDescriptors"]==2 and scope["childReaped"] and
            scope.get("childClosedMappings")==2 and scope.get("childExitCode")==0 and
            scope.get("childPipeEofVerified") is True and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_fork_mapping_isolation_oracle_pass",hostForkMappingIsolationVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostForkMappingIsolationVerified"] else 1)
    else:
        sys.exit(2)
