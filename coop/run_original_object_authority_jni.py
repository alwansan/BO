# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Real JVM/JNI and TLS regression; synthetic scenes and native part storage."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def run(output, cxx, native_library_dir=None):
    if os.name != "posix":
        raise ValueError("This source-only JNI fixture requires Linux or Android host tools")
    root = Path(__file__).resolve().parent
    output = output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    classes = output / "classes"
    classes.mkdir()
    include = output / "include"
    (include / "SDL3").mkdir(parents=True)
    (include / "coop").symlink_to(root / "room_network", target_is_directory=True)
    (include / "SDL3/SDL.h").write_text("#pragma once\n")
    (include / "SDL3/SDL_system.h").write_text(
        "#pragma once\nvoid* SDL_GetAndroidJNIEnv();\nvoid* SDL_GetAndroidActivity();\n"
    )
    javac = shutil.which("javac")
    if not javac:
        raise ValueError("JDK required")
    jdk = Path(javac).resolve().parent.parent
    java = jdk / "bin/java"
    keytool = jdk / "bin/keytool"
    core = sorted((root / "lobby/java/com/racas/black/coop").glob("*.java"))
    tests = sorted((root / "lobby/test").glob("*.java"))
    subprocess.run([javac, "--release", "8", "-Xlint:all,-options", "-Werror",
                    "-d", str(classes), *map(str, core)], check=True)
    subprocess.run([javac, "--release", "17", "-Xlint:all", "-Werror", "-cp",
                    str(classes), "-d", str(classes), *map(str, tests)], check=True)
    identity = output / "test-only.p12"
    subprocess.run([str(keytool), "-genkeypair", "-alias", "room", "-keyalg", "RSA",
                    "-keysize", "2048", "-validity", "2", "-dname", "CN=localhost",
                    "-storetype", "PKCS12", "-keystore", str(identity), "-storepass",
                    "test-only", "-keypass", "test-only", "-noprompt"], check=True)
    library = output / "authority.so"
    subprocess.run([cxx, "-std=c++20", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    "-pthread", "-shared", "-fPIC", "-I", str(include), "-I",
                    str(jdk / "include"), "-I", str(jdk / "include/linux"),
                    str(root / "room_network/test_original_object_authority_jni.cpp"),
                    "-o", str(library)], check=True)
    # Some Android JVM linker namespaces cannot dlopen a library in /tmp.
    copied_library = None
    if native_library_dir:
        with tempfile.NamedTemporaryFile(prefix="bo-authority-", suffix=".so",
                                         dir=native_library_dir.resolve(), delete=False) as target:
            copied_library = Path(target.name)
            target.write(library.read_bytes())
        library = copied_library
    try:
        result = subprocess.run([str(java), "-Xcheck:jni", "-ea", "-cp", str(classes),
                                 "com.racas.black.coop.NativeObjectAuthorityHarness",
                                 str(identity), str(library)], timeout=90, check=True,
                                capture_output=True, text=True)
    finally:
        if copied_library is not None:
            copied_library.unlink()
    print(result.stdout, end="")
    if result.stderr or "WARNING" in result.stdout:
        raise RuntimeError("JNI verification emitted unexpected diagnostics")
    for mode in range(9):
        marker = f"REAL_JNI_TLS_PART_AUTHORITY_PASS mode={mode}"
        if result.stdout.splitlines().count(marker) != 1:
            raise RuntimeError("Missing JNI/TLS scenario")
    if result.stdout.splitlines().count("REAL_JNI_TLS_OBJECT_PRECALL_CONTINUITY_PASS") != 1:
        raise RuntimeError("Missing JNI/TLS object pre-call continuity scenario")
    final_scope="REAL_JNI_TLS_OBJECT_FINAL_NATIVE_SCOPE_PASS real dequeue succeeds, original launch retired before JNI returns, old prefix discarded and next event not popped; synthetic only"
    if result.stdout.splitlines().count(final_scope) != 1:
        raise RuntimeError("Missing JNI/TLS final native object scope scenario")
    print("REAL_JNI_TLS_HOST_SOURCE_TO_GUEST_PASS: shared host JNI bridge, independent synthetic source/readback, no original game")
    print("REAL_JNI_TLS_INDEPENDENT_FIXTURE_PRESTATE_PASS: no original game or native gameplay writer")
    print("REAL_JNI_TLS_AUTHORITY_ALL_PASS: no original game or native gameplay writer")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--native-library-dir", type=Path)
    args = parser.parse_args()
    run(args.output, args.cxx, args.native_library_dir)
