import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48136519795.json"));
const expected={
  "run": 48136519795,
  "job": 147726390634,
  "sourceRevision": "ff1cbd8d288098eed0dde40c5d20eb82f9c974df",
  "workflowConclusion": "success",
  "regressionRun": 48136519737,
  "regressionJob": 147726389893,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48134536951,
    "archiveOnly": true,
    "negativeControlsRejected": 119,
    "comparedBytes": 1275,
    "eofChecks": 2,
    "hostMemfdResizeVerified": true,
    "androidFileResizeExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 99,
    "expectedEagainChecks": 3,
    "expectedEdgeEvents": 2,
    "expectedLevelEvents": 4,
    "expectedPairedPollMasks": [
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
        1
      ],
      [
        0,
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
      ]
    ],
    "expectedPayloadSha256": "dae0d7d2e8320ad397c4ee7fbf014d8c7b9ad85462662412ea61b0abab9b1e22",
    "expectedReadCounts": [
      17,
      47,
      35
    ],
    "expectedWriteCounts": [
      64,
      35
    ],
    "fixtureAssertions": 9,
    "hostEpollEdgeLevelExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidEpollExecuted": false,
    "bothIdleAfterDrainVerified": true,
    "cleanupError": false,
    "comparedBytes": 99,
    "concurrentWritersTested": false,
    "eagainChecks": 3,
    "edgeEvents": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_pipe_epoll_edge_level",
    "expectedPayloadSha256": "dae0d7d2e8320ad397c4ee7fbf014d8c7b9ad85462662412ea61b0abab9b1e22",
    "externalNetworkUsed": false,
    "finalDrainVerified": true,
    "guestBootObserved": false,
    "hangupSemanticsTested": false,
    "historicalRootCauseVerified": false,
    "hostEpollEdgeLevelVerified": true,
    "hostMachine": "x86_64",
    "levelEvents": 4,
    "levelRepeatsWithoutNewInputVerified": true,
    "nativeArm64Verified": false,
    "newDataReactivatesEdgeVerified": true,
    "newWriteWhileUnreadTested": false,
    "nonRoot": true,
    "observedPairedPollMasks": [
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
        1
      ],
      [
        0,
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
      ]
    ],
    "observedPayloadSha256": "dae0d7d2e8320ad397c4ee7fbf014d8c7b9ad85462662412ea61b0abab9b1e22",
    "observedReadCounts": [
      17,
      47,
      35
    ],
    "observedWriteCounts": [
      64,
      35
    ],
    "oneShotRearmTested": false,
    "outcome": "host_epoll_edge_level_oracle_pass",
    "ownedPipeAndPollersVerified": true,
    "packageInstallAttempted": false,
    "partialReadEdgeSilentLevelReadyVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "registrationsRetired": 2,
    "run": "48136519795",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "ff1cbd8d288098eed0dde40c5d20eb82f9c974df",
    "stage": "complete",
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16201602316,
    "name": "black-host-epoll-edge-level-aggregate",
    "sizeBytes": 909,
    "digest": "sha256:b72e2e924afd2242a2c1a11268f25440950e7d6017e5dd85b13902809761326f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "99ef98b57df7b9a9d2659b55a4d02ce9b869295f",
    "workflow": "f8d525b2f7e2e11c9fdf2dfc128a5efcbd398c70"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact epoll edge level observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_epoll_edge_level_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostEpollEdgeLevelExecuted===false&&s.fixtureAssertions===9,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","bothIdleAfterDrainVerified","finalDrainVerified","hostEpollEdgeLevelVerified","levelRepeatsWithoutNewInputVerified","newDataReactivatesEdgeVerified","nonRoot","ownedPipeAndPollersVerified","partialReadEdgeSilentLevelReadyVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidEpollExecuted","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","hangupSemanticsTested","historicalRootCauseVerified","nativeArm64Verified","newWriteWhileUnreadTested","oneShotRearmTested","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===99&&a.eagainChecks===3&&a.registrationsRetired===2&&a.observedReadCounts.reduce((x,y)=>x+y,0)===99&&a.observedWriteCounts.reduce((x,y)=>x+y,0)===99,"byte accounting");
 req(equal(a.observedPairedPollMasks,[[0,0],[1,1],[0,1],[0,1],[0,0],[1,1],[0,0]])&&equal(a.observedReadCounts,[17,47,35])&&equal(a.observedWriteCounts,[64,35]),"exact trace");
 req(a.edgeEvents===2&&a.levelEvents===4&&a.edgeEvents===a.observedPairedPollMasks.reduce((n,v)=>n+v[0],0)&&a.levelEvents===a.observedPairedPollMasks.reduce((n,v)=>n+v[1],0),"event accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.eagainChecks===s.expectedEagainChecks&&a.edgeEvents===s.expectedEdgeEvents&&a.levelEvents===s.expectedLevelEvents&&equal(a.observedPairedPollMasks,s.expectedPairedPollMasks)&&equal(a.observedReadCounts,s.expectedReadCounts)&&equal(a.observedWriteCounts,s.expectedWriteCounts)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===119&&r.priorArchiveVerification.comparedBytes===1275&&r.priorArchiveVerification.eofChecks===2&&r.priorArchiveVerification.androidFileResizeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_epoll_edge_level/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-epoll-edge-level.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===111,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:99,edgeEvents:2,levelEvents:4,hostEpollEdgeLevelVerified:true,androidEpollExecuted:false}));
