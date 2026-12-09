#!/usr/bin/env python3
"""Owned pipe capacity shrink, with valid queued data and independent control."""
import fcntl
import hashlib
import json
import os
import platform
import struct
import sys
import termios
from pathlib import Path

PAGE=4096
GROUPS=[0,0,0,1,1,1]
# Slots: A read/write/duplicate-read, B read/write/duplicate-read.
WRITES=[[1,17,37],[4,59,83],[1,113,23],[4,149,41]]
READS=[[2,11],[3,19],[0,26],[5,64],[2,23],[5,41]]
SHRINKS=[[2,PAGE],[4,PAGE]]
ACTIONS=[["snap",0],["write",0],["write",1],["snap",1],
         ["shrink",0],["snap",2],["read",0],["read",1],["snap",3],
         ["shrink",1],["snap",4],["read",2],["read",3],["snap",5],
         ["write",2],["write",3],["snap",6],["read",4],["read",5],["snap",7]]
QUEUES=[[0,0],[37,83],[37,83],[26,64],[26,64],[0,0],[23,41],[0,0]]
BUFFER=96
PAYLOAD=184
COMPARED=576

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def filled(b): return b+bytes([0xa5])*(BUFFER-len(b))

def model(initial):
    cap=list(initial);queues=[b"",b""]
    capacities=[];pending=[];hashes=[]
    for kind,i in ACTIONS:
        if kind=="write":
            slot,seed,n=WRITES[i];g=GROUPS[slot]
            assert len(queues[g])+n<=cap[g]
            queues[g]+=data(seed,n)
        elif kind=="read":
            slot,n=READS[i];g=GROUPS[slot]
            got=queues[g][:n];assert len(got)==n
            queues[g]=queues[g][n:];hashes.append(sha(filled(got)))
        elif kind=="shrink":
            slot,target=SHRINKS[i];g=GROUPS[slot]
            assert 0<len(queues[g])<=target<cap[g]
            cap[g]=target
        else:
            assert i==len(capacities)
            capacities.append([cap[g] for g in GROUPS])
            pending.append([len(q) for q in queues])
    assert queues==[b"",b""]
    return capacities,pending,hashes

def reference(initial):
    caps,pending,hashes=model(initial)
    return dict(expectedActions=ACTIONS,expectedIdentityGroups=GROUPS,
        expectedWriteSpecs=WRITES,expectedReadSpecs=READS,expectedShrinkSpecs=SHRINKS,
        expectedCapacityViews=caps,expectedPendingBytes=pending,expectedReadBufferSha256=hashes,
        expectedShrinkCalls=2,expectedSnapshots=8,expectedCapacityQueries=48,
        expectedPendingQueries=48,expectedWriteCalls=4,expectedReadCalls=6,
        expectedPayloadBytes=PAYLOAD,expectedComparedBytes=COMPARED,expectedClosedDescriptors=6)

