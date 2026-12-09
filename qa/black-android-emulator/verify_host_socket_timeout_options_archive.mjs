import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48409424480.json"));
const expected={
  "run": 48409424480,
  "job": 148680590277,
  "sourceRevision": "501aad57ccc02cf5076dfbd48b21627cf2aedf17",
  "workflowConclusion": "success",
  "regressionRun": 48409424292,
  "regressionJob": 148680590006,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48407464592,
    "archiveOnly": true,
    "negativeControlsRejected": 167,
    "setCalls": 3,
    "workerViews": 4,
    "parentViews": 5,
    "hostThreadAffinityVerified": true,
    "androidThreadAffinityExecuted": false
  },
  "selfTest": {
    "expectedAliasChecks": 18,
    "expectedClosedSockets": 3,
    "expectedComparedBytes": 221,
    "expectedMessages": [
      [
        0,
        1,
        11,
        17,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        1,
        0,
        13,
        36,
        "f6202e72bd45bc228cdead9cebfdf8a37a72ad9216d005b9cc43a7ac72b4bd99"
      ],
      [
        2,
        1,
        17,
        55,
        "b18ee3317f6c10d15624e5dd7a8fa4625f67e3a4960be9fd3f75045b92245c3e"
      ],
      [
        1,
        2,
        19,
        74,
        "5f84e5cd55e73a42de1618142e9fd3753df51c5c914548c7b8d3da92abaf50ba"
      ],
      [
        0,
        1,
        23,
        93,
        "3d6bdf3a518aee0cd80deaa95231165ce3fdbe7a3b5351622dd8eb0e5f42bd71"
      ],
      [
        1,
        0,
        29,
        112,
        "cb20d357b9f17451fef79e6471d90d781b653fab77fc75411fd4b086bf8b7100"
      ],
      [
        2,
        1,
        31,
        131,
        "64c49f0c2a483249017c4a8e7743dd9eb7b2d70771270026c3093a91a5f95748"
      ],
      [
        1,
        2,
        37,
        150,
        "b01d0fc748df39fd94a974f2677412c0878e12aae2432ba51c6392c9fe15cad5"
      ],
      [
        0,
        1,
        41,
        169,
        "949a90a8d13bb5b8179df28ef1c92b3013c25e782b68408082f400759c46d98f"
      ]
    ],
    "expectedOptionReads": 54,
    "expectedPeerIsolationChecks": 9,
    "expectedPlan": [
      [
        0,
        0,
        1
      ],
      [
        2,
        1,
        2
      ],
      [
        1,
        0,
        3
      ],
      [
        1,
        1,
        4
      ],
      [
        2,
        0,
        0
      ],
      [
        0,
        1,
        0
      ],
      [
        1,
        0,
        0
      ],
      [
        1,
        1,
        0
      ]
    ],
    "expectedReceiveCalls": 9,
    "expectedRows": [
      [
        [
          0,
          0
        ],
        [
          0,
          0
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          1,
          0
        ],
        [
          0,
          0
        ],
        [
          1,
          0
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          0,
          0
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
          3,
          0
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
          3,
          4
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          0,
          2
        ],
        [
          3,
          4
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          3,
          4
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          4
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          0
        ],
        [
          0,
          0
        ]
      ]
    ],
    "expectedSendCalls": 9,
    "expectedSetCalls": 8,
    "expectedSnapshots": 9,
    "fixtureAssertions": 12,
    "hostSocketTimeoutOptionsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasChecks": 18,
    "allOwnedObjectsRetired": true,
    "androidSocketTimeoutOptionsExecuted": false,
    "blockingTimeoutBehaviorTested": false,
    "cleanupError": false,
    "closedSockets": 3,
    "comparedBytes": 221,
    "concurrentMutationTested": false,
    "defaultOptionsRestoredVerified": true,
    "deniedOperationsTested": false,
    "duplicatedDescriptorOptionSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_socket_timeout_options",
    "exactBidirectionalDatagramsVerified": true,
    "exactTimeoutOptionsVerified": true,
    "externalNetworkUsed": false,
    "globalSocketSettingsChanged": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSocketTimeoutOptionsVerified": true,
    "independentSendReceiveOptionsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedMessages": [
      [
        0,
        1,
        11,
        17,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        1,
        0,
        13,
        36,
        "f6202e72bd45bc228cdead9cebfdf8a37a72ad9216d005b9cc43a7ac72b4bd99"
      ],
      [
        2,
        1,
        17,
        55,
        "b18ee3317f6c10d15624e5dd7a8fa4625f67e3a4960be9fd3f75045b92245c3e"
      ],
      [
        1,
        2,
        19,
        74,
        "5f84e5cd55e73a42de1618142e9fd3753df51c5c914548c7b8d3da92abaf50ba"
      ],
      [
        0,
        1,
        23,
        93,
        "3d6bdf3a518aee0cd80deaa95231165ce3fdbe7a3b5351622dd8eb0e5f42bd71"
      ],
      [
        1,
        0,
        29,
        112,
        "cb20d357b9f17451fef79e6471d90d781b653fab77fc75411fd4b086bf8b7100"
      ],
      [
        2,
        1,
        31,
        131,
        "64c49f0c2a483249017c4a8e7743dd9eb7b2d70771270026c3093a91a5f95748"
      ],
      [
        1,
        2,
        37,
        150,
        "b01d0fc748df39fd94a974f2677412c0878e12aae2432ba51c6392c9fe15cad5"
      ],
      [
        0,
        1,
        41,
        169,
        "949a90a8d13bb5b8179df28ef1c92b3013c25e782b68408082f400759c46d98f"
      ]
    ],
    "observedPlan": [
      [
        0,
        0,
        1
      ],
      [
        2,
        1,
        2
      ],
      [
        1,
        0,
        3
      ],
      [
        1,
        1,
        4
      ],
      [
        2,
        0,
        0
      ],
      [
        0,
        1,
        0
      ],
      [
        1,
        0,
        0
      ],
      [
        1,
        1,
        0
      ]
    ],
    "observedRows": [
      [
        [
          0,
          0
        ],
        [
          0,
          0
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          1,
          0
        ],
        [
          0,
          0
        ],
        [
          1,
          0
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          0,
          0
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
          3,
          0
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
          3,
          4
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          0,
          2
        ],
        [
          3,
          4
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          3,
          4
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          4
        ],
        [
          0,
          0
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          0
        ],
        [
          0,
          0
        ]
      ]
    ],
    "optionReads": 54,
    "outcome": "host_socket_timeout_options_oracle_pass",
    "packageInstallAttempted": false,
    "peerIsolationChecks": 9,
    "peerOptionIsolationVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 9,
    "run": "48409424480",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 9,
    "setCalls": 8,
    "sharedGameplayVerified": false,
    "snapshots": 9,
    "sourceRevision": "501aad57ccc02cf5076dfbd48b21627cf2aedf17",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedIdentityFlagsVerified": true
  },
  "artifact": {
    "id": 16338160134,
    "name": "black-host-socket-timeout-options-aggregate",
    "sizeBytes": 1426,
    "digest": "sha256:99741a5e7a0e472a7adb364c180b8a06348a7b696b8029122705a09772f594e8",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "260a8437df1ed88b60e6ad234b8650865d6a34f6",
    "workflow": "e998424e46359c244de15c357640efacd73ee26e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact socket timeout options observation");
 const a=r.aggregate,s=r.selfTest;
 const plan=[[0,0,1],[2,1,2],[1,0,3],[1,1,4],[2,0,0],[0,1,0],[1,0,0],[1,1,0]];
 const lengths=[11,13,17,19,23,29,31,37,41],states=[[0,0],[0,0]],rows=[],messages=[];
 for(let i=0;i<=plan.length;i++){
  if(i){const [slot,opt,seconds]=plan[i-1];states[slot===2?0:slot][opt]=seconds;}
  rows.push([[...states[0]],[...states[1]],[...states[0]]]);
  const [sender,receiver]=[[0,1],[1,0],[2,1],[1,2]][i%4],n=lengths[i],seed=17+19*i;
  messages.push([sender,receiver,n,seed,sha(data(seed,n))]);
 }
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows,Messages:messages}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=rows.length;
 for(const [k,v] of Object.entries({SetCalls:n-1,Snapshots:n,OptionReads:6*n,AliasChecks:2*n,PeerIsolationChecks:n,SendCalls:n,ReceiveCalls:n,ComparedBytes:lengths.reduce((t,x)=>t+x,0),ClosedSockets:3}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(n===9&&a.comparedBytes===221&&eq(rows[0],rows.at(-1))&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_socket_timeout_options_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSocketTimeoutOptionsExecuted,"scope");
 for(const k of ["hostSocketTimeoutOptionsVerified","exactTimeoutOptionsVerified","independentSendReceiveOptionsVerified","duplicatedDescriptorOptionSharingVerified","peerOptionIsolationVerified","defaultOptionsRestoredVerified","unchangedIdentityFlagsVerified","exactBidirectionalDatagramsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSocketTimeoutOptionsExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","blockingTimeoutBehaviorTested","globalSocketSettingsChanged","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_socket_timeout_options/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-socket-timeout-options.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===328,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,optionReads:record.aggregate.optionReads,comparedBytes:record.aggregate.comparedBytes,hostSocketTimeoutOptionsVerified:true,androidSocketTimeoutOptionsExecuted:false}));
