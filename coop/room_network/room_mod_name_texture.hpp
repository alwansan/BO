// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_human_presentation.hpp"
#include <algorithm>
#include <vector>

namespace blackcoop {
// Detached, bounded conversion of RoomNameRaster's u16be dimensions + alpha.
// No guest allocation, texture-cache reuse, renderer invocation or identity.
struct ModNameTexture {
  uint32_t width=0,height=0,pitch=0,format=0,size=0;
  std::vector<uint8_t> bgra;
};
inline bool PrepareModNameTexture(const uint8_t* raw,size_t n,ModNameTexture& out){
  if(!raw||n<5)return false;
  const uint32_t w=(uint32_t(raw[0])<<8)|raw[1],h=(uint32_t(raw[2])<<8)|raw[3];
  if(w<3||h<3||w>768||h>64||n!=4u+size_t(w)*h)return false;
  bool ink=false;
  for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){
    const auto a=raw[4u+size_t(y)*w+x];
    if(a&&(x==0||y==0||x==w-1||y==h-1))return false;
    ink|=a!=0;
  }
  if(!ink)return false;
  ModNameTexture p;
  p.width=w;p.height=h;p.pitch=(w*4u+63u)&~63u;
  // Pinned SDK gpu/texture.cpp Describe: linear LIN_A8R8G8B8,
  // 2 dimensions, 1 level, 64-byte pitch units.
  p.format=(0x12u<<8)|(2u<<4)|(1u<<16);
  p.size=(w-1)|((h-1)<<12)|((p.pitch/64-1)<<24);
  p.bgra.resize(size_t(p.pitch)*h);
  for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){
    const size_t at=size_t(y)*p.pitch+4u*x;
    const size_t index=4u+size_t(y)*w+x;
    const uint8_t glyph=raw[index];
    // Preserve every original glyph coverage value. In transparent
    // interior texels only, add a one-texel dark edge proportional to
    // adjacent ink. Read from the source mask, never the expanded texture:
    // no recursive dilation, opaque rectangle or clipped outer border.
    uint8_t edge=0;
    if(!glyph&&x>0&&x+1<w&&y>0&&y+1<h)
      edge=std::max({raw[index-1],raw[index+1],raw[index-w],raw[index+w]});
    const uint8_t gray=edge?0u:255u;
    p.bgra[at]=p.bgra[at+1]=p.bgra[at+2]=gray;
    p.bgra[at+3]=glyph?glyph:edge;
  }
  out=std::move(p);return true;
}
struct ModNameVertex {float x,y,z;uint32_t argb;float u,v;};
static_assert(sizeof(ModNameVertex)==24);
struct ModNameQuad {
  std::array<ModNameVertex,6> vertices{};
  gpu::State state{};
};
// A detached NDC quad above the existing 1.7m mod marker. Fixed screen
// readability, full rectangle inside viewport, same projected anchor depth.
// Keep an on-screen anchor within its full label, including near the top;
// never turn an off-screen anchor into an edge indicator.
// The caller must verify real camera/target, body/ticket and lease lifetime;
// this helper is not a production renderer or a body visibility proof.
inline bool PrepareModNameQuad(const gpu::State& target,
    const OriginalWorldCameraFrame& camera,const ModHumanPresentation::Body& body,
    const ModNameTexture& texture,ModNameQuad& out){
  if(!camera.serial||body.peer<1||body.peer>4||
     !(body.flags&kModHumanRecentOriginalPose)||
     !ModHumanValidLabel(body.name,body.nameLength)||
     texture.width<3||texture.width>768||texture.height<3||texture.height>64||
     !target.viewport.w||!target.viewport.h)return false;
  constexpr std::array<float,16> id{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  ModPlaceholderDraw base;
  if(!PrepareModPlaceholderDraw(target,id,id,{0,0,0,1,1,1,0xffffffffu},base))return false;
  const auto transform=[](const std::array<double,4>& v,const std::array<float,16>& m){
    std::array<double,4> result{};
    for(size_t c=0;c<4;++c)for(size_t r=0;r<4;++r)result[c]+=v[r]*double(m[r*4+c]);
    return result;
  };
  // Position matches the marker's feet; y offset is mod-owned, not an
  // original skeleton/head-bone assertion. Row vector view then projection.
  const auto clip=transform(transform({double(body.x)/100.0,double(body.y)/100.0+1.85,
                                      double(body.z)/100.0,1.0},camera.view),camera.projection);
  for(double v:clip)if(!std::isfinite(v))return false;
  if(clip[3]<=1e-6||clip[2]<0||clip[2]>clip[3])return false;
  const double x=clip[0]/clip[3],y=clip[1]/clip[3],z=clip[2]/clip[3];
  const double scale=std::min({1.0,0.40*target.viewport.w/texture.width,
                                    0.15*target.viewport.h/texture.height});
  const double dx=texture.width*scale/target.viewport.w;
  const double dy=2.0*texture.height*scale/target.viewport.h;
  if(scale<=0||x< -1||x>1||y< -1||y>1)return false;
  // Shift only as far as necessary for the complete name. The existing
  // width/height caps guarantee dx<=0.4 and dy<=0.3. Prefer the ordinary
  // above-anchor placement; near the top the anchor lies inside the quad.
  // Depth, size and UVs stay unchanged, even at a fitted corner.
  const double center=std::clamp(x,-1.0+dx,1.0-dx);
  const double bottom=std::min(y,1.0-dy);
  const double top=std::min(bottom+dy,1.0);
  const auto v=[&](double px,double py,float u,float t){
    return ModNameVertex{float(px),float(py),float(z),0xffffffffu,u,t};
  };
  // Linear console textures use texel coordinates, not normalized UV.
  const float w=float(texture.width),h=float(texture.height);
  const auto a=v(center-dx,top,0,0),b=v(center+dx,top,w,0),
             c=v(center+dx,bottom,w,h),d=v(center-dx,bottom,0,h);
  ModNameQuad q;
  q.vertices={a,b,c,a,c,d};q.state=base.state;
  auto& s=q.state;
  s.vs_handle=0x142u; // XYZ | DIFFUSE | TEX1
  s.simple[gpu::kMBlendEnable/4]=1;
  s.simple[gpu::kMSrcBlend/4]=0x302u;
  s.simple[gpu::kMDestBlend/4]=0x303u;
  s.simple[gpu::kMBlendOp/4]=0x8006u;
  s.simple[gpu::kMColorWriteEnable/4]=0x00010101u; // RGB only
  auto& t=s.tss[0];
  t[gpu::kTssColorOp]=2;t[gpu::kTssColorArg1]=2;
  t[gpu::kTssAlphaOp]=2;t[gpu::kTssAlphaArg1]=2;
  t[gpu::kTssAddressU]=3;t[gpu::kTssAddressV]=3;
  t[gpu::kTssMagFilter]=1;t[gpu::kTssMinFilter]=1;
  // Depth test from placeholder, depth writes disabled. Texture and stream
  // remain unbound until independently owned storage is provided.
  out=std::move(q);return true;
}
} // namespace blackcoop
