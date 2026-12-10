import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48461436416.json"));
const expected={
  "run": 48461436416,
  "job": 148862511811,
  "sourceRevision": "f2e31dbadfe5d77863839ed1e229afd58ece9372",
  "workflowConclusion": "success",
  "regressionRun": 48461436316,
  "regressionJob": 148862511651,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48427527314,
    "archiveOnly": true,
    "negativeControlsRejected": 470,
    "onceCalls": 12,
    "comparedBytes": 3072,
    "hostPthreadOnceVerified": true,
    "androidPthreadOnceExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadStackExecuted": false,
    "expectedPlan": [
      [
        0,
        1048576,
        4096,
        17
      ],
      [
        1,
        2097152,
        8192,
        41
      ],
      [
        2,
        3145728,
        12288,
        67
      ],
      [
        3,
        4194304,
        16384,
        89
      ]
    ],
    "expectedRows": [
      [
        0,
        1048576,
        4096,
        149742811,
        128
      ],
      [
        1,
        2097152,
        8192,
        3065107092,
        128
      ],
      [
        2,
        3145728,
        12288,
        2658261528,
        128
      ],
      [
        3,
        4194304,
        16384,
        4170093520,
        128
      ]
    ],
    "expectedCreated": 4,
    "expectedJoined": 4,
    "expectedStackSizeSets": 4,
    "expectedGuardSizeSets": 4,
    "expectedConfiguredAttributeViews": 4,
    "expectedLiveAttributeViews": 4,
    "expectedStackContainmentChecks": 4,
    "expectedDistinctThreadChecks": 4,
    "expectedWorkerAttributeDestroys": 4,
    "expectedParentAttributeDestroys": 1,
    "expectedComparedBytes": 512
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_stack",
    "run": "48461436416",
    "sourceRevision": "f2e31dbadfe5d77863839ed1e229afd58ece9372",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "pageSize": 4096,
    "observedPlan": [
      [
        0,
        1048576,
        4096,
        17
      ],
      [
        1,
        2097152,
        8192,
        41
      ],
      [
        2,
        3145728,
        12288,
        67
      ],
      [
        3,
        4194304,
        16384,
        89
      ]
    ],
    "observedRows": [
      [
        0,
        1048576,
        4096,
        149742811,
        128
      ],
      [
        1,
        2097152,
        8192,
        3065107092,
        128
      ],
      [
        2,
        3145728,
        12288,
        2658261528,
        128
      ],
      [
        3,
        4194304,
        16384,
        4170093520,
        128
      ]
    ],
    "created": 4,
    "joined": 4,
    "stackSizeSets": 4,
    "guardSizeSets": 4,
    "configuredAttributeViews": 4,
    "liveAttributeViews": 4,
    "stackContainmentChecks": 4,
    "distinctThreadChecks": 4,
    "workerAttributeDestroys": 4,
    "parentAttributeDestroys": 1,
    "comparedBytes": 512,
    "hostPthreadStackVerified": true,
    "configuredAttributesVerified": true,
    "liveAttributesVerified": true,
    "stackContainmentVerified": true,
    "joinableVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadStackExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "guardFaultTested": false,
    "stackExhaustionTested": false,
    "concurrentWorkersTested": false,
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
    "outcome": "host_pthread_stack_oracle_pass"
  },
  "artifact": {
    "id": 16359714762,
    "name": "black-host-pthread-stack-aggregate",
    "sizeBytes": 870,
    "digest": "sha256:aabe0f633ead04102b2a1f6b0357fe8f69828c71560cbfb2e32400a887788e41",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "1681c767c39d85e36fc640dabb6cf81a0094d3b3",
    "workflow": "17e3194d7818c3f6ad39d1f4ebd58656a7bfc8b5"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread stack archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[17,41,67,89].map((seed,i)=>[i,(i+1)*1048576,(i+1)*4096,seed]);
 const hash=seed=>{let h=2166136261;for(let i=0;i<128;i++)h=Math.imul(h^((seed+31*i)%251+1),16777619)>>>0;return h;};
 const rows=plan.map(([i,stack,guard,seed])=>[i,stack,guard,hash(seed),128]);
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const counts={Created:plan.length,Joined:plan.length,StackSizeSets:plan.length,GuardSizeSets:plan.length,ConfiguredAttributeViews:plan.length,LiveAttributeViews:plan.length,StackContainmentChecks:plan.length,DistinctThreadChecks:plan.length,WorkerAttributeDestroys:plan.length,ParentAttributeDestroys:1,ComparedBytes:128*plan.length};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.pageSize===4096&&a.stage==="complete"&&a.outcome==="host_pthread_stack_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadStackExecuted,"scope");
 for(const k of ["hostPthreadStackVerified","configuredAttributesVerified","liveAttributesVerified","stackContainmentVerified","joinableVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadStackExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawThreadIdsRetained","rawPayloadRetained","guardFaultTested","stackExhaustionTested","concurrentWorkersTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_pthread_stack/probe.c");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-stack.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===155,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,joined:record.aggregate.joined,comparedBytes:record.aggregate.comparedBytes,hostPthreadStackVerified:true,androidPthreadStackExecuted:false}));
