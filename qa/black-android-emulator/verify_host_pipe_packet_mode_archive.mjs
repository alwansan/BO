import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48312720137.json"));
const expected={
  "run": 48312720137,
  "job": 148333859679,
  "sourceRevision": "2d59e38f6307406f152bd5eb756bb41e46da6094",
  "workflowConclusion": "success",
  "regressionRun": 48312720080,
  "regressionJob": 148333859625,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48310899555,
    "archiveOnly": true,
    "negativeControlsRejected": 339,
    "attributeComparedBytes": 420,
    "fileComparedBytes": 1939,
    "hostUserXattrVerified": true,
    "androidUserXattrExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 4,
    "expectedComparedBytes": 174,
    "expectedDiscardedReferenceBytes": 28,
    "expectedEmptyChecks": 6,
    "expectedEofChecks": 2,
    "expectedModelQueueLengths": [
      [
        0,
        0
      ],
      [
        47,
        47
      ],
      [
        78,
        78
      ],
      [
        59,
        31
      ],
      [
        0,
        0
      ],
      [
        23,
        23
      ],
      [
        0,
        0
      ],
      [
        0,
        0
      ]
    ],
    "expectedOperations": [
      [
        "initial"
      ],
      [
        "write",
        47
      ],
      [
        "write",
        31
      ],
      [
        "read",
        19
      ],
      [
        "read",
        64
      ],
      [
        "write",
        23
      ],
      [
        "read",
        64
      ],
      [
        "close_writers"
      ]
    ],
    "expectedPollMasks": [
      [
        0,
        0
      ],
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
        1
      ],
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        0,
        0
      ],
      [
        16,
        16
      ]
    ],
    "expectedReadLengths": [
      [
        19,
        19
      ],
      [
        59,
        31
      ],
      [
        23,
        23
      ]
    ],
    "expectedReadSha256": [
      [
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f",
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f"
      ],
      [
        "0e1442a79bd1323cd45ba5e01ffaaea336a0fc7a16cc73cc87426f0dea181839",
        "b04b0958a677abeb62d22791a528f4e622642e4869dd938c8ba8056b9ea29a86"
      ],
      [
        "b22becb56da2214f4ced16ad7481d3acebb15c4637eab6032e17833711f2b0d9",
        "b22becb56da2214f4ced16ad7481d3acebb15c4637eab6032e17833711f2b0d9"
      ]
    ],
    "expectedWritesPerPipe": [
      47,
      31,
      23
    ],
    "fixtureAssertions": 14,
    "hostPipePacketModeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPipePacketModeExecuted": false,
    "capacityChanged": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 4,
    "comparedBytes": 174,
    "concurrentWritersTested": false,
    "discardedReferenceBytes": 28,
    "emptyChecks": 6,
    "emulatorExecuted": false,
    "eofChecks": 2,
    "evidenceKind": "host_linux_owned_pipe_packet_mode",
    "externalNetworkUsed": false,
    "freshPacketRecoveryVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPipePacketModeVerified": true,
    "largeWriteSplittingTested": false,
    "nativeArm64Verified": false,
    "nextPacketBoundaryVerified": true,
    "nonRoot": true,
    "observedOperations": [
      [
        "initial"
      ],
      [
        "write",
        47
      ],
      [
        "write",
        31
      ],
      [
        "read",
        19
      ],
      [
        "read",
        64
      ],
      [
        "write",
        23
      ],
      [
        "read",
        64
      ],
      [
        "close_writers"
      ]
    ],
    "observedPollMasks": [
      [
        0,
        0
      ],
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
        1
      ],
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        0,
        0
      ],
      [
        16,
        16
      ]
    ],
    "observedReadLengths": [
      [
        19,
        19
      ],
      [
        59,
        31
      ],
      [
        23,
        23
      ]
    ],
    "observedReadSha256": [
      [
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f",
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f"
      ],
      [
        "0e1442a79bd1323cd45ba5e01ffaaea336a0fc7a16cc73cc87426f0dea181839",
        "b04b0958a677abeb62d22791a528f4e622642e4869dd938c8ba8056b9ea29a86"
      ],
      [
        "b22becb56da2214f4ced16ad7481d3acebb15c4637eab6032e17833711f2b0d9",
        "b22becb56da2214f4ced16ad7481d3acebb15c4637eab6032e17833711f2b0d9"
      ]
    ],
    "observedWritesPerPipe": [
      47,
      31,
      23
    ],
    "ordinaryStreamRetentionVerified": true,
    "outcome": "host_pipe_packet_mode_oracle_pass",
    "packageInstallAttempted": false,
    "packetComparedBytes": 73,
    "packetModeToggleTested": false,
    "packetShortReadDiscardVerified": true,
    "packetWriterFlagsVerified": true,
    "pageSize": 4096,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pipeBuf": [
      4096,
      4096
    ],
    "pipeCapacities": [
      65536,
      65536
    ],
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 2,
    "run": "48312720137",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "2d59e38f6307406f152bd5eb756bb41e46da6094",
    "stage": "complete",
    "streamComparedBytes": 101,
    "timingPerformanceVerified": false,
    "unchangedCapacityVerified": true,
    "writtenBytesPerPipe": 101
  },
  "artifact": {
    "id": 16291641062,
    "name": "black-host-pipe-packet-mode-aggregate",
    "sizeBytes": 1190,
    "digest": "sha256:912caf1574082003eecc4df23750b5d95318a4905f28fbc4b1689d415abbe8a3",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "0515a4e209fdf80d5cc50b07c5f5a127911120a7",
    "workflow": "1325bd12ac1258e199c33d2330be31af4aee3b3f"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact pipe packet mode observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pipe_packet_mode_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPipePacketModeExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","freshPacketRecoveryVerified","hostPipePacketModeVerified","nextPacketBoundaryVerified","ordinaryStreamRetentionVerified","packetShortReadDiscardVerified","packetWriterFlagsVerified","unchangedCapacityVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPipePacketModeExecuted","capacityChanged","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","largeWriteSplittingTested","nativeArm64Verified","packageInstallAttempted","packetModeToggleTested","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["initial"],["write",47],["write",31],["read",19],["read",64],["write",23],["read",64],["close_writers"]],seeds=[17,59,113];
 let stream=Buffer.alloc(0),packets=[],discarded=0;
 const writes=[],lengths=[],hashes=[],queues=[],masks=[];
 for(const [op,n] of ops){
  if(op==="write"){const seed=seeds[writes.length];const data=Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));stream=Buffer.concat([stream,data]);packets.push(data);writes.push(n);}
  else if(op==="read"){req(packets.length>0,"queued packet");const packet=packets.shift(),pair=[stream.subarray(0,n),packet.subarray(0,n)];stream=stream.subarray(n);discarded+=packet.length-pair[1].length;lengths.push(pair.map(x=>x.length));hashes.push(pair.map(sha));}
  queues.push([stream.length,packets.reduce((x,y)=>x+y.length,0)]);masks.push(op==="close_writers"?[16,16]:[Number(stream.length>0),Number(packets.length>0)]);
 }
 req(eq(a.observedOperations,ops)&&eq(s.expectedOperations,ops)&&eq(a.observedReadLengths,lengths)&&eq(s.expectedReadLengths,lengths)&&eq(a.observedReadSha256,hashes)&&eq(s.expectedReadSha256,hashes)&&eq(s.expectedModelQueueLengths,queues)&&eq(a.observedPollMasks,masks)&&eq(s.expectedPollMasks,masks),"independent pipe model");
 const written=writes.reduce((x,y)=>x+y,0),streamBytes=lengths.reduce((x,y)=>x+y[0],0),packetBytes=lengths.reduce((x,y)=>x+y[1],0);
 req(eq(a.observedWritesPerPipe,writes)&&eq(s.expectedWritesPerPipe,writes)&&written===101&&a.writtenBytesPerPipe===written&&streamBytes===written&&a.streamComparedBytes===streamBytes&&packetBytes===73&&a.packetComparedBytes===packetBytes&&discarded===28&&discarded===written-packetBytes&&a.discardedReferenceBytes===discarded&&s.expectedDiscardedReferenceBytes===discarded&&a.comparedBytes===streamBytes+packetBytes&&s.expectedComparedBytes===174,"byte accounting");
 req(a.pageSize===4096&&a.pipeCapacities.length===2&&a.pipeCapacities.every(n=>n>=8192&&n<=1048576)&&a.pipeBuf.length===2&&a.pipeBuf.every(n=>n>=Math.max(...writes)),"admission");
 req(a.emptyChecks===6&&s.expectedEmptyChecks===6&&a.eofChecks===2&&s.expectedEofChecks===2&&a.closedDescriptors===4&&s.expectedClosedDescriptors===4&&a.retiredPollRegistrations===2,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===339&&r.priorArchiveVerification.androidUserXattrExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pipe_packet_mode/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pipe-packet-mode.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===187,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,discardedReferenceBytes:record.aggregate.discardedReferenceBytes,hostPipePacketModeVerified:true,androidPipePacketModeExecuted:false}));
