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
    assert(guestReports.Observe(tap,true,5,100,2,0,952).connected);
    scoped=guestReports.Observe(tap,true,5,100,2,0,953);
    assert(!scoped.connected&&scoped.lx==0&&scoped.ly==0&&scoped.rx==0&&scoped.ry==0&&
           scoped.a==0&&scoped.rightTrigger==0);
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
    assert(before.connected&&before.a==255&&before.rightTrigger==255);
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
    std::cout<<"ORIGINAL_SCENE_PAD_INTENT_PASS: post-qualification original report only, independent fire/jump intent, expiry/release/new scene/rollback neutral\n";
    std::cout<<"ORIGINAL_TOUCH_MERGED_PAD_TAP_PASS: sampled once after touch::Apply, stale/release goes neutral, no second pad Poll and no game memory writes\n";
}
