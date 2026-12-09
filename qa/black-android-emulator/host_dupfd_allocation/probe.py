#!/usr/bin/env python3
"""Observe F_DUPFD_CLOEXEC allocation and reuse of an owned freed slot."""
import fcntl
import hashlib
import json
import os
import platform
import resource
import stat
import sys
from pathlib import Path

VIEWS=[["a","b"],["a","b","dup-a","dup-b"],["a","b","dup-a","dup-b"],
       ["a","b","dup-b"],["a","b","reused-b","dup-b"],["a","b","reused-b","dup-b"]]
GROUPS=[[0,1],[0,1,0,1],[0,1,0,1],[0,1,1],[0,1,1,1],[0,1,1,1]]
OFFSETS=[[11,29],[11,29,11,29],[18,42,18,42],[18,42,42],[18,42,42,42],[18,47,47,47]]
READS=[["dup-a",11,7],["dup-b",29,13],["reused-b",42,5]]
SIZES=[97,83]
COMPARED=1880

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(b): return hashlib.sha256(b).hexdigest()

def model():
    return [data(17,97),data(59,83)]

def reference():
    images=model()
    return dict(expectedViews=VIEWS,expectedIdentityGroups=GROUPS,expectedOffsets=OFFSETS,
        expectedSizes=[[SIZES[g] for g in row] for row in GROUPS],
        expectedImageSha256=[[digest(images[g]) for g in row] for row in GROUPS],
        expectedReads=READS,expectedDupCalls=3,expectedFullReadbacks=21,expectedSequentialBytes=25,
        expectedComparedBytes=COMPARED,expectedClosedDescriptors=5,expectedOwnedSlotReuses=1)

