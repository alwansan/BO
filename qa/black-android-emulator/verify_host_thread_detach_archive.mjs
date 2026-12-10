import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48487571137.json"));
const expected={
  "run": 48487571137,
  "job": 148950179846,
  "sourceRevision": "0039f29dff6d04126943ffe078c1ca68aed20b1b",
  "workflowConclusion": "success",
  "regressionRun": 48487570999,
  "regressionJob": 148950179374,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48486315190,
    "archiveOnly": true,
    "negativeControlsRejected": 111,
    "readbacks": 10,
    "destructorCalls": 3,
    "hostThreadKeysVerified": true,
    "androidThreadKeysExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadDetachExecuted": false,
    "expectedRows": [
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        0,
        1
      ]
    ],
    "expectedCreates": 3,
    "expectedJoins": 1,
    "expectedDetaches": 1,
    "expectedCreatedDetached": 1,
    "expectedDetachedPublications": 2,
    "expectedTemplateSets": 3,
    "expectedTemplateReads": 3,
    "expectedLiveReads": 6,
    "expectedAttrDestroys": 9,
    "expectedIdentityChecks": 3,
    "expectedReadyChecks": 3,
    "expectedReleases": 3,
    "expectedPublications": 3,
    "expectedSignals": 9,
    "expectedMutexInits": 3,
    "expectedMutexDestroys": 3,
    "expectedCondInits": 3,
    "expectedCondDestroys": 3
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_detach",
    "run": "48487571137",
    "sourceRevision": "0039f29dff6d04126943ffe078c1ca68aed20b1b",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedRows": [
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        0,
        1
      ]
    ],
    "creates": 3,
    "joins": 1,
    "detaches": 1,
    "createdDetached": 1,
    "detachedPublications": 2,
    "templateSets": 3,
    "templateReads": 3,
    "liveReads": 6,
    "attrDestroys": 9,
    "identityChecks": 3,
    "readyChecks": 3,
    "releases": 3,
    "publications": 3,
    "signals": 9,
    "mutexInits": 3,
    "mutexDestroys": 3,
    "condInits": 3,
    "condDestroys": 3,
    "hostThreadDetachVerified": true,
    "initialDetachStateVerified": true,
    "explicitDetachTransitionVerified": true,
    "liveStateReadbacksVerified": true,
    "joinableControlJoined": true,
    "detachedLastAccessPublished": true,
    "allOwnedGatesAndAttrsRetired": true,
    "cleanupError": false,
    "detachedTerminationVerified": false,
    "detachedReclamationVerified": false,
    "androidThreadDetachExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidJoinOrDetachTested": false,
    "idReuseTested": false,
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
    "outcome": "host_thread_detach_oracle_pass"
  },
  "artifact": {
    "id": 16372618934,
    "name": "black-host-thread-detach-aggregate",
    "sizeBytes": 822,
    "digest": "sha256:2e48232478ef60bcacd0c48a06dd37d2153586929a4513e4b5b3465d80ca14a0",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "57ecb9447f1d8253b0694d95d213be77e0af9fcb",
    "workflow": "6c20e3b659dd4a891249b62e4f460cb1aa54bfa6"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed pthread detach archive");
 const a=r.aggregate,s=r.selfTest,initial=[0,1,0],explicit=[0,0,1],rows=initial.map((v,i)=>[v,v||explicit[i]]);
 req(eq(a.observedRows,rows)&&eq(s.expectedRows,rows),"independent detach transition model");
 const sum=x=>x.reduce((t,v)=>t+v,0),cases=rows.length,detached=sum(rows.map(x=>x[1]));
 const c={Creates:cases,Joins:cases-detached,Detaches:sum(explicit),CreatedDetached:sum(initial),DetachedPublications:detached,TemplateSets:cases,TemplateReads:cases,LiveReads:cases*2,AttrDestroys:cases*3,IdentityChecks:cases,ReadyChecks:cases,Releases:cases,Publications:cases,Signals:cases*3,MutexInits:cases,MutexDestroys:cases,CondInits:cases,CondDestroys:cases};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_detach_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadDetachExecuted===false,"host and reference scope");
 for(const k of ["hostThreadDetachVerified","initialDetachStateVerified","explicitDetachTransitionVerified","liveStateReadbacksVerified","joinableControlJoined","detachedLastAccessPublished","allOwnedGatesAndAttrsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["detachedTerminationVerified","detachedReclamationVerified","androidThreadDetachExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidJoinOrDetachTested","idReuseTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_detach/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-detach.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===109,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,detaches:record.aggregate.detaches,liveReads:record.aggregate.liveReads,hostThreadDetachVerified:true,detachedTerminationVerified:false,androidThreadDetachExecuted:false}));
