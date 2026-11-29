// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Read-only signal observation and actual JNI construction. No engine entry,
// guest calls, engine writes or replacement signal handlers.
#include <jni.h>
#include <pthread.h>
#include <signal.h>
#include <cstdio>

namespace {
struct sigaction baseline[2]{};
constexpr int signals[2]{SIGSEGV,SIGABRT};
bool initialized=false;
bool observe(int phase) {
 bool same=true;
 for(unsigned i=0;i<2;++i){
  struct sigaction current{};
  if(sigaction(signals[i],nullptr,&current)!=0)return false;
  if(!initialized)baseline[i]=current;
  const bool equal=current.sa_sigaction==baseline[i].sa_sigaction &&
      current.sa_flags==baseline[i].sa_flags;
  same=equal&&same;
  std::printf("BO_GUEST_PART_SIGNAL %d %u %u %u %u\n",phase,i,
      unsigned(equal),unsigned(current.sa_handler==SIG_DFL),
      unsigned(current.sa_handler==SIG_IGN));
 }
 initialized=true;
 std::fflush(stdout);
 return same;
}
struct Work {JavaVM* vm{};jclass fixture{};bool passed=false;};
void* worker(void* input) {
 auto& w=*static_cast<Work*>(input);
 JNIEnv* env=nullptr;
#ifdef _JAVASOFT_JNI_H_
 const auto attached=w.vm->AttachCurrentThread(reinterpret_cast<void**>(&env),nullptr);
#else
 const auto attached=w.vm->AttachCurrentThread(&env,nullptr);
#endif
 if(attached!=JNI_OK||!env)
  return nullptr;
 const bool before=observe(3);
 const auto ctor=env->GetMethodID(w.fixture,"<init>","()V");
 if(!env->ExceptionCheck()&&ctor){
  const auto instance=env->NewObject(w.fixture,ctor);
  const bool after=observe(4);
  if(!env->ExceptionCheck()&&instance){
   const auto close=env->GetMethodID(w.fixture,"close","()V");
   if(!env->ExceptionCheck()&&close)env->CallVoidMethod(instance,close);
   w.passed=before&&after&&!env->ExceptionCheck();
   env->DeleteLocalRef(instance);
  }
 }
 if(env->ExceptionCheck())env->ExceptionClear();
 w.vm->DetachCurrentThread();
 return nullptr;
}
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_GuestPartJniBoundary_snapshot(JNIEnv*,jclass,jint phase){
 return observe(phase)?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_GuestPartJniBoundary_constructOnNativeThread(JNIEnv* env,jclass){
 Work work;
 if(env->GetJavaVM(&work.vm)!=JNI_OK)return JNI_FALSE;
 const auto cls=env->FindClass("com/racas/black/coop/PrivatePartAuthorityFixture");
 if(!cls||env->ExceptionCheck())return JNI_FALSE;
 work.fixture=static_cast<jclass>(env->NewGlobalRef(cls));
 env->DeleteLocalRef(cls);
 if(!work.fixture)return JNI_FALSE;
 pthread_attr_t attr;
 if(pthread_attr_init(&attr)!=0){env->DeleteGlobalRef(work.fixture);return JNI_FALSE;}
 // Same stack size as pinned SDK runtime/kernel/threads.cpp, not guessed ABI.
 const bool configured=pthread_attr_setstacksize(&attr,64u<<20)==0;
 pthread_t thread{};
 const bool started=configured&&pthread_create(&thread,&attr,worker,&work)==0;
 pthread_attr_destroy(&attr);
 if(started)pthread_join(thread,nullptr);
 env->DeleteGlobalRef(work.fixture);
 return started&&work.passed?JNI_TRUE:JNI_FALSE;
}
