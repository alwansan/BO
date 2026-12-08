import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48148288616.json"));
const expected={
  "run": 48148288616,
  "job": 147768156310,
  "sourceRevision": "23e0097dacd5624e96d7ac67ede19f1fcdd4f69c",
  "workflowConclusion": "success",
  "regressionRun": 48148288430,
  "regressionJob": 147768155961,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48146403307,
    "archiveOnly": true,
    "negativeControlsRejected": 147,
    "comparedBytes": 723,
    "readbacks": 9,
    "closedDescriptors": 3,
    "hostOpenFileReplacementVerified": true,
    "androidFileReplacementExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 111,
    "expectedConsumedRecords": 4,
    "expectedEmptyChecks": 3,
    "expectedPayloadSha256": "55379baadf6e94f2bf7d6a0ce0b91cb347470b8d35eb5dbb68141d195c4dd363",
    "expectedPeekCounts": [
      0,
      37
    ],
    "expectedReadCounts": [
      0,
      37,
      51,
      23
    ],
    "expectedStates": [
      [
        0,
        0
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        37,
        1
      ],
      [
        37,
        1
      ],
      [
        51,
        1
      ],
      [
        0,
        0
      ],
      [
        23,
        1
      ],
      [
        0,
        0
      ]
    ],
    "expectedWriteCounts": [
      0,
      37,
      51,
      23
    ],
    "expectedZeroLengthRecords": 1,
    "fixtureAssertions": 10,
    "hostDatagramPendingLengthExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidDatagramPendingLengthExecuted": false,
    "cleanupError": false,
    "comparedBytes": 111,
    "concurrentSendersTested": false,
    "consumedRecords": 4,
    "drainedQueueVerified": true,
    "emptyChecks": 3,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_datagram_pending_length",
    "expectedPayloadSha256": "55379baadf6e94f2bf7d6a0ce0b91cb347470b8d35eb5dbb68141d195c4dd363",
    "externalNetworkUsed": false,
    "freshRecordAfterDrainVerified": true,
    "guestBootObserved": false,
    "headLengthNotQueuedTotalVerified": true,
    "historicalRootCauseVerified": false,
    "hostDatagramPendingLengthVerified": true,
    "hostMachine": "x86_64",
    "inetUdpTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPayloadSha256": "55379baadf6e94f2bf7d6a0ce0b91cb347470b8d35eb5dbb68141d195c4dd363",
    "observedPeekCounts": [
      0,
      37
    ],
    "observedReadCounts": [
      0,
      37,
      51,
      23
    ],
    "observedStates": [
      [
        0,
        0
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        37,
        1
      ],
      [
        37,
        1
      ],
      [
        51,
        1
      ],
      [
        0,
        0
      ],
      [
        23,
        1
      ],
      [
        0,
        0
      ]
    ],
    "observedWriteCounts": [
      0,
      37,
      51,
      23
    ],
    "outcome": "host_datagram_pending_length_oracle_pass",
    "ownedDatagramPairVerified": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollRegistrationRetired": true,
    "positivePeekPreservesRecordVerified": true,
    "privateAssetsUsed": false,
    "queueCapacityTested": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48148288616",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "23e0097dacd5624e96d7ac67ede19f1fcdd4f69c",
    "stage": "complete",
    "streamLengthSemanticsTested": false,
    "timingPerformanceVerified": false,
    "zeroLengthConsumedRevealsNextVerified": true,
    "zeroLengthHeadDistinguishedFromEmptyVerified": true,
    "zeroLengthPeekPreservesRecordVerified": true,
    "zeroLengthRecords": 1
  },
  "artifact": {
    "id": 16208724264,
    "name": "black-host-datagram-pending-length-aggregate",
    "sizeBytes": 942,
    "digest": "sha256:3c521a2f4ef695b66d9bca635a7be45766e6bb87ecc445881f0f331c7e6e97bd",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "dacd7603cfd2ca5a682de8791a953a135fbf73ed",
    "workflow": "5810deaecc74464f99623a1c5cd289340c82ce33"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact datagram pending length observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_datagram_pending_length_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostDatagramPendingLengthExecuted===false&&s.fixtureAssertions===10,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","drainedQueueVerified","freshRecordAfterDrainVerified","headLengthNotQueuedTotalVerified","hostDatagramPendingLengthVerified","nonRoot","ownedDatagramPairVerified","pollRegistrationRetired","positivePeekPreservesRecordVerified","zeroLengthConsumedRevealsNextVerified","zeroLengthHeadDistinguishedFromEmptyVerified","zeroLengthPeekPreservesRecordVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidDatagramPendingLengthExecuted","cleanupError","concurrentSendersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","inetUdpTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","queueCapacityTested","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","streamLengthSemanticsTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===111&&a.consumedRecords===4&&a.emptyChecks===3&&a.zeroLengthRecords===1,"counts");
 req(equal(a.observedStates,[[0,0],[0,1],[0,1],[37,1],[37,1],[51,1],[0,0],[23,1],[0,0]])&&equal(a.observedReadCounts,[0,37,51,23])&&equal(a.observedWriteCounts,[0,37,51,23])&&equal(a.observedPeekCounts,[0,37]),"trace");
 req(a.observedReadCounts.length===a.consumedRecords&&a.observedReadCounts.reduce((x,y)=>x+y,0)===a.comparedBytes&&a.observedReadCounts.filter(x=>x===0).length===a.zeroLengthRecords,"accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.consumedRecords===s.expectedConsumedRecords&&a.emptyChecks===s.expectedEmptyChecks&&a.zeroLengthRecords===s.expectedZeroLengthRecords&&equal(a.observedStates,s.expectedStates)&&equal(a.observedReadCounts,s.expectedReadCounts)&&equal(a.observedWriteCounts,s.expectedWriteCounts)&&equal(a.observedPeekCounts,s.expectedPeekCounts)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===147&&r.priorArchiveVerification.comparedBytes===723&&r.priorArchiveVerification.readbacks===9&&r.priorArchiveVerification.closedDescriptors===3&&r.priorArchiveVerification.androidFileReplacementExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_datagram_pending_length/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-datagram-pending-length.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===132,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:111,consumedRecords:4,zeroLengthRecords:1,hostDatagramPendingLengthVerified:true,androidDatagramPendingLengthExecuted:false}));
