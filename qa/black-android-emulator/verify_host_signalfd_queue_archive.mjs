import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48142506048.json"));
const expected={
  "run": 48142506048,
  "job": 147747682316,
  "sourceRevision": "5a1735ca1b56af174ad28856e3c99f67a5dedf96",
  "workflowConclusion": "success",
  "regressionRun": 48142505966,
  "regressionJob": 147747682600,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48140515995,
    "archiveOnly": true,
    "negativeControlsRejected": 160,
    "comparedBytes": 83,
    "traceEvents": 6,
    "matchedMovePairs": 1,
    "hostInotifyRenameVerified": true,
    "androidInotifyExecuted": false
  },
  "selfTest": {
    "expectedBatchCounts": [
      1,
      3,
      1
    ],
    "expectedEmptyChecks": 4,
    "expectedPollMasks": [
      0,
      1,
      0,
      1,
      0,
      1,
      0
    ],
    "expectedRealtimeRecords": 3,
    "expectedSentSignals": 7,
    "expectedSignalRecords": 5,
    "expectedStandardRecords": 2,
    "expectedTrace": [
      [
        "standard",
        0,
        0
      ],
      [
        "realtime",
        -1,
        17
      ],
      [
        "realtime",
        -1,
        41
      ],
      [
        "realtime",
        -1,
        93
      ],
      [
        "standard",
        0,
        0
      ]
    ],
    "fixtureAssertions": 12,
    "hostSignalfdQueueExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSignalfdExecuted": false,
    "cleanupError": false,
    "emptyChecks": 4,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_own_process_signalfd_queue",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSignalfdQueueVerified": true,
    "mixedSignalPriorityTested": false,
    "multiThreadSignalRoutingTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedBatchCounts": [
      1,
      3,
      1
    ],
    "observedPollMasks": [
      0,
      1,
      0,
      1,
      0,
      1,
      0
    ],
    "observedTrace": [
      [
        "standard",
        0,
        0
      ],
      [
        "realtime",
        -1,
        17
      ],
      [
        "realtime",
        -1,
        41
      ],
      [
        "realtime",
        -1,
        93
      ],
      [
        "standard",
        0,
        0
      ]
    ],
    "originalMaskRestoredVerified": true,
    "otherProcessSignaled": false,
    "outcome": "host_signalfd_queue_oracle_pass",
    "packageInstallAttempted": false,
    "pendingSignalsAtCleanup": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollRegistrationRetired": true,
    "privateAssetsUsed": false,
    "queueLimitTested": false,
    "rawDescriptorsRetained": false,
    "rawProcessIdsRetained": false,
    "rawUserIdsRetained": false,
    "realtimeFifoVerified": true,
    "realtimeRecords": 3,
    "run": "48142506048",
    "sameProcessIdentityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "selectedSignalsBlockedVerified": true,
    "sentSignals": 7,
    "sharedGameplayVerified": false,
    "signalRecords": 5,
    "signalfdFlagsVerified": true,
    "sourceRevision": "5a1735ca1b56af174ad28856e3c99f67a5dedf96",
    "stage": "complete",
    "standardCoalescingVerified": true,
    "standardReactivatedVerified": true,
    "standardRecords": 2,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16205976910,
    "name": "black-host-signalfd-queue-aggregate",
    "sizeBytes": 870,
    "digest": "sha256:a29946bdef8ca9f57a4ac7fa3c1458d0140c919cce267af07b5196d2be49b2aa",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "193d242f8be822f94126e9837b4a2ea3fe004b5e",
    "workflow": "e78bfee9c2fbd8294030b892dc344c4fe43aaf77"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact signalfd observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_signalfd_queue_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostSignalfdQueueExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","hostSignalfdQueueVerified","nonRoot","originalMaskRestoredVerified","pollRegistrationRetired","realtimeFifoVerified","sameProcessIdentityVerified","selectedSignalsBlockedVerified","signalfdFlagsVerified","standardCoalescingVerified","standardReactivatedVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidSignalfdExecuted","cleanupError","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mixedSignalPriorityTested","multiThreadSignalRoutingTested","nativeArm64Verified","otherProcessSignaled","packageInstallAttempted","pendingSignalsAtCleanup","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","queueLimitTested","rawDescriptorsRetained","rawProcessIdsRetained","rawUserIdsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.sentSignals===7&&a.signalRecords===5&&a.standardRecords===2&&a.realtimeRecords===3&&a.emptyChecks===4,"counts");
 req(equal(a.observedTrace,[["standard",0,0],["realtime",-1,17],["realtime",-1,41],["realtime",-1,93],["standard",0,0]])&&equal(a.observedBatchCounts,[1,3,1])&&equal(a.observedPollMasks,[0,1,0,1,0,1,0]),"exact trace");
 req(a.observedTrace.length===a.signalRecords&&a.observedBatchCounts.reduce((x,y)=>x+y,0)===a.signalRecords&&a.observedTrace.filter(t=>t[0]==="standard").length===a.standardRecords&&a.observedTrace.filter(t=>t[0]==="realtime").length===a.realtimeRecords,"accounting");
 req(a.sentSignals===s.expectedSentSignals&&a.signalRecords===s.expectedSignalRecords&&a.standardRecords===s.expectedStandardRecords&&a.realtimeRecords===s.expectedRealtimeRecords&&a.emptyChecks===s.expectedEmptyChecks&&equal(a.observedTrace,s.expectedTrace)&&equal(a.observedBatchCounts,s.expectedBatchCounts)&&equal(a.observedPollMasks,s.expectedPollMasks),"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===160&&r.priorArchiveVerification.comparedBytes===83&&r.priorArchiveVerification.traceEvents===6&&r.priorArchiveVerification.matchedMovePairs===1&&r.priorArchiveVerification.androidInotifyExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_signalfd_queue/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-signalfd-queue.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===126,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,sentSignals:7,signalRecords:5,realtimeRecords:3,hostSignalfdQueueVerified:true,androidSignalfdExecuted:false}));
