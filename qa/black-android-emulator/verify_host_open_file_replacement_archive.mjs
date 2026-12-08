import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48146403307.json"));
const expected={
  "run": 48146403307,
  "job": 147761458670,
  "sourceRevision": "7bfc2cfd09d636f3a467f6cf6fafe6fedccfa747",
  "workflowConclusion": "success",
  "regressionRun": 48146402778,
  "regressionJob": 147761457269,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48144522068,
    "archiveOnly": true,
    "negativeControlsRejected": 111,
    "comparedBytes": 120,
    "credentialRecords": 4,
    "hostMessageCredentialsVerified": true,
    "androidMessageCredentialsExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 723,
    "expectedLinkCounts": [
      [
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        0
      ]
    ],
    "expectedOffsets": [
      [
        11,
        23
      ],
      [
        11,
        23,
        0
      ],
      [
        11,
        23,
        0
      ],
      [
        11,
        23,
        0
      ]
    ],
    "expectedPayloadSha256": "faf3ea165fde1f558a3f6814ee7c323f8cadd2991c1a7b03e72acd232c8f3d08",
    "expectedReadCounts": [
      67,
      91,
      67,
      91,
      67,
      91,
      91,
      91,
      67
    ],
    "expectedReadbacks": 9,
    "expectedRoles": [
      "old",
      "stage",
      "old",
      "fresh",
      "old",
      "fresh",
      "stage",
      "fresh",
      "old"
    ],
    "fixtureAssertions": 9,
    "hostOpenFileReplacementExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allNamesAbsentVerified": true,
    "allOwnedObjectsRetired": true,
    "androidFileReplacementExecuted": false,
    "atomicVisibilityUnderConcurrencyTested": false,
    "cleanupError": false,
    "closedDescriptors": 3,
    "comparedBytes": 723,
    "crashPersistenceTested": false,
    "crossFilesystemReplacementTested": false,
    "distinctOwnedFilesVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_open_file_replacement_unlink",
    "expectedPayloadSha256": "faf3ea165fde1f558a3f6814ee7c323f8cadd2991c1a7b03e72acd232c8f3d08",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostOpenFileReplacementVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedLinkCounts": [
      [
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        0
      ]
    ],
    "observedOffsets": [
      [
        11,
        23
      ],
      [
        11,
        23,
        0
      ],
      [
        11,
        23,
        0
      ],
      [
        11,
        23,
        0
      ]
    ],
    "observedPayloadSha256": "faf3ea165fde1f558a3f6814ee7c323f8cadd2991c1a7b03e72acd232c8f3d08",
    "observedReadCounts": [
      67,
      91,
      67,
      91,
      67,
      91,
      91,
      91,
      67
    ],
    "observedRoles": [
      "old",
      "stage",
      "old",
      "fresh",
      "old",
      "fresh",
      "stage",
      "fresh",
      "old"
    ],
    "oldInodePatchIsolatedVerified": true,
    "oldOpenDescriptorSurvivesReplacementVerified": true,
    "outcome": "host_open_file_replacement_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalReclamationVerified": false,
    "positionalIoPreservesOffsetsVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "readbacks": 9,
    "replacementIdentityVerified": true,
    "run": "48146403307",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "7bfc2cfd09d636f3a467f6cf6fafe6fedccfa747",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unlinkedDescriptorsReadableVerified": true
  },
  "artifact": {
    "id": 16207164896,
    "name": "black-host-open-file-replacement-aggregate",
    "sizeBytes": 963,
    "digest": "sha256:14933642a19b523ba82703026d10f3a1b43aeb354d688bba440a480aaaa6539d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "acd4ef3605cd9c3e487782d12459592e48aca0c1",
    "workflow": "6507e71237ef529f60e083a179d0d3f080041813"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact open file replacement observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_open_file_replacement_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostOpenFileReplacementExecuted===false&&s.fixtureAssertions===9,"reference self-test");
 for(const k of ["allNamesAbsentVerified","allOwnedObjectsRetired","distinctOwnedFilesVerified","hostOpenFileReplacementVerified","nonRoot","oldInodePatchIsolatedVerified","oldOpenDescriptorSurvivesReplacementVerified","positionalIoPreservesOffsetsVerified","replacementIdentityVerified","temporaryDirectoryRetired","unlinkedDescriptorsReadableVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidFileReplacementExecuted","atomicVisibilityUnderConcurrencyTested","cleanupError","crashPersistenceTested","crossFilesystemReplacementTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalReclamationVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.closedDescriptors===3&&a.comparedBytes===723&&a.readbacks===9,"counts");
 req(equal(a.observedRoles,["old","stage","old","fresh","old","fresh","stage","fresh","old"])&&equal(a.observedReadCounts,[67,91,67,91,67,91,91,91,67])&&equal(a.observedLinkCounts,[[1,1],[0,1,1],[0,0,0]])&&equal(a.observedOffsets,[[11,23],[11,23,0],[11,23,0],[11,23,0]]),"trace");
 req(a.observedRoles.length===a.readbacks&&a.observedReadCounts.length===a.readbacks&&a.observedReadCounts.reduce((x,y)=>x+y,0)===a.comparedBytes,"accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.readbacks===s.expectedReadbacks&&equal(a.observedRoles,s.expectedRoles)&&equal(a.observedReadCounts,s.expectedReadCounts)&&equal(a.observedLinkCounts,s.expectedLinkCounts)&&equal(a.observedOffsets,s.expectedOffsets)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===111&&r.priorArchiveVerification.comparedBytes===120&&r.priorArchiveVerification.credentialRecords===4&&r.priorArchiveVerification.androidMessageCredentialsExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_open_file_replacement/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-open-file-replacement.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===147,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:723,readbacks:9,closedDescriptors:3,hostOpenFileReplacementVerified:true,androidFileReplacementExecuted:false}));
