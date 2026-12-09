#!/usr/bin/env python3
"""Positive spawn-time process-group/session relationships, no signals sent."""
import json
import os
import platform
import sys
from pathlib import Path

PLAN=["inherit","new_group","parent_group","new_session","inherit"]
# Fields: same parent group, same parent session, own group leader, own session leader.
CHILD="""import os, sys
def need(ok):
    if not ok: sys.exit(19)
parent,pg,sid=map(int,sys.argv[1:4])
want=tuple(map(int,sys.argv[4]))
pid=os.getpid()
need(pid>0 and pid!=parent and os.getppid()==parent)
need(os.getpgid(parent)==pg and os.getsid(parent)==sid)
def view():
    group=os.getpgrp()
    session=os.getsid(0)
    need(group==os.getpgid(0)==os.getpgid(pid) and session==os.getsid(pid))
    return (int(group==pg),int(session==sid),int(group==pid),int(session==pid))
need(view()==want and view()==want)
"""
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def reference():
    modes={"inherit":[1,1,0,0],"new_group":[0,1,1,0],
           "parent_group":[1,1,0,0],"new_session":[0,0,1,1]}
    rows=[[mode,modes[mode]] for mode in PLAN]
    n=len(rows)
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedSpawnCalls=n,expectedReapedChildren=n,
        expectedInheritedGroups=2,expectedNewGroups=1,expectedExplicitParentGroups=1,expectedNewSessions=1,
        expectedChildRelationshipViews=2*n,expectedParentRelationshipViews=1+2*n,expectedChildExitCodes=[0]*n)
def self_test():
    r=reference();rows=r["expectedRows"]
    need(rows[0]==rows[-1]==["inherit",[1,1,0,0]],"inheritance")
    need(rows[1]==["new_group",[0,1,1,0]],"new_group")
    need(rows[2]==["parent_group",[1,1,0,0]],"explicit_parent_group")
    need(rows[3]==["new_session",[0,0,1,1]],"new_session")
    need([row[1][0] for row in rows]==[1,0,1,0,1],"group_matrix")
    need([row[1][1] for row in rows]==[1,1,1,0,1],"session_matrix")
    need(all(not row[1][3] or row[1][2] for row in rows),"session_leader_is_group_leader")
    need(len({tuple(row[1]) for row in rows})==3,"distinct_relationships")
    need(r["expectedInheritedGroups"]+r["expectedNewGroups"]+r["expectedExplicitParentGroups"]+r["expectedNewSessions"]==5,"mode_counts")
    need(r["expectedChildRelationshipViews"]==10 and r["expectedParentRelationshipViews"]==11,"view_counts")
    need(r["expectedSpawnCalls"]==r["expectedReapedChildren"]==5,"child_counts")
    need(r["expectedChildExitCodes"]==[0]*5,"exit_codes")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSpawnGroupsExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_spawn_groups",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSpawnGroupsVerified=False,androidSpawnGroupsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,signalsSent=False,
        terminalControlTested=False,parentGroupChanged=False,parentSessionChanged=False,rawPidsRetained=False,
        rawGroupIdsRetained=False,rawSessionIdsRetained=False,rawPathsRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        stage="admission",outcome="host_spawn_groups_blocked")
    child=None;spawns=reaped=child_views=parent_views=0;rows=[];plans=[];exits=[]
    counts={mode:0 for mode in set(PLAN)}
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(all(hasattr(os,k) for k in ("posix_spawn","getpgrp","getpgid","getsid")),"required_apis")
        need(bool(sys.executable) and os.path.isabs(sys.executable),"runner_interpreter")
        ref=reference();parent=os.getpid()
        def parent_view():
            nonlocal parent_views
            group=os.getpgrp();session=os.getsid(0)
            need(group>0 and session>0 and group==os.getpgid(0)==os.getpgid(parent) and session==os.getsid(parent),"parent_alias_views")
            parent_views+=1;return group,session
        baseline=parent_view();pg,sid=baseline
        for i,mode in enumerate(PLAN):
            r["stage"]="child_"+str(i)
            need(parent_view()==baseline,"parent_before")
            wanted=ref["expectedRows"][i][1]
            kwargs={"inherit":{},"new_group":{"setpgroup":0},"parent_group":{"setpgroup":pg},
                    "new_session":{"setsid":True}}[mode]
            args=[sys.executable,"-I","-S","-c",CHILD,str(parent),str(pg),str(sid),"".join(map(str,wanted))]
            child=os.posix_spawn(sys.executable,args,{"LANG":"C"},**kwargs);spawns+=1
            need(child>0 and child!=parent,"owned_distinct_child")
            pid,status=os.waitpid(child,0)
            need(pid==child,"owned_reap_identity");child=None;reaped+=1
            need(os.WIFEXITED(status),"normal_child_exit")
            code=os.WEXITSTATUS(status);exits.append(code);need(code==0,"child_relationship_oracle_exit")
            child_views+=2;counts[mode]+=1;rows.append([mode,list(wanted)]);plans.append(mode)
            need(parent_view()==baseline,"parent_after")
        need(rows==ref["expectedRows"] and plans==PLAN and exits==ref["expectedChildExitCodes"],"exact_observation")
        need([spawns,reaped,child_views,parent_views]==[5,5,10,11],"exact_accounting")
        need(counts=={"inherit":2,"new_group":1,"parent_group":1,"new_session":1},"exact_mode_counts")
        r.update(inheritedGroupSessionVerified=True,independentChildGroupVerified=True,explicitParentGroupVerified=True,
            independentChildSessionVerified=True,childRelationshipViewsConfirmedByExit=True,
            unchangedParentGroupSessionVerified=True,normalChildExitsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except NotImplementedError: r["failureCategory"]="spawn_attribute_not_implemented"
    except OSError as ex: r.update(failureCategory="owned_spawn_group_os_error",errno=ex.errno)
    finally:
        if child is not None:
            try: os.waitpid(child,0)
            except OSError: r["cleanupError"]=True
            child=None
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and reaped==spawns==5
    r.update(observedPlan=plans,observedRows=rows,childExitCodes=exits,spawnCalls=spawns,reapedChildren=reaped,
        inheritedGroups=counts["inherit"],newGroups=counts["new_group"],explicitParentGroups=counts["parent_group"],
        newSessions=counts["new_session"],childRelationshipViews=child_views,parentRelationshipViews=parent_views)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_spawn_groups_oracle_pass",hostSpawnGroupsVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSpawnGroupsVerified"] else 1)
    else: sys.exit(2)
