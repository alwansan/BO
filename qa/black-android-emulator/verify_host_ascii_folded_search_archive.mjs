import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48553064641.json"));
const expected={
  "run": 48553064641,
  "job": 149174905413,
  "sourceRevision": "8dc57c330d44f288228cbab7a521df3e55fe6c02",
  "workflowConclusion": "success",
  "regressionRun": 48553064645,
  "regressionJob": 149174905660,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48551248260,
    "archiveOnly": true,
    "negativeControlsRejected": 382,
    "calls": 108,
    "positionChecks": 108,
    "widePositions": 36,
    "hostFirstSetBitVerified": true,
    "androidFirstSetBitExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostAsciiFoldedSearchExecuted": false,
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
    "expectedResultRows": [
      [
        [
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ]
        ],
        [
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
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
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ]
        ]
      ],
      [
        [
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ]
        ],
        [
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ]
        ]
      ]
    ],
    "expectedFull": 36,
    "expectedBounded": 36,
    "expectedSearches": 36,
    "expectedSignChecks": 72,
    "expectedOffsetChecks": 36,
    "expectedFound": 24,
    "expectedAbsent": 12,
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
    "evidenceKind": "host_linux_owned_ascii_folded_search",
    "run": "48553064641",
    "sourceRevision": "8dc57c330d44f288228cbab7a521df3e55fe6c02",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "initialCtypeLocale": "C",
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
    "observedResultRows": [
      [
        [
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ]
        ],
        [
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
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
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ]
        ]
      ],
      [
        [
          [
            1,
            0,
            -1
          ],
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ]
        ],
        [
          [
            -1,
            -1,
            -1
          ],
          [
            1,
            1,
            2
          ],
          [
            1,
            1,
            0
          ],
          [
            0,
            0,
            0
          ],
          [
            -1,
            0,
            2
          ],
          [
            1,
            0,
            -1
          ]
        ]
      ]
    ],
    "full": 36,
    "bounded": 36,
    "searches": 36,
    "signChecks": 72,
    "offsetChecks": 36,
    "found": 24,
    "absent": 12,
    "inputChecks": 36,
    "peerChecks": 36,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "creates": 2,
    "joins": 2,
    "barrierDestroys": 1,
    "hostAsciiFoldedSearchVerified": true,
    "asciiCaseEqualityVerified": true,
    "boundedAndZeroComparisonVerified": true,
    "numericSignVerified": true,
    "firstMatchAndEmptyNeedleVerified": true,
    "ordinaryAbsentVerified": true,
    "guardedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidAsciiFoldedSearchExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidPointersTested": false,
    "unterminatedInputTested": false,
    "localeMutationTested": false,
    "unicodeFoldingTested": false,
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
    "outcome": "host_ascii_folded_search_oracle_pass"
  },
  "artifact": {
    "id": 16409585438,
    "name": "black-host-ascii-folded-search-aggregate",
    "sizeBytes": 959,
    "digest": "sha256:dd70ad495adc1f82d3642a8f2020044fef31efd6b7bb41589f9607a0dd32834d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "b543eb9555246920806ff475318da80f22fa45af",
    "workflow": "d0d6cf85c5eb9559d7fa9c7df934f158381d3144"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function model(r){
 const a=r.aggregate,s=r.selfTest,fixtures=[["AbC","aBc",3],["Alpha","pH",0],["AbD","aBc",2],["aBc","ABCD",4],["zzABab","aB",1],["abc","",2]];
 const sign=(a,b)=>a===b?0:a<b?-1:1;
 const results=fixtures.map(([l,r,b])=>{l=l.toLowerCase();r=r.toLowerCase();return [sign(l,r),sign(l.slice(0,b),r.slice(0,b)),l.indexOf(r)];});
 const rows=Array.from({length:3},(_,i)=>Array.from({length:2},(_,g)=>Array.from({length:6},(_,k)=>{const f=(i+g+k)%6;return {Fixture:f,Result:results[f]};})));
 for(const k of ["Fixture","Result"]){const v=rows.map(i=>i.map(g=>g.map(b=>b[k])));req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);}
 const contexts=36;
 const counts={Creates:2,Joins:2,Full:contexts,Bounded:contexts,Searches:contexts,SignChecks:contexts*2,OffsetChecks:contexts,Found:results.filter(r=>r[2]>=0).length*6,Absent:results.filter(r=>r[2]<0).length*6,InputChecks:contexts,PeerChecks:contexts,Waits:12,SerialReturns:4,Identities:2,BarrierDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===382&&r.priorArchiveVerification.androidFirstSetBitExecuted===false,"regression provenance");
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.initialCtypeLocale==="C"&&a.stage==="complete"&&a.outcome==="host_ascii_folded_search_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostAsciiFoldedSearchExecuted===false,"host scope");
 for(const k of ["hostAsciiFoldedSearchVerified","asciiCaseEqualityVerified","boundedAndZeroComparisonVerified","numericSignVerified","firstMatchAndEmptyNeedleVerified","ordinaryAbsentVerified","guardedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidAsciiFoldedSearchExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidPointersTested","unterminatedInputTested","localeMutationTested","unicodeFoldingTested","sharedMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
 req(r.artifact.metadataAndUploadLogAgree===true&&r.artifact.independentlyDownloadedAndHashed===false,"artifact scope");
}
function verify(r){req(eq(r,expected),"exact observed ASCII folded search archive");model(r);}
verify(record);
const bytes=read("./host_ascii_folded_search/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-ascii-folded-search.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===384,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,full:record.aggregate.full,bounded:record.aggregate.bounded,searches:record.aggregate.searches,signChecks:record.aggregate.signChecks,offsetChecks:record.aggregate.offsetChecks,hostAsciiFoldedSearchVerified:true,androidAsciiFoldedSearchExecuted:false}));
