// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_placeholder_submit.hpp"
#include "room_original_world_camera_frame.hpp"
namespace blackcoop {
// Schema 2: bit 2 is recent original source AT HOST PUBLICATION,
// not exact current original position or guest simulation time.
inline constexpr int32_t kModHumanRecentOriginalPose = 4;
struct ModHumanPresentation {
  uint32_t originalEpisode = 0, level = 0, stage = 0, epoch = 0, revision = 0;
  uint32_t tokenHi = 0, tokenLo = 0, participants = 0, self = 0, tick = 0,
           count = 0;
  std::array<uint32_t, 4> session{};
  struct Body {
    uint32_t peer = 0;
    int32_t x = 0, y = 0, z = 0, yaw = 0, flags = 0;
    uint8_t nameLength = 0;
    std::array<uint8_t,32> name{};
    // Exact bounded UTF-8 label bytes, not an actor key or log value.
    // Render-only horizontal foot offset in world metres, never decoded from JNI.
    float stepX=0,stepZ=0;
  };
  std::array<Body, 3> bodies{};
};
// Schema 3 retains every UTF-8 byte of the roster label. Reject malformed
// encodings rather than replacing glyphs or treating a byte as a character.
// Java's canonical NFC and additional name rules are enforced at room ingress.
inline bool ModHumanValidLabel(const std::array<uint8_t,32>& bytes,
                               uint32_t length) noexcept {
  if(!length||length>bytes.size())return false;
  for(uint32_t i=length;i<bytes.size();++i)if(bytes[i])return false;
  for(uint32_t i=0;i<length;){
    uint32_t cp=bytes[i++], extra=0, min=0;
    if(cp<0x80u){}
    else if(cp>=0xc2u&&cp<=0xdfu){cp&=0x1fu;extra=1;min=0x80u;}
    else if(cp>=0xe0u&&cp<=0xefu){cp&=0x0fu;extra=2;min=0x800u;}
    else if(cp>=0xf0u&&cp<=0xf4u){cp&=7u;extra=3;min=0x10000u;}
    else return false;
    if(extra>length-i)return false;
    for(uint32_t j=0;j<extra;++j){
      const uint32_t b=bytes[i++];
      if((b&0xc0u)!=0x80u)return false;
      cp=(cp<<6)|(b&0x3fu);
    }
    if(cp<min||cp>0x10ffffu||(cp>=0xd800u&&cp<=0xdfffu)||
       cp<0x20u||(cp>=0x7fu&&cp<=0x9fu)||cp==0x2028u||cp==0x2029u)
      return false;
  }
  return true;
}
// Source is the synchronous RoomSession JNI facade, not a UDP packet. The
// independent ORIGINAL scene episode and loaded level/stage MUST be supplied
// by the original eye/scene witness. Full room identity stays with the values.
inline bool DecodeModHumanPresentation(const int32_t *f, size_t n,
                                       uint32_t episode, uint32_t level,
                                       uint32_t stage,
                                       ModHumanPresentation &out) noexcept {
  if (!f || !episode || n < 22 || n > 133 ||
      (f[0] != 2 && f[0] != 3) || f[1] <= 0 ||
      uint32_t(f[1]) != episode || f[2] < 0 || f[2] > 7 ||
      uint32_t(f[2]) != level || f[3] < 0 || f[3] > 15 ||
      uint32_t(f[3]) != stage || f[4] <= 0 || !uint32_t(f[5]) || f[6] < 0 ||
      (!f[6] && !f[7]) || f[9] < 1 || f[9] > 4 || f[10] <= 0 || f[11] < 1 ||
      f[11] > 3 || n != 16u + (f[0]==3?39u:6u) * uint32_t(f[11]))
    return false;
  const uint32_t total = uint32_t(f[11]) + 1;
  if (uint32_t(f[8]) != (1u << total) - 1u || uint32_t(f[9]) > total)
    return false;
  ModHumanPresentation p;
  p.originalEpisode = episode;
  p.level = level;
  p.stage = stage;
  p.epoch = uint32_t(f[4]);
  p.revision = uint32_t(f[5]);
  p.tokenHi = uint32_t(f[6]);
  p.tokenLo = uint32_t(f[7]);
  p.participants = uint32_t(f[8]);
  p.self = uint32_t(f[9]);
  p.tick = uint32_t(f[10]);
  p.count = uint32_t(f[11]);
  for (size_t i = 0; i < 4; i++)
    p.session[i] = uint32_t(f[12 + i]);
  uint32_t mask = 1u << (p.self - 1), previous = 0;
  for (uint32_t i = 0; i < p.count; i++) {
    const size_t j = 16u + 6u * i;
    const int32_t id = f[j];
    if (id <= 0 || uint32_t(id) <= previous || uint32_t(id) > total ||
        uint32_t(id) == p.self || f[j + 1] < -20000000 || f[j + 1] > 20000000 ||
        f[j + 2] < -20000000 || f[j + 2] > 20000000 || f[j + 3] < -20000000 ||
        f[j + 3] > 20000000 || f[j + 4] < -18000 || f[j + 4] > 18000 ||
        f[j + 5] < 0 || f[j + 5] > 7)
      return false;
    p.bodies[i] = {uint32_t(id), f[j + 1], f[j + 2],
                   f[j + 3],     f[j + 4], f[j + 5]};
    if(f[0]==3){
      auto& body=p.bodies[i];
      const size_t at=16u+6u*p.count+33u*i;
      if(f[at]<1||f[at]>32)return false;
      body.nameLength=static_cast<uint8_t>(f[at]);
      for(size_t k=0;k<body.name.size();++k){
        if(f[at+1+k]<0||f[at+1+k]>255)return false;
        body.name[k]=static_cast<uint8_t>(f[at+1+k]);
      }
      if(!ModHumanValidLabel(body.name,body.nameLength))return false;
    }
    previous = uint32_t(id);
    mask |= 1u << (previous - 1);
  }
  if (mask != p.participants)
    return false;
  out = p;
  return true;
}
inline bool ModHumanHasRecentOriginalPose(const ModHumanPresentation &p,
                                             uint32_t peer) noexcept {
  for (uint32_t i = 0; i < p.count && i < p.bodies.size(); ++i)
    if (p.bodies[i].peer == peer)
      return (p.bodies[i].flags & kModHumanRecentOriginalPose) != 0;
  return false;
}
// An input bit is only a momentary pad INTENT in the host publication.
// It is never a shot, hit, jump animation or a physics event.
inline int32_t ModHumanPadIntentForPeer(const ModHumanPresentation &p,
                                      uint32_t peer) noexcept {
  for (uint32_t i=0; i<p.count && i<p.bodies.size(); ++i) {
    const auto &b=p.bodies[i];
    if (b.peer==peer)
      return b.flags>=4 && b.flags<=7 ? b.flags&3 : -1;
  }
  return -1;
}
inline bool ModHumanPadTintStillCurrent(const ModHumanPresentation &captured,
                                       const ModHumanPresentation &live,
                                       uint32_t peer) noexcept {
  const int32_t before=ModHumanPadIntentForPeer(captured,peer);
  const int32_t now=ModHumanPadIntentForPeer(live,peer);
  // A neutral marker may lag a new press by a frame, but a captured
  // active tint may never survive an OBSERVED release/changed intent.
  return before>=0 && now>=0 && (before==0 || before==now);
}
inline uint32_t ModHumanPadIntentColor(uint32_t peerColor,int32_t intent) noexcept {
  uint32_t tint=0;
  switch(intent) {
    case 1: tint=0xffff4040u;break; // RT intent, warm tint
    case 2: tint=0xff40ff40u;break; // A intent, green tint
    case 3: tint=0xffffffffu;break; // both, lighter tint
    default:return peerColor;
  }
  // Preserve peer-specific color contribution and original alpha. Exact
  // integer blend, no extra geometry, resources or game state changes.
  uint32_t color=peerColor&0xff000000u;
  for (unsigned shift=0; shift<=16; shift+=8)
    color|=((((peerColor>>shift)&255u)+((tint>>shift)&255u))/2u)<<shift;
  return color;
}
inline bool SameModHumanTicket(const ModHumanPresentation &a,
                               const ModHumanPresentation &b) noexcept {
  return a.originalEpisode == b.originalEpisode && a.level == b.level &&
         a.stage == b.stage && a.epoch == b.epoch && a.revision == b.revision &&
         a.tokenHi == b.tokenHi && a.tokenLo == b.tokenLo &&
         a.participants == b.participants && a.self == b.self &&
         a.session == b.session;
}
// One visual displacement budget, shared by interpolation and the final
// per-peer position check. This is a mod presentation policy, not a
// physical movement limit or a claim of frame-atomic network authority.
inline constexpr int64_t kModHumanMaxBlendDistanceCm=200;
inline bool ModHumanPositionStillCurrent(const ModHumanPresentation& rendered,
                                        const ModHumanPresentation& live,
                                        uint32_t peer) noexcept {
  if(!SameModHumanTicket(rendered,live)||live.tick<rendered.tick||
     !ModHumanHasRecentOriginalPose(rendered,peer)||
     !ModHumanHasRecentOriginalPose(live,peer))return false;
  for(size_t i=0;i<rendered.count&&i<rendered.bodies.size();++i)
    if(rendered.bodies[i].peer==peer)
      for(size_t j=0;j<live.count&&j<live.bodies.size();++j)
        if(live.bodies[j].peer==peer){
          const auto& a=rendered.bodies[i];const auto& b=live.bodies[j];
          const int64_t dx=int64_t(b.x)-a.x,dy=int64_t(b.y)-a.y,dz=int64_t(b.z)-a.z;
          constexpr auto limit=kModHumanMaxBlendDistanceCm;
          // Reject large components before squaring even for malformed
          // test values. Exactly 200cm is within the existing visual cap.
          if(dx< -limit||dx>limit||dy< -limit||dy>limit||dz< -limit||dz>limit)
            return false;
          return dx*dx+dy*dy+dz*dz<=limit*limit;
        }
  return false;
}
// A quarter turn is the largest visual heading lag we allow. This
// conservative presentation budget is not a physical turn-rate limit.
// +/-180 degrees represent the same direction.
inline constexpr int32_t kModHumanMaxBlendHeading=9000;
inline bool ModHumanShortHeadingDelta(int32_t from,int32_t to,int32_t& delta) noexcept {
  if(from< -18000||from>18000||to< -18000||to>18000)return false;
  int32_t turn=to-from;
  if(turn>18000)turn-=36000;
  if(turn< -18000)turn+=36000;
  delta=turn;return true;
}
inline bool ModHumanHeadingStillCurrent(const ModHumanPresentation& rendered,
                                       const ModHumanPresentation& live,
                                       uint32_t peer) noexcept {
  if(!SameModHumanTicket(rendered,live)||live.tick<rendered.tick||
     !ModHumanHasRecentOriginalPose(rendered,peer)||
     !ModHumanHasRecentOriginalPose(live,peer))return false;
  for(size_t i=0;i<rendered.count&&i<rendered.bodies.size();++i)
    if(rendered.bodies[i].peer==peer)
      for(size_t j=0;j<live.count&&j<live.bodies.size();++j)
        if(live.bodies[j].peer==peer){
          int32_t turn=0;
          return ModHumanShortHeadingDelta(rendered.bodies[i].yaw,live.bodies[j].yaw,turn)&&
                 turn>=-kModHumanMaxBlendHeading&&turn<=kModHumanMaxBlendHeading;
        }
  return false;
}
// A render-only transition between already qualified canonical samples.
// Never extrapolate or use an old packet to renew source authority. The
// caller must keep the UNMODIFIED packet for all final scope checks.
class ModHumanVisualMotion final {
  static constexpr uint64_t kMaxGapMs=150,kMaxBlendMs=100;
  ModHumanPresentation from_{},target_{};
  struct Stride { double start=0,length=0,dx=0,dz=0; };
  std::array<Stride,3> strides_{};
  uint32_t world_=0,brokenPeers_=0;
  uint64_t serial_=0,frameAt_=0,observedAt_=0,duration_=0;
  static bool SameGeometry(const ModHumanPresentation& a,
                           const ModHumanPresentation& b) noexcept {
    if(a.count!=b.count||a.count>a.bodies.size())return false;
    for(size_t i=0;i<a.count;++i){
      const auto& x=a.bodies[i];const auto& y=b.bodies[i];
      if(x.peer!=y.peer||x.x!=y.x||x.y!=y.y||x.z!=y.z||x.yaw!=y.yaw||
         ((x.flags^y.flags)&kModHumanRecentOriginalPose))return false;
    }
    return true;
  }
  static int32_t Blend(int32_t a,int32_t b,uint64_t step,uint64_t span) noexcept {
    return static_cast<int32_t>(int64_t(a)+(int64_t(b)-a)*
             static_cast<int64_t>(step)/static_cast<int64_t>(span));
  }
  ModHumanPresentation Sample(const ModHumanPresentation& p,uint64_t now)const noexcept{
    ModHumanPresentation out=p;
    if(!duration_||now<observedAt_||now-observedAt_>=duration_)return out;
    const uint64_t step=now-observedAt_;
    for(size_t i=0;i<p.count&&i<p.bodies.size();++i){
      const auto& a=from_.bodies[i];const auto& b=p.bodies[i];
      if(a.peer!=b.peer||b.peer<1||b.peer>4||
         (brokenPeers_&(1u<<(b.peer-1)))||
         !(a.flags&kModHumanRecentOriginalPose)||
         !(b.flags&kModHumanRecentOriginalPose))continue;
      const int64_t dx=int64_t(b.x)-a.x,dy=int64_t(b.y)-a.y,dz=int64_t(b.z)-a.z;
      if(dx*dx+dy*dy+dz*dz>kModHumanMaxBlendDistanceCm*kModHumanMaxBlendDistanceCm)continue;
      auto& d=out.bodies[i];
      d.x=Blend(a.x,b.x,step,duration_);
      d.y=Blend(a.y,b.y,step,duration_);
      d.z=Blend(a.z,b.z,step,duration_);
      // Position and heading have separate discontinuity budgets. Keep
      // ordinary position interpolation, but snap a sharp turn rather
      // than interpolate through a substantially obsolete direction.
      int32_t turn=0;
      if(ModHumanShortHeadingDelta(a.yaw,b.yaw,turn)&&
         turn>=-kModHumanMaxBlendHeading&&turn<=kModHumanMaxBlendHeading){
        d.yaw=Blend(a.yaw,a.yaw+turn,step,duration_);
        if(d.yaw>18000)d.yaw-=36000;
        if(d.yaw< -18000)d.yaw+=36000;
      }
    }
    return out; // only geometry differs; exact current identity, flags, names
  }
public:
  void Reset() noexcept { *this=ModHumanVisualMotion{}; }
  // A rejected draw breaks only that peer's visual continuity. Never
  // interpolate that peer from geometry which was not actually shown.
  void BreakPeer(uint32_t peer) noexcept {
    if(peer>=1&&peer<=4)brokenPeers_|=1u<<(peer-1);
  }
  ModHumanPresentation Render(const ModHumanPresentation& p,uint32_t world,
                              uint64_t serial,uint64_t now) noexcept {
    const bool continuous=world&&world==world_&&serial_&&serial>serial_&&
        serial-serial_==1&&now&&now>=frameAt_&&now-frameAt_<=kMaxGapMs&&
        p.count==target_.count&&SameModHumanTicket(p,target_);
    const bool same=continuous&&p.tick==target_.tick&&SameGeometry(p,target_);
    const bool next=continuous&&p.tick>target_.tick&&p.tick-target_.tick==1&&
        now>observedAt_&&now-observedAt_<=kMaxGapMs;
    if(next){
      for(size_t i=0;i<p.count&&i<strides_.size();++i){
        auto& stride=strides_[i];
        const auto& a=target_.bodies[i];const auto& b=p.bodies[i];
        const double dx=double(b.x)-a.x,dz=double(b.z)-a.z;
        const double length=std::sqrt(dx*dx+dz*dz);
        if(a.peer!=b.peer||b.peer<1||b.peer>4||(brokenPeers_&(1u<<(b.peer-1)))||
           !(a.flags&b.flags&kModHumanRecentOriginalPose)||length<2||length>90||
           std::abs(double(b.y)-a.y)>30){
          stride={};continue;
        }
        stride={std::fmod(stride.start+stride.length,140.),length,dx,dz};
      }
      // Retarget from the current displayed pose, not an unshown endpoint.
      from_=Sample(target_,now);
      // First new qualified packet after a peer-local break snaps for
      // that peer; other peers retain their in-flight displayed poses.
      for(size_t i=0;i<from_.count&&i<from_.bodies.size();++i){
        auto& body=from_.bodies[i];
        if(body.peer>=1&&body.peer<=4&&(brokenPeers_&(1u<<(body.peer-1))))
          body.flags&=~kModHumanRecentOriginalPose;
      }
      brokenPeers_=0;
      const auto gap=now-observedAt_;
      duration_=gap<kMaxBlendMs?gap:kMaxBlendMs;
      observedAt_=now;
      target_=p;
    }else if(!same){
      strides_={};
      from_=target_=p;
      brokenPeers_=0;
      observedAt_=now;
      duration_=0;
    }
    world_=world;serial_=serial;frameAt_=now;
    auto out=Sample(p,now);
    for(size_t i=0;i<out.count&&i<strides_.size();++i){
      auto& b=out.bodies[i];
      const auto& stride=strides_[i];
      b.stepX=b.stepZ=0;
      if(!duration_||now-observedAt_>kMaxGapMs||b.peer<1||b.peer>4||
         (brokenPeers_&(1u<<(b.peer-1)))||!stride.length)continue;
      const double phase=stride.start+stride.length*std::min(1.,double(now-observedAt_)/duration_);
      const double scale=std::min(.085,stride.length*.005)*std::sin(phase*3.14159265358979323846/70.)/stride.length;
      b.stepX=float(stride.dx*scale);b.stepZ=float(stride.dz*scale);
    }
    return out;
  }
};
// Directional mod-owned silhouette, not a physical actor. Keep feet,
// height, peer color and the existing single upload. Narrow +Z face
// then rotate: 0 faces +Z and +90 faces +X (original yaw convention).
// Heading is a canonical presentation value, not proof of real guest aim.
inline bool PrepareModHumanMarkerDraw(const gpu::State &target,
                                      const OriginalWorldCameraFrame &camera,
                                      const ModHumanPresentation::Body &body,
                                      uint32_t color, ModBodyDraw &out) {
  if (body.yaw < -18000 || body.yaw > 18000 ||
      !std::isfinite(body.stepX)||!std::isfinite(body.stepZ)||
      body.stepX*body.stepX+body.stepZ*body.stepZ>.086f*.086f)
    return false;
  const float x = float(body.x) / 100.f, y = float(body.y) / 100.f,
              z = float(body.z) / 100.f;
  // Use the validated unit cube's triangle winding for every part. All
  // parts share one upload, pose, scope check and completion fence.
  ModPlaceholderDraw cube;
  if (!PrepareModPlaceholderDraw(target, camera.view, camera.projection,
                                 {0, 0, 0, 2, 1, 2, color}, cube))
    return false;
  // Feet-relative metres, facing local +Z. Original mod geometry only:
  // legs, boots, vest, pack, upper limbs, helmet and visor.
  struct Part { float x, bottom, z, halfWidth, height, halfDepth; };
  constexpr std::array<Part,kModBodyParts> parts{{
    {-.108f,.09f,0,.061f,.73f,.060f}, {.108f,.09f,0,.061f,.73f,.060f},
    {-.055f,0,.060f,.045f,.14f,.160f}, {.055f,0,.060f,.045f,.14f,.160f},
    {0,.78f,0,.145f,.64f,.115f}, {0,.90f,-.165f,.18f,.44f,.06f},
    {-.185f,.82f,.035f,.04f,.56f,.085f}, {.185f,.82f,.035f,.04f,.56f,.085f},
    {0,1.42f,0,.12f,.28f,.125f}, {0,1.49f,.137f,.105f,.09f,.025f}
  }};
  constexpr double radians = 3.14159265358979323846 / 18000.0;
  const double angle = double(body.yaw) * radians;
  const double co = std::cos(angle), si = std::sin(angle);
  // Limit lateral movement to leave space between the boots when strafing.
  const double lateral=.10*(co*body.stepX-si*body.stepZ);
  const double forward=si*body.stepX+co*body.stepZ;
  const float footX=float(co*lateral+si*forward),footZ=float(co*forward-si*lateral);
  ModBodyDraw candidate;
  candidate.state = std::move(cube.state);
  // Blend is disabled. This otherwise unused constant survives threaded
  // state deltas and identifies just the mod body for Vulkan sampling.
  candidate.state.simple[gpu::kMBlendColor/4] = 0x424f4831u;
  size_t index=0;
  for (size_t i=0;i<parts.size();++i) {
    const auto& part=parts[i];
    for (const auto &unit : cube.vertices) {
      const double lx=part.x+part.halfWidth*unit.x;
      const double lz=part.z+part.halfDepth*unit.z;
      auto &v=candidate.vertices[index++];
      v={float(x+co*lx+si*lz), y+part.bottom+part.height*unit.y,
         float(z-si*lx+co*lz), color};
      // Plant the boots at floor height, pin hips and shoulders, and
      // counter-swing arms. Strafe and reverse travel need no camera turn.
      const float side=(i&1)?-1.f:1.f;
      const float weight=i<2?1-unit.y:i<4?1.f:(i==6||i==7)?-.65f*(1-unit.y):0.f;
      v.x+=footX*side*weight;
      v.z+=footZ*side*weight;
      if (!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))
        return false;
    }
  }
  out = std::move(candidate);
  return true;
}

