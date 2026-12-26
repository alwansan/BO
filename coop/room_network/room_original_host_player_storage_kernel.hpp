// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_original_host_player_storage.hpp"
#include "room_original_host_proxy_kernel.hpp"
#include "room_original_host_player_link_exchange.hpp"
#include "room_original_host_setup_tick.hpp"
#include <cstring>
namespace blackcoop {
// One adapter per storage owner. Keep it alive until storage is safely
// released; its fixed ledger never frees allocations implicitly. Quarantined
// initialized resources require a separately proven engine cleanup lifecycle.
class OriginalPlayerStorageKernelIO : public OriginalHostProxyKernelIO {
 struct Allocation {uint32_t address=0,size=0;uint64_t generation=0;};
 std::array<Allocation,5> allocations_{};
 X86Context& context_;
 using LifetimeSource=uint64_t(*)(uint32_t,uint32_t)noexcept;
 LifetimeSource lifetime_=nullptr;
 const std::thread::id thread_=std::this_thread::get_id();
 bool onOwner()const noexcept{return thread_==std::this_thread::get_id();}
public:
 OriginalPlayerStorageKernelIO(X86Context& context,uint64_t (*scene)()noexcept,
     LifetimeSource lifetime=nullptr)
  :OriginalHostProxyKernelIO(context,scene),context_(context),lifetime_(lifetime){}
 OriginalPlayerStorageKernelIO(const OriginalPlayerStorageKernelIO&)=delete;
 OriginalPlayerStorageKernelIO& operator=(const OriginalPlayerStorageKernelIO&)=delete;
 uint32_t Alloc(uint32_t size){
  // Only the reviewed storage sizes, all aligned without arithmetic overflow.
  if(!onOwner()||!lifetime_||
     (size!=0x16C0u&&size!=0x900u&&size!=0x40u&&size!=0x630u))return 0;
  for(auto& record:allocations_)if(!record.address){
   const uint32_t address=mem::AllocSystem(size,16);
   if(!address)return 0;
   const auto generation=lifetime_(address,size);
   // A newly allocated block is not published without actual lifetime proof.
   if(!generation){mem::FreeSystem(address);return 0;}
   record={address,size,generation};return address;
  }
  return 0;
 }
 bool Owns(uint32_t address,uint32_t size)const noexcept{
  if(!onOwner()||!lifetime_)return false;
  for(const auto& record:allocations_)if(record.address==address&&record.size==size)
   return address&&record.generation&&mem::AllocationSize(address)==size&&
     lifetime_(address,size)==record.generation;
  return false;
 }
 // Reconcile with real original storage's tracked owner, not committed pages.
 bool OwnsActor(uint32_t address,uint32_t size)const noexcept{
  return size==0x900u&&Owns(address,size);
 }
 // Read-only, verified original guest page copy for detached shadow planning.
 // Staging must NEVER write P1, host NPC/physics or a borrowed source buffer.
 bool CopyGuest(uint32_t address,void* destination,uint32_t length)const noexcept{
  if(!destination||!Span(address,length))return false;
  std::memcpy(destination,kernel::HostPtr(address),length);
  return true;
 }
private:
 // The ShadowPlan is the only guest writer: other callers must enter through
 // OriginalHostPlayerStage::MaterializeOwned, which quarantines first.
 friend class OriginalHostPlayerShadowPlan;
 friend class OriginalHostPlayerStorage;
 // Only tracked exact allocation bases, never P1/core/world/NPC or any
 // arbitrary committed guest page. Used by opt-in P2 materialization only.
 bool WriteOwned(uint32_t address,const void* source,uint32_t bytes)noexcept{
  if(!source||!bytes||!Owns(address,bytes)||!Span(address,bytes))return false;
  std::memcpy(kernel::HostPtr(address),source,bytes);
  return true;
 }
 // The storage state machine is the only caller allowed to roll back these
 // allocations. Knowing the exact live address does not prove engine teardown.
 bool Free(uint32_t address){
  if(!onOwner())return false;
  for(auto& record:allocations_)if(address&&record.address==address){
   if(!Owns(address,record.size))return false;
   mem::FreeSystem(address);record={};return true;
  }
  return false;
 }
 public:
 bool Camera(uint32_t owner,uint32_t& result){
  if(!Owns(owner,0x16C0)||!Span(owner,0x16C0)||!dispatch::Find(0x14380))return false;
  X86Context call=context_;
  call.eax=call.ecx=call.edx=call.ebx=call.edi=0;call.esi=owner;
  result=kernel::CallGuest(call,0x14380,{});
  return true;
 }
};
// Narrow real Android guest-memory adapter for the actor-only exchange.
// The lifetime source MUST come from actual original allocator/teardown
// hooks; a scene counter, committed-page check, or size is NOT a generation.
// No default lifetime source and no production caller.
class OriginalActorExchangeKernelIO final {
 OriginalPlayerStorageKernelIO& storage_;
 OriginalPlayerStorageScene binding_{};
 uint32_t target_=0;
 const std::thread::id owner_=std::this_thread::get_id();
 using LifetimeSource=uint64_t(*)(uint32_t,uint32_t)noexcept;
 LifetimeSource lifetime_=nullptr;
 uint64_t coreGeneration_=0,targetGeneration_=0;
 bool onOwner()const noexcept{return owner_==std::this_thread::get_id();}
 bool live()const noexcept{
  uint32_t core=0,owner=0,physics=0,npcs=0;
  return onOwner()&&lifetime_&&binding_.scene&&
   storage_.Scene()==binding_.scene&&coreGeneration_&&targetGeneration_&&
   storage_.Read32(0x2D45D4u,core)&&core==binding_.core&&
   storage_.Read32(0x2D12B8u,owner)&&owner==binding_.owner&&
   storage_.Read32(0x2D45F4u,physics)&&physics==binding_.physics&&
   storage_.Read32(0x2D1980u,npcs)&&npcs==binding_.npcs&&
   storage_.Span(core,0x5CC0u)&&storage_.OwnsActor(target_,0x900u)&&
   storage_.Span(target_,0x900u)&&
   lifetime_(core,0x5CC0u)==coreGeneration_&&
   lifetime_(target_,0x900u)==targetGeneration_;
 }
public:
 OriginalActorExchangeKernelIO(OriginalPlayerStorageKernelIO& storage,
   const OriginalPlayerStorageScene& binding,uint32_t ownedActor,
   LifetimeSource generation)noexcept
  :storage_(storage),binding_(binding),target_(ownedActor),lifetime_(generation){
  if(!generation||!binding.core||binding.core>0xfffffff0u-0x30u||
     !storage_.OwnsActor(ownedActor,0x900u))return;
  coreGeneration_=generation(binding.core,0x5CC0u);
  targetGeneration_=generation(ownedActor,0x900u);
 }
 OriginalActorExchangeKernelIO(const OriginalActorExchangeKernelIO&)=delete;
 OriginalActorExchangeKernelIO& operator=(const OriginalActorExchangeKernelIO&)=delete;
 bool Live()const noexcept{return live();}
 uint64_t Scene()const noexcept{return live()?binding_.scene:0;}
 bool Span(uint32_t p,uint32_t n)const noexcept{
  return onOwner()&&storage_.Span(p,n);
 }
 bool Read32(uint32_t p,uint32_t& out)const noexcept{
  return onOwner()&&storage_.Read32(p,out);
 }
 bool CopyGuest(uint32_t p,void* out,uint32_t n)const noexcept{
  return onOwner()&&storage_.CopyGuest(p,out,n);
 }
 bool OwnsActor(uint32_t p,uint32_t n)const noexcept{
  return live()&&p==target_&&n==0x900u;
 }
 uint64_t ActorGeneration(uint32_t p,uint32_t n)const noexcept{
  if(n!=0x900u||!live())return 0;
  if(p==binding_.core+0x30u)return coreGeneration_;
  if(p==target_)return targetGeneration_;
  return 0;
 }
private:
 // Only the actor exchange plan may get writable mappings; not JNI,
 // transport, or a general caller. The plan checks overlap and protected
 // world-link words before exchanging anything.
 friend class OriginalPlayerLinkExchangePlan;
 uint8_t* MapOriginalActor(uint32_t p,uint32_t n)const noexcept{
  if(!ActorGeneration(p,n)||!storage_.Span(p,n))return nullptr;
  return static_cast<uint8_t*>(kernel::HostPtr(p));
 }
 };
// 001DEC70 selects NPC pool + 0x7A20 even for a detached player, then
// writes the selected model holder. The generated instruction hook runs
// before this register is saved and used by the remainder of setup.
class OriginalSetupModelRoute final {
 struct Route {
  uint32_t actor=0,baseline=0,owned=0;
  unsigned uses=0;
 };
 inline static thread_local Route* active_=nullptr;
 Route route_;
 bool armed_;
 public:
 OriginalSetupModelRoute(uint32_t actor,uint32_t baseline,uint32_t owned) noexcept
  :route_{actor,baseline,owned,0},armed_(!active_){
  if(armed_)active_=&route_;
 }
 OriginalSetupModelRoute(const OriginalSetupModelRoute&)=delete;
 OriginalSetupModelRoute& operator=(const OriginalSetupModelRoute&)=delete;
 ~OriginalSetupModelRoute(){if(armed_)active_=nullptr;}
 bool Armed()const noexcept{return armed_;}
 unsigned UseCount()const noexcept{return route_.uses;}
 static void AtModelSelection(X86Context& ctx)noexcept{
  if(!active_||!active_->actor||ctx.ebx!=active_->actor||ctx.ecx!=active_->baseline)return;
  ctx.ecx=active_->owned;
  ++active_->uses;
 }
};
// The dispatched local-player wrapper also reports P1 to JNI. The original
// update still runs when the embedded actor temporarily holds an extra human.
class OriginalHumanUpdateDispatch final {
 inline static thread_local uint32_t activeActor_=0;
 template<class Presentation>friend class OriginalSetupKernelIO;
 explicit OriginalHumanUpdateDispatch(uint32_t actor)noexcept{activeActor_=actor;}
 OriginalHumanUpdateDispatch(const OriginalHumanUpdateDispatch&)=delete;
 OriginalHumanUpdateDispatch& operator=(const OriginalHumanUpdateDispatch&)=delete;
 ~OriginalHumanUpdateDispatch(){activeActor_=0;}
 public:
 static bool ActiveFor(uint32_t actor)noexcept{return actor&&activeActor_==actor;}
};
// Original camera singleton mapping, separate from actor IO (which requires
// P1 owner restored). All writable access restricted to camera scope.
class OriginalCameraKernelIO final {
 OriginalPlayerStorageKernelIO& storage_;
 OriginalPlayerStorageScene binding_{};
 uint32_t extra_=0;
 using LifetimeSource=uint64_t(*)(uint32_t,uint32_t)noexcept;
 LifetimeSource lifetime_;
 const std::thread::id thread_=std::this_thread::get_id();
 uint64_t coreGen_=0;
 bool live()const noexcept{
  uint32_t core=0,physics=0,npcs=0;
  return thread_==std::this_thread::get_id()&&lifetime_&&coreGen_&&
    binding_.scene&&storage_.Scene()==binding_.scene&&
    storage_.Read32(0x2D45D4u,core)&&core==binding_.core&&
    lifetime_(core,0x5CC0u)==coreGen_&&
    storage_.Read32(0x2D45F4u,physics)&&physics==binding_.physics&&
    storage_.Read32(0x2D1980u,npcs)&&npcs==binding_.npcs;
 }
public:
 OriginalCameraKernelIO(OriginalPlayerStorageKernelIO& storage,
    const OriginalPlayerStorageScene& binding,uint32_t extra,
    LifetimeSource lifetime)noexcept
  :storage_(storage),binding_(binding),extra_(extra),lifetime_(lifetime){
  if(lifetime_&&binding_.core)coreGen_=lifetime_(binding_.core,0x5CC0u);
 }
 uint64_t CameraScene()const noexcept{return live()?binding_.scene:0;}
 uint64_t CameraGeneration(uint32_t p,uint32_t n)const noexcept{
  if(!live()||n!=0x16C0u||(p!=binding_.owner&&p!=extra_)||
     !storage_.Span(p,n)||(p==extra_&&!storage_.Owns(p,n)))return 0;
  return lifetime_(p,n);
 }
 bool OwnsExtraCamera(uint32_t p,uint32_t n)const noexcept{
  return p==extra_&&CameraGeneration(p,n)!=0;
 }
private:
 friend class OriginalCameraOwnerScope;
 uint8_t* MapCameraOwnerRoot()const noexcept{
  if(!live()||!storage_.Span(0x2D12B8u,4u))return nullptr;
  return static_cast<uint8_t*>(kernel::HostPtr(0x2D12B8u));
 }
};

// Exact original 1E0E40 setup ABI. A full presentation context provider
// must isolate/restore original animation, banks, weapons, FX and audio,
// including partial entry recovery. It is not implemented in production.
// Do not call this adapter from current Android gameplay.
template<class Presentation>class OriginalSetupKernelIO final {
 OriginalPlayerStorageKernelIO& storage_;
 OriginalPlayerStorageScene binding_;
 OriginalPlayerStorageView view_;
 OriginalActorExchangeKernelIO actorIo_;
 OriginalCameraKernelIO cameraIo_;
 OriginalPlayerLinkExchangePlan actor_;
 OriginalCameraOwnerScope camera_;
 Presentation& presentation_;
 OriginalHumanControllerSource controllerSource_;
 OriginalHumanPadBinding padBinding_;
 uint64_t(*lifetime_)(uint32_t,uint32_t)noexcept;
  X86Context& ctx_;
   const std::thread::id thread_=std::this_thread::get_id();
   uint32_t boundEpoch_=0;
   uint8_t boundPeer_=0;
   uint32_t donorController_=0,donorInput_=0;
  uint64_t donorInputGeneration_=0,donorControllerGeneration_=0;
 // PC black_p2_update copies 0xE0 bytes at actor+800, including the
 // scripted ready flag at actor+8D1 beyond the 0xB0 method window.
 uint32_t controllerBytes(uint32_t ctl)const noexcept{
  return ctl==binding_.core+0x30u+0x800u?0xE0u:0xB0u;
 }
 bool independentDonorInput(uint32_t source,uint32_t ctl)const noexcept{
  if(!source)return true; // Scripted controller without an input source.
  const auto overlaps=[source](uint32_t address,uint32_t bytes){
   return source<uint64_t(address)+bytes&&address<uint64_t(source)+0x40u;
  };
  if((source&3u)||overlaps(ctl,controllerBytes(ctl)))return false;
  for(const auto& r:resources_)if(overlaps(r.address,r.size))return false;
  return true;
 }
 bool donorLive()const noexcept{
  if(!donorControllerGeneration_)return true; // Setup has no input exchange.
  uint32_t ctl=0;
  return storage_.Read32(binding_.core+0x354u,ctl)&&ctl==donorController_&&
   storage_.Span(ctl,controllerBytes(ctl))&&lifetime_(ctl,controllerBytes(ctl))==donorControllerGeneration_&&
   (!donorInput_||InputGeneration(donorInput_)==donorInputGeneration_);
 }
  bool attempted_=false,entered_=false,presentationAttempted_=false,
      restored_=false,poisoned_=false;
 struct Resource {uint32_t address,size;uint64_t generation=0;};
 std::array<Resource,9> resources_{{
  {binding_.core,0x5CC0u},{binding_.owner,0x16C0u},
  {binding_.physics,0x2974u},{binding_.npcs,0x8540u},
  {view_.owner,0x16C0u},{view_.actor,0x900u},{view_.input,0x40u},
  {view_.weapons,0x40u},{view_.parts,0x630u}}};
 bool pinned_=false;
  bool owner()const noexcept{return thread_==std::this_thread::get_id();}
 // ActorExchangeKernelIO requires the P1 camera root for writable mapping.
 // During the swap use a separate read-only check, never relax that condition.
 bool resourcesLive()const noexcept{
  if(!owner()||!pinned_||storage_.Scene()!=binding_.scene)return false;
  for(unsigned i=0;i<resources_.size();++i){
   const auto& r=resources_[i];
   if(!storage_.Span(r.address,r.size)||(i>=4&&!storage_.Owns(r.address,r.size))||
      lifetime_(r.address,r.size)!=r.generation)return false;
  }
  return donorLive()&&storage_.Scene()==binding_.scene;
 }
 bool activePlayer()noexcept{
  return owner()&&attempted_&&!poisoned_&&actor_.Entered()&&!actor_.Quarantined()&&
   camera_.Active(cameraIo_)&&resourcesLive()&&camera_.Active(cameraIo_)&&
   retainedRegistrationLive();
 }
 void pinResources()noexcept{
  if(!lifetime_||!binding_.IndependentRoots()||view_.partsBytes!=0x630u||!actorIo_.Live())return;
  for(unsigned i=0;i<resources_.size();++i){
   auto& r=resources_[i];
   if(i>=4){
    if((r.address&15u)||!storage_.Owns(r.address,r.size))return;
    for(unsigned j=0;j<i;++j){
     const auto& other=resources_[j];
     if(r.address<uint64_t(other.address)+other.size&&
        other.address<uint64_t(r.address)+r.size)return;
    }
   }
   r.generation=lifetime_(r.address,r.size);
   if(!r.generation)return;
  }
  pinned_=true;
  pinned_=resourcesLive()&&actorIo_.Live();
 }
 bool match(const OriginalSetupScene& s)const noexcept{
  return owner()&&s.signedEpoch&&
   (!boundEpoch_||(s.signedEpoch==boundEpoch_&&s.peer==boundPeer_))&&
   s.nativeScene==binding_.scene&&s.world==binding_.core&&
   s.p1Actor==binding_.core+0x30u&&s.p1Owner==binding_.owner&&
   s.ownedActor==view_.actor&&s.ownedOwner==view_.owner&&s.peer>=2&&s.peer<=4;
 }
 friend class OriginalHumanControllerSource;
 friend class OriginalHumanPadBinding;
 uint64_t ControllerGeneration(uint32_t ctl)const noexcept{
  uint32_t current=0;
  if(!owner()||!lifetime_||!entered_||!actor_.Entered()||!camera_.Active(cameraIo_)||
     !storage_.Read32(binding_.core+0x354u,current)||current!=ctl||
     !storage_.Span(ctl,controllerBytes(ctl)))return 0;
  return lifetime_(ctl,controllerBytes(ctl));
 }
 uint64_t InputGeneration(uint32_t p)const noexcept{
  return owner()&&lifetime_&&storage_.Span(p,0x40u)?lifetime_(p,0x40u):0;
 }
 bool OwnsHumanInput(uint32_t p)const noexcept{
  return owner()&&p==view_.input&&storage_.Owns(p,0x40u);
 }
 uint32_t* MapOwnedPadWord(uint32_t p)const noexcept{
  return OwnsHumanInput(p)&&InputGeneration(p)&&storage_.Span(p,0x40u)?
   static_cast<uint32_t*>(kernel::HostPtr(p+0xCu)):nullptr;
 }
  uint32_t* MapControllerSource(uint32_t ctl)const noexcept{
   return ControllerGeneration(ctl)?static_cast<uint32_t*>(kernel::HostPtr(ctl+0xA8u)):nullptr;
  }
  bool EnterControllerSource(const OriginalSetupScene& s,uint32_t ctl){
   uint32_t source=0;
   if(!donorControllerGeneration_||!donorLive()||!Read32(ctl+0xA8u,source))return false;
   if(source!=view_.input&&source!=donorInput_)return false;
   if(source!=view_.input)return controllerSource_.Enter(*this,ctl,view_.input);
   // The normal pad controller is embedded in the actor. Its +A8 word
   // may already select the owned input after alias repair; restoring
   // the actor also restores this word from the untouched P1 copy.
   return ctl==donorController_&&ctl==s.p1Actor+0x4F0u&&donorInputGeneration_&&
    InputGeneration(donorInput_)==donorInputGeneration_&&ControllerGeneration(ctl)&&
    actor_.ExchangedWord(ctl+0xA8u);
  }
   struct Registration {
    // The independent SDK arrays use AllocSystem's 16-byte size rounding.
    // Keep the logical count separate for indexing and topology checks.
    static uint32_t ArrayBytes(uint32_t n)noexcept{return (n+15u)&~15u;}
    static bool overlaps(uint32_t a,uint32_t n,uint32_t b,uint32_t m)noexcept{
     return a<uint64_t(b)+m&&b<uint64_t(a)+n;
    }
    bool isolated(const OriginalSetupKernelIO& io)const noexcept{
     // Generation witnesses do not establish that two spans are disjoint.
     const uint32_t starts[]={ai,rows,flags,resource};
     const uint32_t sizes[]={0x22D10u,ArrayBytes(count*4u),ArrayBytes(count),0x70u};
     for(unsigned i=0;i<4;++i){
      for(unsigned j=0;j<i;++j)
       if(overlaps(starts[i],sizes[i],starts[j],sizes[j]))return false;
      for(const auto& block:io.resources_)
       if(overlaps(starts[i],sizes[i],block.address,block.size))return false;
     }
     for(unsigned i=0;i<count;++i)
      if(i!=slot&&objects[i]&&overlaps(objects[i],0x70u,resource,0x70u))return false;
     return true;
    }
    uint32_t ai=0,rows=0,flags=0,count=0,slot=0,resource=0;
    std::array<uint64_t,4> generations{};
    std::array<uint32_t,32> objects{};
    std::array<uint8_t,32> occupancy{};
    bool operator==(const Registration&)const noexcept=default;
    bool Live(const OriginalSetupKernelIO& io)const noexcept{
     return generations==std::array<uint64_t,4>{io.lifetime_(ai,0x22D10u),
       io.lifetime_(rows,ArrayBytes(count*4u)),io.lifetime_(flags,ArrayBytes(count)),io.lifetime_(resource,0x70u)};
    }
   };
   Registration completedRegistration_{};
   enum class SlotState { Pending, Retained, Detached, DetachedLost, Lost };
   SlotState slotState_=SlotState::Pending;
   bool RegistrationLive(const Registration& r,uint32_t expectedActor)const noexcept{
    uint32_t current=0;
    if(!r.Live(*this)||!Read32(0x2D1988u,current)||current!=r.ai||
       !Read32(r.ai+0x22CD0u,current)||current!=r.rows||
       !Read32(r.ai+0x22CD4u,current)||current!=r.flags||
       !Read32(r.ai+0x22CD8u,current)||current!=r.count||
       !Read32(r.resource,current)||current!=0x28F61Cu)return false;
    for(uint32_t i=0;i<r.count;++i){
     uint8_t taken=0;
     if(!Read32(r.rows+i*4u,current)||current!=r.objects[i]||
        (current==r.resource)!=(i==r.slot)||!storage_.Read8(r.flags+i,taken))return false;
     // Only the selected slot may transition, and only on completion.
     if(i==r.slot){
      if(r.occupancy[i]||bool(taken)!=bool(expectedActor))return false;
     }else if(taken!=r.occupancy[i]||(i<r.slot&&!taken))return false;
    }
     if(!Read32(r.resource+0x20u,current)||current!=expectedActor)return false;
    return r.Live(*this);
   }
   // Before completion there is no retained slot. Once setup succeeds,
   // a backlink to the restored P1 actor cannot authorize another frame.
   bool retainedRegistrationLive()noexcept{
    if(!completedRegistration_.resource)return true;
    if(slotState_!=SlotState::Pending&&slotState_!=SlotState::Retained)return false;
    if(RegistrationLive(completedRegistration_,view_.actor))return true;
    // Once a discontinuity is seen, matching addresses cannot establish
    // continuity again. Keep P1 recovery independent of this terminal state.
    slotState_=slotState_==SlotState::Retained&&RegistrationLive(completedRegistration_,0)
      ?SlotState::Detached:SlotState::Lost;
    return false;
   }
   // A provider can detach a retained slot even when it declines the frame.
   // Check after the callback before considering its return value.
   template<class F>bool checkPresentation(F callback){
    bool accepted=false;
    try{accepted=callback();}
    catch(...){
     if(completedRegistration_.resource)slotState_=SlotState::Lost;
     throw;
    }
    if(!resourcesLive()||!actorIo_.Live()){
     if(completedRegistration_.resource)slotState_=SlotState::Lost;
     return false;
    }
    return retainedRegistrationLive()&&accepted;
   }
   bool HasOriginalHumanRegistrationCapacity(Registration& pin)const noexcept{
   // 001E0E40 completes with two registrations. 001899F0 requires
   // a non-null preconstructed kind-2 resource in its own free slot.
   constexpr uint32_t root=0x2D1988u;
   uint32_t ai=0,targets=0,resources=0,occupancy=0,count=0;
    if(!lifetime_||!Read32(root,ai)||(ai&3u)||!storage_.Span(ai,0x22D10u))return false;
    const auto aiGeneration=lifetime_(ai,0x22D10u);
    if(!aiGeneration||!Read32(ai+0xFA8u,targets)||targets==UINT32_MAX||
      !Read32(ai+0x22CD0u,resources)||!Read32(ai+0x22CD4u,occupancy)||
       !Read32(ai+0x22CD8u,count)||!count||count>32u)return false;
     const auto rowBytes=Registration::ArrayBytes(count*4u),flagBytes=Registration::ArrayBytes(count);
     if(((resources|occupancy)&15u)||!storage_.Span(resources,rowBytes)||
        !storage_.Span(occupancy,flagBytes)||
        (resources<uint64_t(occupancy)+flagBytes&&occupancy<uint64_t(resources)+rowBytes))return false;
     const auto rowGeneration=lifetime_(resources,rowBytes);
     const auto flagGeneration=lifetime_(occupancy,flagBytes);
    if(!rowGeneration||!flagGeneration)return false;
   for(uint32_t slot=0;slot<count;++slot){
     uint32_t resource=0;uint8_t taken=1;
    if(!storage_.Read8(occupancy+slot,taken))return false;
    if(taken)continue;
    // Native registration picks the first free flag and dereferences its row.
     if(!Read32(resources+slot*4u,resource)||(resource&3u)||!storage_.Span(resource,0x70u))return false;
      pin={ai,resources,occupancy,count,slot,resource,
           {aiGeneration,rowGeneration,flagGeneration,lifetime_(resource,0x70u)}};
      for(uint32_t i=0;i<count;++i){
       if(!Read32(resources+i*4u,pin.objects[i])||
          !storage_.Read8(occupancy+i,pin.occupancy[i]))return false;
      }
      return pin.generations[3]&&pin.isolated(*this)&&RegistrationLive(pin,0);
   }
   return false;
  }
public:
 OriginalSetupKernelIO(X86Context& ctx,OriginalPlayerStorageKernelIO& storage,
     const OriginalPlayerStorageScene& binding,const OriginalPlayerStorageView& materialized,
     uint64_t(*lifetime)(uint32_t,uint32_t)noexcept,Presentation& presentation)
  :storage_(storage),binding_(binding),view_(materialized),
   actorIo_(storage,binding,materialized.actor,lifetime),
   cameraIo_(storage,binding,materialized.owner,lifetime),
   presentation_(presentation),lifetime_(lifetime),ctx_(ctx){pinResources();}
 uint64_t OriginalScene()const noexcept{return owner()?storage_.Scene():0;}
 bool Read32(uint32_t p,uint32_t& v)const noexcept{return owner()&&storage_.Read32(p,v);}
 uint32_t CorePhase(uint32_t core)const noexcept{
  uint32_t phase=0;return core==binding_.core&&Read32(core+0x5AE0u,phase)?phase:0;
 }
 bool OwnsMaterializedActor(uint32_t p,uint32_t n)const noexcept{
  return owner()&&p==view_.actor&&storage_.OwnsActor(p,n);
 }
 bool OwnsOriginalCamera(uint32_t p,uint32_t n)const noexcept{
  return owner()&&p==view_.owner&&n==0x16C0u&&storage_.Owns(p,n);
 }
private:
 // The selector is actor+324 (core+354). An embedded controller must
 // exchange as a whole; a protected world link cannot follow the player.
 bool controllerExchangeReady(uint32_t ctl)const noexcept{
  uint32_t selected=0;
  if(!actor_.Ready()||actor_.ProtectedWord(0x324u)||
     !storage_.Read32(view_.actor+0x324u,selected)||selected!=ctl||
     (ctl&3u)||!donorLive())return false;
  const auto offset=ctl-(binding_.core+0x30u);
  if(offset==0x4F0u||offset==0x800u){
   for(uint32_t i=0;i<controllerBytes(ctl);i+=4u)
    if(actor_.ProtectedWord(offset+i))return false;
   return true;
  }
  // An independently tracked external controller cannot alias scene or
  // player storage. Never infer its generation from the enclosing core.
  for(const auto& r:resources_)
   if(ctl<uint64_t(r.address)+r.size&&r.address<uint64_t(ctl)+0xB0u)return false;
  return true;
 }
 bool EnterContext(const OriginalSetupScene s,bool human){
  if(!match(s)||attempted_||poisoned_||!resourcesLive()||!actorIo_.Live())return false;
  if((!human&&completedRegistration_.resource)||!retainedRegistrationLive())return false;
  // One materialized actor per signed lane for this adapter's lifetime.
  // Pin before provider callbacks, including those requiring partial recovery.
  boundEpoch_=s.signedEpoch;boundPeer_=s.peer;
  attempted_=true;restored_=false;
  donorControllerGeneration_=donorInputGeneration_=0;
  donorController_=donorInput_=0;
  uint32_t ctl=0,source=0,firstPad=0,extraPad=0;
   if(!checkPresentation([&]{return presentation_.CanEnterOriginal(s);}))return false;
  if(human){
   if(!Read32(binding_.core+0x354u,ctl)||!storage_.Span(ctl,controllerBytes(ctl))||
       !Read32(ctl+0xA8u,source)||!independentDonorInput(source,ctl))return false;
    donorController_=ctl;
    donorControllerGeneration_=lifetime_(ctl,controllerBytes(ctl));
    donorInput_=source;
    donorInputGeneration_=source?InputGeneration(source):0;
     if(!donorControllerGeneration_||(source&&!donorInputGeneration_)||
       !donorLive()||!padBinding_.Bind(*this,view_.input,s.peer)||
       !padBinding_.Resolve(*this,view_.input,s.peer,firstPad,extraPad))return false;
  }
  if(!resourcesLive()||!actor_.Prepare(actorIo_,binding_,view_.actor)||!resourcesLive())return false;
  if(human&&!controllerExchangeReady(ctl))return false;
  if(source){
   if(!actor_.EnterActorOnly(actorIo_,source,view_.input,firstPad,extraPad))return false;
  }else if(!actor_.EnterActorOnly(actorIo_))return false;
  if(!resourcesLive()||!camera_.Enter(cameraIo_,binding_.scene,binding_.owner,view_.owner)||
     !activePlayer())return false;
  presentationAttempted_=true;
   if(!presentation_.EnterOriginal(s)||!activePlayer()||
      !presentation_.OriginalContextActive(s)||!activePlayer())return false;
  entered_=true;return true;
 }
public:
 bool EnterOwnedOriginalContext(const OriginalSetupScene& s){return EnterContext(s,false);}
 bool EnterOwnedOriginalHumanContext(const OriginalSetupScene& s){return EnterContext(s,true);}
  bool GuestSetup1E0E40(uint32_t world,uint32_t eax,uint32_t& result){
    if(!owner()||!entered_||completedRegistration_.resource||!activePlayer()||
      world!=binding_.core||eax||!dispatch::Find(0x1E0E40u))return false;
   X86Context call=ctx_;
   call.eax=0;call.edx=world;call.ecx=call.ebx=call.esi=call.edi=0;
   constexpr uint32_t modelBytes=0x200u;
   const auto primaryModel=binding_.npcs+0x7A20u;
   const auto ownedModel=view_.parts+0x430u;
   const auto actor=binding_.core+0x30u;
   uint32_t model=0, phase=0;
   std::array<uint8_t,modelBytes> before{},after{};
   if(!Read32(actor+0x8E4u,phase))return false;
   // 001DEC70 returns before the registration calls in phases 1, 2 and 3.
   // The known final phase 0x1C can register once; reject completed phase 0x37.
   const bool finalPhase=phase==0x1Cu;
   if(phase!=1u&&phase!=2u&&phase!=3u&&!finalPhase)return false;
    Registration pin{};
    if(finalPhase&&!HasOriginalHumanRegistrationCapacity(pin))return false;
   if(!Read32(actor+0x320u,model)||model!=ownedModel||
      !storage_.Owns(view_.parts,0x630u)||!lifetime_||!lifetime_(binding_.npcs,0x8540u)||
      !storage_.CopyGuest(primaryModel,before.data(),before.size()))return false;
   OriginalSetupModelRoute route(finalPhase?actor:0u,primaryModel,ownedModel);
    Registration checked{};
    if(!route.Armed()||!activePlayer()||
       (finalPhase&&(!HasOriginalHumanRegistrationCapacity(checked)||checked!=pin)))return false;
   result=kernel::CallGuest(call,0x1E0E40u,{});
    const auto completion=result&255u;
    const bool completed=completion==1u;
     const bool valid=completion<=1u&&activePlayer()&&(!finalPhase||RegistrationLive(pin,completed?actor:0u))&&
     (!completed||(finalPhase&&Read32(actor+0x8E4u,phase)&&phase==0x37u))&&
     route.UseCount()==unsigned(completed)&&
    Read32(actor+0x320u,model)&&model==ownedModel&&
    storage_.CopyGuest(primaryModel,after.data(),after.size())&&before==after&&activePlayer();
   if(valid&&completed)completedRegistration_=pin;
   return valid;
 }
 // Original human-only update ABI from pinned PC black_p2_update.
 // No world/AI step. A real provider must prove input and interaction
 // ownership, physics proxy and complete scene context before calls.
 bool ReadyForOriginalHumanUpdate(const OriginalSetupScene s,uint32_t frame){
   return match(s)&&frame&&FullP1Restored(s)&&
     checkPresentation([&]{return presentation_.ReadyForHumanFrame(s,frame);})&&
     restored_&&!attempted_&&!poisoned_;
 }
  bool CallOriginalHumanUpdate(const OriginalSetupScene s,uint32_t frame){
   uint32_t ctl=0,source=0,dt=0,cv=0,av=0,cf=0,af=0,post=0;
   if(!match(s)||!frame||poisoned_||OriginalHumanUpdateDispatch::activeActor_||
      !entered_||!activePlayer()||
     !presentation_.OriginalContextActive(s)||!activePlayer()||
     !Read32(binding_.core+0x354u,ctl)||!storage_.Span(ctl,controllerBytes(ctl))||
     !Read32(binding_.core+0x1Cu,dt)||!Read32(ctl,cv)||
     !Read32(s.p1Actor,av)||av!=0x28CFE0u||
     !storage_.Span(cv,4u)||!storage_.Span(av,0x14u)||
     !Read32(cv,cf)||!Read32(av,af)||!Read32(av+0x10u,post)||
     post!=0x1E5FA0u||!dispatch::Find(cf)||!dispatch::Find(af)||
     !dispatch::Find(post))return false;
    const auto controllerGeneration=ControllerGeneration(ctl);
    if(!controllerGeneration||!padBinding_.Active(*this,view_.input,s.peer)||
      !EnterControllerSource(s,ctl)||
     !Read32(ctl+0xA8u,source)||
     !presentation_.OriginalHumanInputActive(s,frame,ctl,source)||
     !activePlayer())return false;
    // Controller callbacks can retire a binding before the next virtual call.
    // Embedded sources are restored with the actor, outside controllerSource_.
    const auto current=[&]{
     uint32_t actual=0,table=0,method=0,tail=0;
     if(!activePlayer()||!presentation_.OriginalContextActive(s)||!activePlayer()||
        !padBinding_.Active(*this,view_.input,s.peer)||
        ControllerGeneration(ctl)!=controllerGeneration||
        !Read32(s.p1Actor,table)||table!=av||!Read32(av,method)||method!=af||
        !Read32(av+0x10u,tail)||tail!=post||!Read32(ctl,table)||table!=cv||
        !Read32(cv,method)||method!=cf)return false;
     if(controllerSource_.Entered()){
      if(!controllerSource_.Active(*this,ctl,view_.input,source))return false;
     }else if(source!=view_.input||!Read32(ctl+0xA8u,actual)||actual!=source||
              !donorInputGeneration_||InputGeneration(donorInput_)!=donorInputGeneration_||
              !actor_.ExchangedWord(ctl+0xA8u))return false;
     return ControllerGeneration(ctl)==controllerGeneration&&activePlayer();
    };
    if(!current())return false;
    // Exact thiscall ABI: controller receives ESI=actor; actor methods
   // receive dt bits on the stack. All calls isolate original CPU context.
   const OriginalHumanUpdateDispatch humanDispatch(s.p1Actor);
   X86Context c=ctx_;
  c.eax=c.edx=c.ebx=c.edi=0;c.ecx=ctl;c.esi=s.p1Actor;
   (void)kernel::CallGuest(c,cf,{});
   if(!current())return false;
  c=ctx_;c.eax=c.edx=c.ebx=c.esi=c.edi=0;c.ecx=s.p1Actor;
   (void)kernel::CallGuest(c,af,{dt});
   if(!current())return false;
  c=ctx_;c.eax=c.edx=c.ebx=c.esi=c.edi=0;c.ecx=s.p1Actor;
  (void)kernel::CallGuest(c,post,{dt});
  // Original FX aging and use/pickup context are part of the provider,
  // not new bot AI logic. Do not mark a human frame complete without them.
   return current()&&presentation_.FinishOriginalHumanFrame(s,frame)&&current();
 }
 bool RestoreOriginalP1(const OriginalSetupScene s){
  if(!match(s)||!attempted_||poisoned_)return false;
  // Loss of any allocation forbids success. Still run each independently
  // guarded recovery once so an intact P1 camera can be restored.
  bool ok=resourcesLive();
  // Try each applicable restoration exactly once, even after a failed or
  // throwing presentation restore. Never attempt the setup call again.
  if(controllerSource_.Entered()){
   try{if(!controllerSource_.Restore(*this))ok=false;}catch(...){ok=false;}
  }
  if(controllerSource_.Quarantined()||padBinding_.Quarantined())ok=false;
  if(presentationAttempted_){
   try{if(!presentation_.RestoreOriginal(s))ok=false;}catch(...){ok=false;}
  }
  if(camera_.Entered()&&!camera_.Restore(cameraIo_))ok=false;
  if(actor_.Entered()&&!actor_.RestoreActorOnly(actorIo_))ok=false;
  attempted_=entered_=presentationAttempted_=false;
   restored_=ok&&!actor_.Quarantined()&&!camera_.Quarantined()&&
    resourcesLive()&&actorIo_.Live()&&!actor_.Entered()&&!camera_.Entered();
  poisoned_=!restored_;return restored_;
 }
 bool FullP1Restored(const OriginalSetupScene s){
  const bool ok=match(s)&&restored_&&!poisoned_&&!controllerSource_.Entered()&&
    !controllerSource_.Quarantined()&&resourcesLive()&&actorIo_.Live()&&
     retainedRegistrationLive()&&checkPresentation([&]{return presentation_.OriginalP1Restored(s);});
  if(ok&&completedRegistration_.resource)slotState_=SlotState::Retained;
  return ok;
 }
 // Historical observation only. A free flag and null backlink do not
 // prove target, motion or proxy retirement and never authorize a free.
 bool ObservedRegistrationDetach(const OriginalSetupScene s)const noexcept{
  return match(s)&&(slotState_==SlotState::Detached||slotState_==SlotState::DetachedLost);
 }
 // Work48 found an actor backlink in an inactive target row. Inspect every
 // target and proxy backlink regardless of occupancy. This bounded survey
 // cannot see solver, motion or other references and grants no release rights.
 struct DetachedActorLinks {
  bool observed=false;
  unsigned targets=0,proxies=0;
 };
 DetachedActorLinks InspectDetachedActorLinks(const OriginalSetupScene s)noexcept{
  if(!match(s)||slotState_!=SlotState::Detached)return {};
  const auto current=[&]{
   if(restored_&&!attempted_&&!poisoned_&&resourcesLive()&&actorIo_.Live()&&
      RegistrationLive(completedRegistration_,0))return true;
   // Preserve the historical detach but never resume its survey after reuse.
   slotState_=SlotState::DetachedLost;
   return false;
  };
  if(!current())return {};
  std::array<uint32_t,52> first{};
  DetachedActorLinks result;
  for(unsigned pass=0;pass<2;++pass){
   for(unsigned i=0;i<first.size();++i){
    const auto address=i<32?completedRegistration_.ai+0xFACu+i*12u+8u:
     binding_.physics+0x2320u+(i-32u)*0x50u+0x30u;
    uint32_t value=0;
    if(!Read32(address,value)){current();return {};}
    if(pass){
     if(first[i]!=value){current();return {};}
    }else{
     first[i]=value;
     if(value>=view_.actor&&value-view_.actor<0x900u){
      if(i<32)++result.targets;
      else ++result.proxies;
     }
    }
   }
   if(!current())return {};
  }
  result.observed=true;
  return result;
 }
};
}
