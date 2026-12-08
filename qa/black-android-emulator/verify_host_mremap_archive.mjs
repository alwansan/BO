import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48165545515.json"));
const expected={
  "run": 48165545515,
  "job": 147829343698,
  "sourceRevision": "60936d5f6fc637e7a7cbe3ee342a5559838c5593",
  "workflowConclusion": "success",
  "regressionRun": 48165545500,
  "regressionJob": 147829339382,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48163576761,
    "archiveOnly": true,
    "negativeControlsRejected": 232,
    "comparedBytes": 1808,
    "exchangeCalls": 2,
    "hostRenameExchangeVerified": true,
    "androidRenameExchangeExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 69632,
    "expectedImageSha256": [
      "025bac336c1e4119e9ffd62c07ca21dbedddc88aa5622d9518abdbdf7e2140ba",
      "ec080b9b28a6684d0c2eee5c6ec7c73a5dc9d16527ccb2c0c82866e261b61bdc",
      "6bcfeb8c4b8aac443fa562ac9f330d29f48e9f4761cb095bb253e9f6ce8d8d2f",
      "221234bfa4d340939e4fa611793cfa991a9bb111d8132f157c7398517d56bd45",
      "e19afe5bdebe982743badabca811bb4ddfc40fa84adb3d5431224beee9484cef",
      "77079fe5e99eeb0031135591f110f3db570456c3a87b21c333d276fd50960cc2"
    ],
    "expectedPatchBytes": [
      97,
      53
    ],
    "expectedSizes": [
      8192,
      16384,
      16384,
      4096,
      12288,
      12288
    ],
    "expectedTransitions": [
      [
        8192,
        16384
      ],
      [
        16384,
        4096
      ],
      [
        4096,
        12288
      ]
    ],
    "expectedZeroCounts": [
      0,
      8192,
      8126,
      0,
      8192,
      8139
    ],
    "fixtureAssertions": 12,
    "hostMremapExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMremapExecuted": false,
    "boundaryPatchVerified": true,
    "cleanupError": false,
    "comparedBytes": 69632,
    "concurrentAccessTested": false,
    "discardedBytesNotRestoredVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_anonymous_mremap",
    "expectedImageSha256": [
      "025bac336c1e4119e9ffd62c07ca21dbedddc88aa5622d9518abdbdf7e2140ba",
      "ec080b9b28a6684d0c2eee5c6ec7c73a5dc9d16527ccb2c0c82866e261b61bdc",
      "6bcfeb8c4b8aac443fa562ac9f330d29f48e9f4761cb095bb253e9f6ce8d8d2f",
      "221234bfa4d340939e4fa611793cfa991a9bb111d8132f157c7398517d56bd45",
      "e19afe5bdebe982743badabca811bb4ddfc40fa84adb3d5431224beee9484cef",
      "77079fe5e99eeb0031135591f110f3db570456c3a87b21c333d276fd50960cc2"
    ],
    "externalNetworkUsed": false,
    "fileBackedMappingTested": false,
    "fixedAddressRequested": false,
    "growthPreservesPrefixVerified": true,
    "growthZeroExtensionVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMremapVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      "025bac336c1e4119e9ffd62c07ca21dbedddc88aa5622d9518abdbdf7e2140ba",
      "ec080b9b28a6684d0c2eee5c6ec7c73a5dc9d16527ccb2c0c82866e261b61bdc",
      "6bcfeb8c4b8aac443fa562ac9f330d29f48e9f4761cb095bb253e9f6ce8d8d2f",
      "221234bfa4d340939e4fa611793cfa991a9bb111d8132f157c7398517d56bd45",
      "e19afe5bdebe982743badabca811bb4ddfc40fa84adb3d5431224beee9484cef",
      "77079fe5e99eeb0031135591f110f3db570456c3a87b21c333d276fd50960cc2"
    ],
    "observedSizes": [
      8192,
      16384,
      16384,
      4096,
      12288,
      12288
    ],
    "observedTransitions": [
      [
        8192,
        16384
      ],
      [
        16384,
        4096
      ],
      [
        4096,
        12288
      ]
    ],
    "observedZeroCounts": [
      0,
      8192,
      8126,
      0,
      8192,
      8139
    ],
    "outcome": "host_mremap_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "patchBytes": [
      97,
      53
    ],
    "permissionsChanged": false,
    "physicalPageReclamationVerified": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "regrownRegionWritableVerified": true,
    "regrowthZeroExtensionVerified": true,
    "relocationRequired": false,
    "remapCalls": 3,
    "retiredMappings": 1,
    "run": "48165545515",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "shrinkPreservesPrefixVerified": true,
    "sourceRevision": "60936d5f6fc637e7a7cbe3ee342a5559838c5593",
    "stage": "complete",
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16216999308,
    "name": "black-host-mremap-aggregate",
    "sizeBytes": 1163,
    "digest": "sha256:9d3fdb1b00e6ca6ad6d9c5663c258b00979fa1a48db066b28ec9ce783764c2d0",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "2856771b07cfbd305cb6b05e53d4f07c5229d4c0",
    "workflow": "60b9fb745b4232aa471e21e9e37d69a7e7d2167e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact anonymous mremap observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_mremap_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.pageSize===4096,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMremapExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","boundaryPatchVerified","discardedBytesNotRestoredVerified","growthPreservesPrefixVerified","growthZeroExtensionVerified","hostMremapVerified","regrownRegionWritableVerified","regrowthZeroExtensionVerified","shrinkPreservesPrefixVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidMremapExecuted","cleanupError","concurrentAccessTested","emulatorExecuted","externalNetworkUsed","fileBackedMappingTested","fixedAddressRequested","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPageReclamationVerified","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawPayloadRetained","relocationRequired","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedSizes,[8192,16384,16384,4096,12288,12288])&&eq(a.observedTransitions,[[8192,16384],[16384,4096],[4096,12288]])&&eq(a.observedZeroCounts,[0,8192,8126,0,8192,8139])&&eq(a.patchBytes,[97,53]),"trace");
 req(a.comparedBytes===69632&&a.comparedBytes===a.observedSizes.reduce((x,y)=>x+y,0)&&a.remapCalls===3&&a.retiredMappings===1,"counts");
 for(const k of ["Sizes","Transitions","ZeroCounts","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&eq(a.patchBytes,s.expectedPatchBytes),"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===232&&r.priorArchiveVerification.androidRenameExchangeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_mremap/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-mremap.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===126,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:69632,remapCalls:3,hostMremapVerified:true,androidMremapExecuted:false}));
