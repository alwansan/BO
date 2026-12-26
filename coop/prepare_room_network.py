"""Stage an opt-in *separate* BLACK title+TLS room APK without changing owner files.

This bridge does NOT create game actors, change saves, or make story co-op playable.
All anchors are checked in a disposable directory before writing any destination.
"""
import argparse
import hashlib
import json
import pathlib
import re
import tempfile
from prepare_probe import BASE_FILES, GAME_FILES, once
from prepare_room_ui import prepare as prepare_room_ui

HERE = pathlib.Path(__file__).resolve().parent
PACKAGE = 'org.bocoop.black.roomnet'
KEY_DISPATCH = '''    public boolean dispatchKeyEvent(KeyEvent e) {
        boolean pad = KeyEvent.isGamepadButton(e.getKeyCode()) || (e.getKeyCode() >= KeyEvent.KEYCODE_DPAD_UP
                && e.getKeyCode() <= KeyEvent.KEYCODE_DPAD_RIGHT);
        if (pad && loose(e, InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK)) {
            if (e.getRepeatCount() == 0) nativeLooseKey(e.getKeyCode(), e.getAction() == KeyEvent.ACTION_DOWN);
            return true;
        }
        return super.dispatchKeyEvent(e);
    }'''


def observe_key_dispatch(text, name):
    # Evaluate the original short-circuited gate exactly once, not in the logger.
    observed = KEY_DISPATCH.replace(
        '        if (pad && loose(e, InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK)) {',
        '''        boolean looseGatePassed = pad && loose(e, InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK);
        observeBlackKeyIngress(e, looseGatePassed);
        if (looseGatePassed) {''')
    helper = '''    private static int blackKeyIngressCount;
    private static synchronized void observeBlackKeyIngress(KeyEvent e, boolean looseGatePassed) {
        final int code = e.getKeyCode();
        final int action = e.getAction();
        if ((code != 96 && code != 108 && code != 66)
                || (action != KeyEvent.ACTION_DOWN && action != KeyEvent.ACTION_UP)
                || blackKeyIngressCount >= 16) return;
        ++blackKeyIngressCount;
        android.util.Log.i("BLACK", "input_dispatch category=" + code
                + " down=" + (action == KeyEvent.ACTION_DOWN ? 1 : 0)
                + " source_gamepad=" + (e.isFromSource(InputDevice.SOURCE_GAMEPAD) ? 1 : 0)
                + " sourcekeyboard=" + (e.isFromSource(InputDevice.SOURCE_KEYBOARD) ? 1 : 0)
                + " loosegatepassed=" + (looseGatePassed ? 1 : 0));
    }

'''
    return once(text, KEY_DISPATCH, observed + '\n\n' + helper, name)

IMPORTER = 'app/src/main/java/com/racas/black/GameImporter.java'
INPUTS = BASE_FILES + GAME_FILES + (IMPORTER,'src/game/hud.cpp','src/game/exit_menu.cpp','src/game/difficulty.cpp','src/d3d/d3d8.cpp','src/d3d/render_thread.cpp','native/input.cpp','native/touch.cpp','native/vulkan.cpp','native/audio.cpp','src/sound/streams.cpp','src/sound/mixer.cpp','config/game.toml')


def profile_importer(text):
    # Some profile providers omit OpenableColumns.SIZE for a regular file.
    # Capture its descriptor length before copying; pipes may return -1.
    text = once(text, '                if (isXboxImage(src) == Boolean.FALSE) {',
                '''                long expected = size > 0 ? size : pfd.getStatSize();
                if (cancelled) {
                    // The picker or descriptor may have taken time to return.
                } else if (expected > 0 && !fitsPrivateCopy(dir.getUsableSpace(), expected)) {
                    error = "Not enough free space for the disc image in this profile.";
                } else if (isXboxImage(src) == Boolean.FALSE) {''', IMPORTER)
    text = once(text, 'if (!cancelled && size > 0 && copied != size) error = "The copy stopped early.";',
                '''if (!cancelled && !completeCopy(part, copied, expected)) {
                            com.racas.black.coop.RoomDiagnostics.event("ISO_COPY_LENGTH_MISMATCH");
                            error = "The copied image size did not match. Please try again.";
                        }''', IMPORTER)
    text = once(text, '''                        while (!cancelled && src.read(buf) > 0) {
                            buf.flip();
                            while (buf.hasRemaining()) copied += dst.write(buf);
                            buf.clear();''', '''                        while (!cancelled) {
                            int bytes = copyChunk(src, dst, buf, dir, copied, expected);
                            if (bytes == -1) break;
                            copied += bytes;''', IMPORTER)
    # A reliable pipe may report a provider error at EOF, even when it
    # supplied a valid header and did not advertise its total length.
    text = once(text, '                        out.getFD().sync();',
                '''                        if (!cancelled && pfd.canDetectErrors()) pfd.checkError();
                        out.getFD().sync();''', IMPORTER)
    text = once(text, '                if (ch.read(b, part + 32 * 2048) == MAGIC.length && Arrays.equals(b.array(), MAGIC)) return true;',
                '''                long offset = part + 32 * 2048;
                while (b.hasRemaining() && ch.read(b, offset + b.position()) > 0) {
                    // Positional reads may return a partial header.
                }
                if (!b.hasRemaining() && Arrays.equals(b.array(), MAGIC)) return true;''', IMPORTER)
    # A profile bridge can expose only an opaque document ID. Never use
    # provider metadata as a destination path or as proof of image type.
    text = once(text, '''        String name = displayName(uri);
        long size = size(uri);
        if (name == null || !name.toLowerCase().endsWith(".iso")) {
            message("Import game", "Choose the game's disc image, a file ending in .iso.", () -> done.accept(false));
            return;
        }''', '''        String name = "game.iso";''', IMPORTER)
    # A cross-profile query may block. Keep it off the activity thread, and
    # reserve space even for an opaque pipe with no length metadata.
    start = text.index('        dir.mkdirs();')
    end = text.index('        ProgressBar bar =', start)
    text = text[:start] + text[end:]
    text = once(text, '        bar.setIndeterminate(size <= 0);',
                '        bar.setIndeterminate(true);', IMPORTER)
    text = once(text, '            String error = null;', '''            String error = null;
            long size = size(uri);
            if (cancelled) {
                main.post(() -> { progress.dismiss(); done.accept(false); });
                return;
            }''', IMPORTER)
    text = once(text, '                long expected = size > 0 ? size : pfd.getStatSize();',
                '''                if (!dir.isDirectory() && !dir.mkdirs() && !dir.isDirectory())
                    throw new java.io.IOException("Private directory unavailable");
                long expected = size > 0 ? size : pfd.getStatSize();
                if (expected > 0) main.post(() -> bar.setIndeterminate(false));''', IMPORTER)
    text = once(text, 'show(bar, text, c, size)', 'show(bar, text, c, expected)', IMPORTER)
    text = once(text, '            boolean ok = error == null && !cancelled && part.renameTo(iso);',
        '''            if (error == null && !cancelled && !verifiedCopy(part)) {
                com.racas.black.coop.RoomDiagnostics.event("ISO_PRIVATE_IMAGE_INVALID");
                error = "Could not verify the copied Xbox disc image.";
            }
            boolean ok = error == null && !cancelled && !iso.exists() && part.renameTo(iso);''', IMPORTER)
    start = text.index('    private String displayName(Uri uri) {')
    end = text.index('    private long size(Uri uri) {', start)
    text = text[:start] + '''    private static boolean fitsPrivateCopy(long available, long bytes) {
        return bytes > 0 && available >= (64L << 20) && bytes <= available - (64L << 20);
    }

    // Only -1 is EOF. A provider with unknown length can stall after a valid header.
    private static int copyChunk(java.nio.channels.ReadableByteChannel src,
                                 java.nio.channels.WritableByteChannel dst,
                                 ByteBuffer buf, File dir, long copied, long expected) throws java.io.IOException {
        buf.clear();
        int bytes = src.read(buf);
        if (bytes == -1) return -1;
        if (bytes <= 0) throw new java.io.IOException("No read progress");
        if (expected > 0 && bytes > expected - copied)
            throw new java.io.IOException("Image exceeds declared size");
        if (expected <= 0 && !fitsPrivateCopy(dir.getUsableSpace(), bytes))
            throw new java.io.IOException("Insufficient private space");
        buf.flip();
        while (buf.hasRemaining()) {
            if (dst.write(buf) <= 0) throw new java.io.IOException("No write progress");
        }
        return bytes;
    }

    private static boolean completeCopy(File part, long copied, long expected) {
        return copied > 0 && (expected <= 0 || copied == expected) && part.length() == copied;
    }

    private static boolean verifiedCopy(File part) {
        try (FileInputStream input = new FileInputStream(part)) {
            return Boolean.TRUE.equals(isXboxImage(input.getChannel()));
        } catch (Exception unreadable) {
            return false;
        }
    }

''' + text[end:]
    text = once(text, '    // tells of a wrong image itself. Positional reads leave the channel at the start for the copy.',
                '    // validates the private copy before publishing it. Positional reads preserve the copy offset.', IMPORTER)
    text = once(text, '                error = "The copy failed: " + e.getMessage();',
                '                error = "The copy failed. Check file access and free space, then try again.";', IMPORTER)
    text = once(text, '                Log.w(TAG, "import failed", e);',
        '''                com.racas.black.coop.RoomDiagnostics.event(e instanceof SecurityException
                        ? "ISO_READ_DENIED" : "ISO_COPY_IO_FAILED");''', IMPORTER)
    text = once(text, '                    Log.i(TAG, "imported " + iso);',
                '                    Log.i(TAG, "disc image imported");', IMPORTER)
    return once(text, '            Log.i(TAG, "image not checked, no seeking: " + e);',
                '            Log.i(TAG, "image seek unavailable");', IMPORTER)


