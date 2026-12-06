// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Host-authenticated 2–4 human mission0/stage1 START -> genuine BLACK
// frontend page/confirm actions. Never fakes game-loaded or AI sync.
#pragma once
#include <cstdint>
#include <thread>
#include "room_original_guest_prepared_story_contract.hpp"
namespace blackcoop {
struct OriginalFirstStageMenuIntent {
 uint32_t epoch=0,revision=0,tokenHi=0,tokenLo=0;
 uint8_t self=0;
 bool valid()const noexcept{
  return epoch&&revision&&(tokenHi||tokenLo)&&(self>=1&&self<=4);
 }
 bool same(const OriginalFirstStageMenuIntent& x)const noexcept{
  return epoch==x.epoch&&revision==x.revision&&
   tokenHi==x.tokenHi&&tokenLo==x.tokenLo&&self==x.self;
 }
};
enum class OriginalFirstStageMenuPage:uint8_t{
 Untrusted,TitleInitial,TitleProgress,Options,Difficulty
};
enum class OriginalFirstStageMenuAction:uint8_t{
 None,RequestDifficulty,PressConfirm
};
class OriginalFirstStageAutoMenuGate final {
 OriginalFirstStageMenuIntent intent_{};
 bool pageRequested_=false,confirmSent_=false;
 std::thread::id owner_{};
 bool owned_=false;
public:
 void Reset()noexcept{
  if(owned_&&owner_!=std::this_thread::get_id())return;
   // Transient frontend/JNI loss cannot make the same signed START fire again.
   if(!confirmSent_){intent_={};pageRequested_=false;}
 }
 // Non-consuming decision: the witness may revalidate the authenticated
 // plan and stock menu before committing a request or CONFIRM.
 OriginalFirstStageMenuAction Preview(
  const OriginalFirstStageMenuIntent& in,
  OriginalFirstStageMenuPage page,bool stableFrontEnd,bool menuIdle,
  bool inputReady)const noexcept{
  if((owned_&&owner_!=std::this_thread::get_id())||!in.valid()||
     !stableFrontEnd||!menuIdle)return OriginalFirstStageMenuAction::None;
  const bool same=intent_.same(in);
  if(same&&confirmSent_)return OriginalFirstStageMenuAction::None;
  if(page==OriginalFirstStageMenuPage::Difficulty)
   return inputReady?OriginalFirstStageMenuAction::PressConfirm:OriginalFirstStageMenuAction::None;
  if((!same||!pageRequested_)&&
     (page==OriginalFirstStageMenuPage::TitleInitial||
      page==OriginalFirstStageMenuPage::TitleProgress||
      page==OriginalFirstStageMenuPage::Options))
   return OriginalFirstStageMenuAction::RequestDifficulty;
  return OriginalFirstStageMenuAction::None;
 }
 OriginalFirstStageMenuAction Observe(
  const OriginalFirstStageMenuIntent& in,
  OriginalFirstStageMenuPage page,bool stableFrontEnd,bool menuIdle,
  bool inputReady)noexcept{
  if(owned_&&owner_!=std::this_thread::get_id())
   return OriginalFirstStageMenuAction::None;
  if(!in.valid()){Reset();return OriginalFirstStageMenuAction::None;}
  if(!owned_){owned_=true;owner_=std::this_thread::get_id();}
  if(!intent_.same(in)){
   intent_=in;pageRequested_=confirmSent_=false;
  }
  const auto action=Preview(in,page,stableFrontEnd,menuIdle,inputReady);
  if(action==OriginalFirstStageMenuAction::PressConfirm)confirmSent_=true;
  else if(action==OriginalFirstStageMenuAction::RequestDifficulty)pageRequested_=true;
  return action;
 }
};
// Later-mission permission is for the stock Continue menu action only.
inline bool SameLaterMissionMenuTicket(const OriginalGuestPreparedStory& a,
                                       const OriginalGuestPreparedStory& b)noexcept{
 return a.sceneEpoch==b.sceneEpoch&&a.revision==b.revision&&a.tokenHi==b.tokenHi&&
        a.tokenLo==b.tokenLo&&a.mission==b.mission&&a.stage==b.stage&&
        a.selfSlot==b.selfSlot&&a.participants==b.participants;
}
class OriginalLaterMissionContinueGate final {
 OriginalGuestPreparedStory used_{};
 std::thread::id owner_{};
public:
 bool CanContinue(const OriginalGuestPreparedStory& p)const noexcept{
  return p.sceneEpoch&&p.revision&&(p.tokenHi||p.tokenLo)&&
     !(p.tokenHi&0x80000000u)&&p.mission>=1&&p.mission<=7&&p.stage<=15&&
     p.selfSlot>=2&&p.selfSlot<=4&&
     (p.participants==3||p.participants==7||p.participants==15)&&
     (p.participants&(1u<<(p.selfSlot-1)))&&
     (owner_==std::thread::id{}||owner_==std::this_thread::get_id())&&
     !SameLaterMissionMenuTicket(used_,p);
 }
 bool Consume(const OriginalGuestPreparedStory& p)noexcept{
  if(!CanContinue(p))return false;
  owner_=std::this_thread::get_id();used_=p;return true;
 }
};
}
