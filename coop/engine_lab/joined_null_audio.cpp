// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Private host-lab sink only. The original mixer still runs every 10ms.
// Unlike a detached infinite loop, this owner joins before static teardown.
#include <chrono>
#include <thread>
#include <vector>
#include "audio/audio.h"

namespace audio {
void StartOutput(std::function<void(float*, uint32_t)> render) {
    // Constructed on first StartOutput, after the mixer's global state.
    static std::jthread output;
    if (output.joinable()) return;
    output = std::jthread([render = std::move(render)](std::stop_token stop) {
        std::vector<float> buffer(kRate / 100 * 2);
        while (!stop.stop_requested()) {
            render(buffer.data(), kRate / 100);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    });
}
}  // namespace audio