def observe_body_samples(text, name):
    text = once(text, '#include <vulkan/vulkan.h>',
                '#include <vulkan/vulkan.h>\n#include <sys/system_properties.h>\n#include <chrono>', name)
    text = once(text, 'struct Target {', '''struct Target {
    unsigned previewSerial = 0;
    uint64_t previewLayerId = 0;
    uint64_t depthDrawFrame = 0, depthProbeId = 0;''', name)
    # Track submissions only. A depth-enabled draw can still be clipped or
    # discarded, and a partial clear invalidates the prior hint conservatively.
    anchor = '    vkCmdClearAttachments(Cb(), 1, &ca, uint32_t(rs.size()), rs.data());'
    text = once(text, anchor, anchor + '''
    if (t.depth && (flags & kClearZ)) {
        t.depthDrawFrame = 0;
        if (previewDepthId_ && t.depthProbeId == previewDepthId_)
            previewDepthCleared_ = true;
    }''', name)
    anchor = '    if (a.buffer_count) vkCmdBindVertexBuffers(Cb(), 0, a.buffer_count, vbufs, voffs);'
    text = once(text, anchor, anchor + '''
    if (draw_ds_ && k.zen && k.zwrite && !roomBody) {
        draw_ds_->depthDrawFrame = previewFrame_;
        if (previewDepthId_ && draw_ds_->depthProbeId == previewDepthId_ && !previewDepthCleared_)
            previewDepthLater_ = true;
    }''', name)
    # Keep world depth testing but isolate the synthetic guest from later
    # scene color passes. Only combine the layer on its matching present.
    text = once(text, 'float4 psmain(O i) : SV_Target {\n    float4 c = 0;',
        '''float4 psPreview(O i) : SV_Target {
    return img.SampleLevel(ls, i.uv, 0);
}
float4 psmain(O i) : SV_Target {
    float4 c = 0;''', name)
    anchor = '    BeginRender(draw_rt_ ? &draw_rt_->img : nullptr, draw_ds_ ? &draw_ds_->img : nullptr);'
    text = once(text, anchor + '\n    if (draw_rt_) draw_rt_->drawn = true;',
        '''    const bool offlineBody = roomBody && SimpleState(s, kMBlendColor) == 0x424f4832u;
    bool separate = false;
    const bool pairedBody = roomBody && SimpleState(s, kMBlendColor) == 0x424f4833u;
    if (offlineBody || pairedBody) {
        char emulator[PROP_VALUE_MAX]{};
        if (__system_property_get("ro.kernel.qemu", emulator) == 1 && emulator[0] == '1') {
            if (pairedBody) pairTracking_ = pairRequested_ = true;
            else {
                pairTracking_ = pairRequested_ = pairComposed_ = false;
                pairMask_ = 0;
                for (auto& count : pairCounts_) count = 0;
            }
            if (!draw_rt_ || !draw_ds_ || !k.zen || k.zwrite || k.blend ||
                !StartPreviewLayer(*draw_rt_)) return;
            separate = true;
        }
    }
    if (separate) BeginRender(&previewLayer_.img, &draw_ds_->img);
    else {
    ''' + anchor + '''
        if (draw_rt_) draw_rt_->drawn = true;
    }''', name)
    anchor = '    VkRenderingAttachmentInfoKHR ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR};\n    ca.imageView = swap_views_[index];'
    text = once(text, anchor, '''    VkPipeline previewPipe = VK_NULL_HANDLE;
    VkDescriptorSet previewSet = VK_NULL_HANDLE;
    if (pipe && previewActive_ && t && t->previewLayerId == previewActive_ &&
        t->img.w == previewLayer_.img.w && t->img.h == previewLayer_.img.h && !crt) {
        previewPipe = FullScreenPipeline(kBlitHlsl, "psPreview", swap_fmt_, VK_FORMAT_UNDEFINED, true);
        if (previewPipe) {
            Transition(previewLayer_.img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            const VkImageView layerViews[4] = {previewLayer_.img.view, lut_.view, VK_NULL_HANDLE, VK_NULL_HANDLE};
            const VkSampler layerSamplers[4] = {point_, point_, point_, point_};
            previewSet = Set(layerViews, layerSamplers);
        }
    }
''' + anchor, name)
    text = once(text, '    RenderUi();\n    if (dynamic_)',
        '''    if (previewPipe && previewSet) {
        // Same letterbox viewport, scissor and UV rectangle as the game.
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, previewPipe);
        BindSet(previewSet, cbuf.off, cbuf.off);
        vkCmdDraw(cb, 3, 1, 0, 0);
        pairComposed_ = pairRequested_;
        if (previewReports_++ < 12u) LOGR("BO_PREVIEW_LAYER_COMPOSED");
    }
    RenderUi();
    if (dynamic_)''', name)
    text = once(text, '    Submit(false, shown);',
                '''    if (previewDepthId_) {
        LOGR("BO_PREVIEW_LATER_%s", previewDepthCleared_ ? "CLEAR" :
             previewDepthLater_ ? "DRAW" : "NONE");
        previewDepthId_ = 0;
    }
    ReportPairPresent(shown);
    ++previewFrame_;
    FinishPreviewLayer(shown);
    Submit(false, shown);''', name)
    text = once(text, '    struct Alloc {\n        VkBuffer buf;',
                (HERE/'room_network/room_preview_probe.inc').read_text(encoding='utf-8') +
                '\n    struct Alloc {\n        VkBuffer buf;', name)
    text = once(text, '    WaitValue(f.value);',
                '    WaitValue(f.value);\n    for (auto& sample : f.preview) FinishPreview(sample);', name)
    text = once(text, '    if (shown) {\n        present_index_ = index;',
        '''    if (previewPending_) {
        if (shown && t) {
            LOGR("BO_PREVIEW_TARGET_%s", t->previewSerial == previewPending_ ? "SAME" : "OTHER");
            LOGR("BO_PREVIEW_DISPLAY_%u", unsigned(gamma_) | (game::Opt().screen_filter ? 2u : 0u));
            CopyPreview(*t, 1);
        } else LOGR("BO_PREVIEW_TARGET_SKIPPED");
        previewPending_ = 0;
    }
    if (shown) {
        present_index_ = index;''', name)
    # Schedule on the next command buffer so reset never splits a render pass.
    text = once(text, '    struct Frame {', '''    unsigned bodyDraws_ = 0;
    struct PreviewSample { Buffer buffer{}; unsigned pixels = 0; bool front = false; };
    unsigned previewCount_ = 0, previewPending_ = 0, previewDepthCount_ = 0;
    uint64_t previewFrame_ = 1, previewDepthId_ = 0;
    bool previewDepthLater_ = false, previewDepthCleared_ = false;
    bool requestBodyQuery_ = false;
    struct Frame {
        PreviewSample preview[2]{};
        VkQueryPool bodyQuery = VK_NULL_HANDLE;
        bool bodyMeasured = false, farMeasured = false;''', name)
    text = once(text, '    vkBeginCommandBuffer(Cb(), &bi);', '''    vkBeginCommandBuffer(Cb(), &bi);
    if (requestBodyQuery_) {
        requestBodyQuery_ = false;
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType = VK_QUERY_TYPE_OCCLUSION;
        info.queryCount = 4;
        VkQueryPool pool = VK_NULL_HANDLE;
        if (vkCreateQueryPool(dev_, &info, nullptr, &pool) == VK_SUCCESS) {
            CurrentFrame().bodyQuery = pool;
            vkCmdResetQueryPool(Cb(), pool, 0, 4);
        } else LOGR("BO_BODY_GPU_UNAVAILABLE");
    }''', name)
    anchor = 'void VulkanBackend::ResetFrame(Frame& f) {\n    WaitValue(f.value);'
    text = once(text, anchor, anchor + '''
    if (f.bodyQuery) {
        if (f.bodyMeasured) {
            uint64_t samples = 0;
            VkResult result = vkGetQueryPoolResults(dev_, f.bodyQuery, 0, 1, sizeof(samples),
                                                    &samples, sizeof(samples), VK_QUERY_RESULT_64_BIT);
            if (result != VK_SUCCESS) LOGR("BO_BODY_GPU_UNAVAILABLE");
            else if (samples) LOGR("BO_BODY_GPU_PASSED");
            else LOGR("BO_BODY_GPU_ZERO");
            if (f.farMeasured) {
                // Boolean occlusion results only: never subtract non-precise counts.
                uint64_t controls[3]{};
                VkResult farResult = vkGetQueryPoolResults(dev_, f.bodyQuery, 1, 3, sizeof(controls),
                    controls, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
                if (result != VK_SUCCESS || farResult != VK_SUCCESS) LOGR("BO_PREVIEW_DEPTH_UNAVAILABLE");
                else if (!samples) {
                    LOGR("BO_PREVIEW_DEPTH_NO_BASE");
                    // controls[2] uses the same geometry and viewport as
                    // the base with the complementary GREATER depth test.
                    LOGR("BO_PREVIEW_ZERO_%s", controls[2] ? "INVERSE_HIT" : "BOTH_EMPTY");
                }
                else if (!controls[0] && !controls[1]) LOGR("BO_PREVIEW_DEPTH_INCONSISTENT");
                else {
                    if (!controls[0]) LOGR("BO_PREVIEW_DEPTH_FAR_BLOCKED");
                    else if (controls[1]) LOGR("BO_PREVIEW_DEPTH_FAR_MIXED");
                    else LOGR("BO_PREVIEW_DEPTH_FAR_VISIBLE");
                    LOGR("BO_PREVIEW_BASE_%s", controls[2] ? "MIXED" : "VISIBLE");
                }
            }
        } else LOGR("BO_BODY_GPU_UNUSED");
        vkDestroyQueryPool(dev_, f.bodyQuery, nullptr);
        f.bodyQuery = VK_NULL_HANDLE;
        f.bodyMeasured = false;
        f.farMeasured = false;
    }''', name)
    anchor = '    if (DepthCopy(s)) return;'
    text = once(text, anchor, '''    const bool roomBody = prim == 5 && count == 360 && !indices && !start &&
        s.vs_handle == 0x42u && !SimpleState(s, kMBlendEnable) &&
        (SimpleState(s, kMBlendColor) == 0x424f4831u ||
         SimpleState(s, kMBlendColor) == 0x424f4832u ||
         SimpleState(s, kMBlendColor) == 0x424f4833u);
    if (roomBody && bodyDraws_ < 2880u && bodyDraws_++ % 30u == 0) {
        requestBodyQuery_ = true;
        LOGR("BO_BODY_GPU_REPLAY");
    }
''' + anchor, name)
    anchor = '        vkCmdDraw(Cb(), a.draw_count, 1, 0, 0);'
    return once(text, anchor, '''        auto& frame = CurrentFrame();
        const bool measure = roomBody && frame.bodyQuery && !frame.bodyMeasured;
        if (measure) vkCmdBeginQuery(Cb(), frame.bodyQuery, 0, 0);
''' + anchor + '''
        if (measure) {
            vkCmdEndQuery(Cb(), frame.bodyQuery, 0);
            frame.bodyMeasured = true;
        }
        if (measure && separate && previewDepthCount_ < 12u) {
            ++previewDepthCount_;
            if (!previewDepthId_) {
                draw_ds_->depthProbeId = previewDepthId_ = previewDepthCount_;
                previewDepthLater_ = previewDepthCleared_ = false;
                LOGR("BO_PREVIEW_PRIOR_%s", draw_ds_->depthDrawFrame == previewFrame_ ? "DRAW" : "NONE");
            }
            // QEMU only. Paired LEQUAL/GREATER tests at the clear
            // plane, then GREATER at the normal body depth. No attachment writes.
            if (!k.sten && !k.zbias && k.zslope == 0 &&
                Cmp(k.zfunc) == VK_COMPARE_OP_LESS_OR_EQUAL) {
                auto probe = k;
                probe.wmask = 0;
                VkPipeline farPipe = EnsurePipeline(probe, sh.vs, sh.ps);
                probe.zfunc = 0x204u; // NV097 GREATER, complement of LEQUAL
                VkPipeline inverse = EnsurePipeline(probe, sh.vs, sh.ps);
                if (farPipe && inverse) {
                    VkViewport farView{0, H, W, -H, 1.f, 1.f};
                    vkCmdBindPipeline(Cb(), VK_PIPELINE_BIND_POINT_GRAPHICS, farPipe);
                    vkCmdSetViewport(Cb(), 0, 1, &farView);
                    vkCmdBeginQuery(Cb(), frame.bodyQuery, 1, 0);
                    vkCmdDraw(Cb(), a.draw_count, 1, 0, 0);
                    vkCmdEndQuery(Cb(), frame.bodyQuery, 1);
                    vkCmdBindPipeline(Cb(), VK_PIPELINE_BIND_POINT_GRAPHICS, inverse);
                    vkCmdBeginQuery(Cb(), frame.bodyQuery, 2, 0);
                    vkCmdDraw(Cb(), a.draw_count, 1, 0, 0);
                    vkCmdEndQuery(Cb(), frame.bodyQuery, 2);
                    SetViewport(0, 0, W, H);
                    vkCmdBeginQuery(Cb(), frame.bodyQuery, 3, 0);
                    vkCmdDraw(Cb(), a.draw_count, 1, 0, 0);
                    vkCmdEndQuery(Cb(), frame.bodyQuery, 3);
                    frame.farMeasured = true;
                    vkCmdBindPipeline(Cb(), VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
                } else LOGR("BO_PREVIEW_DEPTH_UNAVAILABLE");
            } else LOGR("BO_PREVIEW_DEPTH_UNSUPPORTED");
        }
        if (separate && offlineBody && !previewPending_ && previewCount_ < 12u && bodyDraws_ % 9u == 1u) {
            draw_rt_->previewSerial = previewPending_ = ++previewCount_;
            CopyPreview(previewLayer_, 0);
        }''', name)

SKIP_VIDEO = '''void SkipVideo(X86Context&, uint8_t*) {
    bool pressed = SkipPressed();
    uint32_t game_object = R32(kGame);
    uint32_t player = game_object + kFrontEnd + kFilmPlayer;
    uint32_t film = R32(game_object + kCurrentFilm);
    uint32_t state = R32(player + kFilmState);
    bool background = film < kFilms && G<uint8_t>(kFilmTable + film * kFilmEntry + kFilmBehindMenu);
    if (pressed) LOGI("film %u: press in state %X, flags %X", film, state, R32(player + kFilmFlags));
    // a film keeps the frame time of its start: its frame length, and its clock's step
    if (uint32_t movie = R32(player); movie && state >= 4 && state <= kFilmPlaying) {
        G<float>(movie + kMovieFrameLength) = G<float>(kGameFrameTime);
        G<float>(movie + kMovieClockStep) = G<float>(game_object + kGameClockStep);
    }
    if (background || state < 2 || state > kFilmPlaying) return;
    std::string name = ReadCString(player + kFilmName, 8);
    bool intro = name.rfind("LO_", 0) == 0 || name.rfind("02_", 0) == 0;
    if (pressed || (game::Opt().skip_intros && intro)) G<uint8_t>(player + kFilmStop) = 1;
}'''


def observe_skip_video(text, name):
    # Count only completed stock vblank writes. Do not reread guest memory.
    write = '        W32(kDevice + XDK_CDevice_VBlankCount, count);\n'
    loop = 'void VerticalBlank(X86Context& ctx) {\n'
    text = once(text, loop, loop + '    uint32_t previousCount = 0;\n    bool seenCount = false;\n', name)
    text = once(text, write, write + '''        roomVblankPulses.fetch_add(1u, std::memory_order_relaxed);
        if (seenCount) roomBlankEvents.fetch_or(count == previousCount + 1u ? 1u : 2u, std::memory_order_relaxed);
        previousCount = count;
        seenCount = true;
''', name)
    callback = '            CallGuest(ctx, callback, {info});\n'
    text = once(text, callback, '            roomBlankEvents.fetch_or(4u, std::memory_order_relaxed);\n'
                + callback + '            roomBlankEvents.fetch_or(8u, std::memory_order_relaxed);\n', name)
    text = 'static std::atomic<unsigned> roomBlankEvents{};\nstd::atomic<unsigned> roomFilmDraw{};\n' + text
    text = '#include <atomic>\nstd::atomic<unsigned> roomBinkActivity{}, roomBinkInside[2]{};\nstd::atomic<unsigned> roomMixerActivity{};\nstd::atomic<unsigned> roomStreamActivity{};\nstatic std::atomic<unsigned> roomVblankPulses{};\n' + text
    # One process-wide budget, with independent pre/post classification history.
    helper = '''static void ObserveOriginalSkipVideo(unsigned stage, bool pressed, bool skip,
                                     bool background, unsigned state, bool intro,
                                      unsigned timing = 0, unsigned index = 0, unsigned source = 0) {
    static std::mutex mutex;
    static unsigned transitions = 0;
    static unsigned previous[2] = {~0u, ~0u};
    const unsigned category = state > kFilmPlaying ? 0u : state < 2 ? 1u : 2u;
    const unsigned value = unsigned(pressed) | (unsigned(skip) << 1)
        | (unsigned(background) << 2) | (category << 3) | (unsigned(intro) << 5);
    std::lock_guard<std::mutex> lock(mutex);
    if (!stage) {
        // A later eligible interval can have the same bits as the last one.
        if (background || category != 2u) previous[1] = ~0u;
        static unsigned samples = 0;
        static std::chrono::steady_clock::time_point next{};
        const auto now = std::chrono::steady_clock::now();
        static unsigned callbacks = 0, priorPulses = 0, priorPauses = 0;
        // Only export changes between stock callbacks, never the film index.
        static unsigned lastIndex = 0, changes = 0;
        static unsigned lastSource = 0, sourceChanges = 0;
        if (samples && source != lastSource) sourceChanges |= 1u;
        if (!source) sourceChanges |= 2u;
        lastSource = source;
        if (samples && index != lastIndex) changes |= 1u;
        if (background || state != kFilmPlaying) changes |= 2u;
        if (pressed) changes |= 4u;
        lastIndex = index;
        if (callbacks < 300u) ++callbacks;
        if (samples < 180 && now >= next) {
            const unsigned pulses = roomVblankPulses.load(std::memory_order_relaxed);
            const unsigned pauses = game::g_focus_pauses.load(std::memory_order_relaxed);
            const unsigned elapsed = pulses - priorPulses;
            const unsigned pace = !samples ? 0u : !elapsed ? 1u : elapsed < 450u ? 2u : 3u;
            const unsigned focus = game::g_focus_paused ? 2u : pauses != priorPauses ? 1u : 0u;
            const unsigned calls = callbacks < 15u ? 0u : callbacks < 150u ? 1u : 2u;
            priorPulses = pulses;
            priorPauses = pauses;
            callbacks = 0;
            next = now + std::chrono::seconds(15);
            ++samples;
            const unsigned phase = background ? 0u : state < 2 ? 1u :
                state < 4 ? 2u : state < kFilmPlaying ? 3u : state == kFilmPlaying ? 4u : 5u;
            const unsigned events = roomBinkActivity.exchange(0u, std::memory_order_relaxed);
            const unsigned activity = events & 15u;
            // Entries since the last sample and two independent occupancy reads.
            const unsigned callsInFlight = ((events >> 4) & 3u)
                | (roomBinkInside[0].load(std::memory_order_relaxed) ? 4u : 0u)
                | (roomBinkInside[1].load(std::memory_order_relaxed) ? 8u : 0u);
            const unsigned mixer = roomMixerActivity.exchange(0u, std::memory_order_relaxed);
            const unsigned streams = roomStreamActivity.exchange(0u, std::memory_order_relaxed);
            constexpr unsigned bindings = HAS_BinkDoFrame | (HAS_BinkNextFrame << 1);
            const unsigned blanks = roomBlankEvents.exchange(0u, std::memory_order_relaxed);
            const unsigned draws = roomFilmDraw.exchange(0u, std::memory_order_relaxed);
            LOGR("BO_FILM_SAMPLE_C%u_V%u_F%u_T%u_M%u_B%u_A%u_S%u_D%u_I%u_H%u_J%u_K%u_L%u", phase, pace, focus, calls, timing, activity, mixer, streams, changes, callsInFlight, bindings, sourceChanges, blanks, draws);
            changes = 0;
            sourceChanges = 0;
        }
    }
    if (transitions >= 32 || previous[stage] == value) return;
    previous[stage] = value;
    ++transitions;
    LOGR("original_skip_video stage=%u pressed=%u skipoption=%u background=%u state=%u intro=%u",
         stage, unsigned(pressed), unsigned(skip), unsigned(background), category, unsigned(intro));
}

'''
    # Include must stay outside any existing namespace; helper needs film constants.
    # Capture only the two existing stock RHS values. No additional guest
    # memory access, clock changes or synthetic skip requests.
    observed = SKIP_VIDEO.replace(
        '    if (uint32_t movie = R32(player); movie &&', '    unsigned timing = 0;\n    const uint32_t movie = R32(player);\n    if (movie &&').replace(
        '        G<float>(movie + kMovieFrameLength) = G<float>(kGameFrameTime);',
        '''        const float length = G<float>(kGameFrameTime);
        G<float>(movie + kMovieFrameLength) = length;''').replace(
        '        G<float>(movie + kMovieClockStep) = G<float>(game_object + kGameClockStep);',
        '''        const float step = G<float>(game_object + kGameClockStep);
        G<float>(movie + kMovieClockStep) = step;
        timing = 1u + unsigned(length > 0.f && length <= 1.f)
                    + 2u * unsigned(step > 0.f && step <= 1.f);''').replace(
        '    if (background || state < 2 || state > kFilmPlaying) return;',
        '    ObserveOriginalSkipVideo(0, pressed, game::Opt().skip_intros, background, state, false, timing, film, movie);\n'
        '    if (background || state < 2 || state > kFilmPlaying) return;').replace(
        '    if (pressed || (game::Opt().skip_intros && intro))',
        '    ObserveOriginalSkipVideo(1, pressed, game::Opt().skip_intros, background, state, intro);\n'
        '    if (pressed || (game::Opt().skip_intros && intro))')
    return '#include <chrono>\n#include <mutex>\n' + once(text, SKIP_VIDEO, helper + observed, name)


