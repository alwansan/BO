/* Owned C++17 typed exception, nested rethrow and scope retirement.
   No exception is allowed to cross the JNI entry boundary. */
#include <jni.h>
#include <exception>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
#if !defined(__cpp_exceptions) || !defined(__cpp_rtti)
#error Exceptions and RTTI are required.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, TID_MATCHES, ENTRY_DEPTH_ZERO, GUARDS_CONSTRUCTED, GUARDS_DESTROYED, UNWIND_DESTRUCTORS, NORMAL_DESTRUCTORS, PEAK_LIVE_GUARDS, LIVE_GUARDS_AFTER, THROW_SITES, MIDDLE_CATCHES, RETHROWS, OUTER_CATCHES, TYPED_RTTI_MATCH, SAME_EXCEPTION_OBJECT, EXCEPTION_CODE, WHAT_MATCHES, CATCH_DEPTH_ZERO, RECOVERY_VALUE, EXIT_DEPTH_ZERO, CALLER_RETAINED, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=16 };
static void need(bool ok) noexcept { if(!ok)std::abort(); }
class OwnedFailure final : public std::exception {
    int code_;
public:
    explicit OwnedFailure(int code) noexcept : code_(code) {}
    int code() const noexcept { return code_; }
    const char *what() const noexcept override { return "blacklab-owned-cpp61"; }
};
struct State {
    jlong v[FIELD_COUNT+TRACE_SIZE]{};
    int events=0, live=0;
    const OwnedFailure *caught=nullptr;
    void mark(int event) noexcept {
        need(events<TRACE_SIZE);
        v[FIELD_COUNT+events++]=event;
    }
};
class Guard {
    State &s_;
    int exit_, baseline_;
    bool expectUnwind_;
public:
    Guard(State &s,int enter,int exit,bool expectUnwind) noexcept
      :s_(s),exit_(exit),baseline_(std::uncaught_exceptions()),expectUnwind_(expectUnwind) {
        need(baseline_==0);
        ++s_.live; ++s_.v[GUARDS_CONSTRUCTED];
        if(s_.live>s_.v[PEAK_LIVE_GUARDS])s_.v[PEAK_LIVE_GUARDS]=s_.live;
        s_.mark(enter);
    }
    Guard(const Guard&)=delete;
    Guard& operator=(const Guard&)=delete;
    ~Guard() noexcept {
        int depth=std::uncaught_exceptions()-baseline_;
        need(depth==(expectUnwind_?1:0)&&s_.live>0);
        ++s_.v[depth==1?UNWIND_DESTRUCTORS:NORMAL_DESTRUCTORS];
        ++s_.v[GUARDS_DESTROYED]; --s_.live; s_.mark(exit_);
    }
};
__attribute__((noinline)) static void leaf(State &s) {
    Guard inner(s,4,6,true);
    ++s.v[THROW_SITES];s.mark(5);
    throw OwnedFailure(6101);
}
__attribute__((noinline)) static void middle(State &s) {
    Guard frame(s,3,9,true);
    try {
        leaf(s);
        need(false);
    } catch(const OwnedFailure &e) {
        need(e.code()==6101&&std::strcmp(e.what(),"blacklab-owned-cpp61")==0);
        need(std::uncaught_exceptions()==0&&s.live==2);
        ++s.v[MIDDLE_CATCHES];++s.v[WHAT_MATCHES];++s.v[CATCH_DEPTH_ZERO];
        s.caught=&e;s.mark(7);
        ++s.v[RETHROWS];s.mark(8);
        throw;
    }
    need(false);
}
__attribute__((noinline)) static int recovery(State &s,int value) {
    Guard frame(s,11,13,false);
    need(std::uncaught_exceptions()==0&&s.live==2&&s.caught==nullptr);
    s.mark(12);return value+36;
}
__attribute__((noinline)) static void scenario(State &s) {
    Guard outer(s,2,15,false);
    try {
        middle(s);
        need(false);
    } catch(const std::exception &e) {
        const auto *typed=dynamic_cast<const OwnedFailure*>(&e);
        s.v[TYPED_RTTI_MATCH]=typed!=nullptr;
        need(typed!=nullptr&&s.caught!=nullptr);
        s.v[SAME_EXCEPTION_OBJECT]=typed==s.caught;
        need(s.v[SAME_EXCEPTION_OBJECT]&&typed->code()==6101);
        need(std::strcmp(e.what(),"blacklab-owned-cpp61")==0);
        need(std::uncaught_exceptions()==0&&s.live==1);
        s.v[EXCEPTION_CODE]=typed->code();
        ++s.v[OUTER_CATCHES];++s.v[WHAT_MATCHES];++s.v[CATCH_DEPTH_ZERO];
        s.caught=nullptr;s.mark(10);
    }
    s.v[RECOVERY_VALUE]=recovery(s,37);
    need(s.v[RECOVERY_VALUE]==73&&s.live==1&&s.caught==nullptr);
    s.mark(14);
}
extern "C" JNIEXPORT jlongArray JNICALL
Java_org_blacklab_armcppunwindprobe_ArmCppUnwindProbe_observe(JNIEnv *env,jclass cls,jint uid,jint pid,jint tid){
    (void)cls;
    State s;
    s.v[MACHINE]=183;s.v[POINTER_BYTES]=sizeof(void *);
    s.v[UID_MATCHES]=getuid()==static_cast<uid_t>(uid);
    s.v[PID_MATCHES]=getpid()==static_cast<pid_t>(pid);
    s.v[TID_MATCHES]=gettid()==static_cast<pid_t>(tid);
    s.v[ENTRY_DEPTH_ZERO]=std::uncaught_exceptions()==0;
    need(s.v[UID_MATCHES]&&s.v[PID_MATCHES]&&s.v[TID_MATCHES]&&s.v[ENTRY_DEPTH_ZERO]);
    s.mark(1);
    // An unexpected exception cannot escape to the JVM or become PASS.
    try { scenario(s); } catch(...) { return nullptr; }
    s.v[LIVE_GUARDS_AFTER]=s.live;
    s.v[EXIT_DEPTH_ZERO]=std::uncaught_exceptions()==0;
    s.v[CALLER_RETAINED]=getuid()==static_cast<uid_t>(uid)&&
        getpid()==static_cast<pid_t>(pid)&&gettid()==static_cast<pid_t>(tid);
    need(s.live==0&&s.caught==nullptr&&s.v[EXIT_DEPTH_ZERO]&&s.v[CALLER_RETAINED]);
    need(s.v[GUARDS_CONSTRUCTED]==4&&s.v[GUARDS_DESTROYED]==4&&
         s.v[UNWIND_DESTRUCTORS]==2&&s.v[NORMAL_DESTRUCTORS]==2&&
         s.v[OUTER_CATCHES]==1&&s.v[RETHROWS]==1);
    s.mark(16);s.v[EVENT_COUNT]=s.events;need(s.events==TRACE_SIZE);
    jlongArray out=env->NewLongArray(FIELD_COUNT+TRACE_SIZE);
    if(out!=nullptr)env->SetLongArrayRegion(out,0,FIELD_COUNT+TRACE_SIZE,s.v);
    return out;
}
