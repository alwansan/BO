import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48493026132.json"));
const expected={
  "run": 48493026132,
  "job": 148968352113,
  "sourceRevision": "0b838522c38dece921bdd831ce19d8ef853ddc85",
  "workflowConclusion": "success",
  "regressionRun": 48493025346,
  "regressionJob": 148968349015,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48491718508,
    "archiveOnly": true,
    "negativeControlsRejected": 158,
    "tokens": 18,
    "exhaustionChecks": 6,
    "hostThreadTokenizeVerified": true,
    "androidThreadTokenizeExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadUtcExecuted": false,
    "expectedFixtureRows": [
      [
        0,
        3,
        1,
        4,
        2,
        5
      ],
      [
        1,
        5,
        2,
        3,
        0,
        4
      ],
      [
        2,
        4,
        0,
        5,
        1,
        3
      ]
    ],
    "expectedEpochRows": [
      [
        -2,
        1709251199,
        0,
        2147483648,
        951827696,
        4107542400
      ],
      [
        0,
        4107542400,
        951827696,
        1709251199,
        -2,
        2147483648
      ],
      [
        951827696,
        2147483648,
        -2,
        4107542400,
        0,
        1709251199
      ]
    ],
    "expectedCivilRows": [
      [
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ],
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ],
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ]
      ],
      [
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ],
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ],
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ]
      ],
      [
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ],
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ],
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedConversions": 18,
    "expectedRoundtrips": 18,
    "expectedFieldChecks": 162,
    "expectedPreservationChecks": 18,
    "expectedWaits": 18,
    "expectedSerialReturns": 6,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_utc",
    "run": "48493026132",
    "sourceRevision": "0b838522c38dece921bdd831ce19d8ef853ddc85",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        0,
        3,
        1,
        4,
        2,
        5
      ],
      [
        1,
        5,
        2,
        3,
        0,
        4
      ],
      [
        2,
        4,
        0,
        5,
        1,
        3
      ]
    ],
    "observedEpochRows": [
      [
        -2,
        1709251199,
        0,
        2147483648,
        951827696,
        4107542400
      ],
      [
        0,
        4107542400,
        951827696,
        1709251199,
        -2,
        2147483648
      ],
      [
        951827696,
        2147483648,
        -2,
        4107542400,
        0,
        1709251199
      ]
    ],
    "observedCivilRows": [
      [
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ],
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ],
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ]
      ],
      [
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ],
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ],
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ]
      ],
      [
        [
          2000,
          2,
          29,
          12,
          34,
          56,
          2,
          59,
          0
        ],
        [
          2038,
          1,
          19,
          3,
          14,
          8,
          2,
          18,
          0
        ],
        [
          1969,
          12,
          31,
          23,
          59,
          58,
          3,
          364,
          0
        ],
        [
          2100,
          3,
          1,
          0,
          0,
          0,
          1,
          59,
          0
        ],
        [
          1970,
          1,
          1,
          0,
          0,
          0,
          4,
          0,
          0
        ],
        [
          2024,
          2,
          29,
          23,
          59,
          59,
          4,
          59,
          0
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "conversions": 18,
    "roundtrips": 18,
    "fieldChecks": 162,
    "preservationChecks": 18,
    "waits": 18,
    "serialReturns": 6,
    "identities": 2,
    "barrierDestroys": 1,
    "hostThreadUtcVerified": true,
    "callerStorageVerified": true,
    "concurrentStoragePreservationVerified": true,
    "utcRoundtripsVerified": true,
    "leapAndCenturyFixturesVerified": true,
    "post2038FixtureVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadUtcExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "localTimezoneConversionTested": false,
    "timezoneMutationUsed": false,
    "currentClockRead": false,
    "invalidArgumentsTested": false,
    "leapSecondTested": false,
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
    "outcome": "host_thread_utc_oracle_pass"
  },
  "artifact": {
    "id": 16375097675,
    "name": "black-host-thread-utc-aggregate",
    "sizeBytes": 1013,
    "digest": "sha256:79eed6c4c1241163efe5005addbd4bdec1953a8db985067c379254e409b16062",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "3dbe01f1ad75d459f5b1767c58a2c2ac1ed1583f",
    "workflow": "6bee08e5ff8eafc0f0147feeddb2e43d601e386c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed UTC archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=3,pair=2,fieldCount=9;
 const dates=["1969-12-31T23:59:58Z","1970-01-01T00:00:00Z","2000-02-29T12:34:56Z","2024-02-29T23:59:59Z","2038-01-19T03:14:08Z","2100-03-01T00:00:00Z"];
 const fixtures=dates.map(t=>{const d=new Date(t),y=d.getUTCFullYear();return {epoch:d.getTime()/1000,fields:[y,d.getUTCMonth()+1,d.getUTCDate(),d.getUTCHours(),d.getUTCMinutes(),d.getUTCSeconds(),d.getUTCDay(),(d.getTime()-Date.UTC(y,0,1)-((d.getUTCHours()*60+d.getUTCMinutes())*60+d.getUTCSeconds())*1000)/86400000,0]}});
 const rows=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>[(i+g)%3,3+(2*i+g)%3]).flat());
 const epochs=rows.map(row=>row.map(i=>fixtures[i].epoch)),civil=rows.map(row=>row.map(i=>fixtures[i].fields));
 req(eq(a.observedFixtureRows,rows)&&eq(s.expectedFixtureRows,rows)&&eq(a.observedEpochRows,epochs)&&eq(s.expectedEpochRows,epochs)&&eq(a.observedCivilRows,civil)&&eq(s.expectedCivilRows,civil),"independent fixed UTC calendar model");
 const c={Creates:roles-1,Joins:roles-1,Conversions:roles*phases*pair,Roundtrips:roles*phases*pair,FieldChecks:roles*phases*pair*fieldCount,PreservationChecks:roles*phases*pair,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_utc_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadUtcExecuted===false,"host and reference scope");
 for(const k of ["hostThreadUtcVerified","callerStorageVerified","concurrentStoragePreservationVerified","utcRoundtripsVerified","leapAndCenturyFixturesVerified","post2038FixtureVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadUtcExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","localTimezoneConversionTested","timezoneMutationUsed","currentClockRead","invalidArgumentsTested","leapSecondTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_utc/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-utc.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===478,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,roundtrips:record.aggregate.roundtrips,fieldChecks:record.aggregate.fieldChecks,hostThreadUtcVerified:true,androidThreadUtcExecuted:false}));
