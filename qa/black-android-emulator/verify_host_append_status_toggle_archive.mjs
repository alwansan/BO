import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48368243392.json"));
const expected={
  "run": 48368243392,
  "job": 148533006265,
  "sourceRevision": "396feffa9b1290a5e5cf7632059fcc8944da4233",
  "workflowConclusion": "success",
  "regressionRun": 48368243208,
  "regressionJob": 148533005612,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48365988708,
    "archiveOnly": true,
    "negativeControlsRejected": 245,
    "comparedBytes": 98304,
    "adviceCalls": 2,
    "hostWipeonforkVerified": true,
    "androidWipeonforkExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "toggle",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "write",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "write",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "seek",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "toggle",
        1
      ],
      [
        "snap",
        5
      ],
      [
        "write",
        2
      ],
      [
        "snap",
        6
      ],
      [
        "toggle",
        2
      ],
      [
        "snap",
        7
      ],
      [
        "write",
        3
      ],
      [
        "snap",
        8
      ],
      [
        "write",
        4
      ],
      [
        "snap",
        9
      ],
      [
        "toggle",
        3
      ],
      [
        "snap",
        10
      ],
      [
        "seek",
        1
      ],
      [
        "snap",
        11
      ],
      [
        "write",
        5
      ],
      [
        "snap",
        12
      ]
    ],
    "expectedAppendedBytes": 30,
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 3531,
    "expectedFullReadbacks": 39,
    "expectedOverwrittenBytes": 32,
    "expectedSeekCalls": 2,
    "expectedSeeks": [
      [
        1,
        19
      ],
      [
        2,
        5
      ]
    ],
    "expectedSetflCalls": 4,
    "expectedSnapshots": [
      [
        73,
        [
          7,
          7,
          41
        ],
        [
          0,
          0,
          0
        ],
        "9779f7af36ee6887d2afe82b241383ce9ad7e719719f21148095e172f3fb65a1"
      ],
      [
        73,
        [
          7,
          7,
          41
        ],
        [
          1,
          1,
          0
        ],
        "9779f7af36ee6887d2afe82b241383ce9ad7e719719f21148095e172f3fb65a1"
      ],
      [
        86,
        [
          86,
          86,
          41
        ],
        [
          1,
          1,
          0
        ],
        "085fbda3d87d8e7265566276bdf2407c973b5bfd87cecbd41c8fbef65d988a21"
      ],
      [
        86,
        [
          86,
          86,
          50
        ],
        [
          1,
          1,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          19,
          19,
          50
        ],
        [
          1,
          1,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          19,
          19,
          50
        ],
        [
          0,
          0,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          30,
          30,
          50
        ],
        [
          0,
          0,
          0
        ],
        "c9ce6e3e21889110968a4a178b6a87dce7bac63185549cd5e98ccb71b09895a9"
      ],
      [
        86,
        [
          30,
          30,
          50
        ],
        [
          0,
          0,
          1
        ],
        "c9ce6e3e21889110968a4a178b6a87dce7bac63185549cd5e98ccb71b09895a9"
      ],
      [
        103,
        [
          30,
          30,
          103
        ],
        [
          0,
          0,
          1
        ],
        "4966275c8bb6b3cb043af60a28c4fe36ead22b629ee7ce6c095483993e44bf08"
      ],
      [
        103,
        [
          37,
          37,
          103
        ],
        [
          0,
          0,
          1
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          103
        ],
        [
          0,
          0,
          0
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          5
        ],
        [
          0,
          0,
          0
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          10
        ],
        [
          0,
          0,
          0
        ],
        "5c1c2703d3804d126350b5287680aafe69dba055542f88f9d155da202e5f03fd"
      ]
    ],
    "expectedToggles": [
      [
        1,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        1
      ],
      [
        2,
        0
      ]
    ],
    "expectedWriteCalls": 6,
    "expectedWrites": [
      [
        0,
        73,
        13,
        1
      ],
      [
        2,
        41,
        9,
        0
      ],
      [
        1,
        19,
        11,
        0
      ],
      [
        2,
        86,
        17,
        1
      ],
      [
        0,
        30,
        7,
        0
      ],
      [
        2,
        5,
        5,
        0
      ]
    ],
    "expectedWrittenBytes": 62,
    "fixtureAssertions": 12,
    "hostAppendStatusToggleExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidAppendStatusToggleExecuted": false,
    "appendAfterEnableVerified": true,
    "appendAtomicityUnderConcurrencyTested": false,
    "appendedBytes": 30,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 3531,
    "concurrentWritesTested": false,
    "crashPersistenceTested": false,
    "deniedOperationsTested": false,
    "duplicateStatusSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_append_status_toggle",
    "exactWritePositionsVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 39,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostAppendStatusToggleVerified": true,
    "hostMachine": "x86_64",
    "independentStatusIsolationVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "toggle",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "write",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "write",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "seek",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "toggle",
        1
      ],
      [
        "snap",
        5
      ],
      [
        "write",
        2
      ],
      [
        "snap",
        6
      ],
      [
        "toggle",
        2
      ],
      [
        "snap",
        7
      ],
      [
        "write",
        3
      ],
      [
        "snap",
        8
      ],
      [
        "write",
        4
      ],
      [
        "snap",
        9
      ],
      [
        "toggle",
        3
      ],
      [
        "snap",
        10
      ],
      [
        "seek",
        1
      ],
      [
        "snap",
        11
      ],
      [
        "write",
        5
      ],
      [
        "snap",
        12
      ]
    ],
    "observedSeeks": [
      [
        1,
        19
      ],
      [
        2,
        5
      ]
    ],
    "observedSnapshots": [
      [
        73,
        [
          7,
          7,
          41
        ],
        [
          0,
          0,
          0
        ],
        "9779f7af36ee6887d2afe82b241383ce9ad7e719719f21148095e172f3fb65a1"
      ],
      [
        73,
        [
          7,
          7,
          41
        ],
        [
          1,
          1,
          0
        ],
        "9779f7af36ee6887d2afe82b241383ce9ad7e719719f21148095e172f3fb65a1"
      ],
      [
        86,
        [
          86,
          86,
          41
        ],
        [
          1,
          1,
          0
        ],
        "085fbda3d87d8e7265566276bdf2407c973b5bfd87cecbd41c8fbef65d988a21"
      ],
      [
        86,
        [
          86,
          86,
          50
        ],
        [
          1,
          1,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          19,
          19,
          50
        ],
        [
          1,
          1,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          19,
          19,
          50
        ],
        [
          0,
          0,
          0
        ],
        "7ae45fc4007455da996d6206f33bb04d71b19e3fdddf400b069ca52eb0b036af"
      ],
      [
        86,
        [
          30,
          30,
          50
        ],
        [
          0,
          0,
          0
        ],
        "c9ce6e3e21889110968a4a178b6a87dce7bac63185549cd5e98ccb71b09895a9"
      ],
      [
        86,
        [
          30,
          30,
          50
        ],
        [
          0,
          0,
          1
        ],
        "c9ce6e3e21889110968a4a178b6a87dce7bac63185549cd5e98ccb71b09895a9"
      ],
      [
        103,
        [
          30,
          30,
          103
        ],
        [
          0,
          0,
          1
        ],
        "4966275c8bb6b3cb043af60a28c4fe36ead22b629ee7ce6c095483993e44bf08"
      ],
      [
        103,
        [
          37,
          37,
          103
        ],
        [
          0,
          0,
          1
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          103
        ],
        [
          0,
          0,
          0
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          5
        ],
        [
          0,
          0,
          0
        ],
        "02c24b9a8dc4fd14fb9cbb479dde64421fa97b6918b7123fc3106848faf3f2bc"
      ],
      [
        103,
        [
          37,
          37,
          10
        ],
        [
          0,
          0,
          0
        ],
        "5c1c2703d3804d126350b5287680aafe69dba055542f88f9d155da202e5f03fd"
      ]
    ],
    "observedToggles": [
      [
        1,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        1
      ],
      [
        2,
        0
      ]
    ],
    "observedWrites": [
      [
        0,
        73,
        13,
        1
      ],
      [
        2,
        41,
        9,
        0
      ],
      [
        1,
        19,
        11,
        0
      ],
      [
        2,
        86,
        17,
        1
      ],
      [
        0,
        30,
        7,
        0
      ],
      [
        2,
        5,
        5,
        0
      ]
    ],
    "ordinaryOverwriteAfterDisableVerified": true,
    "outcome": "host_append_status_toggle_oracle_pass",
    "overwrittenBytes": 32,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "positionedWriteTested": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48368243392",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "seekCalls": 2,
    "setflCalls": 4,
    "sharedGameplayVerified": false,
    "sourceRevision": "396feffa9b1290a5e5cf7632059fcc8944da4233",
    "stage": "complete",
    "statusChangePreservesOffsetsVerified": true,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedFileIdentityVerified": true,
    "unchangedOtherFlagsVerified": true,
    "writeCalls": 6,
    "writtenBytes": 62
  },
  "artifact": {
    "id": 16316855260,
    "name": "black-host-append-status-toggle-aggregate",
    "sizeBytes": 1524,
    "digest": "sha256:6755779288fac1fcb741dde70909529eb14845914bc745d8205a36c940d81948",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "4ec878a48da5c9d96b868b2300533cee97d2006f",
    "workflow": "6bb8d29c827ec0d262eb208dc3e49cfa93099eff"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact append status toggle observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_append_status_toggle_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostAppendStatusToggleExecuted,"scope");
 const toggles=[[1,1],[0,0],[2,1],[2,0]],writes=[[0,17,13],[2,29,9],[1,43,11],[2,59,17],[0,71,7],[2,83,5]],seeks=[[1,19],[2,5]];
 const actions=[["snap",0],["toggle",0],["snap",1],["write",0],["snap",2],["write",1],["snap",3],["seek",0],["snap",4],["toggle",1],["snap",5],["write",2],["snap",6],["toggle",2],["snap",7],["write",3],["snap",8],["write",4],["snap",9],["toggle",3],["snap",10],["seek",1],["snap",11],["write",5],["snap",12]];
 let image=data(101,73),off=[7,7,41],ap=[0,0,0],compared=0,appended=0,overwritten=0;const rows=[],placements=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===rows.length,"snapshot order");rows.push([image.length,[...off],[...ap],sha(image)]);compared+=3*image.length;}
  else if(kind==="toggle"){const [slot,value]=toggles[i];req(ap[slot]!==value,"positive transition");ap[slot]=value;if(slot<2)ap[1-slot]=value;}
  else if(kind==="seek"){const [slot,pos]=seeks[i];off[slot]=pos;if(slot<2)off[1-slot]=pos;}
  else {const [slot,seed,n]=writes[i],start=ap[slot]?image.length:off[slot];req(start<=image.length,"valid position");const extension=Math.max(0,start+n-image.length);appended+=extension;overwritten+=n-extension;if(extension)image=Buffer.concat([image,Buffer.alloc(extension)]);data(seed,n).copy(image,start);off[slot]=start+n;if(slot<2)off[1-slot]=off[slot];placements.push([slot,start,n,ap[slot]]);}
 }
 for(const [k,v] of Object.entries({Actions:actions,Toggles:toggles,Writes:placements,Seeks:seeks,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"reference "+k);
 for(const [k,v] of Object.entries({SetflCalls:4,WriteCalls:6,SeekCalls:2,FullReadbacks:39,ComparedBytes:compared,WrittenBytes:appended+overwritten,AppendedBytes:appended,OverwrittenBytes:overwritten,ClosedDescriptors:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===3531&&appended===30&&overwritten===32&&eq(placements.map(x=>x[1]),[73,41,19,86,30,5]),"exact totals");
 for(const k of ["androidAppendStatusToggleExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","concurrentWritesTested","appendAtomicityUnderConcurrencyTested","positionedWriteTested","crashPersistenceTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.duplicateStatusSharingVerified&&a.independentStatusIsolationVerified&&a.statusChangePreservesOffsetsVerified,"cleanup and status sharing");
}
verify(record);
const b=read("./host_append_status_toggle/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-append-status-toggle.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===466,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,setflCalls:record.aggregate.setflCalls,hostAppendStatusToggleVerified:true,androidAppendStatusToggleExecuted:false}));
