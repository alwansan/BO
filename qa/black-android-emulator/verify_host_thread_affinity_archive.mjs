import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48407464592.json"));
const expected={
  "run": 48407464592,
  "job": 148673553173,
  "sourceRevision": "3abc659e936c7901b0f5db43a54329911c95118e",
  "workflowConclusion": "success",
  "regressionRun": 48407464394,
  "regressionJob": 148673553101,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48405683205,
    "archiveOnly": true,
    "negativeControlsRejected": 177,
    "childComparedBytes": 24576,
    "comparisonChecks": 15,
    "hostWait4AccountingVerified": true,
    "androidWait4AccountingExecuted": false
  },
  "selfTest": {
    "expectedExternalWorkerViews": 4,
    "expectedJoinedThreads": 1,
    "expectedParentViews": 5,
    "expectedPlan": [
      "inherit",
      "first",
      "second",
      "restore"
    ],
    "expectedRetiredThreads": 1,
    "expectedRows": [
      [
        "inherit",
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "first",
        [
          1,
          0,
          0
        ],
        [
          1,
          0,
          0
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "second",
        [
          0,
          1,
          0
        ],
        [
          0,
          1,
          0
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "restore",
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ]
      ]
    ],
    "expectedSetCalls": 3,
    "expectedSnapshots": 4,
    "expectedWorkerIdentityChecks": 4,
    "expectedWorkerViews": 4,
    "fixtureAssertions": 12,
    "hostThreadAffinityExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidThreadAffinityExecuted": false,
    "cleanupError": false,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "distinctAdmittedCpuMasksVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_thread_affinity",
    "externalNetworkUsed": false,
    "externalOwnedWorkerViewVerified": true,
    "externalWorkerViews": 4,
    "fullWorkerRestorationVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostThreadAffinityVerified": true,
    "inheritedAffinityVerified": true,
    "joinedThreads": 1,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPlan": [
      "inherit",
      "first",
      "second",
      "restore"
    ],
    "observedRows": [
      [
        "inherit",
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "first",
        [
          1,
          0,
          0
        ],
        [
          1,
          0,
          0
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "second",
        [
          0,
          1,
          0
        ],
        [
          0,
          1,
          0
        ],
        [
          1,
          1,
          1
        ]
      ],
      [
        "restore",
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ],
        [
          1,
          1,
          1
        ]
      ]
    ],
    "outcome": "host_thread_affinity_oracle_pass",
    "packageInstallAttempted": false,
    "parentAffinityChanged": false,
    "parentViews": 5,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAffinitySetsRetained": false,
    "rawCpuIdsRetained": false,
    "rawThreadIdsRetained": false,
    "retiredThreads": 1,
    "run": "48407464592",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "setCalls": 3,
    "sharedGameplayVerified": false,
    "snapshots": 4,
    "sourceRevision": "3abc659e936c7901b0f5db43a54329911c95118e",
    "stage": "complete",
    "systemAffinityChanged": false,
    "timingPerformanceVerified": false,
    "unchangedParentAffinityVerified": true,
    "unrelatedThreadsQueried": false,
    "workerIdentityChecks": 4,
    "workerLocalAffinityVerified": true,
    "workerViews": 4
  },
  "artifact": {
    "id": 16335158225,
    "name": "black-host-thread-affinity-aggregate",
    "sizeBytes": 856,
    "digest": "sha256:537dadd235c59851fa197ffb2a71e092461375177d18b576ab386a9074f6436c",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "088cda6d206a710c23550fc73a3ab925c9da596a",
    "workflow": "8c3d468987365b16e141cd50ab8859f816565e26"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact thread affinity observation");
 const a=r.aggregate,s=r.selfTest,plan=["inherit","first","second","restore"];
 const rows=plan.map(mode=>{const b=mode==="first"?[1,0,0]:mode==="second"?[0,1,0]:[1,1,1];return [mode,b,[...b],[1,1,1]];});
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=rows.length;
 for(const [k,v] of Object.entries({SetCalls:n-1,WorkerViews:n,ExternalWorkerViews:n,ParentViews:n+1,Snapshots:n,WorkerIdentityChecks:n,JoinedThreads:1,RetiredThreads:1}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(n===4&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_thread_affinity_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostThreadAffinityExecuted,"scope");
 for(const k of ["hostThreadAffinityVerified","inheritedAffinityVerified","workerLocalAffinityVerified","distinctAdmittedCpuMasksVerified","externalOwnedWorkerViewVerified","unchangedParentAffinityVerified","fullWorkerRestorationVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadAffinityExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","systemAffinityChanged","parentAffinityChanged","unrelatedThreadsQueried","rawCpuIdsRetained","rawThreadIdsRetained","rawAffinitySetsRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_thread_affinity/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-affinity.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===167,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,setCalls:record.aggregate.setCalls,workerViews:record.aggregate.workerViews,parentViews:record.aggregate.parentViews,hostThreadAffinityVerified:true,androidThreadAffinityExecuted:false}));
