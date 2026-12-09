#!/usr/bin/env python3
"""Positive descriptor-local FD_CLOEXEC transitions and fork table isolation."""
import fcntl
import hashlib
import json
import os
import platform
import select
import signal
import sys
from pathlib import Path

# Slots 0 and 1 share one open file description; slot 2 is a separate memfd.
PARENT_TOGGLES=[[1,0],[2,0],[1,1],[2,1]]
CHILD_TOGGLES=[[0,0],[1,1],[2,1],[0,1]]
PARENT_FLAGS=[[1,1,1],[1,0,1],[1,0,0],[1,0,0],[1,1,0],[1,1,1]]
CHILD_FLAGS=[[1,0,0],[0,0,0],[0,1,0],[0,1,1],[1,1,1]]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def fixtures(): return [data(17,97),data(17,97),data(53,83)]

def ref_rows(flags,toggles):
    state=list(flags);rows=[]
    def snap():
        return [list(state),[11,11,29],[sha(b) for b in fixtures()]]
    rows.append(snap())
    for slot,value in toggles:
        need(state[slot]!=value,"positive_transition")
        state[slot]=value;rows.append(snap())
    return rows

def reference():
    child=ref_rows([1,0,0],CHILD_TOGGLES)
    parent=ref_rows([1,1,1],PARENT_TOGGLES)
    parent.insert(3,parent[2])
    return dict(expectedParentToggles=PARENT_TOGGLES,expectedChildToggles=CHILD_TOGGLES,
        expectedParentSnapshots=parent,expectedChildSnapshots=child,
        expectedParentSetfdCalls=4,expectedChildSetfdCalls=4,expectedForks=1,
        expectedChildReports=1,expectedChildExits=1,expectedEofReads=1,
        expectedParentReadbacks=18,expectedChildReadbacks=15,
        expectedParentComparedBytes=1662,expectedChildComparedBytes=1385,
        expectedComparedBytes=3047,expectedParentClosedDescriptors=3,
        expectedChildClosedDescriptors=3,expectedParentPipeCloses=2,
        expectedChildPipeCloses=2)

