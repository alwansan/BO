#!/usr/bin/env python3
"""Positive range-local MADV_WIPEONFORK and MADV_KEEPONFORK on owned pages."""
import hashlib
import json
import mmap
import os
import platform
import select
import signal
import sys
from pathlib import Path

PAGE=4096
LENGTH=3*PAGE
WIPE=18
KEEP=19
ADVICE=[[WIPE,PAGE,PAGE],[KEEP,PAGE,PAGE]]
PATCHES=[[0,17,29,131],[1,PAGE+31,47,149],[2,2*PAGE+53,61,173]]
# Each phase: parent before, child before, child after, parent after.
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def initial(): return b"".join(data(seed,PAGE) for seed in (17,53,89))
def view(b):
    return [sha(b),[sha(b[i*PAGE:(i+1)*PAGE]) for i in range(3)],
            [b[i*PAGE:(i+1)*PAGE].count(0) for i in range(3)]]

def images(phase):
    parent=initial()
    before=parent[:PAGE]+bytes(PAGE)+parent[2*PAGE:] if phase==0 else parent
    after=bytearray(before)
    for _,off,n,seed in PATCHES: after[off:off+n]=data(seed+phase,n)
    return [parent,before,bytes(after),parent]

def reference():
    return dict(expectedAdvice=ADVICE,expectedPatches=PATCHES,
        expectedPhases=[[view(b) for b in images(i)] for i in range(2)],
        expectedAdviceCalls=2,expectedForks=2,expectedChildReports=2,expectedChildExits=2,
        expectedParentReadbacks=4,expectedChildReadbacks=4,expectedComparedBytes=8*LENGTH,
        expectedParentComparedBytes=4*LENGTH,expectedChildComparedBytes=4*LENGTH,
        expectedPatchCalls=6,expectedPatchBytes=2*sum(x[2] for x in PATCHES),
        expectedClosedMappings=3,expectedClosedParentPipeDescriptors=4,
        expectedChildPipeDescriptorsClosed=4,expectedEofReads=2)

