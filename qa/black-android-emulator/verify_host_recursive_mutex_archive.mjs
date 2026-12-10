import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48463287570.json"));
const expected={
  "run": 48463287570,
  "job": 148868813342,
  "sourceRevision": "c1e403d8181b1e5a93c2e9dfbac0ab3da637cf93",
  "workflowConclusion": "success",
  "regressionRun": 48463287350,
  "regressionJob": 148868812695,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48461436416,
    "archiveOnly": true,
    "negativeControlsRejected": 155,
    "joined": 4,
    "comparedBytes": 512,
    "hostPthreadStackVerified": true,
    "androidPthreadStackExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostRecursiveMutexExecuted": false,
    "expectedPlan": [
      [
        0,
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        2,
        7,
        19,
        41
      ],
      [
        0,
        0,
        3,
        0,
        0,
        0
      ],
      [
        0,
        0,
        1,
        0,
        0,
        0
      ],
      [
        0,
        1,
        0,
        0,
        0,
        0
      ],
      [
        0,
        1,
        3,
        0,
        0,
        0
      ],
      [
        0,
        1,
        1,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        2,
        11,
        23,
        67
      ],
      [
        1,
        1,
        3,
        0,
        0,
        0
      ],
      [
        1,
        1,
        1,
        0,
        0,
        0
      ],
      [
        1,
        1,
        3,
        0,
        0,
        0
      ],
      [
        1,
        1,
        1,
        0,
        0,
        0
      ],
      [
        2,
        0,
        0,
        0,
        0,
        0
      ],
      [
        2,
        0,
        2,
        63,
        29,
        89
      ],
      [
        2,
        0,
        3,
        0,
        0,
        0
      ],
      [
        2,
        0,
        1,
        0,
        0,
        0
      ],
      [
        2,
        0,
        3,
        0,
        0,
        0
      ],
      [
        2,
        0,
        1,
        0,
        0,
        0
      ],
      [
        2,
        1,
        0,
        0,
        0,
        0
      ],
      [
        2,
        1,
        3,
        0,
        0,
        0
      ],
      [
        2,
        1,
        1,
        0,
        0,
        0
      ],
      [
        3,
        0,
        0,
        0,
        0,
        0
      ],
      [
        3,
        0,
        3,
        0,
        0,
        0
      ],
      [
        3,
        0,
        1,
        0,
        0,
        0
      ],
      [
        3,
        1,
        0,
        0,
        0,
        0
      ],
      [
        3,
        1,
        0,
        0,
        0,
        0
      ],
      [
        3,
        1,
        2,
        61,
        31,
        113
      ],
      [
        3,
        1,
        3,
        0,
        0,
        0
      ],
      [
        3,
        1,
        1,
        0,
        0,
        0
      ],
      [
        3,
        1,
        1,
        0,
        0,
        0
      ]
    ],
    "expectedRows": [
      [
        0,
        1,
        0,
        0
      ],
      [
        1,
        2,
        0,
        0
      ],
      [
        2,
        2,
        0,
        0
      ],
      [
        3,
        2,
        0,
        1844369884
      ],
      [
        4,
        1,
        0,
        0
      ],
      [
        5,
        1,
        1,
        0
      ],
      [
        6,
        1,
        1,
        2639014255
      ],
      [
        7,
        1,
        0,
        0
      ],
      [
        8,
        1,
        1,
        0
      ],
      [
        9,
        1,
        2,
        0
      ],
      [
        10,
        1,
        2,
        0
      ],
      [
        11,
        1,
        2,
        3076994860
      ],
      [
        12,
        1,
        1,
        0
      ],
      [
        13,
        1,
        1,
        3076994860
      ],
      [
        14,
        1,
        0,
        0
      ],
      [
        15,
        2,
        0,
        0
      ],
      [
        16,
        2,
        0,
        0
      ],
      [
        17,
        2,
        0,
        3052540545
      ],
      [
        18,
        1,
        0,
        0
      ],
      [
        19,
        1,
        0,
        3052540545
      ],
      [
        20,
        0,
        0,
        0
      ],
      [
        21,
        0,
        1,
        0
      ],
      [
        22,
        0,
        1,
        3076994860
      ],
      [
        23,
        0,
        0,
        0
      ],
      [
        24,
        1,
        0,
        0
      ],
      [
        25,
        1,
        0,
        3052540545
      ],
      [
        26,
        0,
        0,
        0
      ],
      [
        27,
        0,
        1,
        0
      ],
      [
        28,
        0,
        2,
        0
      ],
      [
        29,
        0,
        2,
        0
      ],
      [
        30,
        0,
        2,
        1905221218
      ],
      [
        31,
        0,
        1,
        0
      ],
      [
        32,
        0,
        0,
        0
      ]
    ],
    "expectedSteps": 33,
    "expectedAcquireCalls": 10,
    "expectedReleaseCalls": 10,
    "expectedRecursiveAcquires": 4,
    "expectedPeakDepth": 2,
    "expectedReadbacks": 9,
    "expectedComparedBytes": 864,
    "expectedWrites": 4,
    "expectedWrittenBytes": 102,
    "expectedWorkerJoins": 2,
    "expectedThreadIdentityChecks": 4,
    "expectedMutexInits": 2,
    "expectedMutexDestroys": 2,
    "expectedAttributeDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_recursive_mutex",
    "run": "48463287570",
    "sourceRevision": "c1e403d8181b1e5a93c2e9dfbac0ab3da637cf93",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedPlan": [
      [
        0,
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        2,
        7,
        19,
        41
      ],
      [
        0,
        0,
        3,
        0,
        0,
        0
      ],
      [
        0,
        0,
        1,
        0,
        0,
        0
      ],
      [
        0,
        1,
        0,
        0,
        0,
        0
      ],
      [
        0,
        1,
        3,
        0,
        0,
        0
      ],
      [
        0,
        1,
        1,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        2,
        11,
        23,
        67
      ],
      [
        1,
        1,
        3,
        0,
        0,
        0
      ],
      [
        1,
        1,
        1,
        0,
        0,
        0
      ],
      [
        1,
        1,
        3,
        0,
        0,
        0
      ],
      [
        1,
        1,
        1,
        0,
        0,
        0
      ],
      [
        2,
        0,
        0,
        0,
        0,
        0
      ],
      [
        2,
        0,
        2,
        63,
        29,
        89
      ],
      [
        2,
        0,
        3,
        0,
        0,
        0
      ],
      [
        2,
        0,
        1,
        0,
        0,
        0
      ],
      [
        2,
        0,
        3,
        0,
        0,
        0
      ],
      [
        2,
        0,
        1,
        0,
        0,
        0
      ],
      [
        2,
        1,
        0,
        0,
        0,
        0
      ],
      [
        2,
        1,
        3,
        0,
        0,
        0
      ],
      [
        2,
        1,
        1,
        0,
        0,
        0
      ],
      [
        3,
        0,
        0,
        0,
        0,
        0
      ],
      [
        3,
        0,
        3,
        0,
        0,
        0
      ],
      [
        3,
        0,
        1,
        0,
        0,
        0
      ],
      [
        3,
        1,
        0,
        0,
        0,
        0
      ],
      [
        3,
        1,
        0,
        0,
        0,
        0
      ],
      [
        3,
        1,
        2,
        61,
        31,
        113
      ],
      [
        3,
        1,
        3,
        0,
        0,
        0
      ],
      [
        3,
        1,
        1,
        0,
        0,
        0
      ],
      [
        3,
        1,
        1,
        0,
        0,
        0
      ]
    ],
    "observedRows": [
      [
        0,
        1,
        0,
        0
      ],
      [
        1,
        2,
        0,
        0
      ],
      [
        2,
        2,
        0,
        0
      ],
      [
        3,
        2,
        0,
        1844369884
      ],
      [
        4,
        1,
        0,
        0
      ],
      [
        5,
        1,
        1,
        0
      ],
      [
        6,
        1,
        1,
        2639014255
      ],
      [
        7,
        1,
        0,
        0
      ],
      [
        8,
        1,
        1,
        0
      ],
      [
        9,
        1,
        2,
        0
      ],
      [
        10,
        1,
        2,
        0
      ],
      [
        11,
        1,
        2,
        3076994860
      ],
      [
        12,
        1,
        1,
        0
      ],
      [
        13,
        1,
        1,
        3076994860
      ],
      [
        14,
        1,
        0,
        0
      ],
      [
        15,
        2,
        0,
        0
      ],
      [
        16,
        2,
        0,
        0
      ],
      [
        17,
        2,
        0,
        3052540545
      ],
      [
        18,
        1,
        0,
        0
      ],
      [
        19,
        1,
        0,
        3052540545
      ],
      [
        20,
        0,
        0,
        0
      ],
      [
        21,
        0,
        1,
        0
      ],
      [
        22,
        0,
        1,
        3076994860
      ],
      [
        23,
        0,
        0,
        0
      ],
      [
        24,
        1,
        0,
        0
      ],
      [
        25,
        1,
        0,
        3052540545
      ],
      [
        26,
        0,
        0,
        0
      ],
      [
        27,
        0,
        1,
        0
      ],
      [
        28,
        0,
        2,
        0
      ],
      [
        29,
        0,
        2,
        0
      ],
      [
        30,
        0,
        2,
        1905221218
      ],
      [
        31,
        0,
        1,
        0
      ],
      [
        32,
        0,
        0,
        0
      ]
    ],
    "steps": 33,
    "acquireCalls": 10,
    "releaseCalls": 10,
    "recursiveAcquires": 4,
    "peakDepth": 2,
    "readbacks": 9,
    "comparedBytes": 864,
    "writes": 4,
    "writtenBytes": 102,
    "workerJoins": 2,
    "threadIdentityChecks": 4,
    "mutexInits": 2,
    "mutexDestroys": 2,
    "attributeDestroys": 1,
    "hostRecursiveMutexVerified": true,
    "recursiveTypeVerified": true,
    "positiveRecursiveAcquiresVerified": true,
    "independentLockHandoverVerified": true,
    "balancedUnlocksVerified": true,
    "exactPayloadsVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidRecursiveMutexExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "conflictingAcquisitionTested": false,
    "blockingLockTested": false,
    "concurrentWritesTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawAddressesRetained": false,
    "rawThreadIdsRetained": false,
    "rawPayloadRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_recursive_mutex_oracle_pass"
  },
  "artifact": {
    "id": 16362207111,
    "name": "black-host-recursive-mutex-aggregate",
    "sizeBytes": 1077,
    "digest": "sha256:0f08c946ee6bafdb504453b61aa8eb19a76dc78b4484ccfcb94aec3cd2477f93",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "0786016679e1813428663c00a20a935ef3359a2a",
    "workflow": "52ccec600d181c2b76d204fef919bf478d9e1926"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed recursive mutex archive");
 const a=r.aggregate,s=r.selfTest;
 const q=(phase,slot,op,off=0,len=0,seed=0)=>[phase,slot,op,off,len,seed];
 const plan=[q(0,0,0),q(0,0,0),q(0,0,2,7,19,41),q(0,0,3),q(0,0,1),q(0,1,0),q(0,1,3),q(0,1,1),
 q(1,1,0),q(1,1,0),q(1,1,2,11,23,67),q(1,1,3),q(1,1,1),q(1,1,3),q(1,1,1),
 q(2,0,0),q(2,0,2,63,29,89),q(2,0,3),q(2,0,1),q(2,0,3),q(2,0,1),q(2,1,0),q(2,1,3),q(2,1,1),
 q(3,0,0),q(3,0,3),q(3,0,1),q(3,1,0),q(3,1,0),q(3,1,2,61,31,113),q(3,1,3),q(3,1,1),q(3,1,1)];
 const data=(seed,len)=>Array.from({length:len},(_,i)=>(seed+31*i)%251+1);
 const fnv=x=>x.reduce((h,v)=>Math.imul(h^v,16777619)>>>0,2166136261);
 const imgs=[data(17,96),data(97,96)],depth=[0,0],owner=[-1,-1],rows=[];
 let acq=0,rel=0,nested=0,reads=0,writes=0,wb=0,peak=0,overlap=false;
 for(const [i,[phase,slot,op,off,len,seed]] of plan.entries()){
  const actor=phase%2?phase:0;
  if(op===0){req(!depth[slot]||owner[slot]===actor,"valid acquisition");nested+=Number(depth[slot]>0);owner[slot]=actor;depth[slot]++;peak=Math.max(peak,depth[slot]);acq++;overlap||=depth.every(Boolean)&&owner[0]!==owner[1];}
  else {req(depth[slot]>0&&owner[slot]===actor,"held lock");if(op===1){depth[slot]--;if(!depth[slot])owner[slot]=-1;rel++;}
  else if(op===2){req(off>=0&&len>0&&off+len<=96,"valid write");imgs[slot].splice(off,len,...data(seed,len));writes++;wb+=len;}
  else reads++;}
  rows.push([i,depth[0],depth[1],op===3?fnv(imgs[slot]):0]);
 }
 req(!depth.some(Boolean)&&overlap,"balanced and independent");
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const counts={Steps:plan.length,AcquireCalls:acq,ReleaseCalls:rel,RecursiveAcquires:nested,PeakDepth:peak,Readbacks:reads,ComparedBytes:96*reads,Writes:writes,WrittenBytes:wb,WorkerJoins:2,ThreadIdentityChecks:4,MutexInits:2,MutexDestroys:2,AttributeDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_recursive_mutex_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostRecursiveMutexExecuted,"scope");
 for(const k of ["hostRecursiveMutexVerified","recursiveTypeVerified","positiveRecursiveAcquiresVerified","independentLockHandoverVerified","balancedUnlocksVerified","exactPayloadsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidRecursiveMutexExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawThreadIdsRetained","rawPayloadRetained","conflictingAcquisitionTested","blockingLockTested","concurrentWritesTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_recursive_mutex/probe.c");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-recursive-mutex.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===749,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,acquireCalls:record.aggregate.acquireCalls,comparedBytes:record.aggregate.comparedBytes,hostRecursiveMutexVerified:true,androidRecursiveMutexExecuted:false}));
