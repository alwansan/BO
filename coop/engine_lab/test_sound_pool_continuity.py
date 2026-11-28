"""Synthetic memory IO only; no original engine execution."""
import subprocess
import tempfile
import unittest
from pathlib import Path
from sound_pool_continuity import HOST, PROBE, NAME, restore


class ContinuityTests(unittest.TestCase):
    def test_restoration_fail_closed(self):
        with tempfile.TemporaryDirectory(prefix="continuity-",
                                         dir="/tmp/opencode") as tmp:
            d = Path(tmp)
            (d / "host.cpp").write_text(HOST)
            (d / "objective-probe.cpp").write_text("drift")
            with self.assertRaises(ValueError):
                restore(d)
            self.assertEqual((d / "host.cpp").read_text(), HOST)
            self.assertFalse((d / NAME).exists())
            (d / "objective-probe.cpp").write_text(PROBE)
            restore(d)
            saved = (d / "host.cpp").read_text()
            with self.assertRaises(ValueError):
                restore(d)
            self.assertEqual((d / "host.cpp").read_text(), saved)

    def test_memory_io(self):
        source = r'''
#define BO_SOUND_POOL_CONTINUITY_TEST
#include "original_sound_pool_continuity.inc"
#include <cassert>
#include <map>
struct IO {
    std::map<uint32_t,uint32_t> words;
    uint64_t rootGen=1,poolGen=2;
    bool readable=true, revoke=false;
    unsigned generations=0;
    bool Readable(uint32_t a,uint32_t n) {
        return readable && sound_pool_continuity::Span(a,n);
    }
    bool Read32(uint32_t a,uint32_t& v) {
        if (!Readable(a,4) || !words.count(a)) return false;
        v=words[a]; return true;
    }
    uint64_t Generation(uint32_t a,uint32_t) {
        ++generations;
        if (revoke && generations>2) return 0;
        return a==0x100000u?rootGen:poolGen;
    }
    IO() {
        words[0x2D0D60]=0x100000;
        words[0x10D3C8]=0x200000;
        words[0x20000C]=0x300000;
        words[0x300344]=1;
        words[0x300284]=0x10C508;
    }
};
int main() {
    using namespace sound_pool_continuity;
    IO io;
    assert(Read(io).valid);
    Observer observer;
    assert(observer.Observe(2131,io).equal==1);
    assert(observer.Observe(2132,io).equal==1);
    io.poolGen=3;
    assert(observer.Observe(2133,io).changed==1);
    assert(observer.Observe(2133,io).changed==1); // never rebase
    io.poolGen=2;
    Result foreign;
    std::thread t([&]{foreign=observer.Observe(2132,io);}); t.join();
    assert(foreign.category==2 && foreign.invalid==1);
    io.words[0x300344]=17; assert(!Read(io).valid);
    io.words[0x300344]=1;
    ++io.words[0x300284]; assert(!Read(io).valid);
    io.words[0x300284]=0x10C508+37*0x54; assert(!Read(io).valid);
    io.words[0x300284]=0x10C508;
    io.rootGen=0; assert(!Read(io).valid); io.rootGen=1;
    io.generations=0; io.revoke=true; assert(!Read(io).valid);
    io.revoke=false; io.readable=false; assert(!Read(io).valid);
    io.readable=true; io.words[0x2D0D60]=0xFFFFFF00;
    assert(!Read(io).valid);
    assert(!Span(0xFFFFFFFC,8));
    IO invalid; invalid.poolGen=0; Observer poisoned;
    assert(poisoned.Observe(2131,invalid).invalid==1);
    invalid.poolGen=2;
    assert(poisoned.Observe(2133,invalid).invalid==1);
}
'''
        with tempfile.TemporaryDirectory(prefix="continuity-",
                                         dir="/tmp/opencode") as tmp:
            cpp = Path(tmp) / "test.cpp"
            exe = Path(tmp) / "test"
            cpp.write_text(source)
            subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-pthread", "-I",
                            str(Path(__file__).parent), str(cpp), "-o", str(exe)],
                           check=True, capture_output=True)
            subprocess.run([str(exe)], check=True, capture_output=True)

    def test_output_is_equality_only(self):
        text = Path(__file__).with_name(NAME).read_text()
        marker = next(line for line in text.splitlines()
                      if 'std::printf("BO_ANDROID_PRIVATE_SOUND_POOL_CONTINUITY' in line)
        self.assertEqual(marker.count("%u"), 9)
        self.assertIn("0 0 0\\n", marker)
        self.assertNotIn("%p", text)
        self.assertNotIn("GUEST32", text)


if __name__ == "__main__":
    unittest.main()
