import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48150360101.json"));
const expected={
  "run": 48150360101,
  "job": 147775521867,
  "sourceRevision": "9a26d6db5c271f5103a7a063eb60e155f7ca79bf",
  "workflowConclusion": "success",
  "regressionRun": 48150360309,
  "regressionJob": 147775520812,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48148288616,
    "archiveOnly": true,
    "negativeControlsRejected": 132,
    "comparedBytes": 111,
    "consumedRecords": 4,
    "zeroLengthRecords": 1,
    "hostDatagramPendingLengthVerified": true,
    "androidDatagramPendingLengthExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 1450,
    "expectedCopiedBytes": 129,
    "expectedCopyCounts": [
      33,
      24,
      33,
      27,
      0,
      12,
      0
    ],
    "expectedDestinationComparedBytes": 1064,
    "expectedDestinationSha256": [
      "03c0e6c71478a64968244db689e43ae3add6880e932e2d0772a5773e9298037d",
      "e5ade61b1e792df794523e2a06aed3dc47b177d1994b14e0d3f97fe0b4877671",
      "48c160a1b80878adb67162d0ad1533ee91668d31a43e932c213879e5c0e79d9c",
      "bc03f20bd3c207de8bdbb56a18a831a010e6c1567856e5a03c65ef0ec2128ade",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295"
    ],
    "expectedDestinationSizes": [
      112,
      112,
      124,
      124,
      124,
      124,
      172,
      172
    ],
    "expectedEofZeroResults": 2,
    "expectedOffsets": [
      [
        17,
        29
      ],
      [
        17,
        29
      ],
      [
        41,
        29
      ],
      [
        41,
        62
      ],
      [
        68,
        89
      ],
      [
        68,
        89
      ],
      [
        193,
        172
      ],
      [
        193,
        172
      ]
    ],
    "expectedSourceComparedBytes": 386,
    "expectedSourceSha256": "c800c12bc52198f87971bc997c4dcbe8ed30b2d95acbed94bc26dc7bebcb0c32",
    "fixtureAssertions": 12,
    "hostCopyFileRangeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidCopyFileRangeExecuted": false,
    "bothExplicitOffsetsPreservedVerified": true,
    "bothImplicitOffsetsAdvancedVerified": true,
    "cleanupError": false,
    "closedDescriptors": 2,
    "comparedBytes": 1450,
    "concurrentWritersTested": false,
    "copiedBytes": 129,
    "crashPersistenceTested": false,
    "crossFilesystemCopyTested": false,
    "destinationComparedBytes": 1064,
    "distinctSameFilesystemFilesVerified": true,
    "emulatorExecuted": false,
    "eofZeroResults": 2,
    "evidenceKind": "host_linux_owned_copy_file_range_offsets",
    "expectedDestinationSha256": [
      "03c0e6c71478a64968244db689e43ae3add6880e932e2d0772a5773e9298037d",
      "e5ade61b1e792df794523e2a06aed3dc47b177d1994b14e0d3f97fe0b4877671",
      "48c160a1b80878adb67162d0ad1533ee91668d31a43e932c213879e5c0e79d9c",
      "bc03f20bd3c207de8bdbb56a18a831a010e6c1567856e5a03c65ef0ec2128ade",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295"
    ],
    "expectedSourceSha256": "c800c12bc52198f87971bc997c4dcbe8ed30b2d95acbed94bc26dc7bebcb0c32",
    "explicitEofNoExtensionVerified": true,
    "explicitSourceTailAndImplicitDestinationVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostCopyFileRangeVerified": true,
    "hostMachine": "x86_64",
    "implicitEofNoChangeVerified": true,
    "implicitSourceOnlyAdvancedVerified": true,
    "implicitTailAndZeroGapVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedCopyCounts": [
      33,
      24,
      33,
      27,
      0,
      12,
      0
    ],
    "observedDestinationSha256": [
      "03c0e6c71478a64968244db689e43ae3add6880e932e2d0772a5773e9298037d",
      "e5ade61b1e792df794523e2a06aed3dc47b177d1994b14e0d3f97fe0b4877671",
      "48c160a1b80878adb67162d0ad1533ee91668d31a43e932c213879e5c0e79d9c",
      "bc03f20bd3c207de8bdbb56a18a831a010e6c1567856e5a03c65ef0ec2128ade",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "77c510800a043e518f78ceb497a96e98e57307e0bd42f765a6856b807334e69f",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295",
      "22241bb12e94361a8c9a7c1d7c2140aec18db0f261e15bfa56e09dc21a8c8295"
    ],
    "observedDestinationSizes": [
      112,
      112,
      124,
      124,
      124,
      124,
      172,
      172
    ],
    "observedOffsets": [
      [
        17,
        29
      ],
      [
        17,
        29
      ],
      [
        41,
        29
      ],
      [
        41,
        62
      ],
      [
        68,
        89
      ],
      [
        68,
        89
      ],
      [
        193,
        172
      ],
      [
        193,
        172
      ]
    ],
    "observedSourceSha256": [
      "c800c12bc52198f87971bc997c4dcbe8ed30b2d95acbed94bc26dc7bebcb0c32",
      "c800c12bc52198f87971bc997c4dcbe8ed30b2d95acbed94bc26dc7bebcb0c32"
    ],
    "outcome": "host_copy_file_range_oracle_pass",
    "overlappingSameFileCopyTested": false,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalAllocationVerified": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48150360101",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceComparedBytes": 386,
    "sourceRevision": "9a26d6db5c271f5103a7a063eb60e155f7ca79bf",
    "sourceUnchangedVerified": true,
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "zeroCopyPerformanceVerified": false
  },
  "artifact": {
    "id": 16209953887,
    "name": "black-host-copy-file-range-aggregate",
    "sizeBytes": 1318,
    "digest": "sha256:ae1bac260631d56a2be1e61a921998dda1705b286c71c3ec26cd9f31af75098c",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "778bc077b1f37a947ce8811ba2cbb348b72b6b88",
    "workflow": "2933a40ed35a1b883dc03638eec957d9a235d626"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact copy file range observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_copy_file_range_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostCopyFileRangeExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","bothExplicitOffsetsPreservedVerified","bothImplicitOffsetsAdvancedVerified","distinctSameFilesystemFilesVerified","explicitEofNoExtensionVerified","explicitSourceTailAndImplicitDestinationVerified","hostCopyFileRangeVerified","implicitEofNoChangeVerified","implicitSourceOnlyAdvancedVerified","implicitTailAndZeroGapVerified","nonRoot","sourceUnchangedVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidCopyFileRangeExecuted","cleanupError","concurrentWritersTested","crashPersistenceTested","crossFilesystemCopyTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","overlappingSameFileCopyTested","packageInstallAttempted","permissionsChanged","physicalAllocationVerified","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified","zeroCopyPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.copiedBytes===129&&a.destinationComparedBytes===1064&&a.sourceComparedBytes===386&&a.comparedBytes===1450&&a.eofZeroResults===2&&a.closedDescriptors===2,"counts");
 req(equal(a.observedCopyCounts,[33,24,33,27,0,12,0])&&equal(a.observedDestinationSizes,[112,112,124,124,124,124,172,172])&&equal(a.observedOffsets,[[17,29],[17,29],[41,29],[41,62],[68,89],[68,89],[193,172],[193,172]]),"trace");
 req(a.observedCopyCounts.reduce((x,y)=>x+y,0)===a.copiedBytes&&a.observedCopyCounts.filter(x=>x===0).length===a.eofZeroResults&&a.observedDestinationSizes.reduce((x,y)=>x+y,0)===a.destinationComparedBytes&&a.destinationComparedBytes+a.sourceComparedBytes===a.comparedBytes,"accounting");
 req(a.copiedBytes===s.expectedCopiedBytes&&a.destinationComparedBytes===s.expectedDestinationComparedBytes&&a.sourceComparedBytes===s.expectedSourceComparedBytes&&a.comparedBytes===s.expectedComparedBytes&&a.eofZeroResults===s.expectedEofZeroResults&&equal(a.observedCopyCounts,s.expectedCopyCounts)&&equal(a.observedDestinationSizes,s.expectedDestinationSizes)&&equal(a.observedOffsets,s.expectedOffsets)&&equal(a.observedDestinationSha256,a.expectedDestinationSha256)&&equal(a.expectedDestinationSha256,s.expectedDestinationSha256)&&a.expectedSourceSha256===s.expectedSourceSha256&&equal(a.observedSourceSha256,[a.expectedSourceSha256,a.expectedSourceSha256]),"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===132&&r.priorArchiveVerification.comparedBytes===111&&r.priorArchiveVerification.consumedRecords===4&&r.priorArchiveVerification.zeroLengthRecords===1&&r.priorArchiveVerification.androidDatagramPendingLengthExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_copy_file_range/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-copy-file-range.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===170,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,copiedBytes:129,comparedBytes:1450,eofZeroResults:2,hostCopyFileRangeVerified:true,androidCopyFileRangeExecuted:false}));