def self_test():
    a,b=2*PAGE,16*PAGE;r=reference([a,b])
    assert len(ACTIONS)==20 and len(QUEUES)==8
    assert GROUPS==[0,0,0,1,1,1]
    assert r["expectedPendingBytes"]==QUEUES
    assert r["expectedCapacityViews"][:2]==[[a]*3+[b]*3]*2
    assert r["expectedCapacityViews"][2:4]==[[PAGE]*3+[b]*3]*2
    assert r["expectedCapacityViews"][4:]==[[PAGE]*6]*4
    assert sum(n for _,_,n in WRITES)==PAYLOAD
    assert sum(n for _,n in READS)==PAYLOAD
    assert all(0<n<BUFFER for _,n in READS)
    assert all(0<n<PAGE for _,_,n in WRITES)
    assert r["expectedReadBufferSha256"][0]==sha(filled(data(17,37)[:11]))
    assert r["expectedReadBufferSha256"][2]==sha(filled(data(17,37)[11:]))
    assert r["expectedCapacityQueries"]==r["expectedPendingQueries"]==8*6
    assert r["expectedComparedBytes"]==6*BUFFER and r["expectedClosedDescriptors"]==6
    print(json.dumps(dict(r,referenceInitialCapacityBytes=[a,b],oracleSelfTestPassed=True,
        fixtureAssertions=14,hostPipeCapacityShrinkExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_pipe_capacity_shrink",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPipeCapacityShrinkVerified=False,androidPipeCapacityShrinkExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,capacityGrowthAttempted=False,
        systemLimitChanged=False,deniedOperationsTested=False,concurrentMutationTested=False,
        physicalAllocationMeasured=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        closedDescriptors=0,stage="admission",outcome="host_pipe_capacity_shrink_blocked")
    owned=[];actions=[];writes=[];reads=[];shrinks=[];capacities=[];pending=[];hashes=[]
    sent=received=compared=capacity_queries=pending_queries=0;queues=[b"",b""]
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def pair():
        rd,wr=os.pipe2(os.O_CLOEXEC|os.O_NONBLOCK)
        # Track both immediately, before any admission check.
        owned.extend([rd,wr])
        need(all(not os.get_inheritable(x) for x in [rd,wr]),"pipe_cloexec")
        return [rd,wr,add(os.dup(rd))]
    def queued(fd):
        buf=bytearray(4)
        fcntl.ioctl(fd,termios.FIONREAD,buf,True)
        return struct.unpack("@i",buf)[0]
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(os.sysconf("SC_PAGESIZE")==PAGE and struct.calcsize("@i")==4,"page_abi_admission")
        need(all(hasattr(fcntl,x) for x in ["F_GETPIPE_SZ","F_SETPIPE_SZ"]) and hasattr(termios,"FIONREAD"),"pipe_capacity_api")
        r["stage"]="owned_setup"
        fds=pair()+pair()
        ids=[(os.fstat(fd).st_dev,os.fstat(fd).st_ino) for fd in fds]
        need(ids[:3]==[ids[0]]*3 and ids[3:]==[ids[3]]*3 and ids[0]!=ids[3],"distinct_pipe_identity")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(all(x&os.O_NONBLOCK for x in flags),"nonblocking")
        initial=[fcntl.fcntl(fds[j],fcntl.F_GETPIPE_SZ) for j in [0,3]]
        need(all(2*PAGE<=x<=256*PAGE and x%PAGE==0 for x in initial),"shrinkable_capacity_admission")
        r["initialCapacityBytes"]=initial
        ref=reference(initial)
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="write":
                slot,seed,n=WRITES[i];b=data(seed,n);got=os.write(fds[slot],b)
                need(got==n,"exact_write")
                queues[GROUPS[slot]]+=b;sent+=got;writes.append([slot,seed,got])
            elif kind=="read":
                slot,n=READS[i];g=GROUPS[slot];want=queues[g][:n]
                need(len(want)==n,"valid_queued_read")
                buf=bytearray([0xa5])*BUFFER
                got=os.readv(fds[slot],[memoryview(buf)[:n]])
                need(got==n and bytes(buf)==filled(want),"exact_read_and_tail")
                queues[g]=queues[g][n:];received+=got;compared+=len(buf)
                reads.append([slot,got]);hashes.append(sha(buf))
            elif kind=="shrink":
                slot,target=SHRINKS[i]
                need(0<len(queues[GROUPS[slot]])<=target,"valid_queued_shrink")
                result=fcntl.fcntl(fds[slot],fcntl.F_SETPIPE_SZ,target)
                need(result==target,"exact_shrink_result");shrinks.append([slot,result])
            else:
                cs=[fcntl.fcntl(fd,fcntl.F_GETPIPE_SZ) for fd in fds];capacity_queries+=len(cs)
                qs=[queued(fd) for fd in fds];pending_queries+=len(qs)
                need(cs==ref["expectedCapacityViews"][i] and qs==[QUEUES[i][g] for g in GROUPS],"exact_capacity_pending_views")
                need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
                capacities.append(cs);pending.append([qs[0],qs[3]])
            actions.append([kind,i])
        need(actions==ACTIONS and writes==WRITES and reads==READS and shrinks==SHRINKS and
             hashes==ref["expectedReadBufferSha256"] and queues==[b"",b""] and
             sent==received==PAYLOAD and compared==COMPARED and capacity_queries==pending_queries==48,"exact_accounting")
        r.update(observedActions=actions,observedIdentityGroups=GROUPS,observedWriteSpecs=writes,
            observedReadSpecs=reads,observedShrinkSpecs=shrinks,observedCapacityViews=capacities,
            observedPendingBytes=pending,observedReadBufferSha256=hashes,shrinkCalls=len(shrinks),
            snapshots=len(capacities),capacityQueries=capacity_queries,pendingQueries=pending_queries,
            writeCalls=len(writes),readCalls=len(reads),payloadBytes=received,comparedBytes=compared,
            exactCapacityShrinkVerified=True,duplicateCapacityVisibilityVerified=True,independentPipeCapacityVerified=True,
            queuedDataContinuityVerified=True,postShrinkTransfersVerified=True,unchangedFlagsVerified=True,
            untouchedReadBufferTailsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_pipe_capacity_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==6 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_pipe_capacity_shrink_oracle_pass",hostPipeCapacityShrinkVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPipeCapacityShrinkVerified"] else 1)
    else: sys.exit(2)
