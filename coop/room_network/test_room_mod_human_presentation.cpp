#include "room_mod_human_presentation.hpp"
#include <cassert>
#include <iostream>
int main() {
  using namespace blackcoop;
  std::array<int32_t, 34> f{
      2,   90,  2,      0,          1, -1,  0x12345678, -2,  15,    1, 7, 3,
      0,   1,   -1,     0x12345678, 2, 100, 200,        300, 4500,  0, 3, 400,
      500, 600, -18000, 1,          4, 700, 800,        900, 18000, 3};
  ModHumanPresentation p{};
  assert(DecodeModHumanPresentation(f.data(), f.size(), 90, 2, 0, p));
  assert(p.revision == 0xffffffffu && p.tokenLo == 0xfffffffeu &&
         p.session[2] == 0xffffffffu);
  assert(p.count == 3 && p.bodies[2].peer == 4 && p.bodies[0].y == 200);
  const auto original = p;
  auto bad = [&](size_t at, int32_t value) {
    auto x = f;
    x[at] = value;
    assert(!DecodeModHumanPresentation(x.data(), x.size(), 90, 2, 0, p));
    assert(SameModHumanTicket(p, original) && p.bodies[0].x == 100);
  };
  bad(0, 0);
  bad(1, 91);
  bad(2, 3);
  bad(3, 1);
  bad(4, 0);
  bad(5, 0);
  bad(6, -1);
  bad(8, 7);
  bad(9, 5);
  bad(10, 0);
  bad(11, 2);
  bad(16, 1);
  bad(22, 2);
  bad(17, 20000001);
  bad(20, 18001);
  bad(0, 1);
  bad(21, 8);
  auto recent=f;
  recent[21]=4; recent[27]=5; recent[33]=3;
  ModHumanPresentation status;
  assert(DecodeModHumanPresentation(recent.data(),recent.size(),90,2,0,status));
  assert(ModHumanHasRecentOriginalPose(status,2)&&ModHumanHasRecentOriginalPose(status,3));
  assert(!ModHumanHasRecentOriginalPose(status,4)&&!ModHumanHasRecentOriginalPose(status,1));
  assert(ModHumanPadIntentForPeer(status,2)==0&&ModHumanPadIntentForPeer(status,3)==1&&
         ModHumanPadIntentForPeer(status,4)==-1&&ModHumanPadIntentForPeer(status,1)==-1);
  auto changed=status;
  changed.tick++;
  changed.bodies[1].flags=4;
  assert(!ModHumanPadTintStillCurrent(status,changed,3));
  assert(ModHumanPadTintStillCurrent(changed,status,3)); // neutral may lag a press
  assert(ModHumanPadTintStillCurrent(status,status,3));
  changed.bodies[0].flags=0;
  assert(!ModHumanPadTintStillCurrent(status,changed,2));
  assert(ModHumanPadIntentColor(0xff40c0ffu,0)==0xff40c0ffu);
  assert(ModHumanPadIntentColor(0xff40c0ffu,1)==0xff9f809fu);
  assert(ModHumanPadIntentColor(0xff40c0ffu,2)==0xff40df9fu);
  assert(ModHumanPadIntentColor(0xff40c0ffu,3)==0xff9fdfffu);
  auto zeroToken = f;
  zeroToken[6] = zeroToken[7] = 0;
  assert(!DecodeModHumanPresentation(zeroToken.data(), 34, 90, 2, 0, p));
  assert(!DecodeModHumanPresentation(f.data(), 33, 90, 2, 0, p));
  assert(!DecodeModHumanPresentation(nullptr, 34, 90, 2, 0, p));
  assert(!DecodeModHumanPresentation(f.data(), 34, 91, 2, 0, p));
  auto other = original;
  other.session[3] ^= 1;
  assert(!SameModHumanTicket(other, original));
  other = original;
  other.tokenLo ^= 1;
  assert(!SameModHumanTicket(other, original));
  other = original;
  other.originalEpisode++;
  assert(!SameModHumanTicket(other, original));
  other = original;
  other.tick++;
  assert(SameModHumanTicket(other, original));
  for (int self = 1; self <= 4; self++) {
    auto guest = f;
    guest[9] = self;
    int next = 1;
    for (int i = 0; i < 3; i++) {
      if (next == self)
        next++;
      guest[16 + 6 * i] = next++;
    }
    assert(DecodeModHumanPresentation(guest.data(), 34, 90, 2, 0, p) &&
           p.self == uint32_t(self));
  }
  for (int total = 2; total <= 3; total++) {
    auto smaller = f;
    smaller[8] = (1 << total) - 1;
    smaller[11] = total - 1;
    assert(DecodeModHumanPresentation(smaller.data(), 16 + 6 * (total - 1), 90,
                                      2, 0, p));
    assert(p.count == uint32_t(total - 1));
  }
  // Local schema 3: exact bytes of different names follow pose order.
  std::array<int32_t,133> named{};
  std::copy(f.begin(),f.end(),named.begin());
  named[0]=3;
  named[34]=1;named[35]='A';
  named[67]=4; // Arabic letters (U+0639 U+0644)
  named[68]=0xd8;named[69]=0xb9;named[70]=0xd9;named[71]=0x84;
  named[100]=4; // supplementary Unicode scalar
  named[101]=0xf0;named[102]=0x9f;named[103]=0x98;named[104]=0x80;
  assert(DecodeModHumanPresentation(named.data(),named.size(),90,2,0,p));
  assert(p.bodies[0].peer==2&&p.bodies[0].nameLength==1&&p.bodies[0].name[0]=='A');
  assert(p.bodies[1].peer==3&&p.bodies[1].nameLength==4&&p.bodies[1].name[2]==0xd9);
  assert(p.bodies[2].peer==4&&p.bodies[2].nameLength==4&&p.bodies[2].name[3]==0x80);
  const auto goodNamed=p;
  auto malformed=named;
  malformed[69]=0x7f;
  assert(!DecodeModHumanPresentation(malformed.data(),malformed.size(),90,2,0,p));
  malformed=named;malformed[36]=1; // nonzero padding
  assert(!DecodeModHumanPresentation(malformed.data(),malformed.size(),90,2,0,p));
  malformed=named;malformed[100]=3; // truncated supplementary scalar
  assert(!DecodeModHumanPresentation(malformed.data(),malformed.size(),90,2,0,p));
  assert(!DecodeModHumanPresentation(named.data(),named.size()-1,90,2,0,p));
  assert(p.bodies[1].name==goodNamed.bodies[1].name&&SameModHumanTicket(p,goodNamed));
  std::cout<<"MOD_HUMAN_ROSTER_LABEL_DECODE_PASS exact UTF-8 and peer order, malformed bytes rejected; synthetic only\n";
  // Synthetic projected-depth intervals, not world Z or peer number.
  gpu::State target;
  target.rt.header=100; target.zs.header=200;
  target.viewport={0,0,64,64,0,1};
  OriginalWorldCameraFrame camera;
  camera.view={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
  camera.projection=camera.view;
  ModHumanPresentation overlap;
  overlap.self=1; overlap.count=2;
  overlap.bodies[0]={2,0,-85,25,0,4};
  overlap.bodies[1]={3,0,-85,75,0,4};
  const std::array<uint32_t,3> originalOrder{0,1,2}, farFirst{1,0,2};
  assert(ModHumanDrawOrder(target,camera,overlap)==farFirst);
  camera.projection[10]=-1; camera.projection[14]=1;
  assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
  camera.projection=camera.view;
  overlap.bodies[1].z=30;
  assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
  overlap.bodies[1].z=100; // intersects clip boundary: no new rejection
  assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
  overlap.count=3;
  camera.projection[10]=.5f;
  overlap.bodies[0].z=75;
  overlap.bodies[1].z=25;
  overlap.bodies[2]={4,0,-85,125,0,4};
  const std::array<uint32_t,3> threeFarFirst{2,0,1};
  assert(ModHumanDrawOrder(target,camera,overlap)==threeFarFirst);
  std::cout<<"MOD_HUMAN_PROJECTED_DEPTH_ORDER_PASS separated intervals, reversed projection and ambiguous fallback; SYNTHETIC SOURCE ONLY\n";
  // A retained, clipped position is not part of the visible batch. In
  // every roster slot, the two recent poses must keep their depth order.
  camera.projection=camera.view;
  for(uint32_t hidden=0;hidden<3;++hidden){
    uint32_t near=3,far=3;
    for(uint32_t i=0;i<3;++i){
      auto& body=overlap.bodies[i];
      body={i+2,0,-85,50000,0,0};
      if(i==hidden)continue;
      body.flags=4;
      if(near==3){near=i;body.z=25;}
      else{far=i;body.z=75;}
    }
    auto expected=originalOrder;
    expected[near]=far;expected[far]=near;
    assert(ModHumanDrawOrder(target,camera,overlap)==expected);
    camera.projection[10]=-1;camera.projection[14]=1;
    assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
    camera.projection=camera.view;
    // Recent source eligibility is not proof of raster visibility. An
    // entire body beyond one depth plane must not block the remaining pair.
    overlap.bodies[hidden].flags=4;
    assert(ModHumanDrawOrder(target,camera,overlap)==expected);
    overlap.bodies[hidden].z=-50000;
    assert(ModHumanDrawOrder(target,camera,overlap)==expected);
    camera.projection[10]=-1;camera.projection[14]=1;
    assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
    camera.projection=camera.view;
    // A partially clipped body remains ambiguous, even when its anchor
    // is outside the depth volume. Preserve conservative fallback.
    overlap.bodies[hidden].z=105;
    assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
    overlap.bodies[hidden].z=-5;
    assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
    overlap.bodies[hidden].flags=0;
    overlap.bodies[far].flags=0;
    assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
  }
  std::cout<<"MOD_HUMAN_VISIBLE_DEPTH_ORDER_PASS hidden clipped roster slots do not block recent peers, partial clipped fallback retained; SYNTHETIC SOURCE ONLY\n";
  std::cout<<"MOD_HUMAN_WHOLE_DEPTH_CLIP_ORDER_PASS fully outside either depth plane cannot disable pair ordering, partial clipping conservative; SYNTHETIC SOURCE ONLY\n";
  // A body that straddles near/far is normally ambiguous. When ALL its
  // vertices lie beyond one lateral clip plane it cannot cover the two
  // visible bodies. Preserve its original index; this is not draw culling.
  const std::array<std::array<int32_t,2>,4> outside{{
      {{-50000,-85}},{{50000,-85}},{{0,-50000}},{{0,50000}}}};
  const std::array<std::array<int32_t,2>,4> partial{{
      {{-105,-85}},{{105,-85}},{{0,-255}},{{0,95}}}};
  camera.projection=camera.view;
  for(uint32_t excluded=0;excluded<3;++excluded){
    uint32_t near=3,far=3;
    for(uint32_t i=0;i<3;++i){
      overlap.bodies[i]={i+2,0,-85,25,0,4};
      if(i==excluded)continue;
      if(near==3)near=i;
      else{far=i;overlap.bodies[i].z=75;}
    }
    auto expected=originalOrder;
    expected[near]=far;expected[far]=near;
    for(int32_t depth:{-5,105}){
      for(size_t side=0;side<outside.size();++side){
        auto& b=overlap.bodies[excluded];
        b.x=outside[side][0];b.y=outside[side][1];b.z=depth;
        assert(ModHumanDrawOrder(target,camera,overlap)==expected);
        camera.projection[10]=-1;camera.projection[14]=1;
        assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
        camera.projection=camera.view;
        // Some vertices are inside both the relevant side and depth
        // planes. We must not claim the body wholly excluded.
        b.x=partial[side][0];b.y=partial[side][1];
        assert(ModHumanDrawOrder(target,camera,overlap)==originalOrder);
      }
    }
  }
  std::cout<<"MOD_HUMAN_WHOLE_SIDE_CLIP_ORDER_PASS side-excluded depth-ambiguous peers preserve other pair order, partial clips retain fallback; SYNTHETIC SOURCE ONLY\n";
  std::cout << "MOD_HUMAN_PRESENTATION_DECODE_PASS full identity and original "
               "scene; no gameplay\n";
}
