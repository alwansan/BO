import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48551248260.json"));
const expected={
  "run": 48551248260,
  "job": 149168552685,
  "sourceRevision": "f44b2d47de210502a2c146edc05740c1ade0c30f",
  "workflowConclusion": "success",
  "regressionRun": 48551248197,
  "regressionJob": 149168552453,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48549441337,
    "archiveOnly": true,
    "negativeControlsRejected": 4487,
    "full": 72,
    "limited": 72,
    "returnChecks": 144,
    "lengthChecks": 144,
    "fieldChecks": 2016,
    "hostStringAppendVerified": true,
    "androidStringAppendExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostFirstSetBitExecuted": false,
    "expectedFixtureRows": [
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
          2,
          3,
          4,
          5,
          0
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
          3,
          4,
          5,
          0,
          1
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
          4,
          5,
          0,
          1,
          2
        ]
      ]
    ],
    "expectedPositionRows": [
      [
        [
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ]
        ],
        [
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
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
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ]
        ]
      ],
      [
        [
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ]
        ],
        [
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ]
        ]
      ]
    ],
    "expectedCalls": 108,
    "expectedPositionChecks": 108,
    "expectedZeroCases": 18,
    "expectedNegativeCases": 36,
    "expectedWidePositions": 36,
    "expectedInputChecks": 36,
    "expectedPeerChecks": 36,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_first_set_bit",
    "run": "48551248260",
    "sourceRevision": "f44b2d47de210502a2c146edc05740c1ade0c30f",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "intBits": 32,
    "longBits": 64,
    "longLongBits": 64,
    "observedFixtureRows": [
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
          2,
          3,
          4,
          5,
          0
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
          3,
          4,
          5,
          0,
          1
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
          4,
          5,
          0,
          1,
          2
        ]
      ]
    ],
    "observedPositionRows": [
      [
        [
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ]
        ],
        [
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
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
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ]
        ]
      ],
      [
        [
          [
            4,
            36,
            43
          ],
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ]
        ],
        [
          [
            32,
            64,
            64
          ],
          [
            2,
            4,
            5
          ],
          [
            9,
            33,
            63
          ],
          [
            0,
            0,
            0
          ],
          [
            1,
            1,
            1
          ],
          [
            4,
            36,
            43
          ]
        ]
      ]
    ],
    "calls": 108,
    "positionChecks": 108,
    "zeroCases": 18,
    "negativeCases": 36,
    "widePositions": 36,
    "inputChecks": 36,
    "peerChecks": 36,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "creates": 2,
    "joins": 2,
    "barrierDestroys": 1,
    "hostFirstSetBitVerified": true,
    "zeroConventionVerified": true,
    "oneBasedPositionVerified": true,
    "negativeAndMinimumVerified": true,
    "widePositionVerified": true,
    "leastBitVerified": true,
    "ownedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidFirstSetBitExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidInputsTested": false,
    "signedOverflowTested": false,
    "sharedMutationTested": false,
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
    "outcome": "host_first_set_bit_oracle_pass"
  },
  "artifact": {
    "id": 16406833660,
    "name": "black-host-first-set-bit-aggregate",
    "sizeBytes": 906,
    "digest": "sha256:c7e55bf56cccacc159787530bffccc9c0f9078136f144e177048b5c7cba69b6b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "c5d7069bd6ec4ca01a22a9e21cefe772d49cd7ec",
    "workflow": "c8642bf345b44d17d5cc24f8d5edc226e41a46d8"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function model(r){
 const a=r.aggregate,s=r.selfTest,fixtures=[[0n,0n,0n],[1n,1n,1n],[40n,(1n<<40n)+(1n<<35n),(1n<<55n)+(1n<<42n)],[-(1n<<31n),-(1n<<63n),-(1n<<63n)],[-2n,-8n,-16n],[0x40000100n,1n<<32n,1n<<62n]];
 const positions=fixtures.map(row=>row.map((v,m)=>{const bits=BigInt.asUintN(m===0?32:64,v);if(bits===0n)return 0;for(let i=0;i<(m===0?32:64);i++)if(bits&(1n<<BigInt(i)))return i+1;throw Error("bit position");}));
 const rows=Array.from({length:3},(_,i)=>Array.from({length:2},(_,g)=>Array.from({length:6},(_,k)=>{const f=(i+g+k)%6;return {Fixture:f,Position:positions[f]};})));
 for(const k of ["Fixture","Position"]){const v=rows.map(i=>i.map(g=>g.map(b=>b[k])));req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);}
 const contexts=36,ops=contexts*3;
 const counts={Creates:2,Joins:2,Calls:ops,PositionChecks:ops,ZeroCases:positions.flat().filter(p=>p===0).length*6,NegativeCases:fixtures.flat().filter(v=>v<0n).length*6,WidePositions:positions.flat().filter(p=>p>32).length*6,InputChecks:contexts,PeerChecks:contexts,Waits:12,SerialReturns:4,Identities:2,BarrierDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===4487&&r.priorArchiveVerification.androidStringAppendExecuted===false,"regression provenance");
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.intBits===32&&a.longBits===64&&a.longLongBits===64&&a.stage==="complete"&&a.outcome==="host_first_set_bit_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostFirstSetBitExecuted===false,"host scope");
 for(const k of ["hostFirstSetBitVerified","zeroConventionVerified","oneBasedPositionVerified","negativeAndMinimumVerified","widePositionVerified","leastBitVerified","ownedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidFirstSetBitExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidInputsTested","signedOverflowTested","sharedMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
 req(r.artifact.metadataAndUploadLogAgree===true&&r.artifact.independentlyDownloadedAndHashed===false,"artifact scope");
}
function verify(r){req(eq(r,expected),"exact observed first set bit archive");model(r);}
verify(record);
const bytes=read("./host_first_set_bit/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-first-set-bit.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===382,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,calls:record.aggregate.calls,positionChecks:record.aggregate.positionChecks,widePositions:record.aggregate.widePositions,hostFirstSetBitVerified:true,androidFirstSetBitExecuted:false}));
