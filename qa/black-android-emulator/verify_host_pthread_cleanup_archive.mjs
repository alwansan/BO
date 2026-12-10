import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48470902792.json"));
const expected={
  "run": 48470902792,
  "job": 148894554090,
  "sourceRevision": "033a2ddd472c67cf486a82c8388e6919e12bbc62",
  "workflowConclusion": "success",
  "regressionRun": 48470902710,
  "regressionJob": 148894554498,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48467103592,
    "archiveOnly": true,
    "negativeControlsRejected": 199,
    "workerMutations": 12,
    "workerQueries": 15,
    "hostThreadSignalMasksVerified": true,
    "androidThreadSignalMasksExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadCleanupExecuted": false,
    "expectedSeeds": [
      11,
      17,
      23,
      29,
      31
    ],
    "expectedTrace": [
      [
        0,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        0
      ],
      [
        2,
        1
      ],
      [
        2,
        1
      ]
    ],
    "expectedCalls": [
      0,
      1,
      1,
      2,
      2
    ],
    "expectedFinalStates": [
      11,
      529,
      714,
      27932,
      29854
    ],
    "expectedCreates": 5,
    "expectedJoins": 5,
    "expectedPushes": 10,
    "expectedPops": 8,
    "expectedExecutedPops": 4,
    "expectedSkippedPops": 4,
    "expectedExplicitExits": 1,
    "expectedNormalReturns": 4,
    "expectedHandlerCalls": 6,
    "expectedHandlerIdentityChecks": 6
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_cleanup",
    "run": "48470902792",
    "sourceRevision": "033a2ddd472c67cf486a82c8388e6919e12bbc62",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedSeeds": [
      11,
      17,
      23,
      29,
      31
    ],
    "observedTrace": [
      [
        0,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        0
      ],
      [
        2,
        1
      ],
      [
        2,
        1
      ]
    ],
    "observedCalls": [
      0,
      1,
      1,
      2,
      2
    ],
    "observedFinalStates": [
      11,
      529,
      714,
      27932,
      29854
    ],
    "observedPops": [
      2,
      2,
      2,
      2,
      0
    ],
    "observedReturns": [
      1,
      1,
      1,
      1,
      0
    ],
    "observedExplicitExits": [
      0,
      0,
      0,
      0,
      1
    ],
    "creates": 5,
    "joins": 5,
    "pushes": 10,
    "pops": 8,
    "executedPops": 4,
    "skippedPops": 4,
    "explicitExits": 1,
    "normalReturns": 4,
    "handlerCalls": 6,
    "handlerIdentityChecks": 6,
    "hostPthreadCleanupVerified": true,
    "explicitPopSelectionVerified": true,
    "nestedLifoVerified": true,
    "pthreadExitCleanupVerified": true,
    "handlerThreadIdentityVerified": true,
    "allOwnedThreadsJoined": true,
    "cleanupError": false,
    "androidPthreadCleanupExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "cancellationTested": false,
    "concurrentWorkersTested": false,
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
    "outcome": "host_pthread_cleanup_oracle_pass"
  },
  "artifact": {
    "id": 16365458526,
    "name": "black-host-pthread-cleanup-aggregate",
    "sizeBytes": 815,
    "digest": "sha256:55a939bf1deb6a36391a54dd1efab983159c8952653616848283806e40eb8dbf",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "148cc2c32114b3539b81c464df78f282eda25dbd",
    "workflow": "744e5bd506b1876ec11aef23a811d83d97154f9a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread cleanup archive");
 const a=r.aggregate,s=r.selfTest,seeds=[11,17,23,29,31],trace=[],calls=[],states=[],pops=[],returns=[],exits=[];
 let executed=0,skipped=0;
 for(let mode=0;mode<seeds.length;mode++){
  const order=mode===4?[2,1]:[...(mode&1?[2]:[]),...(mode&2?[1]:[])];
  calls.push(order.length);states.push(order.reduce((v,k)=>v*31+k,seeds[mode]));
  trace.push([...order,...Array(2-order.length).fill(0)]);
  pops.push(mode===4?0:2);returns.push(mode===4?0:1);exits.push(mode===4?1:0);
  if(mode!==4){executed+=order.length;skipped+=2-order.length;}
 }
 req(eq(a.observedSeeds,seeds)&&eq(s.expectedSeeds,seeds),"seeds");
 req(eq(a.observedTrace,trace)&&eq(s.expectedTrace,trace)&&eq(a.observedCalls,calls)&&eq(s.expectedCalls,calls)&&eq(a.observedFinalStates,states)&&eq(s.expectedFinalStates,states),"independent LIFO state oracle");
 req(eq(a.observedPops,pops)&&eq(a.observedReturns,returns)&&eq(a.observedExplicitExits,exits),"normal and exit paths");
 const sum=x=>x.reduce((v,k)=>v+k,0);
 const c={Creates:seeds.length,Joins:seeds.length,Pushes:2*seeds.length,Pops:sum(pops),ExecutedPops:executed,SkippedPops:skipped,ExplicitExits:sum(exits),NormalReturns:sum(returns),HandlerCalls:sum(calls),HandlerIdentityChecks:sum(calls)};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_cleanup_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadCleanupExecuted,"scope");
 for(const k of ["hostPthreadCleanupVerified","explicitPopSelectionVerified","nestedLifoVerified","pthreadExitCleanupVerified","handlerThreadIdentityVerified","allOwnedThreadsJoined"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadCleanupExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","cancellationTested","concurrentWorkersTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pthread_cleanup/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-cleanup.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===143,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,handlerCalls:record.aggregate.handlerCalls,joins:record.aggregate.joins,hostPthreadCleanupVerified:true,androidPthreadCleanupExecuted:false}));
