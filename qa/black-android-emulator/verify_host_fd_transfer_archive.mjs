import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48100139710.json"));
const expected={
  "run": 48100139710,
  "job": 147596932859,
  "sourceRevision": "155a658505fc5a7a87d444e3a29f63a824561ca5",
  "workflowConclusion": "success",
  "regressionRun": 48100139439,
  "regressionConclusion": "success",
  "selfTest": {
    "expectedComparedBytes": 344,
    "expectedPayloadHashes": [
      "ad79e43be26abde7fedfa280399bbf96031d30d39b49f9426a4959a275d2a302",
      "02a6d4766ae3896f9234f426b9ec1626c4892c1607362341be3893ce560feacf"
    ],
    "fixtureAssertions": 8,
    "hostIpcExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidIpcExecuted": false,
    "anonymousSocketPairVerified": true,
    "cleanupError": false,
    "comparedBytes": 344,
    "controlMessagesReceived": 1,
    "controlMessagesSent": 1,
    "crossProcessTransferTested": false,
    "distinctFileOffsetsIsolated": true,
    "emulatorExecuted": false,
    "eofObservations": 2,
    "evidenceKind": "host_linux_anonymous_scm_rights_transfer",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDescriptorTransferVerified": true,
    "hostMachine": "x86_64",
    "initialOffsetsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPayloadHashes": [
      "ad79e43be26abde7fedfa280399bbf96031d30d39b49f9426a4959a275d2a302",
      "02a6d4766ae3896f9234f426b9ec1626c4892c1607362341be3893ce560feacf"
    ],
    "orderedFileIdentitiesVerified": true,
    "originalDescriptorsAndSenderClosed": true,
    "outcome": "host_scm_rights_oracle_pass",
    "ownedAnonymousFiles": 2,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "receivedCloexecVerified": true,
    "receivedDescriptorCount": 2,
    "receiverLifetimeVerified": true,
    "run": "48100139710",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedOpenFileOffsetsVerified": true,
    "sourceRevision": "155a658505fc5a7a87d444e3a29f63a824561ca5",
    "stage": "complete",
    "tagBytesMatched": 3
  },
  "artifact": {
    "id": 16184053705,
    "name": "black-host-fd-transfer-aggregate",
    "sizeBytes": 864,
    "digest": "sha256:4af46b4312c794c2a48c8909671afc0480720817d000b5785fe9c1e6ea3af79f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "e0689772ba3fc7ffd820d5fcb01732bd330c405a",
    "workflow": "3b095b01887d4301ccc6279991b45b431c8bc1cb"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact bounded same-process observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_scm_rights_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostIpcExecuted===false&&s.fixtureAssertions===8&&s.expectedComparedBytes===344,"synthetic oracle");
 for(const k of ["allOwnedObjectsRetired","anonymousSocketPairVerified","distinctFileOffsetsIsolated","hostDescriptorTransferVerified","initialOffsetsVerified","orderedFileIdentitiesVerified","originalDescriptorsAndSenderClosed","receivedCloexecVerified","receiverLifetimeVerified","sharedOpenFileOffsetsVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidIpcExecuted","cleanupError","crossProcessTransferTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===344&&a.controlMessagesReceived===1&&a.controlMessagesSent===1&&a.eofObservations===2&&a.ownedAnonymousFiles===2&&a.receivedDescriptorCount===2&&a.tagBytesMatched===3,"measured counts");
 req(JSON.stringify(a.observedPayloadHashes)===JSON.stringify(s.expectedPayloadHashes)&&s.expectedPayloadHashes.length===2,"exact payload digests");
}
verify(record);
const bytes=read("./host_fd_transfer/probe.py");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.python,"source pin");
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:344,hostSameProcessVerified:true,crossProcessTransferTested:false,androidIpcExecuted:false}));
