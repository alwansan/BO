import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48108373853.json"));
const expected={
  "run": 48108373853,
  "job": 147626259185,
  "sourceRevision": "6d7ff2ff59ee62b86b4c855ac421d4ebf6eb737d",
  "workflowConclusion": "success",
  "priorArchiveVerification": {
    "run": 48106297187,
    "archiveOnly": true,
    "negativeControlsRejected": 239,
    "fixtureCount": 12,
    "nestedLoaderFailureLostChecks": 2,
    "realCommandsExecuted": false,
    "androidAcceptance": false
  },
  "aggregate": {
    "actualHelperImported": false,
    "androidAcceptance": false,
    "completedPartialChecksRetained": 5,
    "emptyIncompleteChecksRetained": 4,
    "emulatorExecuted": false,
    "fixtureCount": 12,
    "fixtures": {
      "completed_nonzero_queries": {
        "completedCheckCount": null,
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": null,
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "existing_success": {
        "completedCheckCount": null,
        "error": null,
        "fakeProvisionCalls": 0,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": null,
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "initial_launcher_oserror": {
        "completedCheckCount": 0,
        "error": "OSError",
        "fakeProvisionCalls": 0,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {},
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "initial_launcher_timeout": {
        "completedCheckCount": 0,
        "error": "TimeoutExpired",
        "fakeProvisionCalls": 0,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {},
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "initial_qemu_oserror": {
        "completedCheckCount": 1,
        "error": "OSError",
        "fakeProvisionCalls": 0,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {
          "launcher": {
            "available": true,
            "exitCode": 0,
            "missingLibraryCount": 1
          }
        },
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "initial_qemu_timeout": {
        "completedCheckCount": 1,
        "error": "TimeoutExpired",
        "fakeProvisionCalls": 0,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {
          "launcher": {
            "available": true,
            "exitCode": 0,
            "missingLibraryCount": 1
          }
        },
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "old_then_qemu_timeout": {
        "completedCheckCount": 1,
        "error": "TimeoutExpired",
        "fakeProvisionCalls": 1,
        "helperCalls": 2,
        "newlyAttachedLoaderChecks": {
          "launcher": {
            "available": true,
            "exitCode": 0,
            "missingLibraryCount": 1
          }
        },
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "provisioned_launcher_oserror": {
        "completedCheckCount": 0,
        "error": "OSError",
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {},
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "provisioned_launcher_timeout": {
        "completedCheckCount": 0,
        "error": "TimeoutExpired",
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {},
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "provisioned_qemu_oserror": {
        "completedCheckCount": 1,
        "error": "OSError",
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {
          "launcher": {
            "available": true,
            "exitCode": 0,
            "missingLibraryCount": 1
          }
        },
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "provisioned_qemu_timeout": {
        "completedCheckCount": 1,
        "error": "TimeoutExpired",
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": {
          "launcher": {
            "available": true,
            "exitCode": 0,
            "missingLibraryCount": 1
          }
        },
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      },
      "provisioned_success": {
        "completedCheckCount": null,
        "error": null,
        "fakeProvisionCalls": 1,
        "helperCalls": 1,
        "newlyAttachedLoaderChecks": null,
        "sameControlTrace": true,
        "sameErrorAndStage": true,
        "sameNonDiagnosticReport": true,
        "sameRepairState": true
      }
    },
    "historicalRootCauseVerified": false,
    "nestedFailureDictionariesRetained": 9,
    "outcome": "BATCH212_COMPOSED_RETENTION_LOADER_PARITY_SYNTHETIC_PASS",
    "permissionsChanged": false,
    "pinnedSourcesChanged": false,
    "realCommandsExecuted": false,
    "runtimeCandidateApplied": false,
    "sdkInstallExecuted": false
  },
  "sourceBlobs": {
    "composed": "d0a2f98dba4d981d133662ac483356fd01ad6226",
    "caller": "03ede8a22b1d66ddc7490fceb91ee06469bedc01",
    "helper": "3b221730bf615dcdf74d642af1fa74456739804c",
    "fakeIo": "853d17d781095b38ae687bfc2826ccf151528c4e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact composed retention observation");
 const a=r.aggregate,f=Object.values(a.fixtures);
 req(a.outcome==="BATCH212_COMPOSED_RETENTION_LOADER_PARITY_SYNTHETIC_PASS"&&a.fixtureCount===12&&f.length===12,"fixture count");
 for(const k of ["actualHelperImported","androidAcceptance","emulatorExecuted","historicalRootCauseVerified","permissionsChanged","pinnedSourcesChanged","realCommandsExecuted","runtimeCandidateApplied","sdkInstallExecuted"])req(a[k]===false,"scope "+k);
 req(f.every(x=>x.sameControlTrace&&x.sameErrorAndStage&&x.sameNonDiagnosticReport&&x.sameRepairState&&x.fakeProvisionCalls<=1),"unchanged control behavior");
 req(a.nestedFailureDictionariesRetained===9&&a.completedPartialChecksRetained===5&&a.emptyIncompleteChecksRetained===4,"retained counts");
 req(f.filter(x=>x.newlyAttachedLoaderChecks!==null).length===9,"nine failure dictionaries");
 req(f.filter(x=>x.completedCheckCount===1).every(x=>x.newlyAttachedLoaderChecks.launcher.available===true&&x.newlyAttachedLoaderChecks.launcher.exitCode===0&&x.newlyAttachedLoaderChecks.launcher.missingLibraryCount===1&&!Object.hasOwn(x.newlyAttachedLoaderChecks,"qemu")),"completed launcher only");
 req(f.filter(x=>x.completedCheckCount===0).length===4&&f.filter(x=>x.completedCheckCount===0).every(x=>Object.keys(x.newlyAttachedLoaderChecks).length===0),"empty is incomplete");
 req(r.priorArchiveVerification.negativeControlsRejected===239,"prior archive only");
}
verify(record);
for(const [p,k] of [["verify_composed_loader_retention.py","composed"],["x86_app_mix_selector_draw/arm_texture_layers_probe.py","caller"],["network/direct_wlan.py","helper"],["verify_version_helper_fake_io.py","fakeIo"]]){
 const b=read("./"+p);req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs[k],"pinned "+k);
}
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
for(const [key,f] of Object.entries(record.aggregate.fixtures)){
 if(f.newlyAttachedLoaderChecks===null)continue;
 const c=JSON.parse(JSON.stringify(record));
 c.aggregate.fixtures[key].newlyAttachedLoaderChecks.qemu={available:true,exitCode:0,missingLibraryCount:0};
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"fabricated QEMU result "+key);negatives++;
}
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,fixtureCount:12,nestedFailureDictionariesRetained:9,completedPartialChecksRetained:5,emptyIncompleteChecksRetained:4,runtimeCandidateApplied:false,androidAcceptance:false}));
