import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48399975851.json"));
const expected={
  "run": 48399975851,
  "job": 148646673993,
  "sourceRevision": "d189287962f607f658180e67cad5d2cda42f3fb7",
  "workflowConclusion": "success",
  "regressionRun": 48399975493,
  "regressionJob": 148646671866,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48398108656,
    "archiveOnly": true,
    "negativeControlsRejected": 178,
    "spawnCalls": 6,
    "childMaskReads": 12,
    "parentMaskReads": 13,
    "hostSpawnSignalMasksVerified": true,
    "androidSpawnSignalMasksExecuted": false
  },
  "selfTest": {
    "expectedChildExitCodes": [
      0,
      0,
      0,
      0,
      0
    ],
    "expectedChildRelationshipViews": 10,
    "expectedExplicitParentGroups": 1,
    "expectedInheritedGroups": 2,
    "expectedNewGroups": 1,
    "expectedNewSessions": 1,
    "expectedParentRelationshipViews": 11,
    "expectedPlan": [
      "inherit",
      "new_group",
      "parent_group",
      "new_session",
      "inherit"
    ],
    "expectedReapedChildren": 5,
    "expectedRows": [
      [
        "inherit",
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        "new_group",
        [
          0,
          1,
          1,
          0
        ]
      ],
      [
        "parent_group",
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        "new_session",
        [
          0,
          0,
          1,
          1
        ]
      ],
      [
        "inherit",
        [
          1,
          1,
          0,
          0
        ]
      ]
    ],
    "expectedSpawnCalls": 5,
    "fixtureAssertions": 12,
    "hostSpawnGroupsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSpawnGroupsExecuted": false,
    "childExitCodes": [
      0,
      0,
      0,
      0,
      0
    ],
    "childRelationshipViews": 10,
    "childRelationshipViewsConfirmedByExit": true,
    "cleanupError": false,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_spawn_groups",
    "explicitParentGroupVerified": true,
    "explicitParentGroups": 1,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSpawnGroupsVerified": true,
    "independentChildGroupVerified": true,
    "independentChildSessionVerified": true,
    "inheritedGroupSessionVerified": true,
    "inheritedGroups": 2,
    "nativeArm64Verified": false,
    "newGroups": 1,
    "newSessions": 1,
    "nonRoot": true,
    "normalChildExitsVerified": true,
    "observedPlan": [
      "inherit",
      "new_group",
      "parent_group",
      "new_session",
      "inherit"
    ],
    "observedRows": [
      [
        "inherit",
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        "new_group",
        [
          0,
          1,
          1,
          0
        ]
      ],
      [
        "parent_group",
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        "new_session",
        [
          0,
          0,
          1,
          1
        ]
      ],
      [
        "inherit",
        [
          1,
          1,
          0,
          0
        ]
      ]
    ],
    "outcome": "host_spawn_groups_oracle_pass",
    "packageInstallAttempted": false,
    "parentGroupChanged": false,
    "parentRelationshipViews": 11,
    "parentSessionChanged": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawGroupIdsRetained": false,
    "rawPathsRetained": false,
    "rawPidsRetained": false,
    "rawSessionIdsRetained": false,
    "reapedChildren": 5,
    "run": "48399975851",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "signalsSent": false,
    "sourceRevision": "d189287962f607f658180e67cad5d2cda42f3fb7",
    "spawnCalls": 5,
    "stage": "complete",
    "terminalControlTested": false,
    "timingPerformanceVerified": false,
    "unchangedParentGroupSessionVerified": true
  },
  "artifact": {
    "id": 16332093150,
    "name": "black-host-spawn-groups-aggregate",
    "sizeBytes": 875,
    "digest": "sha256:4c8c6a725ab19e188f36a194bf4236371b0da3d1b88a361fe3fa855749280535",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "5d8873861323e6ee5d06e929f1762637d5277166",
    "workflow": "ad58840248cf105023e7b9d2c169bca774c04fbc"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact spawn groups observation");
 const a=r.aggregate,s=r.selfTest;
 const plan=["inherit","new_group","parent_group","new_session","inherit"];
 const rows=plan.map(mode=>[mode,[Number(mode==="inherit"||mode==="parent_group"),Number(mode!=="new_session"),Number(mode==="new_group"||mode==="new_session"),Number(mode==="new_session")]]);
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=plan.length,counts=mode=>plan.filter(x=>x===mode).length;
 for(const [k,v] of Object.entries({SpawnCalls:n,ReapedChildren:n,InheritedGroups:counts("inherit"),NewGroups:counts("new_group"),ExplicitParentGroups:counts("parent_group"),NewSessions:counts("new_session"),ChildRelationshipViews:2*n,ParentRelationshipViews:1+2*n,ChildExitCodes:Array(n).fill(0)}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(n===5&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_spawn_groups_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSpawnGroupsExecuted,"scope");
 for(const k of ["hostSpawnGroupsVerified","inheritedGroupSessionVerified","independentChildGroupVerified","explicitParentGroupVerified","independentChildSessionVerified","childRelationshipViewsConfirmedByExit","unchangedParentGroupSessionVerified","normalChildExitsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSpawnGroupsExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","signalsSent","terminalControlTested","parentGroupChanged","parentSessionChanged","rawPidsRetained","rawGroupIdsRetained","rawSessionIdsRetained","rawPathsRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_spawn_groups/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-spawn-groups.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===153,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,spawnCalls:record.aggregate.spawnCalls,childRelationshipViews:record.aggregate.childRelationshipViews,parentRelationshipViews:record.aggregate.parentRelationshipViews,hostSpawnGroupsVerified:true,androidSpawnGroupsExecuted:false}));
