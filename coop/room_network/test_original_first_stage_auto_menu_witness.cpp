// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Actual staged auto-menu witness, pinned original layout, synthetic memory
// and JNI/SDL shims only. No original engine, assets, or live room.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string_view>
#include <vector>

namespace fixture {
std::vector<uint8_t> memory(0x400000u, 0);
std::array<int32_t, 8> plan{23, 0, 1, 17, 0, 19, 1, 3};
std::vector<int32_t> events;
uint64_t now = 1000;
unsigned polls = 0;
int activity, cls, planMethod, eventMethod, array;
int refs = 0;

template <class T>
void put(std::vector<uint8_t>& bytes, uint32_t at, T value) {
    assert(uint64_t(at) + sizeof(T) <= bytes.size());
    std::memcpy(bytes.data() + at, &value, sizeof(T));
}
}

using jint = int32_t;
using jsize = int32_t;
using jobject = void*;
using jclass = void*;
using jmethodID = void*;
using jintArray = void*;
struct JNIEnv {
    jclass GetObjectClass(jobject obj) {
        assert(obj == &fixture::activity);
        ++fixture::refs;
        return &fixture::cls;
    }
    jmethodID GetMethodID(jclass c, const char* name, const char* signature) {
        assert(c == &fixture::cls);
        if (std::string_view(name) == "coopPollFirstStageAutoMenuPlanFromOriginalFrontend") {
            assert(std::string_view(signature) == "()[I");
            return &fixture::planMethod;
        }
        assert(std::string_view(name) == "coopRecordWorldTick");
        assert(std::string_view(signature) == "(I)V");
        return &fixture::eventMethod;
    }
    jobject CallObjectMethod(jobject obj, jmethodID method) {
        assert(obj == &fixture::activity && method == &fixture::planMethod);
        ++fixture::polls;
        ++fixture::refs;
        return &fixture::array;
    }
    void CallVoidMethod(jobject obj, jmethodID method, jint code) {
        assert(obj == &fixture::activity && method == &fixture::eventMethod);
        fixture::events.push_back(code);
    }
    jsize GetArrayLength(jintArray arr) {
        assert(arr == &fixture::array);
        return 8;
    }
    void GetIntArrayRegion(jintArray arr, jsize start, jsize count, jint* out) {
        assert(arr == &fixture::array && start == 0 && count == 8);
        std::memcpy(out, fixture::plan.data(), sizeof(fixture::plan));
    }
    bool ExceptionCheck() const { return false; }
    void ExceptionClear() {}
    void DeleteLocalRef(jobject obj) {
        assert(obj == &fixture::activity || obj == &fixture::cls || obj == &fixture::array);
        assert(fixture::refs > 0);
        --fixture::refs;
    }
};
void* SDL_GetAndroidJNIEnv() {
    static JNIEnv env;
    return &env;
}
void* SDL_GetAndroidActivity() {
    ++fixture::refs;
    return &fixture::activity;
}
uint64_t SDL_GetTicks() { return fixture::now; }
struct X86Context { uint32_t ebp = 0; };
namespace kernel {
template <class T> T G(uint32_t at) {
    assert(uint64_t(at) + sizeof(T) <= fixture::memory.size());
    T value{};
    std::memcpy(&value, fixture::memory.data() + at, sizeof(T));
    return value;
}
uint32_t R32(uint32_t at) { return G<uint32_t>(at); }
void W32(uint32_t at, uint32_t value) {
    fixture::put(fixture::memory, at, value);
}
void* HostPtr(uint32_t at) {
    assert(at < fixture::memory.size());
    return fixture::memory.data() + at;
}
}
namespace mem {
bool IsCommitted(uint32_t page) {
    return page >= 0x10000u && uint64_t(page) + 4096 <= fixture::memory.size();
}
}

// Included AFTER fixture-only runtime declarations. game/layout.h is the
// exact pinned upstream source, and the witness is the actual staged header.
#include "coop/room_original_first_stage_auto_menu_witness.hpp"

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string_view role = argv[1];
    assert(role == "host" || role == "guest");
    fixture::plan[6] = role == "host" ? 1 : 2;
    constexpr uint32_t game = 0x10000u, ui = 0x50000u;
    X86Context ctx{ui};
    kernel::W32(layout::kGame, game);
    kernel::W32(game + layout::kGameState, game + layout::kFrontEnd);
    kernel::W32(layout::kUi, ui);
    fixture::put(fixture::memory, ui + layout::kUiReady, uint8_t{1});
    auto page = [&](const char* name) {
        std::memset(kernel::HostPtr(ui + layout::kPageName), 0, 0x44u);
        std::memcpy(kernel::HostPtr(ui + layout::kPageName), name, std::strlen(name));
    };
    page(role == "host" ? "blacktitlemenu2" : "blacktitlemenu");
    std::memset(kernel::HostPtr(ui + layout::kTargetPage), 0x55, 0x20u);

    // Each poll is on the same original frontend-owner fixture thread.
    // Compare all bytes, not just the requested fields.
    auto poll = [&](const std::vector<uint8_t>& expected,
                    const std::vector<int32_t>& events) {
        const unsigned before = fixture::polls;
        blackcoop::ObserveOriginalFirstStageAutoMenu(ctx);
        assert(fixture::polls == before + 1);
        assert(fixture::memory == expected);
        assert(fixture::events == events);
        assert(fixture::refs == 0 && ctx.ebp == ui);
        fixture::now += 150u;
    };
    // Page still loading; no request and no confirm.
    const auto loading = fixture::memory;
    poll(loading, {});
    // Stable original title page: exactly one ordinary Difficulty request.
    kernel::W32(ui + layout::kPageReady, layout::kPageRunning);
    auto requested = fixture::memory;
    std::memset(requested.data() + ui + layout::kTargetPage, 0, 0x20u);
    std::memcpy(requested.data() + ui + layout::kTargetPage, "Difficulty", 10u);
    fixture::put(requested, ui + layout::kPageAsked, uint32_t{1});
    poll(requested, {92});
    auto unchanged = fixture::memory;
    poll(unchanged, {92});

    // Original menu transition is simulated by the fixture, not the witness.
    page("Difficulty");
    kernel::W32(ui + layout::kPageAsked, 0);
    // Input not yet taken by the page.
    unchanged = fixture::memory;
    poll(unchanged, {92});
    // Preserve an existing ordinary menu input.
    fixture::put(fixture::memory, ui + layout::kInputOn, uint8_t{1});
    kernel::W32(ui + layout::kMenuInput, layout::kInputDown);
    unchanged = fixture::memory;
    poll(unchanged, {92});
    // Now the genuine page accepts input; only the confirm field changes.
    kernel::W32(ui + layout::kMenuInput, layout::kNoInput);
    auto confirmed = fixture::memory;
    fixture::put(confirmed, ui + layout::kMenuInput,
                 static_cast<uint32_t>(layout::kInputConfirm));
    poll(confirmed, {92, 93});
    // The original page consumes input, then observes another two ticks.
    // The same Start must never be confirmed again.
    kernel::W32(ui + layout::kMenuInput, layout::kNoInput);
    unchanged = fixture::memory;
    poll(unchanged, {92, 93});
    poll(unchanged, {92, 93});
    assert(fixture::polls == 8);
    std::cout << "ORIGINAL_FIRST_STAGE_MENU_WITNESS_PASS role=" << role
              << ": one Difficulty request, one confirm, no other writes; "
                 "SYNTHETIC SOURCE ONLY\n";
}
