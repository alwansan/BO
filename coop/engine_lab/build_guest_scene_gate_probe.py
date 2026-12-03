# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Rebuild one authored lab unit in a fresh private directory, never production."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from guest_scene_gate_instrument import instrument
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from prepare_room_network import observe_skip_video

BOOTSTRAP_ANCHOR = "    const auto ready = firstMembership.load();"
BOOTSTRAP_DIAGNOSTIC = """
    bool diagnosticBootstrapRunning=false;
    bool diagnosticStartupEligible=false;
    {
        static unsigned lastBootstrap=~0u,bootstrapReports=0;
        unsigned mask=unsigned(ready!=0)|(unsigned(controlsAvailable.load()!=0)<<1);
        if(mem::IsCommitted(layout::kWorld)){
            const uint32_t world=kernel::R32(layout::kWorld);
            if(world&&world<=0xFFFFA517u&&mem::IsCommitted(world+0x5AE0u)&&
               mem::IsCommitted(world+0x5AE7u)){
                mask|=4u;
                if(kernel::R32(world+0x5AE0u)==0x1Cu&&
                   kernel::R32(world+0x5AE4u)==0x1Du){
                    mask|=8u;diagnosticBootstrapRunning=true;
                }
            }
        }
        if(!diagnosticBootstrapRunning&&mem::IsCommitted(layout::kUi)){
            const uint32_t ui=kernel::R32(layout::kUi);
            const uint32_t extent=layout::kUiReady+4u;
            if(blackcoop::OriginalUiSpan(ui,extent)&&
               blackcoop::OriginalUiSpan(ui+layout::kPageName,32u)){
                const auto page=blackcoop::OriginalUiPage(
                    static_cast<const char*>(kernel::HostPtr(ui+layout::kPageName)));
                const bool known=page==blackcoop::OriginalFirstStageMenuPage::TitleInitial||
                    page==blackcoop::OriginalFirstStageMenuPage::TitleProgress||
                    page==blackcoop::OriginalFirstStageMenuPage::Difficulty;
                diagnosticStartupEligible=known&&
                    kernel::R32(ui+layout::kPageReady)==layout::kPageRunning&&
                    kernel::R32(ui+layout::kPageAsked)!=1u&&
                    kernel::R32(ui+layout::kPageLeaving)==0u;
                static unsigned lastUi=~0u,uiReports=0;
                const unsigned uiCode=unsigned(page)|(unsigned(diagnosticStartupEligible)<<4);
                if(uiCode!=lastUi&&uiReports<16u){
                    lastUi=uiCode;++uiReports;
                    std::printf("BO_GUEST_STARTUP_UI category=%u ready=%u\\n",
                                unsigned(page),unsigned(diagnosticStartupEligible));
                    std::fflush(stdout);
                }
            }
        }
        if(mask!=lastBootstrap&&bootstrapReports<16u){
            lastBootstrap=mask;++bootstrapReports;
            std::printf("BO_GUEST_BOOTSTRAP mask=%u\\n",mask);
            std::fflush(stdout);
        }
    }
"""

def adapter_definitions(enabled):
    return ["-DBO_COOP_ENABLE_GUEST_PART_APPLY=1"] if enabled else []


def require_update_binding(nm, objects, expected):
    names = {"sub_0020F6A0", "__imp__sub_0020F6A0"}
    found = {name: [] for name in names}
    listing = subprocess.run([nm, "--defined-only", "--extern-only", *map(str, objects)],
                             check=True, capture_output=True, text=True).stdout
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[2] in found:
            found[fields[2]].append(fields[1])
    if found != expected:
        raise RuntimeError("Original update override/import binding differs from the reviewed ABI")


