import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48355710784.json"));
const expected={
  "run": 48355710784,
  "job": 148488220893,
  "sourceRevision": "ab251ebbc37d6edc26622e51f176ceb9a53bf7cf",
  "workflowConclusion": "success",
  "regressionRun": 48355710842,
  "regressionJob": 148488220701,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48353754016,
    "archiveOnly": true,
    "negativeControlsRejected": 220,
    "comparedBytes": 55252,
    "allocationCalls": 3,
    "hostPosixFallocateVerified": true,
    "androidPosixFallocateExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "send",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "shutdown",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        4
      ],
      [
        "read",
        2
      ],
      [
        "send",
        1
      ],
      [
        "snap",
        5
      ],
      [
        "read",
        3
      ],
      [
        "snap",
        6
      ]
    ],
    "expectedClosedSockets": 2,
    "expectedComparedBytes": 256,
    "expectedEofReads": 1,
    "expectedInterests": [
      [
        0,
        8193
      ],
      [
        1,
        8193
      ],
      [
        1,
        1
      ],
      [
        1,
        4
      ],
      [
        1,
        0
      ],
      [
        -1,
        5
      ]
    ],
    "expectedPayloadBytes": 60,
    "expectedPollfdViews": 42,
    "expectedPpollCalls": 7,
    "expectedReadBufferSha256": [
      "3650f855866eb9f42b85a4200dfa93753643b79a9e087035cd54832bae1af1e5",
      "842a3f6da2e447a5454c38e82fdb79aa6b65cd0081ce7d4ef4ec9efcf567165b",
      "bb626e5577021df95ea17eb6339e75904855b80087e40660931c4a89b302f74a",
      "12b3fdf79f05786b0429cbcc1ad4d6e2aa952a88cb29a136daea3ee83be2b18d"
    ],
    "expectedReadCalls": 4,
    "expectedReadSpecs": [
      [
        1,
        11,
        11
      ],
      [
        1,
        26,
        26
      ],
      [
        1,
        7,
        0
      ],
      [
        0,
        23,
        23
      ]
    ],
    "expectedReadyMasks": [
      [
        0,
        0,
        0,
        4,
        0,
        0
      ],
      [
        0,
        1,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        1,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ]
    ],
    "expectedReturnCounts": [
      1,
      3,
      3,
      3,
      3,
      4,
      3
    ],
    "expectedSendCalls": 2,
    "expectedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        1,
        59,
        23
      ]
    ],
    "expectedShutdownCalls": 1,
    "fixtureAssertions": 14,
    "hostPpollHalfcloseExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPpollHalfcloseExecuted": false,
    "blockingWaitTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedSockets": 2,
    "comparedBytes": 256,
    "concurrentMutationTested": false,
    "emulatorExecuted": false,
    "eofReads": 1,
    "evidenceKind": "host_linux_owned_ppoll_halfclose",
    "exactHalfcloseMasksVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPpollHalfcloseVerified": true,
    "ignoredSlotAndZeroInterestVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "send",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "shutdown",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        4
      ],
      [
        "read",
        2
      ],
      [
        "send",
        1
      ],
      [
        "snap",
        5
      ],
      [
        "read",
        3
      ],
      [
        "snap",
        6
      ]
    ],
    "observedInterests": [
      [
        0,
        8193
      ],
      [
        1,
        8193
      ],
      [
        1,
        1
      ],
      [
        1,
        4
      ],
      [
        1,
        0
      ],
      [
        -1,
        5
      ]
    ],
    "observedReadBufferSha256": [
      "3650f855866eb9f42b85a4200dfa93753643b79a9e087035cd54832bae1af1e5",
      "842a3f6da2e447a5454c38e82fdb79aa6b65cd0081ce7d4ef4ec9efcf567165b",
      "bb626e5577021df95ea17eb6339e75904855b80087e40660931c4a89b302f74a",
      "12b3fdf79f05786b0429cbcc1ad4d6e2aa952a88cb29a136daea3ee83be2b18d"
    ],
    "observedReadSpecs": [
      [
        1,
        11,
        11
      ],
      [
        1,
        26,
        26
      ],
      [
        1,
        7,
        0
      ],
      [
        0,
        23,
        23
      ]
    ],
    "observedReadyMasks": [
      [
        0,
        0,
        0,
        4,
        0,
        0
      ],
      [
        0,
        1,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        1,
        8193,
        1,
        4,
        0,
        0
      ],
      [
        0,
        8193,
        1,
        4,
        0,
        0
      ]
    ],
    "observedReturnCounts": [
      1,
      3,
      3,
      3,
      3,
      4,
      3
    ],
    "observedSendSpecs": [
      [
        0,
        17,
        37
      ],
      [
        1,
        59,
        23
      ]
    ],
    "outcome": "host_ppoll_halfclose_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 60,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollfdViews": 42,
    "ppollCalls": 7,
    "privateAssetsUsed": false,
    "queuedDataAndEofVerified": true,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "readCalls": 4,
    "readInterestFilteringVerified": true,
    "repeatedEntryCountVerified": true,
    "reverseAfterForwardEofVerified": true,
    "run": "48355710784",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 2,
    "sharedGameplayVerified": false,
    "shutdownCalls": 1,
    "signalInterruptionTested": false,
    "signalMaskChanged": false,
    "sourceRevision": "ab251ebbc37d6edc26622e51f176ceb9a53bf7cf",
    "stage": "complete",
    "timeoutDurationMeasured": false,
    "timingPerformanceVerified": false,
    "unchangedFlagsVerified": true,
    "unchangedPollfdInputsVerified": true,
    "untouchedReadBufferTailsVerified": true
  },
  "artifact": {
    "id": 16309577039,
    "name": "black-host-ppoll-halfclose-aggregate",
    "sizeBytes": 1259,
    "digest": "sha256:d304695f5e01eb95bebfce58260a3eaf876e8213b268a648e01232ea212e8575",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "0c26d1913501e48801816f9789603e268794b309",
    "workflow": "eb593cf7e081be3850121b66892d1b2f8d7093ac"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact ppoll observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_ppoll_halfclose_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===14&&s.oracleSelfTestPassed&&!s.hostPpollHalfcloseExecuted,"scope");
 const interests=[[0,8193],[1,8193],[1,1],[1,4],[1,0],[-1,5]], sends=[[0,17,37],[1,59,23]], reads=[[1,11,11],[1,26,26],[1,7,0],[0,23,23]];
 const actions=[["snap",0],["send",0],["snap",1],["shutdown",0],["snap",2],["read",0],["snap",3],["read",1],["snap",4],["read",2],["send",1],["snap",5],["read",3],["snap",6]];
 let q=[Buffer.alloc(0),Buffer.alloc(0)],closed=[false,false],sent=0,received=0,compared=0,eof=0;const masks=[],counts=[],hashes=[];
 for(const [kind,i] of actions){
  if(kind==="send"){const [sender,seed,n]=sends[i];req(!closed[sender],"send open");q[1-sender]=Buffer.concat([q[1-sender],data(seed,n)]);sent+=n;}
  else if(kind==="shutdown"){req(!closed[i],"shutdown once");closed[i]=true;}
  else if(kind==="read"){const [receiver,request,n]=reads[i];const bytes=q[receiver].subarray(0,request);req(bytes.length===n&&(n===request||closed[1-receiver]),"read size");q[receiver]=q[receiver].subarray(n);const buf=Buffer.alloc(64,0xa5);bytes.copy(buf);hashes.push(sha(buf));received+=n;compared+=buf.length;eof+=Number(n===0);}
  else{req(i===masks.length,"snapshot order");const row=interests.map(([slot,event])=>slot<0?0:(((q[slot].length||closed[1-slot]?1:0)|(!closed[slot]?4:0)|(closed[1-slot]?8192:0))&event));masks.push(row);counts.push(row.filter(x=>x!==0).length);}
 }
 for(const [key,val] of Object.entries({Actions:actions,Interests:interests,SendSpecs:sends,ReadSpecs:reads,ReadyMasks:masks,ReturnCounts:counts,ReadBufferSha256:hashes}))req(eq(s["expected"+key],val)&&eq(a["observed"+key],val),"model "+key);
 for(const [key,val] of Object.entries({PpollCalls:masks.length,PollfdViews:masks.length*interests.length,SendCalls:sends.length,ReadCalls:reads.length,ShutdownCalls:1,EofReads:eof,PayloadBytes:received,ComparedBytes:compared,ClosedSockets:2}))req(s["expected"+key]===val&&a[key[0].toLowerCase()+key.slice(1)]===val,"count "+key);
 req(sent===received&&received===60&&compared===256&&q.every(x=>x.length===0)&&eq(closed,[true,false])&&eq(counts,[1,3,3,3,3,4,3]),"exact totals");
 for(const k of ["androidPpollHalfcloseExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","blockingWaitTested","signalInterruptionTested","timeoutDurationMeasured","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_ppoll_halfclose/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-ppoll-halfclose.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===307,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,ppollCalls:record.aggregate.ppollCalls,hostPpollHalfcloseVerified:true,androidPpollHalfcloseExecuted:false}));
