#!/usr/bin/env python3
"""Owned Linux dup2 replacement, shared offset and displaced description lifetime."""
import hashlib
import json
import os
from pathlib import Path
import platform
import sys

LENGTHS=[97,83]
OFFSETS=[[11,19,19],[11,11,19],[28,28,32],[37,37,32],[44,32]]
IDENTITIES=[[0,1,1],[0,0,1],[0,0,1],[0,0,1],[0,1]]
READS=[[0,11,17],[1,19,13],[0,28,9],[0,37,7]]
PATCH=[49,23]
COMPARED=1320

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
    images=[payload(17,97),payload(59,83)]
    hashes=[]
    reads=[]
    for step,ids in enumerate(IDENTITIES):
        if step==3:
            images[0]=images[0][:49]+payload(113,23)+images[0][72:]
        hashes.append([digest(images[i]) for i in ids])
    initial=[payload(17,97),payload(59,83)]
    for obj,start,size in READS:
        data=initial[obj]
        reads.append(digest(data[start:start+size]))
    return hashes,reads

def model():
    owners=[0,1,1]
    pos=[11,19]
    ids=[]; offsets=[]
    def snap():
        ids.append(owners.copy());offsets.append([pos[i] for i in owners])
    snap()
    owners[1]=owners[0];snap()
    pos[owners[1]]+=17;pos[owners[2]]+=13;snap()
    pos[owners[0]]+=9;snap()
    owners.pop(0);pos[owners[0]]+=7;snap()
    return ids,offsets

def matches(ids,offsets,hashes,reads,compared):
    return (ids==IDENTITIES and offsets==OFFSETS and
            (hashes,reads)==reference() and compared==COMPARED)

def self_test():
    ids,offsets=model()
    hashes,reads=reference()
    assert ids==IDENTITIES
    assert offsets==OFFSETS
    assert len(hashes)==len(IDENTITIES)==5
    assert len(reads)==4
    assert sum(x[2] for x in READS)==46
    assert sum(LENGTHS[i] for row in ids for i in row)==1274
    assert sum(LENGTHS[i] for row in ids for i in row)+46==COMPARED
    assert hashes[0][1]==hashes[0][2]==hashes[1][2]==hashes[4][1]
    assert hashes[1][0]==hashes[2][1] and hashes[3][0]!=hashes[2][0]
    assert hashes[3][0]==hashes[4][0]
    assert matches(ids,offsets,hashes,reads,COMPARED)
    assert not matches(ids,offsets,hashes,reads,COMPARED-1)
    assert not matches(ids,offsets[:-1]+[[43,32]],hashes,reads,COMPARED)
    assert not matches(ids,offsets,hashes,reads[:-1]+[reads[0]],COMPARED)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostDup2ReplacementExecuted":False,"expectedIdentities":ids,
        "expectedOffsets":offsets,"expectedImageSha256":hashes,
        "expectedReadSha256":reads,"expectedComparedBytes":COMPARED,
        "expectedReadLengths":[x[2] for x in READS],
        "expectedPatch":PATCH},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_dup2_replacement",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostDup2ReplacementVerified":False,"androidDup2ReplacementExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "crossProcessTested":False,"concurrentReplacementTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"closedDescriptors":0,"implicitReplacements":0,
        "stage":"admission","outcome":"host_dup2_replacement_blocked"}
    owned=[];ids=[];offsets=[];hashes=[];reads=[];compared=0
    images=[payload(17,97),payload(59,83)]
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"memfd_create") and hasattr(os,"MFD_CLOEXEC") and hasattr(os,"dup2"),"required_api_unavailable")
        scope["stage"]="owned_setup"
        a=os.memfd_create("black-dup2-a",os.MFD_CLOEXEC);owned.append(a)
        b=os.memfd_create("black-dup2-b",os.MFD_CLOEXEC);owned.append(b)
        for fd,data,pos in [(a,images[0],11),(b,images[1],19)]:
            need(os.pwrite(fd,data,0)==len(data),"fixture_write")
            need(os.lseek(fd,pos,os.SEEK_SET)==pos,"fixture_seek")
        c=os.dup(b);owned.append(c)
        def identity(fd):
            s=os.fstat(fd)
            return (s.st_dev,s.st_ino)
        objects=[identity(a),identity(b)]
        need(objects[0]!=objects[1] and len(set(owned))==3,"distinct_owned_objects")
        def snap(fds,step):
            nonlocal compared
            row=[];positions=[];digests=[]
            for fd in fds:
                ident=identity(fd)
                need(ident in objects,"unknown_identity")
                index=objects.index(ident)
                pos=os.lseek(fd,0,os.SEEK_CUR)
                data=os.pread(fd,len(images[index])+1,0)
                need(data==images[index] and os.fstat(fd).st_size==len(data),"whole_image")
                need(os.lseek(fd,0,os.SEEK_CUR)==pos and not os.get_inheritable(fd),"offset_or_cloexec")
                row.append(index);positions.append(pos);digests.append(digest(data));compared+=len(data)
            need(row==IDENTITIES[step] and positions==OFFSETS[step],"snapshot_mismatch")
            ids.append(row);offsets.append(positions);hashes.append(digests)
        def consume(fd,which):
            nonlocal compared
            obj,start,n=READS[which]
            need(identity(fd)==objects[obj] and os.lseek(fd,0,os.SEEK_CUR)==start,"read_identity_or_offset")
            data=os.read(fd,n)
            need(data==images[obj][start:start+n],"sequential_read")
            reads.append(digest(data));compared+=len(data)
        scope["stage"]="initial"
        snap([a,b,c],0)
        scope["stage"]="replace_owned_target"
        need(os.dup2(a,b,inheritable=False)==b,"dup2_return")
        scope["implicitReplacements"]=1
        snap([a,b,c],1)
        scope["stage"]="independent_offsets"
        consume(b,0);consume(c,1);snap([a,b,c],2)
        scope["stage"]="shared_image_patch"
        patch=payload(113,23)
        need(os.pwrite(b,patch,49)==len(patch),"patch_write")
        images[0]=images[0][:49]+patch+images[0][72:]
        consume(a,2);snap([a,b,c],3)
        scope["stage"]="surviving_references"
        owned.remove(a);os.close(a);scope["closedDescriptors"]+=1
        consume(b,3);snap([b,c],4)
        need(matches(ids,offsets,hashes,reads,compared),"reference_trace_mismatch")
        scope.update({"observedIdentities":ids,"observedOffsets":offsets,
            "observedImageSha256":hashes,"observedReadSha256":reads,
            "observedReadLengths":[x[2] for x in READS],"observedPatch":PATCH,
            "comparedBytes":compared,"fullImageReadbacks":sum(map(len,ids)),
            "targetIdentityReplacedVerified":True,"sharedOffsetVerified":True,
            "displacedDescriptionSurvivedVerified":True,"independentOffsetVerified":True,
            "positionedPatchVerified":True,"sourceCloseSurvivalVerified":True,
            "cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_dup2_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned):
            try:
                os.close(fd);scope["closedDescriptors"]+=1
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==3 and
            scope["implicitReplacements"]==1 and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_dup2_replacement_oracle_pass",hostDup2ReplacementVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostDup2ReplacementVerified"] else 1)
    else:
        sys.exit(2)
