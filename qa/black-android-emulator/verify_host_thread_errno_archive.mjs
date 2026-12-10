import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48490369489.json"));
const expected={
  "run": 48490369489,
  "job": 148959503193,
  "sourceRevision": "101dd28e4e23ca733f6b675d04c21b371ca782c4",
  "workflowConclusion": "success",
  "regressionRun": 48490369416,
  "regressionJob": 148959502810,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48488938885,
    "archiveOnly": true,
    "negativeControlsRejected": 115,
    "clockReads": 6,
    "timedWaitReturns": [
      3,
      3
    ],
    "hostCondClockVerified": true,
    "androidCondClockExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadErrnoExecuted": false,
    "expectedErrnoRows": [
      [
        0,
        1,
        2
      ],
      [
        2,
        0,
        1
      ],
      [
        1,
        2,
        0
      ]
    ],
    "expectedBaseRows": [
      [
        10,
        16,
        8
      ],
      [
        16,
        8,
        10
      ],
      [
        8,
        10,
        16
      ]
    ],
    "expectedValues": [
      [
        42,
        -42,
        255,
        -255,
        63,
        -63
      ],
      [
        255,
        -255,
        63,
        -63,
        42,
        -42
      ],
      [
        63,
        -63,
        42,
        -42,
        255,
        -255
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedSaves": 3,
    "expectedSets": 9,
    "expectedBarrierChecks": 9,
    "expectedParseChecks": 18,
    "expectedConversions": 18,
    "expectedEndChecks": 18,
    "expectedRestores": 3,
    "expectedRestoreChecks": 3,
    "expectedWaits": 18,
    "expectedSerialReturns": 6,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_errno",
    "run": "48490369489",
    "sourceRevision": "101dd28e4e23ca733f6b675d04c21b371ca782c4",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedErrnoRows": [
      [
        0,
        1,
        2
      ],
      [
        2,
        0,
        1
      ],
      [
        1,
        2,
        0
      ]
    ],
    "observedBaseRows": [
      [
        10,
        16,
        8
      ],
      [
        16,
        8,
        10
      ],
      [
        8,
        10,
        16
      ]
    ],
    "observedValues": [
      [
        42,
        -42,
        255,
        -255,
        63,
        -63
      ],
      [
        255,
        -255,
        63,
        -63,
        42,
        -42
      ],
      [
        63,
        -63,
        42,
        -42,
        255,
        -255
      ]
    ],
    "creates": 2,
    "joins": 2,
    "saves": 3,
    "sets": 9,
    "barrierChecks": 9,
    "parseChecks": 18,
    "conversions": 18,
    "endChecks": 18,
    "restores": 3,
    "restoreChecks": 3,
    "waits": 18,
    "serialReturns": 6,
    "identities": 2,
    "barrierDestroys": 1,
    "hostThreadErrnoVerified": true,
    "threadErrnoIsolationVerified": true,
    "validConversionsVerified": true,
    "successfulConversionErrnoPreservationVerified": true,
    "originalErrnoRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadErrnoExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "overflowTested": false,
    "invalidConversionTested": false,
    "systemCallFailureTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "originalErrnoRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_errno_oracle_pass"
  },
  "artifact": {
    "id": 16373914891,
    "name": "black-host-thread-errno-aggregate",
    "sizeBytes": 840,
    "digest": "sha256:3d14c7e6c80d3dfc04734c9fafcc48135204d060c1437697bce0c5ea2a9c5c92",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "86cba0e6340ace5a3c505c413a2be732a389cfd2",
    "workflow": "35614c2d01f73b1cb1d434049a703b8296c9f9ca"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed thread-local errno archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=3,bases=[10,16,8],digits=["42","ff","77"];
 const codes=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(2*i+g)%3));
 const indices=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(i+g)%3));
 const baseRows=indices.map(row=>row.map(i=>bases[i]));
 const values=indices.map(row=>row.flatMap(i=>{const v=parseInt(digits[i],bases[i]);return [v,-v]}));
 req(eq(a.observedErrnoRows,codes)&&eq(s.expectedErrnoRows,codes)&&eq(a.observedBaseRows,baseRows)&&eq(s.expectedBaseRows,baseRows)&&eq(a.observedValues,values)&&eq(s.expectedValues,values),"independent sentinel rotation and integer model");
 const c={Creates:roles-1,Joins:roles-1,Saves:roles,Sets:roles*phases,BarrierChecks:roles*phases,ParseChecks:roles*phases*2,Conversions:roles*phases*2,EndChecks:roles*phases*2,Restores:roles,RestoreChecks:roles,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_errno_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadErrnoExecuted===false,"host and reference scope");
 for(const k of ["hostThreadErrnoVerified","threadErrnoIsolationVerified","validConversionsVerified","successfulConversionErrnoPreservationVerified","originalErrnoRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadErrnoExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","overflowTested","invalidConversionTested","systemCallFailureTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","originalErrnoRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_errno/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-errno.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===161,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,conversions:record.aggregate.conversions,restores:record.aggregate.restores,hostThreadErrnoVerified:true,androidThreadErrnoExecuted:false}));
