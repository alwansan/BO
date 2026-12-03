# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Rebuild one authored lab unit in a fresh private directory, never production."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from guest_scene_gate_instrument import instrument


def run(args):
    if args.output.exists():
        raise ValueError("Fresh private output required")
    objects = sorted(args.base.joinpath("host-pic").glob("*.o"))
    objects = [p for p in objects if p.name != "043-null_audio.o"]
    generated = sorted(args.base.joinpath("gen").glob("*.o"))
    if len(objects) != 50 or len(generated) != 65:
        raise ValueError("Reviewed authored lab object layout required")
    replaced = [p for p in objects if p.name == "019-cheats.o"]
    if len(replaced) != 1:
        raise ValueError("Exactly one original authored cheats unit required")
    preserved = {str(p): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in objects + generated}
    args.output.mkdir()
    instrument(args.base / "title", args.output / "title")
    title = args.output / "title"
    includes = [title / "src", title / "native", title / "native/compat",
                args.base / "sdk/runtime", args.reference / "harness",
                args.reference / "harness/compat", args.generated,
                args.sdl_include, Path(__file__).parent, args.base]
    compile_command = [str(args.cxx), "-std=c++20", "-O1", "-g0",
                       "-fno-strict-aliasing", "-fsigned-char", "-fPIC",
                       "-include", str(title / "native/compat/crt.h")]
    compile_command += ["-I" + str(p) for p in includes]
    compile_command += ["-c", str(title / "src/game/cheats.cpp"),
                        "-o", str(args.output / "cheats.o")]
    objects = [args.output / "cheats.o" if p == replaced[0] else p for p in objects]
    link_command = [str(args.cxx), "-shared",
                    "-Wl,-z,max-page-size=16384,--threads=1",
                    *map(str, objects + generated), "-landroid", "-llog", "-ldl",
                    "-o", str(args.output / "scene-gate.so")]
    (args.output / "private-build-commands.json").write_text(
        json.dumps({"compile": compile_command, "link": link_command}, indent=2))
    with (args.output / "private-build.log").open("w") as log:
        subprocess.run(compile_command, stdout=log, stderr=log, check=True)
        subprocess.run(link_command, stdout=log, stderr=log, check=True)
    if any(hashlib.sha256(Path(p).read_bytes()).hexdigest() != value
           for p, value in preserved.items()):
        raise RuntimeError("Preserved input unexpectedly changed")
    print(json.dumps({"unitCompiled": True, "libraryLinked": True,
                      "preservedInputsUnchanged": True}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("base", "output", "reference", "generated", "sdl-include", "cxx"):
        parser.add_argument("--" + name, type=Path, required=True)
    run(parser.parse_args())
