import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48338689924.json"));
const expected={
  "run": 48338689924,
  "job": 148426763633,
  "sourceRevision": "74a028e5da67ff977e8dc7b68b6499ce69d0fd60",
  "workflowConclusion": "success",
  "regressionRun": 48338689628,
  "regressionJob": 148426762275,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48336607757,
    "archiveOnly": true,
    "negativeControlsRejected": 161,
    "comparedBytes": 123218,
    "zeroRangeCalls": 3,
    "hostZeroRangeVerified": true,
    "androidZeroRangeExecuted": false
  },
  "selfTest": {
    "expectedBufferSha256": [
      "2c21415949244c7c9fcb76c117aa6b051fac83d7d10781122d737dfab130a90b",
      "8ac13021fdf87fd02dfa4dd29ccb8a6a3d4d1add1147a93047ca3e3989639bae",
      "795229a6ab31e4f14a5095e9b18294caa4ea12adcc504890435da5cd4d0a838f",
      "2ed3c3dd51931178fe1c751b6d6d158ce537da2e472ab3ce1f06391d8552e629",
      "bbcf55a03c0f8ca29cea32868854155b1c2c3d47217e1c2724973cfe50da814b",
      "868a5f5400877ae9e8ec9d622bca8772196673e03caf039ff36657af639f1570",
      "2ed3c3dd51931178fe1c751b6d6d158ce537da2e472ab3ce1f06391d8552e629"
    ],
    "expectedClosedSockets": 2,
    "expectedComparedBytes": 672,
    "expectedEofReads": 2,
    "expectedFullRequestedReads": 3,
    "expectedPayloadBytes": 203,
    "expectedReadCounts": [
      51,
      72,
      16,
      0,
      49,
      15,
      0
    ],
    "expectedReceiveCalls": 7,
    "expectedReceiveSpecs": [
      [
        1,
        51,
        51
      ],
      [
        1,
        72,
        72
      ],
      [
        1,
        32,
        16
      ],
      [
        1,
        9,
        0
      ],
      [
        0,
        49,
        49
      ],
      [
        0,
        32,
        15
      ],
      [
        0,
        7,
        0
      ]
    ],
    "expectedSendCalls": 5,
    "expectedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        0,
        59,
        83
      ],
      [
        0,
        113,
        19
      ],
      [
        1,
        149,
        41
      ],
      [
        1,
        197,
        23
      ]
    ],
    "expectedShortEofReads": 2,
    "expectedShutdownOrder": [
      0,
      1
    ],
    "fixtureAssertions": 14,
    "hostStreamWaitallExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidStreamWaitallExecuted": false,
    "blockingFlagsUnchangedVerified": true,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedSockets": 2,
    "comparedBytes": 672,
    "concurrentSenderTested": false,
    "emptyEofVerified": true,
    "emulatorExecuted": false,
    "eofReads": 2,
    "evidenceKind": "host_linux_owned_stream_waitall",
    "exactCrossSendReadsVerified": true,
    "externalNetworkUsed": false,
    "fullRequestedReads": 3,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostStreamWaitallVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedBufferSha256": [
      "2c21415949244c7c9fcb76c117aa6b051fac83d7d10781122d737dfab130a90b",
      "8ac13021fdf87fd02dfa4dd29ccb8a6a3d4d1add1147a93047ca3e3989639bae",
      "795229a6ab31e4f14a5095e9b18294caa4ea12adcc504890435da5cd4d0a838f",
      "2ed3c3dd51931178fe1c751b6d6d158ce537da2e472ab3ce1f06391d8552e629",
      "bbcf55a03c0f8ca29cea32868854155b1c2c3d47217e1c2724973cfe50da814b",
      "868a5f5400877ae9e8ec9d622bca8772196673e03caf039ff36657af639f1570",
      "2ed3c3dd51931178fe1c751b6d6d158ce537da2e472ab3ce1f06391d8552e629"
    ],
    "observedReadCounts": [
      51,
      72,
      16,
      0,
      49,
      15,
      0
    ],
    "observedReceiveSpecs": [
      [
        1,
        51,
        51
      ],
      [
        1,
        72,
        72
      ],
      [
        1,
        32,
        16
      ],
      [
        1,
        9,
        0
      ],
      [
        0,
        49,
        49
      ],
      [
        0,
        32,
        15
      ],
      [
        0,
        7,
        0
      ]
    ],
    "observedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        0,
        59,
        83
      ],
      [
        0,
        113,
        19
      ],
      [
        1,
        149,
        41
      ],
      [
        1,
        197,
        23
      ]
    ],
    "observedShutdownOrder": [
      0,
      1
    ],
    "outcome": "host_stream_waitall_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 203,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 7,
    "reverseAfterForwardEofVerified": true,
    "run": "48338689924",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 5,
    "sharedGameplayVerified": false,
    "shortAtEofVerified": true,
    "shortEofReads": 2,
    "signalInterruptionTested": false,
    "sourceRevision": "74a028e5da67ff977e8dc7b68b6499ce69d0fd60",
    "stage": "complete",
    "timeoutSemanticsTested": false,
    "timingPerformanceVerified": false,
    "untouchedBufferTailsVerified": true
  },
  "artifact": {
    "id": 16302458447,
    "name": "black-host-stream-waitall-aggregate",
    "sizeBytes": 1219,
    "digest": "sha256:a987493e67cefa68814c229e8d034b53f3016f61164c4d637737d02330452cb8",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "d9ff706502975c3ee0e7ffeaddf16d800e6689b4",
    "workflow": "589015673c85ba1126c7d62a901a56724bd3ba82"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact stream waitall observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_stream_waitall_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostStreamWaitallExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","blockingFlagsUnchangedVerified","cloexecVerified","emptyEofVerified","exactCrossSendReadsVerified","hostStreamWaitallVerified","nonRoot","reverseAfterForwardEofVerified","shortAtEofVerified","untouchedBufferTailsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidStreamWaitallExecuted","cleanupError","concurrentSenderTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","signalInterruptionTested","timeoutSemanticsTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const sends=[[0,17,37],[0,59,83],[0,113,19],[1,149,41],[1,197,23]];
 const requests=[[1,51],[1,72],[1,32],[1,9],[0,49],[0,32],[0,7]];
 const queue=[Buffer.alloc(0),Buffer.alloc(0)],closed=[false,false],observed=[],hashes=[],counts=[];
 let full=0,short=0,eof=0,payload=0;
 const send=i=>{const [from,seed,n]=sends[i];req(!closed[from],"sender live");queue[1-from]=Buffer.concat([queue[1-from],data(seed,n)]);};
 const receive=i=>{const [receiver,n]=requests[i],q=queue[receiver];req(q.length>=n||closed[1-receiver],"full or EOF");const got=q.subarray(0,n);queue[receiver]=q.subarray(got.length);const buf=Buffer.alloc(96,0xa5);got.copy(buf);counts.push(got.length);observed.push([receiver,n,got.length]);hashes.push(sha(buf));payload+=got.length;full+=Number(got.length===n);short+=Number(got.length>0&&got.length<n);eof+=Number(got.length===0);};
 send(0);send(1);send(2);receive(0);receive(1);closed[0]=true;receive(2);receive(3);send(3);send(4);receive(4);closed[1]=true;receive(5);receive(6);
 req(queue.every(q=>q.length===0),"drained");
 for(const [key,value] of Object.entries({SendSpecs:sends,ReceiveSpecs:observed,ReadCounts:counts,BufferSha256:hashes,ShutdownOrder:[0,1]})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({SendCalls:5,ReceiveCalls:7,FullRequestedReads:full,ShortEofReads:short,EofReads:eof,PayloadBytes:payload,ComparedBytes:counts.length*96,ClosedSockets:2})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(full===3&&short===2&&eof===2&&payload===203&&counts.length*96===672,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===161&&r.priorArchiveVerification.androidZeroRangeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_stream_waitall/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-stream-waitall.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===182,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,payloadBytes:record.aggregate.payloadBytes,hostStreamWaitallVerified:true,androidStreamWaitallExecuted:false}));