// The SDK fixed-function path uses row vectors: world(identity) * view *
// projection, then a monotone viewport depth mapping. With depth writes off,
// render strictly separated projected depth intervals far-to-near. This is
// not per-pixel depth sorting for intersecting silhouettes.
struct ModHumanDepthInterval {
  double nearDepth = 1.0, farDepth = 0.0;
};
enum class ModBodyClip { Unknown, Outside, PartialOrUncertain, Inside };
// Bridge emits 2163 + sample. Leave 2171..2184 to resource/control events.
enum class ModClipSample { Unknown, Outside, Inside, Eye, Depth, Horizontal, Vertical, BothAxes,
                           Behind=22, OffLeft, OffRight, OffBelow, OffAbove, BeforeNear, BeyondFar };
static_assert(2163+static_cast<int>(ModClipSample::BeyondFar)==2191);
inline bool ModHumanProjectedDepth(const ModBodyDraw &draw,
                                   const OriginalWorldCameraFrame &camera,
                                   ModHumanDepthInterval &out,
                                   bool *whollyClipExcluded=nullptr,
                                   ModBodyClip *classification=nullptr,
                                   ModClipSample *sample=nullptr) noexcept {
  if(sample)*sample=ModClipSample::Unknown;
  bool eye=false,horizontal=false,vertical=false,allBehind=true;
  if(classification)*classification=ModBodyClip::Unknown;
  bool inside=true;
  if(whollyClipExcluded)*whollyClipExcluded=false;
  auto transform = [](const std::array<double,4> &v,
                      const std::array<float,16> &m) {
    std::array<double,4> result{};
    for (size_t c = 0; c < 4; ++c)
      for (size_t r = 0; r < 4; ++r)
        result[c] += v[r] * double(m[r * 4 + c]);
    return result;
  };
  ModHumanDepthInterval range;
  bool allBeforeNear=true,allBeyondFar=true,ambiguous=false;
  bool allLeft=true,allRight=true,allBelow=true,allAbove=true;
  for (const auto &v : draw.vertices) {
    const auto clip = transform(transform({v.x,v.y,v.z,1.0}, camera.view),
                                camera.projection);
    // No triangle can intersect the clip volume when every vertex is
    // strictly outside the SAME homogeneous plane. A side-excluded body
    // with ambiguous depth cannot obscure the other bodies either.
    // Never infer exclusion from mixed planes or non-finite coordinates.
    if (!std::isfinite(clip[0]) || !std::isfinite(clip[1]) ||
        !std::isfinite(clip[2]) || !std::isfinite(clip[3]))
      return false;
    if(sample){
      eye |= clip[3]<=0.0;
      allBehind &= clip[3]<0.0;
      horizontal |= std::abs(clip[0])>clip[3];
      vertical |= std::abs(clip[1])>clip[3];
    }
    inside &= clip[3]>0.0 && std::abs(clip[0])<=clip[3] &&
              std::abs(clip[1])<=clip[3] && clip[2]>=0.0 && clip[2]<=clip[3];
    allBeforeNear &= clip[2] < 0.0;
    allBeyondFar &= clip[2] > clip[3];
    allLeft &= clip[0] < -clip[3];
    allRight &= clip[0] > clip[3];
    allBelow &= clip[1] < -clip[3];
    allAbove &= clip[1] > clip[3];
    if (clip[3] <= 0.0 || clip[2] < 0.0 || clip[2] > clip[3]) {
      ambiguous=true;continue;
    }
    const double depth = clip[2] / clip[3];
    if (depth < range.nearDepth) range.nearDepth = depth;
    if (depth > range.farDepth) range.farDepth = depth;
  }
  if(classification||sample){
    const bool outside=allBeforeNear||allBeyondFar||allLeft||allRight||allBelow||allAbove;
    // For mixed planes prioritize eye, then depth, then screen axes.
    // A directional label requires positive W for every vertex and
    // exactly one excluding plane. Keep compound exclusions ambiguous.
    const int planes=int(allBeforeNear)+int(allBeyondFar)+int(allLeft)+
                     int(allRight)+int(allBelow)+int(allAbove);
    if(sample)*sample=outside?(
        allBehind?ModClipSample::Behind:eye||planes!=1?ModClipSample::Outside:
        allLeft?ModClipSample::OffLeft:allRight?ModClipSample::OffRight:
        allBelow?ModClipSample::OffBelow:allAbove?ModClipSample::OffAbove:
        allBeforeNear?ModClipSample::BeforeNear:ModClipSample::BeyondFar):
        inside?ModClipSample::Inside:
        eye?ModClipSample::Eye:ambiguous?ModClipSample::Depth:
        horizontal&&vertical?ModClipSample::BothAxes:
        horizontal?ModClipSample::Horizontal:ModClipSample::Vertical;
    if(classification)*classification=outside?ModBodyClip::Outside:
        inside?ModBodyClip::Inside:ModBodyClip::PartialOrUncertain;
  }
  if(ambiguous){
    if(whollyClipExcluded)*whollyClipExcluded=allBeforeNear||allBeyondFar||
        allLeft||allRight||allBelow||allAbove;
    return false;
  }
  out = range;
  return true;
}
inline std::array<uint32_t,3> ModHumanDrawOrder(
    const gpu::State &target, const OriginalWorldCameraFrame &camera,
    const ModHumanPresentation &p) {
  const std::array<uint32_t,3> original{0,1,2};
  if (p.count < 2 || p.count > 3) return original;
  std::array<ModHumanDepthInterval,3> ranges{};
  std::array<bool,3> visible{};
  for (uint32_t i = 0; i < p.count; ++i) {
    const auto &body = p.bodies[i];
    if (body.peer < 1 || body.peer > 4 || body.peer == p.self)
      return original;
    // The roster includes seed/held poses that SubmitModHumanPresentation
    // will never draw. Their clipped depths must not disable ordering of
    // the independently visible peers.
    if (!(body.flags & kModHumanRecentOriginalPose)) continue;
    ModBodyDraw draw;
    if (!PrepareModHumanMarkerDraw(target,camera,body,0xffffffffu,draw))
      return original;
    bool whollyClipExcluded=false;
    if(!ModHumanProjectedDepth(draw,camera,ranges[i],&whollyClipExcluded)){
      // A wholly clipped body keeps its roster position but cannot obscure
      // the two on-screen bodies. This changes ONLY the sort permutation;
      // the ordinary draw path still submits and validates every eligible peer.
      if(whollyClipExcluded)continue;
      return original;
    }
    visible[i] = true;
  }
  // Stable topological selection for at most three bodies. An entire
  // farther interval must precede a nearer one; ties keep peer order
  // where possible. A small numerical margin avoids near-equality flips.
  auto order = original;
  std::array<bool,3> used{};
  for (uint32_t at = 0; at < p.count; ++at) {
    // Keep hidden roster indices in their original places; only permute
    // visible indices. Both the body and name passes use this permutation.
    if (!visible[at]) continue;
    bool selected = false;
    for (uint32_t i = 0; i < p.count; ++i) {
      if (!visible[i] || used[i]) continue;
      bool blocked = false;
      for (uint32_t j = 0; j < p.count; ++j)
        if (visible[j] && !used[j] && ranges[j].nearDepth > ranges[i].farDepth + 1e-5)
          blocked = true;
      if (blocked) continue;
      order[at] = i; used[i] = true; selected = true; break;
    }
    if (!selected) return original;
  }
  return order;
}