def self_test():
    r=reference();p=r["expectedParentSnapshots"];c=r["expectedChildSnapshots"]
    need([x[0] for x in p]==PARENT_FLAGS,"parent_flags")
    need([x[0] for x in c]==CHILD_FLAGS,"child_flags")
    need(p[2]==c[0] and p[2]==p[3],"fork_copy_and_parent_isolation")
    need(c[-1][0]==p[-1][0]==[1,1,1],"restoration")
    need(c[1][0]==[0,0,0] and c[2][0]==[0,1,0],"duplicate_descriptor_local")
    need(all(x[1]==[11,11,29] for x in p+c),"offset_invariance")
    need(len({tuple(x[2]) for x in p+c})==1 and p[0][2][0]==p[0][2][1]!=p[0][2][2],"content_model")
    need(r["expectedParentReadbacks"]==3*len(p) and r["expectedChildReadbacks"]==3*len(c),"readback_counts")
    need(r["expectedParentComparedBytes"]==277*len(p) and r["expectedChildComparedBytes"]==277*len(c),"attributed_bytes")
    need(r["expectedComparedBytes"]==3047 and r["expectedParentSetfdCalls"]==r["expectedChildSetfdCalls"]==4,"exact_totals")
    need(r["expectedParentClosedDescriptors"]==r["expectedChildClosedDescriptors"]==3,"descriptor_retirement")
    need(r["expectedForks"]==r["expectedChildExits"]==r["expectedChildReports"]==r["expectedEofReads"]==1 and r["expectedParentPipeCloses"]==r["expectedChildPipeCloses"]==2,"child_retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostDescriptorFlagExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_descriptor_flag",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostDescriptorFlagVerified=False,androidDescriptorFlagExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,execTested=False,unrelatedDescriptorAccessed=False,deniedOperationsTested=False,
        concurrentMutationTested=False,multithreadedForkTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPidsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_descriptor_flag_blocked")
    fds=[];rf=wf=pid=None
    parentRows=[];childRows=[];parentOps=[];childOps=[]
    forks=reports=exits=eofs=parentReads=childReads=parentBytes=childBytes=parentClosed=childClosed=parentPipe=childPipe=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"memfd_create") and hasattr(os,"fork") and hasattr(os,"pipe2") and hasattr(fcntl,"F_SETFD"),"required_apis")
        need(fcntl.FD_CLOEXEC==1,"descriptor_flag_abi")
        r["stage"]="owned_setup"
        images=fixtures()
        fds.append(os.memfd_create("black-owned-flag-a",os.MFD_CLOEXEC))
        need(os.write(fds[0],images[0])==97,"initial_a")
        fds.append(os.dup(fds[0]))
        fds.append(os.memfd_create("black-owned-flag-b",os.MFD_CLOEXEC))
        need(os.write(fds[2],images[2])==83,"initial_b")
        need(os.lseek(fds[0],11,os.SEEK_SET)==11 and os.lseek(fds[2],29,os.SEEK_SET)==29,"initial_offsets")
        identities=[(os.fstat(fd).st_dev,os.fstat(fd).st_ino) for fd in fds]
        need(len(set(fds))==3 and identities[0]==identities[1]!=identities[2],"owned_identity")
        status=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        ref=reference()
        def flags():
            values=[fcntl.fcntl(fd,fcntl.F_GETFD) for fd in fds]
            need(all(v in (0,1) for v in values) and
                 [int(not os.get_inheritable(fd)) for fd in fds]==values,"descriptor_flags")
            return values
        def observe(want):
            fl=flags();off=[os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
            need(fl==want[0] and off==want[1],"exact_flags_and_offsets")
            digests=[]
            for j,fd in enumerate(fds):
                st=os.fstat(fd)
                need((st.st_dev,st.st_ino)==identities[j] and st.st_size==len(images[j]),"owned_identity_and_size")
                need(fcntl.fcntl(fd,fcntl.F_GETFL)==status[j],"unchanged_status_flags")
                got=os.pread(fd,len(images[j])+1,0)
                need(got==images[j],"full_image")
                digests.append(sha(got))
            row=[fl,off,digests]
            need(row==want and flags()==fl and [os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==off,"snapshot_nonmutation")
            return row
        def toggle(slot,value):
            before=flags();need(before[slot]!=value,"positive_toggle")
            fcntl.fcntl(fds[slot],fcntl.F_SETFD,value)
            before[slot]=value
            need(flags()==before,"descriptor_local_transition")
        def parent_snapshot(index):
            nonlocal parentReads,parentBytes
            row=observe(ref["expectedParentSnapshots"][index])
            parentRows.append(row);parentReads+=3;parentBytes+=277
        parent_snapshot(0)
        for i in range(2):
            r["stage"]="parent_toggle_"+str(i)
            slot,value=PARENT_TOGGLES[i];toggle(slot,value);parentOps.append([slot,value]);parent_snapshot(i+1)
        rf,wf=os.pipe2(os.O_CLOEXEC)
        need(not os.get_inheritable(rf) and not os.get_inheritable(wf),"pipe_flags")
        r["stage"]="fork"
        pid=os.fork()
        if pid==0:
            try:
                os.close(rf);rows=[observe(ref["expectedChildSnapshots"][0])];ops=[]
                for i,(slot,value) in enumerate(CHILD_TOGGLES):
                    toggle(slot,value);ops.append([slot,value]);rows.append(observe(ref["expectedChildSnapshots"][i+1]))
                need(flags()==[1,1,1],"child_restore")
                for fd in reversed(fds): os.close(fd)
                msg=json.dumps(dict(rows=rows,ops=ops,readbacks=15,comparedBytes=1385,
                    closedDescriptors=3,readEndClosed=True),separators=(",",":")).encode()
                need(len(msg)<4096 and os.write(wf,msg)==len(msg),"child_report")
                os.close(wf);os._exit(0)
            except BaseException: os._exit(1)
        forks+=1
        os.close(wf);wf=None;parentPipe+=1
        r["stage"]="child_report"
        need(bool(select.select([rf],[],[],5)[0]),"child_report_timeout")
        raw=os.read(rf,4096)
        need(bool(raw) and len(raw)<4096,"bounded_child_report")
        need(bool(select.select([rf],[],[],5)[0]),"child_eof_timeout")
        need(os.read(rf,1)==b"","child_eof");eofs+=1
        os.close(rf);rf=None;parentPipe+=1
        got,statusCode=os.waitpid(pid,0);need(got==pid,"child_identity");pid=None
        need(os.WIFEXITED(statusCode) and os.WEXITSTATUS(statusCode)==0,"child_exit");exits+=1
        msg=json.loads(raw.decode())
        want=dict(rows=ref["expectedChildSnapshots"],ops=CHILD_TOGGLES,readbacks=15,comparedBytes=1385,
            closedDescriptors=3,readEndClosed=True)
        need(msg==want,"child_report_exact");reports+=1
        childRows=msg["rows"];childOps=msg["ops"];childReads=msg["readbacks"];childBytes=msg["comparedBytes"]
        childClosed=msg["closedDescriptors"];childPipe=2
        r["stage"]="parent_after_fork"
        parent_snapshot(3)
        for i in range(2,4):
            r["stage"]="parent_toggle_"+str(i)
            slot,value=PARENT_TOGGLES[i];toggle(slot,value);parentOps.append([slot,value]);parent_snapshot(i+2)
        need(flags()==[1,1,1] and parentOps==PARENT_TOGGLES and childOps==CHILD_TOGGLES and
             parentRows==ref["expectedParentSnapshots"] and childRows==ref["expectedChildSnapshots"],"complete_observation")
        need([parentReads,childReads,parentBytes,childBytes,forks,reports,exits,eofs]==[18,15,1662,1385,1,1,1,1],"exact_accounting")
        r.update(descriptorLocalFlagsVerified=True,forkFlagCopyVerified=True,parentFlagIsolationVerified=True,
            parentAndChildRestoredVerified=True,unchangedStatusFlagsVerified=True,unchangedOffsetsVerified=True,
            unchangedContentVerified=True,childExitAndEofVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_descriptor_flag_os_error",errno=ex.errno)
    except (ValueError,UnicodeError): r["failureCategory"]="bounded_child_report_invalid"
    finally:
        if pid is not None:
            try: os.kill(pid,signal.SIGKILL)
            except ProcessLookupError: pass
            except OSError: r["cleanupError"]=True
            try: os.waitpid(pid,0)
            except OSError: r["cleanupError"]=True
        for fd in (rf,wf):
            if fd is not None:
                try: os.close(fd);parentPipe+=1
                except OSError: r["cleanupError"]=True
        for fd in reversed(fds):
            try: os.close(fd);parentClosed+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(not r["cleanupError"] and exits==1 and parentClosed==childClosed==3 and parentPipe==childPipe==2)
    r.update(observedParentToggles=parentOps,observedChildToggles=childOps,
        observedParentSnapshots=parentRows,observedChildSnapshots=childRows,
        parentSetfdCalls=len(parentOps),childSetfdCalls=len(childOps),forks=forks,
        childReports=reports,childExits=exits,eofReads=eofs,parentReadbacks=parentReads,childReadbacks=childReads,
        parentComparedBytes=parentBytes,childComparedBytes=childBytes,comparedBytes=parentBytes+childBytes,
        parentClosedDescriptors=parentClosed,childClosedDescriptors=childClosed,
        parentPipeCloses=parentPipe,childPipeCloses=childPipe)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_descriptor_flag_oracle_pass",hostDescriptorFlagVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostDescriptorFlagVerified"] else 1)
    else: sys.exit(2)
