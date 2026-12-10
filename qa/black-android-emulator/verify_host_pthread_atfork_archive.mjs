import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48465803872.json"));
const expected={
  "run": 48465803872,
  "job": 148877390988,
  "sourceRevision": "5ceed9ca056ff8422e1bad06ddc771e148902300",
  "workflowConclusion": "success",
  "regressionRun": 48465803955,
  "regressionJob": 148877391525,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48464555710,
    "archiveOnly": true,
    "negativeControlsRejected": 140,
    "serialReturns": 8,
    "comparedBytes": 2304,
    "hostPthreadBarrierVerified": true,
    "androidPthreadBarrierExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadAtforkExecuted": false,
    "expectedSeeds": [
      17,
      41,
      89
    ],
    "expectedParentOrder": [
      2,
      1,
      0,
      3,
      4,
      5
    ],
    "expectedChildOrder": [
      2,
      1,
      0,
      6,
      7,
      8
    ],
    "expectedParentStates": [
      [
        564,
        18614,
        24574,
        24694,
        28655,
        28327
      ],
      [
        1356,
        44750,
        35289,
        50684,
        34552,
        26365
      ],
      [
        2940,
        31501,
        56719,
        37143,
        46346,
        22441
      ]
    ],
    "expectedChildStates": [
      [
        564,
        18614,
        24574,
        24697,
        28757,
        31696
      ],
      [
        1356,
        44750,
        35289,
        50687,
        34654,
        29734
      ],
      [
        2940,
        31501,
        56719,
        37146,
        46448,
        25810
      ]
    ],
    "expectedRegistrations": 3,
    "expectedForks": 3,
    "expectedReaps": 3,
    "expectedPrepareCalls": 9,
    "expectedParentCalls": 9,
    "expectedChildCalls": 9,
    "expectedUniqueHandlerInvocations": 27,
    "expectedTraceEntries": 36,
    "expectedStateEntries": 36,
    "expectedSharedPrefixChecks": 9,
    "expectedDivergenceChecks": 9,
    "expectedParentPreservationChecks": 3,
    "expectedPipeCloses": 6
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_atfork",
    "run": "48465803872",
    "sourceRevision": "5ceed9ca056ff8422e1bad06ddc771e148902300",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedSeeds": [
      17,
      41,
      89
    ],
    "observedParentOrders": [
      [
        2,
        1,
        0,
        3,
        4,
        5
      ],
      [
        2,
        1,
        0,
        3,
        4,
        5
      ],
      [
        2,
        1,
        0,
        3,
        4,
        5
      ]
    ],
    "observedChildOrders": [
      [
        2,
        1,
        0,
        6,
        7,
        8
      ],
      [
        2,
        1,
        0,
        6,
        7,
        8
      ],
      [
        2,
        1,
        0,
        6,
        7,
        8
      ]
    ],
    "observedParentStates": [
      [
        564,
        18614,
        24574,
        24694,
        28655,
        28327
      ],
      [
        1356,
        44750,
        35289,
        50684,
        34552,
        26365
      ],
      [
        2940,
        31501,
        56719,
        37143,
        46346,
        22441
      ]
    ],
    "observedChildStates": [
      [
        564,
        18614,
        24574,
        24697,
        28757,
        31696
      ],
      [
        1356,
        44750,
        35289,
        50687,
        34654,
        29734
      ],
      [
        2940,
        31501,
        56719,
        37146,
        46448,
        25810
      ]
    ],
    "registrations": 3,
    "forks": 3,
    "reaps": 3,
    "prepareCalls": 9,
    "parentCalls": 9,
    "childCalls": 9,
    "uniqueHandlerInvocations": 27,
    "traceEntries": 36,
    "stateEntries": 36,
    "sharedPrefixChecks": 9,
    "divergenceChecks": 9,
    "parentPreservationChecks": 3,
    "pipeCloses": 6,
    "hostPthreadAtforkVerified": true,
    "reversePrepareOrderVerified": true,
    "forwardParentOrderVerified": true,
    "forwardChildOrderVerified": true,
    "commonPrepareStateVerified": true,
    "divergentBranchStateVerified": true,
    "parentPreservedVerified": true,
    "ownedChildrenAndPipesRetired": true,
    "handlersRetainedUntilProcessExit": true,
    "cleanupError": false,
    "androidPthreadAtforkExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "multithreadedForkTested": false,
    "execTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawPidsRetained": false,
    "rawDescriptorsRetained": false,
    "rawAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_atfork_oracle_pass"
  },
  "artifact": {
    "id": 16363022481,
    "name": "black-host-pthread-atfork-aggregate",
    "sizeBytes": 967,
    "digest": "sha256:2585c02602304f5353035edf53c845058adac879c4567f166be69b329d96aa58",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "fcec83651793ee3f42a8778ac15c36529f2249b9",
    "workflow": "6d6d33657541eca4c11155e386ab035da0318d5e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread_atfork archive");
 const a=r.aggregate,s=r.selfTest;
 const seeds=[17,41,89],parentOrder=[2,1,0,3,4,5],childOrder=[2,1,0,6,7,8];
 const states=(seed,order)=>{let v=seed;return order.map(code=>v=(v*33+code+1)%65521)};
 const parentStates=seeds.map(seed=>states(seed,parentOrder)),childStates=seeds.map(seed=>states(seed,childOrder));
 req(eq(a.observedSeeds,seeds)&&eq(s.expectedSeeds,seeds),"seeds");
 req(eq(s.expectedParentOrder,parentOrder)&&eq(s.expectedChildOrder,childOrder),"reference orders");
 req(eq(a.observedParentOrders,seeds.map(()=>parentOrder))&&eq(a.observedChildOrders,seeds.map(()=>childOrder)),"observed orders");
 req(eq(a.observedParentStates,parentStates)&&eq(s.expectedParentStates,parentStates)&&eq(a.observedChildStates,childStates)&&eq(s.expectedChildStates,childStates),"independent state model");
 let prefix=0,diverge=0;
 for(let g=0;g<seeds.length;g++)for(let i=0;i<parentOrder.length;i++){
  if(i<3){req(parentOrder[i]===childOrder[i]&&parentStates[g][i]===childStates[g][i],"common prepare");prefix++;}
  else{req(parentOrder[i]!==childOrder[i]&&parentStates[g][i]!==childStates[g][i],"divergent branch");diverge++;}
 }
 const counts={Registrations:3,Forks:seeds.length,Reaps:seeds.length,PrepareCalls:prefix,ParentCalls:diverge,ChildCalls:diverge,UniqueHandlerInvocations:prefix+2*diverge,TraceEntries:2*(prefix+diverge),StateEntries:2*(prefix+diverge),SharedPrefixChecks:prefix,DivergenceChecks:diverge,ParentPreservationChecks:seeds.length,PipeCloses:2*seeds.length};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_atfork_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadAtforkExecuted,"scope");
 for(const k of ["hostPthreadAtforkVerified","reversePrepareOrderVerified","forwardParentOrderVerified","forwardChildOrderVerified","commonPrepareStateVerified","divergentBranchStateVerified","parentPreservedVerified","ownedChildrenAndPipesRetired","handlersRetainedUntilProcessExit"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadAtforkExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","multithreadedForkTested","execTested","rawPidsRetained","rawDescriptorsRetained","rawAddressesRetained","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_pthread_atfork/probe.c");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-atfork.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===214,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,traceEntries:record.aggregate.traceEntries,stateEntries:record.aggregate.stateEntries,hostPthreadAtforkVerified:true,androidPthreadAtforkExecuted:false}));
