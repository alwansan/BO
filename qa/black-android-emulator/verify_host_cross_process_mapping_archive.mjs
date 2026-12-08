import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48120796500.json"));
const expected={
  "run": 48120796500,
  "job": 147670504163,
  "sourceRevision": "6e568f5d8e5df759a4bf4f3becc94f645b6a085c",
  "workflowConclusion": "success",
  "regressionRun": 48120796332,
  "regressionJob": 147670503994,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48118736149,
    "archiveOnly": true,
    "negativeControlsRejected": 83,
    "payloadComparedBytes": 253,
    "untouchedBufferBytes": 31,
    "hostVectoredIoVerified": true,
    "androidFileIoExecuted": false
  },
  "selfTest": {
    "expectedChildComparedBytes": 512,
    "expectedFinalSha256": "a75c1a11a259980625017b3da54f5e036c8b7f68568f222ad60b16d9155ec748",
    "expectedIntermediateSha256": "748afa6d55b70e97391e29c230cef751d543231735a9d8acaa635cd35deed94a",
    "expectedParentComparedBytes": 768,
    "expectedTotalComparedBytes": 1280,
    "fixtureAssertions": 8,
    "hostCrossProcessMappingExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMappingExecuted": false,
    "childComparedBytesConfirmed": 512,
    "childExitCode": 0,
    "childFinalDigestConfirmed": true,
    "childInitialComparisonConfirmed": true,
    "childMappingClosedConfirmed": true,
    "childOriginalDescriptorClosedConfirmed": true,
    "childToParentVisibilityVerified": true,
    "cleanupError": false,
    "concurrentWritesTested": false,
    "distinctExecChildStarted": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_exec_child_shared_mapping_visibility",
    "expectedFinalSha256": "a75c1a11a259980625017b3da54f5e036c8b7f68568f222ad60b16d9155ec748",
    "externalNetworkUsed": false,
    "forcedChildCleanupUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostCrossProcessMappingVerified": true,
    "hostMachine": "x86_64",
    "internalMmapDescriptorAbsenceProven": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedFinalSha256": "a75c1a11a259980625017b3da54f5e036c8b7f68568f222ad60b16d9155ec748",
    "observedIntermediateSha256": "748afa6d55b70e97391e29c230cef751d543231735a9d8acaa635cd35deed94a",
    "outcome": "host_cross_process_mapping_oracle_pass",
    "ownedAnonymousFiles": 1,
    "ownedChildReaped": true,
    "packageInstallAttempted": false,
    "parentComparedBytes": 768,
    "parentOriginalDescriptorClosed": true,
    "parentToChildVisibilityConfirmed": true,
    "permissionsChanged": false,
    "persistenceAfterAllMappingsClosedVerified": false,
    "physicalPhonePairVerified": false,
    "postExitMappingVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawProcessIdentifiersRetained": false,
    "run": "48120796500",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "6e568f5d8e5df759a4bf4f3becc94f645b6a085c",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "totalComparedBytes": 1280
  },
  "artifact": {
    "id": 16195755711,
    "name": "black-host-cross-process-mapping-aggregate",
    "sizeBytes": 953,
    "digest": "sha256:49d3e5f550b4c5764bc0e08829e5ae20dbffd711f7b3e28fd4f10b65f3b7f185",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "d2d0c18bfc35c2aca6604f48bbd81b87e6b70c17",
    "workflow": "ce2b5a97e52c324722737054c08848390f8a4fd8"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact shared mapping observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_cross_process_mapping_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostCrossProcessMappingExecuted===false&&s.fixtureAssertions===8,"reference image self-test");
 for(const k of ["allOwnedObjectsRetired","childFinalDigestConfirmed","childInitialComparisonConfirmed","childMappingClosedConfirmed","childOriginalDescriptorClosedConfirmed","childToParentVisibilityVerified","distinctExecChildStarted","hostCrossProcessMappingVerified","nonRoot","ownedChildReaped","parentOriginalDescriptorClosed","parentToChildVisibilityConfirmed","postExitMappingVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidMappingExecuted","cleanupError","concurrentWritesTested","emulatorExecuted","externalNetworkUsed","forcedChildCleanupUsed","guestBootObserved","historicalRootCauseVerified","internalMmapDescriptorAbsenceProven","nativeArm64Verified","packageInstallAttempted","permissionsChanged","persistenceAfterAllMappingsClosedVerified","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","rawProcessIdentifiersRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.parentComparedBytes===768&&a.childComparedBytesConfirmed===512&&a.totalComparedBytes===1280&&a.parentComparedBytes+a.childComparedBytesConfirmed===a.totalComparedBytes&&a.childExitCode===0&&a.ownedAnonymousFiles===1,"counts and child retirement");
 req(a.parentComparedBytes===s.expectedParentComparedBytes&&a.childComparedBytesConfirmed===s.expectedChildComparedBytes&&a.totalComparedBytes===s.expectedTotalComparedBytes,"oracle counts");
 req(a.observedFinalSha256===a.expectedFinalSha256&&a.expectedFinalSha256===s.expectedFinalSha256&&a.observedIntermediateSha256===s.expectedIntermediateSha256&&a.observedIntermediateSha256!==a.observedFinalSha256,"reference hashes");
 req(r.priorArchiveVerification.negativeControlsRejected===83&&r.priorArchiveVerification.hostVectoredIoVerified===true&&r.priorArchiveVerification.androidFileIoExecuted===false,"prior archive scope");
}
verify(record);
const b=read("./host_cross_process_mapping/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-cross-process-mapping.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
req(negatives===79,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,parentComparedBytes:768,childComparedBytesConfirmed:512,totalComparedBytes:1280,hostCrossProcessMappingVerified:true,androidMappingExecuted:false}));