// Distinguish a positively ineligible peer from loss of shared render scope.
enum class ModHumanDrawScope { Current, SkipPeer, StopBatch };
inline ModHumanDrawScope ClassifyModHumanDrawScope(ModHumanDrawScope scope) noexcept {
  return scope;
}
// Existing bool-only consumers cannot prove peer-local rejection.
inline ModHumanDrawScope ClassifyModHumanDrawScope(bool scope) noexcept {
  return scope ? ModHumanDrawScope::Current : ModHumanDrawScope::StopBatch;
}
// Merely a mod-owned visual marker. It has no original actor, collision,
// weapons, model resources, AI registration or gameplay readiness semantics.
template <class IO, class Scope>
uint32_t SubmitModHumanPresentation(gpu::Backend &backend, IO &io,
                                    const gpu::State &target,
                                    const OriginalWorldCameraFrame &camera,
                                    const ModHumanPresentation &p,
                                    Scope scope,uint32_t* completedPeers=nullptr,
                                    bool* finishedWithoutBatchFailure=nullptr,
                                    ModBodyWaitObserver timing={},bool* deferredHost=nullptr) {
  if(deferredHost)*deferredHost=false;
  if(completedPeers)*completedPeers=0;
  if(finishedWithoutBatchFailure)*finishedWithoutBatchFailure=false;
  if (p.count < 1 || p.count > 3)
    return 0;
  constexpr std::array<uint32_t, 4> colors{0xffffc040u, 0xff40c0ffu,
                                           0xff70e080u, 0xffd080ffu};
  uint32_t completed = 0;
  const auto order = ModHumanDrawOrder(target,camera,p);
  for (uint32_t i = 0; i < p.count; i++) {
    const auto &b = p.bodies[order[i]];
    if (b.peer < 1 || b.peer > 4 || b.peer == p.self)
      return completed;
    // Do not turn a seed or a retained pose into a visible live player.
    // The full participant roster remains in p, independent of visibility.
    if (!(b.flags & kModHumanRecentOriginalPose))
      continue;
    // A newer publication may retire this peer while an upload is pending.
    // Scope is checked again for this specific peer before allocation/draw.
    ModHumanDrawScope decision=ModHumanDrawScope::StopBatch;
    const auto peerScope = [&] {
      decision=ClassifyModHumanDrawScope(scope(b.peer));
      return decision==ModHumanDrawScope::Current;
    };
    ModBodyDraw draw;
    const uint32_t color=ModHumanPadIntentColor(colors[b.peer - 1],b.flags&3);
    if (!PrepareModHumanMarkerDraw(target, camera, b, color, draw))
      return completed;
    // Disabled blend constants select the emulator-only layer. A single
    // layer is safe only with one roster peer, even if others are stale.
    if (!p.epoch && !p.participants && p.self == 1 && b.peer == 2 && p.count == 1)
      draw.state.simple[gpu::kMBlendColor/4] = 0x424f4832u;
    else if (p.epoch && p.participants == 3 && p.count == 1 &&
             ((p.self == 1 && b.peer == 2) || (p.self == 2 && b.peer == 1)))
      draw.state.simple[gpu::kMBlendColor/4] = 0x424f4833u;
    const bool defer=deferredHost && p.epoch && p.participants==3 && p.count==1 &&
                     p.self==1 && b.peer==2;
    const auto result=SubmitModPlaceholder(backend, io, draw, peerScope, timing,defer);
    if(result==ModPlaceholderSubmitResult::Pending){
      *deferredHost=true;
      return 0; // no completed peer, clip evidence or name submission
    }
    // Rejected has no queued work from this lease. Only an explicit
    // peer-local scope rejection allows other peers to be attempted.
    // Never continue after an allocation/upload error or uncertain fence.
    if (result==ModPlaceholderSubmitResult::Rejected &&
        decision==ModHumanDrawScope::SkipPeer)
      continue;
    if (result!=ModPlaceholderSubmitResult::Completed)
      return completed;
    ++completed;
    if(completedPeers)*completedPeers|=1u<<(b.peer-1);
  }
  // Only ordinary source omissions and explicit peer-local rejections
  // can reach this point without completing every initially eligible body.
  // A common-scope/geometry/upload/fence failure is never a clean batch.
  if(finishedWithoutBatchFailure)*finishedWithoutBatchFailure=true;
  return completed;
}
} // namespace blackcoop
