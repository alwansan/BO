import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48472257916.json"));
const expected={
  "run": 48472257916,
  "job": 148899152673,
  "sourceRevision": "60f9120c6a58061f3aa4d25d2111954efc41fe8d",
  "workflowConclusion": "success",
  "regressionRun": 48472257586,
  "regressionJob": 148899152886,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48470902792,
    "archiveOnly": true,
    "negativeControlsRejected": 143,
    "handlerCalls": 6,
    "joins": 5,
    "hostPthreadCleanupVerified": true,
    "androidPthreadCleanupExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadNamesExecuted": false,
    "expectedMainRows": [
      [
        1,
        1,
        2,
        4,
        3
      ],
      [
        5,
        5,
        6,
        8,
        7
      ],
      [
        9,
        9,
        10,
        12,
        11
      ]
    ],
    "expectedWorkerRows": [
      [
        1,
        1,
        2,
        3,
        4
      ],
      [
        5,
        5,
        6,
        7,
        8
      ],
      [
        9,
        9,
        10,
        11,
        12
      ]
    ],
    "expectedUniqueNames": 12,
    "expectedMaxNameBytes": 12,
    "expectedCreates": 3,
    "expectedJoins": 3,
    "expectedNameSets": 13,
    "expectedMainReadbacks": 15,
    "expectedWorkerReadbacks": 15,
    "expectedRestoreReadbacks": 1,
    "expectedBarrierWaits": 24,
    "expectedSerialReturns": 12,
    "expectedBarrierDestroys": 3,
    "expectedIdentityChecks": 3
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_names",
    "run": "48472257916",
    "sourceRevision": "60f9120c6a58061f3aa4d25d2111954efc41fe8d",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedMainRows": [
      [
        1,
        1,
        2,
        4,
        3
      ],
      [
        5,
        5,
        6,
        8,
        7
      ],
      [
        9,
        9,
        10,
        12,
        11
      ]
    ],
    "observedWorkerRows": [
      [
        1,
        1,
        2,
        3,
        4
      ],
      [
        5,
        5,
        6,
        7,
        8
      ],
      [
        9,
        9,
        10,
        11,
        12
      ]
    ],
    "uniqueNames": 12,
    "maxNameBytes": 12,
    "creates": 3,
    "joins": 3,
    "nameSets": 13,
    "mainReadbacks": 15,
    "workerReadbacks": 15,
    "restoreReadbacks": 1,
    "barrierWaits": 24,
    "serialReturns": 12,
    "barrierDestroys": 3,
    "identityChecks": 3,
    "hostPthreadNamesVerified": true,
    "inheritedNameVerified": true,
    "crossThreadNameSetVerified": true,
    "selfNameSetVerified": true,
    "nameIsolationVerified": true,
    "originalParentNameRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadNamesExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "overlongNamesTested": false,
    "concurrentNameWritesTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "originalParentNameRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_names_oracle_pass"
  },
  "artifact": {
    "id": 16366291882,
    "name": "black-host-pthread-names-aggregate",
    "sizeBytes": 807,
    "digest": "sha256:55a7d238bb34bb8113fcda9f78ead576fb3345ec55815325119370758452d946",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "074400ff91cd5085bcd5e6c2ee86d6671d104be4",
    "workflow": "957100660ea03010ab6411a51402b082f4336a02"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread names archive");
 const a=r.aggregate,s=r.selfTest;
 const names=["a","b","c"].map(suffix=>["base","remote","main","self"].map(kind=>"blk-"+kind+"-"+suffix));
 const main=[],worker=[];
 for(let g=0;g<names.length;g++){
  const [base,remote,parent,self]=[1,2,3,4].map(k=>g*4+k);
  main.push([base,base,remote,self,parent]);worker.push([base,base,remote,parent,self]);
 }
 req(eq(a.observedMainRows,main)&&eq(s.expectedMainRows,main)&&eq(a.observedWorkerRows,worker)&&eq(s.expectedWorkerRows,worker),"independent name transition model");
 const n=names.length;
 const c={UniqueNames:new Set(names.flat()).size,MaxNameBytes:Math.max(...names.flat().map(x=>Buffer.byteLength(x))),Creates:n,Joins:n,NameSets:4*n+1,MainReadbacks:main.flat().length,WorkerReadbacks:worker.flat().length,RestoreReadbacks:1,BarrierWaits:8*n,SerialReturns:4*n,BarrierDestroys:n,IdentityChecks:n};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_names_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadNamesExecuted,"scope");
 for(const k of ["hostPthreadNamesVerified","inheritedNameVerified","crossThreadNameSetVerified","selfNameSetVerified","nameIsolationVerified","originalParentNameRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadNamesExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","overlongNamesTested","concurrentNameWritesTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","originalParentNameRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pthread_names/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-names.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===143,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,nameSets:record.aggregate.nameSets,mainReadbacks:record.aggregate.mainReadbacks,workerReadbacks:record.aggregate.workerReadbacks,hostPthreadNamesVerified:true,androidPthreadNamesExecuted:false}));
