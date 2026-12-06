// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_name_texture.hpp"
#include "room_mod_placeholder_upload_kernel.hpp"

namespace blackcoop {
using ModNameVertexUploadKernel=ModVertexUploadKernel<sizeof(ModNameVertex)*6,3>;
// The texture header must come from the process-owned fixed-slot lifetime.
// Vertex storage is independently fenced/quarantined; never borrow a
// body's vertex allocation or mutate the original D3D state.
template<class IO,class Scope>
ModPlaceholderSubmitResult SubmitModNameQuad(gpu::Backend& backend,IO& io,
    const ModNameQuad& quad,uint32_t texture,Scope scope){
  ModPlaceholderLease lease{};
  bool allocated=false,mayBeQueued=false;
  try{
    if(!texture||quad.state.vs_handle!=0x142u||quad.state.vs||quad.state.ps)
      return ModPlaceholderSubmitResult::Rejected;
    for(const auto& stream:quad.state.streams)
      if(stream.vb||stream.stride)return ModPlaceholderSubmitResult::Rejected;
    for(auto bound:quad.state.textures)
      if(bound)return ModPlaceholderSubmitResult::Rejected;
    if(!io.BackendIs(backend)||!scope()||!io.Allocate(lease))
      return ModPlaceholderSubmitResult::Rejected;
    allocated=true;
    if(!io.Upload(lease,quad.vertices.data(),sizeof(quad.vertices))||!scope()){
      io.Free(lease);return ModPlaceholderSubmitResult::Rejected;
    }
    gpu::State detached=quad.state;
    detached.textures[0]=texture;
    detached.streams[0]={lease.header,sizeof(ModNameVertex)};
    mayBeQueued=true;
    backend.Draw(detached,5,0,6,nullptr);
    const auto fence=backend.Fence();
    if(!fence){
      io.Quarantine(lease);return ModPlaceholderSubmitResult::Quarantined;
    }
    backend.WaitFence(fence);
    if(backend.FencePending(fence)||backend.Busy(lease.header)||backend.Busy(texture)){
      io.Quarantine(lease);return ModPlaceholderSubmitResult::Quarantined;
    }
    io.Free(lease);return ModPlaceholderSubmitResult::Completed;
  }catch(...){
    if(allocated){
      if(mayBeQueued)io.Quarantine(lease);
      else io.Free(lease);
    }
    return mayBeQueued?ModPlaceholderSubmitResult::Quarantined:
                       ModPlaceholderSubmitResult::Rejected;
  }
}
} // namespace blackcoop
