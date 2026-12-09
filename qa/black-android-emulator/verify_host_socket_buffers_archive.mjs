import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48384382039.json"));
const expected={
  "run": 48384382039,
  "job": 148590736886,
  "sourceRevision": "31c9cf89156a8cb1d1d0a2e24bb0d0cc2046fb15",
  "workflowConclusion": "success",
  "regressionRun": 48384381465,
  "regressionJob": 148590734311,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48382351757,
    "archiveOnly": true,
    "negativeControlsRejected": 277,
    "comparedBytes": 2496,
    "filesystemViews": 34,
    "hostFilesystemViewsVerified": true,
    "androidFilesystemViewsExecuted": false
  },
  "selfTest": {
    "expectedChanges": [
      [
        1,
        0,
        24576
      ],
      [
        2,
        1,
        8192
      ],
      [
        0,
        1,
        16384
      ],
      [
        2,
        0,
        12288
      ]
    ],
    "expectedClosedSockets": 3,
    "expectedComparedBytes": 190,
    "expectedInitial": [
      [
        0,
        0,
        8192
      ],
      [
        0,
        1,
        12288
      ],
      [
        2,
        0,
        16384
      ],
      [
        2,
        1,
        20480
      ]
    ],
    "expectedMessages": [
      [
        1,
        2,
        37,
        "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d"
      ],
      [
        2,
        0,
        53,
        "e97dc9cc4b50e19dfd0433a7c7f2a853859a794440c722230ac1c4aa5892ffc7"
      ],
      [
        0,
        2,
        71,
        "80be040e56c272c4b424850b5ed3c7624cbd97eabf2db86078226cd5cd0c17ee"
      ],
      [
        2,
        1,
        29,
        "90a03ba5c54bf8d7ba84a149363eae5d1b5dce3c422446390849b43596d03e9b"
      ]
    ],
    "expectedReceiveCalls": 4,
    "expectedSendCalls": 4,
    "expectedSetCalls": 8,
    "expectedSnapshotCount": 5,
    "expectedSnapshotOptionReads": 30,
    "expectedSnapshots": [
      [
        [
          16384,
          24576
        ],
        [
          16384,
          24576
        ],
        [
          32768,
          40960
        ]
      ],
      [
        [
          49152,
          24576
        ],
        [
          49152,
          24576
        ],
        [
          32768,
          40960
        ]
      ],
      [
        [
          49152,
          24576
        ],
        [
          49152,
          24576
        ],
        [
          32768,
          16384
        ]
      ],
      [
        [
          49152,
          32768
        ],
        [
          49152,
          32768
        ],
        [
          32768,
          16384
        ]
      ],
      [
        [
          49152,
          32768
        ],
        [
          49152,
          32768
        ],
        [
          24576,
          16384
        ]
      ]
    ],
    "fixtureAssertions": 12,
    "hostSocketBuffersExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSocketBuffersExecuted": false,
    "capacityLimitMeasured": false,
    "cleanupError": false,
    "closedSockets": 3,
    "comparedBytes": 190,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "doubledBufferValuesVerified": true,
    "duplicateOptionSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_socket_buffers",
    "exactBidirectionalMessagesVerified": true,
    "externalNetworkUsed": false,
    "forceBufferOptionsUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSocketBuffersVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedChanges": [
      [
        1,
        0,
        24576
      ],
      [
        2,
        1,
        8192
      ],
      [
        0,
        1,
        16384
      ],
      [
        2,
        0,
        12288
      ]
    ],
    "observedInitial": [
      [
        0,
        0,
        8192
      ],
      [
        0,
        1,
        12288
      ],
      [
        2,
        0,
        16384
      ],
      [
        2,
        1,
        20480
      ]
    ],
    "observedMessages": [
      [
        1,
        2,
        37,
        "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d"
      ],
      [
        2,
        0,
        53,
        "e97dc9cc4b50e19dfd0433a7c7f2a853859a794440c722230ac1c4aa5892ffc7"
      ],
      [
        0,
        2,
        71,
        "80be040e56c272c4b424850b5ed3c7624cbd97eabf2db86078226cd5cd0c17ee"
      ],
      [
        2,
        1,
        29,
        "90a03ba5c54bf8d7ba84a149363eae5d1b5dce3c422446390849b43596d03e9b"
      ]
    ],
    "observedSnapshots": [
      [
        [
          16384,
          24576
        ],
        [
          16384,
          24576
        ],
        [
          32768,
          40960
        ]
      ],
      [
        [
          49152,
          24576
        ],
        [
          49152,
          24576
        ],
        [
          32768,
          40960
        ]
      ],
      [
        [
          49152,
          24576
        ],
        [
          49152,
          24576
        ],
        [
          32768,
          16384
        ]
      ],
      [
        [
          49152,
          32768
        ],
        [
          49152,
          32768
        ],
        [
          32768,
          16384
        ]
      ],
      [
        [
          49152,
          32768
        ],
        [
          49152,
          32768
        ],
        [
          24576,
          16384
        ]
      ]
    ],
    "outcome": "host_socket_buffers_oracle_pass",
    "packageInstallAttempted": false,
    "peerOptionIsolationVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 4,
    "receiveFlowControlVerified": false,
    "run": "48384382039",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 4,
    "setCalls": 8,
    "sharedGameplayVerified": false,
    "snapshotCount": 5,
    "snapshotOptionReads": 30,
    "sourceRevision": "31c9cf89156a8cb1d1d0a2e24bb0d0cc2046fb15",
    "stage": "complete",
    "systemSocketSettingsChanged": false,
    "timingPerformanceVerified": false,
    "unchangedDescriptorFlagsVerified": true
  },
  "artifact": {
    "id": 16326266365,
    "name": "black-host-socket-buffers-aggregate",
    "sizeBytes": 1162,
    "digest": "sha256:d1a39f907331258a68b523c22f366a1df6520eabab1798bb925db0b02d86fcd6",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "2f5dd74d8fedac3c301e51bdf9c27bef3beda2e5",
    "workflow": "0cd366f35ff8c2508b137555e44a9199c218689e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact socket buffers observation");
 const a=r.aggregate,s=r.selfTest;
 const initial=[[0,0,8192],[0,1,12288],[2,0,16384],[2,1,20480]],changes=[[1,0,24576],[2,1,8192],[0,1,16384],[2,0,12288]],messages=[[1,2,37,17],[2,0,53,53],[0,2,71,89],[2,1,29,131]];
 const values=[[0,0],[0,0],[0,0]];
 function apply([slot,opt,n]){req(n>0&&slot>=0&&slot<=2&&opt>=0&&opt<=1,"positive option");values[slot][opt]=2*n;if(slot<2)values[1-slot][opt]=2*n;}
 for(const row of initial)apply(row);
 const rows=[values.map(x=>[...x])];
 for(const row of changes){apply(row);rows.push(values.map(x=>[...x]));}
 const observed=messages.map(([from,to,n,seed])=>{req((from<2)!==(to<2),"valid direction");return [from,to,n,sha(data(seed,n))];});
 for(const [k,v] of Object.entries({Initial:initial,Changes:changes,Snapshots:rows,Messages:observed}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({SetCalls:initial.length+changes.length,SnapshotCount:rows.length,SnapshotOptionReads:rows.length*6,SendCalls:messages.length,ReceiveCalls:messages.length,ComparedBytes:messages.reduce((n,x)=>n+x[2],0),ClosedSockets:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.comparedBytes===190&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_socket_buffers_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSocketBuffersExecuted,"scope");
 for(const k of ["hostSocketBuffersVerified","doubledBufferValuesVerified","duplicateOptionSharingVerified","peerOptionIsolationVerified","exactBidirectionalMessagesVerified","unchangedDescriptorFlagsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSocketBuffersExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","capacityLimitMeasured","receiveFlowControlVerified","systemSocketSettingsChanged","forceBufferOptionsUsed","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_socket_buffers/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-socket-buffers.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===217,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,snapshotOptionReads:record.aggregate.snapshotOptionReads,hostSocketBuffersVerified:true,androidSocketBuffersExecuted:false}));
