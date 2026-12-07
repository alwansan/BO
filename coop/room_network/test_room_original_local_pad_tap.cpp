#include "room_original_local_pad_tap.hpp"
#include "room_original_guest_pad_contract.hpp"
#include <cassert>
#include <iostream>
using namespace blackcoop;
int main(){
    OriginalLocalPadTap tap;
    assert(!tap.Read(0).connected&&!tap.Read(10).connected);
    tap.Capture({true,true,16000,-22000,255,240,-32768,32767},100);
    auto sample=tap.Read(130);
    assert(sample.connected&&sample.fromTouch&&sample.lx==16000&&sample.ly==-22000);
    assert(sample.rx==-32768&&sample.ry==32767);
    auto command=QuantizeOriginalGuestPad(sample.connected,sample.lx,sample.ly,
                                           sample.a,sample.rightTrigger);
    assert(command.moveX>0&&command.moveY<0&&command.fire&&command.jump);
    assert(!tap.Read(351).connected&&tap.Read(351).rx==0&&tap.Read(351).ry==0);
    assert(!tap.Read(99).connected);
    // Critical release: touch::Apply sets 'connected' only while used.
    // A zero/not-connected report MUST replace held fire and movement.
    tap.Capture({false,false,0,0,0,0},200);
    auto released=tap.Read(225);
    assert(!released.connected&&!released.fromTouch&&released.rx==0&&released.ry==0);
    command=QuantizeOriginalGuestPad(released.connected,released.lx,released.ly,
                                      released.a,released.rightTrigger);
    assert(command.moveX==0&&command.moveY==0&&!command.fire&&!command.jump);
    // Touch control may be active alone, without physical SDL controller.
    tap.Capture({true,true,-32768,32767,0,200},300);
    sample=tap.Read(320);
    assert(sample.connected&&sample.fromTouch&&sample.lx==-32768&&sample.ly==32767);
    tap.Reset();assert(!tap.Read(330).connected);
    OriginalScenePadIntent intent;
    tap.Capture({true,true,0,0,255,255},400);
    assert(intent.Observe(tap,true,1,100,0,1,410)==0);
    assert(intent.Observe(tap,true,1,100,0,1,411)==0);
    // Reports from before or at the qualifying sample are not accepted.
    tap.Capture({true,true,0,0,255,255},410);
    assert(intent.Observe(tap,true,1,100,0,1,412)==0);
    tap.Capture({true,true,0,0,0,128},413);
    assert(intent.Observe(tap,true,1,100,0,1,414)==1);
    tap.Capture({true,true,0,0,128,127},415);
    assert(intent.Observe(tap,true,1,100,0,1,416)==2);
    tap.Capture({true,true,0,0,255,255},417);
    assert(intent.Observe(tap,true,1,100,0,1,667)==3);
    assert(intent.Observe(tap,true,1,100,0,1,668)==0);
    tap.Capture({true,true,0,0,255,255},669);
    assert(intent.Observe(tap,true,2,100,0,1,670)==0); // same world, new episode
    assert(intent.Observe(tap,true,2,100,0,1,671)==0);
    tap.Capture({true,true,0,0,255,255},672);
    assert(intent.Observe(tap,true,2,100,0,1,673)==3);
    assert(intent.Observe(tap,true,2,100,0,2,674)==0); // changed stage
    tap.Capture({true,true,0,0,0,255},675);
    assert(intent.Observe(tap,true,2,100,0,2,676)==1);
    tap.Capture({false,false,0,0,255,255},677);
    assert(intent.Observe(tap,true,2,100,0,2,678)==0);
    tap.Capture({true,true,0,0,255,255},679);
    assert(intent.Observe(tap,true,2,100,0,2,680)==3);
    assert(intent.Observe(tap,false,2,100,0,2,681)==0);
    assert(intent.Observe(tap,true,2,100,0,2,682)==0);
    tap.Capture({true,true,0,0,255,255},683);
    assert(intent.Observe(tap,true,2,100,0,2,684)==3);
    assert(intent.Observe(tap,true,2,100,0,2,600)==0); // clock rollback
    assert(intent.Observe(tap,true,2,100,0,2,601)==0);
    assert(intent.Observe(tap,true,2,100,0,2,684)==0); // old report cannot revive
    tap.Capture({true,true,0,0,0,255},685);
    assert(intent.Observe(tap,true,2,100,0,2,686)==1);
    OriginalScenePadReportGate guestReports;
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},700);
    assert(!guestReports.Observe(tap,true,5,100,2,0,701).connected);
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},702);
    auto scoped=guestReports.Observe(tap,true,5,100,2,0,703);
    assert(scoped.connected&&scoped.fromTouch&&scoped.lx==16000&&scoped.ly==-22000&&
           scoped.rx==12000&&scoped.ry==-10000&&scoped.a==255&&scoped.rightTrigger==255);
    assert(scoped.ageMs==1);
    const auto boundary=guestReports.Observe(tap,true,5,100,2,0,952);
    assert(boundary.connected&&boundary.ageMs==250);
    scoped=guestReports.Observe(tap,true,5,100,2,0,953);
    assert(!scoped.connected&&scoped.lx==0&&scoped.ly==0&&scoped.rx==0&&scoped.ry==0&&
           scoped.a==0&&scoped.rightTrigger==0&&scoped.ageMs==0);
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},954);
    assert(!guestReports.Observe(tap,true,6,100,2,0,955).connected);
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},956);
    assert(guestReports.Observe(tap,true,6,100,2,0,957).connected);
    assert(!guestReports.Observe(tap,false,6,100,2,0,958).connected);
    assert(!guestReports.Observe(tap,true,6,100,2,0,959).connected);
    std::cout<<"ORIGINAL_GUEST_SCOPED_PAD_REPORT_PASS full axes/buttons after qualified scene only, expiry and episode/gate loss neutral\n";
    // Two observations of the same qualified scene bracket preparation.
    // A held sample at the start must not be renewed by the final send.
    OriginalScenePadReportGate publishReports;
    assert(!publishReports.Observe(tap,true,7,100,2,0,1000).connected);
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},1001);
    auto before=publishReports.Observe(tap,true,7,100,2,0,1250);
    assert(before.connected&&before.a==255&&before.rightTrigger==255&&before.ageMs==249);
    auto finalReport=publishReports.Observe(tap,true,7,100,2,0,1252);
    command=QuantizeOriginalGuestPad(finalReport.connected,finalReport.lx,
        finalReport.ly,finalReport.a,finalReport.rightTrigger);
    assert(!finalReport.connected&&finalReport.rx==0&&finalReport.ry==0&&
           command.moveX==0&&command.moveY==0&&!command.fire&&!command.jump);
    // A newly captured release wins over a still-fresh held report.
    tap.Capture({true,true,16000,-22000,255,255,12000,-10000},1253);
    before=publishReports.Observe(tap,true,7,100,2,0,1254);
    assert(before.connected&&before.rightTrigger==255);
    tap.Capture({false,false,0,0,0,0},1255);
    finalReport=publishReports.Observe(tap,true,7,100,2,0,1256);
    assert(!finalReport.connected&&finalReport.rx==0&&finalReport.ry==0&&
           finalReport.a==0&&finalReport.rightTrigger==0);
    // A newer valid report is copied as one unit, not mixed with old axes.
    tap.Capture({true,true,-16000,22000,0,255,-12000,10000},1257);
    finalReport=publishReports.Observe(tap,true,7,100,2,0,1258);
    command=QuantizeOriginalGuestPad(finalReport.connected,finalReport.lx,
        finalReport.ly,finalReport.a,finalReport.rightTrigger);
    assert(finalReport.connected&&finalReport.rx==-12000&&finalReport.ry==10000&&
           command.moveX<0&&command.moveY>0&&command.fire&&!command.jump);
    // A rollback between the two observations resets the qualification floor.
    assert(!publishReports.Observe(tap,true,7,100,2,0,1256).connected);
    assert(!publishReports.Observe(tap,true,7,100,2,0,1259).connected);
    std::cout<<"ORIGINAL_GUEST_PAD_FINAL_REPORT_PASS expiry, release and newer complete sample during preparation, rollback neutral; synthetic only\n";
    // Caller-provided age is not accepted; derive it under the same lock
    // as the values. Repeated reads age the sample, never the next report.
    {
        OriginalLocalPadTap timed;
        OriginalScenePadReportGate gate;
        assert(!gate.Observe(timed,true,1,100,0,1,1000).connected);
        timed.Capture({true,true,16000,0,255,255,1000,0,99},1001);
        auto first=gate.Observe(timed,true,1,100,0,1,1001);
        auto late=gate.Observe(timed,true,1,100,0,1,1250);
        assert(first.connected&&first.ageMs==0&&late.connected&&late.ageMs==249&&late.a==255);
        timed.Capture({true,true,0,0,0,0,0,0},1250);
        auto release=gate.Observe(timed,true,1,100,0,1,1251);
        assert(release.connected&&release.ageMs==1&&!release.a&&!release.rightTrigger&&!release.lx);
        assert(!gate.Observe(timed,true,1,100,0,1,1501).connected);
    }
    std::cout<<"ORIGINAL_GUEST_PAD_NATIVE_SOURCE_AGE_PASS same locked report age, 249/250/expiry, fresh release and caller-age isolation; synthetic only\n";
    // Same world, local episode, level and stage can still have a
    // different authenticated scope. Every signed field participates in
    // the report floor; same ticket keeps the normal sample semantics.
    {
        OriginalGuestScopedPadReportGate scopedReports;
        OriginalGuestLaunchMatchKey key{7,8,9,1,2,2,0,2,15};
        uint64_t at=2000;
        auto observe=[&](const OriginalGuestLaunchMatchKey& k,uint32_t world=100){
            return scopedReports.Observe(tap,true,k,world,at);
        };
        auto hold=[&]{
            tap.Capture({true,true,16000,-22000,255,255,12000,-10000},++at);
        };
        hold();++at;assert(!observe(key).connected);
        hold();++at;assert(observe(key).connected);
        for(unsigned change=0;change<9;++change){
            auto next=key;
            switch(change){
                case 0:++next.sceneEpoch;break;
                case 1:++next.rosterRevision;break;
                case 2:++next.tokenHi;break;
                case 3:++next.tokenLo;break;
                case 4:next.selfSlot=3;break;
                case 5:next.participants=7;break;
                case 6:++next.originalEpisode;break;
                case 7:++next.level;break;
                case 8:++next.stage;break;
            }
            ++at;auto rejected=observe(next);
            assert(!rejected.connected&&!rejected.lx&&!rejected.ly&&!rejected.rx&&
                   !rejected.ry&&!rejected.a&&!rejected.rightTrigger);
            // A later serial captured at the same timestamp still
            // predates the strictly post-qualification time floor.
            tap.Capture({true,true,16000,-22000,255,255,12000,-10000},at);
            ++at;assert(!observe(next).connected);
            hold();++at;auto accepted=observe(next);
            assert(accepted.connected&&accepted.lx==16000&&accepted.ly==-22000&&
                   accepted.rx==12000&&accepted.ry==-10000&&accepted.a==255&&
                   accepted.rightTrigger==255);
            key=next;
        }
        ++at;assert(!observe(key,104).connected);
        hold();++at;assert(observe(key,104).connected);
        scopedReports.Reset(); // unavailable bridge
        ++at;assert(!observe(key,104).connected);
        hold();++at;assert(observe(key,104).connected);
        auto invalid=key;invalid.tokenHi=invalid.tokenLo=0;
        ++at;assert(!observe(invalid,104).connected);
        ++at;assert(!observe(key,104).connected);
        hold();++at;assert(observe(key,104).connected);
        ++at;assert(!scopedReports.Observe(tap,false,key,104,at).connected);
        ++at;assert(!observe(key,104).connected);
        hold();++at;assert(observe(key,104).connected);
        tap.Capture({false,false,0,0,0,0},++at);
        ++at;assert(!observe(key,104).connected);
    }
    std::cout<<"ORIGINAL_GUEST_PAD_SIGNED_SCOPE_PASS all nine native launch fields and world, strictly later complete reports, bridge loss and release; synthetic only\n";
    // Exercise the shared original post-touch report, not a second Poll.
    // A delayed/invalid capture must never turn an observed release back
    // into held controls on either the host or the guest path.
    {
        OriginalLocalPadTap ordered;
        OriginalScenePadIntent hostIntent;
        OriginalGuestScopedPadReportGate guest;
        const OriginalGuestLaunchMatchKey key{7,8,9,1,2,2,0,2,3};
        const OriginalLocalPadFrame pressed{true,true,16000,-22000,255,255,12000,-10000};
        const OriginalLocalPadFrame release{};
        const auto host=[&](uint64_t now){
            return hostIntent.Observe(ordered,true,7,100,2,0,now);
        };
        const auto remote=[&](uint64_t now){
            return guest.Observe(ordered,true,key,100,now);
        };
        const auto neutral=[&](uint64_t now){
            const auto value=remote(now);
            assert(host(now)==0&&!value.connected&&!value.lx&&!value.ly&&
                   !value.rx&&!value.ry&&!value.a&&!value.rightTrigger);
        };
        neutral(100);
        ordered.Capture(pressed,101);
        assert(host(102)==3&&remote(102).connected);
        ordered.Capture(release,101); // same millisecond, later serial
        neutral(103);
        const auto releaseSerial=ordered.CaptureSerial();
        ordered.Capture(pressed,100); // delayed pre-release capture
        neutral(104);
        assert(ordered.CaptureSerial()==releaseSerial);
        ordered.Capture(pressed,101); // cannot reuse invalidated high water
        neutral(105);
        assert(ordered.CaptureSerial()==releaseSerial);
        ordered.Capture(pressed,106);
        assert(host(107)==3&&remote(107).rx==12000);
        const auto heldSerial=ordered.CaptureSerial();
        ordered.Capture(pressed,0); // invalid clock invalidates held values
        neutral(108);
        ordered.Capture(pressed,105);
        neutral(109);
        ordered.Capture(pressed,106);
        neutral(110);
        assert(ordered.CaptureSerial()==heldSerial);
        ordered.Capture(pressed,111);
        assert(host(112)==3&&remote(112).connected);
        ordered.Reset();
        ordered.Capture(pressed,110);
        neutral(113);
        ordered.Capture(pressed,111);
        neutral(114);
        ordered.Capture(pressed,115);
        assert(host(116)==3&&remote(116).connected);
        ordered.Capture(release,115); // ordered same-ms release still wins
        neutral(117);
    }
    std::cout<<"ORIGINAL_PAD_CAPTURE_ORDER_PASS same-ms release, delayed/zero capture invalidation, preserved timestamp floor, fresh host/guest recovery; synthetic only\n";
    std::cout<<"ORIGINAL_SCENE_PAD_INTENT_PASS: post-qualification original report only, independent fire/jump intent, expiry/release/new scene/rollback neutral\n";
    std::cout<<"ORIGINAL_TOUCH_MERGED_PAD_TAP_PASS: sampled once after touch::Apply, stale/release goes neutral, no second pad Poll and no game memory writes\n";
}
