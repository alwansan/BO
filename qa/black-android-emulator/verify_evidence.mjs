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
// Batch 10b: check archived consistency, not fresh execution or cryptographic provenance.
function verifyArchivedWlan(record) {
  const require=(condition,message)=>{if(!condition)throw Error("WLAN: "+message)};
  const sha="e7ae5ba3a4fb135fbecccb2117c6a91893e2f6e2";
  const a=record.aggregate, m=a.orderMatrix, phases=m.phases, legacy=a.legacy;
  require(record.run===46672207660&&record.job===142730193997&&record.sourceRevision===sha&&
    a.schema===1&&a.evidenceKind==="owned_same_runner_udp_wlan0"&&a.run==="46672207660"&&a.sourceRevision===sha,"archive identifiers");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified"].every(k=>a[k]===false),"scope");
  const v=a.provisionedVersionDiagnostic, lp=v.libpulseCheck;
  require(a.emulatorVersion==="37.3.10"&&a.versionAtLeast36_5===true&&a.runtimeVersionCommandSucceeded===true&&a.accelerationUsable===true&&
    v.runtimeBannerVersion===a.emulatorVersion&&v.versionExitCode===0&&a.libpulseRepair.attempted===true&&a.libpulseRepair.installAttempted===true&&a.libpulseRepair.verified===true&&
    lp.before.status==="missing"&&lp.after.status==="resolved"&&lp.aptUpdateExitCode===0&&lp.aptInstallExitCode===0,"runtime and bounded repair");
  const slots=["a","b"], directions=["aToB","bToA"];
  const strictRoute=r=>r?.exitCode===0&&r.destinationMatches===true&&r.sourceMatches===true&&
    r.interface==="wlan0"&&r.gatewayPresent===false&&r.direct===true&&r.outcome==="direct_wlan";
  const pairRoutes=r=>slots.every(k=>strictRoute(r?.[k]));
  require(m.fixedDeviceSlots===true&&m.sameBootPolicy===true&&m.roleProjectionOnly===true&&
    m.completedBothOrders===true&&m.maxSharedPacketPhases===1&&phases.length===2,"order matrix");
  function boot(p,order,mode){
    require(p.mode===mode&&p.launchOrder.join(",")===order&&p.bootReadyOrder.join(",")===order&&
      p.bootedBoth===true&&p.bootRuntimeVersionConfirmed===true&&p.logicalRolesAssignedBeforeSnapshots===false&&
      slots.every(k=>p.devices[k].abi==="x86_64"&&p.devices[k].kernel==="x86_64"&&p.bootRuntimeVersions[k]===a.emulatorVersion),"boot and role boundary");
    require(p.noPortMappingsBefore===true&&p.noPortMappingsAfter===true,"forwarding boundary");
  }
  boot(phases[0],"a,b","shared");boot(phases[1],"b,a","shared");boot(legacy,"a,b","legacy");
  require([phases[1],legacy].every(p=>JSON.stringify(p.deviceSlots)===JSON.stringify(phases[0].deviceSlots)),"fixed slot identity");
  function observations(p){
    const o=p.readinessObservation, s=o.samples;
    const snapshots=[p.preRoleSnapshots.initial,p.preRoleSnapshots.settled,...p.preRoleSnapshots.additional];
    require(o.policy==="two_consecutive_complete_stable_route_and_wifi_observations"&&o.sampleIntervalSeconds===6&&
      o.windowStartBudgetSeconds===60&&o.maxAdditionalSamples===5&&s.length===snapshots.length&&s.length>=2&&s.length<=7,"bounded observation shape");
    for(let i=0;i<s.length;i++){
      const item=s[i],snap=snapshots[i],prev=s[i-1];
      require(item.label===(i===0?"initial":i===1?"settled":"additional_"+(i-1))&&Number.isSafeInteger(item.elapsedMs)&&
        item.elapsedMs>=0&&(!prev||item.elapsedMs>prev.elapsedMs),"observation order");
      const complete=snap.bothOwnedWlanAddressesPresent===true&&snap.distinctOwnedWlanAddresses===true&&
        snap.addressesUnchangedWithinSnapshot===true&&snap.bothDirectWlanRoutes===true&&pairRoutes(snap.routeDiagnostics)&&
        slots.every(k=>snap.devices[k].ownedWlanAddressPresent===true&&snap.devices[k].wifiConnection==="enabled_connected");
      require(item.completeReadiness===complete,"snapshot completeness");
      require(i===0?item.sameAddressesAsPrevious===null:typeof item.sameAddressesAsPrevious==="boolean","address equality evidence");
      const stable=i>0&&prev.completeReadiness===true&&item.completeReadiness===true&&item.sameAddressesAsPrevious===true;
      require(item.stableCompletePair===stable,"stable observation");
      require(!stable||i===s.length-1,"no samples after stable pair");
    }
    const stable=s.at(-1).stableCompletePair;
    require(o.stableCompletePairVerified===stable&&p.addressStability===stable,"readiness summary");
    return {samples:s,snapshots,stable};
  }
  const first=observations(phases[0]),second=observations(phases[1]),control=observations(legacy);
  require(first.stable&&second.stable&&phases.every(p=>p.bothOwnedWlanAddressesPresent===true&&
    p.distinctOwnedWlanAddresses===true&&p.bothDirectWlanRoutes===true&&pairRoutes(p.routeDiagnostics)),"two stable shared orders");
  require(m.sharedPacketPhasesAttempted===1&&phases[0].directPacketsAttempted===true&&phases[0].bothDirectionsPassed===true&&
    phases[1].directPacketsAttempted===false&&phases[1].bothDirectionsPassed===false&&phases[1].directions===undefined&&phases[1].packetAdmissionRoutes===undefined,"one packet phase");
  require(Object.keys(phases[0].directions).length===2&&Object.keys(phases[0].packetAdmissionRoutes).length===2,"direction set");
  for(const k of directions){
    const d=phases[0].directions[k];
    require(pairRoutes(phases[0].packetAdmissionRoutes[k]),"packet admission route");
    require(d.passed===true&&d.zeroPeerPacketsObserved===false&&["client","server"].every(side=>{
      const x=d[side];return x.sent===4&&x.validReceived===4&&x.invalidReceived===0&&x.sequenceMask===15&&x.ioErrors===0;
    }),"packet counts");
  }
  require(legacy.directPacketsAttempted===false&&legacy.bothDirectionsPassed===false&&legacy.directions===undefined&&
    legacy.packetAdmissionRoutes===undefined&&!control.stable&&control.samples.length===7&&
    control.snapshots.every(s=>s.distinctOwnedWlanAddresses===false)&&legacy.distinctOwnedWlanAddresses===false&&
    legacy.bothOwnedWlanAddressesPresent===true&&legacy.bothDirectWlanRoutes===false&&legacy.outcome==="wlan_addresses_not_distinct_or_missing","legacy address control only");
  require(JSON.stringify(a.shared)===JSON.stringify(phases[0]),"shared summary mismatch");
  require(a.probeCompleted===true&&a.directWlanUdpVerified===true&&a.legacyControlVerified===true&&
    a.outcome==="direct_udp_and_legacy_control_verified","archived outcome");
  return {run:record.run,job:record.job,sourceRevision:sha,archivedConsistencyVerified:true,
    sharedOrdersStable:2,packetBearingSharedPhases:1,requestPackets:8,ackPackets:8,
    stableObservationElapsedMs:[first.samples.at(-1).elapsedMs,second.samples.at(-1).elapsedMs],
    legacyAddressControlVerified:true,legacyDatagramsMeasured:false,freshEmulatorExecution:false,sharedGameplayVerified:false};
}

