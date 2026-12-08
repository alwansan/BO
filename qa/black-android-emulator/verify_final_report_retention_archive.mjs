import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48110513644.json"));
const expected={
  "run": 48110513644,
  "job": 147633931766,
  "sourceRevision": "414d841ec18ad9dfca9a21b75ee926c1af1a7a61",
  "workflowConclusion": "success",
  "priorArchiveVerification": {
    "run": 48108373853,
    "archiveOnly": true,
    "negativeControlsRejected": 152,
    "fixtureCount": 12,
    "nestedFailureDictionariesRetained": 9,
    "completedPartialChecksRetained": 5,
    "emptyIncompleteChecksRetained": 4,
    "runtimeCandidateApplied": false,
    "androidAcceptance": false
  },
  "aggregate": {
    "androidAcceptance": false,
    "fixtureCount": 9,
    "fixtures": {
      "dependency_rejection": {
        "candidateSerializedBytes": 736,
        "completedLoaderEntries": null,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": null,
        "oldSerializedBytes": 736,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "existing_admission": {
        "candidateSerializedBytes": 1093,
        "completedLoaderEntries": null,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": null,
        "oldSerializedBytes": 1093,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": true
      },
      "initial_completed_nonzero": {
        "candidateSerializedBytes": 907,
        "completedLoaderEntries": 2,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "initialVersionDiagnostic",
        "oldSerializedBytes": 215,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "initial_launcher_oserror": {
        "candidateSerializedBytes": 638,
        "completedLoaderEntries": 0,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "initialVersionDiagnostic",
        "oldSerializedBytes": 175,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "old_then_qemu_timeout": {
        "candidateSerializedBytes": 1264,
        "completedLoaderEntries": 1,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "runtimeDiagnostic",
        "oldSerializedBytes": 692,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "provisioned_admission": {
        "candidateSerializedBytes": 649,
        "completedLoaderEntries": null,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": null,
        "oldSerializedBytes": 649,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": true
      },
      "provisioned_completed_nonzero": {
        "candidateSerializedBytes": 934,
        "completedLoaderEntries": 2,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "runtimeDiagnostic",
        "oldSerializedBytes": 249,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "provisioned_qemu_timeout": {
        "candidateSerializedBytes": 788,
        "completedLoaderEntries": 1,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "runtimeDiagnostic",
        "oldSerializedBytes": 216,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      },
      "version_timeout": {
        "candidateSerializedBytes": 489,
        "completedLoaderEntries": null,
        "jsonRoundTripExact": true,
        "newSerializedDiagnosticKey": "runtimeDiagnostic",
        "oldSerializedBytes": 216,
        "sameControlTrace": true,
        "sameNonDiagnosticReport": true,
        "sameOutcome": true,
        "stdoutMatchesWrittenJson": true,
        "syntheticAdmissionReached": false
      }
    },
    "historicalRootCauseVerified": false,
    "newSerializedDiagnosticReports": 6,
    "outcome": "BATCH212_FINAL_REPORT_RETENTION_FAKE_SINK_PASS",
    "permissionsChanged": false,
    "realCommandsExecuted": false,
    "realReportFileWritten": false,
    "runtimeCandidateApplied": false,
    "syntheticAdmissionCount": 2
  },
  "sourceBlobs": {
    "finalSink": "68bfdd90fbe75340ebec038ec62b70ca414496cf",
    "composed": "d0a2f98dba4d981d133662ac483356fd01ad6226",
    "caller": "03ede8a22b1d66ddc7490fceb91ee06469bedc01",
    "helper": "3b221730bf615dcdf74d642af1fa74456739804c",
    "fakeIo": "853d17d781095b38ae687bfc2826ccf151528c4e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact final report fake sink observation");
 const a=r.aggregate,f=Object.values(a.fixtures);
 req(a.outcome==="BATCH212_FINAL_REPORT_RETENTION_FAKE_SINK_PASS"&&a.fixtureCount===9&&f.length===9,"fixture count");
 for(const k of ["androidAcceptance","historicalRootCauseVerified","permissionsChanged","realCommandsExecuted","realReportFileWritten","runtimeCandidateApplied"])req(a[k]===false,"scope "+k);
 req(f.every(x=>x.sameControlTrace&&x.sameNonDiagnosticReport&&x.sameOutcome&&x.stdoutMatchesWrittenJson&&x.jsonRoundTripExact),"unchanged report behavior");
 req(a.newSerializedDiagnosticReports===6&&f.filter(x=>x.newSerializedDiagnosticKey!==null).length===6&&f.filter(x=>x.newSerializedDiagnosticKey!==null).every(x=>x.candidateSerializedBytes>x.oldSerializedBytes&&!x.syntheticAdmissionReached),"six preserved failures");
 req(a.syntheticAdmissionCount===2&&f.filter(x=>x.syntheticAdmissionReached).length===2,"synthetic sentinel only");
 req(r.priorArchiveVerification.negativeControlsRejected===152,"prior archive only");
}
verify(record);
for(const [p,k] of [["verify_final_report_retention_fake_sink.py","finalSink"],["verify_composed_loader_retention.py","composed"],["x86_app_mix_selector_draw/arm_texture_layers_probe.py","caller"],["network/direct_wlan.py","helper"],["verify_version_helper_fake_io.py","fakeIo"]]){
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
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,fixtureCount:9,newSerializedDiagnosticReports:6,syntheticAdmissionCount:2,runtimeCandidateApplied:false,androidAcceptance:false}));
