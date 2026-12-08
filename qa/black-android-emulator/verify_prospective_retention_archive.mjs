import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48104239476.json"));
const expected={
  "run": 48104239476,
  "job": 147611502859,
  "sourceRevision": "a21d424cd80ce6eb8b834879b63f334e60af7ace",
  "workflowConclusion": "success",
  "priorArchiveVerification": {
    "run": 48102233474,
    "archiveOnly": true,
    "negativeControlsRejected": 66,
    "totalComparedBytes": 183,
    "hostCrossProcessVerified": true,
    "androidIpcExecuted": false
  },
  "aggregate": {
    "androidAcceptance": false,
    "candidateAppliedToRuntime": false,
    "emulatorExecuted": false,
    "fixtureCount": 15,
    "fixtures": {
      "absentProvisionFailure": {
        "failureReason": "emulator_provision_failed",
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 0
      },
      "existingSuccess": {
        "failureReason": null,
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 0,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "initialLoaderFailure": {
        "failureReason": "emulator_version_command_failed_with_diagnostic",
        "newlyRetainedDiagnostic": "initialVersionDiagnostic",
        "provisionCalls": 0,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "initialNoMutationFailure": {
        "failureReason": "emulator_not_discoverable",
        "newlyRetainedDiagnostic": "initialVersionDiagnostic",
        "provisionCalls": 0,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "initialOsFailure": {
        "failureReason": "synthetic_os_error",
        "newlyRetainedDiagnostic": "initialVersionDiagnostic",
        "provisionCalls": 0,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "initialPartialFailure": {
        "failureReason": "emulator_not_from_selected_sdk",
        "newlyRetainedDiagnostic": "initialVersionDiagnostic",
        "provisionCalls": 0,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "newSuccess": {
        "failureReason": null,
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "oldProvisionFailure": {
        "failureReason": "emulator_provision_failed",
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "oldThenLoaderFailure": {
        "failureReason": "emulator_version_command_failed_with_diagnostic",
        "newlyRetainedDiagnostic": "runtimeDiagnostic",
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 2
      },
      "oldThenSuccess": {
        "failureReason": null,
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 2
      },
      "provisionedLoaderFailure": {
        "failureReason": "emulator_version_command_failed_with_diagnostic",
        "newlyRetainedDiagnostic": "runtimeDiagnostic",
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "syntheticNonzeroExitGate": {
        "failureReason": "runtime_version_gate",
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "tooOldAfterProvision": {
        "failureReason": "runtime_version_gate",
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "unresolvedDependencyGate": {
        "failureReason": "libpulse_dependency_not_verified",
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      },
      "verifiedRepairGate": {
        "failureReason": null,
        "newlyRetainedDiagnostic": null,
        "provisionCalls": 1,
        "sameControlTrace": true,
        "sameFailureStage": true,
        "sameGateOutcome": true,
        "sameRepairState": true,
        "versionCalls": 1
      }
    },
    "historicalRootCauseVerified": false,
    "originalSourceChanged": false,
    "outcome": "BATCH212_PROSPECTIVE_RETENTION_GATE_PARITY_SYNTHETIC_PASS",
    "permissionsChanged": false,
    "retainedFailureDiagnostics": 6,
    "sdkInstallExecuted": false
  },
  "sourceBlobs": {
    "candidate": "8f816579cd4bcd777341e3f4a85a78a39c705d70",
    "caller": "03ede8a22b1d66ddc7490fceb91ee06469bedc01",
    "helper": "3b221730bf615dcdf74d642af1fa74456739804c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact retained fixture report");
 const a=r.aggregate;
 req(a.outcome==="BATCH212_PROSPECTIVE_RETENTION_GATE_PARITY_SYNTHETIC_PASS"&&a.fixtureCount===15&&Object.keys(a.fixtures).length===15&&a.retainedFailureDiagnostics===6,"synthetic retention count");
 for(const k of ["androidAcceptance","candidateAppliedToRuntime","emulatorExecuted","historicalRootCauseVerified","originalSourceChanged","permissionsChanged","sdkInstallExecuted"])req(a[k]===false,"scope "+k);
 req(Object.values(a.fixtures).every(f=>f.sameControlTrace&&f.sameFailureStage&&f.sameGateOutcome&&f.sameRepairState&&f.provisionCalls<=1),"fixture parity");
 req(Object.values(a.fixtures).filter(f=>f.newlyRetainedDiagnostic!==null).length===6,"six retained synthetic failures");
 req(r.priorArchiveVerification.negativeControlsRejected===66&&r.priorArchiveVerification.androidIpcExecuted===false,"prior archive only");
}
verify(record);
for(const [p,k] of [["verify_prospective_runtime_retention.py","candidate"],["x86_app_mix_selector_draw/arm_texture_layers_probe.py","caller"],["network/direct_wlan.py","helper"]]){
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
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,fixtureCount:15,retainedFailureDiagnostics:6,candidateAppliedToRuntime:false,androidAcceptance:false}));
