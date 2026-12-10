import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48467103592.json"));
const expected={
  "run": 48467103592,
  "job": 148881798923,
  "sourceRevision": "26bdd4c95f17aa91eb143f9585d5e170e2acddf7",
  "workflowConclusion": "success",
  "regressionRun": 48467103465,
  "regressionJob": 148881798808,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48465803872,
    "archiveOnly": true,
    "negativeControlsRejected": 214,
    "traceEntries": 36,
    "stateEntries": 36,
    "hostPthreadAtforkVerified": true,
    "androidPthreadAtforkExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadSignalMasksExecuted": false,
    "expectedParentMasks": [
      1,
      2,
      3
    ],
    "expectedPlan": [
      [
        [
          0,
          2
        ],
        [
          1,
          1
        ],
        [
          2,
          1
        ],
        [
          2,
          2
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ],
        [
          2,
          2
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          1,
          1
        ],
        [
          1,
          2
        ],
        [
          0,
          3
        ],
        [
          2,
          0
        ]
      ]
    ],
    "expectedRows": [
      [
        1,
        3,
        2,
        1,
        2
      ],
      [
        2,
        3,
        1,
        2,
        1
      ],
      [
        3,
        2,
        0,
        3,
        0
      ]
    ],
    "expectedOldMasks": [
      [
        1,
        3,
        2,
        1
      ],
      [
        2,
        3,
        1,
        2
      ],
      [
        3,
        2,
        0,
        3
      ]
    ],
    "expectedWorkerCreates": 3,
    "expectedWorkerJoins": 3,
    "expectedWorkerMutations": 12,
    "expectedBlockCalls": 3,
    "expectedUnblockCalls": 4,
    "expectedSetCalls": 5,
    "expectedWorkerQueries": 15,
    "expectedWorkerOldMaskChecks": 12,
    "expectedParentMutations": 4,
    "expectedParentOldMaskChecks": 4,
    "expectedParentQueries": 7,
    "expectedInheritanceChecks": 3,
    "expectedParentIsolationChecks": 3,
    "expectedWorkerIdentityChecks": 3
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_signal_masks",
    "run": "48467103592",
    "sourceRevision": "26bdd4c95f17aa91eb143f9585d5e170e2acddf7",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedParentMasks": [
      1,
      2,
      3
    ],
    "observedParentAfterMasks": [
      1,
      2,
      3
    ],
    "observedPlan": [
      [
        [
          0,
          2
        ],
        [
          1,
          1
        ],
        [
          2,
          1
        ],
        [
          2,
          2
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ],
        [
          2,
          2
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          1,
          1
        ],
        [
          1,
          2
        ],
        [
          0,
          3
        ],
        [
          2,
          0
        ]
      ]
    ],
    "observedRows": [
      [
        1,
        3,
        2,
        1,
        2
      ],
      [
        2,
        3,
        1,
        2,
        1
      ],
      [
        3,
        2,
        0,
        3,
        0
      ]
    ],
    "observedOldMasks": [
      [
        1,
        3,
        2,
        1
      ],
      [
        2,
        3,
        1,
        2
      ],
      [
        3,
        2,
        0,
        3
      ]
    ],
    "workerCreates": 3,
    "workerJoins": 3,
    "workerMutations": 12,
    "blockCalls": 3,
    "unblockCalls": 4,
    "setCalls": 5,
    "workerQueries": 15,
    "workerOldMaskChecks": 12,
    "parentMutations": 4,
    "parentOldMaskChecks": 4,
    "parentQueries": 7,
    "inheritanceChecks": 3,
    "parentIsolationChecks": 3,
    "workerIdentityChecks": 3,
    "hostThreadSignalMasksVerified": true,
    "inheritanceVerified": true,
    "workerMaskIsolationVerified": true,
    "oldMasksVerified": true,
    "unrelatedMaskBitsPreservedVerified": true,
    "originalParentMaskRestoredVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadSignalMasksExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "signalsSent": false,
    "signalDeliveryTested": false,
    "concurrentWorkerMutationsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "fullOriginalMaskRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_signal_masks_oracle_pass"
  },
  "artifact": {
    "id": 16364620222,
    "name": "black-host-thread-signal-masks-aggregate",
    "sizeBytes": 869,
    "digest": "sha256:1d5945ec94fdef2451e0f940b717891e14796f43707a9e0c48735f7279318951",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "193b074ee33c3c6aba7507e71b0aa2276b357421",
    "workflow": "f75d227a1b8e36876db688ab281d4ba33104ea01"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread signal mask archive");
 const a=r.aggregate,s=r.selfTest;
 const parents=[1,2,3],plan=[[[0,2],[1,1],[2,1],[2,2]],[[0,1],[1,2],[2,2],[2,1]],[[1,1],[1,2],[0,3],[2,0]]];
 const rows=[],old=[],counts=[0,0,0];
 for(let g=0;g<parents.length;g++){
   let m=parents[g];const row=[m],prev=[];
   for(const [op,bits] of plan[g]){req(op>=0&&op<=2&&bits>=0&&bits<=3,"valid plan");prev.push(m);counts[op]++;m=op===0?m|bits:op===1?m&~bits:bits;row.push(m);}
   req(m!==parents[g],"worker final differs from parent");rows.push(row);old.push(prev);
 }
 req(eq(a.observedParentMasks,parents)&&eq(a.observedParentAfterMasks,parents)&&eq(s.expectedParentMasks,parents),"parent isolation");
 req(eq(a.observedPlan,plan)&&eq(s.expectedPlan,plan),"plan");
 req(eq(a.observedRows,rows)&&eq(s.expectedRows,rows)&&eq(a.observedOldMasks,old)&&eq(s.expectedOldMasks,old),"independent mask transition model");
 const c={WorkerCreates:3,WorkerJoins:3,WorkerMutations:counts.reduce((x,y)=>x+y,0),BlockCalls:counts[0],UnblockCalls:counts[1],SetCalls:counts[2],WorkerQueries:rows.flat().length,WorkerOldMaskChecks:old.flat().length,ParentMutations:parents.length+1,ParentOldMaskChecks:parents.length+1,ParentQueries:parents.length*2+1,InheritanceChecks:parents.length,ParentIsolationChecks:parents.length,WorkerIdentityChecks:parents.length};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_thread_signal_masks_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostThreadSignalMasksExecuted,"scope");
 for(const k of ["hostThreadSignalMasksVerified","inheritanceVerified","workerMaskIsolationVerified","oldMasksVerified","unrelatedMaskBitsPreservedVerified","originalParentMaskRestoredVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadSignalMasksExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","signalsSent","signalDeliveryTested","concurrentWorkerMutationsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","fullOriginalMaskRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_signal_masks/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-signal-masks.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===199,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,workerMutations:record.aggregate.workerMutations,workerQueries:record.aggregate.workerQueries,hostThreadSignalMasksVerified:true,androidThreadSignalMasksExecuted:false}));
