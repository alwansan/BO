import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48398108656.json"));
const expected={
  "run": 48398108656,
  "job": 148640024763,
  "sourceRevision": "75e3dd1973cc18935e5e3b0164f8f0088c80b1cf",
  "workflowConclusion": "success",
  "regressionRun": 48398108079,
  "regressionJob": 148640023898,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48395987520,
    "archiveOnly": true,
    "negativeControlsRejected": 275,
    "payloadBytes": 88,
    "totalComparisons": 452,
    "hostSocketVectorsVerified": true,
    "androidSocketVectorsExecuted": false
  },
  "selfTest": {
    "expectedChildExitCodes": [
      0,
      0,
      0,
      0,
      0,
      0
    ],
    "expectedChildMaskReads": 12,
    "expectedChildPendingChecks": 6,
    "expectedExplicitMasks": 5,
    "expectedInheritedMasks": 1,
    "expectedParentMaskReads": 13,
    "expectedPlan": [
      [
        "inherit",
        []
      ],
      [
        "explicit",
        []
      ],
      [
        "explicit",
        [
          0
        ]
      ],
      [
        "explicit",
        [
          1,
          2
        ]
      ],
      [
        "explicit",
        [
          0,
          1,
          2
        ]
      ],
      [
        "explicit",
        [
          2
        ]
      ]
    ],
    "expectedReapedChildren": 6,
    "expectedRows": [
      [
        "inherit",
        [],
        [
          0,
          0,
          0
        ]
      ],
      [
        "explicit",
        [],
        [
          0,
          0,
          0
        ]
      ],
      [
        "explicit",
        [
          0
        ],
        [
          1,
          0,
          0
        ]
      ],
      [
        "explicit",
        [
          1,
          2
        ],
        [
          0,
          1,
          1
        ]
      ],
      [
        "explicit",
        [
          0,
          1,
          2
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "explicit",
        [
          2
        ],
        [
          0,
          0,
          1
        ]
      ]
    ],
    "expectedSpawnCalls": 6,
    "fixtureAssertions": 12,
    "hostSpawnSignalMasksExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSpawnSignalMasksExecuted": false,
    "childExitCodes": [
      0,
      0,
      0,
      0,
      0,
      0
    ],
    "childMaskReads": 12,
    "childPendingChecks": 6,
    "childSelectedPendingAbsenceConfirmedByExit": true,
    "cleanupError": false,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_spawn_signal_masks",
    "explicitMasks": 5,
    "explicitReplacementMasksVerified": true,
    "externalNetworkUsed": false,
    "fullChildMasksConfirmedByExit": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSpawnSignalMasksVerified": true,
    "inheritedMaskVerified": true,
    "inheritedMasks": 1,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "normalChildExitsVerified": true,
    "observedPlan": [
      [
        "inherit",
        []
      ],
      [
        "explicit",
        []
      ],
      [
        "explicit",
        [
          0
        ]
      ],
      [
        "explicit",
        [
          1,
          2
        ]
      ],
      [
        "explicit",
        [
          0,
          1,
          2
        ]
      ],
      [
        "explicit",
        [
          2
        ]
      ]
    ],
    "observedRows": [
      [
        "inherit",
        [],
        [
          0,
          0,
          0
        ]
      ],
      [
        "explicit",
        [],
        [
          0,
          0,
          0
        ]
      ],
      [
        "explicit",
        [
          0
        ],
        [
          1,
          0,
          0
        ]
      ],
      [
        "explicit",
        [
          1,
          2
        ],
        [
          0,
          1,
          1
        ]
      ],
      [
        "explicit",
        [
          0,
          1,
          2
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "explicit",
        [
          2
        ],
        [
          0,
          0,
          1
        ]
      ]
    ],
    "outcome": "host_spawn_signal_masks_oracle_pass",
    "packageInstallAttempted": false,
    "parentMaskChanged": false,
    "parentMaskReads": 13,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawParentMaskRetained": false,
    "rawPathsRetained": false,
    "rawPidsRetained": false,
    "reapedChildren": 6,
    "run": "48398108656",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "signalDeliveryTested": false,
    "signalDispositionsChanged": false,
    "signalsSent": false,
    "sourceRevision": "75e3dd1973cc18935e5e3b0164f8f0088c80b1cf",
    "spawnCalls": 6,
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedFullParentMaskVerified": true
  },
  "artifact": {
    "id": 16333166559,
    "name": "black-host-spawn-signal-masks-aggregate",
    "sizeBytes": 895,
    "digest": "sha256:b80e9ec58e186327692f962e9b13efc8ac17cdc9bf24244cb538ae6b6097fdd1",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "cf3fcdae7727919742fb09f5d5ee904006645109",
    "workflow": "02a8905b47a2a40f8bbc0f884ed5b2afe57df90d"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact spawn signal masks observation");
 const a=r.aggregate,s=r.selfTest;
 const plan=[["inherit",[]],["explicit",[]],["explicit",[0]],["explicit",[1,2]],["explicit",[0,1,2]],["explicit",[2]]];
 const rows=plan.map(([mode,indices])=>[mode,indices,[0,1,2].map(i=>Number(indices.includes(i)))]);
 req(eq(rows.map(x=>x[2].reduce((n,v)=>n+v,0)),[0,0,1,2,3,1]),"mask cardinalities");
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=plan.length;
 for(const [k,v] of Object.entries({SpawnCalls:n,ReapedChildren:n,InheritedMasks:1,ExplicitMasks:n-1,ChildMaskReads:2*n,ChildPendingChecks:n,ParentMaskReads:1+2*n,ChildExitCodes:Array(n).fill(0)}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(n===6&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_spawn_signal_masks_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSpawnSignalMasksExecuted,"scope");
 for(const k of ["hostSpawnSignalMasksVerified","inheritedMaskVerified","explicitReplacementMasksVerified","fullChildMasksConfirmedByExit","childSelectedPendingAbsenceConfirmedByExit","unchangedFullParentMaskVerified","normalChildExitsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSpawnSignalMasksExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","signalsSent","signalDeliveryTested","signalDispositionsChanged","parentMaskChanged","rawPidsRetained","rawParentMaskRetained","rawPathsRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_spawn_signal_masks/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-spawn-signal-masks.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===178,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,spawnCalls:record.aggregate.spawnCalls,childMaskReads:record.aggregate.childMaskReads,parentMaskReads:record.aggregate.parentMaskReads,hostSpawnSignalMasksVerified:true,androidSpawnSignalMasksExecuted:false}));
