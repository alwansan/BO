#!/usr/bin/env python3
"""Owned Linux inotify one-shot watch retirement and rearm."""
import ctypes
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import struct
import sys
import tempfile

IN_CREATE=0x00000100
IN_IGNORED=0x00008000
IN_ONESHOT=0x80000000
HEADER=struct.Struct("=iIII")
OPS=[["initial"],["create",0,"a1",23],["create",0,"a2",29],["create",1,"b1",31],["create",1,"b2",37],["rearm",0],["create",0,"a3",41],["create",0,"a4",43],["create",1,"b3",47],["remove",1],["create",1,"b4",53]]
BATCHES=[[],[[0,"create","a1"],[0,"ignored",""]],[],[[1,"create","b1"]],[[1,"create","b2"]],[],[[0,"create","a3"],[0,"ignored",""]],[],[[1,"create","b3"]],[[1,"ignored",""]],[]]
FILES=[[0,"a1",23],[0,"a2",29],[1,"b1",31],[1,"b2",37],[0,"a3",41],[0,"a4",43],[1,"b3",47],[1,"b4",53]]
READINESS=[0,1,0,1,1,0,1,0,1,1,0]
COMPARED_BYTES=304

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def payload(index,length):
    return bytes((31*i+71*index+17)%251+1 for i in range(length))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    active=[True,True];out=[]
    for op in OPS:
        kind=op[0]
        if kind=="initial":
            out.append([]);continue
        d=op[1]
        if kind=="rearm":
            assert d==0 and not active[d]
            active[d]=True;out.append([])
        elif kind=="remove":
            assert d==1 and active[d]
            active[d]=False;out.append([[d,"ignored",""]])
        elif not active[d]:
            out.append([])
        elif d==0:
            active[d]=False;out.append([[d,"create",op[2]],[d,"ignored",""]])
        else:
            out.append([[d,"create",op[2]]])
    return out,active

def expected_hashes():
    return [digest(payload(i,f[2])) for i,f in enumerate(FILES)]

def matches(batches,readiness,hashes,empty_checks):
    return batches==BATCHES and readiness==READINESS and hashes==expected_hashes() and empty_checks==len(OPS)

