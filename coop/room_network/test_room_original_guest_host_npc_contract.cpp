#include "room_original_guest_host_npc_contract.hpp"
#include "../story/test_canonical_empty_supersedes_deferred_npc.hpp"
#include <cassert>
#include <iostream>
#include <thread>
struct NpcIO{
 uint64_t scene=99;bool missing=false,alias=false,verify=true;unsigned calls=0;
 uint64_t OriginalScene()const{return scene;}
 bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
  if(missing&&slot==15)return false;
  actor=0x100000u+(alias?0u:slot*0x1000u);generation=slot+1u;return true;
 }
 bool StillOwnsOriginalNpc(uint8_t,uint32_t,uint64_t){return true;}
 bool ApplyOriginalNpc(uint32_t,const blackcoop::OriginalNpcValue&){++calls;return true;}
 bool VerifyOriginalNpc(uint32_t,const blackcoop::OriginalNpcValue&){return verify;}
};
// A callback may synchronously replace a source on the same owner thread.
// No mixed-frame target list or successful partial batch is permitted.
static void TestNpcApplyFramePin(){
 using namespace blackcoop;
 for(unsigned mode=0;mode<5;++mode){
  OriginalGuestHostNpcInbox inbox;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,2,0,100,200,300,1000,0,15,400,500,600,2000,0};
  const int32_t next[]={7,2,2,0,101,201,301,900,0,15,401,501,601,1900,0};
  assert(inbox.IngestScoped(key,first,15,1000));
  struct ChangingIO:NpcIO{
   OriginalGuestHostNpcInbox& inbox;
   const OriginalGuestLaunchMatchKey& key;
   const int32_t* next;
   unsigned mode,verified=0,owns=0;
   bool fired=false;
   ChangingIO(OriginalGuestHostNpcInbox& b,const OriginalGuestLaunchMatchKey& k,
              const int32_t* n,unsigned m):inbox(b),key(k),next(n),mode(m){}
   void change(){
    assert(!fired);fired=true;
    if(mode==4)inbox.InvalidateValues();
    else assert(inbox.IngestScoped(key,next,15,1001));
   }
   bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
    if(mode==0&&!fired)change();
    return NpcIO::ResolveOriginalNpc(slot,actor,generation);
   }
   bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation){
    ++owns;
    // Two initial resolves, two batch preflight reads, then first write check.
    if(mode==1&&owns==5&&!fired)change();
    return NpcIO::StillOwnsOriginalNpc(slot,actor,generation);
   }
   bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
    if(mode==2&&!fired)change();
    return NpcIO::ApplyOriginalNpc(actor,value);
   }
   bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
    ++verified;
    if((mode==3&&verified==2)||(mode==4&&verified==1))change();
    return NpcIO::VerifyOriginalNpc(actor,value);
   }
  } io(inbox,key,next,mode);
  OriginalGuestNpcApplyBatch batch;
  const auto status=batch.Apply(io,inbox,99,7,1001);
  assert(io.fired);
  if(mode<2){
   assert(status==OriginalNpcApplyStatus::Rejected&&io.calls==0);
   NpcIO clean;
   assert(batch.Apply(clean,inbox,99,7,1001)==OriginalNpcApplyStatus::Applied&&clean.calls==2);
   assert(batch.Apply(clean,inbox,99,7,1001)==OriginalNpcApplyStatus::AlreadyApplied&&clean.calls==2);
  }else{
   assert(status==OriginalNpcApplyStatus::Quarantined&&io.calls==(mode==3?2u:1u));
   NpcIO clean;
   assert(batch.Apply(clean,inbox,99,7,1001)==OriginalNpcApplyStatus::Quarantined&&clean.calls==0);
   assert(!batch.AfterVerifiedEngineTeardown(false));
  }
 }
 std::cout<<"ORIGINAL_NPC_APPLY_PINNED_FRAME_PASS five callback-boundary source replacements/revocations, no mixed batch or repeat after uncertain mutation; synthetic only\n";
}
static void TestNpcReadbackLifetime(){
 using namespace blackcoop;
 for(unsigned mode=0;mode<4;++mode){
  OriginalGuestHostNpcInbox inbox;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,1,0,100,200,300,1000,0};
  assert(inbox.IngestScoped(key,first,9,1000));
  struct IO:NpcIO{
   unsigned mode=0,checks=0,reads=0;
   bool live=true;
   bool StillOwnsOriginalNpc(uint8_t,uint32_t,uint64_t){
    ++checks;
    if((mode==0&&checks==3)||(mode==1&&checks==4))++scene;
    return live;
   }
   bool VerifyOriginalNpc(uint32_t,const OriginalNpcValue&){
    ++reads;
    if(mode==2)++scene;
    if(mode==3)live=false;
    return true;
   }
  } io;
  io.mode=mode;
  OriginalGuestNpcApplyBatch batch;
  const auto result=batch.Apply(io,inbox,99,7,1001);
  assert(io.calls==unsigned(mode!=0)&&io.reads==unsigned(mode>=2));
  if(!mode)assert(result==OriginalNpcApplyStatus::Rejected);
  else{
   assert(result==OriginalNpcApplyStatus::Quarantined);
   NpcIO fresh;
   assert(batch.Apply(fresh,inbox,99,7,1002)==OriginalNpcApplyStatus::Quarantined&&!fresh.calls);
  }
 }
}
int main(){
 TestNpcReadbackLifetime();
 bo_story::TestCanonicalEmptySupersedesDeferredNpc();
 TestNpcApplyFramePin();
 blackcoop::OriginalGuestHostNpcInbox s;
 blackcoop::OriginalNpcValue v{};
 int32_t f[]={7,3,3,0,100,200,300,30000,0,
              15,-500,100,200,800,1,
              31,0,0,0,0,1};
 assert(s.Ingest(f,sizeof(f)/4,1000));
 assert(s.Read(15,1349,v)&&v.flags==1&&v.healthCenti==800);
 assert(!s.Read(1,1349,v));
 assert(!s.Read(15,1351,v));
 assert(!s.Ingest(f,sizeof(f)/4,1400)); // repeat tick no freshness bump
 assert(s.Read(15,1349,v));             // last valid state remains
 f[1]=4;f[9]=0;assert(!s.Ingest(f,sizeof(f)/4,1400)); // unsorted
 f[9]=15;f[14]=2;assert(!s.Ingest(f,sizeof(f)/4,1400)); // invalid dead
 f[14]=1;assert(s.Ingest(f,sizeof(f)/4,1400));
 const int32_t older[]={6,100,1,15,0,0,0,9000,0};
 assert(!s.Ingest(older,9,1401)&&s.Epoch()==7);
 assert(s.Fresh(1401));
 bool accepted=true;std::thread t([&]{accepted=s.Ingest(f,sizeof(f)/4,1410);});
 t.join();assert(!accepted);
 {
  using namespace blackcoop;
  OriginalGuestNpcApplyBatch batch;NpcIO io;
  io.missing=true;
  assert(batch.Apply(io,s,99,7,1401)==OriginalNpcApplyStatus::WaitingForIdentity&&io.calls==0);
  io.missing=false;io.alias=true;
  assert(batch.Apply(io,s,99,7,1401)==OriginalNpcApplyStatus::WaitingForIdentity&&io.calls==0);
  io.alias=false;
  assert(batch.Apply(io,s,99,7,1401)==OriginalNpcApplyStatus::Applied&&io.calls==3);
  assert(batch.Apply(io,s,99,7,1402)==OriginalNpcApplyStatus::AlreadyApplied&&io.calls==3);
  f[1]=5;assert(s.Ingest(f,sizeof(f)/4,1410));
  io.verify=false;
  assert(batch.Apply(io,s,99,7,1410)==OriginalNpcApplyStatus::Quarantined&&io.calls==4);
  assert(batch.Apply(io,s,99,7,1410)==OriginalNpcApplyStatus::Quarantined&&io.calls==4);
  assert(!batch.AfterVerifiedEngineTeardown(false)&&batch.AfterVerifiedEngineTeardown(true));
 }
 {
  using namespace blackcoop;
  OriginalGuestHostNpcInbox scoped;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,1,15,0,0,0,800,1};
  assert(scoped.IngestScoped(key,first,9,2000,5));
  assert(scoped.Fresh(2002)&&scoped.Read(15,2005,v));
  assert(!scoped.Fresh(2006)&&!scoped.Read(15,2006,v));
  assert(!scoped.IngestScoped(key,first,9,2004,350));
  assert(!scoped.Fresh(2006));
  const int32_t second[]={7,2,0};
  assert(!scoped.IngestScoped(key,second,3,2010,351));
  assert(scoped.IngestScoped(key,second,3,2010,0));
  assert(scoped.Fresh(2010)&&!scoped.Read(15,2010,v));
  assert(!scoped.Fresh(2011));
  const int32_t third[]={7,3,1,15,0,0,0,700,1};
  assert(scoped.IngestScoped(key,third,9,2020,350));
  assert(scoped.Read(15,2370,v)&&!scoped.Fresh(2371));
  std::cout<<"GUEST_NPC_RECEIVE_BUDGET_NATIVE_PASS: remaining receive duration, duplicate, empty, new tick; synthetic only"<<std::endl;
  for(unsigned fault=0;fault<7;++fault){
   OriginalGuestHostNpcInbox current;
   int32_t frame[]={7,5,1,15,0,0,0,800,1};
   assert(current.IngestScoped(key,frame,9,3000,50));
   assert(!current.IngestScoped(key,frame,9,3010,350));
   assert(current.Fresh(3050)&&!current.Fresh(3051));
   int32_t bad[9];for(int i=0;i<9;++i)bad[i]=frame[i];
   auto scope=key;size_t words=9;uint64_t at=3011;uint32_t budget=350;
   switch(fault){
    case 0: ++bad[7];break;
    case 1: ++bad[1];bad[8]=2;break;
    case 2: --bad[1];break;
    case 3: at=2999;break;
    case 4: scope.tokenLo=0;break;
    case 5: words=8;break;
    case 6: budget=351;break;
   }
   assert(!current.IngestScoped(scope,bad,words,at,budget));
   assert(!current.Fresh(3011)&&!current.MatchesSourceScope(key)&&
          !current.Read(15,3011,v)&&current.Tick()==5);
   assert(!current.IngestScoped(key,frame,9,3012,350));
   assert(!current.IngestScoped(key,first,9,3013,350));
   assert(!current.Fresh(3013)&&current.Tick()==5);
   ++frame[1];
   assert(current.IngestScoped(key,frame,9,3020,5));
   assert(current.Read(15,3025,v)&&!current.Fresh(3026));
   std::thread other([&]{assert(!current.IngestScoped(key,nullptr,0,3021));});
   other.join();assert(current.Fresh(3025));
  }
  std::cout<<"GUEST_SCOPED_NPC_INVALIDATION_PASS exact duplicate retains budget, invalid read revokes without losing tick, newer recovery; synthetic only"<<std::endl;
 }
 {
  using namespace blackcoop;
  OriginalGuestHostNpcInbox scoped;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,1,15,0,0,0,800,1};
  assert(scoped.IngestScoped(key,first,9,5000,50));
  std::thread foreign([&]{scoped.InvalidateValues();});
  foreign.join();assert(scoped.Fresh(5001));
  scoped.InvalidateValues();scoped.InvalidateValues();
  assert(!scoped.Fresh(5001)&&scoped.Tick()==1&&scoped.Epoch()==7);
  assert(!scoped.IngestScoped(key,first,9,5002,350)&&!scoped.Fresh(5002));
  ++key.tokenLo;
  assert(scoped.IngestScoped(key,first,9,5003,5));
  assert(scoped.MatchesSourceScope(key)&&scoped.Fresh(5008)&&!scoped.Fresh(5009));
  scoped.InvalidateValues();scoped.Clear();assert(scoped.Tick()==0);
 }
 // A detached NPC frame must still have its original receive budget
 // at the actual acceptance boundary, including empty or changed scope.
 for(unsigned mode=0;mode<6;++mode){
  using namespace blackcoop;
  OriginalGuestHostNpcInbox scoped;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,1,15,0,0,0,800,1};
  const int32_t next[]={7,2,1,15,1,2,3,700,1};
  const int32_t empty[]={7,2,0};
  assert(scoped.IngestScoped(key,first,9,7000,50));
  auto incoming=key;if(mode==5)++incoming.tokenLo;
  const uint64_t started=7010;
  const uint32_t budget=(mode==3||mode==4)?0u:5u;
  const uint64_t checked=mode==0?7009:mode==1||mode==5?7016:
                         mode==2?7015:mode==3?7010:7011;
  unsigned reads=0;
  const bool accepted=scoped.IngestScoped(incoming,mode==3?empty:next,mode==3?3u:9u,
      started,budget,[&]()noexcept{++reads;return checked;});
  assert(reads==1&&accepted==(mode==2||mode==3));
  if(accepted){
   assert(scoped.Tick()==2&&scoped.Fresh(started+budget));
   if(mode==2)assert(scoped.Read(15,started+budget,v)&&v.x==1&&v.healthCenti==700);
   else assert(!scoped.Read(15,started+budget,v));
   assert(!scoped.Fresh(started+budget+1));
  }else{
   assert(scoped.Tick()==1&&!scoped.Fresh(7000)&&!scoped.Fresh(started)&&
          !scoped.MatchesSourceScope(key));
   assert(!scoped.IngestScoped(key,first,9,7020,350)&&!scoped.Fresh(7020));
   assert(scoped.IngestScoped(key,next,9,7021,5,[]()noexcept{return 7022u;}));
   assert(scoped.Tick()==2&&scoped.Read(15,7026,v)&&v.x==1&&v.healthCenti==700);
   assert(!scoped.Fresh(7027));
  }
 }
 {
  using namespace blackcoop;
  OriginalGuestHostNpcInbox scoped;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  const int32_t first[]={7,1,1,15,0,0,0,800,1};
  assert(scoped.IngestScoped(key,first,9,8000,50));
  assert(!scoped.IngestScoped(key,first,9,8001,1,[]()noexcept{return 8003u;}));
  assert(scoped.Tick()==1&&!scoped.Fresh(8003));
  assert(!scoped.IngestScoped(key,first,9,8004,350)&&!scoped.Fresh(8004));
 }
 std::cout<<"GUEST_NPC_FINAL_INGRESS_CLOCK_PASS expiry and rollback before commit, inclusive/empty zero budget, same tick recovery, expired duplicate revokes; synthetic only\n";
 // Same-ticket native clock order must survive all unavailable reads.
 for(unsigned cause=0;cause<4;++cause){
  using namespace blackcoop;
  OriginalGuestHostNpcInbox scoped;
  OriginalGuestLaunchMatchKey key{1,7,1,0,9,0,1,2,3};
  int32_t frame[]={7,1,1,15,0,0,0,800,1};
  assert(scoped.IngestScoped(key,frame,9,6000,50));
  if(cause==0)scoped.InvalidateValues();
  else if(cause==1)assert(!scoped.IngestScoped(key,nullptr,0,6010));
  else if(cause==2)assert(!scoped.IngestScoped(key,frame,9,5999));
  else{
   ++frame[7];assert(!scoped.IngestScoped(key,frame,9,6010));--frame[7];
  }
  assert(!scoped.Fresh(6000)&&!scoped.MatchesSourceScope(key)&&scoped.Tick()==1);
  ++frame[1];
  assert(!scoped.IngestScoped(key,frame,9,5998,350));
  assert(!scoped.IngestScoped(key,frame,9,5999,350));
  assert(!scoped.Read(15,6000,v)&&scoped.Tick()==1);
  --frame[1];assert(!scoped.IngestScoped(key,frame,9,6000,350));
  ++frame[1];
  assert(scoped.IngestScoped(key,frame,9,6000,5));
  assert(scoped.Tick()==2&&scoped.Read(15,6005,v)&&!scoped.Fresh(6006));
  scoped.InvalidateValues();
  ++frame[1];assert(scoped.IngestScoped(key,frame,9,6010,5));
  scoped.InvalidateValues();++frame[1];
  assert(!scoped.IngestScoped(key,frame,9,6009));
  auto replaced=key;++replaced.tokenLo;
  const int32_t empty[]={7,1,0};
  assert(scoped.IngestScoped(replaced,empty,3,5900,5));
  assert(scoped.MatchesSourceScope(replaced)&&scoped.Fresh(5905)&&!scoped.Read(15,5905,v));
  scoped.InvalidateValues();scoped.Clear();
  frame[1]=1;assert(scoped.IngestScoped(key,frame,9,5800,5));
 }
 std::cout<<"GUEST_NPC_REVOKED_CLOCK_WATERMARK_PASS invalidation and rejected frames retain same-scope time/tick, boundary recovery and distinct scope reset; synthetic only\n";
 int32_t tombstone[]={0,0,0};
 assert(s.Ingest(tombstone,3,1450));assert(!s.Read(15,1450,v));
 std::cout<<"ORIGINAL_HOST_NPC_GUEST_INBOX_PASS: 32 host slots, strict ordered/health/death, fresh/no replay/cross-thread/abort, NO local NPC writes"<<std::endl;
}
