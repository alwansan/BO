#include "room_mod_human_presentation.hpp"
#include <cassert>
#include <iostream>
#include <limits>
static void TestVisualMotion(){
  using namespace blackcoop;
  ModHumanPresentation p{};
  p.originalEpisode=1;p.level=2;p.epoch=3;p.revision=4;p.tokenLo=5;
  p.participants=15;p.self=1;p.tick=7;p.count=3;
  p.bodies[0]={2,100,200,300,17900,4};
  p.bodies[1]={3,400,500,600,0,4};
  p.bodies[2]={4,700,800,900,0,0};
  ModHumanVisualMotion motion;
  auto draw=motion.Render(p,0x10000,1,1000);
  assert(draw.bodies[0].x==100&&draw.bodies[2].flags==0);
  auto next=p;++next.tick;
  next.bodies[0]={2,200,240,260,-17900,5};
  next.bodies[1].x=900; // large discontinuity: snap independently
  next.bodies[2].x=750;next.bodies[2].flags=4; // first fresh pose: snap
  next.bodies[0].nameLength=1;next.bodies[0].name[0]='A';
  draw=motion.Render(next,0x10000,2,1100);
  assert(draw.tick==next.tick&&draw.bodies[0].x==100&&draw.bodies[0].flags==5);
  assert(draw.bodies[0].nameLength==1&&draw.bodies[0].name[0]=='A');
  assert(draw.bodies[1].x==900&&draw.bodies[2].x==750);
  draw=motion.Render(next,0x10000,3,1150);
  assert(draw.bodies[0].x==150&&draw.bodies[0].y==220&&draw.bodies[0].z==280&&
         draw.bodies[0].yaw==18000&&draw.bodies[0].flags==5);
  assert(draw.bodies[1].x==900&&draw.bodies[2].x==750);
  draw=motion.Render(next,0x10000,4,1200);
  assert(draw.bodies[0].x==200&&draw.bodies[0].yaw==-17900);
  draw=motion.Render(next,0x10000,5,1220);
  assert(draw.bodies[0].x==200); // no extrapolation or restart on duplicate
  auto newer=next;++newer.tick;newer.bodies[0].x=280;newer.bodies[0].flags=4;
  draw=motion.Render(newer,0x10000,6,1230);
  assert(draw.bodies[0].x==200&&draw.bodies[0].flags==4);
  draw=motion.Render(newer,0x10000,7,1255);
  assert(draw.bodies[0].x==220); // 25ms of a 100ms transition
  auto rapid=newer;++rapid.tick;rapid.bodies[0].x=300;
  draw=motion.Render(rapid,0x10000,8,1280);
  assert(draw.bodies[0].x==240); // retarget from in-flight sample
  draw=motion.Render(rapid,0x10000,9,1305);
  assert(draw.bodies[0].x==270); // half of the new 50ms transition
  draw=motion.Render(rapid,0x10000,10,1330);
  assert(draw.bodies[0].x==300);
  auto retired=rapid;++retired.tick;retired.bodies[0].flags=0;
  draw=motion.Render(retired,0x10000,11,1340);
  assert(draw.bodies[0].flags==0);
  auto revived=retired;++revived.tick;revived.bodies[0].flags=4;revived.bodies[0].x=320;
  draw=motion.Render(revived,0x10000,12,1350);
  assert(draw.bodies[0].x==320); // no blend across source omission
  auto missed=revived;++missed.tick;missed.bodies[0].x=340;
  draw=motion.Render(missed,0x10000,14,1360);
  assert(draw.bodies[0].x==340); // skipped camera frame
  auto replacement=missed;++replacement.tick;++replacement.tokenLo;
  replacement.bodies[0].x=350;
  draw=motion.Render(replacement,0x10000,15,1370);
  assert(draw.bodies[0].x==350); // new exact ticket, snap
  auto gap=replacement;++gap.tick;gap.bodies[0].x=370;
  draw=motion.Render(gap,0x10000,16,1600);
  assert(draw.bodies[0].x==370);
  auto rollback=gap;++rollback.tick;rollback.bodies[0].x=380;
  draw=motion.Render(rollback,0x10000,17,1599);
  assert(draw.bodies[0].x==380);
  auto skipped=rollback;skipped.tick+=2;skipped.bodies[0].x=390;
  draw=motion.Render(skipped,0x10000,18,1601);
  assert(draw.bodies[0].x==390);
  motion.Reset();
  ++skipped.tick;skipped.bodies[0].x=400;
  draw=motion.Render(skipped,0x10000,19,1610);
  assert(draw.bodies[0].x==400);
  std::cout<<"MOD_HUMAN_BOUNDED_VISUAL_MOTION_PASS three independent peers, bounded positions and shortest heading, no extrapolation or authority renewal; synthetic only\n";
}
static void TestPeerLocalVisualMotionBreak(){
  using namespace blackcoop;
  ModHumanPresentation p{};
  p.originalEpisode=1;p.level=2;p.epoch=3;p.revision=4;p.tokenLo=5;
  p.participants=15;p.self=1;p.tick=7;p.count=3;
  for(size_t i=0;i<p.count;++i)
    p.bodies[i]={static_cast<uint32_t>(i+2),static_cast<int32_t>(100+300*i),0,0,0,4};
  // Exercise each possible rejected peer, preserving both other tracks.
  for(size_t lost=0;lost<p.count;++lost){
    ModHumanVisualMotion motion;
    const auto base=motion.Render(p,0x10000,1,1000);
    auto next=p;++next.tick;
    for(auto& b:next.bodies)b.x+=100;
    auto draw=motion.Render(next,0x10000,2,1100);
    for(size_t i=0;i<p.count;++i)assert(draw.bodies[i].x==base.bodies[i].x);
    motion.BreakPeer(0);motion.BreakPeer(5); // invalid IDs are inert
    motion.BreakPeer(p.bodies[lost].peer);
    motion.BreakPeer(p.bodies[lost].peer); // repeated rejection is idempotent
    draw=motion.Render(next,0x10000,3,1150);
    for(size_t i=0;i<p.count;++i)
      assert(draw.bodies[i].x==p.bodies[i].x+(i==lost?100:50));
    auto newer=next;++newer.tick;
    for(auto& b:newer.bodies)b.x+=100;
    draw=motion.Render(newer,0x10000,4,1200);
    for(size_t i=0;i<p.count;++i)
      assert(draw.bodies[i].x==p.bodies[i].x+(i==lost?200:100));
    draw=motion.Render(newer,0x10000,5,1250);
    for(size_t i=0;i<p.count;++i){
      assert(draw.bodies[i].x==p.bodies[i].x+(i==lost?200:150));
      assert(draw.bodies[i].flags==newer.bodies[i].flags);
    }
    auto recovered=newer;++recovered.tick;
    for(auto& b:recovered.bodies)b.x+=50;
    draw=motion.Render(recovered,0x10000,6,1300);
    for(size_t i=0;i<p.count;++i)assert(draw.bodies[i].x==newer.bodies[i].x);
    draw=motion.Render(recovered,0x10000,7,1350);
    for(size_t i=0;i<p.count;++i)assert(draw.bodies[i].x==newer.bodies[i].x+25);
    motion.Reset(); // common failure still breaks EVERY track
    ++recovered.tick;
    for(auto& b:recovered.bodies)b.x+=25;
    draw=motion.Render(recovered,0x10000,8,1360);
    for(size_t i=0;i<p.count;++i)assert(draw.bodies[i].x==recovered.bodies[i].x);
  }
  std::cout<<"MOD_HUMAN_PEER_LOCAL_MOTION_CONTINUITY_PASS each peer break snaps only its geometry; other transitions and full reset remain independent; synthetic only\n";
}
static void TestVisualHeading(){
  using namespace blackcoop;
  ModHumanPresentation p{};
  p.originalEpisode=1;p.level=2;p.epoch=3;p.revision=4;p.tokenLo=5;
  p.participants=7;p.self=1;p.tick=7;p.count=2;
  p.bodies[0]={2,100,200,300,0,4};
  p.bodies[1]={3,400,500,600,0,4};
  for(int sign:{-1,1}){
    auto live=p;++live.tick;
    live.bodies[0].yaw=9000*sign;
    assert(ModHumanHeadingStillCurrent(p,live,2));
    live.bodies[0].yaw+=sign;
    assert(!ModHumanHeadingStillCurrent(p,live,2)&&
           ModHumanHeadingStillCurrent(p,live,3));
    ModHumanVisualMotion motion;
    motion.Render(p,0x10000,1,1000);
    live.bodies[0].x+=100;live.bodies[1].yaw=1000*sign;
    auto draw=motion.Render(live,0x10000,2,1100);
    assert(draw.bodies[0].yaw==live.bodies[0].yaw&&draw.bodies[0].x==100&&
           draw.bodies[1].yaw==0);
    draw=motion.Render(live,0x10000,3,1150);
    assert(draw.bodies[0].yaw==live.bodies[0].yaw&&draw.bodies[0].x==150&&
           draw.bodies[1].yaw==500*sign);
  }
  int32_t turn=123;
  assert(ModHumanShortHeadingDelta(18000,-18000,turn)&&turn==0);
  assert(ModHumanShortHeadingDelta(17900,-17900,turn)&&turn==200);
  assert(ModHumanShortHeadingDelta(-17900,17900,turn)&&turn==-200);
  assert(!ModHumanShortHeadingDelta(INT32_MIN,INT32_MAX,turn));
  auto live=p;++live.tick;live.bodies[0].yaw=18000;
  assert(!ModHumanHeadingStillCurrent(p,live,2));
  live.bodies[0].yaw=0;live.bodies[0].flags=0;
  assert(!ModHumanHeadingStillCurrent(p,live,2));
  live=p;--live.tick;
  assert(!ModHumanHeadingStillCurrent(p,live,2));
  live=p;++live.epoch;
  assert(!ModHumanHeadingStillCurrent(p,live,2));
  assert(!ModHumanHeadingStillCurrent(p,p,4));
  // A bounded turn is still smoothed, including the inclusive threshold.
  ModHumanVisualMotion motion;
  motion.Render(p,0x10000,1,1000);
  live=p;++live.tick;live.bodies[0].yaw=9000;
  auto draw=motion.Render(live,0x10000,2,1100);
  assert(draw.bodies[0].yaw==0&&ModHumanHeadingStillCurrent(draw,live,2));
  draw=motion.Render(live,0x10000,3,1150);
  assert(draw.bodies[0].yaw==4500);
  std::cout<<"MOD_HUMAN_HEADING_DISCONTINUITY_PASS shortest arc, inclusive 90 degree cap, independent position and peer continuity; synthetic only\n";
}
int main() {
  TestVisualHeading();
  TestVisualMotion();
  TestPeerLocalVisualMotionBreak();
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
  // Latest same-ticket source must stay within the same 3D displacement
  // budget as smoothing, including for the actual interpolated geometry.
  for(int sign:{-1,1}){
    auto live=status;++live.tick;
    live.bodies[0].x+=200*sign;
    assert(ModHumanPositionStillCurrent(status,live,2));
    live.bodies[0].x+=sign;
    assert(!ModHumanPositionStillCurrent(status,live,2));
    assert(ModHumanPositionStillCurrent(status,live,3));
    live=status;++live.tick;
    live.bodies[0].x+=120*sign;live.bodies[0].y+=160*sign;
    assert(ModHumanPositionStillCurrent(status,live,2));
    live.bodies[0].z+=1;
    assert(!ModHumanPositionStillCurrent(status,live,2));
  }
  auto displayed=status,live=status;
  ++live.tick;displayed.bodies[0].x-=100;live.bodies[0].x+=101;
  assert(ModHumanPositionStillCurrent(status,live,2)&&
         !ModHumanPositionStillCurrent(displayed,live,2));
  live=status;live.bodies[0].flags=0;
  assert(!ModHumanPositionStillCurrent(status,live,2));
  assert(!ModHumanPositionStillCurrent(status,status,4));
  live=status;--live.tick;
  assert(!ModHumanPositionStillCurrent(status,live,2));
  live=status;++live.epoch;
  assert(!ModHumanPositionStillCurrent(status,live,2));
  live=status;live.bodies[0].x=INT32_MAX;displayed.bodies[0].x=INT32_MIN;
  assert(!ModHumanPositionStillCurrent(displayed,live,2));
  std::cout<<"MOD_HUMAN_POSITION_DISPLACEMENT_CAP_PASS inclusive 3D cap, actual displayed geometry, independent peers and scope; synthetic only\n";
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
  {
    ModHumanVisualMotion gait;
    ModHumanPresentation frame{};
    frame.originalEpisode=1;frame.epoch=2;frame.tokenLo=3;frame.revision=4;
    frame.participants=7;frame.self=1;frame.tick=1;frame.count=2;
    frame.bodies[0]={2,0,0,0,0,4};frame.bodies[1]={3,0,0,0,9000,4};
    gait.Render(frame,1,1,1000);
    ++frame.tick;frame.bodies[0].z=35;frame.bodies[1].x=-35;
    gait.Render(frame,1,2,1100);
    const auto walk=gait.Render(frame,1,3,1200);
    assert(walk.bodies[0].stepZ>.084f&&walk.bodies[1].stepX<-.084f);
    ModBodyDraw idle,step;
    assert(PrepareModHumanMarkerDraw(target,camera,frame.bodies[0],0xffffffffu,idle));
    assert(PrepareModHumanMarkerDraw(target,camera,walk.bodies[0],0xffffffffu,step));
    bool arm=false;
    for(size_t i=0;i<idle.vertices.size();++i){
      const auto& a=idle.vertices[i];const auto& b=step.vertices[i];
      assert(a.y==b.y&&a.x==b.x&&a.argb==b.argb);
      if(i/36==2)assert(b.z>a.z+.08f);
      if(i/36==3)assert(b.z<a.z-.08f);
      if(i/36==6&&b.z<a.z-.05f)arm=true;
      if(i/36>=8||i/36==4||i/36==5)assert(a.z==b.z);
    }
    assert(arm);
    gait.BreakPeer(2);
    auto broken=gait.Render(frame,1,4,1210);
    assert(!broken.bodies[0].stepZ&&broken.bodies[1].stepX<-.084f);
    ++frame.tick;frame.bodies[0].z+=35;frame.bodies[1].x-=70;
    gait.Render(frame,1,5,1220);
    const auto reverse=gait.Render(frame,1,6,1320);
    assert(!reverse.bodies[0].stepZ&&reverse.bodies[1].stepX>.084f);
    ++frame.tick;frame.bodies[0].z+=91;
    const auto stopped=gait.Render(frame,1,7,1330);
    assert(!stopped.bodies[0].stepZ&&!stopped.bodies[1].stepX);
    std::cout<<"MOD_REMOTE_STRIDE_PASS paired limbs, opposite travel and peer revocation; synthetic only\n";
  }
  {
    ModHumanPresentation a{};
    a.originalEpisode=1;a.epoch=2;a.revision=1;a.tokenLo=3;
    a.participants=3;a.self=1;a.count=1;a.tick=1;
    a.bodies[0]={2,0,0,0,0,4};
    ModHumanVisualMotion walk;
    walk.Render(a,1,1,1000);
    ++a.tick;a.bodies[0].z=35;
    walk.Render(a,1,2,1100);
    auto b=walk.Render(a,1,3,1200).bodies[0];
    assert(b.stepZ>.084f&&b.stepX==0&&b.z==35&&a.bodies[0].stepZ==0);
    ModBodyDraw idle,moving;
    assert(PrepareModHumanMarkerDraw(target,camera,a.bodies[0],0xffffffffu,idle));
    assert(PrepareModHumanMarkerDraw(target,camera,b,0xffffffffu,moving));
    for(size_t i=0;i<idle.vertices.size();++i){
      const auto& v=idle.vertices[i];const auto& w=moving.vertices[i];
      assert(v.y==w.y&&v.x==w.x&&v.argb==w.argb);
      const auto part=i/36;
      if(part==2)assert(w.z>v.z+.08f);
      if(part==3)assert(w.z<v.z-.08f);
      if(part==6&&v.y<1)assert(w.z<v.z-.05f);
      if(part==4||part==5||part>=8)assert(w.z==v.z);
    }
    ++a.tick;a.bodies[0].z=105;
    walk.Render(a,1,4,1220);
    assert(walk.Render(a,1,5,1320).bodies[0].stepZ<-.084f);
    walk.BreakPeer(2);
    assert(walk.Render(a,1,6,1330).bodies[0].stepZ==0);
    ++a.tick;a.bodies[0].x=35;
    walk.Render(a,1,7,1340);
    assert(walk.Render(a,1,8,1440).bodies[0].stepX==0);
    ++a.tick;a.bodies[0].x=70;
    walk.Render(a,1,9,1450);
    assert(walk.Render(a,1,10,1550).bodies[0].stepX>.084f);
    assert(walk.Render(a,1,11,1601).bodies[0].stepX==0);
    std::cout<<"REMOTE_STRIDE_PASS measured feet, counter-swing, broken peer and stale reset; synthetic only\n";
  }
  {
    ModBodyDraw draw;
    ModHumanDepthInterval depth;
    ModBodyClip clip=ModBodyClip::Unknown;
    ModClipSample sample=ModClipSample::Unknown;
    auto classify=[&](int x,int z){
      ModHumanPresentation::Body b{2,x,-85,z,0,4};
      assert(PrepareModHumanMarkerDraw(target,camera,b,0xffffffffu,draw));
      assert(draw.state.simple[gpu::kMBlendColor/4]==0x424f4831u);
      assert(!draw.state.simple[gpu::kMBlendEnable/4]);
      ModHumanProjectedDepth(draw,camera,depth,nullptr,&clip,&sample);
      return clip;
    };
    assert(classify(0,50)==ModBodyClip::Inside);
    assert(sample==ModClipSample::Inside);
    assert(classify(150,50)==ModBodyClip::Outside);
    assert(sample==ModClipSample::OffRight);
    assert(classify(-150,50)==ModBodyClip::Outside&&sample==ModClipSample::OffLeft);
    assert(classify(0,-80)==ModBodyClip::Outside&&sample==ModClipSample::BeforeNear);
    assert(classify(0,180)==ModBodyClip::Outside&&sample==ModClipSample::BeyondFar);
    assert(classify(150,180)==ModBodyClip::Outside&&sample==ModClipSample::Outside);
    for(int sign:{-1,1}){
      classify(0,50);
      for(auto &v:draw.vertices)v.y+=3.f*sign;
      ModHumanProjectedDepth(draw,camera,depth,nullptr,&clip,&sample);
      assert(clip==ModBodyClip::Outside&&sample==(sign<0?ModClipSample::OffBelow:ModClipSample::OffAbove));
    }
    auto saved=camera.projection;
    camera.projection[15]=-1.f;
    assert(classify(0,50)==ModBodyClip::Outside&&sample==ModClipSample::Behind);
    camera.projection[15]=0.f;
    camera.projection[11]=1.f;
    assert(classify(150,0)==ModBodyClip::Outside&&sample==ModClipSample::Outside);
    camera.projection=saved;
    std::cout<<"PAIR_EXCLUSION_PLANES_PASS synthetic only\n";
    assert(classify(90,50)==ModBodyClip::PartialOrUncertain);
    assert(sample==ModClipSample::Horizontal);
    for(auto &v:draw.vertices)v.y+=.5f;
    ModHumanProjectedDepth(draw,camera,depth,nullptr,&clip,&sample);
    assert(sample==ModClipSample::BothAxes);
    classify(0,50);
    for(auto &v:draw.vertices)v.y+=.5f;
    ModHumanProjectedDepth(draw,camera,depth,nullptr,&clip,&sample);
    assert(sample==ModClipSample::Vertical);
    assert(classify(0,0)==ModBodyClip::PartialOrUncertain);
    assert(sample==ModClipSample::Depth);
    draw.vertices[0].x=std::numeric_limits<float>::quiet_NaN();
    assert(!ModHumanProjectedDepth(draw,camera,depth,nullptr,&clip,&sample)&&clip==ModBodyClip::Unknown);
    assert(sample==ModClipSample::Unknown);
    std::cout<<"PAIR_BODY_CLIP_CLASSIFICATION_PASS synthetic camera only\n";
  }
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
