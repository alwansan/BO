// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_remote_human_motion_contract.hpp"
#include <cassert>
#include <iostream>
static void TestDiscontinuousMotion(){
 using blackcoop::OriginalRemoteHumanMotionPlan;
 for(uint64_t gap:{350u,351u,1000u}){
  OriginalRemoteHumanMotionPlan plan;
  plan.Observe(1,2,1,0,0,1000);
  plan.Observe(1,2,2,30,0,1100);
  plan.Observe(1,2,3,60,0,1200);
  assert(plan.Walking());
  // Replays and backwards clock cannot move the last accepted baseline.
  plan.Observe(1,2,3,9000,0,1300);
  plan.Observe(1,2,4,9000,0,1199);
  plan.Observe(1,2,4,300,0,1200+gap);
  assert(plan.Valid()&&plan.Walking()==(gap==350u));
  assert(plan.DesiredClip()==(gap==350u?2u:1u));
  plan.Observe(1,2,4,9000,0,1250+gap);
  plan.Observe(1,2,5,330,0,1300+gap);
  assert(plan.Walking()==(gap==350u));
  plan.Observe(1,2,6,360,0,1400+gap);
  assert(plan.Walking()&&plan.DesiredClip()==2u);
 }
 // A pending, single fresh movement before the gap is not reusable.
 OriginalRemoteHumanMotionPlan plan;
 plan.Observe(1,2,1,0,0,1000);
 plan.Observe(1,2,2,30,0,1100);
 plan.Observe(1,2,3,300,0,1451);
 assert(!plan.Walking());
 plan.Observe(1,2,4,330,0,1551);
 assert(!plan.Walking());
 plan.Observe(1,2,5,360,0,1651);
 assert(plan.Walking());
 std::cout<<"ORIGINAL_REMOTE_HUMAN_MOTION_GAP_RESET_PASS inclusive 350ms, first returning sample idle beyond gap, fresh two-sample recovery and no replay renewal; synthetic visual only\n";
}
int main(){
 TestDiscontinuousMotion();
 using blackcoop::OriginalRemoteHumanMotionPlan;
 OriginalRemoteHumanMotionPlan plan;
 assert(!plan.Valid()&&plan.DesiredClip()==0);
 plan.Observe(1,2,1,1000,3000,1000);
 assert(plan.Valid()&&plan.DesiredClip()==1&&!plan.Walking());
 plan.Observe(1,2,2,1020,3000,1100);
 assert(plan.DesiredClip()==1);
 plan.Observe(1,2,3,1040,3000,1200);
 assert(plan.DesiredClip()==2&&plan.Walking());
 plan.Observe(1,2,3,1040,3000,1201);
 assert(plan.DesiredClip()==2);
 plan.Observe(1,2,4,1041,3000,1300);
 assert(plan.DesiredClip()==2);
 plan.Observe(1,2,5,1041,3000,1400);
 assert(plan.DesiredClip()==1);
 plan.Observe(1,2,4,5000,3000,1500);
 assert(plan.DesiredClip()==1);
 plan.Observe(1,2,6,5000,3000,2000);
 plan.Observe(1,2,7,9000,3000,2600);
 assert(plan.DesiredClip()==1);
 plan.Observe(2,2,1,5000,3000,2700);
 assert(plan.DesiredClip()==1);
 plan.Observe(2,3,1,5000,3000,2701);
 assert(plan.DesiredClip()==1);
 plan.Observe(0,0,0,0,0,0);
 assert(!plan.Valid()&&plan.DesiredClip()==0);
 std::cout<<"ORIGINAL_REMOTE_HUMAN_MOTION_PASS: source-stamped idle/move, two-sample jitter guard, stale/replay/epoch clear, no extra original actor"<<std::endl;
}
