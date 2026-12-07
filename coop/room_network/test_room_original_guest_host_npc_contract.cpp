#include "room_original_guest_host_npc_contract.hpp"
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
int main(){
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
 int32_t tombstone[]={0,0,0};
 assert(s.Ingest(tombstone,3,1450));assert(!s.Read(15,1450,v));
 std::cout<<"ORIGINAL_HOST_NPC_GUEST_INBOX_PASS: 32 host slots, strict ordered/health/death, fresh/no replay/cross-thread/abort, NO local NPC writes"<<std::endl;
}
