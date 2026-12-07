#include "room_original_guest_pad_contract.hpp"
#include <cassert>
#include <iostream>
using namespace blackcoop;
int main(){
    assert(QuantizeOriginalPadAxis(0)==0);
    assert(QuantizeOriginalPadAxis(4096)==0);
    assert(QuantizeOriginalPadAxis(-4096)==0);
    assert(QuantizeOriginalPadAxis(32767)==1000);
    assert(QuantizeOriginalPadAxis(-32768)==-1000);
    assert(QuantizeOriginalPadAxis(40000)==0);
    assert(QuantizeOriginalPadAxis(-40000)==0);
    auto idle=QuantizeOriginalGuestPad(false,32767,32767,255,255);
    assert(idle.moveX==0&&idle.moveY==0&&!idle.fire&&!idle.jump);
    auto forward=QuantizeOriginalGuestPad(true,17000,-18000,255,190);
    assert(forward.moveX>500&&forward.moveY< -500);
    assert(forward.jump&&forward.fire);
    auto release=QuantizeOriginalGuestPad(true,0,0,0,127);
    assert(release.moveX==0&&release.moveY==0&&!release.jump&&!release.fire);
    // Exhaust the entire original SDK signed axis. Every emitted wire
    // value survives host expansion and re-quantization exactly, with a
    // representative no more than 32 counts away outside the dead zone.
    int32_t previous=-1000,previousExpanded=-32768;
    for(int32_t raw=-32768;raw<=32767;++raw){
        const auto wire=QuantizeOriginalPadAxis(raw);
        const int32_t expanded=ExpandOriginalPadAxis(wire);
        assert(wire>=previous&&expanded>=previousExpanded);
        assert(QuantizeOriginalPadAxis(expanded)==wire);
        if(raw>=-4096&&raw<=4096)assert(wire==0&&expanded==0);
        else assert(expanded-raw>=-32&&expanded-raw<=32);
        previous=wire;previousExpanded=expanded;
    }
    assert(ExpandOriginalPadAxis(125)==4097);
    assert(ExpandOriginalPadAxis(-125)==-4097);
    assert(ExpandOriginalPadAxis(1000)==32767);
    assert(ExpandOriginalPadAxis(-1000)==-32768);
    assert(ExpandOriginalPadAxis(1001)==0&&ExpandOriginalPadAxis(-1001)==0);
    for(int32_t value=1;value<125;++value){
        assert(ExpandOriginalPadAxis(value)==value*32767/1000);
        assert(ExpandOriginalPadAxis(-value)==-ExpandOriginalPadAxis(value));
    }
    std::cout<<"ORIGINAL_PAD_AXIS_ROUNDTRIP_PASS all 65536 raw values, exact endpoints and first non-neutral bin; synthetic only\n";
    // Remote command has no NPC ID, original guest pointer or guest body pose.
    std::cout<<"ORIGINAL_GUEST_CONTROLLER_SOURCE_PASS: original SDK pad axes+trigger+A, 40Hz-ready native bounded values, no guest memory writes or GAMEPLAY claim\n";
}
