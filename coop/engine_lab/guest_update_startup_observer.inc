// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Caller supplies reviewed source state and opt-in; no additional game calls.
static blackcoop::GuestUpdateStartupClock& PrivateUpdateStartupClock(){
    // Intentional process-lifetime lab state: no mutex teardown under a JVM.
    static auto* clock=new blackcoop::GuestUpdateStartupClock(
        [](const char* category,unsigned count){
            std::printf("BO_GUEST_UPDATE_COVERAGE category=%s count=%u\n",category,count);
            std::fflush(stdout);
        });
    return *clock;
}
unsigned PrivateGuestUpdatePadBits(int port){
    return PrivateUpdateStartupEnabled()?PrivateUpdateStartupClock().Read(port):0u;
}
X86_FUNC(__imp__sub_0020F6A0);
X86_FUNC(sub_0020F6A0){
    bool armed=false;
    if(PrivateUpdateStartupEnabled()){
        const auto state=PrivateReadStartupState();
        armed=PrivateUpdateStartupClock().Begin(state.eligible,state.running);
    }
    struct Leave {
        bool armed;
        ~Leave(){if(armed)PrivateUpdateStartupClock().End();}
    } leave{armed};
    // Preserve incoming context, results, flags, stack and exceptions.
    __imp__sub_0020F6A0(ctx,base);
}
