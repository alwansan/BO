import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48503571323.json"));
const expected={
  "run": 48503571323,
  "job": 149003678061,
  "sourceRevision": "1616669420cb0f57124e8fb39b6dffb7fffbe5f5",
  "workflowConclusion": "success",
  "regressionRun": 48503571197,
  "regressionJob": 149003678111,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48501849398,
    "archiveOnly": true,
    "negativeControlsRejected": 468,
    "parseCalls": 18,
    "roundtripChecks": 18,
    "hostAddressCodecVerified": true,
    "androidAddressCodecExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostRegexExecuted": false,
    "expectedSpanRows": [
      [
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedCompiles": 12,
    "expectedGroupCounts": 12,
    "expectedExecutions": 24,
    "expectedSpanChecks": 120,
    "expectedAbsentChecks": 24,
    "expectedPresentChecks": 96,
    "expectedPreservationChecks": 60,
    "expectedFrees": 12,
    "expectedWaits": 24,
    "expectedSerialReturns": 8,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_regex",
    "run": "48503571323",
    "sourceRevision": "1616669420cb0f57124e8fb39b6dffb7fffbe5f5",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedSpanRows": [
      [
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ],
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ]
        ],
        [
          [
            [
              [
                0,
                6
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ],
            [
              [
                0,
                8
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                5,
                8
              ],
              [
                6,
                8
              ]
            ]
          ],
          [
            [
              [
                0,
                9
              ],
              [
                0,
                2
              ],
              [
                3,
                6
              ],
              [
                6,
                9
              ],
              [
                7,
                9
              ]
            ],
            [
              [
                0,
                5
              ],
              [
                0,
                2
              ],
              [
                3,
                5
              ],
              [
                -1,
                -1
              ],
              [
                -1,
                -1
              ]
            ]
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "compiles": 12,
    "groupCounts": 12,
    "executions": 24,
    "spanChecks": 120,
    "absentChecks": 24,
    "presentChecks": 96,
    "preservationChecks": 60,
    "frees": 12,
    "waits": 24,
    "serialReturns": 8,
    "identities": 2,
    "barrierDestroys": 1,
    "hostRegexVerified": true,
    "ownedRegexIsolationVerified": true,
    "positiveMatchesVerified": true,
    "captureOffsetsVerified": true,
    "optionalCaptureAbsenceVerified": true,
    "reuseAndPriorOutputPreservationVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidRegexExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "nonmatchingInputTested": false,
    "invalidPatternTested": false,
    "globalLocaleMutationUsed": false,
    "sharedRegexMutationTested": false,
    "allocationReclamationMeasured": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawMemoryAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_regex_oracle_pass"
  },
  "artifact": {
    "id": 16381311048,
    "name": "black-host-regex-aggregate",
    "sizeBytes": 907,
    "digest": "sha256:9e6da3bf0511e6451c0901443f496adf82cea39da70e57859e3687253a9ab3c2",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "fec3b9004b3255069399da0d17c754ab1779e17d",
    "workflow": "9b2a903c876d7a99b445d1dbfb9471f8bf953077"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed regular expression archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=2,passes=2,contexts=2,groups=5,cases=roles*phases*contexts*passes;
 const pats=[new RegExp("^([A-Z]{2})-([0-9]{3})(:([a-z]{2}))?$","d"),new RegExp("^([a-z]{2})=([0-9]{2})(/([A-Z]{2}))?$","d")];
 const spans=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>Array.from({length:passes},(_,p)=>Array.from({length:contexts},(_,c)=>{
  const opt=(i+g+p+c)%2===0;
  const text=c===0?String.fromCharCode(65+i,68+g)+"-"+(100+i*20+g*4+p)+(opt?":xy":""):String.fromCharCode(97+i,100+g)+"="+(10+i*20+g*4+p)+(opt?"/XY":"");
  const m=pats[c].exec(text);req(m!==null&&m.indices.length===groups,"independent capture model");
  return m.indices.map(x=>x===undefined?[-1,-1]:x);
 }))));
 const flat=spans.flat(4);
 const absent=flat.filter(x=>x[0]===-1).length;
 req(flat.length===120&&absent===24&&eq(a.observedSpanRows,spans)&&eq(s.expectedSpanRows,spans),"independent capture offset and participation model");
 const c={Creates:roles-1,Joins:roles-1,Compiles:roles*phases*contexts,GroupCounts:roles*phases*contexts,Executions:cases,SpanChecks:cases*groups,AbsentChecks:absent,PresentChecks:cases*groups-absent,PreservationChecks:roles*phases*contexts*groups,Frees:roles*phases*contexts,Waits:roles*phases*passes*2,SerialReturns:phases*passes*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_regex_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostRegexExecuted===false,"host and reference scope");
 for(const k of ["hostRegexVerified","ownedRegexIsolationVerified","positiveMatchesVerified","captureOffsetsVerified","optionalCaptureAbsenceVerified","reuseAndPriorOutputPreservationVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidRegexExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","nonmatchingInputTested","invalidPatternTested","globalLocaleMutationUsed","sharedRegexMutationTested","allocationReclamationMeasured","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_regex/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-regex.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===570,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,executions:record.aggregate.executions,spanChecks:record.aggregate.spanChecks,hostRegexVerified:true,androidRegexExecuted:false}));
