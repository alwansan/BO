import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48405683205.json"));
const expected={
  "run": 48405683205,
  "job": 148667166144,
  "sourceRevision": "26046dc4649410f737f84e3f4a054ed4b6dd3ff9",
  "workflowConclusion": "success",
  "regressionRun": 48405682854,
  "regressionJob": 148667165457,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48403819166,
    "archiveOnly": true,
    "negativeControlsRejected": 276,
    "totalComparedBytes": 163840,
    "childPageViews": 20,
    "parentPageViews": 24,
    "hostMadviseDontforkVerified": true,
    "androidMadviseDontforkExecuted": false
  },
  "selfTest": {
    "expectedAdditiveChecks": 12,
    "expectedChildAccountingViews": 3,
    "expectedChildComparedBytes": 24576,
    "expectedComparisonChecks": 15,
    "expectedExitCodes": [
      0,
      7,
      23
    ],
    "expectedFields": [
      "ru_minflt",
      "ru_majflt",
      "ru_nvcsw",
      "ru_nivcsw",
      "ru_maxrss"
    ],
    "expectedForkCalls": 3,
    "expectedMaximumChecks": 3,
    "expectedParentUsageViews": 7,
    "expectedPlan": [
      [
        1,
        17,
        0
      ],
      [
        2,
        53,
        7
      ],
      [
        3,
        89,
        23
      ]
    ],
    "expectedReapedChildren": 3,
    "expectedRows": [
      [
        1,
        17,
        0,
        4096,
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ],
      [
        2,
        53,
        7,
        8192,
        "e8bdeb4ec22dbb6d421fa4d778b2e27d46679d6753b47993eecd1cea86090e2f",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ],
      [
        3,
        89,
        23,
        12288,
        "c9d03794bc57ff738a08f77df795e1dfeaee92d2adc7166276409931bcafa3e1",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ]
    ],
    "expectedStableBaselineChecks": 3,
    "expectedWait4Calls": 3,
    "fixtureAssertions": 12,
    "hostWait4AccountingExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "additiveChecks": 12,
    "additiveCountersVerified": true,
    "allOwnedObjectsRetired": true,
    "androidWait4AccountingExecuted": false,
    "childAccountingViews": 3,
    "childComparedBytes": 24576,
    "childPayloadConfirmedByExit": true,
    "cleanupError": false,
    "comparisonChecks": 15,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_wait4_accounting",
    "exactWait4IdentityVerified": true,
    "exitCodes": [
      0,
      7,
      23
    ],
    "externalNetworkUsed": false,
    "forkCalls": 3,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostWait4AccountingVerified": true,
    "maximumChecks": 3,
    "maximumRssAggregationVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "normalIntentionalExitsVerified": true,
    "observedFields": [
      "ru_minflt",
      "ru_majflt",
      "ru_nvcsw",
      "ru_nivcsw",
      "ru_maxrss"
    ],
    "observedPlan": [
      [
        1,
        17,
        0
      ],
      [
        2,
        53,
        7
      ],
      [
        3,
        89,
        23
      ]
    ],
    "observedRows": [
      [
        1,
        17,
        0,
        4096,
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ],
      [
        2,
        53,
        7,
        8192,
        "e8bdeb4ec22dbb6d421fa4d778b2e27d46679d6753b47993eecd1cea86090e2f",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ],
      [
        3,
        89,
        23,
        12288,
        "c9d03794bc57ff738a08f77df795e1dfeaee92d2adc7166276409931bcafa3e1",
        [
          1,
          1,
          1,
          1,
          1
        ]
      ]
    ],
    "outcome": "host_wait4_accounting_oracle_pass",
    "packageInstallAttempted": false,
    "parentUsageViews": 7,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "rawUsageValuesRetained": false,
    "reapedChildren": 3,
    "resourceLimitsChanged": false,
    "run": "48405683205",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "26046dc4649410f737f84e3f4a054ed4b6dd3ff9",
    "stableBaselineChecks": 3,
    "stableReapedBaselineVerified": true,
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unrelatedProcessesQueried": false,
    "wait4Calls": 3
  },
  "artifact": {
    "id": 16336421506,
    "name": "black-host-wait4-accounting-aggregate",
    "sizeBytes": 1095,
    "digest": "sha256:109cf94a157ccfbe838b3a281dd7d42b4e975b52308bc09bc7f352d57132bbc1",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "008046033bb6ba0705d1c977a91754e06a81da07",
    "workflow": "74e75fa73ffbee281aebd88d325a5e516dada3bf"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact wait4 observation");
 const a=r.aggregate,s=r.selfTest,page=4096,plan=[[1,17,0],[2,53,7],[3,89,23]],fields=["ru_minflt","ru_majflt","ru_nvcsw","ru_nivcsw","ru_maxrss"];
 const rows=plan.map(([pages,seed,code])=>[pages,seed,code,pages*page,sha(data(seed,pages*page)),fields.map(()=>1)]);
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows,Fields:fields}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=rows.length;
 for(const [k,v] of Object.entries({ExitCodes:plan.map(x=>x[2]),ForkCalls:n,Wait4Calls:n,ReapedChildren:n,ParentUsageViews:1+2*n,ChildAccountingViews:n,AdditiveChecks:4*n,MaximumChecks:n,ComparisonChecks:5*n,StableBaselineChecks:n,ChildComparedBytes:rows.reduce((t,x)=>t+x[3],0)}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(n===3&&a.childComparedBytes===24576&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_wait4_accounting_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostWait4AccountingExecuted,"scope");
 for(const k of ["hostWait4AccountingVerified","exactWait4IdentityVerified","normalIntentionalExitsVerified","stableReapedBaselineVerified","additiveCountersVerified","maximumRssAggregationVerified","childPayloadConfirmedByExit","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidWait4AccountingExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","resourceLimitsChanged","rawUsageValuesRetained","rawPidsRetained","rawPayloadRetained","unrelatedProcessesQueried","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_wait4_accounting/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-wait4-accounting.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===177,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,childComparedBytes:record.aggregate.childComparedBytes,comparisonChecks:record.aggregate.comparisonChecks,hostWait4AccountingVerified:true,androidWait4AccountingExecuted:false}));
