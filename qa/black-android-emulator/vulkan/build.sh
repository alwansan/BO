#!/usr/bin/env bash
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
out="$1"
mkdir -p "$out"
ndk="$ANDROID_HOME/ndk/27.2.12479018"
clang="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
glslc="$ndk/shader-tools/linux-x86_64/glslc"
test -x "$clang"
test -x "$glslc"
"$glslc" --target-env=vulkan1.0 "$src/triangle.vert" -o "$out/vert.spv"
"$glslc" --target-env=vulkan1.0 "$src/triangle.frag" -o "$out/frag.spv"
python3 - "$out" <<'PY'
import pathlib,struct,sys
p=pathlib.Path(sys.argv[1])
with (p/"shader_words.h").open("w") as f:
    f.write("#include <stdint.h>\n")
    for label,file in (("vertex_words","vert.spv"),("fragment_words","frag.spv")):
        data=(p/file).read_bytes()
        assert len(data)%4==0 and data[:4]==b"\x03\x02\x23\x07"
        words=struct.unpack("<"+"I"*(len(data)//4),data)
        f.write("static const uint32_t "+label+"[]={"+",".join(hex(w) for w in words)+"};\n")
PY
"$clang" -std=c11 -O2 -Wall -Wextra -Werror -I"$out" "$src/triangle.c" -lvulkan -o "$out/black-qa-vulkan"
test -s "$out/black-qa-vulkan"
