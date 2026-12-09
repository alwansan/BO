import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48362284472.json"));
const expected={
  "run": 48362284472,
  "job": 148511823604,
  "sourceRevision": "0ad7b20dc226c595dd2685fd5cea268f88650682",
  "workflowConclusion": "success",
  "regressionRun": 48362284343,
  "regressionJob": 148511823935,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48355710784,
    "archiveOnly": true,
    "negativeControlsRejected": 307,
    "comparedBytes": 256,
    "ppollCalls": 7,
    "hostPpollHalfcloseVerified": true,
    "androidPpollHalfcloseExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "read",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "pread",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "seek",
        0
      ],
      [
        "snap",
        5
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        6
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        7
      ],
      [
        "read",
        2
      ],
      [
        "snap",
        8
      ]
    ],
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 1898,
    "expectedFullReadbacks": 18,
    "expectedIoctlCalls": 27,
    "expectedPatchCalls": 1,
    "expectedPreadCalls": 1,
    "expectedReadCalls": 3,
    "expectedReadResults": [
      [
        "read",
        0,
        13,
        "7bccc4361db1ba23879bc7c6ccd7ded3f9977d577d4b9e5bfc1d9a86b85c1224"
      ],
      [
        "pread",
        0,
        7,
        "4d5f126b4e523aa3d77eb91888906cbffa7c16b54fe34d6fe7d668478ba732dc"
      ],
      [
        "read",
        1,
        12,
        "ddde5d5f837e826cd86e602d88f55cb3a791af42de545f047de64e00e466d11f"
      ],
      [
        "read",
        2,
        0,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
      ]
    ],
    "expectedSeekCalls": 1,
    "expectedSnapshots": [
      [
        97,
        [
          11,
          11,
          71
        ],
        [
          86,
          86,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        97,
        [
          24,
          24,
          71
        ],
        [
          73,
          73,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        97,
        [
          24,
          24,
          71
        ],
        [
          73,
          73,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        131,
        [
          24,
          24,
          71
        ],
        [
          107,
          107,
          60
        ],
        "2145127df7a17ebf72ad4e6c2b940c38dc6a409cbf55cead5cffbdf80b884484"
      ],
      [
        131,
        [
          24,
          24,
          71
        ],
        [
          107,
          107,
          60
        ],
        "4b48dc118492ebfea43f9b3b7ac2d0e174811a9d8b3618c5bbb3a7b7f24735c9"
      ],
      [
        131,
        [
          40,
          40,
          71
        ],
        [
          91,
          91,
          60
        ],
        "4b48dc118492ebfea43f9b3b7ac2d0e174811a9d8b3618c5bbb3a7b7f24735c9"
      ],
      [
        83,
        [
          40,
          40,
          71
        ],
        [
          43,
          43,
          12
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ],
      [
        83,
        [
          40,
          40,
          83
        ],
        [
          43,
          43,
          0
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ],
      [
        83,
        [
          40,
          40,
          83
        ],
        [
          43,
          43,
          0
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ]
    ],
    "expectedTruncateCalls": 2,
    "fixtureAssertions": 10,
    "hostFileFionreadExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFileFionreadExecuted": false,
    "beyondEofOffsetTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 1898,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "duplicateOffsetSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_regular_file_fionread",
    "exactEofVerified": true,
    "exactPendingVerified": true,
    "extensionAndShrinkVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 18,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFileFionreadVerified": true,
    "hostMachine": "x86_64",
    "independentOffsetsVerified": true,
    "ioctlCalls": 27,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "nonmutatingIoctlVerified": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "read",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "pread",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "seek",
        0
      ],
      [
        "snap",
        5
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        6
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        7
      ],
      [
        "read",
        2
      ],
      [
        "snap",
        8
      ]
    ],
    "observedReadResults": [
      [
        "read",
        0,
        13,
        "7bccc4361db1ba23879bc7c6ccd7ded3f9977d577d4b9e5bfc1d9a86b85c1224"
      ],
      [
        "pread",
        0,
        7,
        "4d5f126b4e523aa3d77eb91888906cbffa7c16b54fe34d6fe7d668478ba732dc"
      ],
      [
        "read",
        1,
        12,
        "ddde5d5f837e826cd86e602d88f55cb3a791af42de545f047de64e00e466d11f"
      ],
      [
        "read",
        2,
        0,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
      ]
    ],
    "observedSnapshots": [
      [
        97,
        [
          11,
          11,
          71
        ],
        [
          86,
          86,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        97,
        [
          24,
          24,
          71
        ],
        [
          73,
          73,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        97,
        [
          24,
          24,
          71
        ],
        [
          73,
          73,
          26
        ],
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        131,
        [
          24,
          24,
          71
        ],
        [
          107,
          107,
          60
        ],
        "2145127df7a17ebf72ad4e6c2b940c38dc6a409cbf55cead5cffbdf80b884484"
      ],
      [
        131,
        [
          24,
          24,
          71
        ],
        [
          107,
          107,
          60
        ],
        "4b48dc118492ebfea43f9b3b7ac2d0e174811a9d8b3618c5bbb3a7b7f24735c9"
      ],
      [
        131,
        [
          40,
          40,
          71
        ],
        [
          91,
          91,
          60
        ],
        "4b48dc118492ebfea43f9b3b7ac2d0e174811a9d8b3618c5bbb3a7b7f24735c9"
      ],
      [
        83,
        [
          40,
          40,
          71
        ],
        [
          43,
          43,
          12
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ],
      [
        83,
        [
          40,
          40,
          83
        ],
        [
          43,
          43,
          0
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ],
      [
        83,
        [
          40,
          40,
          83
        ],
        [
          43,
          43,
          0
        ],
        "16146795d4fdbbc84ff033252c7fb40dbe8d5330558862227e926b1113df8e89"
      ]
    ],
    "outcome": "host_file_fionread_oracle_pass",
    "packageInstallAttempted": false,
    "patchCalls": 1,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "positionedIoPreservedOffsets": true,
    "preadCalls": 1,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "readCalls": 3,
    "run": "48362284472",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "seekCalls": 1,
    "sharedGameplayVerified": false,
    "sourceRevision": "0ad7b20dc226c595dd2685fd5cea268f88650682",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "truncateCalls": 2,
    "unchangedMetadataAndFlagsVerified": true
  },
  "artifact": {
    "id": 16311599401,
    "name": "black-host-file-fionread-aggregate",
    "sizeBytes": 1430,
    "digest": "sha256:b22d2c6d29abe82044e2bfc55dec24e40f6fcf5dea27030cd083b19707eec42c",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "7937817a870c3b03631615ecbbc2065998202a5a",
    "workflow": "341524778ec41b55c1ec58c23772b4e247e70690"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact regular file FIONREAD observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_file_fionread_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===10&&s.oracleSelfTestPassed&&!s.hostFileFionreadExecuted,"scope");
 const actions=[["snap",0],["read",0],["snap",1],["pread",0],["snap",2],["truncate",0],["snap",3],["patch",0],["snap",4],["seek",0],["snap",5],["truncate",1],["snap",6],["read",1],["snap",7],["read",2],["snap",8]];
 const reads=[[0,13,13],[2,12,12],[2,1,0]],sizes=[131,83];
 let image=data(17,97),off=[11,11,71],compared=0;const snapshots=[],results=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===snapshots.length,"snapshot order");snapshots.push([image.length,[...off],off.map(x=>image.length-x),sha(image)]);compared+=2*image.length;}
  else if(kind==="read"){const [slot,request,n]=reads[i],b=image.subarray(off[slot],off[slot]+request);req(b.length===n,"read length");off[slot]+=n;if(slot<2)off[1-slot]=off[slot];results.push([kind,i,n,sha(b)]);compared+=n;}
  else if(kind==="pread"){const b=image.subarray(5,12);results.push([kind,i,b.length,sha(b)]);compared+=b.length;}
  else if(kind==="truncate"){const n=sizes[i];req(off.every(x=>x<=n),"valid offsets");image=n>image.length?Buffer.concat([image,Buffer.alloc(n-image.length)]):image.subarray(0,n);}
  else if(kind==="patch"){data(73,19).copy(image,101);}
  else if(kind==="seek"){off[0]=off[1]=40;}
 }
 for(const [k,v] of Object.entries({Actions:actions,Snapshots:snapshots,ReadResults:results}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"reference "+k);
 for(const [k,v] of Object.entries({IoctlCalls:27,FullReadbacks:18,ComparedBytes:compared,ReadCalls:3,PreadCalls:1,TruncateCalls:2,PatchCalls:1,SeekCalls:1,ClosedDescriptors:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===1898&&eq(snapshots.map(x=>x[2]),[[86,86,26],[73,73,26],[73,73,26],[107,107,60],[107,107,60],[91,91,60],[43,43,12],[43,43,0],[43,43,0]]),"exact totals");
 for(const k of ["androidFileFionreadExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","beyondEofOffsetTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.nonmutatingIoctlVerified,"cleanup and nonmutation");
}
verify(record);
const b=read("./host_file_fionread/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-file-fionread.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===328,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,ioctlCalls:record.aggregate.ioctlCalls,hostFileFionreadVerified:true,androidFileFionreadExecuted:false}));
