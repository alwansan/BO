import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48390458087.json"));
const expected={
  "run": 48390458087,
  "job": 148612552801,
  "sourceRevision": "fef4e73a01fc559f13f8389726cbf18683b6cec3",
  "workflowConclusion": "success",
  "regressionRun": 48390457800,
  "regressionJob": 148612552913,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48384382039,
    "archiveOnly": true,
    "negativeControlsRejected": 217,
    "comparedBytes": 190,
    "snapshotOptionReads": 30,
    "hostSocketBuffersVerified": true,
    "androidSocketBuffersExecuted": false
  },
  "selfTest": {
    "expectedAbsentRecords": 7,
    "expectedChanges": [
      [
        1,
        1
      ],
      [
        2,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        1
      ]
    ],
    "expectedClosedSockets": 3,
    "expectedComparedBytes": 351,
    "expectedMessages": [
      [
        0,
        0,
        2,
        17,
        "3ba5fbb9d664247c07ecf13c78ba7f600bb403f8a2eb2533931b58102115ca6e",
        0
      ],
      [
        0,
        2,
        1,
        29,
        "357ba9c16466bcb527adbe568fb849b4ca77277663624ea492f08528adaf5408",
        0
      ],
      [
        1,
        1,
        2,
        20,
        "90bfbb856cb850a4b255b42e8c67f5034a25214b55cd390387d9ad88b64d5874",
        0
      ],
      [
        1,
        2,
        0,
        31,
        "74450163ebbeb602c3ae0fcb5d1546d38c91d2e7e88421248df5434fb55cc4b4",
        1
      ],
      [
        2,
        0,
        2,
        23,
        "5f52eeb9c88167e6a21e441be10f428327c462a6e2eb047d481f9c23821f75f1",
        1
      ],
      [
        2,
        2,
        1,
        33,
        "9ad4a98309c85bf75e29e44b82e54ca9def0ecd773532a1887dae159a6bc69e5",
        1
      ],
      [
        3,
        1,
        2,
        26,
        "ab34492ed40a2af7505bb5d03b7224ebdcaf8936e7741958109ad30a2728314a",
        1
      ],
      [
        3,
        2,
        0,
        35,
        "2921fce15772e31added16ce68becc036d162832a8361eb5d06a13a81367bec2",
        0
      ],
      [
        4,
        0,
        2,
        29,
        "dd4fa159d6902383e060f27394e4439b10bf85e957f74022d7e6a7d0090f67bf",
        0
      ],
      [
        4,
        2,
        1,
        37,
        "968141dd1007d04fcc9023ad79cfb52c3b32453fcea0384d847c0f1545cf582b",
        0
      ],
      [
        5,
        1,
        2,
        32,
        "073d2feca62f89d63219ae710d264445b3a11d4a36f8b71678f4943b1e212dac",
        0
      ],
      [
        5,
        2,
        0,
        39,
        "bf5de2a01364579511d4cd3551c549528f039b11c4d10e75cce43b1f182c1633",
        1
      ]
    ],
    "expectedOptionReads": 18,
    "expectedReceiveCalls": 12,
    "expectedSendCalls": 12,
    "expectedSetCalls": 5,
    "expectedSnapshots": [
      [
        0,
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
        0,
        0,
        1
      ],
      [
        0,
        0,
        0
      ],
      [
        1,
        1,
        0
      ]
    ],
    "expectedTimestampRecords": 5,
    "fixtureAssertions": 12,
    "hostSocketTimestampExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "absentRecords": 7,
    "allOwnedObjectsRetired": true,
    "androidSocketTimestampExecuted": false,
    "cleanupError": false,
    "clockChanged": false,
    "closedSockets": 3,
    "comparedBytes": 351,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "duplicateOptionSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_socket_timestampns",
    "exactBidirectionalMessagesVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSocketTimestampVerified": true,
    "nativeArm64Verified": false,
    "nativeTimespecShapeVerified": true,
    "nonRoot": true,
    "observedChanges": [
      [
        1,
        1
      ],
      [
        2,
        1
      ],
      [
        0,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        1
      ]
    ],
    "observedMessages": [
      [
        0,
        0,
        2,
        17,
        "3ba5fbb9d664247c07ecf13c78ba7f600bb403f8a2eb2533931b58102115ca6e",
        0
      ],
      [
        0,
        2,
        1,
        29,
        "357ba9c16466bcb527adbe568fb849b4ca77277663624ea492f08528adaf5408",
        0
      ],
      [
        1,
        1,
        2,
        20,
        "90bfbb856cb850a4b255b42e8c67f5034a25214b55cd390387d9ad88b64d5874",
        0
      ],
      [
        1,
        2,
        0,
        31,
        "74450163ebbeb602c3ae0fcb5d1546d38c91d2e7e88421248df5434fb55cc4b4",
        1
      ],
      [
        2,
        0,
        2,
        23,
        "5f52eeb9c88167e6a21e441be10f428327c462a6e2eb047d481f9c23821f75f1",
        1
      ],
      [
        2,
        2,
        1,
        33,
        "9ad4a98309c85bf75e29e44b82e54ca9def0ecd773532a1887dae159a6bc69e5",
        1
      ],
      [
        3,
        1,
        2,
        26,
        "ab34492ed40a2af7505bb5d03b7224ebdcaf8936e7741958109ad30a2728314a",
        1
      ],
      [
        3,
        2,
        0,
        35,
        "2921fce15772e31added16ce68becc036d162832a8361eb5d06a13a81367bec2",
        0
      ],
      [
        4,
        0,
        2,
        29,
        "dd4fa159d6902383e060f27394e4439b10bf85e957f74022d7e6a7d0090f67bf",
        0
      ],
      [
        4,
        2,
        1,
        37,
        "968141dd1007d04fcc9023ad79cfb52c3b32453fcea0384d847c0f1545cf582b",
        0
      ],
      [
        5,
        1,
        2,
        32,
        "073d2feca62f89d63219ae710d264445b3a11d4a36f8b71678f4943b1e212dac",
        0
      ],
      [
        5,
        2,
        0,
        39,
        "bf5de2a01364579511d4cd3551c549528f039b11c4d10e75cce43b1f182c1633",
        1
      ]
    ],
    "observedSnapshots": [
      [
        0,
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
        0,
        0,
        1
      ],
      [
        0,
        0,
        0
      ],
      [
        1,
        1,
        0
      ]
    ],
    "optionReads": 18,
    "outcome": "host_socket_timestampns_oracle_pass",
    "packageInstallAttempted": false,
    "peerOptionIsolationVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "rawTimestampRetained": false,
    "receiveCalls": 12,
    "run": "48390458087",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 12,
    "setCalls": 5,
    "sharedGameplayVerified": false,
    "sourceRevision": "fef4e73a01fc559f13f8389726cbf18683b6cec3",
    "stage": "complete",
    "systemSocketSettingsChanged": false,
    "timestampAccuracyMeasured": false,
    "timestampPresenceAbsenceVerified": true,
    "timestampRecords": 5,
    "timingPerformanceVerified": false,
    "unchangedDescriptorFlagsVerified": true
  },
  "artifact": {
    "id": 16328151717,
    "name": "black-host-socket-timestampns-aggregate",
    "sizeBytes": 1466,
    "digest": "sha256:fa7d23fd646bc15d1feb072179620484cc7f24f2ebbeda9892c242b95a5d2fca",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "9677a30d73aba9a39224e494db9e3a8572ade92f",
    "workflow": "e34d591b01e3abfcdf518beace35e2b3f7f5d268"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact socket timestamp observation");
 const a=r.aggregate,s=r.selfTest;
 const changes=[[1,1],[2,1],[0,0],[2,0],[1,1]],values=[0,0,0],rows=[[...values]];
 for(const [slot,v] of changes){req(values[slot]!==v,"actual transition");values[slot]=v;if(slot<2)values[1-slot]=v;rows.push([...values]);}
 const messages=[];
 for(let i=0;i<6;i++){
  for(const [sender,receiver,n,seed] of [[i%2,2,17+3*i,19+7*i],[2,(i+1)%2,29+2*i,83+11*i]]){
   req((sender<2)!==(receiver<2),"direction");messages.push([i,sender,receiver,n,sha(data(seed,n)),rows[i][receiver]]);
  }
 }
 for(const [k,v] of Object.entries({Changes:changes,Snapshots:rows,Messages:messages}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const present=messages.reduce((n,x)=>n+x[5],0);
 for(const [k,v] of Object.entries({SetCalls:changes.length,OptionReads:rows.length*3,SendCalls:messages.length,ReceiveCalls:messages.length,ComparedBytes:messages.reduce((n,x)=>n+x[3],0),TimestampRecords:present,AbsentRecords:messages.length-present,ClosedSockets:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(present===5&&a.absentRecords===7&&a.comparedBytes===351&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_socket_timestampns_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSocketTimestampExecuted,"scope");
 for(const k of ["hostSocketTimestampVerified","duplicateOptionSharingVerified","peerOptionIsolationVerified","exactBidirectionalMessagesVerified","timestampPresenceAbsenceVerified","nativeTimespecShapeVerified","unchangedDescriptorFlagsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSocketTimestampExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","clockChanged","timestampAccuracyMeasured","rawTimestampRetained","systemSocketSettingsChanged","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_socket_timestampns/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-socket-timestampns.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===280,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,timestampRecords:record.aggregate.timestampRecords,absentRecords:record.aggregate.absentRecords,hostSocketTimestampVerified:true,androidSocketTimestampExecuted:false}));
