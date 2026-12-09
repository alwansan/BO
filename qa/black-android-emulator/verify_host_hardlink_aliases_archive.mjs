import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48284808860.json"));
const expected={
  "run": 48284808860,
  "job": 148236512534,
  "sourceRevision": "b108ead49fc9fb30d73939c0e0adb7e316f3ac7c",
  "workflowConclusion": "success",
  "regressionRun": 48284808614,
  "regressionJob": 148236512586,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48283219559,
    "archiveOnly": true,
    "negativeControlsRejected": 182,
    "comparedBytes": 291,
    "sentBytes": 190,
    "copiedBytes": 136,
    "hostMmsgBatchesVerified": true,
    "androidMmsgBatchesExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 15,
    "expectedComparedBytes": 3874,
    "expectedImageSha256": [
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ]
    ],
    "expectedLinkCalls": 2,
    "expectedLinkRows": [
      [
        1,
        1,
        1
      ],
      [
        2,
        2,
        2,
        2
      ],
      [
        3,
        3,
        3,
        3,
        3
      ],
      [
        3,
        3,
        3,
        3,
        3
      ],
      [
        2,
        2,
        2,
        2
      ],
      [
        1,
        1,
        1
      ],
      [
        0,
        0
      ]
    ],
    "expectedMissingNameChecks": 9,
    "expectedOffsetRows": [
      [
        13,
        39,
        0
      ],
      [
        13,
        39,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0
      ],
      [
        13,
        39,
        0
      ],
      [
        13,
        39
      ]
    ],
    "expectedPatchBytes": 31,
    "expectedPresence": [
      [
        1,
        0,
        0
      ],
      [
        1,
        1,
        0
      ],
      [
        1,
        1,
        1
      ],
      [
        1,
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
        1
      ],
      [
        0,
        0,
        0
      ]
    ],
    "expectedReadCounts": [
      3,
      4,
      5,
      5,
      4,
      3,
      2
    ],
    "expectedUnlinkCalls": 3,
    "fixtureAssertions": 14,
    "hostHardlinkAliasesExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasFromAliasVerified": true,
    "allOwnedObjectsRetired": true,
    "androidHardlinkAliasesExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 15,
    "comparedBytes": 3874,
    "concurrentObserverTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_hardlink_aliases",
    "exactLinkCountsVerified": true,
    "expectedImageSha256": [
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ]
    ],
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostHardlinkAliasesVerified": true,
    "hostMachine": "x86_64",
    "independentOffsetsPreservedVerified": true,
    "lastUnlinkedOpenReadVerified": true,
    "linkCalls": 2,
    "missingNameChecks": 9,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491",
        "fc0bd8b26dc54ecaf9710f06fc286f340dd61f9ac5741c533678ed9ab1590491"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ],
      [
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd",
        "aa1d825aeae71add991fe4ece0c2b8d9d5fc36975eb83295c92e520ed774acbd"
      ]
    ],
    "observedLinkRows": [
      [
        1,
        1,
        1
      ],
      [
        2,
        2,
        2,
        2
      ],
      [
        3,
        3,
        3,
        3,
        3
      ],
      [
        3,
        3,
        3,
        3,
        3
      ],
      [
        2,
        2,
        2,
        2
      ],
      [
        1,
        1,
        1
      ],
      [
        0,
        0
      ]
    ],
    "observedOffsetRows": [
      [
        13,
        39,
        0
      ],
      [
        13,
        39,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0,
        0
      ],
      [
        13,
        39,
        0,
        0
      ],
      [
        13,
        39,
        0
      ],
      [
        13,
        39
      ]
    ],
    "observedPresence": [
      [
        1,
        0,
        0
      ],
      [
        1,
        1,
        0
      ],
      [
        1,
        1,
        1
      ],
      [
        1,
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
        1
      ],
      [
        0,
        0,
        0
      ]
    ],
    "observedReadCounts": [
      3,
      4,
      5,
      5,
      4,
      3,
      2
    ],
    "outcome": "host_hardlink_aliases_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 31,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalReclamationVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "remainingAliasesPreservedVerified": true,
    "renameTested": false,
    "run": "48284808860",
    "sameOwnedIdentityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedRewriteVerified": true,
    "sourceRevision": "b108ead49fc9fb30d73939c0e0adb7e316f3ac7c",
    "stage": "complete",
    "symlinkTested": false,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unlinkCalls": 3
  },
  "artifact": {
    "id": 16272453800,
    "name": "black-host-hardlink-aliases-aggregate",
    "sizeBytes": 1116,
    "digest": "sha256:ad0f00dffb8cc51ccb013c00d9cbb16d205f8fe6c0c581a6b68c086010c4db7c",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "49dc6bd2329e37ec8b2f1323585337f15af4ac1a",
    "workflow": "44c497ba4a34a5bcdfef4a0b534407e43b0e6ce0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact hard-link alias observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_hardlink_aliases_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostHardlinkAliasesExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["aliasFromAliasVerified","allOwnedObjectsRetired","exactLinkCountsVerified","hostHardlinkAliasesVerified","independentOffsetsPreservedVerified","lastUnlinkedOpenReadVerified","remainingAliasesPreservedVerified","sameOwnedIdentityVerified","sharedRewriteVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidHardlinkAliasesExecuted","cleanupError","concurrentObserverTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalReclamationVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","renameTested","sdkProvisionAttempted","sharedGameplayVerified","symlinkTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const presence=[[1,0,0],[1,1,0],[1,1,1],[1,1,1],[0,1,1],[0,0,1],[0,0,0]],counts=presence.map(row=>row.reduce((x,y)=>x+y,0)),reads=counts.map(x=>x+2),fresh=counts.reduce((x,y)=>x+y,0);
 req(eq(a.observedPresence,presence)&&eq(a.observedReadCounts,reads)&&eq(a.observedLinkRows,counts.map((x,i)=>Array(reads[i]).fill(x)))&&eq(a.observedOffsetRows,reads.map(n=>[13,39,...Array(n-2).fill(0)])),"identity trace");
 req(a.comparedBytes===149*reads.reduce((x,y)=>x+y,0)&&a.comparedBytes===3874&&a.missingNameChecks===21-fresh&&a.closedDescriptors===fresh+3&&a.linkCalls===2&&a.unlinkCalls===3&&a.patchBytes===31,"counts");
 for(const k of ["Presence","LinkRows","OffsetRows","ReadCounts","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.missingNameChecks===s.expectedMissingNameChecks&&a.closedDescriptors===s.expectedClosedDescriptors&&a.linkCalls===s.expectedLinkCalls&&a.unlinkCalls===s.expectedUnlinkCalls&&a.patchBytes===s.expectedPatchBytes,"reference");
 req(a.observedImageSha256.every((row,i)=>row.length===reads[i]&&row.every(x=>x===a.observedImageSha256[i<3?0:3][0]))&&a.observedImageSha256[0][0]!==a.observedImageSha256[3][0],"shared rewrite");
 req(r.priorArchiveVerification.negativeControlsRejected===182&&r.priorArchiveVerification.androidMmsgBatchesExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_hardlink_aliases/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-hardlink-aliases.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===318,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:3874,linkCalls:2,unlinkCalls:3,hostHardlinkAliasesVerified:true,androidHardlinkAliasesExecuted:false}));
