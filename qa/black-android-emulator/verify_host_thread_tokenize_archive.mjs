import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48491718508.json"));
const expected={
  "run": 48491718508,
  "job": 148963977013,
  "sourceRevision": "03b4045a7bc35dff0ded1e8d673c6da3762be67f",
  "workflowConclusion": "success",
  "regressionRun": 48491718309,
  "regressionJob": 148963976544,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48490369489,
    "archiveOnly": true,
    "negativeControlsRejected": 161,
    "conversions": 18,
    "restores": 3,
    "hostThreadErrnoVerified": true,
    "androidThreadErrnoExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostThreadTokenizeExecuted": false,
    "expectedTokenRows": [
      [
        [
          101,
          102,
          103
        ],
        [
          104,
          105,
          106
        ]
      ],
      [
        [
          201,
          202,
          203
        ],
        [
          204,
          205,
          206
        ]
      ],
      [
        [
          301,
          302,
          303
        ],
        [
          304,
          305,
          306
        ]
      ]
    ],
    "expectedOrderRows": [
      [
        0,
        1,
        0,
        1
      ],
      [
        1,
        0,
        1,
        0
      ],
      [
        0,
        1,
        0,
        1
      ]
    ],
    "expectedExhaustedRows": [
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
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedContexts": 6,
    "expectedInitialCalls": 6,
    "expectedContinuationCalls": 18,
    "expectedTokens": 18,
    "expectedTokenBytes": 54,
    "expectedExactChecks": 18,
    "expectedExhaustionChecks": 6,
    "expectedWaits": 24,
    "expectedSerialReturns": 8,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_thread_tokenize",
    "run": "48491718508",
    "sourceRevision": "03b4045a7bc35dff0ded1e8d673c6da3762be67f",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedTokenRows": [
      [
        [
          101,
          102,
          103
        ],
        [
          104,
          105,
          106
        ]
      ],
      [
        [
          201,
          202,
          203
        ],
        [
          204,
          205,
          206
        ]
      ],
      [
        [
          301,
          302,
          303
        ],
        [
          304,
          305,
          306
        ]
      ]
    ],
    "observedOrderRows": [
      [
        0,
        1,
        0,
        1
      ],
      [
        1,
        0,
        1,
        0
      ],
      [
        0,
        1,
        0,
        1
      ]
    ],
    "observedExhaustedRows": [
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
      ]
    ],
    "creates": 2,
    "joins": 2,
    "contexts": 6,
    "initialCalls": 6,
    "continuationCalls": 18,
    "tokens": 18,
    "tokenBytes": 54,
    "exactChecks": 18,
    "exhaustionChecks": 6,
    "waits": 24,
    "serialReturns": 8,
    "identities": 2,
    "barrierDestroys": 1,
    "hostThreadTokenizeVerified": true,
    "perThreadAndContextIsolationVerified": true,
    "interleavedContinuationVerified": true,
    "delimiterChangesVerified": true,
    "repeatedDelimiterSkippingVerified": true,
    "exhaustionVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidThreadTokenizeExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "nonReentrantTokenizerTested": false,
    "sharedBufferMutationTested": false,
    "invalidArgumentsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_thread_tokenize_oracle_pass"
  },
  "artifact": {
    "id": 16373579075,
    "name": "black-host-thread-tokenize-aggregate",
    "sizeBytes": 884,
    "digest": "sha256:ff0263e5cb4b1c55f62b0e454e36d4b60ebdc3b6e97985605abf5a7ddcff36c6",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "0b6eeee3ab89692409f0c3679858ce98bf5bbb46",
    "workflow": "d46a1331df7dcb8d8d5da43c284083395bc40b59"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed reentrant tokenizer archive");
 const a=r.aggregate,s=r.selfTest,roles=3,contexts=2,tokens=3,phases=4;
 const tokenRows=Array.from({length:roles},(_,i)=>Array.from({length:contexts},(_,c)=>Array.from({length:tokens},(_,g)=>100*(i+1)+tokens*c+g+1)));
 const orderRows=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(i+g)%contexts));
 const exhausted=Array.from({length:roles},()=>Array(contexts).fill(1));
 req(eq(a.observedTokenRows,tokenRows)&&eq(s.expectedTokenRows,tokenRows)&&eq(a.observedOrderRows,orderRows)&&eq(s.expectedOrderRows,orderRows)&&eq(a.observedExhaustedRows,exhausted)&&eq(s.expectedExhaustedRows,exhausted),"independent token and context order model");
 const c={Creates:roles-1,Joins:roles-1,Contexts:roles*contexts,InitialCalls:roles*contexts,ContinuationCalls:roles*contexts*(phases-1),Tokens:roles*contexts*tokens,TokenBytes:tokenRows.flat(2).reduce((n,v)=>n+String(v).length,0),ExactChecks:roles*contexts*tokens,ExhaustionChecks:roles*contexts,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_thread_tokenize_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostThreadTokenizeExecuted===false,"host and reference scope");
 for(const k of ["hostThreadTokenizeVerified","perThreadAndContextIsolationVerified","interleavedContinuationVerified","delimiterChangesVerified","repeatedDelimiterSkippingVerified","exhaustionVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidThreadTokenizeExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","nonReentrantTokenizerTested","sharedBufferMutationTested","invalidArgumentsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_thread_tokenize/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-thread-tokenize.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===158,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,tokens:record.aggregate.tokens,exhaustionChecks:record.aggregate.exhaustionChecks,hostThreadTokenizeVerified:true,androidThreadTokenizeExecuted:false}));
