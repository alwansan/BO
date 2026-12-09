import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48364043289.json"));
const expected={
  "run": 48364043289,
  "job": 148518063238,
  "sourceRevision": "b1e527ee8b7a7eef3b9b867100d001726d4804d6",
  "workflowConclusion": "success",
  "regressionRun": 48364042880,
  "regressionJob": 148518061842,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48362284472,
    "archiveOnly": true,
    "negativeControlsRejected": 328,
    "comparedBytes": 1898,
    "ioctlCalls": 27,
    "hostFileFionreadVerified": true,
    "androidFileFionreadExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "cwd",
        0
      ],
      [
        "snap",
        0
      ],
      [
        "cwd",
        1
      ],
      [
        "snap",
        1
      ],
      [
        "rename",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "retire",
        0
      ],
      [
        "cwd",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "cwd",
        3
      ],
      [
        "snap",
        4
      ],
      [
        "cwd",
        0
      ],
      [
        "snap",
        5
      ]
    ],
    "expectedClosedDirectoryDescriptors": 5,
    "expectedClosedReadDescriptors": 6,
    "expectedClosedSetupDescriptors": 3,
    "expectedComparedBytes": 260,
    "expectedCwdSlots": [
      0,
      1,
      2,
      3,
      0
    ],
    "expectedEarlyCloses": 1,
    "expectedFchdirCalls": 5,
    "expectedRelativeReads": 6,
    "expectedRenameCalls": 1,
    "expectedSnapshots": [
      [
        0,
        0,
        -1,
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ],
      [
        1,
        1,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        1,
        3,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        2,
        2,
        0,
        61,
        "c18b1607f325ce64a674fa4224c83f5607e11874f6ecb666bcf07775371050cf"
      ],
      [
        1,
        3,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        0,
        0,
        -1,
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ]
    ],
    "fixtureAssertions": 10,
    "hostFchdirCwdExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFchdirCwdExecuted": false,
    "chrootTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDirectoryDescriptors": 5,
    "closedReadDescriptors": 6,
    "closedSetupDescriptors": 3,
    "comparedBytes": 260,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "distinctDirectoriesVerified": true,
    "duplicateFchdirVerified": true,
    "earlyCloses": 1,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_fchdir_cwd",
    "exactCwdIdentityVerified": true,
    "exactMarkerEofVerified": true,
    "externalNetworkUsed": false,
    "fchdirCalls": 5,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFchdirCwdVerified": true,
    "hostMachine": "x86_64",
    "initialCwdRestored": true,
    "multithreadedCwdTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "cwd",
        0
      ],
      [
        "snap",
        0
      ],
      [
        "cwd",
        1
      ],
      [
        "snap",
        1
      ],
      [
        "rename",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "retire",
        0
      ],
      [
        "cwd",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "cwd",
        3
      ],
      [
        "snap",
        4
      ],
      [
        "cwd",
        0
      ],
      [
        "snap",
        5
      ]
    ],
    "observedCwdSlots": [
      0,
      1,
      2,
      3,
      0
    ],
    "observedSnapshots": [
      [
        0,
        0,
        -1,
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ],
      [
        1,
        1,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        1,
        3,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        2,
        2,
        0,
        61,
        "c18b1607f325ce64a674fa4224c83f5607e11874f6ecb666bcf07775371050cf"
      ],
      [
        1,
        3,
        0,
        47,
        "f39c0ea09869ca7f29be020ccabc65157f8736b6a6381267c11934db009655e3"
      ],
      [
        0,
        0,
        -1,
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ]
    ],
    "outcome": "host_fchdir_cwd_oracle_pass",
    "ownedParentVerified": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "relativeLookupVerified": true,
    "relativeReads": 6,
    "renameCalls": 1,
    "renamedCwdContinuityVerified": true,
    "retiredDescriptorCwdContinuityVerified": true,
    "run": "48364043289",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "b1e527ee8b7a7eef3b9b867100d001726d4804d6",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedDirectoryFlagsVerified": true,
    "unlinkedCwdTested": false
  },
  "artifact": {
    "id": 16314937458,
    "name": "black-host-fchdir-cwd-aggregate",
    "sizeBytes": 1123,
    "digest": "sha256:01884c1791510442bf337072643ce1ed3c7ba9ff618b9e6cc60a1a2a9d4fbe83",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "10d62b62587d4d437e60a72fb2794f36f31d494c",
    "workflow": "e3d91c5ade6415d5f50de90b5c27b0e21abbac6c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact fchdir observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_fchdir_cwd_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===10&&s.oracleSelfTestPassed&&!s.hostFchdirCwdExecuted,"scope");
 const actions=[["cwd",0],["snap",0],["cwd",1],["snap",1],["rename",0],["snap",2],["retire",0],["cwd",2],["snap",3],["cwd",3],["snap",4],["cwd",0],["snap",5]];
 const specs=[[17,29],[53,47],[89,61]],slots=[0,1,2,1];
 let cwd=-1,renamed=false,retired=false,compared=0;const rows=[],calls=[];
 for(const [kind,i] of actions){
  if(kind==="cwd"){req(!(i===1&&retired),"live handle");cwd=slots[i];calls.push(i);}
  else if(kind==="rename"){req(cwd===1&&!renamed,"rename current");renamed=true;}
  else if(kind==="retire"){req(cwd===1&&renamed&&!retired,"retire current handle");retired=true;}
  else {req(i===rows.length&&cwd>=0,"snapshot order");const [seed,n]=specs[cwd];rows.push([cwd,cwd===1&&renamed?3:cwd,cwd===0?-1:0,n,sha(data(seed,n))]);compared+=n;}
 }
 for(const [k,v] of Object.entries({Actions:actions,CwdSlots:calls,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"reference "+k);
 for(const [k,v] of Object.entries({FchdirCalls:5,RenameCalls:1,EarlyCloses:1,RelativeReads:6,ComparedBytes:compared,ClosedDirectoryDescriptors:5,ClosedReadDescriptors:6,ClosedSetupDescriptors:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===260&&eq(calls,[0,1,2,3,0])&&eq(rows.map(x=>x[0]),[0,1,1,2,1,0])&&eq(rows.map(x=>x[1]),[0,1,3,2,3,0]),"exact totals");
 for(const k of ["androidFchdirCwdExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","chrootTested","unlinkedCwdTested","multithreadedCwdTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.initialCwdRestored&&a.temporaryDirectoryRetired&&a.retiredDescriptorCwdContinuityVerified&&a.duplicateFchdirVerified,"cleanup and continuity");
}
verify(record);
const b=read("./host_fchdir_cwd/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-fchdir-cwd.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===208,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,fchdirCalls:record.aggregate.fchdirCalls,hostFchdirCwdVerified:true,androidFchdirCwdExecuted:false}));
