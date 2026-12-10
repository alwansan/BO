import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48511383367.json"));
const expected={
  "run": 48511383367,
  "job": 149030249745,
  "sourceRevision": "b6939d1a394c3eb8e0e5e8035576e5285e9f4ab9",
  "workflowConclusion": "success",
  "regressionRun": 48511382969,
  "regressionJob": 149030248571,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48509886278,
    "archiveOnly": true,
    "negativeControlsRejected": 356,
    "conversions": 24,
    "byteChecks": 120,
    "hostIconvVerified": true,
    "androidIconvExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostFloatParseExecuted": false,
    "expectedOrderRows": [
      [
        [
          0,
          1,
          2,
          3,
          4,
          5
        ],
        [
          1,
          0,
          5,
          4,
          3,
          2
        ]
      ],
      [
        [
          1,
          2,
          3,
          4,
          5,
          0
        ],
        [
          2,
          1,
          0,
          5,
          4,
          3
        ]
      ],
      [
        [
          2,
          3,
          4,
          5,
          0,
          1
        ],
        [
          3,
          2,
          1,
          0,
          5,
          4
        ]
      ]
    ],
    "expectedScaledValueRows": [
      [
        [
          200,
          -2,
          192,
          -5,
          0,
          4000
        ],
        [
          -2,
          200,
          4000,
          0,
          -5,
          192
        ]
      ],
      [
        [
          -2,
          192,
          -5,
          0,
          4000,
          200
        ],
        [
          192,
          -2,
          200,
          4000,
          0,
          -5
        ]
      ],
      [
        [
          192,
          -5,
          0,
          4000,
          200,
          -2
        ],
        [
          -5,
          192,
          -2,
          200,
          4000,
          0
        ]
      ]
    ],
    "expectedEndRows": [
      [
        [
          7,
          6,
          8,
          9,
          4,
          5
        ],
        [
          6,
          7,
          5,
          4,
          9,
          8
        ]
      ],
      [
        [
          6,
          8,
          9,
          4,
          5,
          7
        ],
        [
          8,
          6,
          7,
          5,
          4,
          9
        ]
      ],
      [
        [
          8,
          9,
          4,
          5,
          7,
          6
        ],
        [
          9,
          8,
          6,
          7,
          5,
          4
        ]
      ]
    ],
    "expectedNegativeRows": [
      [
        [
          0,
          1,
          0,
          1,
          1,
          0
        ],
        [
          1,
          0,
          0,
          1,
          1,
          0
        ]
      ],
      [
        [
          1,
          0,
          1,
          1,
          0,
          0
        ],
        [
          0,
          1,
          0,
          0,
          1,
          1
        ]
      ],
      [
        [
          0,
          1,
          1,
          0,
          0,
          1
        ],
        [
          1,
          0,
          1,
          0,
          0,
          1
        ]
      ]
    ],
    "scale": 16,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedLocales": 6,
    "expectedParses": 36,
    "expectedValueChecks": 36,
    "expectedEndChecks": 36,
    "expectedSignChecks": 36,
    "expectedInputChecks": 36,
    "expectedPreservationChecks": 36,
    "expectedFrees": 6,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_float_parse",
    "run": "48511383367",
    "sourceRevision": "b6939d1a394c3eb8e0e5e8035576e5285e9f4ab9",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedOrderRows": [
      [
        [
          0,
          1,
          2,
          3,
          4,
          5
        ],
        [
          1,
          0,
          5,
          4,
          3,
          2
        ]
      ],
      [
        [
          1,
          2,
          3,
          4,
          5,
          0
        ],
        [
          2,
          1,
          0,
          5,
          4,
          3
        ]
      ],
      [
        [
          2,
          3,
          4,
          5,
          0,
          1
        ],
        [
          3,
          2,
          1,
          0,
          5,
          4
        ]
      ]
    ],
    "observedScaledValueRows": [
      [
        [
          200,
          -2,
          192,
          -5,
          0,
          4000
        ],
        [
          -2,
          200,
          4000,
          0,
          -5,
          192
        ]
      ],
      [
        [
          -2,
          192,
          -5,
          0,
          4000,
          200
        ],
        [
          192,
          -2,
          200,
          4000,
          0,
          -5
        ]
      ],
      [
        [
          192,
          -5,
          0,
          4000,
          200,
          -2
        ],
        [
          -5,
          192,
          -2,
          200,
          4000,
          0
        ]
      ]
    ],
    "observedEndRows": [
      [
        [
          7,
          6,
          8,
          9,
          4,
          5
        ],
        [
          6,
          7,
          5,
          4,
          9,
          8
        ]
      ],
      [
        [
          6,
          8,
          9,
          4,
          5,
          7
        ],
        [
          8,
          6,
          7,
          5,
          4,
          9
        ]
      ],
      [
        [
          8,
          9,
          4,
          5,
          7,
          6
        ],
        [
          9,
          8,
          6,
          7,
          5,
          4
        ]
      ]
    ],
    "observedNegativeRows": [
      [
        [
          0,
          1,
          0,
          1,
          1,
          0
        ],
        [
          1,
          0,
          0,
          1,
          1,
          0
        ]
      ],
      [
        [
          1,
          0,
          1,
          1,
          0,
          0
        ],
        [
          0,
          1,
          0,
          0,
          1,
          1
        ]
      ],
      [
        [
          0,
          1,
          1,
          0,
          0,
          1
        ],
        [
          1,
          0,
          1,
          0,
          0,
          1
        ]
      ]
    ],
    "scale": 16,
    "creates": 2,
    "joins": 2,
    "locales": 6,
    "parses": 36,
    "valueChecks": 36,
    "endChecks": 36,
    "signChecks": 36,
    "inputChecks": 36,
    "preservationChecks": 36,
    "frees": 6,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostFloatParseVerified": true,
    "ownedNumericLocalesVerified": true,
    "decimalAndHexVerified": true,
    "exactValuesVerified": true,
    "endPointersVerified": true,
    "signedZeroVerified": true,
    "ownedInputsPreserved": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidFloatParseExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidInputTested": false,
    "rangeErrorsTested": false,
    "inexactRoundingTested": false,
    "nonCLocaleTested": false,
    "globalLocaleMutationUsed": false,
    "floatingEnvironmentChanged": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawMemoryAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_float_parse_oracle_pass"
  },
  "artifact": {
    "id": 16385881295,
    "name": "black-host-float-parse-aggregate",
    "sizeBytes": 1003,
    "digest": "sha256:f0832287c8cea6e20f7c4ee11ab46b03162364029326d0ad342eedc6557bec83",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "772f07248a3db0ba8b95463706ccc916389a6bd4",
    "workflow": "31034c77747ca04be4f91bfcab0995586be0dfd5"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(a,s){
 const fixtures=["  +12.5;","-0.125!","0x1.8p+3,","-0x1.4p-2|","-0.0?","2.5e2/"], roles=3,phases=2,cases=6,scale=16;
 const vals=fixtures.map(s=>{const t=s.slice(0,-1).trim();const m=/^(-?)0x([0-9a-f]+)\.([0-9a-f]+)p([+-]?\d+)$/.exec(t);return m?(m[1]?-1:1)*(parseInt(m[2],16)+parseInt(m[3],16)/16**m[3].length)*2**Number(m[4]):Number(t)});
 const order=Array.from({length:roles},(_,r)=>Array.from({length:phases},(_,g)=>Array.from({length:cases},(_,j)=>(r+2*g+(g===0?j:cases-1-j))%cases)));
 const rows={Order:order,ScaledValue:order.map(r=>r.map(g=>g.map(k=>vals[k]*scale))),End:order.map(r=>r.map(g=>g.map(k=>fixtures[k].length-1))),Negative:order.map(r=>r.map(g=>g.map(k=>vals[k]<0||Object.is(vals[k],-0)?1:0)))};
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),req=(ok,msg)=>{if(!ok)throw Error(msg)};
 for(const [k,v] of Object.entries(rows))req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);
 req(a.scale===scale&&s.scale===scale,"scale");
 const count=roles*phases*cases;
 const c={Creates:roles-1,Joins:roles-1,Locales:roles*phases,Parses:count,ValueChecks:count,EndChecks:count,SignChecks:count,InputChecks:count,PreservationChecks:count,Frees:roles*phases,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_float_parse_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostFloatParseExecuted===false,"host scope");
 for(const k of ["hostFloatParseVerified","ownedNumericLocalesVerified","decimalAndHexVerified","exactValuesVerified","endPointersVerified","signedZeroVerified","ownedInputsPreserved","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidFloatParseExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidInputTested","rangeErrorsTested","inexactRoundingTested","nonCLocaleTested","globalLocaleMutationUsed","floatingEnvironmentChanged","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed floating parsing archive");
 req(r.aggregate.run===String(r.run)&&r.aggregate.sourceRevision===r.sourceRevision,"source and run");
 model(r.aggregate,r.selfTest);
}
verify(record);
const bytes=read("./host_float_parse/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-float-parse.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===382,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,parses:record.aggregate.parses,valueChecks:record.aggregate.valueChecks,hostFloatParseVerified:true,androidFloatParseExecuted:false}));
