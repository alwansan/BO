import { readFileSync } from "node:fs";

function requireEvidence(condition, message){if(!condition)throw Error(message)}

function verifyEvidence(records){
  const expected=[
    [46345708913,141607380712,"bd5d75bb07794f0f939770619dc8e7103d0e2f83"],
    [46347608932,141613490009,"c0d37d1952ed66d7e5d2baaacd7c78d4554f58ee"],
    [46349480266,141619443654,"dcea2df0509f236d3e45aa4c5f2f6b2f0cd95f35"],
    [46351688184,141626453717,"2e6da4edb975f885f9f46258ff6af2b094311127"],
    [46353825327,141633163566,"718af6c0ccae2d9fdaae22002e77ed28f8fd730d"],
    [46356071421,141640339544,"7c1abd71972800389291f4778f952ae3eb25897e"]
  ];
  requireEvidence(records.length===expected.length,"record count");
  const byRun=new Map();
  for(const [run,job,sha] of expected){
    const matches=records.filter(r=>r.run===run);
    requireEvidence(matches.length===1,"missing or duplicate run "+run);
    const r=matches[0],a=r.aggregate;
    requireEvidence(r.job===job&&r.sourceRevision===sha,"provenance mismatch "+run);
    requireEvidence(a.schema===1&&a.gameApkBuilt===false&&a.privateAssetsUsed===false&&a.sharedGameplayVerified===false,"scope mismatch "+run);
    byRun.set(run,r);
  }
  const a=id=>byRun.get(id).aggregate;
  requireEvidence(a(46345708913).success===false&&a(46345708913).failureStage==="host_screenshot","first partial run not preserved");
  requireEvidence(a(46347608932).success===false&&a(46347608932).roles.host.timing.deviceShellProgressDuringLongObserverGap===true&&a(46347608932).roles.guest.timing.deviceShellProgressDuringLongObserverGap===false,"uncovered guest interval lost");
  for(const id of [46349480266,46351688184,46353825327]){
    const p=a(id);
    requireEvidence(p.success===true&&p.hostKvmApiVersion===12&&p.emulatorAccelerationUsable===true&&p.twoDistinctOnlineSerials===true&&p.distinctScreenshotDigests===true&&p.readyCommitProven===false&&p.gameApkInstalled===false,"stock pair baseline "+id);
    requireEvidence(p.roles.host.serial!==p.roles.guest.serial,"duplicate serials "+id);
    requireEvidence(p.roles.host.screenshotMetrics.sha256!==p.roles.guest.screenshotMetrics.sha256,"duplicate screenshot digest "+id);
    for(const role of ["host","guest"]){
      const r=p.roles[role],s=r.screenshotMetrics,t=r.timing,g=r.graphics;
      requireEvidence(r.abi.primaryAbi==="x86_64"&&r.abi.kernelMachine==="x86_64"&&r.abi.nativeArmVerified===false,"guest ABI "+id+" "+role);
      requireEvidence(g.glesReported===true&&g.vulkanEnumeration==="physical_devices_enumerated","graphics enumeration "+id+" "+role);
      requireEvidence(s.width===720&&s.height===1280&&s.sampledPixels===1056&&s.nonuniform===true&&s.stockSettingsForeground===true&&/^[0-9a-f]{64}$/.test(s.sha256)&&r.foregroundDiagnostic.afterCapture.settingsConfirmed===true,"screen evidence "+id+" "+role);
      requireEvidence(t.engineSignalAvailable===false&&t.engineContinuityProven===false&&t.deliberateObserverPause===true&&t.deviceShellProgressDuringLongObserverGap===true&&t.gaps.some(x=>x.hostObservationGapMs>1000&&x.deviceShellHeartbeatCovered===true),"timing evidence "+id+" "+role);
    }
  }
  function draw(v,role){
    requireEvidence(v.role===role&&v.verified===true&&v.drawReadbackVerified===true&&v.stage==="pixel_oracle_pass"&&v.exitCode===0&&v.vkResult===0&&v.width===32&&v.height===32&&v.trianglePixels===288&&v.clearPixels===736&&v.otherPixels===0&&v.centerMatches===true&&v.cornersClear===true,"Vulkan oracle "+role);
  }
  for(const id of [46351688184,46353825327]){
    const p=a(id);
    requireEvidence(p.bothVulkanDrawsVerified===true,"pair Vulkan "+id);
    for(const role of ["host","guest"])draw(p.roles[role].vulkanDraw,role);
  }
  const translated=a(46353825327);
  requireEvidence(translated.bothX86CpuOraclesVerified===true&&translated.bothArm64CpuViaTranslationVerified===true&&translated.bothArm64VulkanViaTranslationVerified===true&&translated.nativeArmExecutionVerified===false,"translation boundary");
  requireEvidence(byRun.get(46353825327).elfMachineChecks.length===4,"missing ELF checks");
  for(const role of ["host","guest"]){
    const r=translated.roles[role],sum=role==="host"?4142101520:2425424578;
    requireEvidence(r.abi.nativeBridge==="libndk_translation.so"&&r.x86Cpu.elfMachine===62&&r.arm64Cpu.elfMachine===183&&r.x86Cpu.verified===true&&r.arm64Cpu.verified===true&&r.x86Cpu.checksum===sum&&r.arm64Cpu.checksum===sum&&r.arm64CpuExecutionViaTranslationVerified===true&&r.arm64VulkanViaTranslationVerified===true,"translated CPU "+role);
    draw(r.arm64Vulkan,role);
  }
  const n=a(46356071421);
  requireEvidence(n.probeCompleted===true&&n.hostMachine==="aarch64"&&n.runnerArch==="ARM64"&&n.nativeLinuxArmCpu.verified===true&&n.nativeLinuxArmCpu.elfMachine===183&&n.nativeLinuxArmCpu.oracles.host.checksum===4142101520&&n.nativeLinuxArmCpu.oracles.guest.checksum===2425424578,"native Linux ARM oracle");
  requireEvidence(n.kvm.outcome==="missing_kvm_device"&&n.kvm.errno===2&&n.kvm.emptyVmCreated===false&&n.emulator.installed===false&&n.androidGuest.outcome==="blocked_by_kvm"&&n.androidGuest.attempted===false&&n.androidGuest.nativeArmAndroidBootVerified===false&&n.androidGuest.nativeArmAndroidUserspaceVerified===false&&n.androidGuest.vulkanDrawVerified===false,"native Android boundary");
  return {archivedRecordsChecked:records.length,stockPairRun:46353825327,stockPairVerified:true,translatedArm64CpuAndVulkanVerified:true,nativeLinuxArmCpuVerified:true,nativeAndroidArm64Verified:false,nativeAndroidBlocker:"missing_kvm_device",actualBlackEngineVerified:false,sharedGameplayVerified:false};
}

const ids=[46345708913,46347608932,46349480266,46351688184,46353825327,46356071421];
const records=ids.map(id=>JSON.parse(readFileSync(new URL("./evidence/"+id+".json",import.meta.url),"utf8")));
const result=verifyEvidence(records);
let negatives=0;
for(const mutate of [
 r=>r.pop(),
 r=>r[0].sourceRevision="wrong",
 r=>r[1].aggregate.roles.guest.timing.deviceShellProgressDuringLongObserverGap=true,
 r=>r[2].aggregate.roles.host.timing.engineContinuityProven=true,
 r=>r[3].aggregate.roles.guest.vulkanDraw.otherPixels=1,
 r=>r[4].aggregate.nativeArmExecutionVerified=true,
 r=>r[5].aggregate.androidGuest.nativeArmAndroidBootVerified=true,
 r=>r[5].aggregate.sharedGameplayVerified=true
]){
 const copied=JSON.parse(JSON.stringify(records));mutate(copied);
 let rejected=false;try{verifyEvidence(copied)}catch{rejected=true}
 if(!rejected)throw Error("negative control unexpectedly passed");negatives++;
}
console.log(JSON.stringify({...result,negativeControlsRejected:negatives},null,2));
