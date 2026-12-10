import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48513285807.json"));
const expected={
  "run": 48513285807,
  "job": 149036749353,
  "sourceRevision": "e43902ba0716fa2e02ccb87151617c435cb076f3",
  "workflowConclusion": "success",
  "regressionRun": 48513285680,
  "regressionJob": 149036748895,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48511383367,
    "archiveOnly": true,
    "negativeControlsRejected": 382,
    "parses": 36,
    "valueChecks": 36,
    "hostFloatParseVerified": true,
    "androidFloatParseExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostCalendarTextExecuted": false,
    "expectedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          0,
          1
        ]
      ]
    ],
    "expectedCivilRows": [
      [
        [
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ],
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ]
        ],
        [
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ],
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ]
        ]
      ],
      [
        [
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ],
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ]
        ],
        [
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ],
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ]
        ]
      ],
      [
        [
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ],
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ]
        ],
        [
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ],
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ]
        ]
      ]
    ],
    "expectedEndRows": [
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ],
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ],
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ]
    ],
    "expectedTextRows": [
      [
        [
          "2000-02-29T03:04:05",
          "19/01/2038 03:14:07"
        ],
        [
          "2038-01-19T03:14:07",
          "31/12/1969 23:59:58"
        ]
      ],
      [
        [
          "2038-01-19T03:14:07",
          "31/12/1969 23:59:58"
        ],
        [
          "1969-12-31T23:59:58",
          "29/02/2000 03:04:05"
        ]
      ],
      [
        [
          "1969-12-31T23:59:58",
          "29/02/2000 03:04:05"
        ],
        [
          "2000-02-29T03:04:05",
          "19/01/2038 03:14:07"
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedLocales": 6,
    "expectedParses": 12,
    "expectedFormats": 12,
    "expectedFieldChecks": 72,
    "expectedEndChecks": 12,
    "expectedFormatChecks": 12,
    "expectedInputChecks": 12,
    "expectedGuardChecks": 12,
    "expectedPreservationChecks": 12,
    "expectedFrees": 6,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_calendar_text",
    "run": "48513285807",
    "sourceRevision": "e43902ba0716fa2e02ccb87151617c435cb076f3",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          0,
          1
        ]
      ]
    ],
    "observedCivilRows": [
      [
        [
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ],
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ]
        ],
        [
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ],
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ]
        ]
      ],
      [
        [
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ],
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ]
        ],
        [
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ],
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ]
        ]
      ],
      [
        [
          [
            1969,
            12,
            31,
            23,
            59,
            58
          ],
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ]
        ],
        [
          [
            2000,
            2,
            29,
            3,
            4,
            5
          ],
          [
            2038,
            1,
            19,
            3,
            14,
            7
          ]
        ]
      ]
    ],
    "observedEndRows": [
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ],
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ],
      [
        [
          19,
          19
        ],
        [
          19,
          19
        ]
      ]
    ],
    "observedTextRows": [
      [
        [
          "2000-02-29T03:04:05",
          "19/01/2038 03:14:07"
        ],
        [
          "2038-01-19T03:14:07",
          "31/12/1969 23:59:58"
        ]
      ],
      [
        [
          "2038-01-19T03:14:07",
          "31/12/1969 23:59:58"
        ],
        [
          "1969-12-31T23:59:58",
          "29/02/2000 03:04:05"
        ]
      ],
      [
        [
          "1969-12-31T23:59:58",
          "29/02/2000 03:04:05"
        ],
        [
          "2000-02-29T03:04:05",
          "19/01/2038 03:14:07"
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "locales": 6,
    "parses": 12,
    "formats": 12,
    "fieldChecks": 72,
    "endChecks": 12,
    "formatChecks": 12,
    "inputChecks": 12,
    "guardChecks": 12,
    "preservationChecks": 12,
    "frees": 6,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostCalendarTextVerified": true,
    "ownedTimeLocalesVerified": true,
    "civilFieldsVerified": true,
    "unconsumedDelimiterVerified": true,
    "exactFormatVerified": true,
    "ownedInputsPreserved": true,
    "priorOutputPreserved": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidCalendarTextExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidDateTested": false,
    "shortBufferTested": false,
    "nonCLocaleTested": false,
    "globalLocaleMutationUsed": false,
    "timezoneMutationUsed": false,
    "epochConversionUsed": false,
    "currentClockRead": false,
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
    "outcome": "host_calendar_text_oracle_pass"
  },
  "artifact": {
    "id": 16387157311,
    "name": "black-host-calendar-text-aggregate",
    "sizeBytes": 1053,
    "digest": "sha256:25821c03a9c2b7432889f1263fd8441aaf647beafaf9903e82ddb88a76eff3d6",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "e23c63b9b83c6190eb0de5d72f44ed799922f5b7",
    "workflow": "7be2a2b2804b5479c9a4d6ce13128ef3a11e79b0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(a,s){
 const roles=3,phases=2,formats=2,fields=6;
 const dates=["2000-02-29T03:04:05","2038-01-19T03:14:07","1969-12-31T23:59:58"];
 const civil=dates.map(x=>x.match(/\d+/g).map(Number));
 const fixture=Array.from({length:roles},(_,r)=>Array.from({length:phases},(_,g)=>Array.from({length:formats},(_,d)=>(r+g+d)%dates.length)));
 const text=fixture.map(r=>r.map(g=>g.map((f,d)=>{const t=dates[f];return d===0?t:t.slice(8,10)+"/"+t.slice(5,7)+"/"+t.slice(0,4)+" "+t.slice(11)})));
 const rows={Fixture:fixture,Civil:fixture.map(r=>r.map(g=>g.map(f=>civil[f]))),End:text.map(r=>r.map(g=>g.map(t=>t.length))),Text:text};
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),req=(ok,msg)=>{if(!ok)throw Error(msg)};
 for(const [k,v] of Object.entries(rows))req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);
 const count=roles*phases*formats;
 const c={Creates:roles-1,Joins:roles-1,Locales:roles*phases,Parses:count,Formats:count,FieldChecks:count*fields,EndChecks:count,FormatChecks:count,InputChecks:count,GuardChecks:count,PreservationChecks:roles*phases*2,Frees:roles*phases,Waits:roles*phases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_calendar_text_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostCalendarTextExecuted===false,"host scope");
 for(const k of ["hostCalendarTextVerified","ownedTimeLocalesVerified","civilFieldsVerified","unconsumedDelimiterVerified","exactFormatVerified","ownedInputsPreserved","priorOutputPreserved","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidCalendarTextExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidDateTested","shortBufferTested","nonCLocaleTested","globalLocaleMutationUsed","timezoneMutationUsed","epochConversionUsed","currentClockRead","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed calendar text archive");
 req(r.aggregate.run===String(r.run)&&r.aggregate.sourceRevision===r.sourceRevision,"source and run");
 model(r.aggregate,r.selfTest);
}
verify(record);
const bytes=read("./host_calendar_text/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-calendar-text.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===313,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,parses:record.aggregate.parses,formats:record.aggregate.formats,fieldChecks:record.aggregate.fieldChecks,hostCalendarTextVerified:true,androidCalendarTextExecuted:false}));
