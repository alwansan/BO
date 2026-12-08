import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48126702121.json"));
const expected={
  "run": 48126702121,
  "job": 147691530499,
  "sourceRevision": "e1b0ee5b93fa3dde1e21f535b27a79fc23f7c08c",
  "workflowConclusion": "success",
  "regressionRun": 48126701757,
  "regressionJob": 147691530527,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48120796500,
    "archiveOnly": true,
    "negativeControlsRejected": 79,
    "parentComparedBytes": 768,
    "childComparedBytesConfirmed": 512,
    "totalComparedBytes": 1280,
    "hostCrossProcessMappingVerified": true,
    "androidMappingExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 151,
    "expectedPayloadSha256": "127bd325b7392721c395da8390a244de06577ce0256e795420725cd9cd616d4e",
    "expectedPollMasks": [
      0,
      1,
      1,
      0,
      1,
      17,
      16,
      16
    ],
    "expectedReadCounts": [
      29,
      91,
      31,
      0,
      0
    ],
    "expectedWriteCounts": [
      43,
      77,
      31
    ],
    "fixtureAssertions": 8,
    "hostPipeWriterLifetimeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPipeExecuted": false,
    "atomicMultiwriterOrderingVerified": false,
    "bufferedDataAndHangupVerified": true,
    "cleanupError": false,
    "comparedBytes": 151,
    "concurrentWritersTested": false,
    "drainedEofVerified": true,
    "duplicateKeptPipeLiveVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_anonymous_pipe_writer_lifetime",
    "expectedPayloadSha256": "127bd325b7392721c395da8390a244de06577ce0256e795420725cd9cd616d4e",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPipeWriterLifetimeVerified": true,
    "lastWriterClosed": true,
    "liveWriterEagainChecks": 2,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "nonblockingCloexecVerified": true,
    "observedPayloadSha256": "127bd325b7392721c395da8390a244de06577ce0256e795420725cd9cd616d4e",
    "observedPollMasks": [
      0,
      1,
      1,
      0,
      1,
      17,
      16,
      16
    ],
    "observedReadCounts": [
      29,
      91,
      31,
      0,
      0
    ],
    "observedWriteCounts": [
      43,
      77,
      31
    ],
    "originalWriterClosed": true,
    "outcome": "host_pipe_writer_lifetime_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollRegistrationRetired": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48126702121",
    "samePipeIdentityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "smallWritesWithinPipeBuf": true,
    "sourceRevision": "e1b0ee5b93fa3dde1e21f535b27a79fc23f7c08c",
    "stage": "complete",
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16198250850,
    "name": "black-host-pipe-writer-lifetime-aggregate",
    "sizeBytes": 884,
    "digest": "sha256:b48a38442717613f548e63d9b1edda5c0bd22e1ba5ff6d6c5d13f0c1aad116f8",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "90a29d7ee8c490162f7d60802bb8e78c28486558",
    "workflow": "800d32eb60002337a67210af7a18a9b524f441d0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact pipe lifetime observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pipe_writer_lifetime_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPipeWriterLifetimeExecuted===false&&s.fixtureAssertions===8,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","bufferedDataAndHangupVerified","drainedEofVerified","duplicateKeptPipeLiveVerified","hostPipeWriterLifetimeVerified","lastWriterClosed","nonRoot","nonblockingCloexecVerified","originalWriterClosed","pollRegistrationRetired","samePipeIdentityVerified","smallWritesWithinPipeBuf"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPipeExecuted","atomicMultiwriterOrderingVerified","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===151&&a.liveWriterEagainChecks===2&&a.comparedBytes===s.expectedComparedBytes,"counts");
 req(equal(a.observedPollMasks,[0,1,1,0,1,17,16,16])&&equal(a.observedWriteCounts,[43,77,31])&&equal(a.observedReadCounts,[29,91,31,0,0]),"exact trace");
 req(a.observedWriteCounts.reduce((x,y)=>x+y,0)===a.comparedBytes&&a.observedReadCounts.reduce((x,y)=>x+y,0)===a.comparedBytes,"byte accounting");
 req(equal(a.observedPollMasks,s.expectedPollMasks)&&equal(a.observedWriteCounts,s.expectedWriteCounts)&&equal(a.observedReadCounts,s.expectedReadCounts)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle agreement");
 req(r.priorArchiveVerification.negativeControlsRejected===79&&r.priorArchiveVerification.totalComparedBytes===1280&&r.priorArchiveVerification.androidMappingExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pipe_writer_lifetime/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pipe-writer-lifetime.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===101,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:151,liveWriterEagainChecks:2,hostPipeWriterLifetimeVerified:true,androidPipeExecuted:false}));