def run(args):
    if args.output.exists():
        raise ValueError("Fresh private output required")
    objects = sorted(args.base.joinpath("host-pic").glob("*.o"))
    objects = [p for p in objects if p.name != "043-null_audio.o"]
    generated = sorted(args.base.joinpath("gen").glob("*.o"))
    if len(objects) != 50 or len(generated) != 65:
        raise ValueError("Reviewed authored lab object layout required")
    replacements = {
        "019-cheats.o": args.output / "cheats.o",
        "020-hooks.o": args.output / "hooks.o",
        "047-host.o": args.output / "host.o",
    }
    if args.integrated_adapter:
        replacements["048-objective-probe.o"] = args.output / "objective-probe.o"
    sdk_rebuilds = {}
    if getattr(args, "rebuild_sdk_libcxx", False):
        sdk_rebuilds = {"010-objects.o": "objects.cpp", "013-threads.o": "threads.cpp"}
        replacements.update({name: args.output / name for name in sdk_rebuilds})
    missing = sorted(replacements.keys() - {p.name for p in objects})
    if missing:
        raise ValueError("Required authored lab objects missing: " + ", ".join(missing))
    host_source = (args.base / "host.cpp").read_text()
    if host_source.count(BOOTSTRAP_ANCHOR) != 1:
        raise ValueError("Exact authored pad observation anchor required")
    startup_anchor = """    if (!ready) {
        if (frame >= 100 && frame % 48 < 5) pad.analog[0] = 255;"""
    if host_source.count(startup_anchor) != 1:
        raise ValueError("Exact authored startup input branch required")
    preserved = {str(p): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in objects + generated}
    update_startup = args.update_startup
    generated_binding = {"sub_0020F6A0": ["W"], "__imp__sub_0020F6A0": ["T"]}
    linked_binding = {"sub_0020F6A0": ["T"], "__imp__sub_0020F6A0": ["T"]}
    if update_startup:
        require_update_binding(args.nm, generated, generated_binding)
    args.output.mkdir()
    instrument(args.base / "title", args.output / "title")
    title = args.output / "title"
    hooks = title / "src/game/hooks.cpp"
    hooks.write_text(observe_skip_video(
        hooks.read_text().replace("\r\n", "\n"), "private lab original movie gate"))
    includes = [title / "src", title / "native", title / "native/compat",
                args.base / "sdk/runtime", args.reference / "harness",
                args.reference / "harness/compat", args.generated,
                args.sdl_include, Path(__file__).parent, args.base]
    compile_command = [str(args.cxx), "-std=c++20", "-O1", "-g0",
                       "-fno-strict-aliasing", "-fsigned-char", "-fPIC",
                       "-include", str(title / "native/compat/crt.h")]
    compile_command += adapter_definitions(getattr(args, "integrated_adapter", False))
    compile_command += ["-I" + str(p) for p in includes]
    compile_command += ["-c", str(title / "src/game/cheats.cpp"),
                        "-o", str(args.output / "cheats.o")]
    private_host = args.output / "host.cpp"
    host_source = '#include "guest_lab_startup_pad.hpp"\n#include "coop/room_original_first_stage_auto_menu_witness.hpp"\n' + host_source
    host_source = host_source.replace(BOOTSTRAP_ANCHOR, BOOTSTRAP_ANCHOR + BOOTSTRAP_DIAGNOSTIC)
    startup_route = """    if (!ready) {
        if(std::getenv("BO_HEADLESS_SOURCE_POLLED_STARTUP")){
            static blackcoop::GuestLabStartupPad startup;
            const auto pulse=startup.Next(diagnosticBootstrapRunning,diagnosticStartupEligible);
            pad.analog[0]=pulse.a?255:0;
            pad.buttons=(pad.buttons&~16u)|(pulse.start?16u:0u);
            return;
        }
        if (frame >= 100 && frame % 48 < 5) pad.analog[0] = 255;"""
    if update_startup:
        host_source = "unsigned PrivateGuestUpdatePadBits(int port);\n" + host_source
        update_route = """        if(std::getenv("BO_HEADLESS_SOURCE_UPDATE_STARTUP")){
            const unsigned bits=PrivateGuestUpdatePadBits(port);
            pad.analog[0]=(bits&1u)?255:0;
            pad.buttons=(pad.buttons&~16u)|((bits&2u)?16u:0u);
            return;
        }
"""
        first_line, legacy_routes = startup_route.split("\n", 1)
        startup_route = first_line + "\n" + update_route + legacy_routes
    host_source = host_source.replace(startup_anchor, startup_route)
    private_host.write_text(host_source)
    update_command = compile_command[:-4] + [
        "-c", str(Path(__file__).with_name("guest_update_startup.cpp")),
        "-o", str(args.output / "guest-update-startup.o")]
    host_command = compile_command[:-4] + [
        "-c", str(private_host), "-o", str(args.output / "host.o")]
    objective_command = compile_command[:-4] + [
        "-c", str(args.base / "objective-probe.cpp"),
        "-o", str(args.output / "objective-probe.o")]
    hooks_command = compile_command[:-4] + [
        "-c", str(hooks), "-o", str(args.output / "hooks.o")]
    sdk_commands = [
        compile_command[:-4] + [
            "-c", str(args.base / "sdk/runtime/kernel" / source),
            "-o", str(replacements[name])]
        for name, source in sdk_rebuilds.items()
    ]
    objects = [replacements.get(p.name, p) for p in objects]
    if update_startup:
        objects.append(args.output / "guest-update-startup.o")
    link_command = [str(args.cxx), "-shared",
                    "-Wl,-z,max-page-size=16384,--threads=1",
                    *(["-Wl,-z,defs"] if sdk_commands else []),
                    *map(str, objects + generated), "-landroid", "-llog", "-ldl",
                    "-o", str(args.output / "scene-gate.so")]
    (args.output / "private-build-commands.json").write_text(
        json.dumps({"compile": compile_command, "hostCompile": host_command,
                    "objectiveCompile": objective_command if args.integrated_adapter else None,
                    "hooksCompile": hooks_command,
                    "updateCompile": update_command if update_startup else None,
                    "sdkCompile": sdk_commands, "link": link_command}, indent=2))
    with (args.output / "private-build.log").open("w") as log:
        subprocess.run(compile_command, stdout=log, stderr=log, check=True)
        subprocess.run(host_command, stdout=log, stderr=log, check=True)
        subprocess.run(hooks_command, stdout=log, stderr=log, check=True)
        if args.integrated_adapter:
            subprocess.run(objective_command, stdout=log, stderr=log, check=True)
        if update_startup:
            subprocess.run(update_command, stdout=log, stderr=log, check=True)
        for command in sdk_commands:
            subprocess.run(command, stdout=log, stderr=log, check=True)
        subprocess.run(link_command, stdout=log, stderr=log, check=True)
    if update_startup:
        require_update_binding(args.nm, [args.output / "scene-gate.so"], linked_binding)
    if args.integrated_adapter and b"INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED" not in (
            args.output / "scene-gate.so").read_bytes():
        raise RuntimeError("Requested integrated adapter absent from isolated library")
    if any(hashlib.sha256(Path(p).read_bytes()).hexdigest() != value
           for p, value in preserved.items()):
        raise RuntimeError("Preserved input unexpectedly changed")
    print(json.dumps({"unitCompiled": True, "libraryLinked": True,
                      "updateStartupSymbolBindingVerified": update_startup,
                      "sdkLibcxxObjectsRebuilt": sorted(sdk_rebuilds),
                      "preservedInputsUnchanged": True}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("base", "output", "reference", "generated", "sdl-include", "cxx"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--integrated-adapter", action="store_true",
                        help="Explicit private lab only: rebuild both adapter and caller, never production")
    parser.add_argument("--update-startup", action="store_true",
                        help="Build the disposable original-update-owned startup wrapper")
    parser.add_argument("--rebuild-sdk-libcxx", action="store_true",
                        help="Recompile the two retained SDK objects with the selected libc++ and require a strict link")
    parser.add_argument("--nm", default="llvm-nm", help="ELF symbol reader for --update-startup")
    run(parser.parse_args())
