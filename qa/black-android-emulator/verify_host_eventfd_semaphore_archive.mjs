import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48114874271.json"));
const expected={
  "run": 48114874271,
  "job": 147649455072,
  "sourceRevision": "b38927f134e16c39f48081156d781dbea32f0c0d",
  "workflowConclusion": "success",
  "regressionRun": 48114873792,
  "regressionJob": 147649454614,
  "regressionConclusion": "failure",
  "priorArchiveVerification": {
    "run": 48110513644,
    "archiveOnly": true,
    "negativeControlsRejected": 118,
    "fixtureCount": 9,
    "newSerializedDiagnosticReports": 6,
    "syntheticAdmissionCount": 2,
    "runtimeCandidateApplied": false,
    "androidAcceptance": false
  },
  "selfTest": {
    "expectedConsumedUnits": {
      "C": 9,
      "S": 9
    },
    "expectedReadCounts": {
      "C": 3,
      "S": 9
    },
    "expectedTraceLength": 29,
    "expectedTraceSha256": "bbc3e849ca3b972c4c7ff8d09b2a9645e06122416e21d3e9cb9527058301f579",
    "hostEventfdExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidLooperExecuted": false,
    "cleanupError": false,
    "concurrentWaitersTested": false,
    "consumedUnits": {
      "C": 9,
      "S": 9
    },
    "descriptorFlagsVerified": true,
    "drainedEagainObservations": 4,
    "emptyReadySets": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_eventfd_semaphore_counter_differential",
    "externalNetworkUsed": false,
    "finalUnregisteredPollEmpty": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostEventfdSemaphoreVerified": true,
    "hostMachine": "x86_64",
    "independentReadinessVerified": true,
    "initialUnits": {
      "C": 3,
      "S": 3
    },
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedTraceLength": 29,
    "observedTraceSha256": "bbc3e849ca3b972c4c7ff8d09b2a9645e06122416e21d3e9cb9527058301f579",
    "ordinaryAggregateReadsVerified": true,
    "outcome": "host_eventfd_semaphore_oracle_pass",
    "ownedEventfds": 2,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "readValues": {
      "C": [
        3,
        2,
        4
      ],
      "S": [
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1
      ]
    },
    "readySetObservations": 9,
    "reusedAfterDrainVerified": true,
    "run": "48114874271",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "semaphoreUnitReadsVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "b38927f134e16c39f48081156d781dbea32f0c0d",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "writeCounts": {
      "C": 2,
      "S": 2
    },
    "writtenUnits": {
      "C": 6,
      "S": 6
    }
  },
  "artifact": {
    "id": 16193036592,
    "name": "black-host-eventfd-semaphore-aggregate",
    "sizeBytes": 889,
    "digest": "sha256:790b111c743c41572ea9151f705a4b50c6353f6460baef151cb79c26732dc8ec",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "5a166cdbd9e08d7d2dbdd6b177bbb67eb58c5d47",
    "workflow": "2d2b9bcfdca049bfc35f55ec958e8e2005db0908"
  },
  "regressionFailure": {
    "step": 108,
    "stepName": "Verify host epoll one-shot readiness archive only",
    "errorCode": "ENOENT",
    "errno": -2,
    "syscall": "open",
    "missingRepoRelativePath": ".github/workflows/black-qa-emulator-host-epoll-oneshot.yml",
    "verifierLine": 113,
    "verifierColumn": 10,
    "processExitCode": 1,
    "workflowBlobAtCommit": "c21f2f74a26f67c5fdc42578ea89a742b9c2a8dd",
    "failedVerifierBlob": "efc523c11f0f2830d649bfa80fed8de56f860210",
    "checkoutSparsePath": "qa/black-android-emulator",
    "functionalProbeRepeated": false,
    "epollArchiveMutationLoopReached": false
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact bounded semaphore observation and failed regression");
 const a=r.aggregate,s=r.selfTest,f=r.regressionFailure;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="failure"&&a.stage==="complete"&&a.outcome==="host_eventfd_semaphore_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope and failed regression");
 req(s.oracleSelfTestPassed===true&&s.hostEventfdExecuted===false&&s.expectedTraceLength===29,"synthetic oracle");
 for(const k of ["allOwnedObjectsRetired","descriptorFlagsVerified","finalUnregisteredPollEmpty","hostEventfdSemaphoreVerified","independentReadinessVerified","ordinaryAggregateReadsVerified","reusedAfterDrainVerified","semaphoreUnitReadsVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidLooperExecuted","cleanupError","concurrentWaitersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.readySetObservations===9&&a.emptyReadySets===2&&a.drainedEagainObservations===4&&a.ownedEventfds===2&&a.observedTraceLength===29,"measured counts");
 req(JSON.stringify(a.readValues.C)===JSON.stringify([3,2,4])&&JSON.stringify(a.readValues.S)===JSON.stringify(Array(9).fill(1)),"read values");
 for(const k of ["S","C"])req(a.initialUnits[k]===3&&a.writtenUnits[k]===6&&a.writeCounts[k]===2&&a.consumedUnits[k]===9,"counter arithmetic");
 req(a.observedTraceSha256===s.expectedTraceSha256&&r.priorArchiveVerification.negativeControlsRejected===118,"trace and prior archive");
 req(f.step===108&&f.errorCode==="ENOENT"&&f.errno===-2&&f.syscall==="open"&&f.processExitCode===1&&!f.epollArchiveMutationLoopReached&&!f.functionalProbeRepeated,"failed regression retained");
}
verify(record);
const b=read("./host_eventfd_semaphore/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-eventfd-semaphore.yml",record.sourceBlobs.workflow);
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-epoll-oneshot.yml",record.regressionFailure.workflowBlobAtCommit);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
let treePinNegatives=0;
for(const [path,sha] of [[".github/workflows/black-qa-emulator-host-eventfd-semaphore.yml","0000000000000000000000000000000000000000"],[".github/workflows/black-qa-emulator-absent-fixture.yml",record.sourceBlobs.workflow]]){
 let rejected=false;try{verifyWorkflowTreePin(path,sha);}catch{rejected=true;}req(rejected,"tree pin negative");treePinNegatives++;
}
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,treePinNegativeControlsRejected:treePinNegatives,observedTraceLength:29,semaphoreReads:9,ordinaryReads:3,hostEventfdSemaphoreVerified:true,priorRegressionConclusion:"failure",androidLooperExecuted:false}));
