import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48128544119.json"));
const expected={
  "run": 48128544119,
  "job": 147698113948,
  "sourceRevision": "69a89cbc2ea78c63938324401e034e02aa3022f6",
  "workflowConclusion": "success",
  "regressionRun": 48128543982,
  "regressionJob": 147698113601,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48126702121,
    "archiveOnly": true,
    "negativeControlsRejected": 101,
    "comparedBytes": 151,
    "liveWriterEagainChecks": 2,
    "hostPipeWriterLifetimeVerified": true,
    "androidPipeExecuted": false
  },
  "selfTest": {
    "expectedExitStatus": 23,
    "expectedNoChildAfterReap": true,
    "expectedNonConsumingObservations": 2,
    "expectedPollMasks": [
      0,
      1
    ],
    "expectedWaitidCode": 1,
    "expectedWaitidSignal": 17,
    "fixtureAssertions": 8,
    "hostPidfdWaitidExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidProcessLifecycleExecuted": false,
    "childExitStatus": 23,
    "childReadyHandshakeVerified": true,
    "cleanupError": false,
    "distinctExecChildStarted": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_child_pidfd_waitid",
    "externalNetworkUsed": false,
    "failureCleanupUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPidfdWaitidVerified": true,
    "liveNoExitVerified": true,
    "nativeArm64Verified": false,
    "noChildAfterReapVerified": true,
    "nonConsumingExitObservationsVerified": true,
    "nonRoot": true,
    "observedPollMasks": [
      0,
      1
    ],
    "observedWaitidTuples": [
      [
        23,
        1,
        17
      ],
      [
        23,
        1,
        17
      ]
    ],
    "outcome": "host_pidfd_waitid_oracle_pass",
    "ownedChildReaped": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pidReuseStressTested": false,
    "pidfdCloexecVerified": true,
    "pidfdSignalDeliveryTested": false,
    "pollRegistrationRetired": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawProcessIdentifiersRetained": false,
    "run": "48128544119",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "69a89cbc2ea78c63938324401e034e02aa3022f6",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unownedProcessAccessed": false
  },
  "artifact": {
    "id": 16199161363,
    "name": "black-host-pidfd-waitid-aggregate",
    "sizeBytes": 783,
    "digest": "sha256:68e6641e0210e22d02fc339bd58cfa7863abbc5378c40486d16b9e556b357d15",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "298bd4ef36f4106e667dcbd3357213cdd08d921f",
    "workflow": "4c7476596d05f322acf63d5676111a74d8d25845"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact pidfd lifecycle observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pidfd_waitid_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPidfdWaitidExecuted===false&&s.fixtureAssertions===8,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","childReadyHandshakeVerified","distinctExecChildStarted","hostPidfdWaitidVerified","liveNoExitVerified","noChildAfterReapVerified","nonConsumingExitObservationsVerified","nonRoot","ownedChildReaped","pidfdCloexecVerified","pollRegistrationRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidProcessLifecycleExecuted","cleanupError","emulatorExecuted","externalNetworkUsed","failureCleanupUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","pidReuseStressTested","pidfdSignalDeliveryTested","privateAssetsUsed","rawDescriptorsRetained","rawProcessIdentifiersRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified","unownedProcessAccessed"])req(a[k]===false,"no promotion "+k);
 req(a.childExitStatus===23&&equal(a.observedPollMasks,[0,1])&&equal(a.observedWaitidTuples,[[23,1,17],[23,1,17]]),"exact trace");
 req(a.childExitStatus===s.expectedExitStatus&&equal(a.observedPollMasks,s.expectedPollMasks)&&a.observedWaitidTuples.length===s.expectedNonConsumingObservations&&a.observedWaitidTuples.every(t=>equal(t,[s.expectedExitStatus,s.expectedWaitidCode,s.expectedWaitidSignal]))&&a.noChildAfterReapVerified===s.expectedNoChildAfterReap,"oracle agreement");
 req(r.priorArchiveVerification.negativeControlsRejected===101&&r.priorArchiveVerification.comparedBytes===151&&r.priorArchiveVerification.androidPipeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pidfd_waitid/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pidfd-waitid.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===79,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,childExitStatus:23,nonConsumingObservations:2,hostPidfdWaitidVerified:true,androidProcessLifecycleExecuted:false}));
