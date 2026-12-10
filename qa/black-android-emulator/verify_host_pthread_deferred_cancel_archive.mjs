import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48475959145.json"));
const expected={
  "run": 48475959145,
  "job": 148911468551,
  "sourceRevision": "a8aa3c35f126c5ce87cea6d9c943fe689fa09972",
  "workflowConclusion": "success",
  "regressionRun": 48475959072,
  "regressionJob": 148911468664,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48474681001,
    "archiveOnly": true,
    "negativeControlsRejected": 105,
    "defaultSets": 4,
    "workerReads": 6,
    "hostPthreadDefaultAttrsVerified": true,
    "androidPthreadDefaultAttrsExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadDeferredCancelExecuted": false,
    "expectedRows": [
      [
        1,
        1,
        1,
        1,
        1,
        0,
        0,
        1
      ],
      [
        1,
        1,
        1,
        1,
        0,
        1,
        1,
        0
      ],
      [
        0,
        0,
        0,
        1,
        0,
        1,
        1,
        0
      ]
    ],
    "expectedCreates": 3,
    "expectedJoins": 3,
    "expectedCancelRequests": 2,
    "expectedCanceledJoins": 2,
    "expectedNormalJoins": 1,
    "expectedStateSets": 5,
    "expectedTypeSets": 3,
    "expectedOldChecks": 8,
    "expectedDisabledTestReturns": 2,
    "expectedEnabledTestEntries": 3,
    "expectedEnabledTestReturns": 1,
    "expectedCleanupCalls": 2,
    "expectedCleanupIdentityChecks": 2,
    "expectedWorkerIdentityChecks": 3,
    "expectedBarrierWaits": 12,
    "expectedSerialReturns": 6,
    "expectedBarrierDestroys": 3
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_deferred_cancel",
    "run": "48475959145",
    "sourceRevision": "a8aa3c35f126c5ce87cea6d9c943fe689fa09972",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedRows": [
      [
        1,
        1,
        1,
        1,
        1,
        0,
        0,
        1
      ],
      [
        1,
        1,
        1,
        1,
        0,
        1,
        1,
        0
      ],
      [
        0,
        0,
        0,
        1,
        0,
        1,
        1,
        0
      ]
    ],
    "creates": 3,
    "joins": 3,
    "cancelRequests": 2,
    "canceledJoins": 2,
    "normalJoins": 1,
    "stateSets": 5,
    "typeSets": 3,
    "oldChecks": 8,
    "disabledTestReturns": 2,
    "enabledTestEntries": 3,
    "enabledTestReturns": 1,
    "cleanupCalls": 2,
    "cleanupIdentityChecks": 2,
    "workerIdentityChecks": 3,
    "barrierWaits": 12,
    "serialReturns": 6,
    "barrierDestroys": 3,
    "hostPthreadDeferredCancelVerified": true,
    "noRequestControlVerified": true,
    "disabledPendingTestReturnVerified": true,
    "deferredExplicitTestVerified": true,
    "canceledJoinStatusVerified": true,
    "cleanupIdentityVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadDeferredCancelExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "asynchronousCancellationTested": false,
    "externalThreadsTargeted": false,
    "concurrentCancellationRequestsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_deferred_cancel_oracle_pass"
  },
  "artifact": {
    "id": 16367809251,
    "name": "black-host-pthread-deferred-cancel-aggregate",
    "sizeBytes": 842,
    "digest": "sha256:9418386a95bed6ea7dccc62017c5befa5950aa556a52c4ce894840fca37d429d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "1604082d0d2ba11451101e182016ad51c016bf2b",
    "workflow": "0ca53a5fbb885084cda8af3a865e623f691481df"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread deferred cancellation archive");
 const a=r.aggregate,s=r.selfTest;
 const plans=[{requested:0,disabled:1},{requested:1,disabled:1},{requested:1,disabled:0}];
 const rows=plans.map(({requested:q,disabled:d})=>[d,d,d,1,1-q,q,q,1-q]);
 req(eq(a.observedRows,rows)&&eq(s.expectedRows,rows),"independent cancellation transition model");
 const g=plans.length,sum=k=>rows.reduce((x,row)=>x+row[k],0),requests=plans.reduce((x,v)=>x+v.requested,0),sets=g+sum(0);
 const c={Creates:g,Joins:g,CancelRequests:requests,CanceledJoins:requests,NormalJoins:g-requests,StateSets:sets,TypeSets:g,OldChecks:sets+g,DisabledTestReturns:sum(1),EnabledTestEntries:sum(3),EnabledTestReturns:sum(4),CleanupCalls:sum(5),CleanupIdentityChecks:sum(5),WorkerIdentityChecks:g,BarrierWaits:4*g,SerialReturns:2*g,BarrierDestroys:g};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_deferred_cancel_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadDeferredCancelExecuted,"scope");
 for(const k of ["hostPthreadDeferredCancelVerified","noRequestControlVerified","disabledPendingTestReturnVerified","deferredExplicitTestVerified","canceledJoinStatusVerified","cleanupIdentityVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadDeferredCancelExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","asynchronousCancellationTested","externalThreadsTargeted","concurrentCancellationRequestsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pthread_deferred_cancel/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-deferred-cancel.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===142,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,canceledJoins:record.aggregate.canceledJoins,normalJoins:record.aggregate.normalJoins,hostPthreadDeferredCancelVerified:true,androidPthreadDeferredCancelExecuted:false}));
