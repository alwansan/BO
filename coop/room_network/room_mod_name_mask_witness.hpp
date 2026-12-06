// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_human_presentation_witness.hpp"
#include "room_mod_name_texture.hpp"

namespace blackcoop {
// Schema 3 is a local JNI value contract, not a network message.
// Reconstruct the exact accepted frame, including unsigned ticket bits.
inline size_t EncodeModNameRequest(const ModHumanPresentation& p,uint32_t peer,
                                   std::array<int32_t,133>& out) noexcept {
  if(p.count<1||p.count>3||!ModHumanHasRecentOriginalPose(p,peer))return 0;
  std::array<int32_t,133> raw{};
  raw[0]=3;raw[1]=int32_t(p.originalEpisode);raw[2]=int32_t(p.level);
  raw[3]=int32_t(p.stage);raw[4]=int32_t(p.epoch);raw[5]=int32_t(p.revision);
  raw[6]=int32_t(p.tokenHi);raw[7]=int32_t(p.tokenLo);
  raw[8]=int32_t(p.participants);raw[9]=int32_t(p.self);
  raw[10]=int32_t(p.tick);raw[11]=int32_t(p.count);
  for(size_t i=0;i<4;++i)raw[12+i]=int32_t(p.session[i]);
  for(size_t i=0;i<p.count;++i){
    const auto& b=p.bodies[i];
    const size_t at=16+6*i,name=16+6*p.count+33*i;
    raw[at]=int32_t(b.peer);raw[at+1]=b.x;raw[at+2]=b.y;raw[at+3]=b.z;
    raw[at+4]=b.yaw;raw[at+5]=b.flags;
    raw[name]=b.nameLength;
    for(size_t j=0;j<b.name.size();++j)raw[name+1+j]=b.name[j];
  }
  const size_t n=16+39*p.count;
  ModHumanPresentation verified;
  if(!DecodeModHumanPresentation(raw.data(),n,p.originalEpisode,p.level,p.stage,verified))
    return 0;
  out=raw;return n;
}
inline bool SameModNameSource(const ModHumanPresentation& expected,
                              const ModHumanPresentation& current,uint32_t peer) noexcept {
  if(!SameModHumanTicket(expected,current)||current.tick<expected.tick||
     !ModHumanHasRecentOriginalPose(expected,peer)||!ModHumanHasRecentOriginalPose(current,peer))
    return false;
  for(size_t i=0;i<expected.count&&i<expected.bodies.size();++i)
    if(expected.bodies[i].peer==peer)
      for(size_t j=0;j<current.count&&j<current.bodies.size();++j)
        if(current.bodies[j].peer==peer){
          const auto& a=expected.bodies[i];const auto& b=current.bodies[j];
          return a.nameLength==b.nameLength&&a.name==b.name&&ModHumanValidLabel(a.name,a.nameLength);
        }
  return false;
}
// Own local refs and copy only a bounded Java mask. No text shaping, GPU
// allocation or draw here. A future consumer must still check camera/target
// and the exact peer at submission, and qualify texture-address lifetime.
// Output is replaced only on success; false never authorizes prior output.
inline bool ReadOriginalModNameTexture(JNIEnv* env,jobject activity,uint32_t grid,
    ModHumanClock clock,const ModHumanOriginalScene& scene,
    const ModHumanPresentation& expected,uint32_t peer,ModNameTexture& out) noexcept {
  try{
    if(!env||!activity||!clock)return false;
    const auto clean=[&]{
      if(!env->ExceptionCheck())return true;
      env->ExceptionClear();return false;
    };
    if(!clean())return false;
    std::array<int32_t,133> encoded{};
    const size_t n=EncodeModNameRequest(expected,peer,encoded);
    if(!n)return false;
    const auto current=[&]{
      ModHumanOriginalScene liveScene;
      ModHumanPresentation live;
      return ReadOriginalModHumanPresentation(env,activity,grid,clock(),liveScene,live)&&
             liveScene.world==scene.world&&OriginalModHumanSceneCurrent(scene,clock())&&
             SameModNameSource(expected,live,peer);
    };
    if(!current())return false;
    struct Local {
      JNIEnv* env; jobject ref;
      ~Local(){if(ref)env->DeleteLocalRef(ref);}
    };
    Local cls{env,env->GetObjectClass(activity)};
    if(!clean()||!cls.ref)return false;
    const auto method=env->GetMethodID(static_cast<jclass>(cls.ref),
                "coopPollOriginalNameMaskFromGameThread","([II)[B");
    if(!clean()||!method)return false;
    Local request{env,env->NewIntArray(jsize(n))};
    if(!clean()||!request.ref)return false;
    std::array<jint,133> ints{};
    for(size_t i=0;i<n;++i)ints[i]=jint(encoded[i]);
    env->SetIntArrayRegion(static_cast<jintArray>(request.ref),0,jsize(n),ints.data());
    if(!clean())return false;
    Local reply{env,env->CallObjectMethod(activity,method,request.ref,jint(peer))};
    if(!clean()||!reply.ref)return false;
    const jsize length=env->GetArrayLength(static_cast<jbyteArray>(reply.ref));
    if(!clean()||length<5||length>4+768*64)return false;
    std::vector<jbyte> bytes(static_cast<size_t>(length));
    env->GetByteArrayRegion(static_cast<jbyteArray>(reply.ref),0,length,bytes.data());
    if(!clean())return false;
    ModNameTexture candidate;
    if(!PrepareModNameTexture(reinterpret_cast<const uint8_t*>(bytes.data()),
                              bytes.size(),candidate)||!current())return false;
    out=std::move(candidate);return true;
  }catch(...){return false;}
}
} // namespace blackcoop