def self_test():
    images=model();ref=reference()
    assert len(VIEWS)==len(GROUPS)==len(OFFSETS)==6
    assert [len(row) for row in VIEWS]==[2,4,4,3,4,4]
    assert all(len(v)==len(g)==len(o) for v,g,o in zip(VIEWS,GROUPS,OFFSETS))
    assert all(len(set(v))==len(v) for v in VIEWS)
    assert GROUPS[1]==GROUPS[2]==[0,1,0,1]
    assert GROUPS[4]==GROUPS[5]==[0,1,1,1]
    assert OFFSETS[1]==[11,29,11,29]
    assert OFFSETS[2]==[11+7,29+13,11+7,29+13]
    assert OFFSETS[5]==[18,42+5,42+5,42+5]
    assert all(len(images[0 if name=="dup-a" else 1][off:off+n])==n for name,off,n in READS)
    assert sum(n for _,_,n in READS)==25
    assert sum(len(row) for row in GROUPS)==21
    assert sum(SIZES[g] for row in GROUPS for g in row)==1855
    assert sum(SIZES[g] for row in GROUPS for g in row)+25==COMPARED
    print(json.dumps(dict(ref,oracleSelfTestPassed=True,fixtureAssertions=14,hostDupfdAllocationExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_dupfd_allocation",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostDupfdAllocationVerified=False,androidDupfdAllocationExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,descriptorLimitChanged=False,deniedOperationsTested=False,
        concurrentAllocationTested=False,crossProcessInheritanceTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,closedDescriptors=0,stage="admission",outcome="host_dupfd_allocation_blocked")
    owned=[];slots={};views=[];groups=[];offsets=[];sizes=[];hashes=[];reads=[]
    calls=0;full=0;sequential=0;compared=0;images=model()
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def close(fd):
        owned.remove(fd)
        try: os.close(fd);r["closedDescriptors"]+=1
        except OSError: r["cleanupError"]=True;raise
    def ident(fd):
        st=os.fstat(fd);need(stat.S_ISREG(st.st_mode),"regular_file");return st.st_dev,st.st_ino
    def duplicate(source):
        nonlocal calls
        fd=add(fcntl.fcntl(source,fcntl.F_DUPFD_CLOEXEC,minimum))
        calls+=1;need(fd>=minimum and fd!=source,"allocation_minimum")
        return fd
    def snap(i):
        nonlocal compared,full
        v=VIEWS[i];g=[];o=[];z=[];h=[]
        for name in v:
            fd=slots[name];identity=ident(fd)
            need(identity in ids and not os.get_inheritable(fd),"owned_identity_cloexec")
            group=ids.index(identity);g.append(group)
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==initial_flags[group],"status_flags")
            st=os.fstat(fd);orig=initial_stats[group]
            need((st.st_mode,st.st_uid,st.st_gid,st.st_size)==(orig.st_mode,orig.st_uid,orig.st_gid,orig.st_size),"unchanged_metadata")
            got=os.pread(fd,SIZES[group]+1,0);need(got==images[group],"exact_image")
            h.append(digest(got));z.append(len(got));o.append(os.lseek(fd,0,os.SEEK_CUR))
            compared+=len(got);full+=1
        need(g==GROUPS[i] and o==OFFSETS[i],"description_model")
        views.append(list(v));groups.append(g);offsets.append(o);sizes.append(z);hashes.append(h)
    def read_one(index):
        nonlocal compared,sequential
        name,off,n=READS[index];fd=slots[name];g=ids.index(ident(fd))
        need(os.lseek(fd,0,os.SEEK_CUR)==off,"read_start")
        got=os.read(fd,n);need(got==images[g][off:off+n],"exact_sequential_read")
        compared+=len(got);sequential+=len(got);reads.append([name,off,len(got)])
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"memfd_create") and hasattr(os,"MFD_CLOEXEC") and hasattr(fcntl,"F_DUPFD_CLOEXEC"),"dupfd_api_unavailable")
        r["stage"]="owned_setup"
        a=add(os.memfd_create("black-dupfd-a",os.MFD_CLOEXEC));b=add(os.memfd_create("black-dupfd-b",os.MFD_CLOEXEC))
        slots.update(a=a,b=b)
        need(os.write(a,images[0])==97 and os.write(b,images[1])==83,"fixture_write")
        ids=[ident(a),ident(b)];need(ids[0]!=ids[1],"distinct_memfds")
        initial_stats=[os.fstat(a),os.fstat(b)]
        initial_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [a,b]]
        need(os.lseek(a,11,os.SEEK_SET)==11 and os.lseek(b,29,os.SEEK_SET)==29,"initial_offsets")
        minimum=max(a,b)+16
        limit,_=resource.getrlimit(resource.RLIMIT_NOFILE)
        need(limit==resource.RLIM_INFINITY or minimum+2<limit,"descriptor_limit_admission")
        snap(0)
        r["stage"]="first_allocations"
        d1=duplicate(a);slots["dup-a"]=d1
        d2=duplicate(b);slots["dup-b"]=d2
        need(d2>d1,"ascending_allocations");snap(1)
        r["stage"]="shared_reads";read_one(0);read_one(1);snap(2)
        r["stage"]="retire_first_duplicate";del slots["dup-a"];close(d1);snap(3)
        r["stage"]="reuse_owned_slot";d3=duplicate(b);slots["reused-b"]=d3
        need(d3==d1,"exact_owned_slot_reuse");snap(4)
        r["stage"]="reused_description_read";read_one(2);snap(5)
        ref=reference()
        need(hashes==ref["expectedImageSha256"] and sizes==ref["expectedSizes"] and reads==READS and calls==3 and full==21 and sequential==25 and compared==COMPARED,"exact_accounting")
        r.update(observedViews=views,observedIdentityGroups=groups,observedOffsets=offsets,observedSizes=sizes,
            observedImageSha256=hashes,observedReads=reads,dupCalls=calls,fullReadbacks=full,
            sequentialBytes=sequential,comparedBytes=compared,ownedSlotReuses=1,
            allocationMinimumVerified=True,ascendingAllocationVerified=True,exactOwnedSlotReuseVerified=True,
            sharedDescriptionOffsetsVerified=True,independentObjectOffsetsVerified=True,
            unchangedMetadataStatusFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_dupfd_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned[:]):
            try: close(fd)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==5 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_dupfd_allocation_oracle_pass",hostDupfdAllocationVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostDupfdAllocationVerified"] else 1)
    else: sys.exit(2)
