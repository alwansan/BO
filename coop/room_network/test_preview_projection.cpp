// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Project the actual offline mesh through a synthetic pinhole camera. No game data.
#include "room_mod_human_presentation.hpp"
#include "room_preview_motion.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>

namespace {
constexpr int width=960, height=540;
unsigned char pixels[height][width][3];
struct Point { double x,y; };
Point project(const blackcoop::ModPlaceholderVertex& v) {
  assert(v.z>0);
  return {width/2+440.0*v.x/v.z,height/2+440.0*(1.55-v.y)/v.z};
}
double edge(Point a,Point b,Point p) {
  return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
}
void triangle(Point a,Point b,Point c,uint32_t argb) {
  if(edge(a,b,c)==0)return;
  const int left=std::max(0,int(std::min({a.x,b.x,c.x})));
  const int top=std::max(0,int(std::min({a.y,b.y,c.y})));
  const int right=std::min(width-1,int(std::max({a.x,b.x,c.x})));
  const int bottom=std::min(height-1,int(std::max({a.y,b.y,c.y})));
  for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
    Point p{x+.5,y+.5};
    double u=edge(a,b,p),v=edge(b,c,p),w=edge(c,a,p);
    if((u>=0&&v>=0&&w>=0)||(u<=0&&v<=0&&w<=0))
      for(int i=0;i<3;++i)pixels[y][x][i]=static_cast<unsigned char>(argb>>(16-8*i));
  }
}
}
int main() {
  using namespace blackcoop;
  gpu::State target{};
  target.rt.header=100;target.zs.header=200;
  target.viewport={0,0,width,height,0,1};
  OriginalWorldCameraFrame camera{};
  camera.view={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
  camera.projection=camera.view;
  {
    auto a=camera;
    a.serial=1;
    a.source={1,2,3};
    a.viewport=target.viewport;
    a.view[13]=-1.55f;
    a.projection={880.f/width,0,0,0, 0,880.f/height,0,0, 0,0,1,1, 0,0,-.1f,0};
    auto b=a;
    b.serial=2;
    ModHumanPresentation::Body center{2,0,0,350,-18000,4}, moved=center;
    moved.x=30;
    assert(ComparePreviewMotion(a,center,b,moved)==PreviewMotion::Right);
    assert(ComparePreviewMotion(a,moved,b,center)==PreviewMotion::Left);
    assert(ComparePreviewMotion(a,center,b,center)==PreviewMotion::NoShift);
    b.view[12]=-.30f;
    assert(ComparePreviewMotion(a,center,b,center)==PreviewMotion::CameraDrift);
    assert(ComparePreviewMotion(a,center,b,moved)==PreviewMotion::CameraDrift);
    b.view=a.view;
    b.projection[0]*=1.2f;
    assert(ComparePreviewMotion(a,center,b,moved)==PreviewMotion::CameraDrift);
    b.projection=a.projection;
    assert(ComparePreviewMotion(a,center,a,moved)==PreviewMotion::Invalid);
    moved.z=-350;
    assert(ComparePreviewMotion(a,center,b,moved)==PreviewMotion::Invalid);
    moved.z=350;
    b.source.world++;
    assert(ComparePreviewMotion(a,center,b,moved)==PreviewMotion::Invalid);
  }
  auto emit=[&](int x,int z,int yaw,uint32_t peer=2,int intent=0){
    ModBodyDraw draw;
    const auto color=ModHumanPadIntentColor(peer==1?0xffffc040u:0xff40c0ffu,intent);
    assert(PrepareModHumanMarkerDraw(target,camera,{peer,x,0,z,yaw,4|intent},color,draw));
    for(int j=0;j<height;++j)for(int i=0;i<width;++i)
      for(auto& channel:pixels[j][i])channel=((i/3+j/3)%2)?32:96;
    for(size_t i=0;i<draw.vertices.size();i+=3){
      const auto* v=&draw.vertices[i];
      triangle(project(v[0]),project(v[1]),project(v[2]),v[0].argb);
    }
    return std::fwrite(pixels,sizeof(pixels),1,stdout)==1;
  };
  for(int x:{-100,-60,-30,0,30,60,100})
    if(!emit(x,350,-18000))return 1;
  for(int yaw:{-17000,-16000,-15000,15000,16000,17000})
    if(!emit(0,450,yaw))return 1;
  for(int peer:{1,2})for(int intent=0;intent<=3;++intent)
    if(!emit(0,450,-16000,peer,intent))return 1;
  for(int side:{-1,1})for(int z:{300,350,400})
    if(!emit(side*100,z,-side*15000))return 1;
  for(int side:{-1,1}){
    if(!emit(side*50,350,-side*16000))return 1;
    if(!emit(0,550,side*17000))return 1;
    if(!emit(side*100,650,-side*17000))return 1;
    if(!emit(side*100,350,-side*16000))return 1;
    if(!emit(side*100,450,-side*17000))return 1;
    if(!emit(side*50,550,-side*17000))return 1;
  }
}
