// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Diagnostic preload: observe existing checkpoint output; never set a handler,
// alter JNI, invoke game functions, inspect guest bytes or change output payloads.
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <pthread.h>
#include <signal.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace {
using Write=ssize_t(*)(int,const void*,size_t);
using Puts=int(*)(const char*);
Write originalWrite=nullptr;
Puts originalPuts=nullptr;
int traceFd=-1;
struct sigaction baseline[2]{};
bool haveBaseline=false;
void observe(unsigned phase){
 if(traceFd<0)return;
 const int saved=errno;
 sigset_t mask;
 const bool maskRead=pthread_sigmask(SIG_SETMASK,nullptr,&mask)==0;
 stack_t stack{};
 const bool stackRead=sigaltstack(nullptr,&stack)==0;
 for(unsigned i=0;i<2;++i){
  const int sig=i==0?SIGSEGV:SIGABRT;
  struct sigaction current{};
  if(sigaction(sig,nullptr,&current)!=0)continue;
  if(!haveBaseline)baseline[i]=current;
  char row[160];
  const int n=std::snprintf(row,sizeof(row),"GUEST_PART_SIGNAL %u %ld %u %u %u %u %u %u\n",
      phase,static_cast<long>(syscall(SYS_gettid)),i,
      unsigned(current.sa_handler==SIG_DFL),unsigned(current.sa_handler==SIG_IGN),
      unsigned(current.sa_sigaction==baseline[i].sa_sigaction &&
               current.sa_flags==baseline[i].sa_flags),
      maskRead?unsigned(sigismember(&mask,sig)==1):2u,
      stackRead?unsigned((stack.ss_flags&SS_DISABLE)!=0):2u);
  if(n>0&&static_cast<size_t>(n)<sizeof(row))
   syscall(SYS_write,traceFd,row,static_cast<size_t>(n));
 }
 haveBaseline=true;
 errno=saved;
}
__attribute__((constructor)) void initialize(){
 originalWrite=reinterpret_cast<Write>(dlsym(RTLD_NEXT,"write"));
 originalPuts=reinterpret_cast<Puts>(dlsym(RTLD_NEXT,"puts"));
 const char* fd=std::getenv("BO_GUEST_PART_TRACE_FD");
 if(fd)traceFd=std::atoi(fd);
}
}
extern "C" ssize_t write(int fd,const void* bytes,size_t count){
 constexpr char prefix[]="\nBO_ANDROID_PRIVATE_PART_JNI_CHECKPOINT ";
 if(count==sizeof(prefix)+1u && bytes &&
    std::memcmp(bytes,prefix,sizeof(prefix)-1u)==0){
  const char phase=static_cast<const char*>(bytes)[sizeof(prefix)-1u];
  if(phase>='1'&&phase<='5')observe(static_cast<unsigned>(phase-'0'));
 }
 return originalWrite?originalWrite(fd,bytes,count):
     static_cast<ssize_t>(syscall(SYS_write,fd,bytes,count));
}
extern "C" int puts(const char* text){
 if(std::strcmp(text,"BO_ANDROID_PRIVATE_ACTUAL_JNI_VM_READY")==0)observe(0);
 if(originalPuts)return originalPuts(text);
 errno=ENOSYS;return EOF;
}
