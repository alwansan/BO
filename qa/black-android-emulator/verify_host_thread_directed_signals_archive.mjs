import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48479754586.json"));
const expected={
  "run": 48479754586,
  "job": 148924132807,
  "sourceRevision": "71c92c0b07403c0649df2f0bfa96448076d3ff09",
  "workflowConclusion": "success",
  "regressionRun": 48479754509,
  "regressionJob": 148924132766,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48478541982,
    "archiveOnly": true,
    "negativeControlsRejected": 100,
    "consistentCalls": 2,
    "completeComparedWords": 40,
    "hostRobustMutexVerified": true,
    "androidRobustMutexExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadDirectedSignalsExecuted": false,
    "expectedPendingRows": [
      [
        1,
        0,
        2,
        0
      ],
      [
        0,
        1,
        0,
        2
      ]
    ],
    "expectedReceiveRows": [
      [
        1,
        0,
        2,
        0
      ],
      [
        0,
        1,
        0,
        2
      ]
    ],
    "expectedDrainRows": [
      [
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        0
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedSends": 4,
    "expectedReceives": 4,
    "expectedNonTargetChecks": 4,
    "expectedWorkerPendingQueries": 16,
    "expectedParentPendingQueries": 10,
    "expectedBarrierWaits": 36,
    "expectedSerialReturns": 12,
    "expectedWorkerIdentityChecks": 2,
    "expectedInheritedMaskChecks": 2,
    "expectedRestores": 1,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_directed_signals",
    "run": "48479754586",
    "sourceRevision": "71c92c0b07403c0649df2f0bfa96448076d3ff09",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedPendingRows": [
      [
        1,
        0,
        2,
        0
      ],
      [
        0,
        1,
        0,
        2
      ]
    ],
    "observedReceiveRows": [
      [
        1,
        0,
        2,
        0
      ],
      [
        0,
        1,
        0,
        2
      ]
    ],
    "observedDrainRows": [
      [
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        0
      ]
    ],
    "creates": 2,
    "joins": 2,
    "sends": 4,
    "receives": 4,
    "nonTargetChecks": 4,
    "workerPendingQueries": 16,
    "parentPendingQueries": 10,
    "barrierWaits": 36,
    "serialReturns": 12,
    "workerIdentityChecks": 2,
    "inheritedMaskChecks": 2,
    "restores": 1,
    "barrierDestroys": 1,
    "hostThreadDirectedSignalsVerified": true,
    "targetPendingVerified": true,
    "nonTargetIsolationVerified": true,
    "parentIsolationVerified": true,
    "sigwaitConsumptionVerified": true,
    "allSelectedPendingDrained": true,
    "originalMaskRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadDirectedSignalsExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "externalThreadsTargeted": false,
    "handlersInstalled": false,
    "realtimeQueueTested": false,
    "concurrentSendsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "originalMaskRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_directed_signals_oracle_pass"
  },
  "artifact": {
    "id": 16368319615,
    "name": "black-host-thread-directed-signals-aggregate",
    "sizeBytes": 851,
    "digest": "sha256:7c95e8cd0be2b73f2413cdeb17263f9dde41593616b7bfe1ecfa38a3c0924237",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "9178e85100b43c5de671c1f08aa35c03931969ee",
    "workflow": "ad4df6e10f1f6f2b7948446b016c17eb4ad3d42c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native thread-directed signal archive");
 const a=r.aggregate,s=r.selfTest,workers=2,targets=[0,1,0,1],signals=[1,1,2,2],g=targets.length;
 const delivery=Array.from({length:workers},(_,i)=>targets.map((t,j)=>t===i?signals[j]:0)),drain=delivery.map(row=>row.map(()=>0));
 req(eq(a.observedPendingRows,delivery)&&eq(s.expectedPendingRows,delivery)&&eq(a.observedReceiveRows,delivery)&&eq(s.expectedReceiveRows,delivery)&&eq(a.observedDrainRows,drain)&&eq(s.expectedDrainRows,drain),"independent routing and drain model");
 const c={Creates:workers,Joins:workers,Sends:g,Receives:g,NonTargetChecks:g*(workers-1),WorkerPendingQueries:2*g*workers,ParentPendingQueries:2*g+2,BarrierWaits:3*g*(workers+1),SerialReturns:3*g,WorkerIdentityChecks:workers,InheritedMaskChecks:workers,Restores:1,BarrierDestroys:1};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_thread_directed_signals_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostThreadDirectedSignalsExecuted,"scope");
 for(const k of ["hostThreadDirectedSignalsVerified","targetPendingVerified","nonTargetIsolationVerified","parentIsolationVerified","sigwaitConsumptionVerified","allSelectedPendingDrained","originalMaskRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadDirectedSignalsExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","externalThreadsTargeted","handlersInstalled","realtimeQueueTested","concurrentSendsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","originalMaskRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_directed_signals/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-directed-signals.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===137,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,sends:record.aggregate.sends,receives:record.aggregate.receives,hostThreadDirectedSignalsVerified:true,androidThreadDirectedSignalsExecuted:false}));