function checkWlanNegatives(record) {
  const cases=[
    ["archive identifiers",r=>r.sourceRevision="wrong"],
    ["scope",r=>r.aggregate.sharedGameplayVerified=true],
    ["runtime and bounded repair",r=>r.aggregate.libpulseRepair.verified=false],
    ["boot and role boundary",r=>r.aggregate.orderMatrix.phases[1].bootReadyOrder.reverse()],
    ["forwarding boundary",r=>r.aggregate.orderMatrix.phases[0].noPortMappingsAfter=false],
    ["snapshot completeness",r=>r.aggregate.orderMatrix.phases[1].preRoleSnapshots.additional.at(-1).devices.a.wifiConnection="enabled_disconnected"],
    ["observation order",r=>r.aggregate.orderMatrix.phases[0].readinessObservation.samples.at(-1).elapsedMs=0],
    ["stable observation",r=>r.aggregate.orderMatrix.phases[1].readinessObservation.samples.at(-1).sameAddressesAsPrevious=false],
    ["one packet phase",r=>r.aggregate.orderMatrix.phases[1].directPacketsAttempted=true],
    ["packet counts",r=>r.aggregate.orderMatrix.phases[0].directions.aToB.client.validReceived=3],
    ["packet admission route",r=>r.aggregate.orderMatrix.phases[0].packetAdmissionRoutes.bToA.b.gatewayPresent=true],
    ["legacy address control only",r=>r.aggregate.legacy.directPacketsAttempted=true],
    ["shared summary mismatch",r=>r.aggregate.shared.bothDirectionsPassed=false],
    ["archived outcome",r=>r.aggregate.legacyControlVerified=false]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(record));mutate(copy);
    let error;try{verifyArchivedWlan(copy)}catch(e){error=e}
    if(error?.message!=="WLAN: "+reason)throw Error("WLAN negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const wlanRecord=JSON.parse(readFileSync(new URL("./evidence/46672207660.json",import.meta.url),"utf8"));
const wlan=verifyArchivedWlan(wlanRecord);
const wlanNegatives=checkWlanNegatives(wlanRecord);
console.log(JSON.stringify({...result,negativeControlsRejected:negatives,directWlanArchive:{...wlan,negativeControlsRejected:wlanNegatives}},null,2));
