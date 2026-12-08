import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48138548612.json"));
const expected={
  "run": 48138548612,
  "job": 147733545219,
  "sourceRevision": "9ce3faf351bcec9642eaa7ad48aefb65737797ff",
  "workflowConclusion": "success",
  "regressionRun": 48138548408,
  "regressionJob": 147733568048,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48136519795,
    "archiveOnly": true,
    "negativeControlsRejected": 111,
    "comparedBytes": 99,
    "edgeEvents": 2,
    "levelEvents": 4,
    "hostEpollEdgeLevelVerified": true,
    "androidEpollExecuted": false
  },
  "selfTest": {
    "expectedBlocked": 6,
    "expectedComparedBytes": 96,
    "expectedExclusiveAcquired": 3,
    "expectedOffsets": [
      [
        11,
        11,
        0,
        0,
        0
      ],
      [
        29,
        29,
        0,
        0,
        0
      ]
    ],
    "expectedPayloadSha256": "f2fc26f4f22a60d155d628f7d7ec26edb0a8924654eb55805a2278444aca2b24",
    "expectedSharedAcquired": 2,
    "expectedTrace": [
      [
        "A",
        "EX",
        "acquired"
      ],
      [
        "B",
        "EX",
        "blocked"
      ],
      [
        "C",
        "SH",
        "blocked"
      ],
      [
        "A",
        "CLOSE",
        "closed"
      ],
      [
        "B",
        "EX",
        "blocked"
      ],
      [
        "D",
        "CLOSE",
        "closed"
      ],
      [
        "B",
        "EX",
        "acquired"
      ],
      [
        "C",
        "SH",
        "blocked"
      ],
      [
        "B",
        "UN",
        "released"
      ],
      [
        "B",
        "SH",
        "acquired"
      ],
      [
        "C",
        "SH",
        "acquired"
      ],
      [
        "E",
        "EX",
        "blocked"
      ],
      [
        "B",
        "UN",
        "released"
      ],
      [
        "E",
        "EX",
        "blocked"
      ],
      [
        "C",
        "UN",
        "released"
      ],
      [
        "E",
        "EX",
        "acquired"
      ],
      [
        "E",
        "UN",
        "released"
      ]
    ],
    "expectedUnlocks": 4,
    "expectedWriterCloses": 2,
    "fixtureAssertions": 10,
    "hostFlockDescriptionExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "allSharedReleasedAllowsExclusiveVerified": true,
    "androidFlockExecuted": false,
    "blockedAttempts": 6,
    "cleanupError": false,
    "comparedBytes": 96,
    "contentUnchangedVerified": true,
    "crossProcessLocksTested": false,
    "duplicateAndIndependentOffsetsVerified": true,
    "duplicateRetainsExclusiveVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_file_flock_description",
    "exclusiveAcquired": 3,
    "expectedPayloadSha256": "f2fc26f4f22a60d155d628f7d7ec26edb0a8924654eb55805a2278444aca2b24",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFlockDescriptionVerified": true,
    "hostMachine": "x86_64",
    "independentSharedCoexistenceVerified": true,
    "lastDuplicateCloseReleasesVerified": true,
    "lockUpgradeTested": false,
    "mandatoryLocksTested": false,
    "nativeArm64Verified": false,
    "networkFilesystemTested": false,
    "nonRoot": true,
    "observedOffsets": [
      [
        11,
        11,
        0,
        0,
        0
      ],
      [
        29,
        29,
        0,
        0,
        0
      ]
    ],
    "observedPayloadSha256": "f2fc26f4f22a60d155d628f7d7ec26edb0a8924654eb55805a2278444aca2b24",
    "observedTrace": [
      [
        "A",
        "EX",
        "acquired"
      ],
      [
        "B",
        "EX",
        "blocked"
      ],
      [
        "C",
        "SH",
        "blocked"
      ],
      [
        "A",
        "CLOSE",
        "closed"
      ],
      [
        "B",
        "EX",
        "blocked"
      ],
      [
        "D",
        "CLOSE",
        "closed"
      ],
      [
        "B",
        "EX",
        "acquired"
      ],
      [
        "C",
        "SH",
        "blocked"
      ],
      [
        "B",
        "UN",
        "released"
      ],
      [
        "B",
        "SH",
        "acquired"
      ],
      [
        "C",
        "SH",
        "acquired"
      ],
      [
        "E",
        "EX",
        "blocked"
      ],
      [
        "B",
        "UN",
        "released"
      ],
      [
        "E",
        "EX",
        "blocked"
      ],
      [
        "C",
        "UN",
        "released"
      ],
      [
        "E",
        "EX",
        "acquired"
      ],
      [
        "E",
        "UN",
        "released"
      ]
    ],
    "outcome": "host_flock_description_oracle_pass",
    "ownedFileIdentityVerified": true,
    "ownerCloseEvents": 2,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawFilePathsRetained": false,
    "rawPayloadRetained": false,
    "remainingSharedBlocksExclusiveVerified": true,
    "run": "48138548612",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedAcquired": 2,
    "sharedGameplayVerified": false,
    "sourceRevision": "9ce3faf351bcec9642eaa7ad48aefb65737797ff",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unlocks": 4
  },
  "artifact": {
    "id": 16201609262,
    "name": "black-host-flock-description-aggregate",
    "sizeBytes": 1025,
    "digest": "sha256:9c34178a584d059c5e80d6684fae14c0920eff83fbc4867bfb27aa8427ae5d9b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "316c5d4789e40f4f8f161600186a178b7e31208f",
    "workflow": "ae54c5f693781c35b2d79553a0978da3b1d2256c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact flock description observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_flock_description_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostFlockDescriptionExecuted===false&&s.fixtureAssertions===10,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","allSharedReleasedAllowsExclusiveVerified","contentUnchangedVerified","duplicateAndIndependentOffsetsVerified","duplicateRetainsExclusiveVerified","hostFlockDescriptionVerified","independentSharedCoexistenceVerified","lastDuplicateCloseReleasesVerified","nonRoot","ownedFileIdentityVerified","remainingSharedBlocksExclusiveVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidFlockExecuted","cleanupError","crossProcessLocksTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","lockUpgradeTested","mandatoryLocksTested","nativeArm64Verified","networkFilesystemTested","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawFilePathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===96&&a.blockedAttempts===6&&a.exclusiveAcquired===3&&a.sharedAcquired===2&&a.unlocks===4&&a.ownerCloseEvents===2,"event counts");
 req(equal(a.observedTrace,[["A","EX","acquired"],["B","EX","blocked"],["C","SH","blocked"],["A","CLOSE","closed"],["B","EX","blocked"],["D","CLOSE","closed"],["B","EX","acquired"],["C","SH","blocked"],["B","UN","released"],["B","SH","acquired"],["C","SH","acquired"],["E","EX","blocked"],["B","UN","released"],["E","EX","blocked"],["C","UN","released"],["E","EX","acquired"],["E","UN","released"]])&&equal(a.observedOffsets,[[11,11,0,0,0],[29,29,0,0,0]]),"exact trace");
 req(a.observedTrace.length===17&&a.observedTrace.filter(t=>t[2]==="blocked").length===a.blockedAttempts&&a.observedTrace.filter(t=>t[1]==="EX"&&t[2]==="acquired").length===a.exclusiveAcquired&&a.observedTrace.filter(t=>t[1]==="SH"&&t[2]==="acquired").length===a.sharedAcquired&&a.observedTrace.filter(t=>t[2]==="released").length===a.unlocks&&a.observedTrace.filter(t=>t[2]==="closed").length===a.ownerCloseEvents,"event accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.blockedAttempts===s.expectedBlocked&&a.exclusiveAcquired===s.expectedExclusiveAcquired&&a.sharedAcquired===s.expectedSharedAcquired&&a.unlocks===s.expectedUnlocks&&a.ownerCloseEvents===s.expectedWriterCloses&&equal(a.observedTrace,s.expectedTrace)&&equal(a.observedOffsets,s.expectedOffsets)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===111&&r.priorArchiveVerification.comparedBytes===99&&r.priorArchiveVerification.edgeEvents===2&&r.priorArchiveVerification.levelEvents===4&&r.priorArchiveVerification.androidEpollExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_flock_description/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-flock-description.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===203,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:96,blockedAttempts:6,traceEvents:17,hostFlockDescriptionVerified:true,androidFlockExecuted:false}));
