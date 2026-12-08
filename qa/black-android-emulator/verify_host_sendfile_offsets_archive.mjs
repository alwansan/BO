import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48132667123.json"));
const expected={
  "run": 48132667123,
  "job": 147712722461,
  "sourceRevision": "d49c21f1cb054b1719e070cd83aeb094de1f3a27",
  "workflowConclusion": "success",
  "regressionRun": 48132667009,
  "regressionJob": 147712721932,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48128544119,
    "archiveOnly": true,
    "negativeControlsRejected": 79,
    "childExitStatus": 23,
    "nonConsumingObservations": 2,
    "hostPidfdWaitidVerified": true,
    "androidProcessLifecycleExecuted": false
  },
  "selfTest": {
    "expectedFileOffsets": [
      13,
      42,
      42,
      42,
      256,
      256
    ],
    "expectedSendCounts": [
      47,
      29,
      11,
      0,
      16,
      0
    ],
    "expectedSourceComparedBytes": 256,
    "expectedSourceSha256": "bdfe6a89de6578fe2502015ba6b0a6b105d4f7684f2f0349a861c78c8903be94",
    "expectedStreamComparedBytes": 103,
    "expectedStreamSha256": "e50455fabe1f2bc6ea3c2746448914960104d716d2ce026b95a990fbe3d462f4",
    "fixtureAssertions": 8,
    "hostSendfileOffsetsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSendfileExecuted": false,
    "anonymousLocalStreamVerified": true,
    "cleanupError": false,
    "concurrentTransfersTested": false,
    "emptyLiveStreamChecks": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_memfd_sendfile_local_stream",
    "expectedSourceSha256": "bdfe6a89de6578fe2502015ba6b0a6b105d4f7684f2f0349a861c78c8903be94",
    "expectedStreamSha256": "e50455fabe1f2bc6ea3c2746448914960104d716d2ce026b95a990fbe3d462f4",
    "explicitPreservedAndImplicitAdvancedVerified": true,
    "explicitShortTailAndZeroVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSendfileOffsetsVerified": true,
    "implicitShortTailAndZeroVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedFileOffsets": [
      13,
      42,
      42,
      42,
      256,
      256
    ],
    "observedSendCounts": [
      47,
      29,
      11,
      0,
      16,
      0
    ],
    "observedSourceSha256": "bdfe6a89de6578fe2502015ba6b0a6b105d4f7684f2f0349a861c78c8903be94",
    "observedStreamSha256": "e50455fabe1f2bc6ea3c2746448914960104d716d2ce026b95a990fbe3d462f4",
    "outcome": "host_sendfile_offsets_oracle_pass",
    "ownedAnonymousSourceVerified": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48132667123",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceComparedBytes": 256,
    "sourceRevision": "d49c21f1cb054b1719e070cd83aeb094de1f3a27",
    "sourceUnchangedVerified": true,
    "stage": "complete",
    "streamComparedBytes": 103,
    "streamEofAfterShutdownVerified": true,
    "timingPerformanceVerified": false,
    "zeroAtFileEofChecks": 2,
    "zeroCopyPerformanceVerified": false
  },
  "artifact": {
    "id": 16199378272,
    "name": "black-host-sendfile-offsets-aggregate",
    "sizeBytes": 924,
    "digest": "sha256:22f57e663bcfa5c4f7291f33b89790ef2877724b58dc4cb48c83600990a82668",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "9405118129abe7045028a5ddfbb309917a186d3d",
    "workflow": "3b1f0deb56ce1fe93c56fd511bfbe92d8f336a0f"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact sendfile offset observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_sendfile_offsets_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostSendfileOffsetsExecuted===false&&s.fixtureAssertions===8,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","anonymousLocalStreamVerified","explicitPreservedAndImplicitAdvancedVerified","explicitShortTailAndZeroVerified","hostSendfileOffsetsVerified","implicitShortTailAndZeroVerified","nonRoot","ownedAnonymousSourceVerified","sourceUnchangedVerified","streamEofAfterShutdownVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidSendfileExecuted","cleanupError","concurrentTransfersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified","zeroCopyPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.streamComparedBytes===103&&a.sourceComparedBytes===256&&a.emptyLiveStreamChecks===2&&a.zeroAtFileEofChecks===2,"byte and EOF accounting");
 req(equal(a.observedFileOffsets,[13,42,42,42,256,256])&&equal(a.observedSendCounts,[47,29,11,0,16,0])&&a.observedSendCounts.reduce((x,y)=>x+y,0)===a.streamComparedBytes,"exact trace");
 req(a.streamComparedBytes===s.expectedStreamComparedBytes&&a.sourceComparedBytes===s.expectedSourceComparedBytes&&equal(a.observedFileOffsets,s.expectedFileOffsets)&&equal(a.observedSendCounts,s.expectedSendCounts),"oracle counts");
 req(a.observedStreamSha256===a.expectedStreamSha256&&a.expectedStreamSha256===s.expectedStreamSha256&&a.observedSourceSha256===a.expectedSourceSha256&&a.expectedSourceSha256===s.expectedSourceSha256,"digests");
 req(r.priorArchiveVerification.negativeControlsRejected===79&&r.priorArchiveVerification.childExitStatus===23&&r.priorArchiveVerification.androidProcessLifecycleExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_sendfile_offsets/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-sendfile-offsets.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===96,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,streamComparedBytes:103,sourceComparedBytes:256,hostSendfileOffsetsVerified:true,androidSendfileExecuted:false}));
