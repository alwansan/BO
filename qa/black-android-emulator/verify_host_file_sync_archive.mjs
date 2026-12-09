import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48378281215.json"));
const expected={
  "run": 48378281215,
  "job": 148568928692,
  "sourceRevision": "1a3003d770fcbf3ed598e11347a59f2d29eb6c4f",
  "workflowConclusion": "success",
  "regressionRun": 48378281066,
  "regressionJob": 148568927724,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48376218393,
    "archiveOnly": true,
    "negativeControlsRejected": 326,
    "comparedBytes": 3047,
    "setfdCalls": 8,
    "hostDescriptorFlagVerified": true,
    "androidDescriptorFlagExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "sync",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "sync",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "sync",
        2
      ],
      [
        "snap",
        5
      ],
      [
        "rename",
        0
      ],
      [
        "sync",
        3
      ],
      [
        "snap",
        6
      ],
      [
        "patch",
        1
      ],
      [
        "sync",
        4
      ],
      [
        "snap",
        7
      ],
      [
        "sync",
        5
      ],
      [
        "snap",
        8
      ]
    ],
    "expectedClosedDescriptors": 12,
    "expectedComparedBytes": 3615,
    "expectedDataSyncCalls": 2,
    "expectedDirectorySyncCalls": 2,
    "expectedFileSyncCalls": 2,
    "expectedFreshOpens": 9,
    "expectedFullReadbacks": 27,
    "expectedPatchBytes": 40,
    "expectedPatchCalls": 2,
    "expectedPatches": [
      [
        1,
        97,
        31,
        53
      ],
      [
        0,
        136,
        9,
        89
      ]
    ],
    "expectedRenameCalls": 1,
    "expectedSnapshots": [
      [
        0,
        97,
        0,
        [
          11,
          29
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        97,
        0,
        [
          11,
          29
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        128,
        0,
        [
          11,
          29
        ],
        "f79ec0c7eeed9150b3e181c84e31901aa0cf3d323b3c9dfbc87072c690f31cb9"
      ],
      [
        0,
        128,
        0,
        [
          11,
          29
        ],
        "f79ec0c7eeed9150b3e181c84e31901aa0cf3d323b3c9dfbc87072c690f31cb9"
      ],
      [
        0,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        0,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        1,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        1,
        151,
        14,
        [
          11,
          29
        ],
        "093fce9b58486bb52de99000f20d98c658355a4a84c1b716cd8c71385ac2e1a4"
      ],
      [
        1,
        151,
        14,
        [
          11,
          29
        ],
        "093fce9b58486bb52de99000f20d98c658355a4a84c1b716cd8c71385ac2e1a4"
      ]
    ],
    "expectedSyncs": [
      [
        "data",
        0
      ],
      [
        "data",
        1
      ],
      [
        "file",
        0
      ],
      [
        "directory",
        0
      ],
      [
        "file",
        1
      ],
      [
        "directory",
        0
      ]
    ],
    "expectedTruncateCalls": 1,
    "fixtureAssertions": 12,
    "hostFileSyncExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFileSyncExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 12,
    "comparedBytes": 3615,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "dataSyncCalls": 2,
    "dataSyncSuccessVerified": true,
    "deniedOperationsTested": false,
    "directorySyncCalls": 2,
    "directorySyncSuccessVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_file_sync",
    "exactFreshReadbacksVerified": true,
    "externalNetworkUsed": false,
    "fileSyncCalls": 2,
    "fileSyncSuccessVerified": true,
    "filesystemWideSyncTested": false,
    "freshOpens": 9,
    "fullReadbacks": 27,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFileSyncVerified": true,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "sync",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "sync",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "sync",
        2
      ],
      [
        "snap",
        5
      ],
      [
        "rename",
        0
      ],
      [
        "sync",
        3
      ],
      [
        "snap",
        6
      ],
      [
        "patch",
        1
      ],
      [
        "sync",
        4
      ],
      [
        "snap",
        7
      ],
      [
        "sync",
        5
      ],
      [
        "snap",
        8
      ]
    ],
    "observedPatches": [
      [
        1,
        97,
        31,
        53
      ],
      [
        0,
        136,
        9,
        89
      ]
    ],
    "observedSnapshots": [
      [
        0,
        97,
        0,
        [
          11,
          29
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        97,
        0,
        [
          11,
          29
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        128,
        0,
        [
          11,
          29
        ],
        "f79ec0c7eeed9150b3e181c84e31901aa0cf3d323b3c9dfbc87072c690f31cb9"
      ],
      [
        0,
        128,
        0,
        [
          11,
          29
        ],
        "f79ec0c7eeed9150b3e181c84e31901aa0cf3d323b3c9dfbc87072c690f31cb9"
      ],
      [
        0,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        0,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        1,
        151,
        23,
        [
          11,
          29
        ],
        "bc4e52e937b2a624708ac0dc6872449e9324b24cbfea2b669f5d19377351f632"
      ],
      [
        1,
        151,
        14,
        [
          11,
          29
        ],
        "093fce9b58486bb52de99000f20d98c658355a4a84c1b716cd8c71385ac2e1a4"
      ],
      [
        1,
        151,
        14,
        [
          11,
          29
        ],
        "093fce9b58486bb52de99000f20d98c658355a4a84c1b716cd8c71385ac2e1a4"
      ]
    ],
    "observedSyncs": [
      [
        "data",
        0
      ],
      [
        "data",
        1
      ],
      [
        "file",
        0
      ],
      [
        "directory",
        0
      ],
      [
        "file",
        1
      ],
      [
        "directory",
        0
      ]
    ],
    "outcome": "host_file_sync_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 40,
    "patchCalls": 2,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalStorageFlushMeasured": false,
    "powerLossTested": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "renameCalls": 1,
    "run": "48378281215",
    "sameObjectAfterRenameVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "1a3003d770fcbf3ed598e11347a59f2d29eb6c4f",
    "stage": "complete",
    "syncNonmutationVerified": true,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "truncateCalls": 1,
    "unchangedOffsetsAndFlagsVerified": true,
    "zeroExtensionVerified": true
  },
  "artifact": {
    "id": 16321277618,
    "name": "black-host-file-sync-aggregate",
    "sizeBytes": 1256,
    "digest": "sha256:4c1a98e063c5ec9503065f1b50a34c867d6631649e8edfd97ef7c083b50f20da",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "3e4377d6c1347036a9212323ca45d427ac8d1ef5",
    "workflow": "e19ca7320c86e8dae4cb72704f524e10ca248cb1"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact owned synchronization observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_file_sync_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostFileSyncExecuted,"scope");
 const syncs=[["data",0],["data",1],["file",0],["directory",0],["file",1],["directory",0]],patches=[[1,97,31,53],[0,136,9,89]];
 const actions=[["snap",0],["sync",0],["snap",1],["patch",0],["snap",2],["sync",1],["snap",3],["truncate",0],["snap",4],["sync",2],["snap",5],["rename",0],["sync",3],["snap",6],["patch",1],["sync",4],["snap",7],["sync",5],["snap",8]];
 let image=data(17,97),name=0,compared=0;const rows=[],calls=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===rows.length,"snapshot order");rows.push([name,image.length,image.reduce((n,v)=>n+Number(v===0),0),[11,29],sha(image)]);compared+=3*image.length;}
  else if(kind==="sync"){calls.push(syncs[i]);}
  else if(kind==="patch"){const [,off,n,seed]=patches[i];req(off<=image.length,"valid patch");if(off+n>image.length)image=Buffer.concat([image,Buffer.alloc(off+n-image.length)]);data(seed,n).copy(image,off);}
  else if(kind==="truncate"){req(image.length===128&&i===0,"positive extension");image=Buffer.concat([image,Buffer.alloc(23)]);}
  else {req(kind==="rename"&&name===0,"owned rename");name=1;}
 }
 for(const [k,v] of Object.entries({Actions:actions,Syncs:calls,Patches:patches,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({DataSyncCalls:2,FileSyncCalls:2,DirectorySyncCalls:2,PatchCalls:2,PatchBytes:40,TruncateCalls:1,RenameCalls:1,FullReadbacks:27,FreshOpens:9,ComparedBytes:compared,ClosedDescriptors:12}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===3615&&eq(rows.map(x=>x[2]),[0,0,0,0,23,23,23,14,14]),"exact totals");
 for(const k of ["androidFileSyncExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","crashPersistenceTested","powerLossTested","physicalStorageFlushMeasured","filesystemWideSyncTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.sameObjectAfterRenameVerified&&a.dataSyncSuccessVerified&&a.fileSyncSuccessVerified&&a.directorySyncSuccessVerified,"cleanup and scope");
}
verify(record);
const b=read("./host_file_sync/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-file-sync.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===314,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,syncCalls:record.aggregate.dataSyncCalls+record.aggregate.fileSyncCalls+record.aggregate.directorySyncCalls,hostFileSyncVerified:true,androidFileSyncExecuted:false}));
