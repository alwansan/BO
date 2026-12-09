import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48167343391.json"));
const expected={
  "run": 48167343391,
  "job": 147835648046,
  "sourceRevision": "f8bf0d2a3b53d0a51baa604849c37741a2b2f269",
  "workflowConclusion": "success",
  "regressionRun": 48167343275,
  "regressionJob": 147835648503,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48165545515,
    "archiveOnly": true,
    "negativeControlsRejected": 126,
    "comparedBytes": 69632,
    "remapCalls": 3,
    "hostMremapVerified": true,
    "androidMremapExecuted": false
  },
  "selfTest": {
    "expectedAdviceRanges": [
      [
        4096,
        8192
      ],
      [
        8192,
        4096
      ]
    ],
    "expectedComparedBytes": 102400,
    "expectedImageSha256": [
      "46f2c77d8062670b0784e7862c286a6aee859fb2dc29efcc1c87a74bafef541e",
      "a34b51b7e3b88a9facb21aa5f3f1b5a1574c80e9c38c96a055ea6193a08dac6c",
      "20fa547d1da88925f975a1f75392f4b2a9abbcfa1e36237786fb4c4346304e3c",
      "dd75a8d399e66273bd5c6268a035b18944ae73417ef139529e04af7c009a4ffd",
      "87c5eac072dd96adcc1633facb849244e8eb9e94e02118bbdcfa5672e50c7e97"
    ],
    "expectedPageZeroCounts": [
      [
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        4096,
        4096,
        0,
        0
      ],
      [
        0,
        4096,
        4077,
        0,
        0
      ],
      [
        0,
        4096,
        4096,
        0,
        0
      ],
      [
        0,
        4043,
        4096,
        0,
        0
      ]
    ],
    "expectedPatchRanges": [
      [
        12269,
        61
      ],
      [
        4169,
        53
      ]
    ],
    "expectedSizes": [
      20480,
      20480,
      20480,
      20480,
      20480
    ],
    "expectedZeroCounts": [
      0,
      8192,
      8173,
      8192,
      8139
    ],
    "fixtureAssertions": 14,
    "hostMadviseDontneedExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "adviceCalls": 2,
    "allOwnedObjectsRetired": true,
    "androidMadviseDontneedExecuted": false,
    "boundaryRewriteVerified": true,
    "cleanupError": false,
    "comparedBytes": 102400,
    "concurrentAccessTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_anonymous_madvise_dontneed",
    "expectedImageSha256": [
      "46f2c77d8062670b0784e7862c286a6aee859fb2dc29efcc1c87a74bafef541e",
      "a34b51b7e3b88a9facb21aa5f3f1b5a1574c80e9c38c96a055ea6193a08dac6c",
      "20fa547d1da88925f975a1f75392f4b2a9abbcfa1e36237786fb4c4346304e3c",
      "dd75a8d399e66273bd5c6268a035b18944ae73417ef139529e04af7c009a4ffd",
      "87c5eac072dd96adcc1633facb849244e8eb9e94e02118bbdcfa5672e50c7e97"
    ],
    "externalNetworkUsed": false,
    "fileBackedMappingTested": false,
    "firstSelectiveZeroVerified": true,
    "freshRewriteVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMadviseDontneedVerified": true,
    "mappingLengthPreservedVerified": true,
    "mappingResizeTested": false,
    "nativeArm64Verified": false,
    "nonDiscardedPatchPreservedVerified": true,
    "nonRoot": true,
    "observedAdviceRanges": [
      [
        4096,
        8192
      ],
      [
        8192,
        4096
      ]
    ],
    "observedImageSha256": [
      "46f2c77d8062670b0784e7862c286a6aee859fb2dc29efcc1c87a74bafef541e",
      "a34b51b7e3b88a9facb21aa5f3f1b5a1574c80e9c38c96a055ea6193a08dac6c",
      "20fa547d1da88925f975a1f75392f4b2a9abbcfa1e36237786fb4c4346304e3c",
      "dd75a8d399e66273bd5c6268a035b18944ae73417ef139529e04af7c009a4ffd",
      "87c5eac072dd96adcc1633facb849244e8eb9e94e02118bbdcfa5672e50c7e97"
    ],
    "observedPageZeroCounts": [
      [
        0,
        0,
        0,
        0,
        0
      ],
      [
        0,
        4096,
        4096,
        0,
        0
      ],
      [
        0,
        4096,
        4077,
        0,
        0
      ],
      [
        0,
        4096,
        4096,
        0,
        0
      ],
      [
        0,
        4043,
        4096,
        0,
        0
      ]
    ],
    "observedPatchRanges": [
      [
        12269,
        61
      ],
      [
        4169,
        53
      ]
    ],
    "observedSizes": [
      20480,
      20480,
      20480,
      20480,
      20480
    ],
    "observedZeroCounts": [
      0,
      8192,
      8173,
      8192,
      8139
    ],
    "otherAdviceTested": false,
    "outcome": "host_madvise_dontneed_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "patchBytes": [
      61,
      53
    ],
    "permissionsChanged": false,
    "physicalPageReclamationVerified": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "retiredMappings": 1,
    "run": "48167343391",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "secondSelectiveZeroVerified": true,
    "sharedGameplayVerified": false,
    "sharedMappingTested": false,
    "sourceRevision": "f8bf0d2a3b53d0a51baa604849c37741a2b2f269",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "untouchedNeighborsPreservedVerified": true
  },
  "artifact": {
    "id": 16221865191,
    "name": "black-host-madvise-dontneed-aggregate",
    "sizeBytes": 1174,
    "digest": "sha256:de4cdf289b2a34f8b35b9010ad95db93f5bbcb28949e37d14503ae0659c4ae0f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "bd333b6919cdd7386a001d8859dbecffe2ef9681",
    "workflow": "2ab367e5f20732d322f410de3936c46f53fc9dc0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact selective madvise observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_madvise_dontneed_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.pageSize===4096,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMadviseDontneedExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","boundaryRewriteVerified","firstSelectiveZeroVerified","freshRewriteVerified","hostMadviseDontneedVerified","mappingLengthPreservedVerified","nonDiscardedPatchPreservedVerified","secondSelectiveZeroVerified","untouchedNeighborsPreservedVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidMadviseDontneedExecuted","cleanupError","concurrentAccessTested","emulatorExecuted","externalNetworkUsed","fileBackedMappingTested","guestBootObserved","historicalRootCauseVerified","mappingResizeTested","nativeArm64Verified","otherAdviceTested","packageInstallAttempted","permissionsChanged","physicalPageReclamationVerified","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","sharedMappingTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedSizes,[20480,20480,20480,20480,20480])&&eq(a.observedAdviceRanges,[[4096,8192],[8192,4096]])&&eq(a.observedPatchRanges,[[12269,61],[4169,53]])&&eq(a.observedZeroCounts,[0,8192,8173,8192,8139])&&eq(a.patchBytes,[61,53]),"trace");
 req(eq(a.observedPageZeroCounts,[[0,0,0,0,0],[0,4096,4096,0,0],[0,4096,4077,0,0],[0,4096,4096,0,0],[0,4043,4096,0,0]])&&a.observedPageZeroCounts.every((row,i)=>row.reduce((x,y)=>x+y,0)===a.observedZeroCounts[i]),"page zeros");
 req(a.comparedBytes===102400&&a.comparedBytes===a.observedSizes.reduce((x,y)=>x+y,0)&&a.adviceCalls===2&&a.retiredMappings===1,"counts");
 for(const k of ["Sizes","AdviceRanges","PatchRanges","ZeroCounts","PageZeroCounts","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===126&&r.priorArchiveVerification.androidMremapExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_madvise_dontneed/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-madvise-dontneed.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===172,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:102400,adviceCalls:2,hostMadviseDontneedVerified:true,androidMadviseDontneedExecuted:false}));
