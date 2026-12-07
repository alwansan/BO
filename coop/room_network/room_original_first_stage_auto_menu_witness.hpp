// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Based on SAME original XBE, MIT PC black_native_menu.inc bnm_page()
// (request page by +0x3820/0x3884), original BLACK menu input kConfirm.
// Actual menu input is issued only from the original ExitMenu cursor hook.
// Never force stage READY, create a player, or bypass original save checks.
#pragma once
#include "coop/original_first_stage_auto_menu_contract.hpp"
#include "coop/room_original_guest_prepared_story_witness.hpp"
#include "coop/room_world_tick.hpp"
#include "game/layout.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <jni.h>
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace blackcoop {
inline OriginalFirstStageAutoMenuGate& FirstStageAutoMenu()noexcept{
 static OriginalFirstStageAutoMenuGate gate;return gate;
}
inline bool OriginalUiSpan(uint32_t at,uint32_t size)noexcept{
 if(at<0x10000u||!size||
    static_cast<uint64_t>(at)+size>0xffffffffull)return false;
 const uint64_t first=static_cast<uint64_t>(at)&~uint64_t(0xFFF);
 const uint64_t last=(static_cast<uint64_t>(at)+size-1u)&~uint64_t(0xFFF);
 for(uint64_t page=first;page<=last;page+=0x1000u)
  if(!mem::IsCommitted(static_cast<uint32_t>(page)))return false;
 return true;
}
inline OriginalFirstStageMenuPage OriginalUiPage(const char* p)noexcept{
 if(!p)return OriginalFirstStageMenuPage::Untrusted;
 auto prefix=[&](const char* name)noexcept{
  for(size_t i=0;name[i];i++){
   unsigned char a=static_cast<unsigned char>(p[i]);
   unsigned char b=static_cast<unsigned char>(name[i]);
   if(a>='A'&&a<='Z')a=static_cast<unsigned char>(a+32);
   if(b>='A'&&b<='Z')b=static_cast<unsigned char>(b+32);
   if(a!=b)return false;
  }
  return true;
 };
 if(prefix("blacktitlemenu2"))return OriginalFirstStageMenuPage::TitleInitial;
 if(prefix("blacktitlemenu"))return OriginalFirstStageMenuPage::TitleProgress;
 if(prefix("OptionsMenuXbox"))return OriginalFirstStageMenuPage::Options;
 if(prefix("Difficulty"))return OriginalFirstStageMenuPage::Difficulty;
 return OriginalFirstStageMenuPage::Untrusted;
}
inline std::array<jint,8> ReadOriginalFirstStageMenuFrame()noexcept{
 std::array<jint,8> frame{};
 JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env)return frame;
 jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
 if(!activity)return frame;
 jclass cls=env->GetObjectClass(activity);
 if(!cls){
  if(env->ExceptionCheck())env->ExceptionClear();
  env->DeleteLocalRef(activity);return frame;
 }
 jmethodID method=env->GetMethodID(cls,
  "coopPollFirstStageAutoMenuPlanFromOriginalFrontend","()[I");
 if(env->ExceptionCheck()){env->ExceptionClear();method=nullptr;}
 if(method){
  jobject response=env->CallObjectMethod(activity,method);
  if(env->ExceptionCheck())env->ExceptionClear();
  else if(response){
   jintArray arr=static_cast<jintArray>(response);
   jsize n=env->GetArrayLength(arr);
   if(env->ExceptionCheck())env->ExceptionClear();
   else if(n==8){
    env->GetIntArrayRegion(arr,0,8,frame.data());
    if(env->ExceptionCheck()){
     env->ExceptionClear();frame={};
    }
   }
   env->DeleteLocalRef(response);
  }
 }
 env->DeleteLocalRef(cls);env->DeleteLocalRef(activity);
 return frame;
}
inline void ObserveOriginalFirstStageAutoMenu(X86Context& ctx)noexcept{
 static uint64_t lastPoll=0;
 const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());
 if(lastPoll&&now>=lastPoll&&now-lastPoll<150)return;
 lastPoll=now;
 const auto frame=ReadOriginalFirstStageMenuFrame();
 OriginalFirstStageMenuIntent plan{};
 if(frame[0]>0&&frame[1]==0&&frame[2]==1&&frame[3]>0&&
    (frame[4]!=0||frame[5]!=0)&&
    (frame[6]>=1&&frame[6]<=4)&&
    (frame[7]==3||frame[7]==7||frame[7]==15)&&
    (frame[7]&(1<<(frame[6]-1))))
  plan={static_cast<uint32_t>(frame[0]),
        static_cast<uint32_t>(frame[3]),
        static_cast<uint32_t>(frame[4]),
        static_cast<uint32_t>(frame[5]),
        static_cast<uint8_t>(frame[6])};
 // Read the actual stock menu context both before and after the final
 // authenticated plan read. A changed UI, pending transition or ordinary
 // input cannot borrow the first observation.
 struct MenuSample {
  uint32_t game=0,ui=0;
  OriginalFirstStageMenuPage page=OriginalFirstStageMenuPage::Untrusted;
  bool idle=false,inputReady=false;
 };
 const auto readMenu=[&](MenuSample& out)noexcept{
  const uint32_t game=OriginalUiSpan(layout::kGame,4)?kernel::R32(layout::kGame):0u;
  const uint32_t ui=OriginalUiSpan(layout::kUi,4)?kernel::R32(layout::kUi):0u;
  if(!game||!ui||ctx.ebp!=ui||
     uint64_t(game)+layout::kFrontEnd+layout::kUiReady>0xffffffffull||
     uint64_t(ui)+layout::kUiReady>0xffffffffull||
     !OriginalUiSpan(game+layout::kGameState,4u)||
     kernel::R32(game+layout::kGameState)!=game+layout::kFrontEnd||
     !OriginalUiSpan(ui+layout::kPageReady,4u)||
     !OriginalUiSpan(ui+layout::kPageName,0x54u)||
     !OriginalUiSpan(ui+layout::kPageLeaving,4u)||
     !OriginalUiSpan(ui+layout::kPageAsked,4u)||
     !OriginalUiSpan(ui+layout::kUiReady,1u)||
     !OriginalUiSpan(ui+layout::kInputOn,2u)||
     !OriginalUiSpan(ui+layout::kMenuInput,4u))return false;
  out={game,ui,OriginalUiPage(static_cast<const char*>(kernel::HostPtr(ui+layout::kPageName))),
       kernel::R32(ui+layout::kPageReady)==layout::kPageRunning&&
       kernel::R32(ui+layout::kPageLeaving)==0u&&kernel::R32(ui+layout::kPageAsked)!=1u&&
       kernel::R32(ui+layout::kMenuInput)==layout::kNoInput,
       layout::InputTaken(ui)};
  // Even a page request (which does not require InputTaken) must yield
  // to a pending ordinary input. The stock Tick immediately follows us.
  return true;
 };
 MenuSample initial{};
 if(!readMenu(initial)){FirstStageAutoMenu().Reset();return;}
 const auto proposed=FirstStageAutoMenu().Preview(
     plan,initial.page,true,initial.idle,initial.inputReady);
 if(proposed==OriginalFirstStageMenuAction::None){
  FirstStageAutoMenu().Observe(plan,initial.page,true,initial.idle,initial.inputReady);
  return;
 }
 // Compare every word, including the participant mask. A new ticket is
 // considered on the next normal frontend tick, never substituted here.
 if(ReadOriginalFirstStageMenuFrame()!=frame)return;
 MenuSample current{};
 if(!readMenu(current)||current.game!=initial.game||current.ui!=initial.ui||
    current.page!=initial.page||
    FirstStageAutoMenu().Preview(plan,current.page,true,current.idle,current.inputReady)!=proposed)
  return;
 const uint32_t ui=current.ui;
 if(proposed==OriginalFirstStageMenuAction::RequestDifficulty&&
    !OriginalUiSpan(ui+layout::kTargetPage,0x20u))return;
 const auto action=FirstStageAutoMenu().Observe(
     plan,current.page,true,current.idle,current.inputReady);
 if(action==OriginalFirstStageMenuAction::RequestDifficulty){
  char* at=static_cast<char*>(
   kernel::HostPtr(ui+layout::kTargetPage));
  std::memset(at,0,0x20u);
  std::memcpy(at,"Difficulty",10u);
  kernel::W32(ui+layout::kPageAsked,1u);
  SendSafeWorldCodeToAndroid(92);
 }else if(action==OriginalFirstStageMenuAction::PressConfirm){
  kernel::W32(ui+layout::kMenuInput,layout::kInputConfirm);
  SendSafeWorldCodeToAndroid(93);
 }
}
// Android difficulty.cpp:1-5,17-31: native mission unlock bytes. Never
// alter them, assume selected difficulty, or infer mission completion.
inline bool OriginalLaterMissionOpen(uint8_t mission)noexcept{
 if(mission<1||mission>7)return false;
 for(uint32_t d=0;d<4;d++){
  const uint32_t at=0x2D0D9Eu+d*0x100u+mission*0x20u;
  if(OriginalUiSpan(at,1)&&kernel::G<uint8_t>(at)==1)return true;
 }
 return false;
}
template<class FocusedStockContinue>
inline void ObserveOriginalLaterMissionContinue(X86Context& ctx,
                                      FocusedStockContinue focused)noexcept{
 static OriginalLaterMissionContinueGate gate;
 static uint64_t lastCheck=0;
 const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());
 if(lastCheck&&now>=lastCheck&&now-lastCheck<150)return;
 lastCheck=now;
 OriginalGuestPreparedStory proposed{};
 if(!GuestOriginalFrontendPrepare().Fresh(now,proposed)||
    !gate.CanContinue(proposed)||!OriginalLaterMissionOpen(proposed.mission))return;
 uint32_t expectedGame=0,expectedUi=0;
 // A different, individually valid frontend cannot inherit the stock
 // Continue decision made for the first game/UI identity.
 auto ready=[&](bool capture=false)noexcept{
  if(!OriginalUiSpan(layout::kGame,4)||!OriginalUiSpan(layout::kUi,4))return false;
  const uint32_t game=kernel::R32(layout::kGame),ui=kernel::R32(layout::kUi);
  if(!game||!ui||ctx.ebp!=ui||
     uint64_t(game)+layout::kGameState+4>0xffffffffull||
     uint64_t(ui)+layout::kUiReady+1>0xffffffffull||
     !OriginalUiSpan(game+layout::kGameState,4)||
     kernel::R32(game+layout::kGameState)!=game+layout::kFrontEnd||
     !OriginalUiSpan(ui+layout::kPageReady,4)||
     !OriginalUiSpan(ui+layout::kPageName,0x54u)||
     !OriginalUiSpan(ui+layout::kPageLeaving,4)||
     !OriginalUiSpan(ui+layout::kUiReady,1)||
     !OriginalUiSpan(ui+layout::kInputOn,2)||
     !OriginalUiSpan(ui+layout::kMenuInput,4))return false;
  if(!capture&&(game!=expectedGame||ui!=expectedUi))return false;
  const bool eligible=OriginalUiPage(static_cast<const char*>(kernel::HostPtr(ui+layout::kPageName)))==
            OriginalFirstStageMenuPage::TitleProgress&&
     kernel::R32(ui+layout::kPageReady)==layout::kPageRunning&&
     kernel::R32(ui+layout::kPageLeaving)==0&&
     kernel::R32(ui+layout::kPageAsked)!=1&&layout::InputTaken(ui)&&
     kernel::R32(ui+layout::kMenuInput)==layout::kNoInput;
  if(eligible&&capture){expectedGame=game;expectedUi=ui;}
  return eligible;
 };
 if(!ready(true)||!focused())return;
 // Re-read the exact authenticated facade after stock focus validation.
 // A late replacement cannot authorize this action.
 if(!ObserveOriginalGuestPreparedStoryFrontend(0,true))return;
 OriginalGuestPreparedStory current{};
 if(!GuestOriginalFrontendPrepare().Fresh(static_cast<uint64_t>(SDL_GetTicks()),current)||
    !SameLaterMissionMenuTicket(proposed,current)||!ready()||
    !OriginalLaterMissionOpen(current.mission))return;
 // The original stock focus can change during the authenticated read.
 // Check the same live Flash root and stock Continue again, then preserve
 // any ordinary input/page transition observed during that final lookup.
 // Focus lookup may also span a local unlock change. Recheck the stock
 // permission after it, before consuming the one-shot signed ticket.
 if(!focused()||!ready()||!OriginalLaterMissionOpen(current.mission)||
    !gate.Consume(current))return;
 kernel::W32(ctx.ebp+layout::kMenuInput,layout::kInputConfirm);
}
}
