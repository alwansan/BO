import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48309242169.json"));
const expected={
  "run": 48309242169,
  "job": 148321694997,
  "sourceRevision": "8dcd402ba979834a3dd1d7556217ee14ebcaabc6",
  "workflowConclusion": "success",
  "regressionRun": 48309241935,
  "regressionJob": 148321694804,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48307277403,
    "archiveOnly": true,
    "negativeControlsRejected": 165,
    "entryComparisons": 27,
    "getdentsCalls": 26,
    "hostDirectoryCursorVerified": true,
    "androidDirectoryCursorExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 21,
    "expectedComparedBytes": 1155,
    "expectedFixtureBytes": 223,
    "expectedImageSha256": [
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb"
      ],
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb"
      ]
    ],
    "expectedLinkLocations": [
      0,
      1,
      1,
      1,
      -1
    ],
    "expectedMissingChecks": [
      1,
      1,
      3,
      1,
      2
    ],
    "expectedReadbacks": 15,
    "expectedResolvedTargets": [
      0,
      1,
      -1,
      2,
      -1
    ],
    "expectedRows": [
      [
        0,
        0,
        1
      ],
      [
        1,
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        2,
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ]
    ],
    "fixtureAssertions": 14,
    "hostRelativeSymlinkExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidRelativeSymlinkExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 21,
    "comparedBytes": 1155,
    "concurrentMutationTested": false,
    "crossFilesystemTested": false,
    "danglingLinkVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_relative_symlink",
    "externalNetworkUsed": false,
    "externalTargetTested": false,
    "fixtureBytes": 223,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostRelativeSymlinkVerified": true,
    "linkIdentityPreservedVerified": true,
    "missingChecks": 8,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163"
      ],
      [
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb",
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb"
      ],
      [
        "f43b75e6d87d06a5b5a8d0aadd3fbc3ca5199901effbb55c30609fef4820bb48",
        "1d8a191ec944a92238684e37d00e345580b6b99660e5d743df1b88f046627163",
        "180a3735af726075926954e5b7a0bb6f89279722361ce39e72e3544667dd00bb"
      ]
    ],
    "observedLinkLocations": [
      0,
      1,
      1,
      1,
      -1
    ],
    "observedMissingChecks": [
      1,
      1,
      3,
      1,
      2
    ],
    "observedResolvedTargets": [
      0,
      1,
      -1,
      2,
      -1
    ],
    "observedRows": [
      [
        0,
        0,
        1
      ],
      [
        1,
        0,
        1
      ],
      [
        0,
        1
      ],
      [
        2,
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ]
    ],
    "outcome": "host_relative_symlink_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "readbacks": 15,
    "readlinkChecks": 4,
    "recreatedTargetVerified": true,
    "relativeResolutionVerified": true,
    "renameCalls": 2,
    "run": "48309242169",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "8dcd402ba979834a3dd1d7556217ee14ebcaabc6",
    "stage": "complete",
    "symlinkLoopTested": false,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unlinkCalls": 1,
    "unlinkTargetSurvivalVerified": true
  },
  "artifact": {
    "id": 16286792378,
    "name": "black-host-relative-symlink-aggregate",
    "sizeBytes": 1060,
    "digest": "sha256:2eb2256b71629c9dd5e51265146c279403f27fd1716819d8ec42a934438ba278",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "7ab38af386b94cff70049b50f19c409499f7de93",
    "workflow": "4dde42d9be70c62e2731dcb526fbe3b6c9a30c4d"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact relative symlink observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_relative_symlink_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostRelativeSymlinkExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","danglingLinkVerified","hostRelativeSymlinkVerified","linkIdentityPreservedVerified","recreatedTargetVerified","relativeResolutionVerified","temporaryDirectoryRetired","unlinkTargetSurvivalVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidRelativeSymlinkExecuted","cleanupError","concurrentMutationTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","externalTargetTested","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","symlinkLoopTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const dirs=[new Map([["data",0]]),new Map([["data",1]])];let link=0;const links=[],targets=[],rows=[],missing=[];
 for(let i=0;i<5;i++){
  if(i===1)link=1;else if(i===2){dirs[1].set("saved",dirs[1].get("data"));dirs[1].delete("data");}
  else if(i===3)dirs[1].set("data",2);else if(i===4)link=-1;
  const target=dirs[link]?.get("data")??-1;
  const row=target<0?[]:[target];row.push(dirs[0].get("data"),dirs[1].get(i>=2?"saved":"data"));if(i>=3)row.push(dirs[1].get("data"));
  rows.push(row);links.push(link);targets.push(target);missing.push((link<0?2:1)+(i===2?2:0));
 }
 const lens=[73,89,61],seeds=[17,59,113],hashes=rows.map(row=>row.map(i=>sha(Buffer.from(Array.from({length:lens[i]},(_,k)=>(seeds[i]+31*k)%251+1)))));
 const compared=rows.flat().reduce((n,i)=>n+lens[i],0),full=rows.flat().length;
 req(eq(a.observedLinkLocations,links)&&eq(s.expectedLinkLocations,links)&&eq(a.observedResolvedTargets,targets)&&eq(s.expectedResolvedTargets,targets)&&eq(a.observedRows,rows)&&eq(s.expectedRows,rows)&&eq(a.observedMissingChecks,missing)&&eq(s.expectedMissingChecks,missing),"independent relative resolution model");
 req(eq(a.observedImageSha256,hashes)&&eq(s.expectedImageSha256,hashes)&&compared===1155&&a.comparedBytes===compared&&s.expectedComparedBytes===compared,"independent payload model");
 req(full===15&&a.readbacks===full&&s.expectedReadbacks===full&&a.fixtureBytes===223&&s.expectedFixtureBytes===223&&a.missingChecks===8&&missing.reduce((x,y)=>x+y,0)===8&&a.readlinkChecks===4&&a.renameCalls===2&&a.unlinkCalls===1&&a.closedDescriptors===21&&s.expectedClosedDescriptors===21,"exact counts");
 req(r.priorArchiveVerification.negativeControlsRejected===165&&r.priorArchiveVerification.androidDirectoryCursorExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_relative_symlink/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-relative-symlink.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===166,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,readbacks:record.aggregate.readbacks,hostRelativeSymlinkVerified:true,androidRelativeSymlinkExecuted:false}));