def self_test():
    batches,active=model()
    assert batches==BATCHES and active==[False,False]
    assert len(OPS)==len(BATCHES)==len(READINESS)==11
    assert [int(bool(x)) for x in batches]==READINESS
    assert sum(map(len,batches))==8 and sum(READINESS)==6
    assert [x[1] for x in sum(batches,[])].count("ignored")==3
    assert [x[1] for x in sum(batches,[])].count("create")==5
    assert len(FILES)==8 and sum(f[2] for f in FILES)==COMPARED_BYTES==304
    assert [op[1:] for op in OPS if op[0]=="create"]==FILES
    assert batches[1]==[[0,"create","a1"],[0,"ignored",""]] and batches[2]==[]
    assert batches[6]==[[0,"create","a3"],[0,"ignored",""]] and batches[7]==[]
    hashes=expected_hashes()
    assert matches(batches,READINESS,hashes,11)
    assert not matches(batches[:2]+[[[0,"create","a2"]]]+batches[3:],READINESS,hashes,11)
    assert not matches(batches,READINESS[:1]+[0]+READINESS[2:],hashes,11)
    assert not matches(batches,READINESS,hashes[:-1]+[hashes[0]],11)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostInotifyOneshotExecuted":False,
        "expectedOperations":OPS,"expectedBatches":BATCHES,"expectedReadiness":READINESS,
        "expectedFileLengths":[f[2] for f in FILES],"expectedFileSha256":hashes,
        "expectedEvents":8,"expectedCreateEvents":5,"expectedIgnoredEvents":3,
        "expectedEmptyChecks":11,"expectedComparedBytes":304},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_inotify_oneshot",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostInotifyOneshotVerified":False,
        "androidInotifyOneshotExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "renameTested":False,"queueOverflowTested":False,"concurrentCreatorsTested":False,
        "watchDescriptorReuseRequired":False,"blockingWaitTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,
        "closedInotifyDescriptors":0,"retiredPollRegistrations":0,"closedFileStreams":0,
        "stage":"admission","outcome":"host_inotify_oneshot_blocked"}
    fd=None;poller=None;registered=False;temp=None
    batches=[];readiness=[];hashes=[];lengths=[];empty_checks=0;watch_adds=0;watch_removes=0
    watches={};created=[]
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(HEADER.size==16 and sys.byteorder=="little","unsupported_event_abi")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        libc=ctypes.CDLL(None,use_errno=True)
        need(all(hasattr(libc,k) for k in ["inotify_init1","inotify_add_watch","inotify_rm_watch"]),"inotify_api_unavailable")
        init=libc.inotify_init1;init.argtypes=[ctypes.c_int];init.restype=ctypes.c_int
        add=libc.inotify_add_watch;add.argtypes=[ctypes.c_int,ctypes.c_char_p,ctypes.c_uint32];add.restype=ctypes.c_int
        remove=libc.inotify_rm_watch;remove.argtypes=[ctypes.c_int,ctypes.c_int];remove.restype=ctypes.c_int
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-inotify-oneshot-",dir=runner)
        dirs=[Path(temp.name)/"a",Path(temp.name)/"b"]
        for d in dirs:d.mkdir()
        value=init(os.O_NONBLOCK|os.O_CLOEXEC)
        if value<0:raise OSError(ctypes.get_errno(),"owned_inotify_init")
        fd=value
        need(not os.get_blocking(fd) and not os.get_inheritable(fd),"descriptor_flags")
        poller=select.poll();poller.register(fd,select.POLLIN);registered=True
        def add_watch(index):
            nonlocal watch_adds
            need(index not in watches.values(),"watch_already_active")
            wd=add(fd,os.fsencode(dirs[index]),IN_CREATE|(IN_ONESHOT if index==0 else 0))
            if wd<0:raise OSError(ctypes.get_errno(),"owned_add_watch")
            need(wd not in watches,"active_descriptor_collision")
            watches[wd]=index;watch_adds+=1
        def remove_watch(index):
            nonlocal watch_removes
            wds=[wd for wd,d in watches.items() if d==index]
            need(len(wds)==1,"watch_not_active")
            if remove(fd,wds[0])<0:raise OSError(ctypes.get_errno(),"owned_remove_watch")
            watch_removes+=1
        def parse(data):
            records=[];at=0
            while at<len(data):
                need(len(data)-at>=HEADER.size,"short_header")
                wd,mask,cookie,length=HEADER.unpack_from(data,at)
                at+=HEADER.size
                need(at+length<=len(data) and length%4==0 and cookie==0 and wd in watches,"event_header")
                raw=data[at:at+length];at+=length
                index=watches[wd]
                if mask==IN_CREATE:
                    need(length>0 and b"\0" in raw,"event_name")
                    name,pad=raw.split(b"\0",1)
                    need(not any(pad),"event_padding")
                    records.append([index,"create",name.decode("ascii")])
                elif mask==IN_IGNORED:
                    need(length==0,"ignored_name")
                    records.append([index,"ignored",""]);del watches[wd]
                else:raise Blocked("unexpected_mask")
            return records
        def expect_empty():
            nonlocal empty_checks
            try:os.read(fd,4096)
            except BlockingIOError as ex:
                need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno");empty_checks+=1
            else:raise Blocked("unexpected_queued_event")
        def observe(index):
            events=poller.poll(0)
            wanted=READINESS[index]
            need(events==([(fd,select.POLLIN)] if wanted else []),"poll_mismatch")
            readiness.append(int(bool(events)))
            batch=parse(os.read(fd,4096)) if wanted else []
            need(batch==BATCHES[index],"event_batch_mismatch")
            batches.append(batch)
            expect_empty()
            need(poller.poll(0)==[],"post_drain_readiness")
        add_watch(0);add_watch(1)
        for step,op in enumerate(OPS):
            scope["stage"]="step_"+str(step)+"_"+op[0]
            kind=op[0]
            if kind=="create":
                _,index,name,length=op
                path=dirs[index]/name
                data=payload(len(created),length)
                with path.open("xb") as stream:
                    need(stream.write(data)==length,"short_fixture_write")
                scope["closedFileStreams"]+=1
                created.append((path,data))
            elif kind=="rearm":add_watch(op[1])
            elif kind=="remove":remove_watch(op[1])
            observe(step)
        need(not watches and watch_adds==3 and watch_removes==1,"watch_lifetime_mismatch")
        scope["stage"]="file_readback"
        for path,wanted in created:
            with path.open("rb") as stream:data=stream.read()
            scope["closedFileStreams"]+=1
            need(data==wanted,"fixture_readback_mismatch")
            lengths.append(len(data));hashes.append(digest(data))
        need(matches(batches,readiness,hashes,empty_checks) and sum(lengths)==COMPARED_BYTES,"reference_trace_mismatch")
        scope.update({"observedOperations":OPS,"observedBatches":batches,"observedReadiness":readiness,
            "observedFileLengths":lengths,"observedFileSha256":hashes,"expectedFileSha256":expected_hashes(),
            "eventCount":sum(map(len,batches)),"createEvents":sum(e[1]=="create" for row in batches for e in row),
            "ignoredEvents":sum(e[1]=="ignored" for row in batches for e in row),
            "emptyChecks":empty_checks,"postDrainIdleChecks":len(batches),"comparedBytes":sum(lengths),
            "watchAdds":watch_adds,"explicitWatchRemoves":watch_removes,
            "oneShotAutoRetirementVerified":True,"inactiveWatchSuppressionVerified":True,
            "rearmVerified":True,"independentPersistentWatchVerified":True,
            "explicitRemoveIgnoredVerified":True,"postRemoveSuppressionVerified":True,"fileReadbackVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_inotify_api_error";scope["errno"]=ex.errno
    finally:
        if registered:
            try:poller.unregister(fd);scope["retiredPollRegistrations"]=1
            except (KeyError,OSError,ValueError):scope["cleanupError"]=True
        if fd is not None:
            try:os.close(fd);scope["closedInotifyDescriptors"]=1
            except OSError:scope["cleanupError"]=True
        if temp is not None:
            try:temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedInotifyDescriptors"]==1 and scope["retiredPollRegistrations"]==1
            and scope["closedFileStreams"]==16 and scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_inotify_oneshot_oracle_pass","hostInotifyOneshotVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostInotifyOneshotVerified"] else 1)
    else:
        sys.exit(2)
