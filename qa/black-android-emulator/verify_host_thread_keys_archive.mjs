import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48486315190.json"));
const expected={
  "run": 48486315190,
  "job": 148945973823,
  "sourceRevision": "336f00312e30d1f1f6ea62702fa3cc723ec28534",
  "workflowConclusion": "success",
  "regressionRun": 48486315195,
  "regressionJob": 148945974019,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48482296553,
    "archiveOnly": true,
    "negativeControlsRejected": 240,
    "roundings": 48,
    "envRestores": 3,
    "hostThreadFenvVerified": true,
    "androidThreadFenvExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadKeysExecuted": false,
    "expectedRows": [
      [
        11,
        12
      ],
      [
        21,
        22
      ],
      [
        31,
        32
      ]
    ],
    "expectedDestructorRows": [
      [
        0,
        0
      ],
      [
        21,
        23
      ],
      [
        31,
        0
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedKeyCreates": 2,
    "expectedKeyDeletes": 2,
    "expectedInitialChecks": 6,
    "expectedSets": 9,
    "expectedReadbacks": 10,
    "expectedDestructorCalls": 3,
    "expectedDestructorNullChecks": 3,
    "expectedDestructorIdentityChecks": 3,
    "expectedBarrierWaits": 6,
    "expectedSerialReturns": 2,
    "expectedWorkerIdentityChecks": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_keys",
    "run": "48486315190",
    "sourceRevision": "336f00312e30d1f1f6ea62702fa3cc723ec28534",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedRows": [
      [
        11,
        12
      ],
      [
        21,
        22
      ],
      [
        31,
        32
      ]
    ],
    "observedDestructorRows": [
      [
        0,
        0
      ],
      [
        21,
        23
      ],
      [
        31,
        0
      ]
    ],
    "creates": 2,
    "joins": 2,
    "keyCreates": 2,
    "keyDeletes": 2,
    "initialChecks": 6,
    "sets": 9,
    "readbacks": 10,
    "destructorCalls": 3,
    "destructorNullChecks": 3,
    "destructorIdentityChecks": 3,
    "barrierWaits": 6,
    "serialReturns": 2,
    "workerIdentityChecks": 2,
    "barrierDestroys": 1,
    "hostThreadKeysVerified": true,
    "threadAndKeyIsolationVerified": true,
    "destructorClearBeforeCallVerified": true,
    "singleRearmVerified": true,
    "parentValuesPreserved": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadKeysExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "destructorOrderTested": false,
    "iterationLimitTested": false,
    "keyExhaustionTested": false,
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
    "outcome": "host_thread_keys_oracle_pass"
  },
  "artifact": {
    "id": 16372967863,
    "name": "black-host-thread-keys-aggregate",
    "sizeBytes": 801,
    "digest": "sha256:4fb454b454ec3d4e1b963c7256ab1be6439f37e1418d81aa2db7e16703b2f5f8",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "6fbcf64c0d69d4ad82e8ea210478fd3f94f4846d",
    "workflow": "ccdda9e47239120e6b74618812d6488a80af46e3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed thread-specific keys archive");
 const a=r.aggregate,s=r.selfTest,roles=3,keys=2,rearms=1;
 const values=Array.from({length:roles},(_,i)=>Array.from({length:keys},(_,j)=>10*(i+1)+j+1));
 const callbacks=values.map((row,i)=>i===0?[0,0]:[row[0],i===1?row[0]+2:0]);
 req(eq(a.observedRows,values)&&eq(s.expectedRows,values)&&eq(a.observedDestructorRows,callbacks)&&eq(s.expectedDestructorRows,callbacks),"independent per-role values and destructor model");
 const d=callbacks.flat().filter(x=>x!==0).length;
 const c={Creates:roles-1,Joins:roles-1,KeyCreates:keys,KeyDeletes:keys,InitialChecks:roles*keys,Sets:roles*keys+keys+rearms,Readbacks:roles*keys+2*keys,DestructorCalls:d,DestructorNullChecks:d,DestructorIdentityChecks:d,BarrierWaits:roles*2,SerialReturns:2,WorkerIdentityChecks:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_keys_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadKeysExecuted===false,"host and reference scope");
 for(const k of ["hostThreadKeysVerified","threadAndKeyIsolationVerified","destructorClearBeforeCallVerified","singleRearmVerified","parentValuesPreserved","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadKeysExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","destructorOrderTested","iterationLimitTested","keyExhaustionTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_keys/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-keys.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===111,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,readbacks:record.aggregate.readbacks,destructorCalls:record.aggregate.destructorCalls,hostThreadKeysVerified:true,androidThreadKeysExecuted:false}));
