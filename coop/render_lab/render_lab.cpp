// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Asset-free integration test: actual pinned SDK D3D12 + render queue + memory.
#include <windows.h>
#include <imgui.h>
#include <backends/imgui_impl_dx12.h>
#include <backends/imgui_impl_win32.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>
#include "app/app.h"
#include "core/log.h"
#include "gpu/backend.h"
#include "gpu/texture.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "room_mod_placeholder_upload_kernel.hpp"
#include "room_mod_human_presentation.hpp"
#include "room_mod_name_texture.hpp"
#include "room_mod_name_texture_slots.hpp"
#include "room_mod_name_submit.hpp"

namespace kernel { uint8_t* g_base = nullptr; }
namespace app {
static HWND window = nullptr;
Settings& Get() { static Settings s; return s; }
float RenderScale(uint32_t) { return 1.0f; }
bool Widescreen() { return false; }
std::filesystem::path ExeDir() { return std::filesystem::current_path(); }
void* Window() { return window; }
std::recursive_mutex& UiLock() { static std::recursive_mutex m; return m; }
extern const GameInfo kGame{};
} // namespace app

namespace {
constexpr uint32_t kWidth = 64, kHeight = 64, kPitch = kWidth * 4;
constexpr uint32_t kClear = 0xff102030u, kRed = 0xffe02040u, kGreen = 0xff30d060u;
const std::array<float,16> kIdentity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
void Require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

struct OwnedSurface {
    uint32_t header = 0, data = 0;
    gpu::Surface state{};
    explicit OwnedSurface(uint32_t format) {
        data = mem::AllocContiguous(kPitch*kHeight, 0, 0xffffffffu, 4096);
        header = mem::AllocSystem(20);
        Require(data && header, "owned surface allocation failed");
        std::memset(kernel::HostPtr(data), 0xa5, kPitch*kHeight);
        const uint32_t encodedFormat = (format<<8) | (2u<<4) | (1u<<16);
        const uint32_t encodedSize = (kWidth-1) | ((kHeight-1)<<12) | ((kPitch/64-1)<<24);
        const uint32_t physical = mem::PhysicalFromVirtual(data);
        kernel::W32(header, 0x50001u);
        kernel::W32(header+4, physical);
        kernel::W32(header+8, 0);
        kernel::W32(header+12, encodedFormat);
        kernel::W32(header+16, encodedSize);
        state = {header, physical, encodedFormat, encodedSize};
        gpu::TextureDesc decoded;
        Require(gpu::Describe(header, decoded), "SDK did not decode owned surface header");
        Require(decoded.data == data && decoded.width == kWidth && decoded.height == kHeight &&
                decoded.pitch == kPitch && decoded.linear && decoded.format == format,
                "surface ABI does not match pinned SDK texture.cpp");
    }
    // Explicit release only after backend has flushed and has been destroyed.
    void Free() {
        mem::FreeSystem(header); mem::FreeContiguous(data); header=data=0;
    }
};

// This delegates allocation/upload/free to the actual production bridge.
// Instrumentation checks queued resource use has ended before freeing.
template<class Actual>
struct CheckedVertexUpload {
    gpu::Backend& backend;
    Actual actual;
    uint32_t allocated=0, freed=0, quarantined=0;
    bool earlyFree=false, badRelease=false;
    explicit CheckedVertexUpload(gpu::Backend& b):backend(b),actual(b) {}
    bool BackendIs(const gpu::Backend& b) const noexcept { return actual.BackendIs(b); }
    bool Allocate(blackcoop::ModPlaceholderLease& l) {
        if (!actual.Allocate(l)) return false;
        ++allocated; return true;
    }
    bool Upload(const blackcoop::ModPlaceholderLease& l,const void* p,uint32_t n) noexcept {
        return actual.Upload(l,p,n);
    }
    void Free(const blackcoop::ModPlaceholderLease& l) noexcept {
        earlyFree |= backend.Busy(l.header);
        actual.Free(l);
        badRelease |= mem::AllocationSize(l.header)!=0 || mem::AllocationSize(l.data)!=0;
        ++freed;
    }
    void Quarantine(const blackcoop::ModPlaceholderLease& l) noexcept {
        ++quarantined; actual.Quarantine(l);
    }
};
using CheckedUpload=CheckedVertexUpload<blackcoop::ModPlaceholderUploadKernel>;
using CheckedNameUpload=CheckedVertexUpload<blackcoop::ModNameVertexUploadKernel>;

uint32_t Pixel(const OwnedSurface& color,uint32_t x,uint32_t y) {
    return kernel::R32(color.data+y*kPitch+x*4);
}
void ExpectColor(uint32_t actual,uint32_t expected,const char* label) {
    std::printf("%s actual=%08x expected=%08x\n",label,actual,expected);
    for (unsigned shift: {0u,8u,16u,24u})
        Require(std::abs(int((actual>>shift)&255)-int((expected>>shift)&255))<=2,
                "GPU readback pixel mismatch");
}
bool SameInputState(const gpu::State& a,const gpu::State& b) {
    return a.simple==b.simple && a.rs==b.rs && a.tss==b.tss && a.textures==b.textures &&
        a.palettes==b.palettes && a.transforms==b.transforms && a.vsc==b.vsc && a.psc==b.psc &&
        a.vs==b.vs && a.ps==b.ps && a.vs_handle==b.vs_handle &&
        a.streams[0].vb==b.streams[0].vb && a.streams[0].stride==b.streams[0].stride &&
        a.rt.header==b.rt.header && a.zs.header==b.zs.header &&
        a.rt.data==b.rt.data && a.zs.data==b.zs.data && a.viewport.w==b.viewport.w &&
        a.viewport.h==b.viewport.h && a.scissors==b.scissors && a.scissor_count==b.scissor_count;
}
} // namespace

