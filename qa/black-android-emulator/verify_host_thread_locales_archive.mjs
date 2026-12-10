import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48481152608.json"));
const expected={
  "run": 48481152608,
  "job": 148928807385,
  "sourceRevision": "efef6d1fa0e42f183676dff9999895f75ae6b5aa",
  "workflowConclusion": "success",
  "regressionRun": 48481152664,
  "regressionJob": 148928807894,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48479754586,
    "archiveOnly": true,
    "negativeControlsRejected": 137,
    "sends": 4,
    "receives": 4,
    "hostThreadDirectedSignalsVerified": true,
    "androidThreadDirectedSignalsExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadLocalesExecuted": false,
    "expectedLocaleRows": [
      [
        0,
        1,
        0
      ],
      [
        1,
        0,
        1
      ],
      [
        0,
        1,
        0
      ]
    ],
    "expectedDecodeRows": [
      [
        1,
        3,
        1
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        1
      ]
    ],
    "expectedEncodeRows": [
      [
        1,
        3,
        1
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        1
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedSwitches": 12,
    "expectedPreviousChecks": 12,
    "expectedLocaleQueries": 15,
    "expectedConversions": 18,
    "expectedDecodedBytes": 17,
    "expectedEncodedBytes": 17,
    "expectedBarrierWaits": 18,
    "expectedSerialReturns": 6,
    "expectedRestores": 3,
    "expectedWorkerIdentityChecks": 2,
    "expectedLocaleObjects": 3,
    "expectedLocaleFrees": 3,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_locales",
    "run": "48481152608",
    "sourceRevision": "efef6d1fa0e42f183676dff9999895f75ae6b5aa",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedLocaleRows": [
      [
        0,
        1,
        0
      ],
      [
        1,
        0,
        1
      ],
      [
        0,
        1,
        0
      ]
    ],
    "observedDecodeRows": [
      [
        1,
        3,
        1
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        1
      ]
    ],
    "observedEncodeRows": [
      [
        1,
        3,
        1
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        1
      ]
    ],
    "creates": 2,
    "joins": 2,
    "switches": 12,
    "previousChecks": 12,
    "localeQueries": 15,
    "conversions": 18,
    "decodedBytes": 17,
    "encodedBytes": 17,
    "barrierWaits": 18,
    "serialReturns": 6,
    "restores": 3,
    "workerIdentityChecks": 2,
    "localeObjects": 3,
    "localeFrees": 3,
    "barrierDestroys": 1,
    "hostThreadLocalesVerified": true,
    "threadLocaleIsolationVerified": true,
    "validRoundTripsVerified": true,
    "duplicateLocaleUsed": true,
    "previousLocaleRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadLocalesExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "globalLocaleMutationUsed": false,
    "invalidSequencesTested": false,
    "otherLocalesTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "originalLocaleRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_locales_oracle_pass"
  },
  "artifact": {
    "id": 16369857803,
    "name": "black-host-thread-locales-aggregate",
    "sizeBytes": 835,
    "digest": "sha256:85595278df5afff474dd3e2d061ba3044e86436461b7ae2cc6e0660fab7243f9",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "8bdd21fe22a4da880061b7056285e0d5c871b1bc",
    "workflow": "a9b4e78f427d0b98625d5bfe53a40515ac5ba5cd"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed thread-local locale archive");
 const a=r.aggregate,s=r.selfTest,roles=3,g=3;
 const locale=Array.from({length:roles},(_,i)=>Array.from({length:g},(_,j)=>(i+j)%2));
 const lengths=locale.map(row=>row.map(m=>Buffer.byteLength(m?String.fromCodePoint(0x20ac):"Q","utf8")));
 req(eq(a.observedLocaleRows,locale)&&eq(s.expectedLocaleRows,locale)&&eq(a.observedDecodeRows,lengths)&&eq(s.expectedDecodeRows,lengths)&&eq(a.observedEncodeRows,lengths)&&eq(s.expectedEncodeRows,lengths),"independent selection and UTF-8 byte-length model");
 const bytes=lengths.flat().reduce((x,y)=>x+y,0);
 const c={Creates:roles-1,Joins:roles-1,Switches:roles*(g+1),PreviousChecks:roles*(g+1),LocaleQueries:roles*(g+2),Conversions:roles*g*2,DecodedBytes:bytes,EncodedBytes:bytes,BarrierWaits:roles*g*2,SerialReturns:g*2,Restores:roles,WorkerIdentityChecks:roles-1,LocaleObjects:3,LocaleFrees:3,BarrierDestroys:1};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_thread_locales_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostThreadLocalesExecuted,"scope");
 for(const k of ["hostThreadLocalesVerified","threadLocaleIsolationVerified","validRoundTripsVerified","duplicateLocaleUsed","previousLocaleRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadLocalesExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","globalLocaleMutationUsed","invalidSequencesTested","otherLocalesTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","originalLocaleRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_locales/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-locales.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===144,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,conversions:record.aggregate.conversions,decodedBytes:record.aggregate.decodedBytes,hostThreadLocalesVerified:true,androidThreadLocalesExecuted:false}));
