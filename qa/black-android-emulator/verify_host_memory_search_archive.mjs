import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48516533587.json"));
const expected={
  "run": 48516533587,
  "job": 149047963402,
  "sourceRevision": "9b926809ecca5a5282e8d3edaf42e62d0fd64cd9",
  "workflowConclusion": "success",
  "regressionRun": 48516533266,
  "regressionJob": 149047962885,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48514752930,
    "archiveOnly": true,
    "negativeControlsRejected": 1962,
    "calls": 36,
    "byteChecks": 936,
    "hostMemoryMoveVerified": true,
    "androidMemoryMoveExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostMemorySearchExecuted": false,
    "expectedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          0,
          1
        ]
      ]
    ],
    "expectedOffsetRows": [
      [
        [
          [
            1,
            3,
            -1,
            2,
            8
          ],
          [
            2,
            4,
            -1,
            3,
            11
          ]
        ],
        [
          [
            2,
            4,
            -1,
            3,
            11
          ],
          [
            0,
            2,
            -1,
            1,
            8
          ]
        ]
      ],
      [
        [
          [
            2,
            4,
            -1,
            3,
            11
          ],
          [
            0,
            2,
            -1,
            1,
            8
          ]
        ],
        [
          [
            0,
            2,
            -1,
            1,
            8
          ],
          [
            1,
            3,
            -1,
            2,
            8
          ]
        ]
      ],
      [
        [
          [
            0,
            2,
            -1,
            1,
            8
          ],
          [
            1,
            3,
            -1,
            2,
            8
          ]
        ],
        [
          [
            1,
            3,
            -1,
            2,
            8
          ],
          [
            2,
            4,
            -1,
            3,
            11
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedMemCalls": 36,
    "expectedCharCalls": 24,
    "expectedHits": 48,
    "expectedMisses": 12,
    "expectedOffsetChecks": 60,
    "expectedInputChecks": 60,
    "expectedPeerChecks": 60,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_memory_search",
    "run": "48516533587",
    "sourceRevision": "9b926809ecca5a5282e8d3edaf42e62d0fd64cd9",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          0,
          1
        ]
      ]
    ],
    "observedOffsetRows": [
      [
        [
          [
            1,
            3,
            -1,
            2,
            8
          ],
          [
            2,
            4,
            -1,
            3,
            11
          ]
        ],
        [
          [
            2,
            4,
            -1,
            3,
            11
          ],
          [
            0,
            2,
            -1,
            1,
            8
          ]
        ]
      ],
      [
        [
          [
            2,
            4,
            -1,
            3,
            11
          ],
          [
            0,
            2,
            -1,
            1,
            8
          ]
        ],
        [
          [
            0,
            2,
            -1,
            1,
            8
          ],
          [
            1,
            3,
            -1,
            2,
            8
          ]
        ]
      ],
      [
        [
          [
            0,
            2,
            -1,
            1,
            8
          ],
          [
            1,
            3,
            -1,
            2,
            8
          ]
        ],
        [
          [
            1,
            3,
            -1,
            2,
            8
          ],
          [
            2,
            4,
            -1,
            3,
            11
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "memCalls": 36,
    "charCalls": 24,
    "hits": 48,
    "misses": 12,
    "offsetChecks": 60,
    "inputChecks": 60,
    "peerChecks": 60,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostMemorySearchVerified": true,
    "binaryZeroVerified": true,
    "overlappingMatchesVerified": true,
    "normalAbsentPatternVerified": true,
    "firstLastByteVerified": true,
    "exactOffsetsVerified": true,
    "ownedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidMemorySearchExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidPointerTested": false,
    "outOfBoundsTested": false,
    "emptyNeedleTested": false,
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
    "outcome": "host_memory_search_oracle_pass"
  },
  "artifact": {
    "id": 16388611963,
    "name": "black-host-memory-search-aggregate",
    "sizeBytes": 884,
    "digest": "sha256:dbc30ff5171477fd8e1300ad628240330faf03813f7b08cc55f27afcf34ee2f1",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "2e5b4b2946b6a5149dac33b0335ba9247240ab12",
    "workflow": "8f2004b97313907604c54e01017465b55fedc4ec"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(a,s){
 const roles=3,phases=2,contexts=2;
 const hay=[[9,1,0,1,0,1,7,1,0,1,8,6],[4,8,3,0,3,0,3,5,3,0,3,0],[5,0,5,0,5,9,2,5,0,5,6,7]],needles=[[1,0,1],[3,0,3],[5,0,5]],absent=[254,253,252];
 const matches=(h,n)=>h.map((_,i)=>i).filter(i=>n.every((x,j)=>h[i+j]===x));
 const offsets=hay.map((h,f)=>{const m=matches(h,needles[f]);return [m[0],m[1],matches(h,absent)[0]??-1,h.indexOf(0),h.lastIndexOf(0)];});
 const fixtures=Array.from({length:roles},(_,r)=>Array.from({length:phases},(_,g)=>Array.from({length:contexts},(_,b)=>(r+g+b)%hay.length)));
 const rows={Fixture:fixtures,Offset:fixtures.map(r=>r.map(g=>g.map(f=>offsets[f])))};
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),req=(ok,msg)=>{if(!ok)throw Error(msg)};
 for(const [k,v] of Object.entries(rows))req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);
 const count=roles*phases*contexts;
 const c={Creates:roles-1,Joins:roles-1,MemCalls:count*3,CharCalls:count*2,Hits:count*4,Misses:count,OffsetChecks:count*5,InputChecks:count*5,PeerChecks:count*5,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_memory_search_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostMemorySearchExecuted===false,"host scope");
 for(const k of ["hostMemorySearchVerified","binaryZeroVerified","overlappingMatchesVerified","normalAbsentPatternVerified","firstLastByteVerified","exactOffsetsVerified","ownedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidMemorySearchExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidPointerTested","outOfBoundsTested","emptyNeedleTested","sharedBufferMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed binary search archive");
 req(r.aggregate.run===String(r.run)&&r.aggregate.sourceRevision===r.sourceRevision,"source and run");
 model(r.aggregate,r.selfTest);
}
verify(record);
const bytes=read("./host_memory_search/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-memory-search.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===233,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,hits:record.aggregate.hits,misses:record.aggregate.misses,offsetChecks:record.aggregate.offsetChecks,hostMemorySearchVerified:true,androidMemorySearchExecuted:false}));
