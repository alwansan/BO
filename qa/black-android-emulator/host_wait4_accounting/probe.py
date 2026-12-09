#!/usr/bin/env python3
"""Owned wait4 children: exact cumulative resource accounting, no timing benchmark."""
import hashlib
import json
import mmap
import os
import platform
import resource
import sys
from pathlib import Path

PAGE=4096
PLAN=[[1,17,0],[2,53,7],[3,89,23]]
FIELDS=("ru_minflt","ru_majflt","ru_nvcsw","ru_nivcsw","ru_maxrss")
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    rows=[]
    for pages,seed,code in PLAN:
        n=PAGE*pages
        need(pages>0 and 0<=code<97,"valid_fixture")
        rows.append([pages,seed,code,n,sha(data(seed,n)),[1]*len(FIELDS)])
    n=len(rows)
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedFields=list(FIELDS),expectedExitCodes=[row[2] for row in rows],
        expectedForkCalls=n,expectedWait4Calls=n,expectedReapedChildren=n,expectedParentUsageViews=1+2*n,
        expectedChildAccountingViews=n,expectedAdditiveChecks=4*n,expectedMaximumChecks=n,
        expectedComparisonChecks=5*n,expectedStableBaselineChecks=n,expectedChildComparedBytes=sum(row[3] for row in rows))
def self_test():
    r=reference();rows=r["expectedRows"]
    need([x[0] for x in rows]==[1,2,3],"page_plan")
    need(r["expectedExitCodes"]==[0,7,23],"intentional_exit_codes")
    need([x[3] for x in rows]==[4096,8192,12288],"image_sizes")
    need(len({x[4] for x in rows})==3,"distinct_image_hashes")
    need(all(x[5]==[1]*5 for x in rows),"normalized_accounting")
    need(r["expectedFields"]==["ru_minflt","ru_majflt","ru_nvcsw","ru_nivcsw","ru_maxrss"],"selected_fields")
    need(r["expectedForkCalls"]==r["expectedWait4Calls"]==r["expectedReapedChildren"]==3,"child_counts")
    need(r["expectedParentUsageViews"]==7 and r["expectedChildAccountingViews"]==3,"view_counts")
    need(r["expectedAdditiveChecks"]==12 and r["expectedMaximumChecks"]==3,"aggregation_rules")
    need(r["expectedComparisonChecks"]==15,"accounting_checks")
    need(r["expectedStableBaselineChecks"]==3,"baseline_checks")
    need(r["expectedChildComparedBytes"]==24576,"payload_count")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostWait4AccountingExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_wait4_accounting",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostWait4AccountingVerified=False,androidWait4AccountingExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,resourceLimitsChanged=False,
        rawUsageValuesRetained=False,rawPidsRetained=False,rawPayloadRetained=False,unrelatedProcessesQueried=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_wait4_accounting_blocked")
    child=None;forks=waits=reaped=views=child_views=additive=maximum=stable=child_bytes=0
    rows=[];plans=[];exits=[]
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(mmap.PAGESIZE==PAGE and os.sysconf("SC_PAGE_SIZE")==PAGE,"page_size")
        need(all(hasattr(os,k) for k in ("fork","wait4","waitpid")) and hasattr(resource,"RUSAGE_CHILDREN"),"required_apis")
        ref=reference()
        def values(usage):
            row=[getattr(usage,k) for k in FIELDS]
            need(all(isinstance(x,int) and x>=0 for x in row),"nonnegative_integer_usage")
            return row
        def parent_usage():
            nonlocal views
            row=values(resource.getrusage(resource.RUSAGE_CHILDREN));views+=1;return row
        baseline=parent_usage()
        for i,(pages,seed,code) in enumerate(PLAN):
            r["stage"]="child_"+str(i)
            before=parent_usage();need(before==baseline,"stable_reaped_baseline");stable+=1
            payload=data(seed,pages*PAGE);expected=ref["expectedRows"][i];parent_pid=os.getpid()
            child=os.fork()
            if child==0:
                try:
                    need(os.getpid()!=parent_pid and os.getppid()==parent_pid,"owned_child_identity")
                    with mmap.mmap(-1,len(payload),flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE) as image:
                        for j in range(pages):
                            lo=j*PAGE;hi=lo+PAGE;image[lo:hi]=payload[lo:hi]
                        actual=image[:];need(actual==payload and sha(actual)==expected[4],"exact_owned_image")
                    os._exit(code)
                except BaseException: os._exit(97)
            forks+=1;need(child>0 and child!=parent_pid,"owned_distinct_child")
            pid,status,usage=os.wait4(child,0);waits+=1
            need(pid==child,"owned_reap_identity");child=None;reaped+=1
            need(os.WIFEXITED(status),"normal_child_exit")
            actual_code=os.WEXITSTATUS(status);exits.append(actual_code);need(actual_code==code,"exact_intentional_exit")
            own=values(usage);child_views+=1
            need(own[0]>0 and own[4]>0,"positive_child_fault_and_rss")
            after=parent_usage();checks=[]
            for j in range(4):
                need(after[j]==before[j]+own[j],"exact_additive_usage");additive+=1;checks.append(1)
            need(after[4]==max(before[4],own[4]),"exact_maximum_usage");maximum+=1;checks.append(1)
            baseline=after
            row=[pages,seed,actual_code,len(payload),expected[4],checks]
            need(row==expected,"exact_normalized_row");rows.append(row);plans.append([pages,seed,code]);child_bytes+=len(payload)
        need(rows==ref["expectedRows"] and plans==PLAN and exits==ref["expectedExitCodes"],"exact_observation")
        need([forks,waits,reaped,views,child_views,additive,maximum,stable,child_bytes]==[3,3,3,7,3,12,3,3,24576],"exact_accounting")
        r.update(exactWait4IdentityVerified=True,normalIntentionalExitsVerified=True,stableReapedBaselineVerified=True,
            additiveCountersVerified=True,maximumRssAggregationVerified=True,childPayloadConfirmedByExit=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_wait4_os_error",errno=ex.errno)
    finally:
        if child is not None:
            try: os.waitpid(child,0)
            except OSError: r["cleanupError"]=True
            child=None
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and forks==waits==reaped==3
    r.update(observedPlan=plans,observedRows=rows,observedFields=list(FIELDS),exitCodes=exits,forkCalls=forks,
        wait4Calls=waits,reapedChildren=reaped,parentUsageViews=views,childAccountingViews=child_views,
        additiveChecks=additive,maximumChecks=maximum,comparisonChecks=additive+maximum,stableBaselineChecks=stable,
        childComparedBytes=child_bytes)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_wait4_accounting_oracle_pass",hostWait4AccountingVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostWait4AccountingVerified"] else 1)
    else: sys.exit(2)
