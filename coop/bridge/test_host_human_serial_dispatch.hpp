// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Valid ordinary control values only; no BLACK engine or transport.
#pragma once
#include "host_human_input_gate.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace bo_bridge {
inline void OrdinaryHostSerialDispatch(){
    const auto make=[](HumanWorldScope scope,uint8_t id,uint32_t sequence,
                       uint64_t generation,bool released){
        HumanInput f{};
        f.scope=scope;f.player=id;f.sequence=sequence;
        f.peer_generation=generation;f.received_ms=1000;
        if(!released){
            f.move_x=int16_t(100*id);f.move_y=int16_t(-100*id);
            f.yaw=int16_t(1000*id);f.fire=1;f.jump=uint8_t(id%2);
        }
        return f;
    };
    for(uint8_t players=2;players<=4;++players){
        HostHumanInputGate gate;
        const HumanWorldScope scene{71,21,8},next{71,22,8};
        assert(gate.Bind(scene));
        for(uint8_t id=2;id<=players;++id)assert(gate.SetPeer(id,100+id));
        std::vector<HumanInput> expected;
        for(uint32_t seq=1;seq<=13;++seq)
            for(uint8_t id=2;id<=players;++id){
                const auto f=make(scene,id,seq,100+id,false);
                assert(gate.OfferTrusted(f,true));expected.push_back(f);
            }
        size_t at=0;
        auto check=[&](const HumanInput& f){
            assert(at<expected.size());const auto& e=expected[at++];
            assert(f.scope==e.scope&&f.player==e.player&&f.sequence==e.sequence&&
                f.peer_generation==e.peer_generation&&f.move_x==e.move_x&&
                f.move_y==e.move_y&&f.yaw==e.yaw&&f.fire==e.fire&&f.jump==e.jump);
        };
        assert(gate.Drain(1010,[&](const HumanInput& f){
            check(f);
            if(at==1){
                for(uint8_t id=2;id<=players;++id){
                    const auto release=make(scene,id,14,100+id,true);
                    assert(gate.OfferTrusted(release,true));expected.push_back(release);
                }
                const auto pending=gate.Pending();
                assert(gate.Drain(1010,[](const HumanInput&){assert(false);})==0);
                assert(gate.Pending()==pending);
            }
        })==gate.MaxDrain());
        while(gate.Pending()){
            const auto before=at;const auto delivered=gate.Drain(1010,check);
            assert(delivered&&delivered<=gate.MaxDrain()&&at-before==delivered);
        }
        assert(at==expected.size());
        // An ordinary stage handoff within a callback must also defer the
        // next-stage commands until the outer callback has returned.
        for(uint8_t id=2;id<=players;++id)
            assert(gate.OfferTrusted(make(scene,id,15,100+id,false),true));
        assert(gate.Drain(1010,[&](const HumanInput& f){
            assert(f.scope==scene&&f.player==2);
            assert(gate.Bind(next));
            for(uint8_t id=2;id<=players;++id){
                assert(gate.SetPeer(id,200+id));
                assert(gate.OfferTrusted(make(next,id,1,200+id,false),true));
            }
            assert(gate.Drain(1010,[](const HumanInput&){assert(false);})==0);
        })==1);
        uint8_t id=2;
        assert(gate.Drain(1010,[&](const HumanInput& f){
            assert(f.scope==next&&f.player==id&&f.sequence==1&&f.peer_generation==200u+id);
            ++id;
        })==size_t(players-1));
        assert(id==players+1&&gate.Pending()==0);
        // The dispatch flag must not remain stuck if the consumer unwinds.
        assert(gate.OfferTrusted(make(next,2,2,202,false),true));
        bool caught=false;
        try{gate.Drain(1010,[](const HumanInput&){throw std::runtime_error("fixture unwind");});}
        catch(const std::runtime_error&){caught=true;}
        assert(caught);
        assert(gate.OfferTrusted(make(next,2,3,202,true),true));
        assert(gate.Drain(1010,[](const HumanInput& f){
            assert(f.player==2&&f.sequence==3&&!f.fire&&!f.jump&&!f.move_x&&!f.move_y);
        })==1);
    }
    std::cout<<"ORIGINAL_HOST_INPUT_SERIAL_DISPATCH_PASS FIFO motion and release, deferred nested drains, stage handoff and exception recovery; staged only\n";
}
} // namespace bo_bridge
