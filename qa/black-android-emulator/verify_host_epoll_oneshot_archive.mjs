import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48112509136.json"));
const expected={
  "run": 48112509136,
  "job": 147641101301,
  "sourceRevision": "74d78e1d17e5c435fd686ae4c0264a5848dbe7e1",
  "workflowConclusion": "success",
  "regressionRun": 48112509205,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48110513644,
    "archiveOnly": true,
    "negativeControlsRejected": 118,
    "fixtureCount": 9,
    "newSerializedDiagnosticReports": 6,
    "syntheticAdmissionCount": 2,
    "runtimeCandidateApplied": false,
    "androidAcceptance": false
  },
  "selfTest": {
    "expectedTraceLength": 30,
    "expectedTraceSha256": "098b7e35a2cb155a1abdfdfef08f792234eff2a33cd5c7775468e8c12666f167",
    "fixtureAssertions": 9,
    "hostEpollExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidLooperExecuted": false,
    "cleanupError": false,
    "deliveredEvents": 5,
    "descriptorFlagsVerified": true,
    "drainedEagainObservations": 3,
    "emptyRearmThenNewWriteVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_eventfd_epoll_oneshot",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostEpollOneshotVerified": true,
    "hostMachine": "x86_64",
    "idlePolls": 6,
    "independentDescriptorDeliveryVerified": true,
    "independentPendingCounterPreserved": true,
    "logicalDeliveryOrder": [
      "A",
      "B",
      "A",
      "A",
      "B"
    ],
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedTraceLength": 30,
    "observedTraceSha256": "098b7e35a2cb155a1abdfdfef08f792234eff2a33cd5c7775468e8c12666f167",
    "outcome": "host_epoll_oneshot_oracle_pass",
    "ownedEventfds": 2,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "readCounterTotal": 26,
    "readCounterValues": [
      8,
      7,
      11
    ],
    "rearms": 5,
    "registrations": 2,
    "run": "48112509136",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "74d78e1d17e5c435fd686ae4c0264a5848dbe7e1",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unreadCounterPreservedAcrossRearm": true,
    "unreadDisarmedSuppressionVerified": true,
    "unregistrations": 2,
    "writes": 4,
    "writtenCounterTotal": 26
  },
  "artifact": {
    "id": 16190674666,
    "name": "black-host-epoll-oneshot-aggregate",
    "sizeBytes": 867,
    "digest": "sha256:967b3b9b59eaa6815567d551f30ce2c3756ccabc18212083eabb874a24e5724e",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "8b5178413aad6ed938adb9bf38f910df47003f01",
    "workflow": "c21f2f74a26f67c5fdc42578ea89a742b9c2a8dd"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact bounded epoll observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_epoll_oneshot_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostEpollExecuted===false&&s.fixtureAssertions===9&&s.expectedTraceLength===30,"synthetic oracle");
 for(const k of ["allOwnedObjectsRetired","descriptorFlagsVerified","emptyRearmThenNewWriteVerified","hostEpollOneshotVerified","independentDescriptorDeliveryVerified","independentPendingCounterPreserved","unreadCounterPreservedAcrossRearm","unreadDisarmedSuppressionVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidLooperExecuted","cleanupError","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.deliveredEvents===5&&a.rearms===5&&a.idlePolls===6&&a.drainedEagainObservations===3&&a.ownedEventfds===2&&a.registrations===2&&a.unregistrations===2&&a.writes===4&&a.writtenCounterTotal===26&&a.readCounterTotal===26&&a.observedTraceLength===30,"measured counts");
 req(JSON.stringify(a.logicalDeliveryOrder)===JSON.stringify(["A","B","A","A","B"])&&JSON.stringify(a.readCounterValues)===JSON.stringify([8,7,11]),"measured ordering");
 req(a.observedTraceSha256===s.expectedTraceSha256&&r.priorArchiveVerification.negativeControlsRejected===118,"trace and prior archive");
}
verify(record);
const source=read("./host_epoll_oneshot/probe.py");
req(createHash("sha1").update("blob "+source.length+"\0").update(source).digest("hex")===record.sourceBlobs.python,"pinned python");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-epoll-oneshot.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,observedTraceLength:30,deliveredEvents:5,readCounterTotal:26,hostEpollOneshotVerified:true,androidLooperExecuted:false}));
