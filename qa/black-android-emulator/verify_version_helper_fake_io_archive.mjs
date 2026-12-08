import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48106297187.json"));
const expected={
  "run": 48106297187,
  "job": 147618846821,
  "sourceRevision": "7d69a68fc027602dccd8aa428d0fa40e384d0f27",
  "workflowConclusion": "success",
  "priorArchiveVerification": {
    "run": 48104239476,
    "archiveOnly": true,
    "negativeControlsRejected": 143,
    "fixtureCount": 15,
    "retainedFailureDiagnostics": 6,
    "candidateAppliedToRuntime": false,
    "androidAcceptance": false
  },
  "aggregate": {
    "actualHelperImported": false,
    "androidAcceptance": false,
    "emulatorExecuted": false,
    "fixtureCount": 12,
    "fixtures": {
      "launcher_ldd_nonzero": {
        "completedLoaderChecksRetained": true,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "loaderChecks": {
            "launcher": {
              "available": true,
              "exitCode": 3,
              "missingLibraryCount": 1
            },
            "qemu": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 0
            }
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "runtime_glibc_version_mismatch",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 1
        },
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher",
          "fake_ldd_qemu"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "launcher_ldd_oserror": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "missing_runtime_library",
          "versionErrorMentionsLibpulse": true,
          "versionExitCode": 127
        },
        "error": "OSError",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "launcher_not_discoverable": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {},
        "error": "emulator_not_discoverable",
        "fakeCalls": [],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "matching_success": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "resolved"
            },
            "outcome": "synthetic_preflight"
          },
          "requiresBootBannerConfirmation": false,
          "runtimeBannerVersion": "37.3.10",
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "unclassified",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 0
        },
        "error": null,
        "fakeCalls": [
          "fake_preflight",
          "fake_version"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": [
          37,
          3,
          10
        ]
      },
      "missing_exact_libpulse": {
        "completedLoaderChecksRetained": true,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "loaderChecks": {
            "launcher": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 1
            },
            "qemu": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 2
            }
          },
          "runtimeBannerVersion": "37.3.10",
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "missing_runtime_library",
          "versionErrorMentionsLibpulse": true,
          "versionExitCode": 127
        },
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher",
          "fake_ldd_qemu"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "no_ldd_available": {
        "completedLoaderChecksRetained": true,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "loaderChecks": {
            "launcher": {
              "available": false
            },
            "qemu": {
              "available": false
            }
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "binary_architecture_or_format",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 1
        },
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeCalls": [
          "fake_preflight",
          "fake_version"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "no_qemu_file": {
        "completedLoaderChecksRetained": true,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "loaderChecks": {
            "launcher": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 0
            },
            "qemu": {
              "available": false
            }
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "runtime_permission_denied",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 1
        },
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "nonzero_banner_still_blocked": {
        "completedLoaderChecksRetained": true,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "loaderChecks": {
            "launcher": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 0
            },
            "qemu": {
              "available": true,
              "exitCode": 0,
              "missingLibraryCount": 0
            }
          },
          "runtimeBannerVersion": "37.3.10",
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "unclassified",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 1
        },
        "error": "emulator_version_command_failed_with_diagnostic",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher",
          "fake_ldd_qemu"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "package_banner_mismatch": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "requiresBootBannerConfirmation": false,
          "runtimeBannerVersion": "37.3.10",
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.9",
          "versionErrorCategory": "unclassified",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 0
        },
        "error": "emulator_banner_package_version_mismatch",
        "fakeCalls": [
          "fake_preflight",
          "fake_version"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "qemu_ldd_timeout": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "missing_runtime_library",
          "versionErrorMentionsLibpulse": true,
          "versionExitCode": 127
        },
        "error": "TimeoutExpired",
        "fakeCalls": [
          "fake_preflight",
          "fake_version",
          "fake_ldd_launcher",
          "fake_ldd_qemu"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "version_command_timeout": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10"
        },
        "error": "TimeoutExpired",
        "fakeCalls": [
          "fake_preflight",
          "fake_version"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      },
      "zero_without_banner": {
        "completedLoaderChecksRetained": false,
        "diagnostic": {
          "launcherElfMachine": 62,
          "libpulseCheck": {
            "after": null,
            "before": {
              "status": "missing"
            },
            "outcome": "synthetic_preflight"
          },
          "runtimeBannerVersion": null,
          "sdkLauncherSelected": true,
          "sdkPackageVersion": "37.3.10",
          "versionErrorCategory": "unclassified",
          "versionErrorMentionsLibpulse": false,
          "versionExitCode": 0
        },
        "error": "emulator_version_unrecognized",
        "fakeCalls": [
          "fake_preflight",
          "fake_version"
        ],
        "rawSyntheticMarkerRetained": false,
        "returnedVersion": null
      }
    },
    "historicalRootCauseVerified": false,
    "nestedLoaderFailureLostChecks": 2,
    "outcome": "BATCH212_PINNED_VERSION_HELPER_FAKE_IO_PASS",
    "permissionsChanged": false,
    "realCommandsExecuted": false,
    "realSdkAccessed": false
  },
  "sourceBlobs": {
    "fakeIo": "853d17d781095b38ae687bfc2826ccf151528c4e",
    "helper": "3b221730bf615dcdf74d642af1fa74456739804c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact fake IO observation");
 const a=r.aggregate,f=a.fixtures;
 req(a.outcome==="BATCH212_PINNED_VERSION_HELPER_FAKE_IO_PASS"&&a.fixtureCount===12&&Object.keys(f).length===12&&a.nestedLoaderFailureLostChecks===2,"synthetic count");
 for(const k of ["actualHelperImported","androidAcceptance","emulatorExecuted","historicalRootCauseVerified","permissionsChanged","realCommandsExecuted","realSdkAccessed"])req(a[k]===false,"scope "+k);
 req(Object.values(f).every(x=>x.rawSyntheticMarkerRetained===false),"no raw fake IO");
 for(const key of ["qemu_ldd_timeout","launcher_ldd_oserror"])req(f[key].diagnostic.versionExitCode===127&&!Object.hasOwn(f[key].diagnostic,"loaderChecks")&&f[key].completedLoaderChecksRetained===false,"nested failure retained no loader checks");
 req(!Object.hasOwn(f.version_command_timeout.diagnostic,"versionExitCode"),"unobserved exit code");
 req(f.nonzero_banner_still_blocked.error==="emulator_version_command_failed_with_diagnostic"&&f.nonzero_banner_still_blocked.returnedVersion===null,"no banner promotion");
 req(r.priorArchiveVerification.negativeControlsRejected===143,"prior archive only");
}
verify(record);
for(const [p,k] of [["verify_version_helper_fake_io.py","fakeIo"],["network/direct_wlan.py","helper"]]){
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
for(const key of ["qemu_ldd_timeout","launcher_ldd_oserror"]){
 const c=JSON.parse(JSON.stringify(record));c.aggregate.fixtures[key].diagnostic.loaderChecks={launcher:{available:true,exitCode:0,missingLibraryCount:0}};
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"fabricated nested checks "+key);negatives++;
}
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,fixtureCount:12,nestedLoaderFailureLostChecks:2,realCommandsExecuted:false,androidAcceptance:false}));
