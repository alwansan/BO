import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48523608782.json"));
const expected={
  "run": 48523608782,
  "job": 149072458870,
  "sourceRevision": "5a334ef5a1b300b39c921a9c2e505bf00f97b612",
  "workflowConclusion": "success",
  "regressionRun": 48523608007,
  "regressionJob": 149072460196,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48521778921,
    "archiveOnly": true,
    "negativeControlsRejected": 1062,
    "encodes": 72,
    "decodes": 72,
    "byteChecks": 396,
    "hostByteOrderVerified": true,
    "androidByteOrderExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostStringSpanExecuted": false,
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
            5,
            5,
            5
          ],
          [
            4,
            4,
            4
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ]
        ],
        [
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          [
            4,
            4,
            4
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ],
          [
            5,
            5,
            5
          ]
        ],
        [
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            4,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ],
          [
            5,
            5,
            5
          ],
          [
            4,
            4,
            4
          ]
        ],
        [
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedAcceptCalls": 36,
    "expectedRejectCalls": 36,
    "expectedFirstCalls": 36,
    "expectedAcceptChecks": 36,
    "expectedRejectChecks": 36,
    "expectedFirstChecks": 36,
    "expectedFound": 18,
    "expectedAbsent": 18,
    "expectedInputChecks": 36,
    "expectedPeerChecks": 36,
    "expectedPreservationChecks": 6,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_string_span",
    "run": "48523608782",
    "sourceRevision": "5a334ef5a1b300b39c921a9c2e505bf00f97b612",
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
            5,
            5,
            5
          ],
          [
            4,
            4,
            4
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ]
        ],
        [
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          [
            4,
            4,
            4
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ],
          [
            5,
            5,
            5
          ]
        ],
        [
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            4,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            -1
          ],
          [
            0,
            5,
            -1
          ],
          [
            5,
            5,
            5
          ],
          [
            4,
            4,
            4
          ]
        ],
        [
          [
            4,
            4,
            -1
          ],
          [
            0,
            0,
            0
          ],
          [
            4,
            4,
            4
          ],
          [
            5,
            5,
            5
          ],
          [
            0,
            5,
            -1
          ],
          [
            0,
            0,
            -1
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "acceptCalls": 36,
    "rejectCalls": 36,
    "firstCalls": 36,
    "acceptChecks": 36,
    "rejectChecks": 36,
    "firstChecks": 36,
    "found": 18,
    "absent": 18,
    "inputChecks": 36,
    "peerChecks": 36,
    "preservationChecks": 6,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostStringSpanVerified": true,
    "acceptSpanVerified": true,
    "rejectSpanVerified": true,
    "firstMatchVerified": true,
    "normalAbsenceVerified": true,
    "emptyTextAndSetsVerified": true,
    "spanMatchAgreementVerified": true,
    "ownedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidStringSpanExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidPointerTested": false,
    "unterminatedStringTested": false,
    "nonAsciiInputTested": false,
    "sharedBufferMutationTested": false,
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
    "outcome": "host_string_span_oracle_pass"
  },
  "artifact": {
    "id": 16394410203,
    "name": "black-host-string-span-aggregate",
    "sizeBytes": 936,
    "digest": "sha256:d5c8c2fb99db9de2133b36894201ef8030ef11c1146566386a8c853923920c86",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "482ccb7fb0414d511e7f946c6f8af0f0673a8c50",
    "workflow": "e02c6ff7b98bf9c3b20f56bbc86daa4368fe8ad0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(a,s){
 const roles=3,phases=2,cases=6;
 const fixtures=[["abcabZ9","abc","Z9"],["1234xy7","0123456789","xy"],["ZZabc","abc","ZZ"],["aaaa","a","z"],["","abc","abc"],["hello","",""]];
 const values=fixtures.map(([t,a,b])=>{const x=[...t].findIndex(ch=>!a.includes(ch)),y=[...t].findIndex(ch=>b.includes(ch));return [x<0?t.length:x,y<0?t.length:y,y]});
 const order=Array.from({length:roles},(_,r)=>Array.from({length:phases},(_,g)=>Array.from({length:cases},(_,j)=>(r+2*g+(g===0?j:cases-1-j))%cases)));
 const rows={Order:order,Value:order.map(r=>r.map(g=>g.map(f=>values[f])))};
 const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y),req=(ok,msg)=>{if(!ok)throw Error(msg)};
 for(const [k,v] of Object.entries(rows))req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);
 const count=roles*phases*cases,found=roles*phases*values.filter(v=>v[2]>=0).length;
 const c={Creates:roles-1,Joins:roles-1,AcceptCalls:count,RejectCalls:count,FirstCalls:count,AcceptChecks:count,RejectChecks:count,FirstChecks:count,Found:found,Absent:count-found,InputChecks:count,PeerChecks:count,PreservationChecks:roles*phases,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_string_span_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostStringSpanExecuted===false,"host scope");
 for(const k of ["hostStringSpanVerified","acceptSpanVerified","rejectSpanVerified","firstMatchVerified","normalAbsenceVerified","emptyTextAndSetsVerified","spanMatchAgreementVerified","ownedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidStringSpanExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidPointerTested","unterminatedStringTested","nonAsciiInputTested","sharedBufferMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed string span archive");
 req(r.aggregate.run===String(r.run)&&r.aggregate.sourceRevision===r.sourceRevision,"source and run");
 model(r.aggregate,r.selfTest);
}
verify(record);
const bytes=read("./host_string_span/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-string-span.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===387,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,acceptCalls:record.aggregate.acceptCalls,rejectCalls:record.aggregate.rejectCalls,firstCalls:record.aggregate.firstCalls,found:record.aggregate.found,absent:record.aggregate.absent,hostStringSpanVerified:true,androidStringSpanExecuted:false}));
