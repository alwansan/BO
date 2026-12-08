import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48144522068.json"));
const expected={
  "run": 48144522068,
  "job": 147754782248,
  "sourceRevision": "a17be36c3e9f75abd8ff795affd54693485b31af",
  "workflowConclusion": "success",
  "regressionRun": 48144521440,
  "regressionJob": 147754779772,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48142506048,
    "archiveOnly": true,
    "negativeControlsRejected": 126,
    "sentSignals": 7,
    "signalRecords": 5,
    "realtimeRecords": 3,
    "hostSignalfdQueueVerified": true,
    "androidSignalfdExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 120,
    "expectedCredentialRecords": 4,
    "expectedEmptyChecks": 4,
    "expectedPayloadSha256": "64e346d975cf139a6d7cb434125a2df0bef2bb91af79a4eb478d56cabb1452d5",
    "expectedPollMasks": [
      0,
      1,
      0,
      1,
      1,
      0,
      1,
      0
    ],
    "expectedReadCounts": [
      19,
      31,
      47,
      23
    ],
    "expectedRoles": [
      "parent",
      "child",
      "child",
      "parent"
    ],
    "fixtureAssertions": 14,
    "hostMessageCredentialsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMessageCredentialsExecuted": false,
    "anonymousDatagramPairVerified": true,
    "childExitStatus": 0,
    "childMessageAttributionVerified": true,
    "cleanupError": false,
    "comparedBytes": 120,
    "concurrentSendersTested": false,
    "credentialRecords": 4,
    "credentialSpoofingTested": false,
    "distinctExecChildVerified": true,
    "emptyChecks": 4,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_datagram_message_credentials",
    "expectedPayloadSha256": "64e346d975cf139a6d7cb434125a2df0bef2bb91af79a4eb478d56cabb1452d5",
    "explicitCredentialsSupplied": false,
    "externalNetworkUsed": false,
    "failureCleanupUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMessageCredentialsVerified": true,
    "identityChanged": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPayloadSha256": "64e346d975cf139a6d7cb434125a2df0bef2bb91af79a4eb478d56cabb1452d5",
    "observedPollMasks": [
      0,
      1,
      0,
      1,
      1,
      0,
      1,
      0
    ],
    "observedReadCounts": [
      19,
      31,
      47,
      23
    ],
    "observedRoles": [
      "parent",
      "child",
      "child",
      "parent"
    ],
    "outcome": "host_message_credentials_oracle_pass",
    "ownedChildReapedVerified": true,
    "packageInstallAttempted": false,
    "parentMessageAttributionVerified": true,
    "passcredEnabledVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollRegistrationRetired": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawGroupIdsRetained": false,
    "rawPayloadRetained": false,
    "rawProcessIdsRetained": false,
    "rawUserIdsRetained": false,
    "run": "48144522068",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedSendingEndpointAttributionVerified": true,
    "sourceRevision": "a17be36c3e9f75abd8ff795affd54693485b31af",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unownedProcessAccessed": false
  },
  "artifact": {
    "id": 16205938288,
    "name": "black-host-message-credentials-aggregate",
    "sizeBytes": 929,
    "digest": "sha256:3f7989c8196ca302f24672428d364d8e27577c4a106f9d13ee4fb5b8e0d98e67",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "07d41efd0ef25789c35f4ee3940f452f12461913",
    "workflow": "4ed975d9e871e6a28cba59bcc2c7750faf6e1745"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact message credentials observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_message_credentials_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMessageCredentialsExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","anonymousDatagramPairVerified","childMessageAttributionVerified","distinctExecChildVerified","hostMessageCredentialsVerified","nonRoot","ownedChildReapedVerified","parentMessageAttributionVerified","passcredEnabledVerified","pollRegistrationRetired","sharedSendingEndpointAttributionVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidMessageCredentialsExecuted","cleanupError","concurrentSendersTested","credentialSpoofingTested","emulatorExecuted","explicitCredentialsSupplied","externalNetworkUsed","failureCleanupUsed","guestBootObserved","historicalRootCauseVerified","identityChanged","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawGroupIdsRetained","rawPayloadRetained","rawProcessIdsRetained","rawUserIdsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified","unownedProcessAccessed"])req(a[k]===false,"no promotion "+k);
 req(a.childExitStatus===0&&a.comparedBytes===120&&a.credentialRecords===4&&a.emptyChecks===4,"counts");
 req(equal(a.observedRoles,["parent","child","child","parent"])&&equal(a.observedReadCounts,[19,31,47,23])&&equal(a.observedPollMasks,[0,1,0,1,1,0,1,0]),"trace");
 req(a.observedRoles.length===a.credentialRecords&&a.observedReadCounts.reduce((x,y)=>x+y,0)===a.comparedBytes,"accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.credentialRecords===s.expectedCredentialRecords&&a.emptyChecks===s.expectedEmptyChecks&&equal(a.observedRoles,s.expectedRoles)&&equal(a.observedReadCounts,s.expectedReadCounts)&&equal(a.observedPollMasks,s.expectedPollMasks)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===126&&r.priorArchiveVerification.sentSignals===7&&r.priorArchiveVerification.signalRecords===5&&r.priorArchiveVerification.realtimeRecords===3&&r.priorArchiveVerification.androidSignalfdExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_message_credentials/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-message-credentials.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===111,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:120,credentialRecords:4,hostMessageCredentialsVerified:true,androidMessageCredentialsExecuted:false}));