def self_test():
    r=reference();p=r["expectedPhases"]
    need(len(initial())==LENGTH and len(set(p[0][0][1]))==3,"fixture_pages")
    need(p[0][0][2]==[0,0,0],"parent_nonzero")
    need(p[0][1][2]==[0,PAGE,0],"wipe_middle_only")
    need(p[0][1][1][0]==p[0][0][1][0] and p[0][1][1][2]==p[0][0][1][2],"neighbors")
    need(p[0][2][2]==[0,PAGE-47,0],"child_patch_zero_count")
    need(p[0][3]==p[0][0],"parent_isolation")
    need(p[1][1]==p[1][0] and p[1][1]==p[0][0],"keep_restores_inheritance")
    need(p[1][2][2]==[0,0,0] and p[1][2]!=p[1][1],"child_keep_patches")
    need(p[1][3]==p[1][0],"parent_keep_isolation")
    need(r["expectedComparedBytes"]==98304 and r["expectedPatchBytes"]==274,"exact_totals")
    need(r["expectedParentComparedBytes"]==49152 and r["expectedChildComparedBytes"]==49152,"attribution")
    need(r["expectedClosedMappings"]==3 and r["expectedClosedParentPipeDescriptors"]==4 and r["expectedChildPipeDescriptorsClosed"]==4,"cleanup_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostWipeonforkExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_madvise_wipeonfork",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostWipeonforkVerified=False,androidWipeonforkExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,concurrentMutationTested=False,multithreadedForkTested=False,
        physicalCowMeasured=False,execTested=False,deniedOperationsTested=False,grandchildTested=False,
        timingPerformanceVerified=False,rawAddressesRetained=False,rawDescriptorsRetained=False,
        rawPidsRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        pageBytes=mmap.PAGESIZE,stage="admission",outcome="host_madvise_wipeonfork_blocked")
    mm=None;pid=None;rf=wf=None
    observedAdvice=[];phases=[];forks=reports=exits=eofs=parentReads=childReads=0
    parentBytes=childBytes=patchCalls=patchBytes=closedMaps=closedParent=closedChild=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and mmap.PAGESIZE==PAGE,"host_scope")
        need(hasattr(mmap.mmap,"madvise") and hasattr(os,"fork") and hasattr(os,"pipe2"),"required_apis")
        need(getattr(mmap,"MADV_WIPEONFORK",WIPE)==WIPE and getattr(mmap,"MADV_KEEPONFORK",KEEP)==KEEP,"linux_advice_abi")
        r["stage"]="owned_setup"
        mm=mmap.mmap(-1,LENGTH,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        mm[:]=initial()
        for phase,(advice,off,n) in enumerate(ADVICE):
            r["stage"]="advice_"+str(phase)
            expected=images(phase)
            mm.madvise(advice,off,n);observedAdvice.append([advice,off,n])
            before=mm[:];need(before==expected[0],"parent_before");parentReads+=1;parentBytes+=len(before)
            rf,wf=os.pipe2(os.O_CLOEXEC)
            need(not os.get_inheritable(rf) and not os.get_inheritable(wf),"pipe_cloexec")
            r["stage"]="fork_"+str(phase)
            pid=os.fork()
            if pid==0:
                try:
                    os.close(rf)
                    childBefore=mm[:]
                    need(childBefore==expected[1],"child_inheritance")
                    for _,start,count,seed in PATCHES: mm[start:start+count]=data(seed+phase,count)
                    childAfter=mm[:]
                    need(childAfter==expected[2],"child_patches")
                    mm.close()
                    msg=json.dumps(dict(phase=phase,views=[view(childBefore),view(childAfter)],
                        comparedBytes=2*LENGTH,patchCalls=3,patchBytes=137,closedMappings=1,
                        readEndClosed=True),separators=(",",":")).encode()
                    need(len(msg)<4096 and os.write(wf,msg)==len(msg),"child_report")
                    os.close(wf)
                    os._exit(0)
                except BaseException:
                    os._exit(1)
            forks+=1
            os.close(wf);wf=None;closedParent+=1
            r["stage"]="child_report_"+str(phase)
            need(bool(select.select([rf],[],[],5)[0]),"child_report_timeout")
            # A single bounded atomic child report followed by EOF.
            raw=os.read(rf,4096)
            need(bool(raw) and len(raw)<4096,"child_report_size")
            need(bool(select.select([rf],[],[],5)[0]),"child_eof_timeout")
            need(os.read(rf,1)==b"","child_report_eof");eofs+=1
            os.close(rf);rf=None;closedParent+=1
            got,status=os.waitpid(pid,0);need(got==pid,"child_wait_identity");pid=None
            need(os.WIFEXITED(status) and os.WEXITSTATUS(status)==0,"child_exit")
            exits+=1
            msg=json.loads(raw.decode())
            want=dict(phase=phase,views=[view(expected[1]),view(expected[2])],
                comparedBytes=2*LENGTH,patchCalls=3,patchBytes=137,closedMappings=1,readEndClosed=True)
            need(msg==want,"child_report_exact")
            reports+=1;childReads+=2;childBytes+=msg["comparedBytes"]
            patchCalls+=msg["patchCalls"];patchBytes+=msg["patchBytes"]
            closedMaps+=msg["closedMappings"];closedChild+=2
            after=mm[:];need(after==expected[3],"parent_after")
            parentReads+=1;parentBytes+=len(after)
            phases.append([view(before),*msg["views"],view(after)])
        ref=reference()
        need(observedAdvice==ADVICE and phases==ref["expectedPhases"],"complete_phases")
        need([forks,reports,exits,eofs,parentReads,childReads,parentBytes,childBytes,patchCalls,patchBytes]==
             [2,2,2,2,4,4,49152,49152,6,274],"exact_accounting")
        r.update(wipeMiddleOnlyVerified=True,neighborPagesPreservedVerified=True,
            keepRestoresInheritanceVerified=True,parentUnchangedVerified=True,
            childPatchesVerified=True,childExitAndEofVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_wipeonfork_api_error",errno=ex.errno)
    except (ValueError,UnicodeError): r["failureCategory"]="bounded_child_report_invalid"
    finally:
        if pid is not None:
            try:
                os.kill(pid,signal.SIGKILL)
            except ProcessLookupError: pass
            except OSError: r["cleanupError"]=True
            try: os.waitpid(pid,0)
            except OSError: r["cleanupError"]=True
        for fd in (rf,wf):
            if fd is not None:
                try: os.close(fd);closedParent+=1
                except OSError: r["cleanupError"]=True
        if mm is not None:
            try: mm.close();closedMaps+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(not r["cleanupError"] and exits==2 and closedMaps==3 and closedParent==4 and closedChild==4)
    r.update(observedAdvice=observedAdvice,observedPatches=PATCHES if patchCalls==6 else [],
        observedPhases=phases,adviceCalls=len(observedAdvice),forks=forks,childReports=reports,childExits=exits,
        eofReads=eofs,parentReadbacks=parentReads,childReadbacks=childReads,comparedBytes=parentBytes+childBytes,
        parentComparedBytes=parentBytes,childComparedBytes=childBytes,patchCalls=patchCalls,patchBytes=patchBytes,
        closedMappings=closedMaps,closedParentPipeDescriptors=closedParent,childPipeDescriptorsClosed=closedChild)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_madvise_wipeonfork_oracle_pass",hostWipeonforkVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostWipeonforkVerified"] else 1)
    else: sys.exit(2)
