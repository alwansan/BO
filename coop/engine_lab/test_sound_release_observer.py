"""Synthetic only: restoration, privacy and compiled read-only observer."""
import pathlib
import shutil
import subprocess
import tempfile
import unittest
from sound_release_observer import instrument, preserve_jvm_handlers, restore

HERE = pathlib.Path(__file__).resolve().parent
FIXTURE = """void PrivateObjectiveBind() {
    static const bool enabled=std::getenv("BO_HEADLESS_OBJECTIVE_TRACE")!=nullptr ||
                              std::getenv("BO_HEADLESS_PROP_TRACE")!=nullptr;
}
X86_EXTERN_FUNC(__imp__sub_001417B0);
X86_FUNC(sub_001417B0) {
    __imp__sub_001417B0(ctx,base);
}
#include "original_sound_slot_observer.inc"
"""


class ReleaseTests(unittest.TestCase):
    def test_preserve_jvm_handlers_does_not_remove_native_signal_diagnostics(self):
        text = '''static void InstallAbortTrace() {
    if(std::getenv("BO_HEADLESS_PROP_LIVE_JNI"))return; // Java owns its signal handlers.
    std::signal(SIGABRT, TraceAbort);
    std::signal(SIGSEGV, TraceAbort);
}'''
        result = preserve_jvm_handlers(text)
        self.assertIn('std::getenv("BO_HEADLESS_JAVA_HOSTED_RUNTIME")', result)
        self.assertEqual(result.count("std::signal(SIGSEGV, TraceAbort);"), 1)
        with self.assertRaises(ValueError):
            preserve_jvm_handlers(result)
        with self.assertRaises(ValueError):
            preserve_jvm_handlers(text.replace("return;", "return ;"))
    def test_once(self):
        result = instrument(FIXTURE)
        self.assertEqual(result.count('__imp__sub_001417B0(ctx,base);'), 1)
        self.assertEqual(result.count('original_sound_release_observer.inc'), 1)
        self.assertEqual(result.count('std::getenv("BO_HEADLESS_P2_SOUND_RELEASE_AUDIT")'), 1)
        with self.assertRaises(ValueError):
            instrument(result)

    def test_drift_no_partial_write(self):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / 'probe.cpp'
            for text in (FIXTURE.replace('ctx,base', 'ctx, base'),
                         FIXTURE + FIXTURE, instrument(FIXTURE)):
                p.write_text(text)
                with self.assertRaises(ValueError):
                    restore(p)
                self.assertEqual(p.read_text(), text)

    def test_compile_and_synthetic_snapshots(self):
        compiler = shutil.which('g++')
        if not compiler:
            self.skipTest('g++ unavailable')
        source = r'''
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cassert>
#include "original_sound_slot_audit.hpp"
static unsigned char ram[0x400000]{};
#define GUEST32(a) (*reinterpret_cast<uint32_t*>(ram+(a)))
#define GUEST8(a) ram[(a)]
bool black_pc_ram_span(uint32_t a,uint32_t n) {return a && n && uint64_t(a)+n<=sizeof(ram);}
uint64_t PrivateRootAllocationGeneration(uint32_t a,uint32_t n) {
 return ((a==0x10000 && n==0xD3F8)||(a==0x30000 && n==0x1330))?1:0;
}
struct PrivateSoundSlotReadIO {
 bool Readable(uint32_t a,uint32_t n){return black_pc_ram_span(a,n);}
 bool Read32(uint32_t a,uint32_t& v){if(!Readable(a,4))return false; v=GUEST32(a);return true;}
 bool Read8(uint32_t a,uint8_t& v){if(!Readable(a,1))return false;v=GUEST8(a);return true;}
};
struct Ctx {uint32_t esi=0, eax=0;};
#define X86_EXTERN_FUNC(n) void n(Ctx&, void*)
#define X86_FUNC(n) void n(Ctx& ctx, void* base)
void __imp__sub_001480F0(Ctx&,void*) {}
#include "original_sound_release_observer.inc"
int main(){
 GUEST32(0x2D0D60)=0x10000;
 const uint32_t p=0x30000,s=0x10000+0xB308+0x1200;
 GUEST32(p+0x344)=2;GUEST32(p+0x284)=s;GUEST32(p+0x290)=s;
 GUEST8(s+0x31)=1;GUEST8(s+0x34)=1;
 auto a=PrivateCaptureRelease(p);
 assert(a.valid && a.unique==1 && a.count==2);
 assert(!(a.slots[0].word&1) && a.slots[0].word==256);
 GUEST8(s+0x31)=0;
 auto b=PrivateCaptureRelease(p);
 assert(b.valid && b.count==2 && b.slots[0].marker==1);
 assert(b.slots[0].word==0); // Count/marker retention never grants ownership.
 GUEST32(p+0x284)=s+1;assert(!PrivateCaptureRelease(p).valid);
 GUEST32(p+0x344)=17;assert(!PrivateCaptureRelease(p).valid);
 privateReleaseOrder.active=true;
 auto t=PrivateSoundReleaseRowBefore(0);PrivateSoundReleaseRowAfter(t);
 assert(privateReleaseOrder.invalid==1 && privateReleaseOrder.completed==1);
}
'''
        with tempfile.TemporaryDirectory() as d:
            cpp = pathlib.Path(d) / 'fixture.cpp'
            exe = pathlib.Path(d) / 'fixture'
            cpp.write_text(source)
            subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                            '-I', str(HERE), str(cpp), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_aggregate_privacy(self):
        source = (HERE / 'original_sound_release_observer.inc').read_text()
        fmt = source.split('std::printf("')[1].split('"')[0]
        self.assertTrue(fmt.startswith('BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE '))
        self.assertEqual(fmt.count('%u'), 20)
        self.assertNotIn('%p', source)
        self.assertNotIn('GUEST32(', source.split('std::printf')[1])
        self.assertIn('0 0\\n', fmt)


if __name__ == '__main__':
    unittest.main()
