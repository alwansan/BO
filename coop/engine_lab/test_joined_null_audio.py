# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Compile the real lab sink with a tiny API fixture; no original audio proof."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class JoinedNullAudioTests(unittest.TestCase):
    def test_callbacks_stop_before_global_mixer_state_destruction(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "audio").mkdir()
            (root / "audio/audio.h").write_text(
                "#pragma once\n#include <functional>\n#include <cstdint>\n"
                "namespace audio { constexpr uint32_t kRate=48000;"
                "void StartOutput(std::function<void(float*, uint32_t)>); }\n")
            (root / "main.cpp").write_text(r"""
#include "audio/audio.h"
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <thread>
std::atomic<unsigned> calls{0};
std::mutex mixer;
struct State {
 ~State() {
   auto before=calls.load();
   std::this_thread::sleep_for(std::chrono::milliseconds(30));
   if (!before || calls.load()!=before) std::abort();
 }
} state;
int main() {
 audio::StartOutput([](float* data, uint32_t frames) {
   std::lock_guard guard(mixer);
   if (!data || frames!=480) std::abort();
   ++calls;
 });
 for (unsigned i=0; i<100 && !calls.load(); ++i)
   std::this_thread::sleep_for(std::chrono::milliseconds(1));
 return calls.load() ? 0 : 1;
}
""")
            binary = root / "sink-test"
            subprocess.run(["c++", "-std=c++20", "-pthread", "-Wall", "-Wextra",
                            "-Werror", "-pedantic", "-I", str(root),
                            str(Path(__file__).with_name("joined_null_audio.cpp")),
                            str(root / "main.cpp"), "-o", str(binary)], check=True,
                           capture_output=True, timeout=60)
            for _ in range(5):
                subprocess.run([str(binary)], check=True, capture_output=True, timeout=5)
