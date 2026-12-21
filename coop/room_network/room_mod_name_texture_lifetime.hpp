// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_name_texture_slots.hpp"
#include <optional>

namespace blackcoop {
// All calls are serialized by the original D3D lock. Ownership is captured
// only at the successfully initialized process-lifetime backend, before any
// original Clear/Draw/Copy/Present. No late allocation fallback.
// Present notification is deliberately O(1): do not wait in every Swap,
// particularly when no name is requested.
template<class Slots=ModNameTextureSlots>
class ModNameTextureLifetime {
  std::optional<Slots> slots_;
  gpu::Backend* backend_=nullptr;
  std::thread::id owner_{};
  bool attempted_=false,ready_=false,pendingPresent_=false;
  bool matches(gpu::Backend& b)const noexcept{
    return ready_&&backend_==&b&&owner_==std::this_thread::get_id();
  }
public:
  ModNameTextureLifetime()=default;
  ModNameTextureLifetime(const ModNameTextureLifetime&)=delete;
  ModNameTextureLifetime& operator=(const ModNameTextureLifetime&)=delete;
  bool ReserveAtBackendInit(gpu::Backend& b)noexcept{
    if(attempted_)return matches(b);
    attempted_=true;backend_=&b;owner_=std::this_thread::get_id();
    try{
      slots_.emplace(b);
      ready_=slots_->ReserveBeforeFirstDraw(b);
      return ready_;
    }catch(...){return false;}
  }
  void ObserveSubmittedPresent(gpu::Backend& b)noexcept{
    if(matches(b))pendingPresent_=true;
  }
  bool Acquire(gpu::Backend& b,size_t slot,const ModNameTexture& t,uint32_t& header,
               bool singleLabel=false)noexcept{
    if(!matches(b))return false;
    try{
      // A single unchanged label needs no write. Consume the pending
      // boundary on reuse so it cannot later authorize a same-frame
      // overwrite. Keep multi-label batches on the normal fence path.
      if(pendingPresent_){
        if(singleLabel&&slots_->ReuseUnchanged(b,slot,t,header)){
          pendingPresent_=false;return true;
        }
        if(!slots_->ConfirmSubmittedPresent(b))return false;
        pendingPresent_=false;
      }
      return slots_->Acquire(b,slot,t,header);
    }catch(...){return false;}
  }
};
inline ModNameTextureLifetime<>& OriginalModNameTextures(){
  static ModNameTextureLifetime<> lifetime;
  return lifetime;
}
} // namespace blackcoop
