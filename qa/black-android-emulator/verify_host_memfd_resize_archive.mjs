import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48134536951.json"));
const expected={
  "run": 48134536951,
  "job": 147719351980,
  "sourceRevision": "a58d909b1daf0b29bef78113534ddae8d00b7793",
  "workflowConclusion": "success",
  "regressionRun": 48134536763,
  "regressionJob": 147719351340,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48132667123,
    "archiveOnly": true,
    "negativeControlsRejected": 96,
    "streamComparedBytes": 103,
    "sourceComparedBytes": 256,
    "hostSendfileOffsetsVerified": true,
    "androidSendfileExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 1275,
    "expectedEofChecks": 2,
    "expectedImageSha256": [
      "b4c6bfd3d566c6fe9982e5bdafcc4cbe2763ef331aab50bf452e91c9455bf09c",
      "4b1f8e6ca9417a9ff8fe5fd177ee9fc96c962917cc907a12e9567f81962782ae",
      "d9afaacb8d25d912b00361e35f3539e5cc0b6286650405bc4172f856498b0c22",
      "d5491ebff55c15d8c07ca20c9da2442c9f2a949119ff445d955f72b7d1c69c17",
      "d736a7b7dbfd6d27b19dddc30717df8c4d98eb4f7abba5dec639e0c43b1c1878",
      "015275e61fa0d0751c1d9f45541c7804c895404455470710ade3786f282f2da0"
    ],
    "expectedOffsets": [
      143,
      143,
      143,
      143,
      143,
      143,
      166
    ],
    "expectedReadCounts": [
      160,
      320,
      73,
      320,
      379,
      23
    ],
    "expectedSizes": [
      160,
      320,
      73,
      320,
      379
    ],
    "fixtureAssertions": 9,
    "hostMemfdResizeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFileResizeExecuted": false,
    "cleanupError": false,
    "comparedBytes": 1275,
    "concurrentWritersTested": false,
    "discardedTailNotRestoredVerified": true,
    "diskPersistenceVerified": false,
    "duplicateIdentityVerified": true,
    "emulatorExecuted": false,
    "eofChecks": 2,
    "evidenceKind": "host_linux_owned_memfd_resize_zero_fill",
    "expectedImageSha256": [
      "b4c6bfd3d566c6fe9982e5bdafcc4cbe2763ef331aab50bf452e91c9455bf09c",
      "4b1f8e6ca9417a9ff8fe5fd177ee9fc96c962917cc907a12e9567f81962782ae",
      "d9afaacb8d25d912b00361e35f3539e5cc0b6286650405bc4172f856498b0c22",
      "d5491ebff55c15d8c07ca20c9da2442c9f2a949119ff445d955f72b7d1c69c17",
      "d736a7b7dbfd6d27b19dddc30717df8c4d98eb4f7abba5dec639e0c43b1c1878",
      "015275e61fa0d0751c1d9f45541c7804c895404455470710ade3786f282f2da0"
    ],
    "externalNetworkUsed": false,
    "gapZeroFilledAndPatchVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMemfdResizeVerified": true,
    "initialGrowthZeroFillVerified": true,
    "mappedResizeTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      "b4c6bfd3d566c6fe9982e5bdafcc4cbe2763ef331aab50bf452e91c9455bf09c",
      "4b1f8e6ca9417a9ff8fe5fd177ee9fc96c962917cc907a12e9567f81962782ae",
      "d9afaacb8d25d912b00361e35f3539e5cc0b6286650405bc4172f856498b0c22",
      "d5491ebff55c15d8c07ca20c9da2442c9f2a949119ff445d955f72b7d1c69c17",
      "d736a7b7dbfd6d27b19dddc30717df8c4d98eb4f7abba5dec639e0c43b1c1878",
      "015275e61fa0d0751c1d9f45541c7804c895404455470710ade3786f282f2da0"
    ],
    "observedOffsets": [
      143,
      143,
      143,
      143,
      143,
      143,
      166
    ],
    "observedReadCounts": [
      160,
      320,
      73,
      320,
      379,
      23
    ],
    "observedSizes": [
      160,
      320,
      73,
      320,
      379
    ],
    "outcome": "host_memfd_resize_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalAllocationVerified": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48134536951",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sequentialReadAfterRegrowVerified": true,
    "sharedGameplayVerified": false,
    "shrinkPreservedOffsetVerified": true,
    "sourceRevision": "a58d909b1daf0b29bef78113534ddae8d00b7793",
    "stage": "complete",
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16202080253,
    "name": "black-host-memfd-resize-aggregate",
    "sizeBytes": 1097,
    "digest": "sha256:e781d4cedb9ff30952faf506dd1a729f4cb981f72ad73988e492f8773a95e946",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "193dd19cb66ca6afd8e7d8ccb7c1a1b466cfb59e",
    "workflow": "d9b40fc46a95d4aecbdd9e213d3d926985a48b31"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact memfd resize observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_memfd_resize_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMemfdResizeExecuted===false&&s.fixtureAssertions===9,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","discardedTailNotRestoredVerified","duplicateIdentityVerified","gapZeroFilledAndPatchVerified","hostMemfdResizeVerified","initialGrowthZeroFillVerified","nonRoot","sequentialReadAfterRegrowVerified","shrinkPreservedOffsetVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidFileResizeExecuted","cleanupError","concurrentWritersTested","diskPersistenceVerified","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mappedResizeTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationVerified","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===1275&&a.eofChecks===2&&a.observedReadCounts.reduce((x,y)=>x+y,0)===a.comparedBytes,"byte and EOF accounting");
 req(equal(a.observedSizes,[160,320,73,320,379])&&equal(a.observedReadCounts,[160,320,73,320,379,23])&&equal(a.observedOffsets,[143,143,143,143,143,143,166]),"exact trace");
 req(a.comparedBytes===s.expectedComparedBytes&&a.eofChecks===s.expectedEofChecks&&equal(a.observedSizes,s.expectedSizes)&&equal(a.observedReadCounts,s.expectedReadCounts)&&equal(a.observedOffsets,s.expectedOffsets),"oracle counts");
 req(equal(a.observedImageSha256,a.expectedImageSha256)&&equal(a.expectedImageSha256,s.expectedImageSha256)&&new Set(a.observedImageSha256).size===6,"six image digests");
 req(r.priorArchiveVerification.negativeControlsRejected===96&&r.priorArchiveVerification.streamComparedBytes===103&&r.priorArchiveVerification.sourceComparedBytes===256&&r.priorArchiveVerification.androidSendfileExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_memfd_resize/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-memfd-resize.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===119,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:1275,eofChecks:2,hostMemfdResizeVerified:true,androidFileResizeExecuted:false}));
