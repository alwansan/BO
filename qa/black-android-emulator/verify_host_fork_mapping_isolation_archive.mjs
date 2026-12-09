import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48305516739.json"));
const expected={
  "run": 48305516739,
  "job": 148308777411,
  "sourceRevision": "615b2586df965b2d2edb509d1366a164be315ec4",
  "workflowConclusion": "success",
  "regressionRun": 48305516498,
  "regressionJob": 148308777796,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48303638809,
    "archiveOnly": true,
    "negativeControlsRejected": 313,
    "comparedBytes": 101,
    "emptyCalls": 3,
    "emptyReads": 2,
    "hostNonblockingScopeVerified": true,
    "androidNonblockingScopeExecuted": false
  },
  "selfTest": {
    "expectedChildClosedMappings": 2,
    "expectedChildComparedBytes": 16384,
    "expectedComparedBytes": 32768,
    "expectedImageSha256": [
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ab0449dc5f79350873138c3a2c669839176dae06d7fd6175400c85fbec93f5b3",
        "1ef18de0cad2fa719b27a708efa8687c8290f671249993ba3b121d3a16a7a9e9"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "1ef18de0cad2fa719b27a708efa8687c8290f671249993ba3b121d3a16a7a9e9"
      ]
    ],
    "expectedPageSize": 4096,
    "expectedParentClosedMappings": 2,
    "expectedParentComparedBytes": 16384,
    "expectedPatches": [
      [
        113,
        37,
        149
      ],
      [
        211,
        53,
        193
      ]
    ],
    "expectedSnapshots": 8,
    "fixtureAssertions": 14,
    "hostForkMappingIsolationExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidForkMappingIsolationExecuted": false,
    "childBothWritesVerified": true,
    "childClosedMappings": 2,
    "childClosedPipeReader": true,
    "childConfirmedComparedBytes": 16384,
    "childExitCode": 0,
    "childInitialInheritanceVerified": true,
    "childPipeEofVerified": true,
    "childReaped": true,
    "cleanupError": false,
    "comparedBytes": 32768,
    "concurrentWritesTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_fork_mapping_isolation",
    "execInheritanceTested": false,
    "externalNetworkUsed": false,
    "fileBackedMappingTested": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostForkMappingIsolationVerified": true,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ab0449dc5f79350873138c3a2c669839176dae06d7fd6175400c85fbec93f5b3",
        "1ef18de0cad2fa719b27a708efa8687c8290f671249993ba3b121d3a16a7a9e9"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "1ef18de0cad2fa719b27a708efa8687c8290f671249993ba3b121d3a16a7a9e9"
      ]
    ],
    "observedPatches": [
      [
        113,
        37,
        149
      ],
      [
        211,
        53,
        193
      ]
    ],
    "outcome": "host_fork_mapping_isolation_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "parentClosedMappings": 2,
    "parentClosedPipeDescriptors": 2,
    "parentComparedBytes": 16384,
    "parentPrivateIsolationVerified": true,
    "parentSharedVisibilityVerified": true,
    "permissionsChanged": false,
    "physicalCopyMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "run": "48305516739",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "snapshots": 8,
    "sourceRevision": "615b2586df965b2d2edb509d1366a164be315ec4",
    "stage": "complete",
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16285846290,
    "name": "black-host-fork-mapping-isolation-aggregate",
    "sizeBytes": 1047,
    "digest": "sha256:08c11c99874da41eb709b1b3dda3d3a29ce34c084caee4ed9b9f36e29fd7c944",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "77cf37949c89a255844137308f81bdea0ff7354b",
    "workflow": "e45e350f31fe12b2821f9770f0e2e6801fcf28f0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact fork mapping isolation observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_fork_mapping_isolation_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostForkMappingIsolationExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","childBothWritesVerified","childClosedPipeReader","childInitialInheritanceVerified","childPipeEofVerified","childReaped","hostForkMappingIsolationVerified","parentPrivateIsolationVerified","parentSharedVisibilityVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidForkMappingIsolationExecuted","cleanupError","concurrentWritesTested","emulatorExecuted","execInheritanceTested","externalNetworkUsed","fileBackedMappingTested","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalCopyMeasured","physicalPhonePairVerified","privateAssetsUsed","rawAddressesRetained","rawDescriptorsRetained","rawPayloadRetained","rawPidsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const n=4096,patches=[[113,37,149],[211,53,193]],original=[17,59].map(seed=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1)));
 const child=original.map((data,i)=>{const [start,len,seed]=patches[i];const out=Buffer.from(data);for(let k=0;k<len;k++)out[start+k]=(seed+31*k)%251+1;return out;});
 const parent=[original[0],child[1]],images=[original,original,child,parent],hashes=images.map(pair=>pair.map(sha));
 req(eq(a.observedPatches,patches)&&eq(s.expectedPatches,patches)&&eq(a.observedImageSha256,hashes)&&eq(s.expectedImageSha256,hashes),"independent bytewise mapping model");
 req(a.pageSize===n&&s.expectedPageSize===n&&a.snapshots===8&&s.expectedSnapshots===8,"page and snapshot counts");
 const parentBytes=[images[0],images[3]].flat().reduce((x,y)=>x+y.length,0),childBytes=[images[1],images[2]].flat().reduce((x,y)=>x+y.length,0);
 req(parentBytes===16384&&childBytes===16384&&a.parentComparedBytes===parentBytes&&s.expectedParentComparedBytes===parentBytes&&a.childConfirmedComparedBytes===childBytes&&s.expectedChildComparedBytes===childBytes&&a.comparedBytes===parentBytes+childBytes&&s.expectedComparedBytes===32768,"exact comparison counts");
 req(a.parentClosedMappings===2&&s.expectedParentClosedMappings===2&&a.childClosedMappings===2&&s.expectedChildClosedMappings===2&&a.parentClosedPipeDescriptors===2&&a.childExitCode===0,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===313&&r.priorArchiveVerification.androidNonblockingScopeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_fork_mapping_isolation/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-fork-mapping-isolation.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===109,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,parentComparedBytes:record.aggregate.parentComparedBytes,childConfirmedComparedBytes:record.aggregate.childConfirmedComparedBytes,hostForkMappingIsolationVerified:true,androidForkMappingIsolationExecuted:false}));
