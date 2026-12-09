#!/usr/bin/env python3
"""Positive spawn-time signal masks in owned children, without signal delivery."""
import json
import os
import platform
import signal
import sys
from pathlib import Path

# Normalized bits: SIGUSR1, SIGUSR2, SIGWINCH. No signals are sent.
PLAN=[["inherit",[]],["explicit",[]],["explicit",[0]],["explicit",[1,2]],["explicit",[0,1,2]],["explicit",[2]]]
CHILD="""import os, signal, sys
def need(ok):
    if not ok: sys.exit(19)
targets=(signal.SIGUSR1,signal.SIGUSR2,signal.SIGWINCH)
expected={int(x) for x in sys.argv[1].split(",") if x}
expected_bits=[int(x) for x in sys.argv[2]]
first={int(x) for x in signal.pthread_sigmask(signal.SIG_BLOCK,())}
second={int(x) for x in signal.pthread_sigmask(signal.SIG_BLOCK,())}
need(first==second==expected)
need([int(int(x) in first) for x in targets]==expected_bits)
need(not ({int(x) for x in signal.sigpending()} & {int(x) for x in targets}))
need(os.getpid()!=int(sys.argv[3]) and os.getppid()==int(sys.argv[3]))
"""
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def bits(indices): return [int(i in indices) for i in range(3)]
def reference():
    rows=[]
    for mode,indices in PLAN:
        need(mode in ("inherit","explicit"),"valid_mode")
        need(len(set(indices))==len(indices) and all(0<=x<3 for x in indices),"valid_indices")
        rows.append([mode,list(indices),bits(indices)])
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedSpawnCalls=len(rows),expectedReapedChildren=len(rows),
        expectedInheritedMasks=1,expectedExplicitMasks=5,expectedChildMaskReads=2*len(rows),
        expectedChildPendingChecks=len(rows),expectedParentMaskReads=1+2*len(rows),
        expectedChildExitCodes=[0]*len(rows))
def self_test():
    r=reference();rows=r["expectedRows"]
    need(rows[0]==["inherit",[],[0,0,0]],"inherited_baseline")
    need(rows[1]==["explicit",[],[0,0,0]],"explicit_empty")
    need([row[2] for row in rows]==[[0,0,0],[0,0,0],[1,0,0],[0,1,1],[1,1,1],[0,0,1]],"exact_mask_matrix")
    need(len({tuple(row[2]) for row in rows})==5,"distinct_masks")
    need([sum(row[2]) for row in rows]==[0,0,1,2,3,1],"mask_cardinalities")
    need(all(all(x in (0,1) for x in row[2]) for row in rows),"normalized_bits")
    need(r["expectedInheritedMasks"]==1 and r["expectedExplicitMasks"]==5,"mode_counts")
    need(r["expectedChildMaskReads"]==12,"child_reads")
    need(r["expectedParentMaskReads"]==13,"parent_reads")
    need(r["expectedChildPendingChecks"]==6,"pending_checks")
    need(r["expectedSpawnCalls"]==r["expectedReapedChildren"]==6,"child_counts")
    need(r["expectedChildExitCodes"]==[0]*6,"exit_codes")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSpawnSignalMasksExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_spawn_signal_masks",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSpawnSignalMasksVerified=False,androidSpawnSignalMasksExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,signalsSent=False,
        signalDeliveryTested=False,signalDispositionsChanged=False,parentMaskChanged=False,rawPidsRetained=False,
        rawParentMaskRetained=False,rawPathsRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        stage="admission",outcome="host_spawn_signal_masks_blocked")
    child=None;spawns=reaped=inherited=explicit=child_reads=pending_checks=parent_reads=0
    rows=[];plans=[];exits=[]
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"posix_spawn") and hasattr(signal,"pthread_sigmask") and hasattr(signal,"sigpending"),"required_apis")
        need(bool(sys.executable) and os.path.isabs(sys.executable),"runner_interpreter")
        targets=(signal.SIGUSR1,signal.SIGUSR2,signal.SIGWINCH)
        need(len(set(targets))==3 and set(targets)<=signal.valid_signals(),"valid_target_signals")
        ref=reference()
        def mask_read():
            nonlocal parent_reads
            current={int(x) for x in signal.pthread_sigmask(signal.SIG_BLOCK,())}
            parent_reads+=1;return current
        baseline=mask_read();target_set={int(x) for x in targets}
        need(not baseline&target_set,"parent_selected_mask_baseline")
        need(not ({int(x) for x in signal.sigpending()}&target_set),"parent_selected_pending_baseline")
        for i,(mode,indices) in enumerate(PLAN):
            r["stage"]="child_"+str(i)
            need(mask_read()==baseline,"parent_mask_before")
            selected={int(targets[j]) for j in indices}
            expected=baseline if mode=="inherit" else selected
            expected_bits=[int(int(x) in expected) for x in targets]
            args=[sys.executable,"-I","-S","-c",CHILD,
                ",".join(str(x) for x in sorted(expected)),"".join(map(str,expected_bits)),str(os.getpid())]
            kwargs={} if mode=="inherit" else {"setsigmask":selected}
            child=os.posix_spawn(sys.executable,args,{"LANG":"C"},**kwargs);spawns+=1
            need(child>0 and child!=os.getpid(),"owned_distinct_child")
            pid,status=os.waitpid(child,0)
            need(pid==child,"owned_reap_identity");child=None;reaped+=1
            need(os.WIFEXITED(status),"normal_child_exit")
            code=os.WEXITSTATUS(status);exits.append(code);need(code==0,"child_mask_oracle_exit")
            # Child verifies exact full mask twice and no pending selected signals; its zero exit is the evidence.
            child_reads+=2;pending_checks+=1
            inherited+=int(mode=="inherit");explicit+=int(mode=="explicit")
            row=[mode,list(indices),expected_bits]
            need(row==ref["expectedRows"][i],"exact_normalized_row")
            rows.append(row);plans.append([mode,list(indices)])
            need(mask_read()==baseline,"parent_mask_after")
        need(not ({int(x) for x in signal.sigpending()}&target_set),"parent_selected_pending_final")
        need(rows==ref["expectedRows"] and plans==PLAN and exits==ref["expectedChildExitCodes"],"exact_observation")
        need([spawns,reaped,inherited,explicit,child_reads,pending_checks,parent_reads]==[6,6,1,5,12,6,13],"exact_accounting")
        r.update(inheritedMaskVerified=True,explicitReplacementMasksVerified=True,
            fullChildMasksConfirmedByExit=True,childSelectedPendingAbsenceConfirmedByExit=True,
            unchangedFullParentMaskVerified=True,normalChildExitsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_spawn_mask_os_error",errno=ex.errno)
    finally:
        if child is not None:
            try:
                os.waitpid(child,0)
            except OSError: r["cleanupError"]=True
            child=None
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and reaped==spawns==6
    r.update(observedPlan=plans,observedRows=rows,childExitCodes=exits,spawnCalls=spawns,reapedChildren=reaped,
        inheritedMasks=inherited,explicitMasks=explicit,childMaskReads=child_reads,childPendingChecks=pending_checks,parentMaskReads=parent_reads)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_spawn_signal_masks_oracle_pass",hostSpawnSignalMasksVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSpawnSignalMasksVerified"] else 1)
    else: sys.exit(2)
