import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48300147550.json"));
const expected={
  "run": 48300147550,
  "job": 148289953941,
  "sourceRevision": "fc2283446e543db99e08e6b88e4e289a1f6465c3",
  "workflowConclusion": "success",
  "regressionRun": 48300147647,
  "regressionJob": 148289954757,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48298861541,
    "archiveOnly": true,
    "negativeControlsRejected": 169,
    "comparedBytes": 1320,
    "fullImageReadbacks": 14,
    "hostDup2ReplacementVerified": true,
    "androidDup2ReplacementExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 20,
    "expectedComparedBytes": 1106,
    "expectedDirectoryIdentities": [
      [
        0
      ],
      [
        0
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "expectedFixtureBytes": 201,
    "expectedFullReadbacks": 14,
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ],
      [
        "7b96d2f0f39bebdcb45ce4c78d1d3264437b57742a42485dfc4c876a6ea84d44",
        "7b96d2f0f39bebdcb45ce4c78d1d3264437b57742a42485dfc4c876a6ea84d44",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ]
    ],
    "expectedMissingChecks": [
      0,
      1,
      0,
      2,
      2
    ],
    "expectedRows": [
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
        0,
        1,
        1
      ],
      [
        2,
        2,
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "fixtureAssertions": 14,
    "hostDirfdRenameExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidDirfdRenameExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 20,
    "comparedBytes": 1106,
    "concurrentRenameTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_dirfd_rename",
    "externalNetworkUsed": false,
    "fixtureBytes": 201,
    "fullReadbacks": 14,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDirfdRenameVerified": true,
    "hostMachine": "x86_64",
    "missingChecks": 5,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedDirectoryIdentities": [
      [
        0
      ],
      [
        0
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ],
      [
        "7b96d2f0f39bebdcb45ce4c78d1d3264437b57742a42485dfc4c876a6ea84d44",
        "7b96d2f0f39bebdcb45ce4c78d1d3264437b57742a42485dfc4c876a6ea84d44",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a342676744eff246786eeed1d73bf1f718bb63375673ed7d5e9c79cb12c32225"
      ]
    ],
    "observedMissingChecks": [
      0,
      1,
      0,
      2,
      2
    ],
    "observedRows": [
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
        0,
        1,
        1
      ],
      [
        2,
        2,
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "oldNameReuseIsolationVerified": true,
    "outcome": "host_dirfd_rename_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "relativeCreateVerified": true,
    "relativeUnlinkVerified": true,
    "renameCalls": 1,
    "renamedDirectoryIdentityVerified": true,
    "run": "48300147550",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "fc2283446e543db99e08e6b88e4e289a1f6465c3",
    "stage": "complete",
    "symlinkResolutionTested": false,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unlinkCalls": 1
  },
  "artifact": {
    "id": 16283720192,
    "name": "black-host-dirfd-rename-aggregate",
    "sizeBytes": 1017,
    "digest": "sha256:31ccc6d0c6736f57a676a2f8f565bd4f43e507c63b85396def81ccb8fa0426c7",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "8c49ea88e9557dc3c9699ae75943dced19a68c7f",
    "workflow": "8737906cde2649194d8d699001bbbc18e6da7db3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact directory descriptor observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_dirfd_rename_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostDirfdRenameExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","hostDirfdRenameVerified","oldNameReuseIsolationVerified","relativeCreateVerified","relativeUnlinkVerified","renamedDirectoryIdentityVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidDirfdRenameExecuted","cleanupError","concurrentRenameTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","symlinkResolutionTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const names=new Map([["a",0]]),entries=[new Map([["data",0]])],rows=[],dirs=[],missing=[];
 const entry=(d,n)=>entries[typeof d==="string"?names.get(d):d]?.get(n);
 const snap=(lookups,absent)=>{rows.push(lookups.map(([d,n])=>{const x=entry(d,n);req(x!==undefined,"present");return x;}));for(const [d,n] of absent)req(entry(d,n)===undefined,"absent");missing.push(absent.length);dirs.push(names.has("moved")?[names.get("moved"),...(names.has("a")?[names.get("a")]:[])]:[names.get("a")]);};
 snap([[0,"data"],["a","data"]],[]);names.set("moved",names.get("a"));names.delete("a");
 snap([[0,"data"],["moved","data"]],[["a","data"]]);names.set("a",1);entries.push(new Map([["data",1]]));
 snap([[0,"data"],["moved","data"],[1,"data"],["a","data"]],[]);
 entries[0].set("extra",2);
 snap([[0,"extra"],["moved","extra"],[0,"data"],[1,"data"]],[[1,"extra"],["a","extra"]]);
 entries[names.get("moved")].delete("extra");
 snap([[0,"data"],[1,"data"]],[[0,"extra"],["moved","extra"]]);
 const lengths=[97,61,43],seeds=[17,59,113],hashes=rows.map(row=>row.map(i=>sha(Buffer.from(Array.from({length:lengths[i]},(_,k)=>(seeds[i]+31*k)%251+1)))));
 const compared=rows.flat().reduce((n,i)=>n+lengths[i],0),full=rows.flat().length;
 req(eq(a.observedRows,rows)&&eq(s.expectedRows,rows)&&eq(a.observedDirectoryIdentities,dirs)&&eq(s.expectedDirectoryIdentities,dirs)&&eq(a.observedMissingChecks,missing)&&eq(s.expectedMissingChecks,missing),"independent directory model");
 req(eq(a.observedImageSha256,hashes)&&eq(s.expectedImageSha256,hashes),"independent payload digests");
 req(compared===1106&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&full===14&&a.fullReadbacks===full&&s.expectedFullReadbacks===full&&a.missingChecks===missing.reduce((x,y)=>x+y,0)&&a.missingChecks===5,"exact comparison counts");
 req(a.fixtureBytes===201&&s.expectedFixtureBytes===201&&a.closedDescriptors===full+6&&s.expectedClosedDescriptors===20&&a.renameCalls===1&&a.unlinkCalls===1,"retirement and operations");
 req(r.priorArchiveVerification.negativeControlsRejected===169&&r.priorArchiveVerification.androidDup2ReplacementExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_dirfd_rename/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-dirfd-rename.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===155,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,fullReadbacks:record.aggregate.fullReadbacks,hostDirfdRenameVerified:true,androidDirfdRenameExecuted:false}));
