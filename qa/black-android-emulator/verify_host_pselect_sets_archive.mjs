import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48343117073.json"));
const expected={
  "run": 48343117073,
  "job": 148442793084,
  "sourceRevision": "c21312f96dc3ec4b7c5dade846df4beed874fef7",
  "workflowConclusion": "success",
  "regressionRun": 48343116457,
  "regressionJob": 148442791731,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48340958054,
    "archiveOnly": true,
    "negativeControlsRejected": 241,
    "comparedBytes": 671,
    "unnamedCreates": 2,
    "hostTmpfileUnnamedVerified": true,
    "androidTmpfileUnnamedExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "send",
        0
      ],
      [
        "send",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "read",
        2
      ],
      [
        "snap",
        4
      ],
      [
        "send",
        2
      ],
      [
        "send",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "read",
        3
      ],
      [
        "read",
        4
      ],
      [
        "snap",
        6
      ]
    ],
    "expectedClosedSockets": 4,
    "expectedComparedBytes": 320,
    "expectedPayloadBytes": 120,
    "expectedPselectCalls": 7,
    "expectedReadBufferSha256": [
      "3650f855866eb9f42b85a4200dfa93753643b79a9e087035cd54832bae1af1e5",
      "12b3fdf79f05786b0429cbcc1ad4d6e2aa952a88cb29a136daea3ee83be2b18d",
      "842a3f6da2e447a5454c38e82fdb79aa6b65cd0081ce7d4ef4ec9efcf567165b",
      "f78d776b4186ff04f8146c5daa6e2ca7fa450dd3c81e7a299b61f949ed6448c8",
      "f5ce2f7cc6fcfbed60bd5ff26623b268eea395bd03ed43fe9d914a5809859407"
    ],
    "expectedReadCalls": 5,
    "expectedReadSpecs": [
      [
        1,
        11
      ],
      [
        3,
        23
      ],
      [
        1,
        26
      ],
      [
        0,
        19
      ],
      [
        2,
        41
      ]
    ],
    "expectedReadySets": [
      [
        [],
        [],
        []
      ],
      [
        [],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          1,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          1
        ],
        [
          0,
          3
        ],
        []
      ],
      [
        [],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          0,
          2
        ],
        [
          0,
          2
        ],
        []
      ],
      [
        [],
        [],
        []
      ]
    ],
    "expectedRequestedSets": [
      [
        [
          0,
          1,
          2,
          3
        ],
        [],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2
        ],
        [
          0,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          2,
          3
        ],
        [
          0,
          2
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [],
        [
          0,
          1,
          2,
          3
        ]
      ]
    ],
    "expectedReturnCounts": [
      0,
      4,
      6,
      3,
      4,
      4,
      0
    ],
    "expectedSendCalls": 4,
    "expectedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        2,
        59,
        23
      ],
      [
        1,
        113,
        19
      ],
      [
        3,
        149,
        41
      ]
    ],
    "expectedZeroReadyCalls": 2,
    "fixtureAssertions": 14,
    "hostPselectSetsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPselectSetsExecuted": false,
    "blockingWaitTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedSockets": 4,
    "comparedBytes": 320,
    "concurrentMutationTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_pselect_sets",
    "exactSetFilteringVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPselectSetsVerified": true,
    "independentPairReadinessVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "send",
        0
      ],
      [
        "send",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "read",
        2
      ],
      [
        "snap",
        4
      ],
      [
        "send",
        2
      ],
      [
        "send",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "read",
        3
      ],
      [
        "read",
        4
      ],
      [
        "snap",
        6
      ]
    ],
    "observedReadBufferSha256": [
      "3650f855866eb9f42b85a4200dfa93753643b79a9e087035cd54832bae1af1e5",
      "12b3fdf79f05786b0429cbcc1ad4d6e2aa952a88cb29a136daea3ee83be2b18d",
      "842a3f6da2e447a5454c38e82fdb79aa6b65cd0081ce7d4ef4ec9efcf567165b",
      "f78d776b4186ff04f8146c5daa6e2ca7fa450dd3c81e7a299b61f949ed6448c8",
      "f5ce2f7cc6fcfbed60bd5ff26623b268eea395bd03ed43fe9d914a5809859407"
    ],
    "observedReadSpecs": [
      [
        1,
        11
      ],
      [
        3,
        23
      ],
      [
        1,
        26
      ],
      [
        0,
        19
      ],
      [
        2,
        41
      ]
    ],
    "observedReadySets": [
      [
        [],
        [],
        []
      ],
      [
        [],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          1,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          1
        ],
        [
          0,
          3
        ],
        []
      ],
      [
        [],
        [
          0,
          1,
          2,
          3
        ],
        []
      ],
      [
        [
          0,
          2
        ],
        [
          0,
          2
        ],
        []
      ],
      [
        [],
        [],
        []
      ]
    ],
    "observedRequestedSets": [
      [
        [
          0,
          1,
          2,
          3
        ],
        [],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2
        ],
        [
          0,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          2,
          3
        ],
        [
          0,
          2
        ],
        [
          0,
          1,
          2,
          3
        ]
      ],
      [
        [
          0,
          1,
          2,
          3
        ],
        [],
        [
          0,
          1,
          2,
          3
        ]
      ]
    ],
    "observedReturnCounts": [
      0,
      4,
      6,
      3,
      4,
      4,
      0
    ],
    "observedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        2,
        59,
        23
      ],
      [
        1,
        113,
        19
      ],
      [
        3,
        149,
        41
      ]
    ],
    "outcome": "host_pselect_sets_oracle_pass",
    "overlappingReadWriteBitCountVerified": true,
    "packageInstallAttempted": false,
    "partialDrainReadinessVerified": true,
    "payloadBytes": 120,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "pselectCalls": 7,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "readCalls": 5,
    "run": "48343117073",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 4,
    "sharedGameplayVerified": false,
    "signalInterruptionTested": false,
    "signalMaskChanged": false,
    "sourceRevision": "c21312f96dc3ec4b7c5dade846df4beed874fef7",
    "stage": "complete",
    "timeoutDurationMeasured": false,
    "timingPerformanceVerified": false,
    "unchangedFlagsVerified": true,
    "untouchedReadBufferTailsVerified": true,
    "zeroReadyCalls": 2,
    "zeroReadyVerified": true
  },
  "artifact": {
    "id": 16304009071,
    "name": "black-host-pselect-sets-aggregate",
    "sizeBytes": 1341,
    "digest": "sha256:848a5e698c2d962821b7b2291bbb566aac7ae03e02b5f6300c13f6a6a5dbc419",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "b8f465ccf0d844b335067e8d3c8c8698f371f629",
    "workflow": "e0af4bf75a11b110c115ef57f803f98b1ea5aa24"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact pselect observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pselect_sets_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPselectSetsExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","exactSetFilteringVerified","hostPselectSetsVerified","independentPairReadinessVerified","nonRoot","overlappingReadWriteBitCountVerified","partialDrainReadinessVerified","unchangedFlagsVerified","untouchedReadBufferTailsVerified","zeroReadyVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidPselectSetsExecuted","blockingWaitTested","cleanupError","concurrentMutationTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","signalInterruptionTested","signalMaskChanged","timeoutDurationMeasured","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const all=[0,1,2,3],requested=[[all,[],all],[all,all,all],[all,all,all],[[0,1,2],[0,3],all],[all,all,all],[[0,2,3],[0,2],all],[all,[],all]];
 const actions=[["snap",0],["snap",1],["send",0],["send",1],["snap",2],["read",0],["read",1],["snap",3],["read",2],["snap",4],["send",2],["send",3],["snap",5],["read",3],["read",4],["snap",6]];
 const sends=[[0,17,37],[2,59,23],[1,113,19],[3,149,41]],reads=[[1,11],[3,23],[1,26],[0,19],[2,41]];
 const queues=all.map(()=>Buffer.alloc(0)),ready=[],counts=[],hashes=[];let sent=0,received=0;
 for(const [kind,i] of actions){
   if(kind==="send"){const [from,seed,n]=sends[i],peer=from^1;queues[peer]=Buffer.concat([queues[peer],data(seed,n)]);sent+=n;}
   else if(kind==="read"){const [from,n]=reads[i],q=queues[from];req(q.length>=n,"queued data");const buf=Buffer.alloc(64,0xa5);q.copy(buf,0,0,n);queues[from]=q.subarray(n);hashes.push(sha(buf));received+=n;}
   else{const [rr,ww,ee]=requested[i];req(eq(ee,all),"exception interest");const row=[rr.filter(j=>queues[j].length>0),ww,[]];ready.push(row);counts.push(row.flat().length);}
 }
 req(queues.every(q=>q.length===0)&&sent===received&&received===120,"drained");
 for(const [key,value] of Object.entries({Actions:actions,SendSpecs:sends,ReadSpecs:reads,RequestedSets:requested,ReadySets:ready,ReturnCounts:counts,ReadBufferSha256:hashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({PselectCalls:counts.length,ZeroReadyCalls:counts.filter(x=>x===0).length,SendCalls:sends.length,ReadCalls:reads.length,PayloadBytes:received,ComparedBytes:hashes.length*64,ClosedSockets:4})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(eq(counts,[0,4,6,3,4,4,0])&&hashes.length*64===320,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===241&&r.priorArchiveVerification.androidTmpfileUnnamedExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pselect_sets/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pselect-sets.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===393,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,pselectCalls:record.aggregate.pselectCalls,hostPselectSetsVerified:true,androidPselectSetsExecuted:false}));
