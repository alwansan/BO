import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48425685027.json"));
const expected={
  "run": 48425685027,
  "job": 148738551911,
  "sourceRevision": "77b0d9914cf5a78bcd0e77fe41804187eda7bd30",
  "workflowConclusion": "success",
  "regressionRun": 48425684880,
  "regressionJob": 148738551577,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48423875373,
    "archiveOnly": true,
    "negativeControlsRejected": 172,
    "comparedBytes": 6656,
    "mappingViews": 18,
    "hostNamedShmVerified": true,
    "androidNamedShmExecuted": false
  },
  "selfTest": {
    "expectedAcquireCalls": 6,
    "expectedAttributeDestroyCalls": 1,
    "expectedAttributeInitCalls": 1,
    "expectedChildrenReaped": 3,
    "expectedComparedBytes": 896,
    "expectedGuardComparedBytes": 448,
    "expectedGuardDigest": "369ed1081b069891998764578790448801198ab248603aa43c388a4021458b57",
    "expectedHeldRows": [
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "R"
      ],
      [
        "R",
        "R"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "-",
        "R"
      ],
      [
        "-",
        "R"
      ],
      [
        "-",
        "-"
      ]
    ],
    "expectedLockDestroyCalls": 1,
    "expectedLockInitCalls": 1,
    "expectedMaxReaders": 2,
    "expectedParentPipeCloses": 6,
    "expectedPlan": [
      [
        "p",
        "R",
        "acquire"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "acquire"
      ],
      [
        "c",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "release"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "p",
        "R",
        "release"
      ],
      [
        "c",
        "W",
        "acquire"
      ],
      [
        "c",
        "W",
        "write",
        11,
        37,
        41
      ],
      [
        "c",
        "W",
        "read"
      ],
      [
        "c",
        "W",
        "release"
      ],
      [
        "p",
        "R",
        "acquire"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "p",
        "R",
        "release"
      ],
      [
        "p",
        "W",
        "acquire"
      ],
      [
        "p",
        "W",
        "write",
        73,
        31,
        67
      ],
      [
        "p",
        "W",
        "read"
      ],
      [
        "p",
        "W",
        "release"
      ],
      [
        "c",
        "R",
        "acquire"
      ],
      [
        "c",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "release"
      ]
    ],
    "expectedReadAcquires": 4,
    "expectedReadRows": [
      [
        1,
        "p",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        3,
        "c",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        5,
        "p",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        9,
        "c",
        "W",
        "4d684fffd41e3bbe4a4ec2280f6c4f5b8f1ea148b35b9f66e3174675c37b27fe"
      ],
      [
        12,
        "p",
        "R",
        "4d684fffd41e3bbe4a4ec2280f6c4f5b8f1ea148b35b9f66e3174675c37b27fe"
      ],
      [
        16,
        "p",
        "W",
        "31747f5c0eaa2f1407228f85b2ca0a9a35c639edb5297481f572e4025b0272c7"
      ],
      [
        19,
        "c",
        "R",
        "31747f5c0eaa2f1407228f85b2ca0a9a35c639edb5297481f572e4025b0272c7"
      ]
    ],
    "expectedReadbacks": 7,
    "expectedReleaseCalls": 6,
    "expectedWriteAcquires": 2,
    "expectedWrites": [
      [
        8,
        "c",
        11,
        37,
        41
      ],
      [
        15,
        "p",
        73,
        31,
        67
      ]
    ],
    "expectedWrittenBytes": 68,
    "fixtureAssertions": 12,
    "hostProcessRwlockExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "acquireCalls": 6,
    "allOwnedObjectsRetired": true,
    "androidProcessRwlockExecuted": false,
    "attributeDestroyCalls": 1,
    "attributeInitCalls": 1,
    "balancedLocksVerified": true,
    "blockingLockTested": false,
    "childrenReaped": 3,
    "cleanupError": false,
    "comparedBytes": 896,
    "concurrentWritesTested": false,
    "crossProcessVisibilityVerified": true,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_process_rwlock",
    "exactImagesVerified": true,
    "externalNetworkUsed": false,
    "guardComparedBytes": 448,
    "guardDigest": "369ed1081b069891998764578790448801198ab248603aa43c388a4021458b57",
    "guardPreservedVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostProcessRwlockVerified": true,
    "lockDestroyCalls": 1,
    "lockInitCalls": 1,
    "mappingRetired": true,
    "maxReaders": 2,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedHeldRows": [
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "R"
      ],
      [
        "R",
        "R"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "W"
      ],
      [
        "-",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "R",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "W",
        "-"
      ],
      [
        "-",
        "-"
      ],
      [
        "-",
        "R"
      ],
      [
        "-",
        "R"
      ],
      [
        "-",
        "-"
      ]
    ],
    "observedPlan": [
      [
        "p",
        "R",
        "acquire"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "acquire"
      ],
      [
        "c",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "release"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "p",
        "R",
        "release"
      ],
      [
        "c",
        "W",
        "acquire"
      ],
      [
        "c",
        "W",
        "write",
        11,
        37,
        41
      ],
      [
        "c",
        "W",
        "read"
      ],
      [
        "c",
        "W",
        "release"
      ],
      [
        "p",
        "R",
        "acquire"
      ],
      [
        "p",
        "R",
        "read"
      ],
      [
        "p",
        "R",
        "release"
      ],
      [
        "p",
        "W",
        "acquire"
      ],
      [
        "p",
        "W",
        "write",
        73,
        31,
        67
      ],
      [
        "p",
        "W",
        "read"
      ],
      [
        "p",
        "W",
        "release"
      ],
      [
        "c",
        "R",
        "acquire"
      ],
      [
        "c",
        "R",
        "read"
      ],
      [
        "c",
        "R",
        "release"
      ]
    ],
    "observedReadRows": [
      [
        1,
        "p",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        3,
        "c",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        5,
        "p",
        "R",
        "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87"
      ],
      [
        9,
        "c",
        "W",
        "4d684fffd41e3bbe4a4ec2280f6c4f5b8f1ea148b35b9f66e3174675c37b27fe"
      ],
      [
        12,
        "p",
        "R",
        "4d684fffd41e3bbe4a4ec2280f6c4f5b8f1ea148b35b9f66e3174675c37b27fe"
      ],
      [
        16,
        "p",
        "W",
        "31747f5c0eaa2f1407228f85b2ca0a9a35c639edb5297481f572e4025b0272c7"
      ],
      [
        19,
        "c",
        "R",
        "31747f5c0eaa2f1407228f85b2ca0a9a35c639edb5297481f572e4025b0272c7"
      ]
    ],
    "observedWrites": [
      [
        8,
        "c",
        11,
        37,
        41
      ],
      [
        15,
        "p",
        73,
        31,
        67
      ]
    ],
    "outcome": "host_process_rwlock_oracle_pass",
    "overlappingReadersVerified": true,
    "packageInstallAttempted": false,
    "parentPipeCloses": 6,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "processSharedAttributeVerified": true,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "readAcquires": 4,
    "readbacks": 7,
    "releaseCalls": 6,
    "run": "48425685027",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sequentialWritersVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "77b0d9914cf5a78bcd0e77fe41804187eda7bd30",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "writeAcquires": 2,
    "writtenBytes": 68
  },
  "artifact": {
    "id": 16344441182,
    "name": "black-host-process-rwlock-aggregate",
    "sizeBytes": 1282,
    "digest": "sha256:8a1211a78d89a81f4a02588c4f9ccece24c3d566a536acb089ff4e817bd0e013",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "3879ada18ce8574f7dfcfbef7a5a62a12bd2fa0b",
    "workflow": "6a9558c8b492a07628cf152d728a7ec8367a0e45"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact observed process rwlock archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[["p","R","acquire"],["p","R","read"],["c","R","acquire"],["c","R","read"],["c","R","release"],["p","R","read"],["p","R","release"],["c","W","acquire"],["c","W","write",11,37,41],["c","W","read"],["c","W","release"],["p","R","acquire"],["p","R","read"],["p","R","release"],["p","W","acquire"],["p","W","write",73,31,67],["p","W","read"],["p","W","release"],["c","R","acquire"],["c","R","read"],["c","R","release"]];
 const image=payload(17,128),held={},rows=[],reads=[],writes=[];
 let acq=0,rel=0,ra=0,wa=0,mr=0,wb=0,batches=0;
 for(const [i,step] of plan.entries()){
  const [actor,mode,op,off,len,seed]=step;
  if(actor==="c"&&(i===0||plan[i-1][0]!=="c"))batches++;
  if(op==="acquire"){req(!held[actor]&&!Object.values(held).includes("W")&&(mode==="R"||Object.keys(held).length===0),"valid acquisition");held[actor]=mode;acq++;ra+=Number(mode==="R");wa+=Number(mode==="W");mr=Math.max(mr,Object.values(held).filter(v=>v==="R").length);}
  else {req(held[actor]===mode,"held lock");if(op==="release"){delete held[actor];rel++;}
  else if(op==="read")reads.push([i,actor,mode,sha(image)]);
  else{req(mode==="W"&&off>=0&&len>0&&off+len<=128,"valid write");payload(seed,len).copy(image,off);writes.push([i,actor,off,len,seed]);wb+=len;}}
  rows.push([held.p??"-",held.c??"-"]);
 }
 req(Object.keys(held).length===0,"balanced");
 for(const [k,v] of Object.entries({Plan:plan,HeldRows:rows,ReadRows:reads,Writes:writes}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const counts={AcquireCalls:acq,ReleaseCalls:rel,ReadAcquires:ra,WriteAcquires:wa,MaxReaders:mr,Readbacks:reads.length,ComparedBytes:128*reads.length,GuardComparedBytes:64*reads.length,WrittenBytes:wb,ChildrenReaped:batches,ParentPipeCloses:2*batches,AttributeInitCalls:1,AttributeDestroyCalls:1,LockInitCalls:1,LockDestroyCalls:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.guardDigest===sha(payload(89,64))&&s.expectedGuardDigest===a.guardDigest,"guard digest");
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_process_rwlock_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostProcessRwlockExecuted,"scope");
 for(const k of ["hostProcessRwlockVerified","processSharedAttributeVerified","overlappingReadersVerified","sequentialWritersVerified","crossProcessVisibilityVerified","exactImagesVerified","guardPreservedVerified","balancedLocksVerified","allOwnedObjectsRetired","mappingRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidProcessRwlockExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawPidsRetained","rawDescriptorsRetained","rawPayloadRetained","blockingLockTested","concurrentWritesTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_process_rwlock/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-process-rwlock.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===394,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,acquireCalls:record.aggregate.acquireCalls,comparedBytes:record.aggregate.comparedBytes,hostProcessRwlockVerified:true,androidProcessRwlockExecuted:false}));
