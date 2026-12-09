import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48423875373.json"));
const expected={
  "run": 48423875373,
  "job": 148732128184,
  "sourceRevision": "b69cf732ec74dd4744ec1ad6fe009121901da3a9",
  "workflowConclusion": "success",
  "regressionRun": 48423875759,
  "regressionJob": 148732130033,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48422348456,
    "archiveOnly": true,
    "negativeControlsRejected": 317,
    "operations": 14,
    "guardComparedBytes": 1280,
    "hostProcessSemaphoresVerified": true,
    "androidProcessSemaphoresExecuted": false
  },
  "selfTest": {
    "expectedCloseCalls": 4,
    "expectedComparedBytes": 6656,
    "expectedCreateCalls": 2,
    "expectedDescriptorViews": 8,
    "expectedDistinctGenerationChecks": 1,
    "expectedIdentityChecks": 2,
    "expectedImageRows": [
      [
        "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02",
        "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1"
      ],
      [
        "9a7c1b468c9dd2ad51cfcc999609386156a088127f16c363b071a42fa55a5251",
        "3aa71cb9c44c67c30c1cd262c940b2e38f485da9f6c189186462416c30b22a22"
      ],
      [
        "cc95797bd1ecc492aaccb8f23a18af51cb353f0b55b693edb30372d3c9491f25",
        "f222464de023436e9bb90303b0ee93dd7a8100aa09b4335c2357c44491699a67"
      ]
    ],
    "expectedMappingCalls": 4,
    "expectedMappingViews": 18,
    "expectedReopenCalls": 2,
    "expectedSnapshots": 6,
    "expectedTruncateCalls": 2,
    "expectedUnlinkCalls": 2,
    "expectedUnmapCalls": 4,
    "expectedViewCounts": [
      4,
      4,
      2,
      6,
      6,
      4
    ],
    "expectedWrites": [
      [
        0,
        0,
        11,
        37,
        17
      ],
      [
        1,
        1,
        73,
        53,
        41
      ],
      [
        0,
        0,
        111,
        19,
        67
      ],
      [
        1,
        0,
        5,
        23,
        89
      ],
      [
        0,
        1,
        141,
        29,
        113
      ]
    ],
    "expectedWrittenBytes": 161,
    "fixtureAssertions": 12,
    "hostNamedShmExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidNamedShmExecuted": false,
    "bothMappingsSurviveCloseVerified": true,
    "cleanupError": false,
    "closeCalls": 4,
    "comparedBytes": 6656,
    "concurrentMutationTested": false,
    "createCalls": 2,
    "crossProcessTested": false,
    "deniedOperationsTested": false,
    "descriptorViews": 8,
    "distinctGenerationChecks": 1,
    "distinctGenerationIdentityVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_named_shm",
    "exactImagesVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostNamedShmVerified": true,
    "identityChecks": 2,
    "mappingCalls": 4,
    "mappingViews": 18,
    "nativeArm64Verified": false,
    "newGenerationIsolationVerified": true,
    "nonRoot": true,
    "observedImageRows": [
      [
        "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02"
      ],
      [
        "5ca357930b0a15d86ba45420e0d2463ead38831c4f8e43751cdfd4e4ef55cd02",
        "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1"
      ],
      [
        "9a7c1b468c9dd2ad51cfcc999609386156a088127f16c363b071a42fa55a5251",
        "3aa71cb9c44c67c30c1cd262c940b2e38f485da9f6c189186462416c30b22a22"
      ],
      [
        "cc95797bd1ecc492aaccb8f23a18af51cb353f0b55b693edb30372d3c9491f25",
        "f222464de023436e9bb90303b0ee93dd7a8100aa09b4335c2357c44491699a67"
      ]
    ],
    "observedViewCounts": [
      4,
      4,
      2,
      6,
      6,
      4
    ],
    "observedWrites": [
      [
        0,
        0,
        11,
        37,
        17
      ],
      [
        1,
        1,
        73,
        53,
        41
      ],
      [
        0,
        0,
        111,
        19,
        67
      ],
      [
        1,
        0,
        5,
        23,
        89
      ],
      [
        0,
        1,
        141,
        29,
        113
      ]
    ],
    "oldMappingSurvivesUnlinkAndCloseVerified": true,
    "outcome": "host_named_shm_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawNamesRetained": false,
    "rawPayloadRetained": false,
    "reopenCalls": 2,
    "run": "48423875373",
    "sameGenerationAliasVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "snapshots": 6,
    "sourceRevision": "b69cf732ec74dd4744ec1ad6fe009121901da3a9",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "truncateCalls": 2,
    "unlinkCalls": 2,
    "unmapCalls": 4,
    "writtenBytes": 161,
    "zeroInitializationVerified": true
  },
  "artifact": {
    "id": 16343179745,
    "name": "black-host-named-shm-aggregate",
    "sizeBytes": 1219,
    "digest": "sha256:d918d78b9e57a4feb62dcbc161e2968b56d127e21fd9ac47c84c6c88e0b8ecb2",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "c2ab49f15bf47988de1cacaea59aef0248c00145",
    "workflow": "2aeff26a48e33db4c7999106bf27d42709049d62"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact observed named shm archive");
 const a=r.aggregate,s=r.selfTest;
 const writes=[[0,0,11,37,17],[1,1,73,53,41],[0,0,111,19,67],[1,0,5,23,89],[0,1,141,29,113]];
 const phases=[[1,1,[]],[1,1,[0]],[1,0,[]],[2,1,[]],[2,1,[1,2]],[2,0,[3,4]]];
 const images=[Buffer.alloc(256),Buffer.alloc(256)],rows=[],viewCounts=[];
 let mv=0,fv=0,wb=0;
 for(const [maps,fds,ops] of phases){
  for(const i of ops){const [g,slot,off,n,seed]=writes[i];req(g<maps&&slot<2&&off+n<=256,"valid write");for(let j=0;j<n;j++)images[g][off+j]=(seed+31*j)%251+1;wb+=n;}
  rows.push(images.slice(0,maps).map(sha));viewCounts.push(2*(maps+fds));mv+=2*maps;fv+=2*fds;
 }
 for(const [k,v] of Object.entries({Writes:writes,ImageRows:rows,ViewCounts:viewCounts}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const counts={CreateCalls:2,ReopenCalls:2,UnlinkCalls:2,TruncateCalls:2,MappingCalls:4,CloseCalls:4,UnmapCalls:4,Snapshots:phases.length,MappingViews:mv,DescriptorViews:fv,ComparedBytes:256*(mv+fv),WrittenBytes:wb,IdentityChecks:2,DistinctGenerationChecks:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_named_shm_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostNamedShmExecuted,"scope");
 for(const k of ["hostNamedShmVerified","zeroInitializationVerified","sameGenerationAliasVisibilityVerified","distinctGenerationIdentityVerified","oldMappingSurvivesUnlinkAndCloseVerified","newGenerationIsolationVerified","bothMappingsSurviveCloseVerified","exactImagesVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidNamedShmExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawNamesRetained","rawAddressesRetained","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","crossProcessTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_named_shm/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-named-shm.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===172,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,mappingViews:record.aggregate.mappingViews,hostNamedShmVerified:true,androidNamedShmExecuted:false}));
