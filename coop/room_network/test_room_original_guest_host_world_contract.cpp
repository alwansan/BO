#include "room_original_guest_host_world_contract.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
using blackcoop::OriginalGuestHostWorldInbox;
using blackcoop::OriginalHostAvatar;
int main(){
    OriginalGuestHostWorldInbox guest;
    OriginalHostAvatar remote{};
    const int32_t valid[]={17,2,3,3,
       1,100,200,300,1000,0,
       2,120,200,300,1000,1,
       3,140,200,300,1000,2};
    const int32_t clear[]={0,0,0,0};
    const int32_t invalid={0};
    assert(!guest.ReadRemote(1,1000,remote));
    assert(guest.Ingest(valid,22,1000));
    assert(guest.Scene()==17);
    assert(guest.PlayerMask(1000)==7u);
    assert(guest.PlayerMask(1351)==0u);
    assert(guest.ReadRemote(1,1000,remote)&&remote.x==100&&remote.y==200);
    assert(guest.ReadRemote(2,1010,remote)&&remote.flags==1);
    assert(!guest.ReadRemote(3,1000,remote)); // original first-person self
    assert(!guest.ReadRemote(1,1351,remote)); // 350ms TTL
    assert(!guest.Ingest(valid,22,1100)); // replay same tick cannot refresh
    assert(!guest.ReadRemote(1,1451,remote));
    // An invalid duplicate or missing host must never overwrite a snapshot.
    int32_t corrupt[22];for(int i=0;i<22;++i)corrupt[i]=valid[i];
    corrupt[16]=2; // duplicate actor two
    assert(!guest.Ingest(corrupt,22,1150));
    corrupt[16]=3;
    corrupt[4]=4; // host absent and out-of-order
    assert(!guest.Ingest(corrupt,22,1150));
    corrupt[4]=1;
    corrupt[13]=21000000; // bad cm
    assert(!guest.Ingest(corrupt,22,1150));
    // Successful later authoritative host snapshot restores freshness.
    corrupt[13]=200;
    corrupt[1]=3;
    assert(guest.Ingest(corrupt,22,1200));
    assert(guest.ReadRemote(1,1200,remote));
    bool foreign=false;
    std::thread worker([&]{foreign=guest.Ingest(valid,22,1500);
                           assert(!guest.ReadRemote(1,1500,remote));
                           assert(!guest.Clear());});
    worker.join();
    assert(!foreign&&guest.ReadRemote(1,1300,remote));
    // A new mission epoch may start at tick one: never retain an old human.
    int32_t next[22];for(int i=0;i<22;i++)next[i]=valid[i];
    next[0]=18;next[1]=1;
    assert(guest.Ingest(next,22,1400));
    assert(guest.Scene()==18);
    assert(guest.ReadRemote(2,1400,remote));
    assert(guest.HasPlayer(3,1400)&&guest.Self()==3&&guest.Tick()==1);
    assert(guest.PlayerMask(1400)==7u);
    assert(!guest.Ingest(valid,22,1401)); // old scene 17 cannot rewind 18
    assert(guest.Scene()==18);
    assert(!guest.Ingest(&invalid,1,1500));
    assert(!guest.Ingest(valid,22,0));
    assert(!guest.Ingest(clear,4,1500));
    assert(guest.Scene()==0&&!guest.ReadRemote(1,1500,remote));
    // Native acceptance consumes only the remaining TLS receive budget.
    blackcoop::OriginalGuestLaunchMatchKey scope{};
    scope.originalEpisode=10;scope.sceneEpoch=17;scope.rosterRevision=2;
    scope.tokenLo=3;scope.selfSlot=3;scope.participants=7;
    assert(guest.IngestScoped(scope,valid,22,2000,5));
    assert(guest.Fresh(2005)&&guest.ReadRemote(1,2005,remote));
    assert(guest.PlayerMask(2005)==7u&&!guest.Fresh(2006));
    assert(!guest.ReadRemote(1,2006,remote)&&guest.PlayerMask(2006)==0);
    assert(!guest.IngestScoped(scope,valid,22,2006,350));
    assert(!guest.Fresh(2006));
    int32_t refreshed[22];for(int i=0;i<22;++i)refreshed[i]=valid[i];
    refreshed[1]=3;
    assert(!guest.IngestScoped(scope,refreshed,22,2010,351));
    assert(guest.IngestScoped(scope,refreshed,22,2010,0));
    assert(guest.Fresh(2010)&&!guest.Fresh(2011));
    refreshed[1]=4;
    assert(guest.IngestScoped(scope,refreshed,22,2020,350));
    assert(guest.Fresh(2370)&&!guest.Fresh(2371));
    std::cout<<"GUEST_HUMAN_RECEIVE_BUDGET_NATIVE_PASS: remaining receive duration, duplicate, zero budget and new tick; synthetic only\n";
    for(unsigned fault=0;fault<7;++fault){
        OriginalGuestHostWorldInbox scoped;
        int32_t current[22];for(int i=0;i<22;++i)current[i]=valid[i];
        current[1]=5;
        assert(scoped.IngestScoped(scope,current,22,3000,50));
        assert(!scoped.IngestScoped(scope,current,22,3010,350));
        assert(scoped.Fresh(3050)&&!scoped.Fresh(3051));
        assert(scoped.ReadRemote(1,3010,remote));
        int32_t bad[22];for(int i=0;i<22;++i)bad[i]=current[i];
        auto key=scope;size_t words=22;uint64_t at=3011;uint32_t budget=350;
        switch(fault){
            case 0: ++bad[5];break;
            case 1: ++bad[1];bad[7]=21000000;break;
            case 2: --bad[1];break;
            case 3: at=2999;break;
            case 4: key.tokenLo=0;break;
            case 5: words=21;break;
            case 6: budget=351;break;
        }
        assert(!scoped.IngestScoped(key,bad,words,at,budget));
        assert(!scoped.Fresh(3011)&&!scoped.MatchesSourceScope(scope)&&
               !scoped.ReadRemote(1,3011,remote)&&scoped.Tick()==5);
        assert(!scoped.IngestScoped(scope,current,22,3012,350));
        assert(!scoped.IngestScoped(scope,valid,22,3013,350));
        assert(!scoped.Fresh(3013)&&scoped.Tick()==5);
        ++current[1];
        assert(scoped.IngestScoped(scope,current,22,3020,5));
        assert(scoped.ReadRemote(1,3025,remote)&&!scoped.Fresh(3026));
        std::thread other([&]{assert(!scoped.IngestScoped(scope,nullptr,0,3021));});
        other.join();assert(scoped.Fresh(3025));
    }
    std::cout<<"GUEST_SCOPED_HUMAN_INVALIDATION_PASS exact duplicate retains original budget, invalid read revokes without losing tick, newer recovery; synthetic only\n";
    // Live JNI must not commit an already expired or future-stamped
    // detached frame. Its original query stamp remains the read budget.
    for(unsigned mode=0;mode<6;++mode){
        OriginalGuestHostWorldInbox scoped;
        assert(scoped.IngestScoped(scope,valid,22,7000,50));
        int32_t frame[22];for(int i=0;i<22;++i)frame[i]=valid[i];
        frame[1]=3;frame[5]=345;
        auto key=scope;
        if(mode==5)++key.tokenLo;
        const uint64_t started=7010;
        const uint32_t budget=(mode==3||mode==4)?0u:5u;
        const uint64_t checked=mode==0?7009:mode==1||mode==5?7016:
                               mode==2?7015:mode==3?7010:7011;
        unsigned reads=0;
        const bool accepted=scoped.IngestScoped(key,frame,22,started,budget,
            [&]()noexcept{++reads;return checked;});
        assert(reads==1&&accepted==(mode==2||mode==3));
        if(accepted){
            assert(scoped.Tick()==3&&scoped.ReadRemote(1,started+budget,remote)&&remote.x==345);
            assert(!scoped.Fresh(started+budget+1));
        }else{
            assert(scoped.Tick()==2&&!scoped.Fresh(7000)&&!scoped.Fresh(started)&&
                   !scoped.MatchesSourceScope(scope));
            assert(!scoped.IngestScoped(scope,valid,22,7020,350));
            assert(!scoped.Fresh(7020));
            assert(scoped.IngestScoped(scope,frame,22,7021,5,[]()noexcept{return 7022u;}));
            assert(scoped.Tick()==3&&scoped.ReadRemote(1,7026,remote)&&remote.x==345);
            assert(!scoped.Fresh(7027));
        }
    }
    {
        OriginalGuestHostWorldInbox scoped;
        assert(scoped.IngestScoped(scope,valid,22,8000,50));
        assert(!scoped.IngestScoped(scope,valid,22,8001,1,[]()noexcept{return 8003u;}));
        assert(scoped.Tick()==2&&!scoped.Fresh(8003));
        assert(!scoped.IngestScoped(scope,valid,22,8004,350));
        assert(!scoped.Fresh(8004));
    }
    std::cout<<"GUEST_HUMAN_FINAL_INGRESS_CLOCK_PASS expiry and rollback before commit, inclusive/zero budget, same tick recovery, expired duplicate revokes; synthetic only\n";
    // Enumerate every sorted mask containing HOST and this guest.
    // Same-cardinality substitution must fail as well as missing/extra rows.
    unsigned rejected=0,exact=0;
    for(uint8_t members=2;members<=4;++members){
        const uint8_t expected=static_cast<uint8_t>((1u<<members)-1u);
        for(uint8_t self=2;self<=members;++self){
            auto key=scope;key.participants=expected;key.selfSlot=self;
            const auto make=[&](uint8_t mask,int32_t tick){
                std::array<int32_t,28> frame{};
                frame[0]=17;frame[1]=tick;frame[2]=self;
                for(int id=1;id<=4;++id){
                    if(!(mask&(1u<<(id-1))))continue;
                    const size_t at=4u+6u*static_cast<size_t>(frame[3]++);
                    frame[at]=id;frame[at+1]=100*id;frame[at+2]=200;frame[at+3]=300;
                }
                return frame;
            };
            for(uint8_t mask=3;mask<=15;++mask){
                if(!(mask&1u)||!(mask&(1u<<(self-1))))continue;
                OriginalGuestHostWorldInbox scoped;
                const auto first=make(expected,1);
                const auto full=make(expected,2);
                const auto selected=make(mask,2);
                const auto words=[](const auto& x){return 4u+6u*static_cast<size_t>(x[3]);};
                assert(scoped.IngestScoped(key,first.data(),words(first),4000,50));
                if(mask==expected){
                    assert(scoped.IngestScoped(key,selected.data(),words(selected),4001,5));
                    ++exact;
                }else{
                    assert(!scoped.IngestScoped(key,selected.data(),words(selected),4001,50));
                    assert(scoped.Tick()==1&&!scoped.Fresh(4001)&&scoped.PlayerMask(4001)==0);
                    assert(!scoped.ReadRemote(1,4001,remote));
                    assert(!scoped.IngestScoped(key,first.data(),words(first),4002,350));
                    assert(!scoped.Fresh(4002));
                    assert(scoped.IngestScoped(key,full.data(),words(full),4003,5));
                    ++rejected;
                }
                assert(scoped.Tick()==2&&scoped.PlayerMask(4006)==expected&&
                       scoped.ReadRemote(1,4006,remote));
                assert(!scoped.ReadRemote(self,4006,remote));
                assert(!scoped.Fresh(4009));
            }
        }
    }
    assert(exact==6&&rejected==18);
    std::cout<<"GUEST_HUMAN_EXACT_ROSTER_INGRESS_PASS all 24 host/self masks, rejects 18 without consuming tick, corrected same tick accepted; synthetic only\n";
    {
        OriginalGuestHostWorldInbox scoped;
        assert(scoped.IngestScoped(scope,valid,22,5000,50));
        std::thread foreignThread([&]{scoped.InvalidateValues();});
        foreignThread.join();assert(scoped.Fresh(5001));
        scoped.InvalidateValues();scoped.InvalidateValues();
        assert(!scoped.Fresh(5001)&&scoped.Tick()==2&&scoped.Scene()==17);
        assert(!scoped.IngestScoped(scope,valid,22,5002,350)&&!scoped.Fresh(5002));
        auto revised=scope;++revised.tokenLo;
        assert(scoped.IngestScoped(revised,valid,22,5003,5));
        assert(scoped.MatchesSourceScope(revised)&&scoped.Fresh(5008)&&!scoped.Fresh(5009));
        scoped.InvalidateValues();
        assert(scoped.Clear()&&scoped.Tick()==0);
    }
    // An unavailable JNI poll or a rejected frame must not erase the
    // same-ticket native time watermark along with availability.
    for(unsigned cause=0;cause<4;++cause){
        OriginalGuestHostWorldInbox scoped;
        int32_t frame[22];for(int i=0;i<22;++i)frame[i]=valid[i];
        assert(scoped.IngestScoped(scope,frame,22,6000,50));
        if(cause==0)scoped.InvalidateValues();
        else if(cause==1)assert(!scoped.IngestScoped(scope,nullptr,0,6010));
        else if(cause==2)assert(!scoped.IngestScoped(scope,frame,22,5999));
        else {
            ++frame[5];
            assert(!scoped.IngestScoped(scope,frame,22,6010));
            --frame[5];
        }
        assert(!scoped.Fresh(6000)&&!scoped.MatchesSourceScope(scope)&&scoped.Tick()==2);
        ++frame[1];
        assert(!scoped.IngestScoped(scope,frame,22,5998,350));
        assert(!scoped.IngestScoped(scope,frame,22,5999,350));
        assert(!scoped.ReadRemote(1,6000,remote)&&scoped.Tick()==2);
        --frame[1];assert(!scoped.IngestScoped(scope,frame,22,6000,350));
        ++frame[1];
        // Rejected evidence did not consume the new tick or advance the
        // accepted timestamp. Recover at the original time boundary.
        assert(scoped.IngestScoped(scope,frame,22,6000,5));
        assert(scoped.Tick()==3&&scoped.ReadRemote(1,6005,remote)&&!scoped.Fresh(6006));
        scoped.InvalidateValues();
        ++frame[1];
        assert(scoped.IngestScoped(scope,frame,22,6010,5));
        scoped.InvalidateValues();
        ++frame[1];
        assert(!scoped.IngestScoped(scope,frame,22,6009));
        auto replaced=scope;++replaced.tokenLo;
        frame[1]=1;
        assert(scoped.IngestScoped(replaced,frame,22,5900,5));
        assert(scoped.MatchesSourceScope(replaced)&&scoped.Fresh(5905));
        scoped.InvalidateValues();
        assert(scoped.Clear());
        assert(scoped.IngestScoped(scope,valid,22,5800,5));
    }
    std::cout<<"GUEST_HUMAN_REVOKED_CLOCK_WATERMARK_PASS invalidation and rejected frames retain same-scope time/tick, boundary recovery and distinct scope reset; synthetic only\n";
    std::cout<<"GUEST_ORIGINAL_HOST_WORLD_INBOX_PASS: trusted host snapshot, 3 remote humans, TTL, epoch/identity, no original actor writes\n";
}
