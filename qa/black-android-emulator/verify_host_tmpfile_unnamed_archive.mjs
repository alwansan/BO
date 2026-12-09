import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48340958054.json"));
const expected={
  "run": 48340958054,
  "job": 148434948579,
  "sourceRevision": "13e52e2a06e9b00aa0119756d6e38f5a1b6c7ef4",
  "workflowConclusion": "success",
  "regressionRun": 48340958193,
  "regressionJob": 148434961689,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48338689924,
    "archiveOnly": true,
    "negativeControlsRejected": 182,
    "comparedBytes": 672,
    "payloadBytes": 203,
    "hostStreamWaitallVerified": true,
    "androidStreamWaitallExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 4,
    "expectedComparedBytes": 671,
    "expectedFullReadbacks": 12,
    "expectedImageSha256": [
      [
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "7f0c6b008f2704aa3aa589dd679c255b23ada307e4b45651c87f9758f1c40749",
        "5e668632586c8a12234f63c32d38ac2b809df91f4bb0ea66b6bde7865022c1d4",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "5e668632586c8a12234f63c32d38ac2b809df91f4bb0ea66b6bde7865022c1d4",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ]
    ],
    "expectedLinkCounts": [
      [
        0,
        0,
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
        1
      ],
      [
        0,
        1
      ],
      [
        1
      ]
    ],
    "expectedPositions": [
      [
        11,
        29,
        7
      ],
      [
        11,
        29,
        7
      ],
      [
        11,
        29,
        7
      ],
      [
        29,
        7
      ],
      [
        7
      ]
    ],
    "expectedSizes": [
      [
        0,
        0,
        41
      ],
      [
        97,
        83,
        41
      ],
      [
        120,
        83,
        41
      ],
      [
        83,
        41
      ],
      [
        41
      ]
    ],
    "expectedUnnamedCreates": 2,
    "expectedViews": [
      [
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ],
      [
        1,
        2
      ],
      [
        2
      ]
    ],
    "expectedVisibleEntryCounts": [
      1,
      1,
      1,
      1,
      1
    ],
    "expectedWriteCalls": 4,
    "expectedWrites": [
      [
        0,
        17,
        0,
        97
      ],
      [
        1,
        59,
        0,
        83
      ],
      [
        0,
        113,
        97,
        23
      ],
      [
        1,
        149,
        19,
        13
      ]
    ],
    "expectedWrittenBytes": 216,
    "fixtureAssertions": 14,
    "hostTmpfileUnnamedExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidTmpfileUnnamedExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 4,
    "comparedBytes": 671,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "distinctUnnamedObjectsVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_tmpfile_unnamed",
    "extensionAndPatchVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 12,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostTmpfileUnnamedVerified": true,
    "independentCloseContinuityVerified": true,
    "linkPublicationAttempted": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "7f0c6b008f2704aa3aa589dd679c255b23ada307e4b45651c87f9758f1c40749",
        "5e668632586c8a12234f63c32d38ac2b809df91f4bb0ea66b6bde7865022c1d4",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "5e668632586c8a12234f63c32d38ac2b809df91f4bb0ea66b6bde7865022c1d4",
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ],
      [
        "85c733cd3972a6fbd540eb91808210f7e2f89c210213c1d03d2457cbfe40b3d6"
      ]
    ],
    "observedLinkCounts": [
      [
        0,
        0,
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
        1
      ],
      [
        0,
        1
      ],
      [
        1
      ]
    ],
    "observedPositions": [
      [
        11,
        29,
        7
      ],
      [
        11,
        29,
        7
      ],
      [
        11,
        29,
        7
      ],
      [
        29,
        7
      ],
      [
        7
      ]
    ],
    "observedSizes": [
      [
        0,
        0,
        41
      ],
      [
        97,
        83,
        41
      ],
      [
        120,
        83,
        41
      ],
      [
        83,
        41
      ],
      [
        41
      ]
    ],
    "observedViews": [
      [
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ],
      [
        0,
        1,
        2
      ],
      [
        1,
        2
      ],
      [
        2
      ]
    ],
    "observedVisibleEntryCounts": [
      1,
      1,
      1,
      1,
      1
    ],
    "observedWrites": [
      [
        0,
        17,
        0,
        97
      ],
      [
        1,
        59,
        0,
        83
      ],
      [
        0,
        113,
        97,
        23
      ],
      [
        1,
        149,
        19,
        13
      ]
    ],
    "outcome": "host_tmpfile_unnamed_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalReclamationMeasured": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48340958054",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "13e52e2a06e9b00aa0119756d6e38f5a1b6c7ef4",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedControlVerified": true,
    "unchangedPositionsMetadataFlagsVerified": true,
    "unnamedCreates": 2,
    "visibleDirectoryUnchangedVerified": true,
    "writeCalls": 4,
    "writtenBytes": 216,
    "zeroLinkCountsVerified": true
  },
  "artifact": {
    "id": 16303996326,
    "name": "black-host-tmpfile-unnamed-aggregate",
    "sizeBytes": 1289,
    "digest": "sha256:fe96cb4425cd4038347c2c3fd371301a0bae93bedb7ead61a0b720513089188e",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "fc4e8ba7fd81dbffe6247cca317c757e5b6ea9d9",
    "workflow": "5f8136b147f4ca0304eb9c45018fa7389a761a42"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact unnamed tmpfile observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_tmpfile_unnamed_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostTmpfileUnnamedExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","distinctUnnamedObjectsVerified","extensionAndPatchVerified","hostTmpfileUnnamedVerified","independentCloseContinuityVerified","nonRoot","temporaryDirectoryRetired","unchangedControlVerified","unchangedPositionsMetadataFlagsVerified","visibleDirectoryUnchangedVerified","zeroLinkCountsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidTmpfileUnnamedExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","linkPublicationAttempted","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalReclamationMeasured","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const live=new Map([[0,Buffer.alloc(0)],[1,Buffer.alloc(0)],[2,data(197,41)]]),views=[],sizes=[],links=[],positions=[],hashes=[],entries=[],writes=[];
 const pos=[11,29,7],link=[0,0,1];let compared=0,full=0,written=0;
 const snap=()=>{const v=[...live.keys()];const z=v.map(k=>live.get(k).length);views.push(v);sizes.push(z);links.push(v.map(k=>link[k]));positions.push(v.map(k=>pos[k]));hashes.push(v.map(k=>sha(live.get(k))));entries.push(1);compared+=z.reduce((x,y)=>x+y,0);full+=v.length;};
 const put=(k,seed,off,n)=>{const old=live.get(k);req(k!==2&&old&&off<=old.length,"valid write");const b=Buffer.alloc(Math.max(old.length,off+n));old.copy(b);data(seed,n).copy(b,off);live.set(k,b);writes.push([k,seed,off,n]);written+=n;};
 snap();put(0,17,0,97);put(1,59,0,83);snap();put(0,113,97,23);put(1,149,19,13);snap();live.delete(0);snap();live.delete(1);snap();
 for(const [key,value] of Object.entries({Views:views,Writes:writes,Sizes:sizes,LinkCounts:links,Positions:positions,ImageSha256:hashes,VisibleEntryCounts:entries})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({UnnamedCreates:2,WriteCalls:writes.length,WrittenBytes:written,FullReadbacks:full,ComparedBytes:compared,ClosedDescriptors:4})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(full===12&&written===216&&compared===671&&a.temporaryDirectoryRetired,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===182&&r.priorArchiveVerification.androidStreamWaitallExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_tmpfile_unnamed/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-tmpfile-unnamed.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===241,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,unnamedCreates:record.aggregate.unnamedCreates,hostTmpfileUnnamedVerified:true,androidTmpfileUnnamedExecuted:false}));
