import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48345138335.json"));
const expected={
  "run": 48345138335,
  "job": 148450021343,
  "sourceRevision": "64d82a5ad985a06f69ab824a0951339ed1bd4e23",
  "workflowConclusion": "success",
  "regressionRun": 48345138193,
  "regressionJob": 148450021298,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48343117073,
    "archiveOnly": true,
    "negativeControlsRejected": 393,
    "comparedBytes": 320,
    "pselectCalls": 7,
    "hostPselectSetsVerified": true,
    "androidPselectSetsExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 4,
    "expectedComparedBytes": 640,
    "expectedIdentityGroups": [
      0,
      0,
      1,
      1
    ],
    "expectedIoctlCalls": 4,
    "expectedModeSnapshots": 5,
    "expectedModes": [
      [
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        0,
        0,
        1,
        1
      ],
      [
        0,
        0,
        0,
        0
      ]
    ],
    "expectedPayloadBytes": 248,
    "expectedReadBufferSha256": [
      [
        "3ad5e39c32cbc245c2ecdb22ef31e1dd998b11061a413f040cfa764b1a74bc95",
        "66068f7e7d9dbce6b9e5859ff8c23237d676943b611bc1ab95a945ef37ebfd5a"
      ],
      [
        "19d84136f4f37208ab7209f10d4cabe66e6e1a874c9c36db9d64857acde00ec1",
        "9863cbe67d4d7dd8f1030d5f546533e28e20b2535f96a7c84d7afe69cb02c802"
      ],
      [
        "b3cb2425509fd91d64272ba69b69fe1c05e542529182548b00b3c34a8753adea",
        "e3003a471a006e5e492aa683341dd2b3b863ffbad6d02351b00957438cead8fc"
      ],
      [
        "228e11418a63a27590bb44c581ec8d0aed300f0e52da7efb02009251734ef7c8",
        "39e20aa7ab67406368a5b5ae3fc645fcc509f7bad5bee38fa3626640a9553c0a"
      ],
      [
        "44d3eebad320af895262149521f300c210152600b240b752ddb7cb6a69a4e247",
        "7ed9b55cbefc37821f78e177e5b6ed728f610e99a2d235f3f415087f8dfe0272"
      ]
    ],
    "expectedReadCalls": 10,
    "expectedReadLengths": [
      [
        17,
        19
      ],
      [
        23,
        27
      ],
      [
        29,
        13
      ],
      [
        31,
        41
      ],
      [
        37,
        11
      ]
    ],
    "expectedSendCalls": 10,
    "expectedToggles": [
      [
        1,
        1
      ],
      [
        3,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        0
      ]
    ],
    "expectedTransferSpecs": [
      [
        [
          0,
          3,
          17,
          17
        ],
        [
          2,
          1,
          59,
          19
        ]
      ],
      [
        [
          1,
          2,
          113,
          23
        ],
        [
          3,
          0,
          149,
          27
        ]
      ],
      [
        [
          0,
          3,
          197,
          29
        ],
        [
          2,
          1,
          31,
          13
        ]
      ],
      [
        [
          1,
          2,
          71,
          31
        ],
        [
          3,
          0,
          101,
          41
        ]
      ],
      [
        [
          0,
          3,
          131,
          37
        ],
        [
          2,
          1,
          181,
          11
        ]
      ]
    ],
    "fixtureAssertions": 14,
    "hostFionbioSharingExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFionbioSharingExecuted": false,
    "blockingRestorationVerified": true,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 4,
    "comparedBytes": 640,
    "concurrentMutationTested": false,
    "crossProcessInheritanceTested": false,
    "deniedOperationsTested": false,
    "duplicateModeSharingVerified": true,
    "emptyBlockingReadAttempted": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_fionbio_sharing",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFionbioSharingVerified": true,
    "hostMachine": "x86_64",
    "independentPeerModeIsolationVerified": true,
    "ioctlCalls": 4,
    "modeSnapshots": 5,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedIdentityGroups": [
      0,
      0,
      1,
      1
    ],
    "observedModes": [
      [
        0,
        0,
        0,
        0
      ],
      [
        1,
        1,
        0,
        0
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        0,
        0,
        1,
        1
      ],
      [
        0,
        0,
        0,
        0
      ]
    ],
    "observedReadBufferSha256": [
      [
        "3ad5e39c32cbc245c2ecdb22ef31e1dd998b11061a413f040cfa764b1a74bc95",
        "66068f7e7d9dbce6b9e5859ff8c23237d676943b611bc1ab95a945ef37ebfd5a"
      ],
      [
        "19d84136f4f37208ab7209f10d4cabe66e6e1a874c9c36db9d64857acde00ec1",
        "9863cbe67d4d7dd8f1030d5f546533e28e20b2535f96a7c84d7afe69cb02c802"
      ],
      [
        "b3cb2425509fd91d64272ba69b69fe1c05e542529182548b00b3c34a8753adea",
        "e3003a471a006e5e492aa683341dd2b3b863ffbad6d02351b00957438cead8fc"
      ],
      [
        "228e11418a63a27590bb44c581ec8d0aed300f0e52da7efb02009251734ef7c8",
        "39e20aa7ab67406368a5b5ae3fc645fcc509f7bad5bee38fa3626640a9553c0a"
      ],
      [
        "44d3eebad320af895262149521f300c210152600b240b752ddb7cb6a69a4e247",
        "7ed9b55cbefc37821f78e177e5b6ed728f610e99a2d235f3f415087f8dfe0272"
      ]
    ],
    "observedReadLengths": [
      [
        17,
        19
      ],
      [
        23,
        27
      ],
      [
        29,
        13
      ],
      [
        31,
        41
      ],
      [
        37,
        11
      ]
    ],
    "observedToggles": [
      [
        1,
        1
      ],
      [
        3,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        0
      ]
    ],
    "observedTransferSpecs": [
      [
        [
          0,
          3,
          17,
          17
        ],
        [
          2,
          1,
          59,
          19
        ]
      ],
      [
        [
          1,
          2,
          113,
          23
        ],
        [
          3,
          0,
          149,
          27
        ]
      ],
      [
        [
          0,
          3,
          197,
          29
        ],
        [
          2,
          1,
          31,
          13
        ]
      ],
      [
        [
          1,
          2,
          71,
          31
        ],
        [
          3,
          0,
          101,
          41
        ]
      ],
      [
        [
          0,
          3,
          131,
          37
        ],
        [
          2,
          1,
          181,
          11
        ]
      ]
    ],
    "outcome": "host_fionbio_sharing_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 248,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "readCalls": 10,
    "run": "48345138335",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 10,
    "sharedGameplayVerified": false,
    "sourceRevision": "64d82a5ad985a06f69ab824a0951339ed1bd4e23",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedOtherFlagsIdentityVerified": true,
    "untouchedReadBufferTailsVerified": true,
    "validTransfersInAllModesVerified": true
  },
  "artifact": {
    "id": 16305042435,
    "name": "black-host-fionbio-sharing-aggregate",
    "sizeBytes": 1483,
    "digest": "sha256:99644bfcd0a086736e564feba1fb45919b4ca6f13db781e52eda216f2aea9317",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "ef4f91fa5f1950bb51aba8b8fe40a27305a7cf39",
    "workflow": "0e83b2cf546639e6755f0d634cb1e562fc45c1fa"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact FIONBIO observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_fionbio_sharing_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostFionbioSharingExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","blockingRestorationVerified","cloexecVerified","duplicateModeSharingVerified","hostFionbioSharingVerified","independentPeerModeIsolationVerified","nonRoot","unchangedOtherFlagsIdentityVerified","untouchedReadBufferTailsVerified","validTransfersInAllModesVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidFionbioSharingExecuted","cleanupError","concurrentMutationTested","crossProcessInheritanceTested","deniedOperationsTested","emptyBlockingReadAttempted","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const groups=[0,0,1,1],toggles=[[1,1],[3,1],[0,0],[2,0]],state=[0,0],modes=[groups.map(g=>state[g])];
 for(const [slot,value] of toggles){state[groups[slot]]=value;modes.push(groups.map(g=>state[g]));}
 const transfers=[[[0,3,17,17],[2,1,59,19]],[[1,2,113,23],[3,0,149,27]],[[0,3,197,29],[2,1,31,13]],[[1,2,71,31],[3,0,101,41]],[[0,3,131,37],[2,1,181,11]]];
 const hashes=[],lengths=[];let bytes=0,calls=0;
 for(const row of transfers){const h=[],z=[];for(const [from,to,seed,n] of row){req(groups[from]!==groups[to]&&n>0&&n<64,"valid transfer");const buf=Buffer.alloc(64,0xa5);data(seed,n).copy(buf);h.push(sha(buf));z.push(n);bytes+=n;calls++;}hashes.push(h);lengths.push(z);}
 for(const [key,value] of Object.entries({IdentityGroups:groups,Toggles:toggles,Modes:modes,TransferSpecs:transfers,ReadLengths:lengths,ReadBufferSha256:hashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({IoctlCalls:toggles.length,ModeSnapshots:modes.length,SendCalls:calls,ReadCalls:calls,PayloadBytes:bytes,ComparedBytes:calls*64,ClosedDescriptors:4})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(bytes===248&&calls===10&&calls*64===640&&eq(modes[0],modes[4]),"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===393&&r.priorArchiveVerification.androidPselectSetsExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_fionbio_sharing/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-fionbio-sharing.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===262,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,ioctlCalls:record.aggregate.ioctlCalls,hostFionbioSharingVerified:true,androidFionbioSharingExecuted:false}));
