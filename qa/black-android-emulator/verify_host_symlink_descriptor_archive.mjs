import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48332581711.json"));
const expected={
  "run": 48332581711,
  "job": 148404799999,
  "sourceRevision": "88f526567e9871a27bd3b769553dff87aad37b47",
  "workflowConclusion": "success",
  "regressionRun": 48332581526,
  "regressionJob": 148404799991,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48330496745,
    "archiveOnly": true,
    "negativeControlsRejected": 187,
    "comparedBytes": 1170,
    "openCalls": 6,
    "hostOpenat2PositiveVerified": true,
    "androidOpenat2PositiveExecuted": false
  },
  "selfTest": {
    "expectedBufferSha256": [
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ]
    ],
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 1040,
    "expectedIdentityGroups": [
      [
        0,
        0
      ],
      [
        0,
        0
      ],
      [
        0,
        0,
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
        1
      ]
    ],
    "expectedLinkCounts": [
      [
        1,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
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
        0
      ]
    ],
    "expectedMetadataViews": 13,
    "expectedPayloadBytes": 124,
    "expectedReadCounts": [
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ],
        [
          3,
          9
        ],
        [
          3,
          9
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          9
        ],
        [
          3,
          9
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          9
        ]
      ]
    ],
    "expectedReadlinkCalls": 26,
    "expectedSizes": [
      [
        5,
        5
      ],
      [
        5,
        5
      ],
      [
        5,
        5,
        9,
        9
      ],
      [
        5,
        9,
        9
      ],
      [
        5,
        9
      ]
    ],
    "expectedViews": [
      [
        "old-fd",
        "original-name"
      ],
      [
        "old-fd",
        "moved-name"
      ],
      [
        "old-fd",
        "moved-name",
        "new-fd",
        "original-name"
      ],
      [
        "old-fd",
        "new-fd",
        "original-name"
      ],
      [
        "old-fd",
        "new-fd"
      ]
    ],
    "fixtureAssertions": 14,
    "hostSymlinkDescriptorExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSymlinkDescriptorExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 1040,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "deniedOperationsTested": false,
    "emptyPathDescriptorVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_symlink_descriptor",
    "exactTruncationAndUntouchedBufferVerified": true,
    "externalNetworkUsed": false,
    "externalTargetAccessed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSymlinkDescriptorVerified": true,
    "metadataViews": 13,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedBufferSha256": [
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ],
      [
        [
          "c9bb064f4cf17f62c7fe52305ab42a80fd49edab176f33b94cecd07f21b48ac4",
          "b16efbb564f10c571f42773c9126fdff08d8b7134c6e03de17bd489321be3473"
        ],
        [
          "2838901fd63d0425c83d02382667cf5caad547fc30fb0954aea9a3541a9313a7",
          "9834c2364844eb60f9e463918fb3340d569e4fa7bfcb81b5ed0ddf52ef47cd44"
        ]
      ]
    ],
    "observedIdentityGroups": [
      [
        0,
        0
      ],
      [
        0,
        0
      ],
      [
        0,
        0,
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
        1
      ]
    ],
    "observedLinkCounts": [
      [
        1,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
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
        0
      ]
    ],
    "observedReadCounts": [
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          5
        ],
        [
          3,
          9
        ],
        [
          3,
          9
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          9
        ],
        [
          3,
          9
        ]
      ],
      [
        [
          3,
          5
        ],
        [
          3,
          9
        ]
      ]
    ],
    "observedSizes": [
      [
        5,
        5
      ],
      [
        5,
        5
      ],
      [
        5,
        5,
        9,
        9
      ],
      [
        5,
        9,
        9
      ],
      [
        5,
        9
      ]
    ],
    "observedViews": [
      [
        "old-fd",
        "original-name"
      ],
      [
        "old-fd",
        "moved-name"
      ],
      [
        "old-fd",
        "moved-name",
        "new-fd",
        "original-name"
      ],
      [
        "old-fd",
        "new-fd",
        "original-name"
      ],
      [
        "old-fd",
        "new-fd"
      ]
    ],
    "outcome": "host_symlink_descriptor_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 124,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "readlinkCalls": 26,
    "renameContinuityVerified": true,
    "replacementIdentityIsolationVerified": true,
    "run": "48332581711",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "88f526567e9871a27bd3b769553dff87aad37b47",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedDescriptorFlagsVerified": true,
    "unlinkedDescriptorReadbackVerified": true
  },
  "artifact": {
    "id": 16299092591,
    "name": "black-host-symlink-descriptor-aggregate",
    "sizeBytes": 1223,
    "digest": "sha256:4de1f974932ef16ecfc3d0fa76641d09995531d9d03558bd0eb9d11a15f14c27",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "e200310a011383fe5a407386685cc298591e3716",
    "workflow": "a8ace9eedb9982922d14346dd7bb7b86fac43ad7"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact symlink descriptor observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_symlink_descriptor_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostSymlinkDescriptorExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","emptyPathDescriptorVerified","exactTruncationAndUntouchedBufferVerified","hostSymlinkDescriptorVerified","nonRoot","renameContinuityVerified","replacementIdentityIsolationVerified","temporaryDirectoryRetired","unchangedDescriptorFlagsVerified","unlinkedDescriptorReadbackVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidSymlinkDescriptorExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","deniedOperationsTested","emulatorExecuted","externalNetworkUsed","externalTargetAccessed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const views=[["old-fd","original-name"],["old-fd","moved-name"],["old-fd","moved-name","new-fd","original-name"],["old-fd","new-fd","original-name"],["old-fd","new-fd"]];
 const states=[{old:1,new:0,original:0,moved:null},{old:1,new:0,original:null,moved:0},{old:1,new:1,original:1,moved:0},{old:0,new:1,original:1,moved:null},{old:0,new:0,original:null,moved:null}];
 const groups=views.map((row,i)=>row.map(x=>x==="old-fd"?0:x==="new-fd"?1:x==="original-name"?states[i].original:states[i].moved));
 const links=groups.map((row,i)=>row.map(x=>x===0?states[i].old:states[i].new));
 const text=[Buffer.from("alpha"),Buffer.from("beta-long")],caps=[3,32],sizes=groups.map(row=>row.map(x=>text[x].length));
 const counts=sizes.map(row=>row.map(x=>caps.map(c=>Math.min(x,c))));
 const hashes=groups.map(row=>row.map(x=>caps.map(c=>{const b=Buffer.alloc(40,0xa5);text[x].copy(b,0,0,Math.min(c,text[x].length));return sha(b);})));
 for(const [key,value] of Object.entries({Views:views,IdentityGroups:groups,LinkCounts:links,Sizes:sizes,ReadCounts:counts,BufferSha256:hashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 const payload=counts.flat(2).reduce((v,x)=>v+x,0),calls=counts.flat(2).length,metadata=groups.flat().length;
 req(payload===124&&a.payloadBytes===payload&&s.expectedPayloadBytes===payload&&calls===26&&a.readlinkCalls===calls&&s.expectedReadlinkCalls===calls&&metadata===13&&a.metadataViews===metadata&&s.expectedMetadataViews===metadata&&calls*40===1040&&a.comparedBytes===1040&&s.expectedComparedBytes===1040,"byte accounting");
 req(a.closedDescriptors===3&&s.expectedClosedDescriptors===3&&a.temporaryDirectoryRetired,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===187&&r.priorArchiveVerification.androidOpenat2PositiveExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_symlink_descriptor/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-symlink-descriptor.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===284,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,readlinkCalls:record.aggregate.readlinkCalls,hostSymlinkDescriptorVerified:true,androidSymlinkDescriptorExecuted:false}));
