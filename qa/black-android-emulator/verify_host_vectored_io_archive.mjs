import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48118736149.json"));
const expected={
  "run": 48118736149,
  "job": 147663205494,
  "sourceRevision": "cf8e7fb33cedd693cab570f6d347d1f4f64191c2",
  "workflowConclusion": "success",
  "regressionRun": 48118736176,
  "regressionJob": 147663201668,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48114874271,
    "archiveOnly": true,
    "negativeControlsRejected": 103,
    "treePinNegativeControlsRejected": 2,
    "observedTraceLength": 29,
    "semaphoreReads": 9,
    "ordinaryReads": 3,
    "hostEventfdSemaphoreVerified": true,
    "priorRegressionConclusion": "failure",
    "androidLooperExecuted": false
  },
  "selfTest": {
    "expectedFinalSha256": "7eb48a7703f6345d9435cb0e1a130bc0c75450d8b81b5b6b407b26c6c5f4ffef",
    "expectedPayloadComparedBytes": 253,
    "expectedPositionalSha256": "0530bede0adc603130dff4a62e5c8f182fe50df90c39672cc711dfdc41f2680e",
    "expectedUntouchedBufferBytes": 31,
    "fixtureAssertions": 9,
    "hostVectoredIoExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFileIoExecuted": false,
    "cleanupError": false,
    "completeFileVerified": true,
    "concurrentWritersTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_memfd_vectored_io",
    "exactEofZeroVerified": true,
    "expectedFinalSha256": "7eb48a7703f6345d9435cb0e1a130bc0c75450d8b81b5b6b407b26c6c5f4ffef",
    "externalNetworkUsed": false,
    "finalSize": 192,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostVectoredIoVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedFinalSha256": "7eb48a7703f6345d9435cb0e1a130bc0c75450d8b81b5b6b407b26c6c5f4ffef",
    "observedOffsets": [
      17,
      17,
      17,
      17,
      36,
      45,
      45
    ],
    "outcome": "host_vectored_io_oracle_pass",
    "ownedAnonymousFiles": 1,
    "packageInstallAttempted": false,
    "payloadComparedBytes": 253,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "positionalOffsetPreserved": true,
    "positionalReadBytes": 37,
    "positionalWriteBytes": 33,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48118736149",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sequentialOffsetAdvanced": true,
    "sequentialReadBytes": 19,
    "sequentialWriteBytes": 9,
    "sharedGameplayVerified": false,
    "shortReadBytes": 5,
    "shortReadTailPreserved": true,
    "sourceRevision": "cf8e7fb33cedd693cab570f6d347d1f4f64191c2",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "untouchedBufferBytes": 31,
    "zeroLengthVectorPreserved": true
  },
  "artifact": {
    "id": 16194178233,
    "name": "black-host-vectored-io-aggregate",
    "sizeBytes": 841,
    "digest": "sha256:e337f05fa5c43d9b08f1993ac2e914a5ddab65cc54986e3775d779bac50ded90",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "3fba55c20bc15269a41656a09631df1ca4e04998",
    "workflow": "a4829efe2a012236421af8861ae883057129ddaa"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact vectored IO observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_vectored_io_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostVectoredIoExecuted===false&&s.fixtureAssertions===9,"synthetic oracle");
 for(const k of ["allOwnedObjectsRetired","completeFileVerified","exactEofZeroVerified","hostVectoredIoVerified","positionalOffsetPreserved","sequentialOffsetAdvanced","shortReadTailPreserved","zeroLengthVectorPreserved"])req(a[k]===true,"measured "+k);
 for(const k of ["androidFileIoExecuted","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.payloadComparedBytes===253&&a.untouchedBufferBytes===31&&a.finalSize===192&&a.positionalReadBytes===37&&a.positionalWriteBytes===33&&a.sequentialReadBytes===19&&a.sequentialWriteBytes===9&&a.shortReadBytes===5,"actual counts");
 req(JSON.stringify(a.observedOffsets)===JSON.stringify([17,17,17,17,36,45,45]),"offset sequence");
 req(a.observedFinalSha256===a.expectedFinalSha256&&a.expectedFinalSha256===s.expectedFinalSha256&&s.expectedPayloadComparedBytes===253&&s.expectedUntouchedBufferBytes===31,"oracle agreement");
 req(r.priorArchiveVerification.negativeControlsRejected===103&&r.priorArchiveVerification.treePinNegativeControlsRejected===2&&r.priorArchiveVerification.priorRegressionConclusion==="failure","prior archived failure not promoted");
}
verify(record);
const b=read("./host_vectored_io/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-vectored-io.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,payloadComparedBytes:253,untouchedBufferBytes:31,hostVectoredIoVerified:true,androidFileIoExecuted:false}));
