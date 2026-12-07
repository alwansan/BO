#include "room_original_host_remote_pad_plan.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using namespace blackcoop;
int main(){
 OriginalHostHumanInbox inbox;OriginalHostRemotePadValue out{};
 const int32_t all[]={42,3,2,10,1000,-1000,1200,3,-32768,32767,250,
                               3,11,-750,250,-1200,1,0,0,250,
                               4,12,0,0,-18000,2,1,-1,250};
 assert(inbox.Ingest(all,sizeof(all)/sizeof(all[0]))==3);
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,0,true,true,out));
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,4,true,true,out));
 assert(!OriginalHostRemotePadPlan::Preview(inbox,41,1,true,true,out));
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,1,false,true,out));
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,1,true,false,out));
 assert(!out.connected&&out.analog[7]==0);
 assert(OriginalHostRemotePadPlan::Preview(inbox,42,1,true,true,out));
 assert(out.connected&&out.port==1&&out.lx==32767&&out.ly==-32768);
 assert(out.analog[0]==255&&out.analog[7]==255&&out.buttons==0);
 assert(out.epoch==42&&out.sequence==10&&out.yawCentiDegrees==1200);
 assert(out.rx==-32768&&out.ry==32767);
 assert(OriginalHostRemotePadPlan::Preview(inbox,42,2,true,true,out));
 assert(out.port==2&&out.lx< -24000&&out.ly>8000);
 assert(out.analog[0]==0&&out.analog[7]==255&&out.sequence==11);
 assert(out.rx==0&&out.ry==0&&out.yawCentiDegrees==-1200);
 assert(OriginalHostRemotePadPlan::Preview(inbox,42,3,true,true,out));
 assert(out.port==3&&out.lx==0&&out.ly==0);
 assert(out.analog[0]==255&&out.analog[7]==0);
 bool foreignAccepted=true;
 std::thread worker([&]{OriginalHostRemotePadValue other{};
  foreignAccepted=OriginalHostRemotePadPlan::Preview(inbox,42,1,true,true,other);
  assert(!foreignAccepted&&!other.connected);});
 worker.join();assert(!foreignAccepted);
 const int32_t idle[]={42,0};
 for(int i=0;i<4;i++)assert(inbox.Ingest(idle,2)==0);
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,1,true,true,out));
 assert(!out.connected&&out.lx==0&&out.analog[7]==0);
 const int32_t next[]={43,1,2,1,-100,100,0,1,0,0,250};
 assert(inbox.Ingest(next,std::size(next))==1);
 assert(!OriginalHostRemotePadPlan::Preview(inbox,42,1,true,true,out));
 assert(OriginalHostRemotePadPlan::Preview(inbox,43,1,true,true,out));
 assert(out.port==1&&out.sequence==1&&out.analog[7]==255);
 assert(!OriginalHostRemotePadPlan::Preview(inbox,43,2,true,true,out));
 const int32_t leave[]={0,0};assert(inbox.Ingest(leave,2)==0);
 assert(!OriginalHostRemotePadPlan::Preview(inbox,43,1,true,true,out));
 assert(!out.connected);
 // Exercise the actual existing authenticated input plan with values
 // emitted by the original guest encoder, not hand-selected axes.
 const auto near=QuantizeOriginalGuestPad(true,4097,-4097,255,0);
 const auto full=QuantizeOriginalGuestPad(true,32767,-32768,0,255);
 const auto released=QuantizeOriginalGuestPad(true,4096,-4096,0,0);
 const int32_t roundtrip[]={44,3,2,1,near.moveX,near.moveY,0,2,17,-19,250,
                          3,1,full.moveX,full.moveY,0,1,-21,23,250,
                          4,1,released.moveX,released.moveY,0,0,0,0,250};
 assert(inbox.Ingest(roundtrip,std::size(roundtrip))==3);
 assert(OriginalHostRemotePadPlan::Preview(inbox,44,1,true,true,out));
 assert(out.lx==4097&&out.ly==-4097&&out.rx==17&&out.ry==-19&&
        out.analog[0]==255&&out.analog[7]==0);
 assert(OriginalHostRemotePadPlan::Preview(inbox,44,2,true,true,out));
 assert(out.lx==32767&&out.ly==-32768&&out.rx==-21&&out.ry==23&&
        out.analog[0]==0&&out.analog[7]==255);
 assert(OriginalHostRemotePadPlan::Preview(inbox,44,3,true,true,out));
 assert(!out.lx&&!out.ly&&!out.rx&&!out.ry&&!out.analog[0]&&!out.analog[7]);
 std::cout<<"ORIGINAL_HOST_PAD_AXIS_ROUNDTRIP_PLAN_PASS three independent ports, threshold, full axis and neutral; synthetic only\n";
 std::cout<<"ORIGINAL_HOST_TLS_PAD_PORTS_1_2_3_READONLY_PASS\n";
}
