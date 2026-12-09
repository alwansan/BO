import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48334642131.json"));
const expected={
  "run": 48334642131,
  "job": 148412172365,
  "sourceRevision": "5f9dc5fbcb661cd62030277c2547c626f1553db9",
  "workflowConclusion": "success",
  "regressionRun": 48334641973,
  "regressionJob": 148412171680,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48332581711,
    "archiveOnly": true,
    "negativeControlsRejected": 284,
    "comparedBytes": 1040,
    "readlinkCalls": 26,
    "hostSymlinkDescriptorVerified": true,
    "androidSymlinkDescriptorExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 5,
    "expectedComparedBytes": 1880,
    "expectedDupCalls": 3,
    "expectedFullReadbacks": 21,
    "expectedIdentityGroups": [
      [
        0,
        1
      ],
      [
        0,
        1,
        0,
        1
      ],
      [
        0,
        1,
        0,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1,
        1
      ],
      [
        0,
        1,
        1,
        1
      ]
    ],
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "expectedOffsets": [
      [
        11,
        29
      ],
      [
        11,
        29,
        11,
        29
      ],
      [
        18,
        42,
        18,
        42
      ],
      [
        18,
        42,
        42
      ],
      [
        18,
        42,
        42,
        42
      ],
      [
        18,
        47,
        47,
        47
      ]
    ],
    "expectedOwnedSlotReuses": 1,
    "expectedReads": [
      [
        "dup-a",
        11,
        7
      ],
      [
        "dup-b",
        29,
        13
      ],
      [
        "reused-b",
        42,
        5
      ]
    ],
    "expectedSequentialBytes": 25,
    "expectedSizes": [
      [
        97,
        83
      ],
      [
        97,
        83,
        97,
        83
      ],
      [
        97,
        83,
        97,
        83
      ],
      [
        97,
        83,
        83
      ],
      [
        97,
        83,
        83,
        83
      ],
      [
        97,
        83,
        83,
        83
      ]
    ],
    "expectedViews": [
      [
        "a",
        "b"
      ],
      [
        "a",
        "b",
        "dup-a",
        "dup-b"
      ],
      [
        "a",
        "b",
        "dup-a",
        "dup-b"
      ],
      [
        "a",
        "b",
        "dup-b"
      ],
      [
        "a",
        "b",
        "reused-b",
        "dup-b"
      ],
      [
        "a",
        "b",
        "reused-b",
        "dup-b"
      ]
    ],
    "fixtureAssertions": 14,
    "hostDupfdAllocationExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "allocationMinimumVerified": true,
    "androidDupfdAllocationExecuted": false,
    "ascendingAllocationVerified": true,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 5,
    "comparedBytes": 1880,
    "concurrentAllocationTested": false,
    "crossProcessInheritanceTested": false,
    "deniedOperationsTested": false,
    "descriptorLimitChanged": false,
    "dupCalls": 3,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_dupfd_allocation",
    "exactOwnedSlotReuseVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 21,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDupfdAllocationVerified": true,
    "hostMachine": "x86_64",
    "independentObjectOffsetsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedIdentityGroups": [
      [
        0,
        1
      ],
      [
        0,
        1,
        0,
        1
      ],
      [
        0,
        1,
        0,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1,
        1
      ],
      [
        0,
        1,
        1,
        1
      ]
    ],
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "observedOffsets": [
      [
        11,
        29
      ],
      [
        11,
        29,
        11,
        29
      ],
      [
        18,
        42,
        18,
        42
      ],
      [
        18,
        42,
        42
      ],
      [
        18,
        42,
        42,
        42
      ],
      [
        18,
        47,
        47,
        47
      ]
    ],
    "observedReads": [
      [
        "dup-a",
        11,
        7
      ],
      [
        "dup-b",
        29,
        13
      ],
      [
        "reused-b",
        42,
        5
      ]
    ],
    "observedSizes": [
      [
        97,
        83
      ],
      [
        97,
        83,
        97,
        83
      ],
      [
        97,
        83,
        97,
        83
      ],
      [
        97,
        83,
        83
      ],
      [
        97,
        83,
        83,
        83
      ],
      [
        97,
        83,
        83,
        83
      ]
    ],
    "observedViews": [
      [
        "a",
        "b"
      ],
      [
        "a",
        "b",
        "dup-a",
        "dup-b"
      ],
      [
        "a",
        "b",
        "dup-a",
        "dup-b"
      ],
      [
        "a",
        "b",
        "dup-b"
      ],
      [
        "a",
        "b",
        "reused-b",
        "dup-b"
      ],
      [
        "a",
        "b",
        "reused-b",
        "dup-b"
      ]
    ],
    "outcome": "host_dupfd_allocation_oracle_pass",
    "ownedSlotReuses": 1,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "run": "48334642131",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sequentialBytes": 25,
    "sharedDescriptionOffsetsVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "5f9dc5fbcb661cd62030277c2547c626f1553db9",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedMetadataStatusFlagsVerified": true
  },
  "artifact": {
    "id": 16300154039,
    "name": "black-host-dupfd-allocation-aggregate",
    "sizeBytes": 1089,
    "digest": "sha256:5b7e7a28ed2c411af31aaf4baf12a331a4ef3477c8862fe8c245523c4a3cf142",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "d933bde2c4642f7896ddd60aa9e171133ad0b2f4",
    "workflow": "3e15d4f45ec23d41dfa2b7e28a1d98a15d060e6c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact dupfd allocation observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_dupfd_allocation_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostDupfdAllocationExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","allocationMinimumVerified","ascendingAllocationVerified","cloexecVerified","exactOwnedSlotReuseVerified","hostDupfdAllocationVerified","independentObjectOffsetsVerified","nonRoot","sharedDescriptionOffsetsVerified","unchangedMetadataStatusFlagsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidDupfdAllocationExecuted","cleanupError","concurrentAllocationTested","crossProcessInheritanceTested","deniedOperationsTested","descriptorLimitChanged","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const owner=new Map([["a",0],["b",1]]),pos=[11,29],images=[data(17,97),data(59,83)],views=[],groups=[],offsets=[],sizes=[],hashes=[],reads=[];
 const snap=()=>{const v=[...owner.keys()];const g=v.map(x=>owner.get(x));views.push(v);groups.push(g);offsets.push(g.map(x=>pos[x]));sizes.push(g.map(x=>images[x].length));hashes.push(g.map(x=>sha(images[x])));};
 const readOne=(name,n)=>{const g=owner.get(name);req(pos[g]+n<=images[g].length,"valid read");reads.push([name,pos[g],n]);pos[g]+=n;};
 snap();owner.set("dup-a",0);owner.set("dup-b",1);snap();readOne("dup-a",7);readOne("dup-b",13);snap();owner.delete("dup-a");snap();
 owner.clear();for(const [k,g] of [["a",0],["b",1],["reused-b",1],["dup-b",1]])owner.set(k,g);snap();readOne("reused-b",5);snap();
 for(const [key,value] of Object.entries({Views:views,IdentityGroups:groups,Offsets:offsets,Sizes:sizes,ImageSha256:hashes,Reads:reads})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 const full=sizes.flat().length,fullBytes=sizes.flat().reduce((v,x)=>v+x,0),seq=reads.reduce((v,x)=>v+x[2],0);
 req(full===21&&a.fullReadbacks===full&&s.expectedFullReadbacks===full&&fullBytes===1855&&seq===25&&a.sequentialBytes===seq&&s.expectedSequentialBytes===seq&&fullBytes+seq===1880&&a.comparedBytes===1880&&s.expectedComparedBytes===1880,"byte accounting");
 req(a.dupCalls===3&&s.expectedDupCalls===3&&a.ownedSlotReuses===1&&s.expectedOwnedSlotReuses===1&&a.closedDescriptors===5&&s.expectedClosedDescriptors===5,"allocation and retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===284&&r.priorArchiveVerification.androidSymlinkDescriptorExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_dupfd_allocation/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-dupfd-allocation.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===303,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,ownedSlotReuses:record.aggregate.ownedSlotReuses,hostDupfdAllocationVerified:true,androidDupfdAllocationExecuted:false}));
