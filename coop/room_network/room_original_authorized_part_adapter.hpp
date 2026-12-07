// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_original_guest_host_object_contract.hpp"

namespace blackcoop {
// The caller holds the existing publication generation lease. The local
// predicate must be read-only (no JNI) and pin the signed scene and observed
// lifecycle boundaries. A false result is uncertain, never a retry permit.
template<class LocalCurrent,class Sample,class Write>
bool RunOriginalPartDepletionWithLocalScope(const OriginalUnitPropPartSample& before,
     LocalCurrent&& current,Sample&& sample,Write&& write){
 OriginalUnitPropPartSample live{},after{};
 if(!current()||!sample(live)||live!=before||!current())return false;
 write(live);
 return current()&&sample(after)&&IsOriginalPartDepletion(live,after)&&current();
}

// NativeIO owns publication lifetime ONLY within its sample/write methods.
// Authority may invoke JNI; it must never be invoked under that native lease.
// This adapter does not enable a writer or establish engine lifetime safety.
template<class NativeIO,class Authority>
class OriginalAuthorizedPartAdapter final {
 NativeIO& native_;
 Authority& authority_;
public:
 OriginalAuthorizedPartAdapter(NativeIO& native,Authority& authority)
     :native_(native),authority_(authority){}
 uint64_t OriginalScene()const{return native_.OriginalScene();}
 bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,
                               const OriginalHostObjectEvent& event){
  // The synchronous Java check may consume native scene freshness or
  // observe a replacement local launch. Never carry the pre-JNI native
  // admission across it. No native publication lease is held here.
  return native_.CurrentOriginalPartEvent(key,event)&&
         authority_(key,event.sequence)&&
         native_.CurrentOriginalPartEvent(key,event);
 }
 bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,
                         OriginalUnitPropPartSample& sample){
  return native_.SampleOriginalPart(key,index,sample);
 }
 bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& match,
     const OriginalHostObjectEvent& event,const OriginalUnitPropKey& key,
     const OriginalUnitPropPartSample& live){
  if constexpr(requires {native_.ConfirmNaturallyDepletedPart(match,event,key,live);})
   return native_.ConfirmNaturallyDepletedPart(match,event,key,live);
  return false;
 }
 bool DepleteOriginalPart(const OriginalUnitPropKey& key,
                          const OriginalUnitPropPartSample& before){
  return native_.DepleteOriginalPart(key,before);
 }
 // This composition deliberately supports parts only, not whole objects.
 bool ResolveOriginalObject(uint64_t,uint8_t,uint32_t&,uint64_t&){return false;}
 bool StillOwnsOriginalObject(uint64_t,uint8_t,uint32_t,uint64_t){return false;}
 bool ApplyOriginalHostState(uint32_t,uint8_t,uint8_t){return false;}
 bool VerifyOriginalHostState(uint32_t,uint8_t,uint8_t){return false;}
};
}
