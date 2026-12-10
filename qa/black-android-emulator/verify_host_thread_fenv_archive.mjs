import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48482296553.json"));
const expected={
  "run": 48482296553,
  "job": 148932604354,
  "sourceRevision": "58d857f40fd6d0e64108088751aba91965c1e1eb",
  "workflowConclusion": "success",
  "regressionRun": 48482296498,
  "regressionJob": 148932604303,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48481152608,
    "archiveOnly": true,
    "negativeControlsRejected": 144,
    "conversions": 18,
    "decodedBytes": 17,
    "hostThreadLocalesVerified": true,
    "androidThreadLocalesExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadFenvExecuted": false,
    "expectedModeRows": [
      [
        0,
        1,
        2,
        3
      ],
      [
        1,
        2,
        3,
        0
      ],
      [
        2,
        3,
        0,
        1
      ]
    ],
    "expectedFlagRows": [
      [
        0,
        1,
        0,
        1
      ],
      [
        1,
        0,
        1,
        0
      ],
      [
        0,
        1,
        0,
        1
      ]
    ],
    "expectedValueRows": [
      [
        2,
        -2,
        4,
        -4,
        2,
        -3,
        3,
        -4,
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3
      ],
      [
        2,
        -3,
        3,
        -4,
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3,
        2,
        -2,
        4,
        -4
      ],
      [
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3,
        2,
        -2,
        4,
        -4,
        2,
        -3,
        3,
        -4
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedEnvSaves": 3,
    "expectedEnvRestores": 3,
    "expectedRestoreChecks": 6,
    "expectedHoldClearChecks": 3,
    "expectedModeSets": 12,
    "expectedModeQueries": 18,
    "expectedFlagClears": 12,
    "expectedFlagRaises": 6,
    "expectedFlagQueries": 33,
    "expectedPhaseFlagChecks": 24,
    "expectedRoundings": 48,
    "expectedBarrierWaits": 24,
    "expectedSerialReturns": 8,
    "expectedWorkerIdentityChecks": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_fenv",
    "run": "48482296553",
    "sourceRevision": "58d857f40fd6d0e64108088751aba91965c1e1eb",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedModeRows": [
      [
        0,
        1,
        2,
        3
      ],
      [
        1,
        2,
        3,
        0
      ],
      [
        2,
        3,
        0,
        1
      ]
    ],
    "observedFlagRows": [
      [
        0,
        1,
        0,
        1
      ],
      [
        1,
        0,
        1,
        0
      ],
      [
        0,
        1,
        0,
        1
      ]
    ],
    "observedValueRows": [
      [
        2,
        -2,
        4,
        -4,
        2,
        -3,
        3,
        -4,
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3
      ],
      [
        2,
        -3,
        3,
        -4,
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3,
        2,
        -2,
        4,
        -4
      ],
      [
        3,
        -2,
        4,
        -3,
        2,
        -2,
        3,
        -3,
        2,
        -2,
        4,
        -4,
        2,
        -3,
        3,
        -4
      ]
    ],
    "creates": 2,
    "joins": 2,
    "envSaves": 3,
    "envRestores": 3,
    "restoreChecks": 6,
    "holdClearChecks": 3,
    "modeSets": 12,
    "modeQueries": 18,
    "flagClears": 12,
    "flagRaises": 6,
    "flagQueries": 33,
    "phaseFlagChecks": 24,
    "roundings": 48,
    "barrierWaits": 24,
    "serialReturns": 8,
    "workerIdentityChecks": 2,
    "barrierDestroys": 1,
    "hostThreadFenvVerified": true,
    "threadRoundingIsolationVerified": true,
    "threadFlagIsolationVerified": true,
    "nearbyintValuesVerified": true,
    "nearbyintFlagPreservationVerified": true,
    "originalModeAndFlagsRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadFenvExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "trapDeliveryTested": false,
    "trapMaskReadbackTested": false,
    "nonfiniteInputsTested": false,
    "otherExceptionFlagsRaised": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "originalEnvironmentRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_fenv_oracle_pass"
  },
  "artifact": {
    "id": 16370213640,
    "name": "black-host-thread-fenv-aggregate",
    "sizeBytes": 929,
    "digest": "sha256:87c1ceb69528615776abd24692b9d4cced012230277020a20df6da9326ac26b8",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "c19be0f65003f105a6382c1f5a54ad3fafadd142",
    "workflow": "74e9aa7eff64a2b0b64d4c7c2fb35571bbd300f5"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed floating-point environment archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=4,inputs=[2.5,-2.5,3.5,-3.5];
 const modes=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,j)=>(i+j)%4));
 const flags=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,j)=>(i+j)%2));
 const round=(m,x)=>m===1?Math.floor(x):m===2?Math.ceil(x):m===3?Math.trunc(x):Math.floor(x)%2===0?Math.floor(x):Math.ceil(x);
 const values=modes.map(row=>row.flatMap(m=>inputs.map(x=>round(m,x))));
 req(eq(a.observedModeRows,modes)&&eq(s.expectedModeRows,modes)&&eq(a.observedFlagRows,flags)&&eq(s.expectedFlagRows,flags)&&eq(a.observedValueRows,values)&&eq(s.expectedValueRows,values),"independent rounding and flag model");
 const raises=flags.flat().reduce((x,y)=>x+y,0);
 const c={Creates:roles-1,Joins:roles-1,EnvSaves:roles,EnvRestores:roles,RestoreChecks:roles*2,HoldClearChecks:roles,ModeSets:roles*phases,ModeQueries:roles*(phases+2),FlagClears:roles*phases,FlagRaises:raises,FlagQueries:roles*(2*phases+3),PhaseFlagChecks:roles*phases*2,Roundings:roles*phases*inputs.length,BarrierWaits:roles*phases*2,SerialReturns:phases*2,WorkerIdentityChecks:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_fenv_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadFenvExecuted===false,"host and reference scope");
 for(const k of ["hostThreadFenvVerified","threadRoundingIsolationVerified","threadFlagIsolationVerified","nearbyintValuesVerified","nearbyintFlagPreservationVerified","originalModeAndFlagsRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadFenvExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","trapDeliveryTested","trapMaskReadbackTested","nonfiniteInputsTested","otherExceptionFlagsRaised","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","originalEnvironmentRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_fenv/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-fenv.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===240,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,roundings:record.aggregate.roundings,envRestores:record.aggregate.envRestores,hostThreadFenvVerified:true,androidThreadFenvExecuted:false}));
