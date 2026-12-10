import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48518257271.json"));
const expected={
  "run": 48518257271,
  "job": 149053913412,
  "sourceRevision": "913303800d621a6754a84ce4daed5487a91146ea",
  "workflowConclusion": "success",
  "regressionRun": 48518257209,
  "regressionJob": 149053913759,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48516533587,
    "archiveOnly": true,
    "negativeControlsRejected": 233,
    "hits": 48,
    "misses": 12,
    "offsetChecks": 60,
    "hostMemorySearchVerified": true,
    "androidMemorySearchExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostFloatDecomposeExecuted": false,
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
    "expectedValueRows": [
      [
        [
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ]
        ],
        [
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ]
        ],
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ]
        ],
        [
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ]
        ]
      ]
    ],
    "scale": 64,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedDecompositions": 36,
    "expectedReconstructions": 36,
    "expectedSplits": 36,
    "expectedFieldChecks": 216,
    "expectedSignChecks": 36,
    "expectedInputChecks": 36,
    "expectedPreservationChecks": 6,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_float_decompose",
    "run": "48518257271",
    "sourceRevision": "913303800d621a6754a84ce4daed5487a91146ea",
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
    "observedValueRows": [
      [
        [
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ]
        ],
        [
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ]
        ],
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ]
        ],
        [
          [
            0,
            0,
            0,
            0,
            0,
            15
          ],
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            -32,
            -2,
            0,
            -8,
            -8,
            15
          ],
          [
            50,
            4,
            12,
            32,
            800,
            0
          ],
          [
            32,
            -4,
            0,
            2,
            2,
            0
          ],
          [
            -55,
            4,
            -13,
            -48,
            -880,
            15
          ]
        ]
      ]
    ],
    "scale": 64,
    "creates": 2,
    "joins": 2,
    "decompositions": 36,
    "reconstructions": 36,
    "splits": 36,
    "fieldChecks": 216,
    "signChecks": 36,
    "inputChecks": 36,
    "preservationChecks": 6,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostFloatDecomposeVerified": true,
    "mantissaExponentVerified": true,
    "exactReconstructionVerified": true,
    "integralFractionVerified": true,
    "signedZeroVerified": true,
    "ownedInputsPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidFloatDecomposeExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "nonfiniteInputTested": false,
    "subnormalInputTested": false,
    "rangeErrorsTested": false,
    "inexactRoundingTested": false,
    "floatingEnvironmentChanged": false,
    "performanceMeasured": false,
    "deniedOperationsTested": false,
    "rawThreadIdsRetained": false,
    "rawMemoryAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_float_decompose_oracle_pass"
  },
  "artifact": {
    "id": 16389427953,
    "name": "black-host-float-decompose-aggregate",
    "sizeBytes": 961,
    "digest": "sha256:deb1781932a8d63872330808ba7d86b5288e570919ca0abc533ffe7e4c9e0f86",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "6d2fb925c51424e04eb0c5385371d9dd5581e486",
    "workflow": "6782dc65d92ee8ac8e6bb62973afeebdfab6069c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(a,s){
 const roles=3,phases=2,cases=6,scale=64;
 const inputs=[12.5,-0.125,0,-0,-13.75,0.03125];
 const values=inputs.map(x=>{
  const e=x===0?0:Math.floor(Math.log2(Math.abs(x)))+1,ip=Math.trunc(x);
  return [x/2**e*scale,e,ip,(x-ip)*scale,x*scale,x<0||Object.is(x,-0)?15:0];
 });
 const order=Array.from({length:roles},(_,r)=>Array.from({length:phases},(_,g)=>Array.from({length:cases},(_,j)=>(r+2*g+(g===0?j:cases-1-j))%cases)));
 const rows={Order:order,Value:order.map(r=>r.map(g=>g.map(f=>values[f])))};
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),req=(ok,msg)=>{if(!ok)throw Error(msg)};
 for(const [k,v] of Object.entries(rows))req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);
 req(a.scale===scale&&s.scale===scale,"scale");
 const count=roles*phases*cases;
 const c={Creates:roles-1,Joins:roles-1,Decompositions:count,Reconstructions:count,Splits:count,FieldChecks:count*6,SignChecks:count,InputChecks:count,PreservationChecks:roles*phases,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_float_decompose_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostFloatDecomposeExecuted===false,"host scope");
 for(const k of ["hostFloatDecomposeVerified","mantissaExponentVerified","exactReconstructionVerified","integralFractionVerified","signedZeroVerified","ownedInputsPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidFloatDecomposeExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","nonfiniteInputTested","subnormalInputTested","rangeErrorsTested","inexactRoundingTested","floatingEnvironmentChanged","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed floating decomposition archive");
 req(r.aggregate.run===String(r.run)&&r.aggregate.sourceRevision===r.sourceRevision,"source and run");
 model(r.aggregate,r.selfTest);
}
verify(record);
const bytes=read("./host_float_decompose/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-float-decompose.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===595,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,decompositions:record.aggregate.decompositions,reconstructions:record.aggregate.reconstructions,splits:record.aggregate.splits,fieldChecks:record.aggregate.fieldChecks,hostFloatDecomposeVerified:true,androidFloatDecomposeExecuted:false}));
