"""Observe the pinned SDK's existing movie calls in the disposable build only."""
import hashlib
from pathlib import Path

REL = "runtime/xdk/bink.cpp"
PIN = "e107d0b08abeea85aa8d52c3143220fd7d5efd608695e5cc196a3b19c70bc753"

PROBE = """#include <atomic>
extern std::atomic<unsigned> roomBinkActivity, roomBinkInside[2];
namespace {
struct RoomBinkScope {
    unsigned slot;
    explicit RoomBinkScope(unsigned i) noexcept : slot(i) {
        roomBinkInside[slot].fetch_add(1u, std::memory_order_relaxed);
        roomBinkActivity.fetch_or(16u << slot, std::memory_order_relaxed);
    }
    ~RoomBinkScope() {
        roomBinkInside[slot].fetch_sub(1u, std::memory_order_relaxed);
    }
};
}
"""


def prepare(sdk):
    source = Path(sdk) / REL
    text = source.read_text(encoding="utf-8")
    if hashlib.sha256(text.encode()).hexdigest() != PIN:
        raise ValueError("Unexpected SDK movie source")
    # No extra guest reads, wait calls or forced advances. Each bit records
    # presence, not a count, success, or identity of the active movie.
    for bit, anchor in ((1, "        g_held.insert(bink);"),
                        (2, "    GUEST_ORIG(BinkDoFrame)(ctx, base);"),
                        (4, "        if (g_held.erase(bink)) {"),
                        (8, "    GUEST_ORIG(BinkNextFrame)(ctx, base);")):
        if text.count(anchor) != 1:
            raise ValueError("Unexpected SDK movie anchor")
        indent = " " * (12 if bit == 4 else 8 if bit == 1 else 4)
        text = text.replace(anchor, anchor + "\n" + indent +
                            f"roomBinkActivity.fetch_or({bit}u, std::memory_order_relaxed);")
    # Cover the wait and both early returns. Counters allow concurrent calls.
    for slot, function in enumerate(("BinkDoFrame", "BinkNextFrame")):
        anchor = f"X86_FUNC(GUEST({function})) {{"
        if text.count(anchor) != 1:
            raise ValueError("Unexpected SDK movie entry")
        text = text.replace(anchor, anchor + f"\n    RoomBinkScope roomScope({slot}u);")
    source.write_text(PROBE + text, encoding="utf-8")
    return REL
