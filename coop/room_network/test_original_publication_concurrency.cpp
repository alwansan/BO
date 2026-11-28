// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Production publication guard, synthetic callbacks; no original engine calls.
#include "room_original_post_frame_contract.hpp"
#include <atomic>
#include <cassert>
#include <iostream>
#include <thread>

int main(){
 using blackcoop::OriginalUnitPublicationActivity;
 for(unsigned iteration=0;iteration<512;++iteration){
  OriginalUnitPublicationActivity activity(true);
  const auto generation=activity.Generation();
  std::atomic<bool> attempted=false,entered=false,insideWrite=false,overlap=false;
  std::thread publisher;
  unsigned writes=0;
  assert(activity.TryWithGeneration(generation,[&]{
   insideWrite.store(true);
   publisher=std::thread([&]{
    attempted.store(true);
    const OriginalUnitPublicationActivity::Mutation mutation(activity);
    if(insideWrite.load())overlap.store(true);
    entered.store(true);
   });
   while(!attempted.load())std::this_thread::yield();
   assert(!entered.load());
   ++writes; // synthetic writer + readback remain within the guard
   assert(activity.Generation()==generation);
   insideWrite.store(false);
   return true;
  }));
  publisher.join(); // never wait for a publication callback under the write lease
  assert(entered.load()&&!overlap.load()&&writes==1);
  assert(activity.Generation()>generation);
  assert(!activity.TryWithGeneration(generation,[&]{++writes;return true;}));
  assert(writes==1);

  std::atomic<bool> active=false,release=false;
  const auto current=activity.Generation();
  std::thread activePublisher([&]{
   const OriginalUnitPublicationActivity::Mutation mutation(activity);
   active.store(true);
   while(!release.load())std::this_thread::yield();
  });
  while(!active.load())std::this_thread::yield();
  assert(!activity.TryWithGeneration(current,[&]{++writes;return true;}));
  assert(activity.Generation()==0&&writes==1);
  release.store(true);
  activePublisher.join();
  assert(activity.Generation()>current);
 }
 std::cout<<"PUBLICATION_CONCURRENCY_STRESS_PASS iterations=512 overlap=0 stale_writes=0\n";
}
