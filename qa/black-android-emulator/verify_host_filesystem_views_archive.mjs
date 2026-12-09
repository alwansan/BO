import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48382351757.json"));
const expected={
  "run": 48382351757,
  "job": 148583499542,
  "sourceRevision": "eef9efaa6954df4efdbf1a6b7ee24b7579980d25",
  "workflowConclusion": "success",
  "regressionRun": 48382351690,
  "regressionJob": 148583499376,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48380312653,
    "archiveOnly": true,
    "negativeControlsRejected": 279,
    "comparedBytes": 4152,
    "adviceCalls": 6,
    "hostFileAdviceVerified": true,
    "androidFileAdviceExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "truncate",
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
        "rename",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "unlink",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        5
      ]
    ],
    "expectedClosedDescriptors": 4,
    "expectedComparedBytes": 2496,
    "expectedDescriptorViews": 24,
    "expectedFilesystemViews": 34,
    "expectedFullReadbacks": 18,
    "expectedPatch": [
      2,
      113,
      19,
      53
    ],
    "expectedPatchBytes": 19,
    "expectedPatchCalls": 1,
    "expectedPathViews": 10,
    "expectedRenameCalls": 1,
    "expectedSnapshots": [
      [
        0,
        1,
        97,
        0,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        1,
        151,
        54,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "3e26df2ba505b613e6de79904905370cf1dcdaf276fb091b71182e213557bb29"
      ],
      [
        0,
        1,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        1,
        1,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        -1,
        0,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        1,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        -1,
        0,
        131,
        16,
        [
          11,
          11,
          29
        ],
        4,
        1,
        "9e5ac9b215ffafae60b08d022d75e3d3ee1958b281dab027640bb54da9734d10"
      ]
    ],
    "expectedTruncateCalls": 2,
    "expectedTruncates": [
      [
        1,
        151
      ],
      [
        0,
        131
      ]
    ],
    "expectedUnlinkCalls": 1,
    "expectedUnlinkedDescriptorViews": 6,
    "fixtureAssertions": 12,
    "hostFilesystemViewsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFilesystemViewsExecuted": false,
    "blockBytes": 4096,
    "capacityBoundsVerified": true,
    "cleanupError": false,
    "closedDescriptors": 4,
    "comparedBytes": 2496,
    "concurrentMutationTested": false,
    "crossFilesystemTested": false,
    "deniedOperationsTested": false,
    "descriptorPathAgreementVerified": true,
    "descriptorViews": 24,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_filesystem_views",
    "exactContentVerified": true,
    "externalNetworkUsed": false,
    "filesystemViews": 34,
    "fragmentBytes": 4096,
    "freeSpaceStabilityRequired": false,
    "fullReadbacks": 18,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFilesystemViewsVerified": true,
    "hostMachine": "x86_64",
    "mountSettingsChanged": false,
    "nameMax": 255,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "truncate",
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
        "rename",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "unlink",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        5
      ]
    ],
    "observedPatch": [
      2,
      113,
      19,
      53
    ],
    "observedSnapshots": [
      [
        0,
        1,
        97,
        0,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        0,
        1,
        151,
        54,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "3e26df2ba505b613e6de79904905370cf1dcdaf276fb091b71182e213557bb29"
      ],
      [
        0,
        1,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        1,
        1,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        2,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        -1,
        0,
        151,
        35,
        [
          11,
          11,
          29
        ],
        4,
        1,
        "97e8f9b4630ce947afacfa05f44dd807ec9bdde371c27fe16c595c3155c42b11"
      ],
      [
        -1,
        0,
        131,
        16,
        [
          11,
          11,
          29
        ],
        4,
        1,
        "9e5ac9b215ffafae60b08d022d75e3d3ee1958b281dab027640bb54da9734d10"
      ]
    ],
    "observedTruncates": [
      [
        1,
        151
      ],
      [
        0,
        131
      ]
    ],
    "openUnlinkedFilesystemViewsVerified": true,
    "openUnlinkedShrinkVerified": true,
    "outcome": "host_filesystem_views_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 19,
    "patchCalls": 1,
    "pathViews": 10,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "quotaChanged": false,
    "rawCapacityRetained": false,
    "rawDescriptorsRetained": false,
    "rawFilesystemIdRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "renameCalls": 1,
    "run": "48382351757",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "eef9efaa6954df4efdbf1a6b7ee24b7579980d25",
    "stableGeometryAgreementVerified": true,
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "truncateCalls": 2,
    "unchangedOffsetsFlagsVerified": true,
    "unlinkCalls": 1,
    "unlinkedDescriptorViews": 6
  },
  "artifact": {
    "id": 16325340572,
    "name": "black-host-filesystem-views-aggregate",
    "sizeBytes": 1282,
    "digest": "sha256:afa17f37036bea2ace5931edf48873eef82568add900ffb4cffd0715a26f72bf",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "2535e1d58aef69395890b84809162e3805bc232c",
    "workflow": "fb2323fb1f2e99c56da3aa4241a70b0bc6c21b5b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact filesystem views observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_filesystem_views_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostFilesystemViewsExecuted,"scope");
 const patch=[2,113,19,53],truncates=[[1,151],[0,131]],actions=[["snap",0],["truncate",0],["snap",1],["patch",0],["snap",2],["rename",0],["snap",3],["unlink",0],["snap",4],["truncate",1],["snap",5]];
 let image=data(17,97),name=0,compared=0,paths=0,unlinked=0;const rows=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===rows.length,"snapshot order");const views=name>=0?2:1;rows.push([name,Number(name>=0),image.length,image.reduce((n,v)=>n+Number(v===0),0),[11,11,29],4,views,sha(image)]);compared+=3*image.length;paths+=views;if(name<0)unlinked+=3;}
  else if(kind==="truncate"){const next=Buffer.alloc(truncates[i][1]);image.copy(next,0,0,Math.min(image.length,next.length));image=next;}
  else if(kind==="patch"){req(patch[1]+patch[2]<=image.length,"valid patch");data(patch[3],patch[2]).copy(image,patch[1]);}
  else if(kind==="rename"){req(name===0,"rename");name=1;}
  else{req(kind==="unlink"&&name===1,"unlink");name=-1;}
 }
 for(const [k,v] of Object.entries({Actions:actions,Patch:patch,Truncates:truncates,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({DescriptorViews:4*rows.length,PathViews:paths,FilesystemViews:4*rows.length+paths,UnlinkedDescriptorViews:unlinked,FullReadbacks:3*rows.length,ComparedBytes:compared,TruncateCalls:2,PatchCalls:1,PatchBytes:19,RenameCalls:1,UnlinkCalls:1,ClosedDescriptors:4}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===2496&&paths===10&&unlinked===6&&a.blockBytes===4096&&a.fragmentBytes===4096&&a.nameMax===255&&eq(rows.map(x=>x[3]),[0,54,35,35,35,16]),"exact totals");
 for(const k of ["androidFilesystemViewsExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","crossFilesystemTested","freeSpaceStabilityRequired","rawCapacityRetained","physicalAllocationMeasured","mountSettingsChanged","quotaChanged","rawFilesystemIdRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.stableGeometryAgreementVerified&&a.capacityBoundsVerified&&a.openUnlinkedFilesystemViewsVerified,"cleanup and scope");
}
verify(record);
const b=read("./host_filesystem_views/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-filesystem-views.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===277,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,filesystemViews:record.aggregate.filesystemViews,hostFilesystemViewsVerified:true,androidFilesystemViewsExecuted:false}));