def prepare(root: pathlib.Path):
    root = root.resolve()
    originals = {name: (root / name).read_bytes() for name in INPUTS}
    transforms = re.findall(r'(?m)^D3DDevice_SetTransform[ \t]*=[ \t]*(0x[0-9a-fA-F]+)[ \t]*(?:#.*)?$',
                            originals['config/game.toml'].decode('utf-8').replace('\r\n','\n'))
    if len(transforms) != 1 or int(transforms[0],16) != 0x26AAE0:
        raise ValueError('Original world camera requires the pinned SetTransform HLE binding')
    with tempfile.TemporaryDirectory(prefix='bo-room-net-stage-') as directory:
        stage = pathlib.Path(directory)
        for name, data in originals.items():
            path = stage / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        changed = prepare_room_ui(stage)
        pending = {name: (stage / name).read_text(encoding='utf-8') for name in changed}
        pending[IMPORTER] = profile_importer((stage / IMPORTER).read_text(encoding='utf-8'))

    for name in pending:
        pending[name] = pending[name].replace('org.bocoop.black.roomui', PACKAGE)
        pending[name] = pending[name].replace('BLACK Co-op UI TEST', 'BLACK Co-op NETWORK TEST')

    # The read-only probe intentionally removed network access. Restore it only
    # to the separate, opt-in, authenticated room build; not the accepted UI APK.
    manifest = 'app/src/main/AndroidManifest.xml'
    text = pending[manifest]
    text = once(text, '    <application',
                '    <uses-permission android:name="android.permission.INTERNET" />\n'
                '    <uses-permission android:name="android.permission.ACCESS_NETWORK_STATE" />\n'
                '    <application', manifest)
    pending[manifest] = text

    java = 'app/src/main/java/com/racas/black/BlackActivity.java'
    text = pending[java]
    text = observe_key_dispatch(text.replace('\r\n', '\n'), java)
    # A cloned profile may return no document. Only retry on another user tap.
    text = once(text, '    private void startImport() {\n        importing = importer.pick();',
        '''    private boolean alternatePicker;
    private boolean usingAlternate;
    private void startImport() {
        usingAlternate = false;
        if (alternatePicker) {
            alternatePicker = false;
            Intent pick = new Intent(Intent.ACTION_GET_CONTENT)
                    .addCategory(Intent.CATEGORY_OPENABLE).setType("*/*")
                    .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            try {
                startActivityForResult(pick, GameImporter.REQUEST);
                usingAlternate = true;
                importing = true;
                return;
            } catch (android.content.ActivityNotFoundException | SecurityException unavailable) {
                com.racas.black.coop.RoomDiagnostics.event("ISO_ALTERNATE_UNAVAILABLE");
            }
        }
        try {
            importing = importer.pick();
            alternatePicker = !importing;
        } catch (SecurityException denied) {
            importing = false;
            alternatePicker = true;
            com.racas.black.coop.RoomDiagnostics.event("ISO_DOCUMENT_PICKER_DENIED");
            dialog = new AlertDialog.Builder(this)
                    .setTitle("Import game")
                    .setMessage("This profile blocked the document picker. Try another file picker?")
                    .setPositiveButton("Choose ISO", (d, w) -> startImport())
                    .setNegativeButton("Cancel", null).show();
        }''', java)
    text = once(text, '        Uri uri = resultCode == RESULT_OK && data != null ? data.getData() : null;',
                '        Uri uri = selectedIso(resultCode, data);', java)
    text = once(text, '    private boolean alternatePicker;', '''    private static Uri selectedIso(int resultCode, Intent data) {
        if (resultCode != RESULT_OK || data == null) return null;
        try {
            return readSelectedIso(data);
        } catch (android.os.BadParcelableException | SecurityException invalid) {
            return null;
        }
    }
    private static Uri readSelectedIso(Intent data) {
        Uri uri = data.getData();
        android.content.ClipData clip = data.getClipData();
        if (clip != null) {
            if (clip.getItemCount() != 1 || clip.getItemAt(0) == null) return null;
            Uri item = clip.getItemAt(0).getUri();
            if (uri == null) uri = item;
            else if (item != null && !uri.equals(item)) return null;
        }
        if (uri == null || !"content".equals(uri.getScheme())) return null;
        String authority = uri.getAuthority();
        return authority == null || authority.trim().isEmpty() ? null : uri;
    }
    private boolean alternatePicker;''', java)
    text = once(text, '        File dir = new File(getExternalFilesDir(null), "assets");',
        '''        File own = getExternalFilesDir(null);
        if (own == null) {
            importing = false;
            com.racas.black.coop.RoomDiagnostics.event("ISO_PRIVATE_STORAGE_UNAVAILABLE");
            dialog = new AlertDialog.Builder(this).setTitle("Import game")
                    .setMessage("Private storage is unavailable in this profile. Check storage and try again.")
                    .setPositiveButton("OK", null).show();
            return;
        }
        File dir = new File(own, "assets");''', java)
    text = once(text, '        if (uri == null) {\n            importing = false;',
        '''        if (uri == null) {
            alternatePicker = !usingAlternate;
            com.racas.black.coop.RoomDiagnostics.event("ISO_PICKER_NO_URI");
            importing = false;''', java)
    text = once(text, '        importer.copy(uri, dir, ok -> {',
        '''        com.racas.black.coop.RoomDiagnostics.event("ISO_PICKER_RECEIVED_URI");
        importer.copy(uri, dir, ok -> {
            alternatePicker = !ok && !usingAlternate;
            com.racas.black.coop.RoomDiagnostics.event(ok ? "ISO_COPY_OK" : "ISO_COPY_INCOMPLETE");''', java)
    text = once(text, 'public class BlackActivity extends SDLActivity {',
                '''public class BlackActivity extends SDLActivity {
    // Invoked on the game UI thread through a narrow, no-guest-write JNI bridge.
    // HOST/JOIN are merely input forms; actual humans appear in a TLS roster.
    public void openCoopRoom(int row) {
        if (row != -102 && row != -103) return;
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) return;
            // Keeping SDL Activity foreground avoids the old pause/quit path.
            com.racas.black.coop.RoomOverlay.show(this,row);
        });
    }
    public String coopRoomStatusLine(int row) {
        return com.racas.black.coop.RoomAppRooms.statusLine(row);
    }
    // Called by genuine original local player update, NOT by Android UI,
    // NOT proof of loaded scene; safe, bounded camera eye coordinates only.
    public void coopRecordOriginalPlayerEye(int xCm,int yCm,int zCm,
                                            int bx,int by,int bz,int yawCentiDeg,
                                            int episode,int level,int stage,int padIntentFlags,boolean padShaped,int sourceAgeMs) {
        com.racas.black.coop.RoomAppRooms.originalPlayerEyeFromGameThread(
            xCm,yCm,zCm,bx,by,bz,yawCentiDeg,episode,level,stage,padIntentFlags,padShaped,sourceAgeMs);
    }
    // Bounded <=20-int read-only ingress: actual TLS authenticated room peer
    // commands are consumed on the genuine BLACK game thread, NEVER UI.
    public int[] coopPollTrustedHumanInputsFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollTrustedHumanInputsFromGameThread();
    }
    // Guest reads the current TLS-authenticated HOST canonical world on the
    // actual original BLACK game thread, never from a UI/network callback.
    public int[] coopPollHostWorldSnapshotFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollHostWorldSnapshotFromGameThread();
    }
    // Strict host-authoritative real 2-phone body pose, for the original
    // game thread only. It does NOT draw or spawn an original bot.
    public int[] coopPollOtherHumanBodySourceFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollOtherHumanBodySourceFromGameThread();
    }
    // Both phones: original UI frontend receives exact authenticated
    // first-stage host START intent, no Java-side game loader.
    public int[] coopPollFirstStageAutoMenuPlanFromOriginalFrontend() {
        return com.racas.black.coop.RoomAppRooms.firstStageAutoMenuPlanFromOriginalFrontend();
    }
    // 2-4 authenticated humans: exact host-sourced remote visual body feed.
    public int[] coopPollOtherHumanPresentationFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollOtherHumanPresentationFromGameThread();
    }
    public byte[] coopPollOriginalNameMaskFromGameThread(int[] expected,int peer) {
        return com.racas.black.coop.RoomAppRooms.pollOriginalNameMaskFromGameThread(expected,peer);
    }
    public int[] coopPollAllOtherHumanBodiesFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollAllOtherHumanBodiesFromGameThread();
    }
    // Genuine original NPC pool read-only sample from HOST game-thread;
    // guest gets bounded signed canonical NPC values after TLS COMMIT.
    public void coopRecordOriginalHostNpcSampleFromGameThread(int[] expected,int level,int stage,int[] sample,int sourceAgeMs) {
        com.racas.black.coop.RoomAppRooms.originalHostNpcSampleFromGameThread(expected,level,stage,sample,sourceAgeMs);
    }
    public int[] coopPollHostOriginalNpcWorldFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.pollHostOriginalNpcWorldFromGameThread();
    }
    public int[] coopPollHostObjectEventFromGameThread(int[] scope,boolean allowDequeue) {
        return com.racas.black.coop.RoomAppRooms.pollHostObjectEventFromGameThread(scope,allowDequeue);
    }
    public boolean coopOriginalHostObjectScopeCurrent(int[] scope, int sequence) {
        return com.racas.black.coop.RoomAppRooms.isHostObjectScopeCurrentFromGameThread(scope,sequence);
    }
    public int[] coopCaptureOriginalHostPropTicket(int episode, int level, int stage) {
        return com.racas.black.coop.RoomAppRooms.captureOriginalHostPropTicketFromGameThread(
            episode, level, stage);
    }
    public boolean coopOfferOriginalHostPropDepletion(int[] expected, int episode, int level, int stage, long key,
            int part, int count, int definition, int healthBits) {
        return com.racas.black.coop.RoomAppRooms.offerOriginalHostPropDepletionFromGameThread(
            expected, episode, level, stage, key, part, count, definition, healthBits);
    }
    public void coopPublishOriginalHostObjectives(int[] expected,int episode,int level,int stage,
            long sequence,byte[] records,int sourceAgeMs) {
        com.racas.black.coop.RoomAppRooms.publishOriginalHostObjectivesFromGameThread(
            expected,episode,level,stage,sequence,records,sourceAgeMs);
    }
    public byte[] coopOriginalHostObjectiveFrame(int[] scope) {
        return com.racas.black.coop.RoomAppRooms.originalHostObjectiveFrame(scope);
    }
    public boolean coopOriginalHostObjectiveCurrent(int[] scope,long sequence) {
        return com.racas.black.coop.RoomAppRooms.originalHostObjectiveCurrent(scope,sequence);
    }
    // Obtain HOST-owned authenticated room roster ordinal slots only.
    // No guest coordinates, no actor pointers and no game scene READY.
    public int coopHostAppearancePeerMaskFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.hostAppearancePeerMaskFromGameThread();
    }
    // Signed by HOST TLS COMMIT and independently matched original stage.
    // No remote packet may provide or override this value.
    public int coopHostCommittedOriginalSceneEpochFromGameThread() {
        return com.racas.black.coop.RoomAppRooms.hostCommittedOriginalSceneEpochFromGameThread();
    }
    // Pinned original BLACK FRONTEND tick polls the verified host's
    // PREPARE without any local player body. Bounded 8 ints; no loader.
    public int[] coopPollGuestPreparedStoryFromOriginalFrontend() {
        return com.racas.black.coop.RoomAppRooms.guestPreparedStoryFromOriginalFrontend();
    }
    // An original player running-world source gate independently remains
    // stable for 30 more ticks; the room validates the ticket/roster before
    // stage-only READY. NOT a scene loader or a shared AI/world proof.
    public void coopAttestOriginalRunningScene(int episode,int level,int stage,
         int sceneEpoch,int rosterRevision,int tokenHi,int tokenLo,int slot,byte[] objectiveIds) {
        com.racas.black.coop.RoomAppRooms.originalRunningSceneFromGameThread(
            episode,level,stage,sceneEpoch,rosterRevision,tokenHi,tokenLo,slot,objectiveIds);
    }
    // Positive original unload-phase transition. Host retires its old ticket;
    // guest retires only local authority. No game loader or room disconnect.
    public void coopRetireOriginalSceneUnload(int episode,int level,int stage) {
        com.racas.black.coop.RoomAppRooms.retireOriginalSceneUnloadFromGameThread(
            episode,level,stage);
    }
    // Matched original core/stream level and stage as values on the genuine
    // BLACK game thread. NOT a loaded-scene callback, never auto PREPARE.
    public void coopRecordOriginalStageIdentity(int episode,int level,int stage) {
        com.racas.black.coop.RoomAppRooms.originalStageIdentityFromGameThread(
            episode,level,stage);
    }
    // Only the pinned original Xbox SDL gamepad report from the ORIGINAL
    // player callback is eligible; Java sends only after story COMMIT.
    public boolean coopOfferOriginalGuestController(int episode,int level,int stage,
          int sceneEpoch,int revision,int tokenHi,int tokenLo,int slot,int participants,
          int x,int y,int yaw,int lookX,int lookY,boolean fire,boolean jump,int sourceAgeMs) {
        return com.racas.black.coop.RoomAppRooms.offerOriginalGuestControllerFromGameThread(
                episode,level,stage,sceneEpoch,revision,tokenHi,tokenLo,slot,participants,
                x,y,yaw,lookX,lookY,fire,jump,sourceAgeMs);
    }
''', java)
    text = once(text, '    @Override\n    protected void onPause() {',
                '''    @Override
    protected void onDestroy() {
        com.racas.black.coop.RoomGameShots.stop(this);
        com.racas.black.coop.RoomAppRooms.shutdown();
        com.racas.black.coop.RoomDiagnostics.event("APP_ACTIVITY_DESTROYED");
        com.racas.black.coop.RoomDiagnostics.flushAutomatically();
        super.onDestroy();
    }

    @Override
    protected void onPause() {
        com.racas.black.coop.RoomAppRooms.stopPreview();
        com.racas.black.coop.RoomGameShots.stop(this);
        com.racas.black.coop.RoomDiagnostics.event("APP_ACTIVITY_PAUSED");
        com.racas.black.coop.RoomDiagnostics.flushAutomatically();''', java)
    text = once(text, '        super.onCreate(savedInstanceState);',
                 '        com.racas.black.coop.RoomDiagnostics.activityStarted(this);\n        super.onCreate(savedInstanceState);\n        com.racas.black.coop.RoomAppRooms.attach(this);', java)
    pending[java] = text
    # Only an original local BLACK player-update hook may signal these
    # candidate transitions. This NEVER confirms a mission/scene or calls
    # RoomSession.reportSceneLoadedFromGameThread.
    text = pending[java]
    text = once(text, '    public String coopRoomStatusLine(int row) {',
        '''    public void coopRecordWorldTick(int code) {
        if (code == 1) com.racas.black.coop.RoomDiagnostics.event("WORLD_LOCAL_PLAYER_UPDATE_SEEN");
        else if (code == 2) com.racas.black.coop.RoomDiagnostics.event("WORLD_POINTER_CHANGED_UNVERIFIED");
        else if (code == 3) com.racas.black.coop.RoomDiagnostics.event("WORLD_MISSION_LAUNCH_ATTEMPT");
        else if (code == 4) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_DECL_CANDIDATE");
        else if (code == 5) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_SLOT12_PACKED_DECL");
        else if (code == 6) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_SLOT16_PACKED_DECL");
        else if (code == 7) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_SLOT20_PACKED_DECL");
        else if (code == 8) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_SLOT24_NORMPACK_DECL");
        else if (code == 9) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_SLOT28_FLOAT2_DECL");
        else if (code == 10) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_BOUND_INDEXED_DRAW");
        else if (code == 11) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_BOUND_ARRAY_DRAW");
        else if (code == 12) com.racas.black.coop.RoomDiagnostics.event("GPU_V36_BOUND_SAME_STREAM_12_20");
        else if (code == 2240) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_STAGE_PUBLISHED");
        else if (code == 2241) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_STAGE_REJECTED");
        else if (code == 2243) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_SCOPE_INVALID");
        else if (code == 2244) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_ROOT_MISMATCH");
        else if (code == 2245) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_PAIR_MISSING");
        else if (code == 2246) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TERMINAL_PAIR_EXPIRED");
        else if (code == 2242) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_STAGE_DISPATCH_CHAIN_OBSERVED");
        else if (code == 13) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_NON_FRONTEND_PLAYER_STABLE_UNVERIFIED_MISSION");
        else if (code == 14) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_CORE_PHASE_1C_RESOURCE_STREAM_STABLE_SOURCE_HINT_NOT_READY");
        else if (code == 15) com.racas.black.coop.RoomDiagnostics.event("FIRST_AUTHENTICATED_HUMAN_INPUT_ON_ORIGINAL_GAME_THREAD_NO_ACTOR");
        else if (code == 16) com.racas.black.coop.RoomDiagnostics.event("FIRST_AUTHENTICATED_HOST_WORLD_ON_ORIGINAL_GUEST_GAME_THREAD_NO_RENDERER");
        else if (code == 60) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_POOL_NO_ELIGIBLE_BOT_LOOK_SOURCE_NOT_READY");
        else if (code == 61) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_POOL_BOT_LOOK_BUT_ZERO_BLANK_RIG_SLOTS_NOT_READY");
        else if (code == 62) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_POOL_BOT_LOOK_ONE_BLANK_RIG_SLOT_NOT_READY");
        else if (code == 63) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_POOL_BOT_LOOK_TWO_BLANK_RIG_SLOTS_NOT_READY");
        else if (code == 64) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_POOL_BOT_LOOK_THREE_OR_MORE_BLANK_RIG_SLOTS_NOT_READY");
        else if (code == 65) com.racas.black.coop.RoomDiagnostics.event("FIRST_SOURCE_ORIGINAL_GUEST_MERGED_INPUT_QUEUED_NOT_GAMEPLAY");
        else if (code == 66) com.racas.black.coop.RoomDiagnostics.event("FIRST_ORIGINAL_GUEST_TOUCH_INPUT_QUEUED_NOT_GAMEPLAY");
        else if (code == 67) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_CORE_LEVEL_STAGE_MATCH_STREAM_SOURCE_HINT_NOT_READY");
        else if (code == 68) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_CORE_LEVEL_STAGE_CONFLICT_STREAM_SOURCE_HINT_NOT_READY");
        else if (code == 69) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_CORE_LEVEL_STAGE_UNKNOWN_SOURCE_HINT_NOT_READY");
        else if (code == 70) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_ONE_RIG_PROPOSED_NO_ACTOR");
        else if (code == 71) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_TWO_RIGS_PROPOSED_NO_ACTOR");
        else if (code == 72) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_THREE_RIGS_PROPOSED_NO_ACTOR");
        else if (code == 73) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_NO_ORIGINAL_BOT_TEMPLATE");
        else if (code == 74) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_NOT_ENOUGH_SAFE_BLANK_SLOTS");
        else if (code == 75) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HUMAN_LOOK_PROPOSAL_INVALIDATED_NO_ACTOR");
        else if (code == 76) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_HOST_STAGE_ON_FRONTEND_ENGINE_THREAD_NO_LOADER");
        else if (code == 77) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_HOST_STAGE_CHANGED_ON_FRONTEND_THREAD_NO_LOADER");
        else if (code == 78) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_SELECTED_LEVEL_MATCHES_AUTH_HOST_STAGE_NO_READY");
        else if (code == 79) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_SELECTED_LEVEL_CONFLICTS_AUTH_HOST_STAGE_NO_READY");
        else if (code == 81) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_RUNNING_LEVEL_MATCHES_HOST_STAGE_NO_SHARED_WORLD");
        else if (code == 90) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_HUMAN_BOT_VISUAL_SLOT_INITIALIZED_UNTESTED");
        else if (code == 91) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_HUMAN_BOT_DRAW_CALLED_NOT_VISUAL_PROOF");
        else if (code == 2200) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_ORIGINAL_GRID_DRAW_ENTERED_NOT_DISPLAY_PROOF");
        else if (code == 2201) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_ORIGINAL_RENDER_THREAD_MISMATCH");
        else if (code == 2202) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_ORIGINAL_GRID_WORLD_MISMATCH");
        else if (code == 2203) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_NO_TRUSTED_HOST_PEER_FRAME");
        else if (code == 2204) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_PEER_BODY_MISSING_OR_STALE");
        else if (code == 2205) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_ORIGINAL_BOT_POOL_UNREADABLE");
        else if (code == 2206) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_NO_SAFE_SOLDIER_DONOR_OR_BLANK_SLOT");
        else if (code == 2207) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_ORIGINAL_ANIMATION_FUNCTION_MISSING");
        else if (code == 2208) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_SOLDIER_MODEL_RESOURCE_UNSAFE");
        else if (code == 2209) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_SLOT_RECLAIMED_OR_CONSTRUCTOR_REJECTED");
        else if (code == 2210) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_REMOTE_VISUAL_DRAW_METHOD_UNAVAILABLE");
        else if (code == 92) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TWO_PHONE_AUTO_MENU_DIFFICULTY_PAGE_REQUESTED");
        else if (code == 93) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_TWO_PHONE_AUTO_MENU_CONFIRM_SENT");
        else if (code == 89) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_LOCAL_PLAYER_RECORD_BOUND_READ_ONLY");
        else if (code == 95) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_POOL_UNREADABLE_NO_ACTOR");
        else if (code == 96) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_POOL_ZERO_FREE_SLOTS_NO_ACTOR");
        else if (code == 97) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_POOL_ONE_FREE_SLOT_NO_ACTOR");
        else if (code == 98) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_POOL_TWO_FREE_SLOTS_NO_ACTOR");
        else if (code == 99) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_AI_TARGET_POOL_THREE_OR_MORE_FREE_SLOTS_NO_ACTOR");
        else if (code == 102) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_HOST_NPC_VALUES_FIRST_TLS_RECEIVED_NOT_SHARED_AI");
        else if (code == 103) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_HOST_OBJECT_EVENT_INBOX_NOT_NATIVE_DOOR_APPLIED");
        else if (code == 104) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_GUEST_SOURCE_FORWARD_YAW_NOT_AVAILABLE_USING_NEUTRAL");
        else if (code == 2100) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_PHYSICS_POOL_UNREADABLE_NO_ACTOR");
        else if (code == 2101) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_LOCAL_PHYSICS_PROXY_NOT_VERIFIED");
        else if (code == 2102) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_PHYSICS_POOL_INSUFFICIENT_RESERVED_FREE_SLOTS");
        else if (code == 2103) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_PHYSICS_PROXY_CAPACITY_SOURCE_ELIGIBLE_NO_NEW_ACTOR");
        else if (code == 2120) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_MATCHED_SOURCE");
        else if (code == 2121) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_BAD_AUTHENTICATED_ROSTER");
        else if (code == 2122) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_COMMITTED_INPUT_EPOCH");
        else if (code == 2123) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_MISSING_FRESH_HUMAN_INPUT");
        else if (code == 2124) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SAFE_PHYSICS_CAPACITY");
        else if (code == 2125) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SAFE_AI_TARGET_CAPACITY");
        else if (code == 2126) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SOLDIER_BODY_CAPACITY");
        else if (code == 2127) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_EXTRA_ACTOR_GATE_SOURCE_ELIGIBLE_NO_GAMEPLAY_ACTOR");
        else if (code >= 2130 && code <= 2151) com.racas.black.coop.RoomDiagnostics.originalPostFrameEvent(code);
        else if (code == 2152) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CONTROL_SHAPE_UNAVAILABLE");
        else if (code == 2153) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CONTROL_OWNER_HOLD_OBSERVED");
        else if (code == 2154) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CONTROL_SCRIPTED_SHAPE_OBSERVED");
        else if (code == 2155) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CONTROL_NO_SOURCE_OBSERVED");
        else if (code == 2156) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CONTROL_PAD_SHAPE_NO_INPUT_PROOF");
        else if (code == 2157) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_PAIR_FRESH_GUEST_MOVE_INTENT");
        else if (code == 2158) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_HOST_PAIR_FRESH_GUEST_FIRE_INTENT");
        else if (code == 2159) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_PAIR_BODY_CLIP_UNKNOWN");
        else if (code == 2160) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_PAIR_BODY_CLIP_OUTSIDE");
        else if (code == 2161) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_PAIR_BODY_CLIP_UNCERTAIN");
        else if (code == 2162) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_PAIR_BODY_CLIP_INSIDE");
        else if (code == 2163) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_UNKNOWN");
        else if (code == 2164) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_OUTSIDE");
        else if (code == 2165) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_INSIDE");
        else if (code == 2166) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_EYE");
        else if (code == 2167) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_DEPTH");
        else if (code == 2168) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_HORIZONTAL");
        else if (code == 2169) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_VERTICAL");
        else if (code == 2170) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_BOTH_AXES");
        else if (code >= 2171 && code <= 2178)
            com.racas.black.coop.RoomDiagnostics.event("HOST_RESOURCE_HINTS_"+(code-2171));
        else if (code == 2180) com.racas.black.coop.RoomDiagnostics.event("GUEST_LOCAL_CONTROL_UNAVAILABLE");
        else if (code == 2181) com.racas.black.coop.RoomDiagnostics.event("GUEST_LOCAL_CONTROL_OWNER_HOLD");
        else if (code == 2182) com.racas.black.coop.RoomDiagnostics.event("GUEST_LOCAL_CONTROL_SCRIPTED");
        else if (code == 2183) com.racas.black.coop.RoomDiagnostics.event("GUEST_LOCAL_CONTROL_NO_SOURCE");
        else if (code == 2184) com.racas.black.coop.RoomDiagnostics.event("GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY");
        else if (code == 2185) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_BEHIND");
        else if (code == 2186) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_OFF_LEFT");
        else if (code == 2187) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_OFF_RIGHT");
        else if (code == 2188) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_OFF_BELOW");
        else if (code == 2189) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_OFF_ABOVE");
        else if (code == 2190) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_BEFORE_NEAR");
        else if (code == 2191) com.racas.black.coop.RoomDiagnostics.event("PAIR_CLIP_SAMPLE_BEYOND_FAR");
        else if (code == 2192) com.racas.black.coop.RoomDiagnostics.event("LOCAL_PREVIEW_DRAW_SUBMITTED");
        else if (code >= 2402 && code <= 2527)
            com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_CHECKPOINT_UNIT_"+(code-2400)+"_ADVANCE_SOURCE_HINT");
        else if (code == 2530) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LOCAL_PLAYER_AI_HEALTH_DECREASE_SOURCE_HINT");
        else if (code == 20) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LAUNCH_DIFFICULTY_EASY_NOT_MISSION");
        else if (code == 21) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LAUNCH_DIFFICULTY_NORMAL_NOT_MISSION");
        else if (code == 22) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LAUNCH_DIFFICULTY_HARD_NOT_MISSION");
        else if (code == 23) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LAUNCH_DIFFICULTY_BLACK_OPS_NOT_MISSION");
        else if (code == 24) com.racas.black.coop.RoomDiagnostics.event("ORIGINAL_LAUNCH_DIFFICULTY_UNAVAILABLE");
        else if (code >= 30 && code <= 38 && code != 32)
            com.racas.black.coop.RoomAppRooms.originalLevelResourceHintFromGameThread(code - 30);
        else if (code >= 100 && code <= 423)
            com.racas.black.coop.RoomAppRooms.originalMissionFieldCandidateFromGameThread(code);
        else if (code >= 500 && code <= 2029)
            com.racas.black.coop.RoomAppRooms.originalStreamingStageFromGameThread(code);
    }
    public String coopRoomStatusLine(int row) {''', java)
    pending[java] = text

    # Host/Join in the accepted Flash page dispatch to a same-Activity dialog, which
    # owns TLS; no guest actor is created and no network worker touches Flash.
    menu = 'src/game/options_menu.cpp'
    text = pending[menu]
    text = once(text, '#include "coop/room_ui.h"',
                '#include "coop/room_ui.h"\n#include "coop/room_net_ui.hpp"', menu)
    values = {
        '-101': 'OFFLINE / PREVIEW',
        '-102': 'NOT AVAILABLE',
        '-103': 'NOT AVAILABLE',
        '-104': '2-4 PLANNED',
        '-105': 'LAN / VPN PLANNED',
    }
    for ident,old in values.items():
        text = once(text, f'case {ident}: return "{old}";',
                    f'case {ident}: return blackcoop::AndroidRoomRow({ident});', menu)
    # The accepted read-only UI deliberately intercepted all synthetic ROOM
    # rows in UpdateRow. Upgrade only HOST and JOIN to explicit confirmed
    # actions; preserve scrolling and never forward negative option IDs.
    needle = '''    if (IsRoomRow(row)) {
        // Still allow moving through all the read-only rows with the D-pad.
        // This handler must never forward these placeholder IDs to options.
        if (!g_page.extra && UpdateScroll(ctx, slot, id))
            W32(ui + kMenuInput, 0);
        return;
    }'''
    replacement = '''    if (IsRoomRow(row)) {
        if (!g_page.extra && g_page.mode == kEntries &&
            (row->id == -102 || row->id == -103) && id == kInputConfirm) {
            blackcoop::OpenAndroidLobby(row->id);
            W32(ui + kMenuInput, 0);
        } else if (!g_page.extra && UpdateScroll(ctx, slot, id)) {
            W32(ui + kMenuInput, 0);
        }
        return;
    }'''
    text = once(text, needle, replacement, menu)
    pending[menu] = text

    # Compile Java sources in the game APK's existing com.racas.black namespace.
    java_sources = {
        'RoomWire.java': 'lobby/java/com/racas/black/coop/RoomWire.java',
        'RoomStoryWire.java': 'lobby/java/com/racas/black/coop/RoomStoryWire.java',
        'RoomHumanInputWire.java': 'lobby/java/com/racas/black/coop/RoomHumanInputWire.java',
        'RoomWorldSnapshotWire.java': 'lobby/java/com/racas/black/coop/RoomWorldSnapshotWire.java',
        'RoomNpcWorldWire.java': 'lobby/java/com/racas/black/coop/RoomNpcWorldWire.java',
        'RoomObjectEventWire.java': 'lobby/java/com/racas/black/coop/RoomObjectEventWire.java',
        'RoomObjectiveChunks.java': 'lobby/java/com/racas/black/coop/RoomObjectiveChunks.java',
        'RoomCameraEyeWire.java': 'lobby/java/com/racas/black/coop/RoomCameraEyeWire.java',
        'RoomTls.java': 'lobby/java/com/racas/black/coop/RoomTls.java',
        'RoomDirect.java': 'lobby/java/com/racas/black/coop/RoomDirect.java',
        'RoomDiscovery.java': 'lobby/java/com/racas/black/coop/RoomDiscovery.java',
        'RoomSession.java': 'lobby/java/com/racas/black/coop/RoomSession.java',
        'RoomOriginalHostStagePrepareGate.java': 'lobby/java/com/racas/black/coop/RoomOriginalHostStagePrepareGate.java',
        'RoomHostHumanKinematics.java': 'lobby/java/com/racas/black/coop/RoomHostHumanKinematics.java',
        'RoomGuestHostWorldSource.java': 'lobby/java/com/racas/black/coop/RoomGuestHostWorldSource.java',
        'RoomScanGate.java': 'lobby/java/com/racas/black/coop/RoomScanGate.java',
        'RoomPeerTrust.java': 'lobby/java/com/racas/black/coop/RoomPeerTrust.java',
        'RoomPresence.java': 'lobby/java/com/racas/black/coop/RoomPresence.java',
        'RoomIdentity.java': 'lobby/android/com/racas/black/coop/RoomIdentity.java',
        'RoomAppRooms.java': 'lobby/android/com/racas/black/coop/RoomAppRooms.java',
        'RoomNameRaster.java': 'lobby/android/com/racas/black/coop/RoomNameRaster.java',
        'RoomNameMaskCache.java': 'lobby/android/com/racas/black/coop/RoomNameMaskCache.java',
        'RoomGameShots.java': 'lobby/android/com/racas/black/coop/RoomGameShots.java',
        'RoomOverlay.java': 'lobby/android/com/racas/black/coop/RoomOverlay.java',
        'RoomDiagnostics.java': 'lobby/android/com/racas/black/coop/RoomDiagnostics.java',
    }
    for name, source in java_sources.items():
        destination = 'app/src/main/java/com/racas/black/coop/' + name
        content = (HERE / source).read_text(encoding='utf-8')
        pending[destination] = content

    for mod_header in ('room_original_scene_scope_witness.hpp','room_original_guest_span.hpp','room_mod_human_presentation.hpp','room_mod_human_presentation_witness.hpp','room_mod_placeholder_draw.hpp','room_mod_placeholder_submit.hpp','room_mod_placeholder_upload_kernel.hpp','room_mod_name_texture.hpp','room_mod_name_mask_witness.hpp','room_mod_name_texture_slots.hpp','room_mod_name_texture_lifetime.hpp','room_mod_name_submit.hpp'):
        pending['src/coop/'+mod_header]=(HERE/'room_network'/mod_header).read_text(encoding='utf-8')
    pending['src/coop/room_net_ui.hpp'] = (HERE / 'room_network/room_net_ui.hpp').read_text(encoding='utf-8')
    for camera_header in ('room_original_world_camera_frame.hpp', 'room_original_world_camera_witness.hpp'):
        pending['src/coop/' + camera_header] = (HERE / 'room_network' / camera_header).read_text(encoding='utf-8')
    pending['src/coop/room_original_post_frame_contract.hpp'] = (HERE / 'room_network/room_original_post_frame_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_frame_continuity_contract.hpp'] = (HERE / 'room_network/room_original_frame_continuity_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_scene_lifetime_trace.hpp'] = (HERE / 'room_network/room_original_scene_lifetime_trace.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_multi_actor_lanes.hpp'] = (HERE / 'room_network/room_original_host_multi_actor_lanes.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_setup_tick.hpp'] = (HERE / 'room_network/room_original_host_setup_tick.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_canonical_source_barrier.hpp'] = (HERE / 'room_network/room_original_guest_canonical_source_barrier.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_post_frame_witness.hpp'] = (HERE / 'room_network/room_original_post_frame_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_world_tick.hpp'] = (HERE / 'room_network/room_world_tick.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_eye_contract.hpp'] = (HERE / 'room_network/room_original_eye_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_nonfrontend_original_player.hpp'] = (HERE / 'room_network/room_nonfrontend_original_player.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_launch_difficulty_contract.hpp'] = (HERE / 'room_network/room_original_launch_difficulty_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_mission_field_hint.hpp'] = (HERE / 'room_network/room_original_mission_field_hint.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_launch_difficulty_witness.hpp'] = (HERE / 'room_network/room_original_launch_difficulty_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_eye_witness.hpp'] = (HERE / 'room_network/room_original_eye_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_objective_source.hpp'] = (HERE / 'room_network/room_original_objective_source.hpp').read_text(encoding='utf-8')
    pending['src/coop/original_other_human_body_source.hpp'] = (HERE / 'room_network/original_other_human_body_source.hpp').read_text(encoding='utf-8')
    pending['src/coop/original_all_other_humans_contract.hpp'] = (HERE / 'room_network/original_all_other_humans_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_other_human_body_source_witness.hpp'] = (HERE / 'room_network/room_other_human_body_source_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_soldier_copy.hpp'] = (HERE / 'room_network/room_original_soldier_copy.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_live_remote_bot.hpp'] = (HERE / 'room_network/room_original_live_remote_bot.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_remote_human_motion_contract.hpp'] = (HERE / 'room_network/room_original_remote_human_motion_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_ai_target_contract.hpp'] = (HERE / 'room_network/room_original_ai_target_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_ai_target_witness.hpp'] = (HERE / 'room_network/room_original_ai_target_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_physics_proxy_contract.hpp'] = (HERE / 'room_network/room_original_host_physics_proxy_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_physics_proxy_witness.hpp'] = (HERE / 'room_network/room_original_host_physics_proxy_witness.hpp').read_text(encoding='utf-8')
    # Opt-in compile-only original player storage and real physics ownership.
    # No actor setup, guest call or room READY is enabled by these headers.
    for name in ('room_original_host_proxy_engine.hpp',
                 'room_original_host_proxy_kernel.hpp',
                 'room_original_host_player_storage.hpp',
                 'room_original_host_player_storage_kernel.hpp',
                 'room_original_host_player_link_exchange.hpp',
                  'room_original_host_player_shadow_plan.hpp'):
        pending['src/coop/' + name] = (HERE / 'room_network' / name).read_text(encoding='utf-8')
    pending['src/coop/room_original_host_extra_actor_contract.hpp'] = (HERE / 'room_network/room_original_host_extra_actor_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_extra_actor_witness.hpp'] = (HERE / 'room_network/room_original_host_extra_actor_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_npc_source_witness.hpp'] = (HERE / 'room_network/room_original_host_npc_source_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_npc_contract.hpp'] = (HERE / 'room_network/room_original_guest_host_npc_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_npc_witness.hpp'] = (HERE / 'room_network/room_original_guest_host_npc_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_eye_value_bridge.hpp'] = (HERE / 'room_network/room_original_eye_value_bridge.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_object_contract.hpp'] = (HERE / 'room_network/room_original_guest_host_object_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_authorized_part_adapter.hpp'] = (HERE / 'room_network/room_original_authorized_part_adapter.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_object_witness.hpp'] = (HERE / 'room_network/room_original_guest_host_object_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/original_first_stage_auto_menu_contract.hpp'] = (HERE / 'room_network/original_first_stage_auto_menu_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_first_stage_auto_menu_witness.hpp'] = (HERE / 'room_network/room_original_first_stage_auto_menu_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_streaming_stage_contract.hpp'] = (HERE / 'room_network/room_original_streaming_stage_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_streaming_stage_witness.hpp'] = (HERE / 'room_network/room_original_streaming_stage_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_core_phase_witness.hpp'] = (HERE / 'room_network/room_original_core_phase_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_core_stage_identity_contract.hpp'] = (HERE / 'room_network/room_original_core_stage_identity_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_bot_pool_contract.hpp'] = (HERE / 'room_network/room_original_bot_pool_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_bot_pool_witness.hpp'] = (HERE / 'room_network/room_original_bot_pool_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_local_pad_tap.hpp'] = (HERE / 'room_network/room_original_local_pad_tap.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_pad_contract.hpp'] = (HERE / 'room_network/room_original_guest_pad_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_pad_witness.hpp'] = (HERE / 'room_network/room_original_guest_pad_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_trusted_input_contract.hpp'] = (HERE / 'room_network/room_original_trusted_input_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_remote_pad_plan.hpp'] = (HERE / 'room_network/room_original_host_remote_pad_plan.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_inbox.hpp'] = (HERE / 'room_network/room_original_host_inbox.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_host_pad_port_bridge.hpp'] = (HERE / 'room_network/room_original_host_pad_port_bridge.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_trusted_input_witness.hpp'] = (HERE / 'room_network/room_original_trusted_input_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_world_contract.hpp'] = (HERE / 'room_network/room_original_guest_host_world_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_host_world_witness.hpp'] = (HERE / 'room_network/room_original_guest_host_world_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_prepared_story_contract.hpp'] = (HERE / 'room_network/room_original_guest_prepared_story_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_prepared_story_witness.hpp'] = (HERE / 'room_network/room_original_guest_prepared_story_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_launch_match_contract.hpp'] = (HERE / 'room_network/room_original_guest_launch_match_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_guest_launch_match_witness.hpp'] = (HERE / 'room_network/room_original_guest_launch_match_witness.hpp').read_text(encoding='utf-8')
    pending['src/coop/room_original_running_scene_source_gate.hpp'] = (HERE / 'room_network/room_original_running_scene_source_gate.hpp').read_text(encoding='utf-8')
    pending['src/coop/world_tick_contract.hpp'] = (HERE / 'room_network/world_tick_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/gpu_decl_contract.hpp'] = (HERE / 'room_network/gpu_decl_contract.hpp').read_text(encoding='utf-8')
    pending['src/coop/gpu_decl_witness.hpp'] = (HERE / 'room_network/gpu_decl_witness.hpp').read_text(encoding='utf-8')

    # HOOK001/video 2026-11-22 proves the owner drives the ORIGINAL game
    # through the native touchscreen. Original Android src/native/input.cpp
    # applies touch::Apply(port,p) to the REAL merged port-0 Xbox report.
    # Capture that report ONCE at its actual source without any second Poll(0):
    # a second call also invokes app::kGame.pad and can alter input semantics.
    # Observe only horizontal touch look, never log coordinates or key values.
    # Keep the original short circuit and one exchange per axis.
    # Process-wide mixer activity only. Never log or inspect audio samples.
    audio_file='native/audio.cpp'
    audio=originals[audio_file].decode('utf-8').replace('\r\n','\n')
    audio=once(audio,'namespace audio {','''extern std::atomic<unsigned> roomMixerActivity;
static_assert(std::atomic<unsigned>::is_always_lock_free);
namespace audio {''',audio_file)
    render='        p.render(p.mix.data(), kBlock);'
    audio=once(audio,render,render+'''
        roomMixerActivity.fetch_or(1u, std::memory_order_relaxed);''',audio_file)
    put='SDL_PutAudioStreamData(stream, p.out.data(), int(want * sizeof(float)))'
    pending[audio_file]=once(audio,'    '+put+';',f'''    const bool queued = {put};
    roomMixerActivity.fetch_or(queued ? 2u : 4u, std::memory_order_relaxed);''',audio_file)
    # Process-wide DirectSound packet lifecycle. No packet content, IDs,
    # extra guest reads or per-sample instrumentation in the mix loop.
    for filename, markers in (
            ('src/sound/streams.cpp', (('    v.packets.push_back(pk);', 1),
                                       ('    for (auto& pk : v.packets) Complete(v, pk, kFlushed);', 4),
                                       ('    v.sync = a[1] == 2;', 8))),
            ('src/sound/mixer.cpp', (('        Complete(v, pk, 0);', 2),))):
        source=originals[filename].decode('utf-8').replace('\r\n','\n')
        for anchor, bit in markers:
            indent=anchor[:len(anchor)-len(anchor.lstrip())]
            source=once(source,anchor,anchor+'\n'+indent+
                        f'roomStreamActivity.fetch_or({bit}u, std::memory_order_relaxed);',filename)
        pending[filename]='#include <atomic>\nextern std::atomic<unsigned> roomStreamActivity;\n'+source
    # Observe the stock film classification and existing quad count only.
    # A draw request gives no evidence of a new decoded frame or presentation.
    hud_file='src/game/hud.cpp'
    hud=originals[hud_file].decode('utf-8').replace('\r\n','\n')
    hud=once(hud,'using namespace kernel;', 'extern std::atomic<unsigned> roomFilmDraw;\nusing namespace kernel;',hud_file)
    draw='    g_film = CurrentFilm();\n    __imp__sub_001217C0(ctx, base);\n    g_film = Film::None;'
    hud=once(hud,draw,'''    g_film = CurrentFilm();
    const bool shown = g_film == Film::Shown;
    roomFilmDraw.fetch_or(shown ? 1u : 8u, std::memory_order_relaxed);
    __imp__sub_001217C0(ctx, base);
    if (shown) roomFilmDraw.fetch_or(2u, std::memory_order_relaxed);
    g_film = Film::None;''',hud_file)
    quad='X86_FUNC(sub_000D6C00) {\n    uint32_t quads = R32(ctx.esp + 8);'
    pending[hud_file]=once(hud,quad,quad+'''
    if (quads && g_film == Film::Shown) roomFilmDraw.fetch_or(4u, std::memory_order_relaxed);''',hud_file)
    vk_file='native/vulkan.cpp'
    vk=observe_body_samples(originals[vk_file].decode('utf-8').replace('\r\n','\n'),vk_file)
    vk=once(vk,'#include "host.h"', '#include "host.h"\n#include "coop/room_original_frame_continuity_contract.hpp"\n#include <SDL3/SDL_timer.h>',vk_file)
    for i,call in enumerate(('    bool shown = AcquireImage(index);',
                             '    Submit(false, shown);',
                             '    ResetFrame(next);')):
        vk=once(vk,call,f'    blackcoop::LocalVulkanMarks().Mark({2*i}, SDL_GetTicks());\n'
                +call+f'\n    blackcoop::LocalVulkanMarks().Mark({2*i+1}, SDL_GetTicks());',vk_file)
    for i,call in enumerate(('    WaitValue(f.value);','    for (Image& im : f.images) Destroy(im);')):
        mark=f'    blackcoop::LocalVulkanMarks().ResetMark({i}, SDL_GetTicks());'
        vk=once(vk,call,call+'\n'+mark if i==0 else mark+'\n'+call,vk_file)
    for kind,call in enumerate(('                vkWaitForFences(dev_, 1, &p.fence, VK_TRUE, UINT64_MAX);',
                                '    wait_semaphores_(dev_, &wi, UINT64_MAX);'),1):
        indent=call[:len(call)-len(call.lstrip())]
        mark=indent+f'blackcoop::LocalVulkanMarks().WaitMark({kind}, '
        vk=once(vk,call,mark+'false, SDL_GetTicks());\n'+call+'\n'+mark+'true, SDL_GetTicks());',vk_file)
    for timeline, calls in (('false', ('        std::lock_guard lock(fence_lock_);', '        PollFences();')),
                            ('true', ('    counter_value_(dev_, timeline_, &v);',))):
        anchor='\n'.join(calls)
        indent=calls[0][:len(calls[0])-len(calls[0].lstrip())]
        def probe(i):
            return indent+f'blackcoop::LocalVulkanMarks().ProbeMark({timeline}, {i}, SDL_GetTicks());'
        vk=once(vk,anchor,'\n'.join([probe(0)]+[call+'\n'+probe(i+1) for i,call in enumerate(calls)]),vk_file)
    # Preview362: the timeline counter read itself stalled the replay worker.
    # Only a paired QEMU Present may wait directly for the identical slot value.
    # Other resets (including synchronous Submit) keep the stock path.
    vk=once(vk,'    void ResetFrame(Frame& f);',
            '    void ResetFrame(Frame& f, bool pairedPresent = false);',vk_file)
    vk=once(vk,'    ResetFrame(next);','    ResetFrame(next, pairTracking_);',vk_file)
    vk=once(vk,'void VulkanBackend::ResetFrame(Frame& f) {\n    WaitValue(f.value);',
            '''void VulkanBackend::ResetFrame(Frame& f, bool pairedPresent) {
    bool satisfied = false;
    if (pairedPresent && timeline_ok_ && f.value) {
        const uint64_t target = f.value;
        VkSemaphoreWaitInfoKHR wi{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO_KHR};
        wi.semaphoreCount = 1;
        wi.pSemaphores = &timeline_;
        wi.pValues = &target;
        blackcoop::LocalVulkanMarks().WaitMark(2, false, SDL_GetTicks());
        satisfied = wait_semaphores_(dev_, &wi, UINT64_MAX) == VK_SUCCESS;
        blackcoop::LocalVulkanMarks().WaitMark(2, true, SDL_GetTicks());
    }
    if (!satisfied) WaitValue(f.value);''',vk_file)
    pending[vk_file]=vk
    touch_file='native/touch.cpp'
    touch=originals[touch_file].decode('utf-8').replace('\r\n','\n')
    touch=once(touch,'#include "host.h"', '''#include "host.h"
#include "core/log.h"
#include <sys/system_properties.h>

// Only the disposable guest emulator has both the property and marker.
static bool RoomGuestStickFixture() {
    static const bool enabled = [] {
        char qemu[PROP_VALUE_MAX]{};
        if (__system_property_get("ro.kernel.qemu", qemu) != 1 || qemu[0] != '1') return false;
        const char* dir = SDL_GetAndroidExternalStoragePath();
        if (!dir || !*dir) return false;
        std::ifstream marker(std::filesystem::path(dir) / "bo-lab-stick", std::ios::binary);
        char tag[9]{};
        marker.read(tag, sizeof(tag));
        return marker.eof() && marker.gcount() == 8 && std::string_view(tag, 8) == "guest-v1";
    }();
    return enabled;
}

static int16_t RoomLiveStick(float travel, uint64_t motion, uint64_t now) {
    if (!motion || now < motion || now - motion >= 250000000ULL ||
        !std::isfinite(travel) || std::abs(travel) < .04f) return 0;
    return int16_t(std::clamp(travel * 6.f, -1.f, 1.f) * 32767.f);
}

static void ObserveRoomTouchLook(unsigned kind) {
    static std::atomic<unsigned> counts[4]{};
    auto& count=counts[kind];
    if(count.load(std::memory_order_relaxed)<48u &&
       count.fetch_add(1u,std::memory_order_relaxed)<48u)
        LOGR("BO_TOUCH_LOOK_C%u",kind);
}''',touch_file)
    touch=once(touch,'    bool stale = now - g_take_ms.exchange(now) >= kPlayMs;',
               '    bool stale = now - g_take_ms.exchange(now) >= kPlayMs;',touch_file)
    touch=once(touch,'    if ((!x && !y && !tx && !ty) || stale || !Active()) return false;',
               '''    if (!x && !y && !tx && !ty) return false;
    if (stale) {
        if (tx) ObserveRoomTouchLook(1);
        return false;
    }
    if (!Active()) {
        if (tx) ObserveRoomTouchLook(2);
        return false;
    }
    if (tx) ObserveRoomTouchLook(3);''',touch_file)
    touch=once(touch,'        f.role = Role::Look;',
               '''        f.role = Role::Look;
        ObserveRoomTouchLook(0);
        f.roomStick = RoomGuestStickFixture();''',touch_file)
    touch=once(touch,'struct Finger {','''struct Finger {
    bool roomStick = false;
    uint64_t roomMotion = 0;''',touch_file)
    touch=once(touch,'void FingerMove(SDL_FingerID id, float x, float y) {',
               'void FingerMove(SDL_FingerID id, float x, float y, uint64_t timestamp) {',touch_file)
    touch=once(touch,'FingerMove(e.tfinger.fingerID, x, y);',
               'FingerMove(e.tfinger.fingerID, x, y, e.tfinger.timestamp);',touch_file)
    anchor='            input::g_touch_dx += int(std::lround(dx * k));'
    touch=once(touch,anchor,'''            if (f.roomStick && f.role == Role::Look) {
                f.roomMotion = timestamp;
            } else {
    '''+anchor+'''
            }''',touch_file)
    anchor='    if (used) pad.connected = true;'
    touch=once(touch,anchor,'''    // g_lock protects the same live list that FingerUp/cancel erases.
    if (!pad.rx && g_fingers.size() == 1 && g_fingers.front().roomStick &&
        g_fingers.front().role == Role::Look && !InMenus() && input::Active()) {
        const auto& finger = g_fingers.front();
        const float width = Width();
        if (width > 0) {
            pad.rx = RoomLiveStick((finger.x - finger.x0) / width, finger.roomMotion, SDL_GetTicksNS());
            if (pad.rx) {
                used = true;
                static unsigned reports = 0;
                if (reports < 48u) {
                    ++reports;
                    LOGR("BO_GUEST_STICK_RX");
                }
            }
        }
    }
''' + anchor,touch_file)
    pending[touch_file]=touch
    pad_file='native/input.cpp'
    pad=originals[pad_file].decode('utf-8').replace('\r\n','\n')
    pad=once(pad,'#include "host.h"',
              '#include "host.h"\n#include "coop/room_original_local_pad_tap.hpp"\n#include "coop/room_original_host_inbox.hpp"\n#include "coop/room_original_host_pad_port_bridge.hpp"',pad_file)
    # Fail closed if upstream changes the observed A/START mapping or original
    # JNI decisions; diagnostics must never silently describe a different path.
    for mapping in ('        case 108: bit = 4; break;   // BUTTON_START (Options)',
                    '        case 96: analog = 0; break;   // BUTTON_A (cross)'):
        pad=once(pad,mapping,mapping,pad_file)
    loose_body='''    int bit, analog;
    LooseKey(code, bit, analog);
    if (bit < 0 && analog < 0) return;
    std::lock_guard lock(g_loose_lock);
    g_loose.seen = true;
    if (bit >= 0) g_loose.buttons = uint16_t(down ? g_loose.buttons | (1u << bit) : g_loose.buttons & ~(1u << bit));
    if (analog >= 0) g_loose.analog[analog] = down ? 0xFF : 0;
}'''
    pad=once(pad,loose_body,loose_body,pad_file)
    pad=once(pad,'''                                                                                     jboolean down) {
    int bit, analog;''',
    '''                                                                                     jboolean down) {
    // Diagnostic storage only; no payload outside these three fixed categories.
    if (code==96 || code==108 || code==66) {
        static std::mutex diagnosticLock;
        std::lock_guard diagnosticGuard(diagnosticLock);
        static unsigned count=0;
        if (count<16) {
            ++count;
            LOGR("input_native_loose category=%d down=%d", int(code), int(down!=0));
        }
    }
    int bit, analog;''',pad_file)
    pad=once(pad,'''    touch::Apply(port, p);
    if (app::kGame.pad) app::kGame.pad(port, p);''',
    '''    // Original local input delivered unchanged; one read-only snapshot
    // AFTER the upstream merges SDL, Android loose controller and TOUCH.
    // No second input::Poll(0), no gamepad callback duplication.
    const Pad beforeTouch=p;
    touch::Apply(port, p);
    if (port==0) {
        // Observe the actual merged report, including neutral release. No Poll
        // or guest callback here; only diagnostic counters are changed.
        {
            static std::mutex diagnosticLock;
            std::lock_guard diagnosticGuard(diagnosticLock);
            static unsigned transitions=0;
            static int previous=-1;
            const int a=p.analog[0]!=0;
            const int start=(p.buttons & (1u<<4))!=0;
            const int state=a | (start<<1);
            if (transitions<32 && state!=previous) {
                ++transitions;
                previous=state;
                LOGR("input_merged_original_pad_poll0 a=%d start=%d neutral=%d",
                     a,start,int(state==0));
            }
        }
        const bool addedTouch=beforeTouch.connected!=p.connected ||
            beforeTouch.buttons!=p.buttons ||
            beforeTouch.lx!=p.lx || beforeTouch.ly!=p.ly ||
            beforeTouch.rx!=p.rx || beforeTouch.ry!=p.ry ||
            beforeTouch.analog[0]!=p.analog[0] ||
            beforeTouch.analog[7]!=p.analog[7];
        blackcoop::LocalPadTap().Capture({
            p.connected,addedTouch,p.lx,p.ly,p.analog[0],p.analog[7],p.rx,p.ry},
            static_cast<uint64_t>(SDL_GetTicks()));
    }
    // The native Xbox port1..3 TLS bridge is source-staged HERE, after
    // original touch and before the only guest pad callback. CRITICAL:
    // real original HOST actor2-4 setup and its independent lifecycle are
    // not implemented yet. Never treat room membership as that proof.
    // Both engine-authenticated readiness gates remain deliberately FALSE.
    if (port>=1 && port<=3) {
        (void)blackcoop::OriginalHostPadPortBridge::Route(
            p,blackcoop::OriginalHostHumanInputs(),
            blackcoop::OriginalHostHumanInputs().Epoch(),
            port,false,false);
    }
    if (app::kGame.pad) app::kGame.pad(port, p);''',pad_file)
    pending[pad_file]=pad

    # Exact original world draw hook, now mod-owned geometry only. The legacy
    # NPC-slot replica renderer remains reference source, never called here.
    draw='src/game/hooks.cpp'
    visual=pending.get(draw,originals[draw].decode('utf-8').replace('\r\n','\n'))
    visual=observe_skip_video(visual.replace('\r\n','\n'),draw)
    visual += '''
// Original level grid drawing executes once; then mod-owned human markers.
#include "coop/room_original_frame_continuity_contract.hpp"
// No original NPC clone, model, animation, actor or AI calls in this path.
X86_EXTERN_FUNC(__imp__sub_000D1500);
X86_FUNC(sub_000D1500) {
    const uint32_t originalGrid=ctx.edi;
    blackcoop::OriginalLocalFrameGapTrace().GridBegin(SDL_GetTicks());
    __imp__sub_000D1500(ctx,base);
    blackcoop::OriginalLocalFrameGapTrace().GridReturned(SDL_GetTicks());
    // Fresh full-ticket JNI values, independently matched to the original
    // eye/loaded scene. No original actor or AI is created or updated here.
    auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
    blackcoop::ModHumanOriginalScene scene;
    blackcoop::ModHumanPresentation packet;
    const auto clock=[]() noexcept -> uint64_t { return static_cast<uint64_t>(SDL_GetTicks()); };
    if(blackcoop::ReadOriginalModHumanPresentation(env,activity,originalGrid,clock,scene,packet))
        blackcoop::DrawOriginalModHumans(scene,packet,originalGrid,clock, env, activity);
    if(env&&activity)env->DeleteLocalRef(activity);
    blackcoop::OriginalLocalFrameGapTrace().ModFinished(SDL_GetTicks());
}
'''
    visual=once(visual,'#include "game/layout.h"','#include "game/layout.h"\n#include "coop/room_mod_human_presentation_witness.hpp"\n#include <SDL3/SDL_system.h>\n#include <SDL3/SDL_timer.h>',draw)
    visual += '\n#include "coop/room_original_world_camera_witness.hpp"\n'
    visual += '''
// Exact original RW device camera begin callback: cdecl(0, RwCamera*, 0).
// Read-only capture of the SDK matrices it just produced. NO GPU draw.
X86_EXTERN_FUNC(__imp__sub_0002B830);
X86_FUNC(sub_0002B830) {
    const uint32_t sourceRwCamera = blackcoop::OriginalCameraSpan(ctx.esp,12)
        ? kernel::R32(ctx.esp+8u) : 0;
    __imp__sub_0002B830(ctx,base); // original executes exactly once
    blackcoop::ObserveOriginalWorldCameraAfterBegin(sourceRwCamera,ctx.eax);
}
'''
    pending[draw]=visual

    # Staging-only extension of the EXISTING original local-player X86 wrapper.
    # It samples R32(kWorld) only when the original character kind and identity
    # already match the original first-person player. No writes to guest RAM.
    cheat='src/game/cheats.cpp'
    game=pending.get(cheat,originals[cheat].decode('utf-8'))
    game=once(game,'#include "game/layout.h"',
              '#include "game/layout.h"\n#include "coop/room_world_tick.hpp"\n#include "coop/room_original_post_frame_witness.hpp"\n#include "coop/room_original_eye_witness.hpp"\n#include "coop/room_original_trusted_input_witness.hpp"\n#include "coop/room_original_host_player_storage_kernel.hpp"\n#include "coop/room_original_host_player_shadow_plan.hpp"',cheat)
    game=once(game,'X86_FUNC(sub_001E5FA0) {\n    uint32_t me = ctx.ecx;',
        '''X86_FUNC(sub_001E5FA0) {
    uint32_t me = ctx.ecx;
    const bool extraHuman = blackcoop::OriginalHumanUpdateDispatch::ActiveFor(me);''',cheat)
    game=once(game,'    __imp__sub_001E5FA0(ctx, base);',
        '''    // Candidate only: first original-player update in this world is
    // NOT proof that host-selected mission/stage loaded on both phones.
    if (!extraHuman && me && me == Player() && R32(me + kCharKind) == kPlayerKind) {
        blackcoop::ObserveLocalWorldTick(R32(kWorld));
        // Original BLACK eye vector known from pinned upstream hooks.cpp;
        // sample only, never a proxy actor or fabricated scene READY.
        blackcoop::ObserveOriginalPlayerEye(me);
        // Authenticated commands are polled at 40Hz on original game thread.
        // This does NOT dispatch commands to bots or create an actor.
        blackcoop::ObserveOriginalHostInputTick(me);
    }
    __imp__sub_001E5FA0(ctx, base);''',cheat)
    game=once(game,'    bo_probe::ObservePlayer(me,base);\n    if (me && me == Player() && R32(me + kCharKind) == kPlayerKind) {',
        '''    if (!extraHuman) bo_probe::ObservePlayer(me,base);
    if (!extraHuman && me && me == Player() && R32(me + kCharKind) == kPlayerKind) {''',cheat)
    # Use the existing pinned soldier receiver; never change Doom/Spare,
    # the original receiver or any damage policy. No new original call.
    game=once(game,'''X86_FUNC(sub_001E74B0) {
    Doomed doomed = Doom(ctx.ecx, R32(ctx.esp + 0x18));
    __imp__sub_001E74B0(ctx, base);
    Spare(doomed);
}''','''X86_FUNC(sub_001E74B0) {
    const auto observed = game::Opt().one_hit_kill ?
        blackcoop::OriginalNpcHitObservation{} :
        blackcoop::ObserveOriginalNpcHitBefore(ctx.ecx, ctx.esp);
    Doomed doomed = Doom(ctx.ecx, R32(ctx.esp + 0x18));
    __imp__sub_001E74B0(ctx, base);
    Spare(doomed);
    if (!game::Opt().one_hit_kill && !doomed.who)
        blackcoop::ObserveOriginalNpcHitAfter(observed);
}''',cheat)
    # Verified same original post-frame boundary as native PC dual-control
    # source. No extra actor setup or second world tick.
    config = originals['config/game.toml'].decode('utf-8').replace('\r\n', '\n')
    if re.search(r'(?im)^\s*at\s*=\s*0x0*1DEDC9\b', config) or 'CoopRouteOriginalSetupModel' in config:
        raise ValueError('Original player model selection hook already present')
    pending['config/game.toml'] = config.rstrip() + '''

# Before 001DEC70 saves the selected model holder in its local stack slot.
[[hook]]
at = 0x001DEDC9
call = "CoopRouteOriginalSetupModel"

# Observe the terminal stream publication, core stores, init and unload.
[[hook]]
at = 0x001EE752
call = "CoopStageTerminal"
[[hook]]
at = 0x0020BF48
call = "CoopStageInvalidate"
[[hook]]
at = 0x0020BF51
call = "CoopStageInvalidate"
[[hook]]
at = 0x001E7D1D
call = "CoopStageInvalidate"
[[hook]]
at = 0x001EBD87
call = "CoopStageInvalidate"
[[hook]]
at = 0x001EBFBF
call = "CoopStageInvalidate"
'''
    game += '''
void CoopRouteOriginalSetupModel(X86Context& ctx, uint8_t*) {
    blackcoop::OriginalSetupModelRoute::AtModelSelection(ctx);
}

namespace blackcoop {
void PublishTerminalStage() noexcept {
    const auto scope=ReadOriginalDispatchScope();
    const auto pair=g_originalStageFileOpen.ResourcePairForEpisode(scope.episode);
    const bool valid=scope.Exact()&&scope.world==OriginalTerminalRoot()&&pair.fresh;
    OriginalStageFrames().Publish(scope,pair.generation,valid,OriginalTerminalStamp());
    if(OriginalTerminalRoot()){
        SendSafeWorldCodeToAndroid(valid?2240:2241);
        if(!valid)SendSafeWorldCodeToAndroid(!scope.Exact()?2243:
            scope.world!=OriginalTerminalRoot()?2244:!pair.generation?2245:2246);
    }
    OriginalTerminalRoot()=0;
}
void ObserveStageDispatch(bool begin) noexcept {
    const auto scope=ReadOriginalDispatchScope();
    const auto pair=g_originalStageFileOpen.ResourcePairForEpisode(scope.episode);
    const auto ordinal=OriginalDispatchOrdinal();
    if(begin) OriginalStageFrames().Begin(scope,ordinal,pair.generation);
    else OriginalStageFrames().Complete(scope,ordinal,pair.generation);
}
}
void CoopStageInvalidate(X86Context&, uint8_t*) {
    blackcoop::RevokeOriginalStagePublication();
}
void CoopStageTerminal(X86Context& ctx, uint8_t*) {
    blackcoop::RevokeOriginalStagePublication();
    blackcoop::OriginalTerminalStamp()=blackcoop::OriginalStageTransitions().Snapshot();
    blackcoop::OriginalTerminalRoot()=ctx.ebp;
}

// ORIGINAL full world-frame update; the PC 2-player engine schedules
// its player2 after vanilla 1F1080, not inside a frontend/menu callback.
X86_EXTERN_FUNC(__imp__sub_001F1080);
X86_FUNC(sub_001F1080) {
    blackcoop::OriginalLocalFrameGapTrace().Enter(SDL_GetTicks());
    blackcoop::ObserveStageDispatch(true);
    __imp__sub_001F1080(ctx,base); // original gameplay MUST execute once
    blackcoop::OriginalLocalFrameGapTrace().Returned(SDL_GetTicks());
    blackcoop::ObserveStageDispatch(false);
    blackcoop::ObserveOriginalPostWorldFrame(ctx);
    blackcoop::OriginalLocalFrameGapTrace().Finished(SDL_GetTicks());
}

// Original unit unlink and link both take the unit at entry ESP+4.
// Only the pinned early teardown return sites can start a relink observation.
X86_EXTERN_FUNC(__imp__sub_001EB1F0);
X86_FUNC(sub_001EB1F0) {
    const blackcoop::OriginalUnitPublicationActivity::Mutation publication(blackcoop::OriginalUnitPublications());
    auto* lifecycle=blackcoop::OriginalUnitLifecycleOnFrameThread();
    const blackcoop::OriginalUnitMembershipMemory memory;
    const auto before=lifecycle?lifecycle->BeforeUnlink(memory,ctx.esp):
        blackcoop::OriginalUnitLifecycle::UnlinkSample{};
    __imp__sub_001EB1F0(ctx,base);
    if(lifecycle&&lifecycle->AfterUnlink(memory,before))
        blackcoop::SendSafeWorldCodeToAndroid(2132);
}

// Stream publication passes the unit in ECX and returns readiness in AL.
X86_EXTERN_FUNC(__imp__sub_001EB7F0);
X86_FUNC(sub_001EB7F0) {
    const blackcoop::OriginalUnitPublicationActivity::Mutation publication(blackcoop::OriginalUnitPublications());
    auto* lifecycle=blackcoop::OriginalUnitLifecycleOnFrameThread();
    const blackcoop::OriginalUnitMembershipMemory memory;
    const uint32_t unit=lifecycle?lifecycle->BeforePoll(memory,ctx.ecx):0;
    __imp__sub_001EB7F0(ctx,base);
    if(lifecycle)lifecycle->AfterPoll(memory,unit,ctx.eax);
}

X86_EXTERN_FUNC(__imp__sub_001EB440);
X86_FUNC(sub_001EB440) {
    const blackcoop::OriginalUnitPublicationActivity::Mutation publication(blackcoop::OriginalUnitPublications());
    auto* lifecycle=blackcoop::OriginalUnitLifecycleOnFrameThread();
    const blackcoop::OriginalUnitMembershipMemory memory;
    const uint32_t unit=lifecycle?lifecycle->BeforeLink(memory,ctx.esp):0;
    __imp__sub_001EB440(ctx,base);
    if(lifecycle)lifecycle->AfterLink(memory,unit);
}

// Natural original checkpoint callback (pinned PC black_checkpoint.inc).
// Sample only around the original, never invoke it to manufacture progress.
X86_EXTERN_FUNC(__imp__sub_001C8D20);
X86_FUNC(sub_001C8D20) {
    const auto before=blackcoop::ObserveOriginalCheckpointBefore();
    __imp__sub_001C8D20(ctx,base);
    blackcoop::ObserveOriginalCheckpointAfter(before);
}

// Observe only the two original impact/damage return sites.
X86_EXTERN_FUNC(__imp__sub_001E5070);
X86_FUNC(sub_001E5070) {
    const auto before=blackcoop::ObserveOriginalPropDamageBefore(ctx.eax,ctx.esp);
    __imp__sub_001E5070(ctx,base);
    blackcoop::ObserveOriginalPropDamageAfter(before);
}
'''
    pending[cheat]=game

    # The pinned source already wraps this genuine difficulty-menu launch
    # candidate. We observe invocation only; it can return without loading.
    # Stage/mission IDs remain unknown, so NEVER publish a story PREPARE/READY.
    difficulty='src/game/difficulty.cpp'
    # Git for Windows commonly checks out the pinned upstream CPP as CRLF.
    # The following stage-source anchor contains an LF before the function's
    # closing brace; normalize ONLY this disposable staged source FIRST.
    # Original upstream files remain untouched and output stays LF.
    launch=pending.get(difficulty,originals[difficulty].decode('utf-8')).replace('\r\n','\n')
    launch=once(launch,'#include "xdk/hle.h"',
                '#include "xdk/hle.h"\n#include "coop/room_world_tick.hpp"\n#include "coop/room_original_launch_difficulty_witness.hpp"\n#include "coop/room_original_scene_lifetime_trace.hpp"\n#include "coop/room_original_streaming_stage_witness.hpp"\n#include "coop/room_original_guest_prepared_story_witness.hpp"',difficulty)
    # Pinned upstream original FRONTEND frame wrapper. In PREPARE phase the
    # guest has no body, so original player-update hooks never run. Poll
    # only the verified TLS ticket on this actual original frontend tick.
    launch=once(launch,
        '    Unlock();\n    __imp__sub_00115030(ctx, base);\n    OfferBlackOps();',
        '    Unlock();\n    blackcoop::ObserveOriginalGuestPreparedStoryFrontend();\n    __imp__sub_00115030(ctx, base);\n    OfferBlackOps();',difficulty)
    launch=once(launch,'    __imp__sub_00124CF0(ctx, base);',
        '''    const blackcoop::OriginalObservedBoundaryScope observedLaunch(blackcoop::OriginalBoundaryKind::Launch);
    blackcoop::ObserveMissionLaunchCandidate(); // attempt, NOT loaded scene
    const uint32_t originalLaunchEpisode=blackcoop::ObserveOriginalLaunchDifficulty();
    __imp__sub_00124CF0(ctx, base); // ORIGINAL call unchanged
    blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode); // B AFTER, WORD''',difficulty)
    # Pinned c5 XBE CI44979193377 confirms two BYTE loads inside this
    # streaming function. Observe them only; preserve its native work.
    launch=once(launch,
        '    blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode); // B AFTER, WORD\n}',
        '''    blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode); // B AFTER, WORD
}

// First ORIGINAL streaming entry only: candidate LEVEL/STAGE BYTE read,
// NEVER guest auto-launch or actual scene-loaded signal.
X86_EXTERN_FUNC(__imp__sub_001EDC90);
X86_FUNC(sub_001EDC90) {
    blackcoop::OriginalTerminalRoot()=0;
    {
        const blackcoop::OriginalObservedBoundaryScope observedStream(blackcoop::OriginalBoundaryKind::Stream);
        blackcoop::ObserveOriginalStreamingStageEntry();
        __imp__sub_001EDC90(ctx, base); // unchanged original game function
    }
    blackcoop::PublishTerminalStage();
}

// Pinned PC source references this original unload-phase function. Count
// observed entries/returns, not complete teardown coverage or object lifetime.
// No new original invocation; original arguments/result remain untouched.
X86_EXTERN_FUNC(__imp__sub_001EBD60);
X86_FUNC(sub_001EBD60) {
    const blackcoop::OriginalObservedBoundaryScope observedUnload(blackcoop::OriginalBoundaryKind::Unload);
    blackcoop::OriginalLocalFrameGapTrace().LifecycleBoundary();
    const auto unloadBefore=blackcoop::ObserveOriginalUnloadBefore();
    __imp__sub_001EBD60(ctx, base);
    blackcoop::ObserveOriginalUnloadAfter(unloadBefore);
}''',difficulty)
    pending[difficulty]=launch

    # ORIGINAL frontend's source-verified per-frame cursor hook is at
    # pinned config/game.toml:0x124374, *after* menu cursor input and
    # *before* the Flash page script consumes the confirm event.
    # sub_00115030 is NOT guaranteed to be after cursor input; writing
    # its menu input too early can get overwritten on the same frame.
    # Use the already wired original game::ExitMenu callback rather than
    # inventing an ABI to the mission loader. The callback's EBP is the
    # actual UI manager; guard it against [0x2D199C] before any writes.
    exit_menu='src/game/exit_menu.cpp'
    menu=pending.get(exit_menu,originals[exit_menu].decode('utf-8')).replace('\r\n','\n')
    menu=once(menu,'#include "game/layout.h"',
        '#include "game/layout.h"\n#include "coop/room_original_first_stage_auto_menu_witness.hpp"',exit_menu)
    menu=once(menu,
        'void ExitMenu(X86Context& ctx, uint8_t*) {\n    X86Context saved = ctx;\n    Tick(ctx, ctx.ebp);',
        'void ExitMenu(X86Context& ctx, uint8_t*) {\n    X86Context saved = ctx;\n    blackcoop::ObserveOriginalFirstStageAutoMenu(ctx);\n    Tick(ctx, ctx.ebp);',exit_menu)
    # Stock post-progress title's Continue button; use the original
    # ExitMenu Tick's already resolved Flash root and exact focus.
    menu=once(menu,
        '    if (const TitleMenu* title = FindTitleMenu(page)) {\n        ReleaseTitleAudio();',
        '''    if (const TitleMenu* title = FindTitleMenu(page)) {
        if (title == &kTitleMenus[1]) {
            blackcoop::ObserveOriginalLaterMissionContinue(ctx,[&]() {
                if (R32(flash::kPlayerReady) != 1 || !R32(flash::kPlayer) ||
                    flash::Level(flash::kMenuLevel) != root) return false;
                X86Context saved = ctx;
                const uint32_t stock = Member(ctx, root, "continueButton");
                const uint32_t focus = Member(ctx, Member(ctx, root, "MyMenu"), "mFocusButton");
                ctx = saved;
                return stock && focus == stock &&
                       R32(flash::kPlayerReady) == 1 && R32(flash::kPlayer) &&
                       flash::Level(flash::kMenuLevel) == root;
            });
        }
        ReleaseTitleAudio();''',exit_menu)
    pending[exit_menu]=menu

    # Read-only observation of the ORIGINAL title's actual parsed Xbox
    # D3D8 vertex declaration. This is not model skinning proof or a GPU draw.
    # Six fixed-code categories, each emitted ONCE; never record shader bytes,
    # shader registers/constants, guest addresses or vertex payloads.
    d3d='src/d3d/d3d8.cpp'
    shader=pending.get(d3d,originals[d3d].decode('utf-8')).replace('\r\n','\n')
    backend_once='void EnsureBackend(uint32_t w, uint32_t h) {\n    if (g_backend) return;\n    g_backend = gpu::CreateBackend();\n    if (!g_backend->Init(w, h)) LOGE("d3d: renderer init failed");\n    if (kRenderThread) g_backend = gpu::CreateThreadedBackend(std::move(g_backend));\n}'
    if shader.count(backend_once)!=1 or 'g_backend.reset(' in shader:
        raise ValueError('Pinned process-lifetime backend changed; mod upload lifetime unproven')
    # Reserve mod-owned texture addresses before original rendering has
    # populated address-keyed targets. Failed Init stays on the original
    # logging/wrapping path; never lazily reserve after rendering starts.
    shader=once(shader,backend_once,'''void EnsureBackend(uint32_t w, uint32_t h) {
    if (g_backend) return;
    g_backend = gpu::CreateBackend();
    const bool initialized = g_backend->Init(w, h);
    if (!initialized) LOGE("d3d: renderer init failed");
    if (kRenderThread) g_backend = gpu::CreateThreadedBackend(std::move(g_backend));
    if (initialized && g_backend)
        blackcoop::OriginalModNameTextures().ReserveAtBackendInit(*g_backend);
}''',d3d)
    shader=once(shader,'        g_backend->Present(SurfaceOf(g_buffers[1]));',
        '''        blackcoop::OriginalLocalFrameGapTrace().PresentBegin(SDL_GetTicks());
        g_backend->Present(SurfaceOf(g_buffers[1]));
        blackcoop::OriginalLocalFrameGapTrace().PresentReturned(SDL_GetTicks());
        blackcoop::OriginalModNameTextures().ObserveSubmittedPresent(*g_backend);''',d3d)
    shader=once(shader,'#include "gpu/vertex.h"',
                '#include "gpu/vertex.h"\n#include "coop/gpu_decl_witness.hpp"\n#include "coop/room_mod_name_texture_lifetime.hpp"\n#include "coop/room_original_frame_continuity_contract.hpp"\n#include <SDL3/SDL_timer.h>',d3d)
    shader=once(shader,'    gpu::ParseDeclaration(*vs);',
                 '    gpu::ParseDeclaration(*vs);\n    blackcoop::ObserveOriginalGpuDecl(*vs); // fixed event categories only',d3d)
    # Original D3D8 draw is a stronger witness than shader *creation*:
    # require a real bound vertex buffer and 36-byte declared/active strides.
    # These calls do NOT inspect the MODEL resource or alter the backend draw.
    shader=once(shader,
        '    if (g_backend) g_backend->Draw(g_state, a[0], a[1], a[2], nullptr);',
        '''    if (g_backend && a[2] != 0)
        blackcoop::ObserveOriginalGpuDraw(g_state, false); // bounded draw witness
    if (g_backend) g_backend->Draw(g_state, a[0], a[1], a[2], nullptr);''',d3d)
    shader=once(shader,
        '    if (g_backend) g_backend->Draw(g_state, a[0], 0, a[1], indices);',
        '''    if (g_backend && a[1] != 0)
        blackcoop::ObserveOriginalGpuDraw(g_state, true); // bounded indexed witness
    if (g_backend) g_backend->Draw(g_state, a[0], 0, a[1], indices);''',d3d)
    shader += '\n' + (HERE/'room_network/room_mod_human_render_bridge.inc').read_text(encoding='utf-8')
    pending[d3d]=shader
    # Android builds the title's threaded backend, not the SDK counterpart.
    threaded='src/d3d/render_thread.cpp'
    replay=originals[threaded].decode('utf-8').replace('\r\n','\n')
    replay=once(replay,'#include "gpu/backend.h"',
                '#include "gpu/backend.h"\n#include "coop/room_original_frame_continuity_contract.hpp"\n#include <SDL3/SDL_timer.h>',threaded)
    replay=once(replay,'    std::atomic<uint64_t> done_{0};',
                '''    blackcoop::OriginalPresentReplay latestReplay_{}, previousReplay_{};
    std::atomic<uint64_t> done_{0};''',threaded)
    replay=once(replay,'            for (const Cmd& c : b->cmds) Execute(*b, c);',
                '''            blackcoop::OriginalPresentReplay sample{};
            if (!b->cmds.empty() && b->cmds.back().op == Op::Present) {
                sample.id = b->id;
                sample.begin = SDL_GetTicks();
            }
            for (const Cmd& c : b->cmds) {
                if (c.op == Op::Present) {
                    if (&c != &b->cmds.back()) sample.id = 0;
                    blackcoop::LocalVulkanMarks() = {};
                    sample.present = SDL_GetTicks();
                }
                Execute(*b, c);
            }
            if (sample.id) {
                sample.returned = SDL_GetTicks();
                sample.vk = blackcoop::LocalVulkanMarks();
            }''',threaded)
    replay=once(replay,'                done_.store(id);',
                '''                if (sample.id) {
                    previousReplay_ = latestReplay_;
                    latestReplay_ = sample;
                }
                done_.store(id);''',threaded)
    anchor='''        uint64_t id = Submit();
        g_perf_capture_ns += Ns(t);
        // the title records one frame while the one before it draws
        Wait(last_present_, WaitFor::Frame, nullptr);
        last_present_ = id;'''
    pending[threaded]=once(replay,anchor,'''        const auto submitStart = SDL_GetTicks();
        uint64_t id = Submit();
        const auto submitEnd = SDL_GetTicks();
        g_perf_capture_ns += Ns(t);
        // the title records one frame while the one before it draws
        const auto waitStart = SDL_GetTicks();
        Wait(last_present_, WaitFor::Frame, nullptr);
        const auto waitEnd = SDL_GetTicks();
        unsigned overlap = 0;
        unsigned vulkanOverlap = 0;
        if (waitEnd > waitStart && waitEnd - waitStart > 350u) {
            std::unique_lock lock(m_, std::try_to_lock);
            if (lock.owns_lock()) {
                const auto& prior = latestReplay_.id == last_present_ ? latestReplay_ : previousReplay_;
                overlap = prior.Overlap(last_present_, waitStart, waitEnd);
                vulkanOverlap = prior.VulkanOverlap(last_present_, waitStart, waitEnd);
            }
        }
        blackcoop::OriginalLocalFrameGapTrace().PresentQueue(
            submitStart, submitEnd, waitStart, waitEnd, last_present_ && last_present_ < id, overlap, vulkanOverlap);
        last_present_ = id;''',threaded)
    for name in pending:
        if name not in originals and (root / name).exists():
            raise ValueError('Refusing preexisting addition: ' + name)
        if name in originals and originals[name].decode('utf-8').replace('\r\n','\n') == pending[name]:
            raise ValueError('Staged patch did not change existing file: ' + name)
    # Do not publish any source/assets from the actual ISO. Stages are source-only.
    for name, content in pending.items():
        path = root / name
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_text(content,encoding='utf-8',newline='\n')
    return {name: hashlib.sha256((root / name).read_bytes()).hexdigest() for name in pending}


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root',type=pathlib.Path)
    args=parser.parse_args()
    print(json.dumps({'package':PACKAGE,'changed_files':prepare(args.root)},indent=2))
