#!/usr/bin/env python3
"""Positive per-thread CPU affinity within existing runner admission."""
import json
import os
import platform
import queue
import sys
import threading
from pathlib import Path

PLAN=["inherit","first","second","restore"]
# Normalized masks are represented by membership of the two selected CPUs
# and equality to the original full admitted set, never raw CPU identifiers.
def reference():
    rows=[]
    for mode in PLAN:
        bits={"inherit":[1,1,1],"first":[1,0,0],"second":[0,1,0],"restore":[1,1,1]}[mode]
        rows.append([mode,bits,bits.copy(),[1,1,1]])
    n=len(rows)
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedSetCalls=n-1,expectedWorkerViews=n,
        expectedExternalWorkerViews=n,expectedParentViews=n+1,expectedSnapshots=n,expectedJoinedThreads=1,
        expectedWorkerIdentityChecks=n,expectedRetiredThreads=1)
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def self_test():
    r=reference();rows=r["expectedRows"]
    need([x[0] for x in rows]==PLAN,"phase_order")
    need([x[1] for x in rows]==[[1,1,1],[1,0,0],[0,1,0],[1,1,1]],"worker_matrix")
    need(all(x[1]==x[2] for x in rows),"same_worker_views")
    need(all(x[3]==[1,1,1] for x in rows),"parent_matrix")
    need(rows[0][1]==rows[-1][1],"restoration")
    need(len({tuple(x[1]) for x in rows})==3,"distinct_masks")
    need(r["expectedSetCalls"]==3,"positive_sets")
    need(r["expectedWorkerViews"]==r["expectedExternalWorkerViews"]==4,"worker_views")
    need(r["expectedParentViews"]==5,"parent_views")
    need(r["expectedSnapshots"]==4,"snapshot_count")
    need(r["expectedWorkerIdentityChecks"]==4,"identity_count")
    need(r["expectedJoinedThreads"]==r["expectedRetiredThreads"]==1,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostThreadAffinityExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_thread_affinity",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostThreadAffinityVerified=False,androidThreadAffinityExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,systemAffinityChanged=False,
        parentAffinityChanged=False,unrelatedThreadsQueried=False,rawCpuIdsRetained=False,rawThreadIdsRetained=False,
        rawAffinitySetsRetained=False,cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_thread_affinity_blocked")
    worker=None;commands=queue.Queue();reports=queue.Queue();rows=[];plans=[]
    sets=worker_views=external_views=parent_views=ids=joined=retired=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(all(hasattr(os,k) for k in ("sched_getaffinity","sched_setaffinity")) and hasattr(threading,"get_native_id"),"required_apis")
        ref=reference();baseline=set(os.sched_getaffinity(0));parent_views+=1
        need(len(baseline)>=2,"two_admitted_cpus")
        first,second=sorted(baseline)[:2]
        targets={"inherit":baseline,"first":{first},"second":{second},"restore":baseline}
        main_tid=threading.get_native_id()
        def normalized(mask):
            return [int(first in mask),int(second in mask),int(mask==baseline)]
        def task():
            try:
                tid=threading.get_native_id();need(tid!=main_tid,"distinct_owned_thread")
                for mode in PLAN:
                    command=commands.get(timeout=15)
                    if command=="stop": return
                    need(command==mode,"ordered_command")
                    target=targets[mode]
                    if mode!="inherit": os.sched_setaffinity(0,target)
                    got=set(os.sched_getaffinity(0))
                    need(got==target,"exact_worker_mask")
                    reports.put(("ok",mode,tid,got))
                need(commands.get(timeout=15)=="stop","retirement_command")
            except BaseException:
                reports.put(("blocked",))
        r["stage"]="owned_worker"
        worker=threading.Thread(target=task,daemon=True);worker.start()
        for i,mode in enumerate(PLAN):
            r["stage"]="phase_"+str(i)
            commands.put(mode)
            report=reports.get(timeout=15)
            need(len(report)==4 and report[0]=="ok" and report[1]==mode,"worker_observation")
            _,_,tid,actual=report
            need(tid==worker.native_id and tid!=main_tid and worker.is_alive(),"owned_thread_identity");ids+=1
            target=targets[mode];need(actual==target,"worker_exact_mask")
            worker_views+=1;sets+=int(mode!="inherit")
            observed=set(os.sched_getaffinity(tid));external_views+=1
            parent=set(os.sched_getaffinity(0));parent_views+=1
            need(observed==target and parent==baseline,"worker_external_parent_exact")
            row=[mode,normalized(actual),normalized(observed),normalized(parent)]
            need(row==ref["expectedRows"][i],"normalized_snapshot")
            rows.append(row);plans.append(mode)
        need(rows==ref["expectedRows"] and plans==PLAN,"exact_observation")
        need([sets,worker_views,external_views,parent_views,ids]==[3,4,4,5,4],"exact_accounting")
        r.update(inheritedAffinityVerified=True,workerLocalAffinityVerified=True,distinctAdmittedCpuMasksVerified=True,
            externalOwnedWorkerViewVerified=True,unchangedParentAffinityVerified=True,fullWorkerRestorationVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except queue.Empty: r["failureCategory"]="owned_worker_protocol_timeout"
    except OSError as ex: r.update(failureCategory="owned_affinity_os_error",errno=ex.errno)
    finally:
        if worker is not None:
            commands.put("stop")
            worker.join(timeout=15)
            if worker.is_alive(): r["cleanupError"]=True
            else: joined=retired=1
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and joined==retired==1
    r.update(observedPlan=plans,observedRows=rows,setCalls=sets,workerViews=worker_views,
        externalWorkerViews=external_views,parentViews=parent_views,snapshots=len(rows),
        workerIdentityChecks=ids,joinedThreads=joined,retiredThreads=retired)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_thread_affinity_oracle_pass",hostThreadAffinityVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostThreadAffinityVerified"] else 1)
    else: sys.exit(2)
