import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48102233474.json"));
const expected={
  "run": 48102233474,
  "job": 147604356980,
  "sourceRevision": "f8c88b5a02d29038c87a507a61f86a764bfbde9e",
  "workflowConclusion": "success",
  "regressionRun": 48102233191,
  "regressionConclusion": "success",
  "selfTest": {
    "expectedChildComparedBytes": 17,
    "expectedParentComparedBytes": 166,
    "expectedPayloadSha256": "88e785f8ea2039c6d181b4f501ac3f4458b904dea280fe66f2d590d7c098db25",
    "expectedTotalComparedBytes": 183,
    "fixtureAssertions": 6,
    "hostCrossProcessExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidIpcExecuted": false,
    "childComparedBytesConfirmed": 17,
    "childExitCode": 0,
    "cleanupError": false,
    "crossProcessSharedOffsetsVerified": true,
    "distinctProcessObserved": true,
    "emulatorExecuted": false,
    "eofAfterChildExit": true,
    "evidenceKind": "host_linux_exec_child_scm_rights_lifetime",
    "execChildStarted": true,
    "externalNetworkUsed": false,
    "forcedChildCleanupUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostCrossProcessDescriptorLifetimeVerified": true,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPayloadSha256": "88e785f8ea2039c6d181b4f501ac3f4458b904dea280fe66f2d590d7c098db25",
    "outcome": "host_cross_process_lifetime_oracle_pass",
    "ownedChildReaped": true,
    "packageInstallAttempted": false,
    "parentComparedBytes": 166,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "preadPreservedOffset": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawProcessIdentifiersRetained": false,
    "receivedCloexecVerified": true,
    "receivedDescriptorCount": 1,
    "receivedInitialOffsetVerified": true,
    "receiverLifetimeAfterChildExitVerified": true,
    "run": "48102233474",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "f8c88b5a02d29038c87a507a61f86a764bfbde9e",
    "stage": "complete",
    "tagBytesMatched": 3,
    "totalComparedBytes": 183,
    "workerClosedOriginalBeforeExit": true,
    "workerReadConfirmationObserved": true
  },
  "artifact": {
    "id": 16187455310,
    "name": "black-host-cross-process-fd-aggregate",
    "sizeBytes": 847,
    "digest": "sha256:98e66cb187fb45a5eb6f7350389711e3ef6cf80e3431a22dcf5a40728763910c",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "bf746e6f4c3e1b356f04c9925ff7e4fac29ebbfa",
    "workflow": "4a4f2c920cbdcaf870de9e4d973b12afc94dfda5"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact bounded cross-process observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_cross_process_lifetime_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostCrossProcessExecuted===false&&s.fixtureAssertions===6&&s.expectedTotalComparedBytes===183&&s.expectedParentComparedBytes===166&&s.expectedChildComparedBytes===17,"synthetic oracle");
 for(const k of ["allOwnedObjectsRetired","crossProcessSharedOffsetsVerified","distinctProcessObserved","eofAfterChildExit","execChildStarted","hostCrossProcessDescriptorLifetimeVerified","ownedChildReaped","preadPreservedOffset","receivedCloexecVerified","receivedInitialOffsetVerified","receiverLifetimeAfterChildExitVerified","workerClosedOriginalBeforeExit","workerReadConfirmationObserved"])req(a[k]===true,"measured "+k);
 for(const k of ["androidIpcExecuted","cleanupError","emulatorExecuted","externalNetworkUsed","forcedChildCleanupUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","rawProcessIdentifiersRetained","sdkProvisionAttempted","sharedGameplayVerified"])req(a[k]===false,"no promotion "+k);
 req(a.parentComparedBytes===166&&a.childComparedBytesConfirmed===17&&a.totalComparedBytes===183&&a.receivedDescriptorCount===1&&a.tagBytesMatched===3&&a.childExitCode===0,"measured counts");
 req(a.observedPayloadSha256===s.expectedPayloadSha256,"exact payload digest");
}
verify(record);
const bytes=read("./host_cross_process_fd/probe.py");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.python,"source pin");
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,totalComparedBytes:183,hostCrossProcessVerified:true,androidIpcExecuted:false}));
