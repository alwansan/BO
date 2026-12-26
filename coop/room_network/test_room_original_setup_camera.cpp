// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Compile only with empty SDK includes in a disposable test directory.
#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <map>
struct X86Context {uint32_t eax{},ebx{},ecx{},edx{},esi{},edi{};};
using X86Func=void();
namespace {
alignas(16) uint8_t memory[0x400000];
std::map<uint32_t,uint32_t> sizes;
std::map<uint32_t,uint64_t> generations;
uint32_t nextAddress,retire,changeWord;
unsigned calls;
unsigned revokeCall;
unsigned completionCase;
uint32_t completeSetup(X86Context&);
uint64_t generation(uint32_t p,uint32_t n)noexcept{
 return sizes.contains(p)&&sizes.at(p)==n?generations.at(p):0;
}
uint64_t scene()noexcept{return 7;}
void stub(){}
}
namespace dispatch {X86Func* Find(uint32_t){return stub;}}
namespace mem {
bool IsCommitted(uint32_t p){return p<sizeof(memory);}
uint32_t AllocSystem(uint32_t n,uint32_t){
 const auto p=nextAddress;nextAddress+=0x2000;generations[p]=1;sizes[p]=n;return p;
}
uint32_t AllocationSize(uint32_t p){return sizes.at(p);}
void FreeSystem(uint32_t){assert(false);}
}
namespace kernel {
void* HostPtr(uint32_t p){assert(p<sizeof(memory));return memory+p;}
template<class T>T& G(uint32_t p){return *static_cast<T*>(HostPtr(p));}
uint32_t changeAfterRead=0;
uint32_t R32(uint32_t p){
 const auto value=G<uint32_t>(p);
 if(p&&p==changeAfterRead){G<uint32_t>(p)=0;changeAfterRead=0;}
 return value;
}
uint32_t CallGuest(X86Context& ctx,uint32_t fn,std::initializer_list<uint32_t> args){
 if(fn==0x1E0E40u)assert(ctx.edx==0x100000&&!ctx.eax&&!args.size());
 else{
  const uint32_t expected[]={0x260000,0x260004,0x1E5FA0};
  assert(calls<3&&fn==expected[calls]);
  if(!calls)assert(ctx.ecx==R32(0x100354)&&ctx.esi==0x100030&&!args.size());
  else assert(ctx.ecx==0x100030&&args.size()==1&&*args.begin()==123);
 }
  ++calls;
  if(changeWord)G<uint32_t>(changeWord)=0;
 if(retire&&(!revokeCall||calls==revokeCall))++generations.at(retire);
 if(completionCase)return completeSetup(ctx);
 return 0;
}
}
#include "room_original_host_player_storage_kernel.hpp"
using namespace blackcoop;
namespace {
uint32_t completeSetup(X86Context& ctx){
 const auto actor=ctx.edx+0x30u;
 ctx.ebx=actor;ctx.ecx=0x150000+0x7A20;
 OriginalSetupModelRoute::AtModelSelection(ctx);
 assert(ctx.ecx==kernel::R32(actor+0x320));
 kernel::G<uint32_t>(actor+0x8E4)=0x37;
 memory[0x220001]=completionCase!=22;
 kernel::G<uint32_t>(0x230020)=completionCase==23?0:completionCase==24?actor+4:actor;
 if(completionCase==25)memory[0x220000]=0;
 if(completionCase==26)kernel::G<uint32_t>(0x210000)=0;
 if(completionCase==27)kernel::G<uint32_t>(0x210008)=0;
 if(completionCase==28)memory[0x220002]=1;
 if(completionCase==29)memory[0x220000]=2;
 return 1;
}
}
struct Presentation {
 unsigned detachOn=0;
 bool throws=false,keepSlot=false;
 bool checked(unsigned phase){
  if(detachOn!=phase)return true;
  if(!keepSlot){memory[0x220001]=0;kernel::G<uint32_t>(0x230020)=0;}
  if(throws)throw phase;
  return false;
 }
 uint32_t revokeReady=0;
 bool ReadyForHumanFrame(const OriginalSetupScene&,uint32_t){
   if(revokeReady)++generations.at(revokeReady);
   return checked(1);
 }
 uint32_t expectedSource=0x304000;
 bool OriginalHumanInputActive(const OriginalSetupScene&,uint32_t frame,uint32_t ctl,uint32_t source){
  return (frame==4||frame==5)&&source==expectedSource&&kernel::R32(ctl+0xA8)==source;
 }
 bool FinishOriginalHumanFrame(const OriginalSetupScene&,uint32_t){return calls==3;}
 uint32_t revoke=0,onRestore=0,onVerify=0;
  bool CanEnterOriginal(const OriginalSetupScene&){return checked(3);}
 bool EnterOriginal(const OriginalSetupScene& s){
  assert(kernel::R32(0x2D12B8)==s.ownedOwner);
  if(revoke)++generations.at(revoke);
  return true;
 }
 bool OriginalContextActive(const OriginalSetupScene&){return true;}
 bool RestoreOriginal(const OriginalSetupScene&){
  if(onRestore)++generations.at(onRestore);
  return true;
 }
 bool OriginalP1Restored(const OriginalSetupScene&){
   if(onVerify)++generations.at(onVerify);
   return checked(2);
 }
};
int main(){
 constexpr unsigned cases[]={10,10,10,10,10,14,14,14,14,14,14,48,61,4,79,8};
 for(unsigned phase=0;phase<sizeof(cases)/sizeof(cases[0]);++phase)for(unsigned index=0;index<cases[phase];++index){
  std::memset(memory,0,sizeof(memory));
  sizes={{0x100000,0x5CC0},{0x120000,0x16C0},{0x140000,0x2974},{0x150000,0x8540}};
  generations.clear();for(auto item:sizes)generations[item.first]=1;
   nextAddress=0x300000;calls=retire=revokeCall=changeWord=completionCase=0;
  X86Context ctx;
  OriginalPlayerStorageKernelIO storage(ctx,scene,generation);
  OriginalPlayerStorageScene b{7,0x100000,0x120000,0x140000,0x150000};
  OriginalPlayerStorageView v{storage.Alloc(0x16C0),storage.Alloc(0x900),
   storage.Alloc(0x40),storage.Alloc(0x40),storage.Alloc(0x630)};
  kernel::G<uint32_t>(0x2D45D4)=b.core;kernel::G<uint32_t>(0x2D12B8)=b.owner;
  kernel::G<uint32_t>(0x2D45F4)=b.physics;kernel::G<uint32_t>(0x2D1980)=b.npcs;
  kernel::G<uint32_t>(v.actor+0x8E4)=1;kernel::G<uint32_t>(v.actor+0x320)=v.parts+0x430;
  OriginalSetupScene s{7,17,b.core,b.core+0x30,b.owner,v.actor,v.owner,2};
  Presentation presentation;
  OriginalSetupKernelIO<Presentation> io(ctx,storage,b,v,generation,presentation);
  const uint32_t blocks[]={0,v.actor,v.input,v.weapons,v.parts,v.owner,b.core,b.owner,b.physics,b.npcs};
   const auto fault=index<10?blocks[index]:0;
   if(phase==15){
    auto other=s;
    if(index%2)++other.peer;
    else ++other.signedEpoch;
    if(index==6){
     other.signedEpoch=0;
     assert(!io.EnterOwnedOriginalContext(other));
    }
    assert(io.EnterOwnedOriginalContext(s));
    if(index<2)assert(!io.RestoreOriginalP1(other));
    assert(io.RestoreOriginalP1(s)&&io.FullP1Restored(s));
    if(index==2||index==3)assert(!io.FullP1Restored(other));
    if(index==4||index==5)assert(!io.EnterOwnedOriginalContext(other));
    if(index==7){
     presentation.revokeReady=v.actor;
     assert(!io.ReadyForOriginalHumanUpdate(s,5));
    }else{
     assert(io.EnterOwnedOriginalContext(s));
     assert(io.RestoreOriginalP1(s)&&io.FullP1Restored(s));
    }
    assert(!calls);
    continue;
   }
  if(phase==14){
   constexpr uint32_t ai=0x180000,rows=0x210000,flags=0x220000,resource=0x230000;
   const uint32_t bases[]={ai,rows,flags,resource},lengths[]={0x22D10,16,16,0x70};
   for(unsigned i=0;i<4;++i){sizes[bases[i]]=lengths[i];generations[bases[i]]=1;}
   const auto set=[](uint32_t p,uint32_t x){kernel::G<uint32_t>(p)=x;};
   set(v.actor+0x8E4,0x1C);set(0x2D1988,ai);
   set(ai+0x22CD0,rows);set(ai+0x22CD4,flags);set(ai+0x22CD8,2);
   memory[flags]=1;set(rows+4,resource);set(resource,0x28F61C);
   if(index>=1&&index<=4)retire=bases[index-1];
   if(index>=5&&index<=8)generations[bases[index-5]]=0;
   if(index==9)set(rows,resource); // occupied row already uses the free row's object
   if(index==10)memory[flags]=0; // first free row is null; never skip it
   const uint32_t changed[]={0x2D1988,ai+0x22CD0,ai+0x22CD4,ai+0x22CD8,rows+4,flags,resource};
   if(index>=11&&index<18)changeWord=changed[index-11];
   if(index==18)sizes[rows]=8;
   if(index==19)sizes[flags]=2;
   if(index==20)set(ai+0x22CD4,rows);
   if(index>=21)completionCase=index;
    if(index>=26){
     set(ai+0x22CD8,3);set(rows,0x240000);set(rows+8,0x250000);
    }
    if(index>=72){
     // Synthetic independent generation claims for overlapping storage.
     const uint32_t aliases[]={ai+0x100,rows-0x60,flags-0x60,v.parts+0x100,
                               b.physics+0x100,b.npcs+0x100,v.weapons-0x60};
     const auto alias=aliases[index-72];
     sizes[alias]=0x70;generations[alias]=1;
     set(rows+4,alias);set(alias,0x28F61C);set(alias+0x20,0);
     assert(io.EnterOwnedOriginalContext(s));
     uint32_t result=42;
     assert(!io.GuestSetup1E0E40(b.core,0,result)&&!calls);
     assert(io.RestoreOriginalP1(s)&&io.FullP1Restored(s));
     continue;
    }
    if(index>=64){
     const auto distance=index>=68?0x70u:0x6Cu;
     set(rows+(index&2?8:0),index&1?resource-distance:resource+distance);
     assert(io.EnterOwnedOriginalContext(s));
     uint32_t result=42;
     assert(io.GuestSetup1E0E40(b.core,0,result)==(index>=68));
     assert(calls==unsigned(index>=68));
     assert(io.RestoreOriginalP1(s));
     if(index>=68)set(resource+0x20,v.actor);
     assert(io.FullP1Restored(s));
     continue;
    }
   assert(io.EnterOwnedOriginalContext(s));
   uint32_t result=42;
   assert(io.GuestSetup1E0E40(b.core,0,result)==(index==0||index==21||index>=30));
   assert(calls==unsigned(index<5||(index>=11&&index<18)||index>=21));
   assert(io.RestoreOriginalP1(s));
   if(index==21||index==30){
    assert(kernel::R32(resource+0x20)==s.p1Actor);
    assert(!io.FullP1Restored(s)&&!io.ReadyForOriginalHumanUpdate(s,5));
   }else if(index>=31){
    // Synthetic independent owner only. The adapter must never repair the backlink.
    set(resource+0x20,v.actor);
     assert(io.FullP1Restored(s)&&io.ReadyForOriginalHumanUpdate(s,index>=51?4:5));
     assert(!io.InspectDetachedActorLinks(s).observed);
     if(index==31)continue;
     if(index>=55){
      presentation.detachOn=1+(index-55)%3;
      presentation.throws=index>=58&&index<61;
      presentation.keepSlot=index>=61;
      const bool entry=presentation.detachOn==3;
      try{
       if(entry)assert(!io.EnterOwnedOriginalHumanContext(s));
       else assert(!io.ReadyForOriginalHumanUpdate(s,5));
       assert(!presentation.throws);
      }catch(unsigned stage){assert(presentation.throws&&stage==presentation.detachOn);}
      presentation.detachOn=0;
      memory[flags+1]=1;set(resource+0x20,v.actor);
      if(entry)assert(io.RestoreOriginalP1(s));
      assert(io.ReadyForOriginalHumanUpdate(s,6)==presentation.keepSlot);
      assert(io.ObservedRegistrationDetach(s)==(index<58));
      if(index<58){
       memory[flags+1]=0;set(resource+0x20,0);
       assert(io.InspectDetachedActorLinks(s).observed);
       ++generations.at(b.physics);
       assert(!io.InspectDetachedActorLinks(s).observed);
       --generations.at(b.physics);
       assert(!io.InspectDetachedActorLinks(s).observed&&io.ObservedRegistrationDetach(s));
      }
      assert(calls==1);
      continue;
     }
    if(index>=51){
     completionCase=calls=0; // continue into a separate human frame below
    }else if(index>=41){
     // Loss cannot be undone by recycling the same object and flag.
     if(index!=42)memory[flags+1]=0;
     if(index!=41)set(resource+0x20,0);
     if(index==44)set(rows+8,0);
     if(index==45)memory[flags]=0;
     if(index>=46&&index<=49)++generations.at(bases[index-46]);
     if(index==50)set(0x2D1988,0);
     assert(!io.FullP1Restored(s));
     assert(io.ObservedRegistrationDetach(s)==(index==43));
      auto other=s;++other.signedEpoch;
      assert(!io.ObservedRegistrationDetach(other));
      assert(!io.InspectDetachedActorLinks(other).observed);
      if(index==43){
       const auto target=ai+0xFACu+31u*12u,proxy=b.physics+0x2320u+19u*0x50u;
       set(target+4,5);set(target+8,v.actor);
       set(ai+0xFAC+8,v.actor+0x8FF);
       set(proxy+0x30,v.actor+4);set(b.physics+0x2320+0x30,v.actor+0x900);
       const auto live=io.InspectDetachedActorLinks(s);
       assert(live.observed&&live.targets==2&&live.proxies==1);
       bool foreign=true;
       std::thread observer([&]{foreign=io.InspectDetachedActorLinks(s).observed;});
       observer.join();assert(!foreign);
       for(const auto field:{target+8,proxy+0x30}){
        kernel::changeAfterRead=field;
        const auto unstable=io.InspectDetachedActorLinks(s);
        assert(!unstable.observed&&!unstable.targets&&!unstable.proxies&&!kernel::changeAfterRead);
       }
       set(target+8,s.p1Actor);set(ai+0xFAC+8,0);set(proxy+0x30,0);
       const auto changed=io.InspectDetachedActorLinks(s);
       assert(changed.observed&&!changed.targets&&!changed.proxies);
       set(0x2D45F4,0);
       assert(!io.InspectDetachedActorLinks(s).observed);
       set(0x2D45F4,b.physics);
       assert(!io.InspectDetachedActorLinks(s).observed&&io.ObservedRegistrationDetach(s));
       ++generations.at(b.physics);
       assert(!io.InspectDetachedActorLinks(s).observed);
      }else assert(!io.InspectDetachedActorLinks(s).observed);
     memory[flags+1]=1;set(resource+0x20,v.actor);
      set(rows+8,0x250000);memory[flags]=1;set(0x2D1988,ai);
      assert(!io.InspectDetachedActorLinks(s).observed);
     assert(!io.ReadyForOriginalHumanUpdate(s,6));
     assert(calls==1);
     continue;
    }else{
     if(index<=35)++generations.at(bases[index-32]);
     if(index==36)memory[flags+1]=0;
     if(index==37)set(rows+8,0);
     if(index==38)set(resource+0x20,s.p1Actor);
     if(index==39)presentation.onVerify=resource;
     if(index==40)presentation.revokeReady=resource;
     assert(!io.ReadyForOriginalHumanUpdate(s,6));
     assert(!io.FullP1Restored(s));
    }
   }else assert(io.FullP1Restored(s));
   if(index<51)continue;
  }
  if(phase>=5){
   const uint32_t ctl=phase==12?s.p1Actor+0x800:
    (phase<8||phase==11)?s.p1Actor+0x4F0:phase==14?0x1B0000:0x180000;
   const uint32_t input=phase==14?0x1C0000:0x190000,manager=0x200000,
    records=phase==14?0x1D0000:0x210000;
   sizes[ctl]=phase==12?0xE0:0xB0;sizes[input]=0x40;generations[ctl]=generations[input]=1;
   const auto set=[](uint32_t p,uint32_t x){kernel::G<uint32_t>(p)=x;};
   set(0x2D45E8,manager);
   for(unsigned i=0;i<2;++i){
    const auto pad=manager+0x98+0x120*i;
    set(pad,0x28CE00);set(pad+0x118,records);set(pad+0x11C,i);
    set(records+i*32,2);
   }
   set(v.input+12,manager+0x98);
   set(b.core+0x1C,123);set(b.core+0x354,ctl);set(v.actor+0x324,ctl);
   set(ctl,0x250000);set(ctl+0xA8,input);
   if(phase<8){set(v.actor+0x4F0,0x250000);set(v.actor+0x598,input);}
   set(0x250000,0x260000);set(v.actor,0x28CFE0);
   set(0x28CFE0,0x260004);set(0x28CFF0,0x1E5FA0);
   if(phase==14){
    assert(io.EnterOwnedOriginalHumanContext(s));
    revokeCall=index-51;
    if(revokeCall)retire=0x230000;
    assert(io.CallOriginalHumanUpdate(s,4)==!revokeCall);
    assert(calls==(revokeCall?revokeCall:3u));
    assert(io.RestoreOriginalP1(s));
    assert(io.FullP1Restored(s)==!revokeCall);
    assert(kernel::R32(ctl+0xA8)==input&&kernel::R32(0x2D12B8)==b.owner);
    if(!revokeCall){
     calls=0;
     assert(io.ReadyForOriginalHumanUpdate(s,5)&&io.EnterOwnedOriginalHumanContext(s));
     assert(io.CallOriginalHumanUpdate(s,5)&&calls==3);
     assert(io.RestoreOriginalP1(s)&&io.FullP1Restored(s));
     assert(kernel::R32(ctl+0xA8)==input&&kernel::R32(0x2D12B8)==b.owner);
     memory[0x220001]=0;
     set(0x230020,0);
      assert(!io.ReadyForOriginalHumanUpdate(s,6)&&io.ObservedRegistrationDetach(s));
      assert(io.InspectDetachedActorLinks(s).observed);
      memory[0x220001]=1;set(0x230020,v.actor);
      assert(!io.InspectDetachedActorLinks(s).observed);
      memory[0x220001]=0;set(0x230020,0);
      assert(!io.InspectDetachedActorLinks(s).observed);
      assert(io.ObservedRegistrationDetach(s));
    }
    continue;
   }
   if(phase==13){
    // A valid generation cannot make the extra weapon block a donor input.
    const uint32_t aliases[]={v.weapons,ctl+0xA8u,ctl-0x3Cu,v.input+4u};
    const auto alias=aliases[index];
    sizes[alias]=0x40;generations[alias]=1;
    set(ctl+0xA8,alias);
    assert(!io.EnterOwnedOriginalHumanContext(s));
    assert(!calls&&kernel::R32(v.input+12)==manager+0x98);
    assert(kernel::R32(0x2D12B8)==b.owner&&kernel::R32(s.p1Actor)==0);
    continue;
   }
   if(phase>=11){
    // A world-owned link anywhere in the controller would mix two actors.
    const auto words=sizes.at(ctl)/4;
    if(index<words){
     const auto at=ctl+index*4;
     if(index==42)set(input,at);
     else{set(at,0x220000);set(0x220000,at);}
    }else if(index==words)generations[ctl]=0; // core lifetime alone is insufficient
    else if(index==words+1)set(v.actor+0x324,ctl+4);
    else if(index==words+2){
     const auto alias=ctl+4;
     set(b.core+0x354,alias);set(v.actor+0x324,alias);
     sizes[alias]=0xB0;generations[alias]=1;
    }else if(index==60){
     sizes[ctl]=0xB0; // method window alone cannot authorize scripted state
     set(ctl+0xA8,0);
     set(v.actor+0x800,0x250000);
     presentation.expectedSource=0;
    }else{
     const auto offset=ctl-s.p1Actor;
     set(v.actor+offset,0x250000);
     if(phase==11)set(v.actor+offset+0xA8,input);
     else{set(ctl+0xA8,0);presentation.expectedSource=0;}
     assert(io.EnterOwnedOriginalHumanContext(s)&&io.CallOriginalHumanUpdate(s,4));
     assert(calls==3&&io.RestoreOriginalP1(s)&&io.FullP1Restored(s));
     assert(kernel::R32(ctl+0xA8)==(phase==11?input:0u));
     continue;
    }
    assert(!io.EnterOwnedOriginalHumanContext(s));
    assert(!calls&&kernel::R32(0x2D12B8)==b.owner&&kernel::R32(s.p1Actor)==0);
    continue;
   }
   if(index>=10){
    const auto revoked=index%2?input:ctl;
    if(index<12){
     presentation.revoke=revoked;
     assert(!io.EnterOwnedOriginalHumanContext(s));
    }else{
     assert(io.EnterOwnedOriginalHumanContext(s));
     ++generations.at(revoked);
     assert(!io.CallOriginalHumanUpdate(s,4));
    }
    assert(!calls&&!io.RestoreOriginalP1(s)&&!io.FullP1Restored(s));
    assert(kernel::R32(ctl+0xA8)==input);
    continue;
   }
   assert(io.EnterOwnedOriginalHumanContext(s));
   retire=fault;revokeCall=1+(phase-5)%3;
   assert(io.CallOriginalHumanUpdate(s,4)==!fault);
   assert(calls==(fault?revokeCall:3));
   assert(io.RestoreOriginalP1(s)==!fault);
   assert(io.FullP1Restored(s)==!fault);
   if(!fault)assert(kernel::R32(ctl+0xA8)==input&&kernel::R32(0x2D12B8)==b.owner);
   continue;
  }
  if(phase==0)presentation.revoke=fault;
  const bool entered=io.EnterOwnedOriginalContext(s);
  assert(entered==(!fault||phase!=0));
  if(entered){
   if(phase==1&&fault)++generations.at(fault);
   if(phase==2)retire=fault;
   uint32_t result=42;
   assert(io.GuestSetup1E0E40(b.core,0,result)==(!fault||phase>=3));
  }
  assert(calls==unsigned(!fault||phase>=2));
  if(phase==3)presentation.onRestore=fault;
  if(phase==4)presentation.onVerify=fault;
  const bool restored=io.RestoreOriginalP1(s);
  if(!fault){
   assert(restored&&io.FullP1Restored(s));
   assert(kernel::R32(0x2D12B8)==b.owner&&kernel::R32(s.p1Actor+0x320)==0);
  }else assert(restored==(phase==4)&&!io.FullP1Restored(s));
  assert(!io.RestoreOriginalP1(s));
 }
}
