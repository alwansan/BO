import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48494459647.json"));
const expected={
  "run": 48494459647,
  "job": 148973162247,
  "sourceRevision": "97339ae91760caa4a621f9f30bd1d93e740b0974",
  "workflowConclusion": "success",
  "regressionRun": 48494459487,
  "regressionJob": 148973161981,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48493026132,
    "archiveOnly": true,
    "negativeControlsRejected": 478,
    "roundtrips": 18,
    "fieldChecks": 162,
    "hostThreadUtcVerified": true,
    "androidThreadUtcExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadMultibyteExecuted": false,
    "expectedFixtureRows": [
      [
        0,
        1,
        2
      ],
      [
        1,
        2,
        0
      ],
      [
        2,
        0,
        1
      ]
    ],
    "expectedFirstByteRows": [
      [
        1,
        2,
        4
      ],
      [
        2,
        4,
        1
      ],
      [
        4,
        1,
        2
      ]
    ],
    "expectedByteRows": [
      [
        6,
        6,
        7
      ],
      [
        6,
        7,
        6
      ],
      [
        7,
        6,
        6
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedLocaleCreates": 3,
    "expectedLocaleFrees": 3,
    "expectedLocaleSets": 3,
    "expectedLocaleQueries": 6,
    "expectedLocaleRestores": 3,
    "expectedDecodeCalls": 18,
    "expectedEncodeCalls": 27,
    "expectedDecoded": 27,
    "expectedEncoded": 57,
    "expectedCursorChecks": 54,
    "expectedStateChecks": 45,
    "expectedGuardChecks": 45,
    "expectedWideMatches": 27,
    "expectedByteMatches": 57,
    "expectedShortChecks": 9,
    "expectedWaits": 18,
    "expectedSerialReturns": 6,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_multibyte",
    "run": "48494459647",
    "sourceRevision": "97339ae91760caa4a621f9f30bd1d93e740b0974",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        0,
        1,
        2
      ],
      [
        1,
        2,
        0
      ],
      [
        2,
        0,
        1
      ]
    ],
    "observedFirstByteRows": [
      [
        1,
        2,
        4
      ],
      [
        2,
        4,
        1
      ],
      [
        4,
        1,
        2
      ]
    ],
    "observedByteRows": [
      [
        6,
        6,
        7
      ],
      [
        6,
        7,
        6
      ],
      [
        7,
        6,
        6
      ]
    ],
    "creates": 2,
    "joins": 2,
    "localeCreates": 3,
    "localeFrees": 3,
    "localeSets": 3,
    "localeQueries": 6,
    "localeRestores": 3,
    "decodeCalls": 18,
    "encodeCalls": 27,
    "decoded": 27,
    "encoded": 57,
    "cursorChecks": 54,
    "stateChecks": 45,
    "guardChecks": 45,
    "wideMatches": 27,
    "byteMatches": 57,
    "shortChecks": 9,
    "waits": 18,
    "serialReturns": 6,
    "identities": 2,
    "barrierDestroys": 1,
    "hostThreadMultibyteVerified": true,
    "restartableConversionsVerified": true,
    "noPartialCharacterWriteVerified": true,
    "sourceCursorVerified": true,
    "ownedStateIsolationVerified": true,
    "localeRestorationVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadMultibyteExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidUtf8Tested": false,
    "incompleteInputTested": false,
    "statefulEncodingTested": false,
    "globalLocaleMutationUsed": false,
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
    "outcome": "host_thread_multibyte_oracle_pass"
  },
  "artifact": {
    "id": 16374979447,
    "name": "black-host-thread-multibyte-aggregate",
    "sizeBytes": 906,
    "digest": "sha256:86469a616f82806f07ce247672bfb9bb2a8237e1d08234fe7712ff468db10fb3",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "da127fda2c83a7ab864b15468a106c668dd15991",
    "workflow": "ef473c43b184d8ba2c249e0bf4cee99abac11d66"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed restartable multibyte archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=3,cases=roles*phases;
 const fixtures=[[0x41,0x20ac,0xe9],[0xa2,0x42,0x4e2d],[0x1f600,0x43,0x3a9]];
 const utf8=fixtures.map(f=>f.map(x=>Buffer.byteLength(String.fromCodePoint(x),"utf8")));
 const rows=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(i+g)%3));
 const first=rows.map(row=>row.map(i=>utf8[i][0])),lengths=rows.map(row=>row.map(i=>utf8[i].reduce((x,y)=>x+y,0)));
 req(eq(a.observedFixtureRows,rows)&&eq(s.expectedFixtureRows,rows)&&eq(a.observedFirstByteRows,first)&&eq(s.expectedFirstByteRows,first)&&eq(a.observedByteRows,lengths)&&eq(s.expectedByteRows,lengths),"independent fixture and UTF-8 byte-length model");
 const total=lengths.flat().reduce((x,y)=>x+y,0),points=cases*3;
 const c={Creates:roles-1,Joins:roles-1,LocaleCreates:roles,LocaleFrees:roles,LocaleSets:roles,LocaleQueries:roles*2,LocaleRestores:roles,DecodeCalls:cases*2,EncodeCalls:cases*3,Decoded:points,Encoded:total,CursorChecks:cases*6,StateChecks:cases*5,GuardChecks:cases*5,WideMatches:points,ByteMatches:total,ShortChecks:cases,Waits:cases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_multibyte_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadMultibyteExecuted===false,"host and reference scope");
 for(const k of ["hostThreadMultibyteVerified","restartableConversionsVerified","noPartialCharacterWriteVerified","sourceCursorVerified","ownedStateIsolationVerified","localeRestorationVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadMultibyteExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidUtf8Tested","incompleteInputTested","statefulEncodingTested","globalLocaleMutationUsed","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_multibyte/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-multibyte.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===157,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,decoded:record.aggregate.decoded,encoded:record.aggregate.encoded,hostThreadMultibyteVerified:true,androidThreadMultibyteExecuted:false}));
