import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48392193861.json"));
const expected={
  "run": 48392193861,
  "job": 148618806281,
  "sourceRevision": "b7af8bb0df207424c43d5e34d9a4825e4bfb5fe7",
  "workflowConclusion": "success",
  "regressionRun": 48392193435,
  "regressionJob": 148618805904,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48390458087,
    "archiveOnly": true,
    "negativeControlsRejected": 280,
    "comparedBytes": 351,
    "timestampRecords": 5,
    "absentRecords": 7,
    "hostSocketTimestampVerified": true,
    "androidSocketTimestampExecuted": false
  },
  "selfTest": {
    "expectedAcceptCalls": 3,
    "expectedAcceptConnRows": [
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
        0,
        0
      ],
      [
        0,
        0,
        0
      ]
    ],
    "expectedAcceptedOrder": [
      0,
      1,
      2
    ],
    "expectedActions": [
      [
        "listen",
        1
      ],
      [
        "connect",
        0
      ],
      [
        "connect",
        1
      ],
      [
        "accept",
        1,
        0
      ],
      [
        "connect",
        2
      ],
      [
        "accept",
        0,
        1
      ],
      [
        "accept",
        1,
        2
      ],
      [
        "close",
        0
      ],
      [
        "close",
        1
      ]
    ],
    "expectedClosedSockets": 8,
    "expectedComparedBytes": 194,
    "expectedConnectCalls": 3,
    "expectedDataPollViews": 72,
    "expectedDataReadiness": [
      [
        3
      ],
      [],
      [
        4
      ],
      [],
      [
        5
      ],
      [],
      [
        0
      ],
      [],
      [
        1
      ],
      [],
      [
        2
      ],
      []
    ],
    "expectedListenerPollViews": 14,
    "expectedListenerRows": [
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
      ]
    ],
    "expectedMessages": [
      [
        0,
        0,
        3,
        19,
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f"
      ],
      [
        0,
        1,
        4,
        23,
        "eada22d235ecb9d69cdcd30834ad9c6fab4310d02e9cb59fd5f1caf179b85a60"
      ],
      [
        0,
        2,
        5,
        31,
        "dbc74e15dd21746b82c09d8e710e9da00cbcf23580c78ce58f602b84508a143f"
      ],
      [
        1,
        3,
        0,
        37,
        "d806f9b1370cb04d05831888b86caf6e04181d3d2d31a0d67fdfce61ec6a9c17"
      ],
      [
        1,
        4,
        1,
        41,
        "337af8e62eea814d8420f5dab3fe1c5d1118e11f07dac5b843a7b0812176d9f0"
      ],
      [
        1,
        5,
        2,
        43,
        "a44bba11b7d93f02fbd7579e4587401b72bbfb62ba222dcb6e318f38d2a71bef"
      ]
    ],
    "expectedNameChecks": 32,
    "expectedOptionReads": 10,
    "expectedReceiveMessages": 6,
    "expectedSendCalls": 6,
    "fixtureAssertions": 12,
    "hostUnixListenerExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "acceptCalls": 3,
    "acceptConnStateVerified": true,
    "acceptedSurvivalAfterListenerCloseVerified": true,
    "allOwnedObjectsRetired": true,
    "androidUnixListenerExecuted": false,
    "backlogCapacityMeasured": false,
    "cleanupError": false,
    "closedSockets": 8,
    "comparedBytes": 194,
    "concurrentMutationTested": false,
    "connectCalls": 3,
    "connectionIsolationVerified": true,
    "dataPollViews": 72,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_unix_listener",
    "exactBidirectionalStreamsVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostUnixListenerVerified": true,
    "listenerAliasVerified": true,
    "listenerPollViews": 14,
    "nameChecks": 32,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "nonblockingAndCloexecVerified": true,
    "observedAcceptConnRows": [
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
        0,
        0
      ],
      [
        0,
        0,
        0
      ]
    ],
    "observedAcceptedOrder": [
      0,
      1,
      2
    ],
    "observedActions": [
      [
        "listen",
        1
      ],
      [
        "connect",
        0
      ],
      [
        "connect",
        1
      ],
      [
        "accept",
        1,
        0
      ],
      [
        "connect",
        2
      ],
      [
        "accept",
        0,
        1
      ],
      [
        "accept",
        1,
        2
      ],
      [
        "close",
        0
      ],
      [
        "close",
        1
      ]
    ],
    "observedDataReadiness": [
      [
        3
      ],
      [],
      [
        4
      ],
      [],
      [
        5
      ],
      [],
      [
        0
      ],
      [],
      [
        1
      ],
      [],
      [
        2
      ],
      []
    ],
    "observedListenerRows": [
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
      ]
    ],
    "observedMessages": [
      [
        0,
        0,
        3,
        19,
        "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f"
      ],
      [
        0,
        1,
        4,
        23,
        "eada22d235ecb9d69cdcd30834ad9c6fab4310d02e9cb59fd5f1caf179b85a60"
      ],
      [
        0,
        2,
        5,
        31,
        "dbc74e15dd21746b82c09d8e710e9da00cbcf23580c78ce58f602b84508a143f"
      ],
      [
        1,
        3,
        0,
        37,
        "d806f9b1370cb04d05831888b86caf6e04181d3d2d31a0d67fdfce61ec6a9c17"
      ],
      [
        1,
        4,
        1,
        41,
        "337af8e62eea814d8420f5dab3fe1c5d1118e11f07dac5b843a7b0812176d9f0"
      ],
      [
        1,
        5,
        2,
        43,
        "a44bba11b7d93f02fbd7579e4587401b72bbfb62ba222dcb6e318f38d2a71bef"
      ]
    ],
    "optionReads": 10,
    "outcome": "host_unix_listener_oracle_pass",
    "ownedEndpointNamesVerified": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "queuedAcceptOrderVerified": true,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawNamesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 6,
    "receiveMessages": 6,
    "run": "48392193861",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 6,
    "sharedGameplayVerified": false,
    "sourceRevision": "b7af8bb0df207424c43d5e34d9a4825e4bfb5fe7",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16328669795,
    "name": "black-host-unix-listener-aggregate",
    "sizeBytes": 1322,
    "digest": "sha256:0634f212fc1ad41fb23cf6aa4f00768cd6f04de54fff4fc5a834d02c0e28a6cf",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "586a7fc062f6ec869f8034af13ec21584dedfb5e",
    "workflow": "bd11e8117d630111b7890f9851b294d81ebd4f9e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact UNIX listener observation");
 const a=r.aggregate,s=r.selfTest;
 const actions=[["listen",1],["connect",0],["connect",1],["accept",1,0],["connect",2],["accept",0,1],["accept",1,2],["close",0],["close",1]];
 const q=[],rows=[],order=[];
 for(const [kind,i,j] of actions){
  if(kind==="connect")q.push(i);
  else if(kind==="accept"){req(q.shift()===j,"FIFO");order.push(j);}
  else if(kind==="close")req(q.length===0,"drained listener");
  if(kind!=="close")rows.push([Number(q.length>0),Number(q.length>0)]);
 }
 const plan=[[0,0,3,19,17],[0,1,4,23,47],[0,2,5,31,77],[1,3,0,37,107],[1,4,1,41,137],[1,5,2,43,167]];
 const messages=plan.map(([phase,from,to,n,seed])=>{req(Math.abs(from-to)===3,"paired stream");return [phase,from,to,n,sha(data(seed,n))]});
 const readiness=plan.flatMap(x=>[[x[2]],[]]);
 for(const [k,v] of Object.entries({Actions:actions,ListenerRows:rows,AcceptedOrder:order,Messages:messages,DataReadiness:readiness,AcceptConnRows:[[0,0],[1,1],[0,0,0],[0,0,0]]}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({AcceptCalls:order.length,ConnectCalls:3,SendCalls:plan.length,ReceiveMessages:plan.length,ComparedBytes:plan.reduce((n,x)=>n+x[3],0),ListenerPollViews:rows.length*2,DataPollViews:readiness.length*6,NameChecks:2+3+6+9+12,OptionReads:2+2+3+3,ClosedSockets:8}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.comparedBytes===194&&a.receiveCalls>=6&&a.receiveCalls<=194&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_unix_listener_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostUnixListenerExecuted,"scope");
 for(const k of ["hostUnixListenerVerified","listenerAliasVerified","acceptConnStateVerified","queuedAcceptOrderVerified","ownedEndpointNamesVerified","exactBidirectionalStreamsVerified","connectionIsolationVerified","acceptedSurvivalAfterListenerCloseVerified","nonblockingAndCloexecVerified","temporaryDirectoryRetired","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidUnixListenerExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","backlogCapacityMeasured","rawNamesRetained","rawPathsRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_unix_listener/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-unix-listener.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===256,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,acceptCalls:record.aggregate.acceptCalls,hostUnixListenerVerified:true,androidUnixListenerExecuted:false}));
