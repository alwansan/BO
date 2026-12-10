import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48477283913.json"));
const expected={
  "run": 48477283913,
  "job": 148915859283,
  "sourceRevision": "cadae9b929de4d6a24aa104900a47b12fbf26edc",
  "workflowConclusion": "success",
  "regressionRun": 48477284041,
  "regressionJob": 148915860217,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48475959145,
    "archiveOnly": true,
    "negativeControlsRejected": 142,
    "canceledJoins": 2,
    "normalJoins": 1,
    "hostPthreadDeferredCancelVerified": true,
    "androidPthreadDeferredCancelExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostProcessSharedCondExecuted": false,
    "expectedHashRows": [
      [
        1708433797,
        3111169477,
        4034707493
      ],
      [
        1708433797,
        3111169477,
        4034707493
      ]
    ],
    "expectedByteRows": [
      [
        64,
        64,
        64
      ],
      [
        64,
        64,
        64
      ]
    ],
    "expectedForks": 2,
    "expectedReaps": 2,
    "expectedPublications": 3,
    "expectedBroadcasts": 3,
    "expectedReadySignals": 6,
    "expectedAckSignals": 6,
    "expectedReadyChecks": 6,
    "expectedAckChecks": 6,
    "expectedComparedBytes": 384,
    "expectedPublishedBytes": 192,
    "expectedWorkerIdentityChecks": 2,
    "expectedMinWaitsPerChild": 3,
    "expectedSharedAttrChecks": 2,
    "expectedAttrDestroys": 2,
    "expectedCondDestroys": 2,
    "expectedMutexDestroys": 1,
    "expectedUnmaps": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_process_shared_cond",
    "run": "48477283913",
    "sourceRevision": "cadae9b929de4d6a24aa104900a47b12fbf26edc",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedHashRows": [
      [
        1708433797,
        3111169477,
        4034707493
      ],
      [
        1708433797,
        3111169477,
        4034707493
      ]
    ],
    "observedByteRows": [
      [
        64,
        64,
        64
      ],
      [
        64,
        64,
        64
      ]
    ],
    "childWaits": [
      3,
      3
    ],
    "childWakes": [
      3,
      3
    ],
    "parentWaits": 5,
    "parentWakes": 5,
    "forks": 2,
    "reaps": 2,
    "publications": 3,
    "broadcasts": 3,
    "readySignals": 6,
    "ackSignals": 6,
    "readyChecks": 6,
    "ackChecks": 6,
    "comparedBytes": 384,
    "publishedBytes": 192,
    "workerIdentityChecks": 2,
    "sharedAttrChecks": 2,
    "attrDestroys": 2,
    "condDestroys": 2,
    "mutexDestroys": 1,
    "unmaps": 1,
    "hostProcessSharedCondVerified": true,
    "sharedAttributeReadbackVerified": true,
    "predicateGatedBroadcastVerified": true,
    "twoChildPayloadViewsVerified": true,
    "acknowledgedGenerationsVerified": true,
    "childProcessIdentityVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidProcessSharedCondExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "wakeOrderVerified": false,
    "spuriousWakeRequired": false,
    "timeoutBehaviorTested": false,
    "robustMutexTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawProcessIdsRetained": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_process_shared_cond_oracle_pass"
  },
  "artifact": {
    "id": 16368128530,
    "name": "black-host-process-shared-cond-aggregate",
    "sizeBytes": 900,
    "digest": "sha256:9df00b07d141ff300d3027dcd789ae4cfe0ce57c211e50ccfef874a6bd56debe",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "c30b26620417ac3b11cbf58f7b32cb2bed44f6a7",
    "workflow": "a701b17d874bdd5093963c09676f32f860d02be8"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native process-shared cond archive");
 const a=r.aggregate,s=r.selfTest,children=2,generations=3,bytes=64;
 const hashes=Array.from({length:generations},(_,j)=>{
  let h=2166136261;
  for(let i=0;i<bytes;i++)h=Math.imul(h^(((j+1)*37+i*11+Math.floor(i/4)*3)&255),16777619)>>>0;
  return h;
 });
 const hashRows=Array.from({length:children},()=>hashes.slice()),byteRows=Array.from({length:children},()=>Array(generations).fill(bytes));
 req(eq(a.observedHashRows,hashRows)&&eq(s.expectedHashRows,hashRows)&&eq(a.observedByteRows,byteRows)&&eq(s.expectedByteRows,byteRows),"independent byte and hash model");
 const views=children*generations;
 const c={Forks:children,Reaps:children,Publications:generations,Broadcasts:generations,ReadySignals:views,AckSignals:views,ReadyChecks:views,AckChecks:views,ComparedBytes:views*bytes,PublishedBytes:generations*bytes,WorkerIdentityChecks:children,SharedAttrChecks:2,AttrDestroys:2,CondDestroys:2,MutexDestroys:1,Unmaps:1};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(s.expectedMinWaitsPerChild===generations&&a.childWaits.length===children&&a.childWaits.every(x=>Number.isSafeInteger(x)&&x>=generations)&&eq(a.childWaits,a.childWakes)&&Number.isSafeInteger(a.parentWaits)&&a.parentWaits>=0&&a.parentWaits===a.parentWakes,"observed wait and wake accounting");
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_process_shared_cond_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostProcessSharedCondExecuted,"scope");
 for(const k of ["hostProcessSharedCondVerified","sharedAttributeReadbackVerified","predicateGatedBroadcastVerified","twoChildPayloadViewsVerified","acknowledgedGenerationsVerified","childProcessIdentityVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidProcessSharedCondExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","wakeOrderVerified","spuriousWakeRequired","timeoutBehaviorTested","robustMutexTested","deniedOperationsTested","timingPerformanceVerified","rawProcessIdsRetained","rawAddressesRetained","rawPayloadRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_process_shared_cond/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-process-shared-cond.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===125,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,publications:record.aggregate.publications,comparedBytes:record.aggregate.comparedBytes,hostProcessSharedCondVerified:true,androidProcessSharedCondExecuted:false}));
