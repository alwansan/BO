import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48336607757.json"));
const expected={
  "run": 48336607757,
  "job": 148419290839,
  "sourceRevision": "0f6478bafd72f3e5bfde4bc37ecf8670216cc800",
  "workflowConclusion": "success",
  "regressionRun": 48336607600,
  "regressionJob": 148419290071,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48334642131,
    "archiveOnly": true,
    "negativeControlsRejected": 303,
    "comparedBytes": 1880,
    "ownedSlotReuses": 1,
    "hostDupfdAllocationVerified": true,
    "androidDupfdAllocationExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 123218,
    "expectedFullReadbacks": 10,
    "expectedImageSha256": [
      [
        "b8ae1f32e8c53b094e8817603d63a62a8994003b4431414f0c8ca62f58a1e5ac",
        "b8ae1f32e8c53b094e8817603d63a62a8994003b4431414f0c8ca62f58a1e5ac"
      ],
      [
        "cff9f2d98910c96ddb8031d11817ff16a164650f8154bb35319377532a28a000",
        "cff9f2d98910c96ddb8031d11817ff16a164650f8154bb35319377532a28a000"
      ],
      [
        "b3a7e92a6c6588599708cd4130ed51084c215a82cad678edbd34e11a2a1e5e0e",
        "b3a7e92a6c6588599708cd4130ed51084c215a82cad678edbd34e11a2a1e5e0e"
      ],
      [
        "d8036382c7ea970f62ef58cbe945d92a7fab937c51c07d139af181c07de800fc",
        "d8036382c7ea970f62ef58cbe945d92a7fab937c51c07d139af181c07de800fc"
      ],
      [
        "6268a4bcdd3a9e0a12b6cba3a6b17b606c07c48dd86a2cef292c2acecad6361a",
        "6268a4bcdd3a9e0a12b6cba3a6b17b606c07c48dd86a2cef292c2acecad6361a"
      ]
    ],
    "expectedOffsets": [
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ]
    ],
    "expectedOperations": [
      [
        "zero-keep",
        4093,
        4109
      ],
      [
        "zero-keep",
        12291,
        37
      ],
      [
        "zero-extend",
        12300,
        47
      ],
      [
        "patch",
        4100,
        31
      ]
    ],
    "expectedPatchBytes": 31,
    "expectedSizes": [
      12305,
      12305,
      12305,
      12347,
      12347
    ],
    "expectedZeroCounts": [
      0,
      4109,
      4123,
      4165,
      4134
    ],
    "expectedZeroRangeCalls": 3,
    "fixtureAssertions": 14,
    "hostZeroRangeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidZeroRangeExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 123218,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_zero_range",
    "exactZeroIntervalsVerified": true,
    "extensionVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 10,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostZeroRangeVerified": true,
    "keepSizeVerified": true,
    "mappedFileTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "b8ae1f32e8c53b094e8817603d63a62a8994003b4431414f0c8ca62f58a1e5ac",
        "b8ae1f32e8c53b094e8817603d63a62a8994003b4431414f0c8ca62f58a1e5ac"
      ],
      [
        "cff9f2d98910c96ddb8031d11817ff16a164650f8154bb35319377532a28a000",
        "cff9f2d98910c96ddb8031d11817ff16a164650f8154bb35319377532a28a000"
      ],
      [
        "b3a7e92a6c6588599708cd4130ed51084c215a82cad678edbd34e11a2a1e5e0e",
        "b3a7e92a6c6588599708cd4130ed51084c215a82cad678edbd34e11a2a1e5e0e"
      ],
      [
        "d8036382c7ea970f62ef58cbe945d92a7fab937c51c07d139af181c07de800fc",
        "d8036382c7ea970f62ef58cbe945d92a7fab937c51c07d139af181c07de800fc"
      ],
      [
        "6268a4bcdd3a9e0a12b6cba3a6b17b606c07c48dd86a2cef292c2acecad6361a",
        "6268a4bcdd3a9e0a12b6cba3a6b17b606c07c48dd86a2cef292c2acecad6361a"
      ]
    ],
    "observedOffsets": [
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ],
      [
        37,
        14000
      ]
    ],
    "observedOperations": [
      [
        "zero-keep",
        4093,
        4109
      ],
      [
        "zero-keep",
        12291,
        37
      ],
      [
        "zero-extend",
        12300,
        47
      ],
      [
        "patch",
        4100,
        31
      ]
    ],
    "observedSizes": [
      12305,
      12305,
      12305,
      12347,
      12347
    ],
    "observedZeroCounts": [
      0,
      4109,
      4123,
      4165,
      4134
    ],
    "outcome": "host_zero_range_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 31,
    "patchWithinZeroRangeVerified": true,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48336607757",
    "sameFileVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "0f6478bafd72f3e5bfde4bc37ecf8670216cc800",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedMetadataOffsetsFlagsVerified": true,
    "zeroRangeCalls": 3
  },
  "artifact": {
    "id": 16301235990,
    "name": "black-host-zero-range-aggregate",
    "sizeBytes": 1192,
    "digest": "sha256:c295cb5e007bdc3d248c670135c41108779b0de15548dfd60a0759f15c4bb12d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "01aa4f0625c63fb8804fceeae7c154b4e3d81db3",
    "workflow": "609ab2675b7b25c2f1be5d6915e1f15feb65b1f7"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact zero range observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_zero_range_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostZeroRangeExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","exactZeroIntervalsVerified","extensionVerified","hostZeroRangeVerified","keepSizeVerified","nonRoot","patchWithinZeroRangeVerified","sameFileVisibilityVerified","temporaryDirectoryRetired","unchangedMetadataOffsetsFlagsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidZeroRangeExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","deniedOperationsTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mappedFileTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationMeasured","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["zero-keep",4093,4109],["zero-keep",12291,37],["zero-extend",12300,47],["patch",4100,31]];
 const initial=data(17,12305),images=[initial];let b=Buffer.from(initial);
 for(const [kind,off,len] of ops){
   if(kind==="zero-extend"&&off+len>b.length)b=Buffer.concat([b,Buffer.alloc(off+len-b.length)]);
   if(kind==="patch")data(113,len).copy(b,off);else b.fill(0,off,Math.min(off+len,b.length));
   images.push(Buffer.from(b));
 }
 const sizes=images.map(x=>x.length),zeros=images.map(x=>x.reduce((v,y)=>v+(y===0?1:0),0)),hashes=images.map(x=>[sha(x),sha(x)]),offsets=images.map(()=>[37,14000]);
 for(const [key,value] of Object.entries({Operations:ops,Sizes:sizes,ZeroCounts:zeros,ImageSha256:hashes,Offsets:offsets})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 const bytes=2*sizes.reduce((v,x)=>v+x,0);
 req(bytes===123218&&a.comparedBytes===bytes&&s.expectedComparedBytes===bytes&&a.fullReadbacks===10&&s.expectedFullReadbacks===10,"byte accounting");
 req(a.zeroRangeCalls===3&&s.expectedZeroRangeCalls===3&&a.patchBytes===31&&s.expectedPatchBytes===31&&a.closedDescriptors===3&&s.expectedClosedDescriptors===3&&a.temporaryDirectoryRetired,"operations and retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===303&&r.priorArchiveVerification.androidDupfdAllocationExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_zero_range/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-zero-range.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===161,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,zeroRangeCalls:record.aggregate.zeroRangeCalls,hostZeroRangeVerified:true,androidZeroRangeExecuted:false}));
