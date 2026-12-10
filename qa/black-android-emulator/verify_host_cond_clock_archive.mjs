import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48488938885.json"));
const expected={
  "run": 48488938885,
  "job": 148954742782,
  "sourceRevision": "0c267f051e64771bbae49faa2d135f3170d889b3",
  "workflowConclusion": "success",
  "regressionRun": 48488938780,
  "regressionJob": 148954742933,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48487571137,
    "archiveOnly": true,
    "negativeControlsRejected": 109,
    "detaches": 1,
    "liveReads": 6,
    "hostThreadDetachVerified": true,
    "detachedTerminationVerified": false,
    "androidThreadDetachExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostCondClockExecuted": false,
    "expectedClockCodes": [
      0,
      1
    ],
    "expectedValues": [
      [
        11,
        12,
        13
      ],
      [
        21,
        22,
        23
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedClockSets": 2,
    "expectedClockReadbacks": 2,
    "expectedClockReads": 6,
    "minimumTimedWaitsPerWorker": 3,
    "expectedReadySignals": 6,
    "expectedReadyChecks": 6,
    "expectedPublishes": 6,
    "expectedPublishSignals": 6,
    "expectedAcks": 6,
    "expectedAckChecks": 6,
    "expectedIdentities": 2,
    "expectedAttrDestroys": 2,
    "expectedMutexInits": 2,
    "expectedMutexDestroys": 2,
    "expectedCondInits": 4,
    "expectedCondDestroys": 4
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_cond_clock",
    "run": "48488938885",
    "sourceRevision": "0c267f051e64771bbae49faa2d135f3170d889b3",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedClockCodes": [
      0,
      1
    ],
    "observedValues": [
      [
        11,
        12,
        13
      ],
      [
        21,
        22,
        23
      ]
    ],
    "timedWaitCalls": [
      3,
      3
    ],
    "timedWaitReturns": [
      3,
      3
    ],
    "creates": 2,
    "joins": 2,
    "clockSets": 2,
    "clockReadbacks": 2,
    "clockReads": 6,
    "readySignals": 6,
    "readyChecks": 6,
    "publishes": 6,
    "publishSignals": 6,
    "acks": 6,
    "ackChecks": 6,
    "identities": 2,
    "attrDestroys": 2,
    "mutexInits": 2,
    "mutexDestroys": 2,
    "condInits": 4,
    "condDestroys": 4,
    "hostCondClockVerified": true,
    "clockAttributeReadbackVerified": true,
    "positiveTimedWaitsVerified": true,
    "predicatePublicationsVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "timeoutBehaviorVerified": false,
    "clockAdjustmentTested": false,
    "wakeOrderVerified": false,
    "timingPerformanceVerified": false,
    "androidCondClockExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "deniedOperationsTested": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "rawClockReadingsRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_cond_clock_oracle_pass"
  },
  "artifact": {
    "id": 16373461802,
    "name": "black-host-cond-clock-aggregate",
    "sizeBytes": 803,
    "digest": "sha256:d4a1f31067b9bbf6746696a895c17f43870955337feb2b20c2594bb9029e135d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "10b060981852a0ad6c84a607597b30dc9d873206",
    "workflow": "6f4bb40cfc63f607c3c24977cd5afdc40039d58a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed condition clock archive");
 const a=r.aggregate,s=r.selfTest,workers=2,phases=3;
 const clocks=Array.from({length:workers},(_,i)=>i),values=clocks.map(i=>Array.from({length:phases},(_,g)=>(i+1)*10+g+1));
 req(eq(a.observedClockCodes,clocks)&&eq(s.expectedClockCodes,clocks)&&eq(a.observedValues,values)&&eq(s.expectedValues,values),"independent clock and publication model");
 req(s.minimumTimedWaitsPerWorker===phases&&a.timedWaitCalls.length===workers&&a.timedWaitCalls.every(x=>Number.isInteger(x)&&x>=phases)&&eq(a.timedWaitCalls,a.timedWaitReturns),"positive waits without wake count assumption");
 const c={Creates:workers,Joins:workers,ClockSets:workers,ClockReadbacks:workers,ClockReads:workers*phases,ReadySignals:workers*phases,ReadyChecks:workers*phases,Publishes:workers*phases,PublishSignals:workers*phases,Acks:workers*phases,AckChecks:workers*phases,Identities:workers,AttrDestroys:workers,MutexInits:workers,MutexDestroys:workers,CondInits:workers*2,CondDestroys:workers*2};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_cond_clock_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostCondClockExecuted===false,"host and reference scope");
 for(const k of ["hostCondClockVerified","clockAttributeReadbackVerified","positiveTimedWaitsVerified","predicatePublicationsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["timeoutBehaviorVerified","clockAdjustmentTested","wakeOrderVerified","timingPerformanceVerified","androidCondClockExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","deniedOperationsTested","rawThreadIdsRetained","rawAddressesRetained","rawClockReadingsRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_cond_clock/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-cond-clock.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===115,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,clockReads:record.aggregate.clockReads,timedWaitReturns:record.aggregate.timedWaitReturns,hostCondClockVerified:true,androidCondClockExecuted:false}));
