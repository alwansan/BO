import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48411481165.json"));
const expected={
  "run": 48411481165,
  "job": 148687984195,
  "sourceRevision": "36c49403ec4c077d85b53c179f4ce4af5ded7b50",
  "workflowConclusion": "success",
  "regressionRun": 48411480934,
  "regressionJob": 148687984380,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48409424480,
    "archiveOnly": true,
    "negativeControlsRejected": 328,
    "optionReads": 54,
    "comparedBytes": 221,
    "hostSocketTimeoutOptionsVerified": true,
    "androidSocketTimeoutOptionsExecuted": false
  },
  "selfTest": {
    "expectedAliasChecks": 35,
    "expectedClosedDescriptors": 4,
    "expectedComparedBytes": 300,
    "expectedDescriptorViews": 14,
    "expectedFileRows": [
      [
        0,
        67,
        "fe2841fc37aa89366f719fd674f4470c74c4b48772770c42a8c7a87b47554421"
      ],
      [
        1,
        83,
        "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
      ]
    ],
    "expectedFollowResolutionChecks": 3,
    "expectedFullReadbacks": 4,
    "expectedInitializationCalls": 5,
    "expectedLinkOnlyUpdates": 4,
    "expectedPairComparisons": 84,
    "expectedPathViews": 70,
    "expectedPlan": [
      [
        2,
        5,
        0
      ],
      [
        3,
        6,
        1
      ],
      [
        0,
        7,
        1
      ],
      [
        4,
        8,
        0
      ],
      [
        1,
        9,
        1
      ],
      [
        2,
        10,
        1
      ]
    ],
    "expectedRows": [
      [
        0,
        1,
        2,
        3,
        4
      ],
      [
        0,
        1,
        5,
        3,
        4
      ],
      [
        0,
        1,
        5,
        6,
        4
      ],
      [
        7,
        1,
        5,
        6,
        4
      ],
      [
        7,
        1,
        5,
        6,
        8
      ],
      [
        7,
        9,
        5,
        6,
        8
      ],
      [
        7,
        9,
        10,
        6,
        8
      ]
    ],
    "expectedSnapshots": 7,
    "expectedTargetIsolationChecks": 24,
    "expectedTargetMap": [
      0,
      0,
      1
    ],
    "expectedTargetOnlyUpdates": 2,
    "expectedTimestampPairIds": [
      0,
      1,
      2,
      3,
      4,
      5,
      6,
      7,
      8,
      9,
      10
    ],
    "expectedUpdateCalls": 6,
    "fixtureAssertions": 12,
    "hostSymlinkTimestampsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasChecks": 35,
    "allOwnedObjectsRetired": true,
    "androidSymlinkTimestampsExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 4,
    "comparedBytes": 300,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "descriptorViews": 14,
    "dirfdAliasAgreementVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_symlink_timestamps",
    "exactFilePayloadsVerified": true,
    "exactNanosecondPairsVerified": true,
    "externalNetworkUsed": false,
    "followResolutionChecks": 3,
    "followedLinkTimestampUpdateTested": false,
    "fullReadbacks": 4,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSymlinkTimestampsVerified": true,
    "initialFollowResolutionVerified": true,
    "initializationCalls": 5,
    "linkOnlyUpdates": 4,
    "linkTimestampIndependenceVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedFileRows": [
      [
        0,
        67,
        "fe2841fc37aa89366f719fd674f4470c74c4b48772770c42a8c7a87b47554421"
      ],
      [
        1,
        83,
        "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
      ]
    ],
    "observedPlan": [
      [
        2,
        5,
        0
      ],
      [
        3,
        6,
        1
      ],
      [
        0,
        7,
        1
      ],
      [
        4,
        8,
        0
      ],
      [
        1,
        9,
        1
      ],
      [
        2,
        10,
        1
      ]
    ],
    "observedRows": [
      [
        0,
        1,
        2,
        3,
        4
      ],
      [
        0,
        1,
        5,
        3,
        4
      ],
      [
        0,
        1,
        5,
        6,
        4
      ],
      [
        7,
        1,
        5,
        6,
        4
      ],
      [
        7,
        1,
        5,
        6,
        8
      ],
      [
        7,
        9,
        5,
        6,
        8
      ],
      [
        7,
        9,
        10,
        6,
        8
      ]
    ],
    "observedTargetMap": [
      0,
      0,
      1
    ],
    "outcome": "host_symlink_timestamps_oracle_pass",
    "packageInstallAttempted": false,
    "pairComparisons": 84,
    "pathViews": 70,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawTimestampsRetained": false,
    "run": "48411481165",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedTargetLinkIsolationVerified": true,
    "snapshots": 7,
    "sourceRevision": "36c49403ec4c077d85b53c179f4ce4af5ded7b50",
    "stage": "complete",
    "targetIsolationChecks": 24,
    "targetOnlyUpdates": 2,
    "targetTimestampIsolationVerified": true,
    "temporaryDirectoryRetired": true,
    "timestampPairIds": [
      0,
      1,
      2,
      3,
      4,
      5,
      6,
      7,
      8,
      9,
      10
    ],
    "timingPerformanceVerified": false,
    "unchangedIdentityMetadataFlagsVerified": true,
    "updateCalls": 6,
    "wallClockChanged": false
  },
  "artifact": {
    "id": 16338031617,
    "name": "black-host-symlink-timestamps-aggregate",
    "sizeBytes": 1166,
    "digest": "sha256:335369b45f275470905ae5acb2791efe5da30e12d2e974bb3b07860ef525364b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "b6166648fc3a6a881ae8ef8311d689f9e57af349",
    "workflow": "405e87deeda4d019b2c1e889bc2369af88e70e2a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact observed symlink timestamps archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[[2,5,0],[3,6,1],[0,7,1],[4,8,0],[1,9,1],[2,10,1]];
 const rows=[[0,1,2,3,4]];
 for(const [obj,value] of plan){const row=[...rows.at(-1)];row[obj]=value;rows.push(row);}
 const files=[[67,17],[83,53]].map(([n,seed],i)=>[i,n,sha(Buffer.from(Array.from({length:n},(_,j)=>(seed+31*j)%251+1)))]);
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows,TargetMap:[0,0,1],FileRows:files}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const ids=Array.from({length:11},(_,i)=>i);
 req(eq(a.timestampPairIds,ids)&&eq(s.expectedTimestampPairIds,ids),"pair ids");
 const counts={InitializationCalls:5,UpdateCalls:plan.length,LinkOnlyUpdates:plan.filter(x=>x[0]>=2).length,TargetOnlyUpdates:plan.filter(x=>x[0]<2).length,Snapshots:rows.length,PathViews:10*rows.length,DescriptorViews:2*rows.length,PairComparisons:12*rows.length,AliasChecks:5*rows.length,TargetIsolationChecks:4*plan.length,FollowResolutionChecks:3,FullReadbacks:4,ComparedBytes:2*files.reduce((v,x)=>v+x[1],0),ClosedDescriptors:4};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_symlink_timestamps_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSymlinkTimestampsExecuted,"scope");
 for(const k of ["hostSymlinkTimestampsVerified","exactNanosecondPairsVerified","linkTimestampIndependenceVerified","sharedTargetLinkIsolationVerified","targetTimestampIsolationVerified","dirfdAliasAgreementVerified","unchangedIdentityMetadataFlagsVerified","initialFollowResolutionVerified","exactFilePayloadsVerified","allOwnedObjectsRetired","temporaryDirectoryRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSymlinkTimestampsExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","wallClockChanged","followedLinkTimestampUpdateTested","rawTimestampsRetained","rawPathsRetained","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_symlink_timestamps/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-symlink-timestamps.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===242,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,pairComparisons:record.aggregate.pairComparisons,comparedBytes:record.aggregate.comparedBytes,hostSymlinkTimestampsVerified:true,androidSymlinkTimestampsExecuted:false}));
