"""Run the staged SDK wrappers against synthetic guest functions only."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import prepare_bink_watch as movie


class MovieTest(unittest.TestCase):
    def test_entry_hold_return_and_exception(self):
        if not os.environ.get("BO_SDK_REFERENCE"):
            self.skipTest("pinned SDK checkout unavailable")
        original = (Path(os.environ["BO_SDK_REFERENCE"]) / movie.REL).read_text()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / movie.REL
            source.parent.mkdir(parents=True)
            source.write_text(original.replace("\n", "\r\n"))
            movie.prepare(root)
            with self.assertRaises(ValueError):
                movie.prepare(root)
            (source.parent / "hle.h").write_text(r"""
#include <cassert>
#include <cstdint>
namespace kernel {}
struct Context { unsigned esp=0,eax=1; };
#define GUEST(x) x
#define GUEST_ORIG(x) stock##x
#define X86_FUNC(x) void x(Context& ctx, unsigned char* base)
#define X86_EXTERN_FUNC(x) X86_FUNC(x)
#define SYM(x) 1u
unsigned R32(unsigned){return 1;}
void W32(unsigned,unsigned){}
std::atomic<unsigned> roomBinkActivity{},roomBinkInside[2]{};
bool hold=false,fail=false;
bool CallGuest(Context&,unsigned,std::initializer_list<unsigned>){
    assert(roomBinkInside[0]==1 && (roomBinkActivity.load()&16));
    if(fail)throw 1;
    return hold;
}
""")
            with source.open("a") as f:
                f.write(r"""
void stockBinkGetSummary(Context&,unsigned char*){}
void stockBinkDoFrame(Context&,unsigned char*){assert(roomBinkInside[0]==1);}
void stockBinkNextFrame(Context&,unsigned char*){assert(roomBinkInside[1]==1);}
int main(){
    Context ctx;
    for(bool held:{true,false}){
        hold=held;
        BinkDoFrame(ctx,nullptr);
        assert(roomBinkActivity.exchange(0)==(held?17u:18u));
        BinkNextFrame(ctx,nullptr);
        assert(roomBinkActivity.exchange(0)==(held?36u:40u));
        assert(!roomBinkInside[0]&&!roomBinkInside[1]);
    }
    fail=true;
    try{BinkDoFrame(ctx,nullptr);assert(false);}catch(int){}
    assert(!roomBinkInside[0]&&roomBinkActivity.exchange(0)==16);
    {RoomBinkScope a(0),b(0);assert(roomBinkInside[0]==2);}
    assert(!roomBinkInside[0]);
}
""")
            binary = root / "test"
            subprocess.run(["g++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                            "-I", str(root / "runtime"), str(source), "-o", str(binary)], check=True)
            subprocess.run([binary], check=True)