int main() {
    try {
        logx::Init(".", "sdk-render-lab");
        Require(mem::Init(), "actual SDK 4 GiB guest address reservation failed");
        kernel::g_base=mem::Base();
        WNDCLASSW wc{}; wc.lpfnWndProc=DefWindowProcW; wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=L"BOAssetFreeRenderLab";
        Require(RegisterClassW(&wc)!=0,"RegisterClass failed");
        app::window=CreateWindowExW(0,wc.lpszClassName,L"BO SDK WARP lab",WS_OVERLAPPEDWINDOW,
                                   0,0,128,128,nullptr,nullptr,wc.hInstance,nullptr);
        Require(app::window!=nullptr,"hidden window creation failed");
        IMGUI_CHECKVERSION(); ImGui::CreateContext();
        Require(ImGui_ImplWin32_Init(app::window),"ImGui Win32 initialization failed");
        // Actual SDK renderer and actual SDK deferred queue, no fake backend.
        auto backend=gpu::CreateThreadedBackend(gpu::CreateBackend());
        Require(backend && backend->Init(kWidth,kHeight),"actual SDK WARP Backend::Init failed");
        blackcoop::ModNameTextureSlots nameSlots(*backend);
        Require(nameSlots.ReserveBeforeFirstDraw(*backend),"bounded name texture reservation failed");
        OwnedSurface color(0x12),depth(0x2e); // LIN_A8R8G8B8 / LIN_D24S8.
        gpu::State original;
        original.rt=color.state; original.zs=depth.state;
        original.viewport={0,0,kWidth,kHeight,0,1}; original.rs[gpu::kRsZEnable]=1;
        // Sentinel input state is deliberately unsuitable for rendering; the
        // placeholder helper must build its own detached FVF/transform state.
        // The real queue snapshots EVERY bound resource header even for Clear:
        // use a valid lab-owned header as the deliberately unwanted binding.
        original.vs_handle=0xdead; original.textures.fill(color.header);
        original.transforms[2].fill(17); original.transforms[3].fill(19);
        const gpu::State before=original;
        CheckedUpload upload(*backend);
        CheckedVertexUpload<blackcoop::ModVertexUploadKernel<
            sizeof(blackcoop::ModPlaceholderDraw::vertices),8>> boxUpload(*backend);
        const auto memoryBefore=mem::Query();
        auto sync=[&]{ backend->Sync(color.data,kPitch*kHeight); };
        auto clear=[&](float z){
            backend->Clear(original,0,nullptr,gpu::kClearTarget|gpu::kClearZ,kClear,z,0);
            sync();
            ExpectColor(Pixel(color,32,32),kClear,"owned_clear_center");
        };
        auto draw=[&](float z,uint32_t argb){
            blackcoop::ModPlaceholderDraw packet;
            Require(blackcoop::PrepareModPlaceholderDraw(original,kIdentity,kIdentity,
                    {0,-0.4f,z,0.8f,0.8f,0.08f,argb},packet),"placeholder preparation failed");
            Require(blackcoop::SubmitModPlaceholder(*backend,boxUpload,packet,[]{return true;})==
                    blackcoop::ModPlaceholderSubmitResult::Completed,"fenced submission did not complete");
            sync();
            Require(SameInputState(original,before),"original input SDK state changed");
            ExpectColor(Pixel(color,2,2),kClear,"outside_box_unchanged");
        };
        clear(1.0f);
        draw(0.25f,kRed);
        ExpectColor(Pixel(color,32,32),kRed,"visible_mod_box");
        // Placeholder MUST NOT write depth: this farther box remains visible.
        draw(0.70f,kGreen);
        ExpectColor(Pixel(color,32,32),kGreen,"far_box_proves_no_placeholder_depth_write");
        // Clear an owned depth plane in front: actual depth test must reject box.
        clear(0.1f);
        draw(0.45f,kRed);
        ExpectColor(Pixel(color,32,32),kClear,"owned_depth_occludes_box");
        // Same geometry becomes visible after the owned depth buffer is cleared.
        clear(1.0f);
        draw(0.45f,kGreen);
        ExpectColor(Pixel(color,32,32),kGreen,"depth_clear_restores_visibility");
        // Work16: the actual Java facade layout -> bounded native decode ->
        // three mod-owned markers -> the same REAL SDK queue and fenced IO.
        // Synthetic ticket/scene/camera deliberately; no BLACK runtime claim.
        clear(1.0f);
        const std::array<int32_t,34> humans{
            2,1,2,0,1,1,0,123,15,1,1,3,0,1,2,3,
            2,-60,-85,60,0,4,3,0,-85,60,0,4,4,60,-85,60,0,4};
        blackcoop::ModHumanPresentation people;
        Require(blackcoop::DecodeModHumanPresentation(humans.data(),humans.size(),1,2,0,people),
                "full-ticket human presentation decode failed");
        blackcoop::OriginalWorldCameraFrame syntheticCamera;
        syntheticCamera.view=kIdentity;syntheticCamera.projection=kIdentity;
        Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,syntheticCamera,
                    people,[](uint32_t){return true;})==3,"three human markers did not complete");
        sync();
        ExpectColor(Pixel(color,13,32),0xff40c0ffu,"peer_two_marker");
        ExpectColor(Pixel(color,32,32),0xff70e080u,"peer_three_marker");
        ExpectColor(Pixel(color,51,32),0xffd080ffu,"peer_four_marker");
        ExpectColor(Pixel(color,2,2),kClear,"human_markers_exterior_unchanged");
        // Distinguish a full silhouette from the old solid marker on the
        // actual target. Accept either readback Y orientation, never a
        // solid fill or a missing body. At +/- .61 the centre ray passes
        // through the helmet on one end and between the legs on the other.
        const bool gapAt12=Pixel(color,32,12)==kClear;
        const uint32_t legs=gapAt12?12u:51u;
        ExpectColor(Pixel(color,32,legs),kClear,"body_clear_between_legs");
        ExpectColor(Pixel(color,29,legs),0xff70e080u,"body_left_leg");
        ExpectColor(Pixel(color,34,legs),0xff70e080u,"body_right_leg");
        ExpectColor(Pixel(color,32,63-legs),0xff70e080u,"body_helmet");
        ExpectColor(Pixel(color,38,63-legs),kClear,"body_outside_helmet");
        std::cout<<"MOD_BODY_SILHOUETTE_PIXEL_PASS synthetic camera and poses only\n";
        const auto beforeRejected=upload.allocated;
        Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,syntheticCamera,
                    people,[](uint32_t){return false;})==0&&upload.allocated==beforeRejected,
                "rejected presentation scope allocated or drew");
        // Independent synthetic view configurations for the two local roles.
        // Clear between them: these are sequential views of owned test surfaces,
        // not concurrent engines, real Android cameras or a shared game world.
        // The non-unit diagonal projection factors are intentional: sampling
        // an identity-only location must remain clear, while the projected
        // opposite peer must produce its actual readback color.
        const std::array<int32_t,22> hostView{
            2,11,0,1,7,3,0,123,3,1,2,1,0,1,2,3,
            2,50,-85,60,0,4};
        const std::array<int32_t,22> guestView{
            2,29,0,1,7,3,0,123,3,2,2,1,0,1,2,3,
            1,-50,-85,60,0,4};
        auto checkRole = [&](const std::array<int32_t,22>& frame, uint32_t episode,
                             uint32_t self, float horizontalScale, uint32_t peerX,
                             uint32_t selfX, uint32_t identityOnlyX, uint32_t peerColor,
                             const char* peerLabel, const char* selfLabel,
                             const char* projectionLabel) {
            blackcoop::ModHumanPresentation remote;
            Require(blackcoop::DecodeModHumanPresentation(frame.data(), frame.size(),
                        episode,0,1,remote), "reciprocal role decode failed");
            Require(remote.self==self && remote.count==1 &&
                        remote.bodies[0].peer==3-self,
                    "reciprocal role identity failed");
            blackcoop::OriginalWorldCameraFrame camera;
            camera.view=kIdentity;
            camera.projection=kIdentity;
            camera.projection[0]=horizontalScale;
            clear(1.0f);
            Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,camera,
                        remote,[](uint32_t){return true;})==1, "reciprocal role draw incomplete");
            sync();
            ExpectColor(Pixel(color,peerX,32),peerColor,peerLabel);
            ExpectColor(Pixel(color,selfX,32),kClear,selfLabel);
            ExpectColor(Pixel(color,identityOnlyX,32),kClear,projectionLabel);
            Require(SameInputState(original,before),"reciprocal role changed original State");
        };
        // Host: projected peer center +0.75 (x56), width .675 NDC.
        // Guest: projected peer center -0.25 (x24), width .225 NDC.
        // Identity-only positions x42/x16 lie outside the respective new box.
        checkRole(hostView,11,1,1.5f,58,8,42,0xff40c0ffu,
                  "host_readback_guest_peer","host_self_absent","host_identity_only_clear");
        checkRole(guestView,29,2,0.5f,24,40,16,0xffffc040u,
                  "guest_readback_host_peer","guest_self_absent","guest_identity_only_clear");
        // Same original production submitter, both reciprocal synthetic roles.
        // Color alone denotes momentary input intent, not a weapon or jump.
        const std::array<uint32_t,4> guestIntentColors{
            0xff40c0ffu,0xff9f809fu,0xff40df9fu,0xff9fdfffu};
        const std::array<uint32_t,4> hostIntentColors{
            0xffffc040u,0xffff8040u,0xff9fdf40u,0xffffdf9fu};
        const std::array<const char*,4> guestIntentLabels{
            "guest_intent_released","guest_intent_rt","guest_intent_a","guest_intent_both"};
        const std::array<const char*,4> hostIntentLabels{
            "host_intent_released","host_intent_rt","host_intent_a","host_intent_both"};
        auto tintedHostView=hostView;
        auto tintedGuestView=guestView;
        for(int32_t intent : {1,2,3,0}){
            ++tintedHostView[10];tintedHostView[21]=4|intent;
            ++tintedGuestView[10];tintedGuestView[21]=4|intent;
            checkRole(tintedHostView,11,1,1.5f,58,8,42,guestIntentColors[intent],
                      guestIntentLabels[intent],"tinted_host_self_absent","tinted_host_exterior");
            checkRole(tintedGuestView,29,2,0.5f,24,40,16,hostIntentColors[intent],
                      hostIntentLabels[intent],"tinted_guest_self_absent","tinted_guest_exterior");
        }
        // Top-down owned-surface view: a stationary opposite peer must
        // change its footprint when its canonical yaw changes. Swap world
        // Y/Z into clip depth/height and scale the vertical extent into
        // the owned depth range. This is an artificial camera.
        const std::array<float,16> topDown{1,0,0,0, 0,0,.5f,0,
                                         0,.5f,0,0, 0,0,0,1};
        blackcoop::OriginalWorldCameraFrame headingCamera;
        headingCamera.view=kIdentity;
        headingCamera.projection=topDown;
        auto headingFrame=hostView;
        headingFrame[17]=0; headingFrame[18]=10; headingFrame[19]=0;
        for (int yaw : {9000,-9000}) {
            headingFrame[20]=yaw;
            ++headingFrame[10];
            blackcoop::ModHumanPresentation heading;
            Require(blackcoop::DecodeModHumanPresentation(headingFrame.data(),headingFrame.size(),
                        11,0,1,heading),"heading presentation decode failed");
            clear(1.0f);
            Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,headingCamera,
                        heading,[](uint32_t){return true;})==1,"heading draw incomplete");
            sync();
            // Off-center Y selects a cross-section of the footprint.
            // The symmetric section is independent of screen Y inversion;
            // +90 faces +X, while -90 faces -X.
            ExpectColor(Pixel(color,26,34),yaw>0?0xff40c0ffu:kClear,
                        yaw>0?"heading_plus90_rear":"heading_minus90_front_clear");
            ExpectColor(Pixel(color,37,34),yaw>0?kClear:0xff40c0ffu,
                        yaw>0?"heading_plus90_front_clear":"heading_minus90_rear");
            Require(SameInputState(original,before),"heading draw changed original State");
        }
        // Two overlapping on-screen markers with separated clip depths.
        // Keep world depth read-only: order must use the current camera,
        // not the peer number or the world-space Z coordinate.
        // A third roster member has only a retained pose outside clip
        // depth. It must neither draw nor disable ordering of the pair.
        const std::array<int32_t,34> overlapping{
            2,11,0,1,7,3,0,123,15,1,3,3,0,1,2,3,
            2,0,-85,25,0,4,3,0,-85,75,0,4,4,0,-85,50000,0,0};
        blackcoop::ModHumanPresentation stacked;
        Require(blackcoop::DecodeModHumanPresentation(overlapping.data(),overlapping.size(),
                    11,0,1,stacked),"overlap presentation decode failed");
        blackcoop::OriginalWorldCameraFrame stackCamera;
        stackCamera.view=kIdentity; stackCamera.projection=kIdentity;
        for(bool reverse : {false,true}){
            if(reverse){stackCamera.projection[10]=-1;stackCamera.projection[14]=1;}
            clear(1.0f);
            Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,stackCamera,
                        stacked,[](uint32_t){return true;})==2,"overlap marker draw incomplete");
            sync();
            ExpectColor(Pixel(color,32,32),reverse?0xff70e080u:0xff40c0ffu,
                        reverse?"reversed_projected_depth_near_peer3":"projected_depth_near_peer2");
            Require(SameInputState(original,before),"overlap draw changed original State");
        }
        // Repeat with the third source pose eligible but wholly outside
        // the homogeneous depth volume. All three leases must complete;
        // the clipped geometry must not change the visible pair's pixels.
        stacked.bodies[2].flags=4;
        for(bool reverse : {false,true}){
            stackCamera.projection=kIdentity;
            if(reverse){stackCamera.projection[10]=-1;stackCamera.projection[14]=1;}
            clear(1.0f);
            Require(blackcoop::SubmitModHumanPresentation(*backend,upload,original,stackCamera,
                        stacked,[](uint32_t){return true;})==3,"clipped third peer submit incomplete");
            sync();
            ExpectColor(Pixel(color,32,32),reverse?0xff70e080u:0xff40c0ffu,
                        reverse?"clipped_third_reverse_near_peer3":"clipped_third_near_peer2");
            Require(SameInputState(original,before),"clipped third draw changed original State");
        }
        backend->Flush();
        const auto memoryAfter=mem::Query();
        Require(boxUpload.allocated==4 && boxUpload.freed==4 && !boxUpload.quarantined &&
                !boxUpload.earlyFree && !boxUpload.badRelease,"box upload invariant failed");
        Require(upload.allocated==25 && upload.freed==25 && !upload.quarantined &&
                !upload.earlyFree && !upload.badRelease,"kernel upload lease/fence/release invariant failed");
        Require(memoryBefore.contiguous_used==memoryAfter.contiguous_used &&
                memoryBefore.system_used==memoryAfter.system_used,"upload allocations leaked");
        Require(SameInputState(original,before),"source state mutated");
        // New, separately scoped real SDK test. Synthetic alpha mask in
        // RoomNameRaster's exact byte format, NOT an actual Arabic glyph image.
        // Fixed slots stay allocated until teardown; test exact same-address
        // replacement only after the real queued Present has completed.
        std::array<uint8_t,4+16*8> mask{};
        mask[1]=16;mask[3]=8;
        for(unsigned y=2;y<=5;++y){
            for(unsigned x=2;x<=6;++x)mask[4+y*16+x]=255;
            for(unsigned x=9;x<=13;++x)mask[4+y*16+x]=128;
        }
        blackcoop::ModNameTexture tex;
        Require(blackcoop::PrepareModNameTexture(mask.data(),mask.size(),tex) &&
                tex.width==16 && tex.height==8 && tex.pitch==64 &&
                tex.bgra.size()==512,"name alpha conversion failed");
        auto invalidMask=mask;invalidMask[4]=255;
        Require(!blackcoop::PrepareModNameTexture(invalidMask.data(),invalidMask.size(),tex)&&
                tex.width==16,"invalid border accepted or output replaced");
        blackcoop::OriginalWorldCameraFrame nameCamera;
        nameCamera.serial=1;nameCamera.view=kIdentity;nameCamera.projection=kIdentity;
        blackcoop::ModHumanPresentation::Body named;
        named.peer=2;named.y=-185;named.z=50;named.flags=4;
        named.nameLength=1;named.name[0]='A';
        blackcoop::ModNameQuad nameQuad;
        Require(blackcoop::PrepareModNameQuad(original,nameCamera,named,tex,nameQuad),
                "name quad preparation failed");
        auto behind=nameCamera;behind.projection[15]=-1;
        Require(!blackcoop::PrepareModNameQuad(original,behind,named,tex,nameQuad),
                "behind-camera name accepted");
        auto seed=named;seed.flags=0;
        Require(!blackcoop::PrepareModNameQuad(original,nameCamera,seed,tex,nameQuad),
                "unqualified name accepted");
        Require(!nameQuad.state.textures[0]&&!nameQuad.state.streams[0].vb,
                "detached name quad carried a resource");
        uint32_t nameHeader=0;
        Require(nameSlots.Acquire(*backend,0,tex,nameHeader),"name slot unavailable");
        Require(nameHeader,"name resource unavailable");
        CheckedNameUpload nameUpload(*backend);
        const auto nameMemoryBefore=mem::Query();
        gpu::TextureDesc nameDesc;
        Require(gpu::Describe(nameHeader,nameDesc)&&nameDesc.data&&
                nameDesc.format==0x12&&nameDesc.width==16&&nameDesc.height==8&&
                nameDesc.pitch==64&&nameDesc.linear,"name texture ABI mismatch");
        const uint32_t nameData=nameDesc.data;
        // Exercise the actual production submission/vertex ledger instead
        // of retaining a manual VB and calling Backend::Draw directly.
        auto drawName=[&](const blackcoop::ModNameQuad& quad,uint32_t texture){
            Require(blackcoop::SubmitModNameQuad(*backend,nameUpload,quad,texture,[]{return true;})==
                    blackcoop::ModPlaceholderSubmitResult::Completed,"fenced name submission failed");
            Require(!backend->Busy(texture)&&!quad.state.textures[0]&&!quad.state.streams[0].vb,
                    "name texture busy or prepared state mutated");
            sync();
        };
        clear(1.0f);drawName(nameQuad,nameHeader);
        ExpectColor(Pixel(color,28,28),0xffffffffu,"opaque_name_mask");
        ExpectColor(Pixel(color,35,28),0xff889098u,"partial_name_alpha_blend");
        ExpectColor(Pixel(color,31,28),0xff000000u,"opaque_name_contrast_edge");
        ExpectColor(Pixel(color,32,28),0xff081018u,"partial_name_contrast_edge");
        ExpectColor(Pixel(color,28,24),kClear,"transparent_name_mask");
        ExpectColor(Pixel(color,28,33),kClear,"name_above_anchor_only");
        clear(0.1f);drawName(nameQuad,nameHeader);
        ExpectColor(Pixel(color,28,28),kClear,"world_depth_occludes_name");
        // Same-size but different alpha mask: the old cached image must
        // remain unchanged throughout the same present, despite completed
        // draw fences. A second fixed slot can serve a different peer now.
        auto changedMask=mask;
        for(unsigned y=2;y<=5;++y)for(unsigned x=2;x<=6;++x)changedMask[4+y*16+x]=0;
        blackcoop::ModNameTexture changed;
        Require(blackcoop::PrepareModNameTexture(changedMask.data(),changedMask.size(),changed),
                "replacement alpha conversion failed");
        uint32_t repeat=0,other=0,third=0,rejected=0;
        Require(nameSlots.Acquire(*backend,0,tex,repeat)&&repeat==nameHeader,
                "same texture did not reuse fixed slot");
        Require(!nameSlots.Acquire(*backend,0,changed,rejected)&&!rejected,
                "same-present replacement accepted");
        Require(nameSlots.Acquire(*backend,1,changed,other)&&other!=nameHeader&&
                nameSlots.Acquire(*backend,2,tex,third)&&third!=other&&third!=nameHeader&&
                !nameSlots.Acquire(*backend,3,tex,rejected),
                "name slots not independently bounded");
        gpu::TextureDesc otherDesc,thirdDesc;
        Require(gpu::Describe(other,otherDesc)&&gpu::Describe(third,thirdDesc)&&
                otherDesc.data!=nameData&&thirdDesc.data!=nameData&&thirdDesc.data!=otherDesc.data,
                "name slots alias data addresses");
        clear(1.0f);drawName(nameQuad,nameHeader);
        ExpectColor(Pixel(color,28,28),0xffffffffu,"same_present_original_mask");
        clear(1.0f);drawName(nameQuad,other);
        ExpectColor(Pixel(color,28,28),kClear,"same_present_independent_peer_mask");
        ExpectColor(Pixel(color,35,28),0xff889098u,"independent_peer_partial_alpha");
        // Distinct peers in one owned view, no clear between submissions.
        // The second draw must consume its own vertices and mask rather
        // than the first draw's recycled VB or texture.
        auto left=named,right=named;left.x=-95;right.x=95;right.peer=3;right.name[0]='B';
        right.y=-90; // anchor y=0.95; full label would overflow the top
        blackcoop::ModNameQuad leftQuad,rightQuad;
        Require(blackcoop::PrepareModNameQuad(original,nameCamera,left,tex,leftQuad)&&
                blackcoop::PrepareModNameQuad(original,nameCamera,right,changed,rightQuad),
                "two name quads preparation failed");
        Require(leftQuad.vertices[0].x==-1.f&&rightQuad.vertices[1].x==1.f&&
                leftQuad.vertices[1].x>-.95f&&rightQuad.vertices[0].x<.95f&&
                rightQuad.vertices[0].y==1.f&&rightQuad.vertices[2].y<.95f&&
                leftQuad.vertices[0].y==nameQuad.vertices[0].y,
                "edge fit lost projected anchor");
        auto offscreen=left;offscreen.x=-101;
        blackcoop::ModNameQuad rejectedQuad;
        Require(!blackcoop::PrepareModNameQuad(original,nameCamera,offscreen,tex,rejectedQuad),
                "offscreen label accepted");
        offscreen=right;offscreen.x=101;
        Require(!blackcoop::PrepareModNameQuad(original,nameCamera,offscreen,tex,rejectedQuad),
                "offscreen label accepted");
        offscreen=right;offscreen.y=-80;
        Require(!blackcoop::PrepareModNameQuad(original,nameCamera,offscreen,changed,rejectedQuad),
                "above-screen label accepted");
        clear(1.0f);
        drawName(leftQuad,nameHeader);drawName(rightQuad,other);
        ExpectColor(Pixel(color,4,28),0xffffffffu,"two_names_left_opaque");
        ExpectColor(Pixel(color,11,28),0xff889098u,"two_names_left_partial");
        ExpectColor(Pixel(color,52,4),kClear,"two_names_right_transparent");
        ExpectColor(Pixel(color,59,4),0xff889098u,"two_names_right_top_partial");
        ExpectColor(Pixel(color,59,28),kClear,"top_fitted_name_old_row_clear");
        ExpectColor(Pixel(color,32,28),kClear,"two_names_between_clear");
        // Reject before allocation and after the upload without issuing a
        // draw. A full opaque mask would overwrite the right transparent
        // pixel if the second scope check were missed.
        const auto beforeReject=nameUpload.allocated;
        Require(blackcoop::SubmitModNameQuad(*backend,nameUpload,rightQuad,nameHeader,[]{return false;})==
                blackcoop::ModPlaceholderSubmitResult::Rejected&&nameUpload.allocated==beforeReject,
                "initial name scope rejection allocated");
        unsigned scopeChecks=0;
        Require(blackcoop::SubmitModNameQuad(*backend,nameUpload,rightQuad,nameHeader,[&]{return ++scopeChecks==1;})==
                blackcoop::ModPlaceholderSubmitResult::Rejected&&scopeChecks==2&&
                nameUpload.allocated==beforeReject+1&&nameUpload.freed==nameUpload.allocated,
                "post-upload name scope rejection did not free");
        sync();
        ExpectColor(Pixel(color,52,4),kClear,"revoked_name_no_draw");
        ExpectColor(Pixel(color,4,28),0xffffffffu,"revoked_name_other_peer_unchanged");
        const auto dirtyBefore=gpu::DirtyEpoch(nameData);
        // Real SDK Present (not a synthetic epoch increment), then wait for
        // the actual deferred backend to process it before rewriting bytes.
        backend->Present(color.state);
        Require(nameSlots.ConfirmSubmittedPresent(*backend),"present fence failed");
        const auto boundedBefore=mem::Query();
        Require(nameSlots.Acquire(*backend,0,changed,repeat)&&repeat==nameHeader&&
                gpu::DirtyEpoch(nameData)>dirtyBefore,
                "confirmed-present replacement failed");
        gpu::TextureDesc replaced;
        Require(gpu::Describe(repeat,replaced)&&replaced.data==nameData,
                "replacement changed address");
        clear(1.0f);drawName(nameQuad,nameHeader);
        ExpectColor(Pixel(color,28,28),kClear,"same_address_new_present_mask");
        ExpectColor(Pixel(color,35,28),0xff889098u,"replacement_partial_alpha");
        Require(!nameSlots.Acquire(*backend,0,tex,rejected),
                "second same-present replacement accepted");
        const auto boundedAfter=mem::Query();
        Require(boundedBefore.contiguous_used==boundedAfter.contiguous_used&&
                boundedBefore.system_used==boundedAfter.system_used,
                "replacement allocated more guest memory");
        Require(SameInputState(original,before),"name draw mutated original State");
        backend->Flush();
        const auto nameMemoryAfter=mem::Query();
        Require(nameUpload.allocated==8&&nameUpload.freed==8&&!nameUpload.quarantined&&
                !nameUpload.earlyFree&&!nameUpload.badRelease&&
                nameMemoryBefore.contiguous_used==nameMemoryAfter.contiguous_used&&
                nameMemoryBefore.system_used==nameMemoryAfter.system_used,
                "production name vertex lease accounting failed");
        ImGui_ImplDX12_Shutdown();
        backend.reset(); // no surface/header release while backend can use them.
        nameSlots.ReleaseAfterBackendStopped();
        Require(!mem::AllocationSize(nameHeader)&&!mem::AllocationSize(nameData)&&
                !mem::AllocationSize(other)&&!mem::AllocationSize(otherDesc.data)&&
                !mem::AllocationSize(third)&&!mem::AllocationSize(thirdDesc.data),
                "name storage not released after backend teardown");
        color.Free(); depth.Free();
        ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); DestroyWindow(app::window);
        std::ofstream result("rasterization-result.json");
        result << R"({"passed":true,"backend":"actual pinned SDK D3D12 through actual threaded backend","adapter":"required WARP software","owned_color_readback":true,"depth_occlusion_verified":true,"depth_readback_available":false,"placeholder_depth_write_absent":true,"kernel_upload_allocations":29,"fenced_upload_frees":29,"whole_depth_clipped_peer_order_readback":true,"pad_intent_color_readback":true,"canonical_heading_color_readback":true,"separated_peer_depth_order_readback":true,"full_ticket_three_human_markers":true,"reciprocal_role_color_readback":true,"distinct_synthetic_projections":true,"sequential_owned_surface_views":true,"source_state_unchanged":true,"synthetic_name_mask_alpha_depth_readback":true,"name_slots_fixed_until_backend_teardown":true,"name_same_address_replacement_after_confirmed_present":true,"name_same_present_rewrite_rejected":true,"production_name_submit":true,"name_vertex_allocations":8,"name_vertex_frees":8,"two_simultaneous_name_quads":true,"on_screen_name_horizontal_edge_fit":true,"on_screen_name_vertical_edge_fit":true,"post_upload_revocation_no_draw":true,"assets_used":false,"game_camera_verified":false,"gameplay_verified":false})";
        Require(bool(result),"result metadata write failed");
        std::puts("RECIPROCAL_ROLE_WARP_READBACK_PASS opposite peer colors, self absent, distinct synthetic projections; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("CANONICAL_HEADING_WARP_READBACK_PASS stationary peer, tapered footprint reversed; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("PEER_PROJECTED_DEPTH_WARP_READBACK_PASS separated overlapping silhouettes, reversed projection; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("VISIBLE_PEER_DEPTH_WARP_READBACK_PASS two recent overlapping peers, third retained clipped pose not drawn; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("WHOLE_DEPTH_CLIP_PEER_WARP_PASS eligible third submitted but fully depth-clipped, two overlapping peers ordered in both projections; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_HUMAN_PAD_INTENT_WARP_PASS reciprocal intent1/2/3/0 color readback, self absent, 29 total marker fenced leases; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_CONTRAST_EDGE_WARP_READBACK_PASS dark edge and preserved original alpha on owned surface; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_MASK_WARP_READBACK_PASS synthetic alpha/transparent/occlusion, bounded owned texture slots; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_TEXTURE_PRESENT_REUSE_WARP_PASS three fixed slots, same-present rejection, real queued present then same-address new mask; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_HORIZONTAL_EDGE_FIT_WARP_PASS two on-screen anchors, complete horizontally fitted names, offscreen anchors rejected; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_VERTICAL_EDGE_FIT_WARP_PASS top-right fitted label with alpha readback, former row clear, above-screen anchor rejected; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("MOD_NAME_PRODUCTION_SUBMIT_WARP_PASS two distinct masks/positions in one view, seven completed draws, eight fenced/rejected vertex releases, no revoked draw; NO_ANDROID_OR_ORIGINAL_ENGINE");
        std::puts("ACTUAL_SDK_WARP_RASTERIZATION_PASS color_depth_occlusion_no_depth_write_real_queue_fence_no_assets_no_gameplay");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"ACTUAL_SDK_WARP_RASTERIZATION_FAILED: %s\n",e.what());
        return 1;
    }
}
