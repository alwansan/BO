import os
import sys
import platform
import pathlib
import shutil
import subprocess
import tempfile
import unittest
from prepare_probe import BASE_FILES, GAME_FILES
from prepare_room_network import prepare, PACKAGE, INPUTS, SKIP_VIDEO

class RoomNetPrepareTests(unittest.TestCase):
    def test_private_iso_copy_requires_readable_local_header(self):
        from prepare_room_network import IMPORTER
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            java=(root/IMPORTER).read_text()
            self.assertNotIn('displayName(',java)
            self.assertIn('String name = "game.iso";',java)
            chunk = 'int bytes = copyChunk(src, dst, buf, dir, copied, expected);'
            self.assertLess(java.index('new Thread(() ->'), java.index('long size = size(uri);'))
            self.assertLess(java.index('long size = size(uri);'), java.index('openFileDescriptor(uri'))
            self.assertLess(java.index('long expected = size > 0 ? size : pfd.getStatSize();'),
                            java.index('!fitsPrivateCopy(dir.getUsableSpace(), expected)'))
            self.assertLess(java.index('!fitsPrivateCopy(dir.getUsableSpace(), expected)'),
                            java.index('new FileOutputStream(part)'))
            self.assertIn('show(bar, text, c, expected)', java)
            self.assertLess(java.index('out.getFD().sync()'),java.index('!completeCopy(part, copied, expected)'))
            self.assertLess(java.index('!completeCopy(part, copied, expected)'),java.index('!verifiedCopy(part)'))
            self.assertLess(java.index(chunk),
                            java.index('if (!cancelled && pfd.canDetectErrors()) pfd.checkError();'))
            self.assertLess(java.index('pfd.checkError();'),java.index('out.getFD().sync()'))
            self.assertLess(java.index('out.getFD().sync()'),java.index('!verifiedCopy(part)'))
            self.assertLess(java.index('!verifiedCopy(part)'),java.index('!iso.exists() && part.renameTo(iso)'))
            fixture=root/'CopyHeader.java'
            fixture.write_text('''import java.io.*;
import java.nio.*;
import java.nio.channels.*;
import java.util.Arrays;
class CopyHeader {
    static class Log {static void i(String tag,String msg) {}}
''' + java[java.index('    private static final String TAG'):java.index('    private final Activity')] +
                java[java.index('    private static Boolean isXboxImage'):java.index('    private long size')] + '''
    public static void main(String[] args) throws Exception {
        ByteBuffer buf = ByteBuffer.allocateDirect(64);
        ByteArrayOutputStream sink = new ByteArrayOutputStream();
        WritableByteChannel shortWriter = new WritableByteChannel() {
            public boolean isOpen() {return true;}
            public void close() {}
            public int write(ByteBuffer b) {sink.write(b.get()); return 1;}
        };
        ReadableByteChannel stream = Channels.newChannel(new ByteArrayInputStream(MAGIC));
        long reserve = 64L << 20;
        assert fitsPrivateCopy(reserve + MAGIC.length, MAGIC.length);
        assert !fitsPrivateCopy(reserve + MAGIC.length - 1, MAGIC.length);
        assert !fitsPrivateCopy(Long.MAX_VALUE, Long.MAX_VALUE);
        File full = new File(args[0]) {
            public long getUsableSpace() {return 64L << 20;}
        };
        for (long expected : new long[]{-1, 0, MAGIC.length-1}) {
            try {
                copyChunk(Channels.newChannel(new ByteArrayInputStream(MAGIC)),
                          shortWriter, buf, full, 0, expected);
                throw new AssertionError("oversize chunk written");
            } catch (IOException denied) {assert sink.size() == 0;}
        }
        assert copyChunk(stream, shortWriter, buf, full, 0, MAGIC.length) == MAGIC.length;
        assert Arrays.equals(sink.toByteArray(), MAGIC);
        assert copyChunk(stream, shortWriter, buf, full, MAGIC.length, -1) == -1;
        Pipe pipe = Pipe.open();
        try (Pipe.SourceChannel stalled = pipe.source(); Pipe.SinkChannel writer = pipe.sink()) {
            stalled.configureBlocking(false);
            try {
                copyChunk(stalled, shortWriter, buf, full, 0, -1);
                throw new AssertionError("zero read accepted as EOF");
            } catch (IOException expected) {assert "No read progress".equals(expected.getMessage());}
        }
        WritableByteChannel stalledWriter = new WritableByteChannel() {
            public boolean isOpen() {return true;}
            public void close() {}
            public int write(ByteBuffer b) {return 0;}
        };
        try {
            copyChunk(Channels.newChannel(new ByteArrayInputStream(MAGIC)), stalledWriter, buf, full, 0, MAGIC.length);
            throw new AssertionError("zero write accepted");
        } catch (IOException expected) {assert "No write progress".equals(expected.getMessage());}
        File part=new File(args[0]);
        assert !verifiedCopy(part);
        try (RandomAccessFile out=new RandomAccessFile(part,"rw")) {
            assert !verifiedCopy(part);
            out.seek(32*2048);
            out.write(new byte[MAGIC.length]);
            assert !verifiedCopy(part);
            out.seek(32*2048);
            out.write(MAGIC);
            assert verifiedCopy(part);
            long bytes = out.length();
            long expectedSize = bytes + 2048;
            assert !completeCopy(part, bytes, expectedSize);
            assert !completeCopy(part, bytes, bytes - 1);
            assert !completeCopy(part, expectedSize, expectedSize);
            assert completeCopy(part, bytes, -1);
            assert completeCopy(part, bytes, 0);
            assert completeCopy(part, bytes, bytes);
            assert completeCopy(part, bytes, out.getChannel().size());
            out.setLength(expectedSize);
            assert completeCopy(part, expectedSize, expectedSize);
            out.setLength(bytes);
            assert verifiedCopy(part) && !completeCopy(part, expectedSize, -1);
            out.seek(7);
            assert Boolean.TRUE.equals(isXboxImage(out.getChannel()));
            assert out.getFilePointer() == 7;
            out.setLength(out.length()-1);
            assert !verifiedCopy(part);
        }
    }
}''')
            subprocess.run(['javac','--release','8','-d',directory,str(fixture)],check=True)
            subprocess.run(['java','-ea','-cp',directory,'CopyHeader',str(root/'opaque.part')],check=True,timeout=15)

    def test_single_iso_result_on_cloned_profile(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            java=(root/'app/src/main/java/com/racas/black/BlackActivity.java').read_text()
            method=java[java.index('    private static Uri selectedIso('):java.index('    private boolean alternatePicker;')]
            self.assertIn('Uri uri = selectedIso(resultCode, data);',java)
            self.assertIn('ISO_DOCUMENT_PICKER_DENIED',java)
            self.assertLess(java.index('ISO_PRIVATE_STORAGE_UNAVAILABLE'),java.index('importer.copy(uri, dir'))
            self.assertIn('File dir = new File(own, "assets");',java)
            # Compile the staged selection method against minimal API doubles.
            fixture=root/'IsoResult.java'
            fixture.write_text('''package android.content;
class ClipData {
    final Uri[] items;
    ClipData(Uri... items) {this.items=items;}
    int getItemCount(){return items.length;}
    Uri getItemAt(int i){return items[i];}
}
class Uri {
    String scheme;
    String authority;
    Uri(String scheme){this(scheme,"provider");}
    Uri(String scheme,String authority){this.scheme=scheme;this.authority=authority;}
    String getAuthority(){return authority;}
    String getScheme(){return scheme;}
    Uri getUri(){return this;}
}
class Intent {
    Uri uri;
    ClipData clip;
    Intent(Uri uri,ClipData clip){this.uri=uri;this.clip=clip;}
    Uri getData(){return uri;}
    ClipData getClipData(){return clip;}
}
public class IsoResult {
    static final int RESULT_OK=-1;
''' + method + '''
    public static void main(String[] args){
        Uri a=new Uri("content"),b=new Uri("content");
        Intent clip=new Intent(null,new ClipData(a));
        assert selectedIso(-1,clip)==a;
        assert selectedIso(-1,new Intent(a,null))==a;
        assert selectedIso(-1,new Intent(a,new ClipData(a)))==a;
        assert selectedIso(0,clip)==null;
        assert selectedIso(-1,null)==null;
        assert selectedIso(-1,new Intent(null,new ClipData()))==null;
        assert selectedIso(-1,new Intent(null,new ClipData(a,b)))==null;
        assert selectedIso(-1,new Intent(a,new ClipData(b)))==null;
        assert selectedIso(-1,new Intent(new Uri("file"),null))==null;
        for(String authority:new String[]{null,"","  "}){
            Uri broken=new Uri("content",authority);
            assert selectedIso(-1,new Intent(broken,null))==null;
            assert selectedIso(-1,new Intent(null,new ClipData(broken)))==null;
        }
        Uri profile=new Uri("content","10@provider");
        assert selectedIso(-1,new Intent(null,new ClipData(profile)))==profile;
        assert selectedIso(-1,new Intent(a,new ClipData((Uri)null)))==null;
        assert selectedIso(-1,new Intent(a,null){
            ClipData getClipData(){throw new android.os.BadParcelableException("invalid");}
        })==null;
        assert selectedIso(-1,new Intent(a,null){
            Uri getData(){throw new SecurityException();}
        })==null;
    }
}''')
            bad=root/'BadParcelableException.java'
            bad.write_text('package android.os; public class BadParcelableException extends RuntimeException {'
                           'public BadParcelableException(String message){super(message);}}')
            subprocess.run(['javac','--release','8','-d',directory,str(fixture),str(bad)],check=True)
            subprocess.run(['java','-ea','-cp',directory,'android.content.IsoResult'],check=True)

    def test_original_first_stage_auto_menu_actual_witness(self):
        # Exercise the actual staged witness with the exact pinned layout.
        # Stub only the external runtime boundary; never run the game.
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            upstream=pathlib.Path(os.environ['BO_UPSTREAM_REFERENCE'])
            layout=root/'src/game/layout.h'
            shutil.copy2(upstream/'src/game/layout.h', layout)
            self.assertEqual(layout.read_bytes(), (upstream/'src/game/layout.h').read_bytes())
            # Same resource contract installed by prepare_stage_resource_watch.
            resource_header=root/'src/kernel/coop_stage_resource_contract.hpp'
            resource_header.parent.mkdir(parents=True, exist_ok=True)
            resource_source=pathlib.Path(__file__).resolve().parent/'stage_resources/level_file_open_contract.hpp'
            shutil.copy2(resource_source, resource_header)
            self.assertEqual(resource_header.read_bytes(), resource_source.read_bytes())
            stubs=root/'synthetic-runtime'
            # The fixture C++ TU declares the narrow runtime shim before
            # including the real headers. Do not copy/mock the layout itself.
            for name in ('jni.h', 'SDL3/SDL.h', 'SDL3/SDL_system.h',
                         'kernel/kernel.h', 'kernel/memory.h', 'xdk/hle.h',
                         'core/log.h'):
                header=stubs/name
                header.parent.mkdir(parents=True, exist_ok=True)
                header.write_text('#pragma once\n')
            source=pathlib.Path(__file__).resolve().parent/'room_network/test_original_first_stage_auto_menu_witness.cpp'
            binary=root/'test-first-stage-menu-witness'
            compiled=subprocess.run([
                'g++', '-std=c++20', '-O1', '-g', '-Wall', '-Wextra',
                '-Werror', '-pedantic', '-pthread',
                # MinGW lacks the sanitizer runtimes. The prerequisite Ubuntu
                # job runs this same witness with both sanitizers enabled.
                *([] if os.name == 'nt' else ['-fsanitize=address,undefined']),
                '-fno-omit-frame-pointer', '-I', str(stubs), '-I', str(root/'src'),
                str(source), '-o', str(binary)
            ], capture_output=True, text=True, timeout=60)
            self.assertEqual(compiled.returncode, 0, compiled.stdout+compiled.stderr)
            mobile = hasattr(sys, 'getandroidapilevel') or 'PRoot-Distro' in platform.release()
            env=dict(os.environ, ASAN_OPTIONS=f'detect_leaks={int(not mobile)}:halt_on_error=1',
                     UBSAN_OPTIONS='halt_on_error=1')
            # Separate processes intentionally have independent static menu gates.
            for role, marker in (
                    ('host', 'ORIGINAL_FIRST_STAGE_MENU_WITNESS_PASS role=host'),
                    ('guest', 'ORIGINAL_FIRST_STAGE_MENU_WITNESS_PASS role=guest'),
                    ('later-menu', 'ORIGINAL_LATER_MISSION_CONTINUE_MENU_PASS'),
                    ('launch-stream', 'ORIGINAL_LAUNCH_STREAM_WITNESS_PASS'),
                    ('unload', 'ORIGINAL_UNLOAD_JNI_WITNESS_PASS'),
                    ('input-bridge-failure', 'ORIGINAL_HUMAN_BRIDGE_ACQUIRE_REVOCATION_PASS'),
                    ('eye-value-bridge-failure', 'ORIGINAL_EYE_VALUE_BRIDGE_REVOCATION_PASS'),
                    ('other-human-read-clock', 'ORIGINAL_OTHER_HUMANS_FINAL_READ_CLOCK_PASS'),
                    ('canonical-ingress-native-scope', 'ORIGINAL_GUEST_CANONICAL_INGRESS_NATIVE_SCOPE_PASS')):
                result=subprocess.run([str(binary), role], env=env,
                                      capture_output=True, text=True, timeout=15)
                self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
                self.assertIn(marker, result.stdout)
                if role in ('host','guest'):
                    self.assertIn('ORIGINAL_FIRST_STAGE_TITLE_INPUT_PRIORITY_PASS role='+role,result.stdout)
                if role == 'input-bridge-failure':
                    self.assertIn('ORIGINAL_GUEST_HUMAN_BRIDGE_WATERMARK_PASS',result.stdout)
                if role == 'eye-value-bridge-failure':
                    self.assertIn('ORIGINAL_GUEST_NPC_BRIDGE_WATERMARK_PASS',result.stdout)
                if role == 'launch-stream':
                    self.assertIn('ORIGINAL_LAUNCH_ATTEMPT_RETIRES_GUEST_MATCH_PASS',
                                  result.stdout)
                    self.assertIn('ORIGINAL_NEXT_STAGE_PRELAUNCH_PREPARE_PASS',result.stdout)
                    self.assertIn('ORIGINAL_STREAMING_ENTRY_EXACT_PREPARE_REFRESH_PASS',result.stdout)
                    self.assertIn('ORIGINAL_FIRST_STREAM_SOURCE_SPAN_PASS',result.stdout)
                    self.assertIn('ORIGINAL_FIRST_STREAM_FINAL_SOURCE_PASS',result.stdout)
                    self.assertIn('ORIGINAL_GUEST_PREPARE_FINAL_READ_CLOCK_PASS',result.stdout)
                if role == 'later-menu':
                    self.assertIn('ORIGINAL_LATER_MISSION_FINAL_FOCUS_PASS',result.stdout)
                    self.assertIn('ORIGINAL_LATER_MISSION_FINAL_STOCK_PERMISSION_PASS',result.stdout)
                if role == 'unload':
                    self.assertIn('ORIGINAL_GUEST_UNLOAD_NATIVE_SCOPE_PASS',result.stdout)
                print(result.stdout, end='', flush=True)

    def test_original_skip_video_crlf_diagnostic_contract(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            path=root/'src/game/hooks.cpp'
            self.assertIn(SKIP_VIDEO,path.read_text())
            path.write_bytes(path.read_bytes().replace(b'\r\n',b'\n').replace(b'\n',b'\r\n'))
            prepare(root)
            text=path.read_text()
            body=text.split('void SkipVideo(X86Context&, uint8_t*) {',1)[1].split('\n}',1)[0]
            self.assertEqual(body.count('SkipPressed()'),1)
            self.assertNotIn('input::Poll',body)
            pre='    ObserveOriginalSkipVideo(0, pressed, game::Opt().skip_intros, background, state, false, timing, film, movie);\n'
            post='    ObserveOriginalSkipVideo(1, pressed, game::Opt().skip_intros, background, state, intro);\n'
            self.assertLess(body.index(pre),body.index('if (background ||'))
            self.assertLess(body.index('bool intro ='),body.index(post))
            self.assertLess(body.index(post),body.index('if (pressed ||'))
            stock=body.replace(pre,'').replace(post,'').replace('    unsigned timing = 0;\n','')
            self.assertEqual(body.count('R32(player)'),1)
            stock=stock.replace('    const uint32_t movie = R32(player);\n    if (movie &&',
                                '    if (uint32_t movie = R32(player); movie &&')
            for local,source,target in (('length','kGameFrameTime','kMovieFrameLength'),
                                        ('step','game_object + kGameClockStep','kMovieClockStep')):
                stock=stock.replace(f'        const float {local} = G<float>({source});\n'
                                    f'        G<float>(movie + {target}) = {local};',
                                    f'        G<float>(movie + {target}) = G<float>({source});')
            stock=stock.replace('        timing = 1u + unsigned(length > 0.f && length <= 1.f)\n'
                                '                    + 2u * unsigned(step > 0.f && step <= 1.f);\n','')
            self.assertEqual('void SkipVideo(X86Context&, uint8_t*) {'+stock+'\n}',SKIP_VIDEO)
            helper=text.split('static void ObserveOriginalSkipVideo(',1)[1].split('\n}',1)[0]
            self.assertEqual(text.count('roomVblankPulses.fetch_add('), 1)
            self.assertIn('W32(kDevice + XDK_CDevice_VBlankCount, count);\n        roomVblankPulses.fetch_add(', text)
            self.assertIn('const unsigned activity = events & 15u;',helper)
            self.assertIn('HAS_BinkDoFrame | (HAS_BinkNextFrame << 1)',helper)
            self.assertIn('if (samples && source != lastSource) sourceChanges |= 1u;',helper)
            self.assertIn('if (!source) sourceChanges |= 2u;',helper)
            self.assertEqual(text.count('R32(kDevice + XDK_CDevice_VBlankCount)'),1)
            self.assertEqual(text.count('CallGuest(ctx, callback, {info});'),1)
            self.assertIn('roomBlankEvents.fetch_or(4u, std::memory_order_relaxed);\n'
                          '            CallGuest(ctx, callback, {info});\n'
                          '            roomBlankEvents.fetch_or(8u, std::memory_order_relaxed);',text)
            self.assertIn('count == previousCount + 1u ? 1u : 2u',text)
            self.assertEqual(helper.count('roomBlankEvents.exchange(0u, std::memory_order_relaxed)'),1)
            self.assertEqual(helper.count('roomFilmDraw.exchange(0u, std::memory_order_relaxed)'),1)
            hud=(root/'src/game/hud.cpp').read_text()
            self.assertEqual(hud.count('roomFilmDraw.fetch_or('),3)
            self.assertEqual(hud.count('g_film = CurrentFilm();'),1)
            self.assertEqual(hud.count('__imp__sub_001217C0(ctx, base);'),1)
            self.assertIn('if (quads && g_film == Film::Shown) roomFilmDraw.fetch_or(4u,',hud)
            self.assertIn('BO_FILM_SAMPLE_C%u_V%u_F%u_T%u_M%u_B%u_A%u_S%u_D%u_I%u_H%u_J%u_K%u_L%u", '
                          'phase, pace, focus, calls, timing, activity, mixer, streams, changes, callsInFlight, bindings, sourceChanges, blanks, draws);\n'
                          '            changes = 0;\n            sourceChanges = 0;',helper)
            self.assertIn('if (samples && index != lastIndex) changes |= 1u;',helper)
            self.assertIn('if (background || state != kFilmPlaying) changes |= 2u;',helper)
            self.assertIn('if (pressed) changes |= 4u;',helper)
            self.assertEqual(helper.count('roomStreamActivity.exchange(0u, std::memory_order_relaxed)'),1)
            for unit, bits in [('streams',(1,4,8)),('mixer',(2,))]:
                staged=(root/f'src/sound/{unit}.cpp').read_text()
                self.assertEqual(staged.count('roomStreamActivity.fetch_or('),len(bits))
                for bit in bits:
                    self.assertIn(f'roomStreamActivity.fetch_or({bit}u, std::memory_order_relaxed);',staged)
            self.assertEqual(helper.count('roomMixerActivity.exchange(0u, std::memory_order_relaxed)'),1)
            audio=(root/'native/audio.cpp').read_text()
            self.assertEqual(audio.count('SDL_PutAudioStreamData('),1)
            self.assertEqual(audio.count('p.render('),1)
            self.assertIn('p.render(p.mix.data(), kBlock);\n        roomMixerActivity.fetch_or(1u,',audio)
            self.assertIn('roomMixerActivity.fetch_or(queued ? 2u : 4u,',audio)
            self.assertEqual(text.count('roomBinkActivity.exchange(0u, std::memory_order_relaxed)'),1)
            self.assertIn('transitions >= 32',helper)
            self.assertIn('previous[2]',helper)
            self.assertIn('std::lock_guard<std::mutex> lock(mutex);',helper)
            self.assertIn('LOGR("original_skip_video stage=%u pressed=%u skipoption=%u background=%u state=%u intro=%u"',helper)
            self.assertNotIn('LOGI',helper)
            for forbidden in ('film,','name','path','flags','player','R32','G<'):
                self.assertNotIn(forbidden,helper)

    def test_original_skip_video_anchor_drift_is_atomic(self):
        for old in ('W32(kDevice + XDK_CDevice_VBlankCount, count);', 'bool pressed = SkipPressed();',
                    'if (background || state < 2 || state > kFilmPlaying) return;',
                    'bool intro = name.rfind("LO_", 0) == 0 || name.rfind("02_", 0) == 0;',
                    'G<uint8_t>(player + kFilmStop) = 1;'):
            with self.subTest(anchor=old), tempfile.TemporaryDirectory() as directory:
                root=pathlib.Path(directory)
                self.source(root)
                path=root/'src/game/hooks.cpp'
                path.write_text(path.read_text().replace(old,old+' /* drift */'))
                before={p.relative_to(root):p.read_bytes() for p in root.rglob('*') if p.is_file()}
                with self.assertRaises(ValueError):
                    prepare(root)
                after={p.relative_to(root):p.read_bytes() for p in root.rglob('*') if p.is_file()}
                self.assertEqual(before,after)

    def test_input_ingress_crlf_placement_and_original_calls(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            names=('app/src/main/java/com/racas/black/BlackActivity.java','native/input.cpp')
            for name in names:
                p=root/name
                p.write_bytes(p.read_bytes().replace(b'\r\n',b'\n').replace(b'\n',b'\r\n'))
            prepare(root)
            java=(root/names[0]).read_text()
            dispatch=java[java.index('public boolean dispatchKeyEvent'):java.index('private static int blackKeyIngressCount')]
            self.assertEqual(dispatch.count('loose(e,'),1)
            self.assertEqual(dispatch.count('nativeLooseKey('),1)
            self.assertEqual(dispatch.count('super.dispatchKeyEvent(e)'),1)
            self.assertIn('if (e.getRepeatCount() == 0) nativeLooseKey(e.getKeyCode(), e.getAction() == KeyEvent.ACTION_DOWN);',dispatch)
            self.assertLess(dispatch.index('observeBlackKeyIngress'),dispatch.index('if (looseGatePassed)'))
            self.assertIn('blackKeyIngressCount >= 16',java)
            self.assertIn('code != 96 && code != 108 && code != 66',java)
            pad=(root/names[1]).read_text()
            self.assertEqual(pad.count('touch::Apply(port, p);'),1)
            self.assertEqual(pad.count('if (app::kGame.pad) app::kGame.pad(port, p);'),1)
            self.assertLess(pad.index('touch::Apply(port, p);'),pad.index('input_merged_original_pad_poll0'))
            self.assertLess(pad.index('input_merged_original_pad_poll0'),pad.index('if (app::kGame.pad)'))
            self.assertLess(pad.index('input_native_loose'),pad.index('    int bit, analog;'))
            self.assertIn('LOGR("input_native_loose category=',pad)
            self.assertIn('LOGR("input_merged_original_pad_poll0 a=',pad)
            self.assertNotIn('LOGI("input_native_loose',pad)
            self.assertNotIn('LOGI("input_merged_original_pad_poll0',pad)
            self.assertIn('transitions<32 && state!=previous',pad)
            self.assertIn('const int a=p.analog[0]!=0;',pad)
            self.assertIn('const int start=(p.buttons & (1u<<4))!=0;',pad)

    def test_body_query_follows_frame_lifetime(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            path=root/'native/vulkan.cpp'
            path.write_bytes(path.read_bytes().replace(b'\r\n',b'\n').replace(b'\n',b'\r\n'))
            prepare(root)
            text=path.read_text()
            def ordered(method, *steps):
                body=text.split('void VulkanBackend::'+method+'(',1)[1].split('\n}',1)[0]
                indexes=[body.index(step) for step in steps]
                self.assertEqual(indexes,sorted(indexes))
                self.assertNotIn('VK_QUERY_RESULT_WAIT_BIT',body)
            ordered('Begin','vkBeginCommandBuffer','vkCreateQueryPool','vkCmdResetQueryPool')
            ordered('Draw','0x424f4831u','bodyDraws_ < 2880u','BeginRender(',
                    'vkCmdBeginQuery','vkCmdDraw(','vkCmdEndQuery','frame.bodyMeasured = true')
            ordered('ResetFrame','WaitValue(f.value)','vkGetQueryPoolResults',
                    'BO_BODY_GPU_ZERO','vkDestroyQueryPool','f.bodyMeasured = false')
            ordered('ResetFrame','WaitValue(f.value)','FinishPreview(sample)')
            ordered('Begin','info.queryCount = 4','vkCmdResetQueryPool(Cb(), pool, 0, 4)')
            ordered('ClearTarget','vkCmdClearAttachments','t.depth && (flags & kClearZ)',
                    't.depthDrawFrame = 0','t.depthProbeId == previewDepthId_', 'previewDepthCleared_ = true')
            ordered('Draw','k.zen && k.zwrite && !roomBody','depthDrawFrame = previewFrame_',
                    'depthProbeId == previewDepthId_ && !previewDepthCleared_', 'vkCmdDrawIndexed',
                    'measure && separate && previewDepthCount_ < 12u','BO_PREVIEW_PRIOR_')
            ordered('Present','BO_PREVIEW_LATER_', 'previewDepthCleared_ ? "CLEAR"',
                    'previewDepthLater_ ? "DRAW"', 'previewDepthId_ = 0','++previewFrame_', 'Submit(false, shown)')
            ordered('Draw','k.zwrite','frame.bodyMeasured = true','measure && separate && previewDepthCount_ < 12u','!k.sten',
                    'probe.wmask = 0','EnsurePipeline(probe','probe.zfunc = 0x204u',
                    'if (farPipe && inverse)','vkCmdSetViewport(Cb(), 0, 1, &farView)',
                    'vkCmdBeginQuery(Cb(), frame.bodyQuery, 1, 0)',
                    'vkCmdEndQuery(Cb(), frame.bodyQuery, 1)','GRAPHICS, inverse)',
                    'vkCmdEndQuery(Cb(), frame.bodyQuery, 2)','vkCmdBeginQuery(Cb(), frame.bodyQuery, 3, 0)',
                    'vkCmdEndQuery(Cb(), frame.bodyQuery, 3)','frame.farMeasured = true',
                    'CopyPreview(previewLayer_, 0)')
            ordered('ResetFrame','WaitValue(f.value)','if (f.farMeasured)',
                    'farResult != VK_SUCCESS','BO_PREVIEW_DEPTH_NO_BASE',
                    'BO_PREVIEW_ZERO_%s', 'controls[2] ? "INVERSE_HIT" : "BOTH_EMPTY"',
                    'BO_PREVIEW_DEPTH_FAR_BLOCKED',
                    'vkDestroyQueryPool','f.farMeasured = false')
            ordered('Draw','ro.kernel.qemu','vkCmdEndQuery','if (separate && offlineBody && !previewPending_',
                    'previewCount_ < 12u','CopyPreview(previewLayer_, 0)')
            ordered('Draw','offlineBody','pairedBody','if (offlineBody || pairedBody)','ro.kernel.qemu','!draw_ds_ || !k.zen', 'k.zwrite',
                    'StartPreviewLayer','BeginRender(&previewLayer_.img, &draw_ds_->img)', 'vkCmdDraw(')
            ordered('DrawFrame','t->previewLayerId == previewActive_', 'psPreview',
                    'Transition(previewLayer_.img', 'BindSet(set, cbuf.off',
                    'BindSet(previewSet, cbuf.off', 'BO_PREVIEW_LAYER_COMPOSED', 'RenderUi()')
            ordered('Present','UploadTarget','AcquireImage','CopyPreview(*t, 1)',
                    'previewPending_ = 0','DrawFrame(t, index)','ReportPairPresent(shown)',
                    'FinishPreviewLayer(shown)','Submit(false, shown)')
            probe=text.split('void CopyPreview(',1)[1].split('struct Alloc {',1)[0]
            self.assertNotIn('Submit(',probe)
            self.assertIn('Transition(im, layout);',probe)
            self.assertIn('Destroy(sample.buffer);',probe)

    def test_prior_present_overlap_from_staged_worker(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            text=(root/'src/d3d/render_thread.cpp').read_text()
            worker=text[text.index('blackcoop::OriginalPresentReplay sample{};'):text.index('uint64_t id = b->id;')]
            publish=text[text.index('if (sample.id) {',text.index('uint64_t id = b->id;')):text.index('done_.store(id);')]
            read=text[text.index('unsigned overlap = 0;'):text.index('blackcoop::OriginalLocalFrameGapTrace().PresentQueue(')]
            path=root/'replay.cpp'
            path.write_text('''#include "src/coop/room_original_frame_continuity_contract.hpp"
#include <cassert>
#include <mutex>
#include <vector>
enum class Op { Draw, Present };
struct Cmd { Op op; };
struct Batch { uint64_t id; std::vector<Cmd> cmds; };
struct Backend {
    blackcoop::OriginalPresentReplay latestReplay_{}, previousReplay_{};
    std::mutex m_;
    unsigned calls=0;
    uint64_t clock=100;
    uint64_t SDL_GetTicks() const { return clock; }
    void Execute(const Batch& batch,const Cmd& c){
        ++calls;
        if(c.op==Op::Present && batch.id==1){
            for(unsigned i=0;i<6;++i)
                blackcoop::LocalVulkanMarks().Mark(i,clock+(i<4?0:500));
        }
        clock+=c.op==Op::Draw?400:500;
    }
    void run(Batch batch){
        auto* b=&batch;
        '''+worker+'''
        std::lock_guard lock(m_);
        '''+publish+'''
    }
    unsigned read(uint64_t last_present_,uint64_t waitStart,uint64_t waitEnd){
        '''+read+'''
        assert(vulkanOverlap==((overlap&4u)&&last_present_==1?16u:0u));
        return overlap;
    }
};
int main(){
    Backend b;
    const Cmd draw{Op::Draw}, present{Op::Present};
    b.run({1,{draw,present}});
    assert(b.read(1,100,1000)==6 && b.read(1,500,1000)==4);
    b.run({2,{}});
    b.run({3,{draw}});
    b.run({4,{present}});
    assert(b.read(1,500,1900)==12 && b.read(3,500,1900)==0);
    assert(b.read(4,500,1900)==5);
    b.run({5,{present,draw}});
    b.run({6,{present,present}});
    assert(!b.read(5,100,4000) && !b.read(6,100,4000));
    b.run({7,{present}});
    assert(!b.read(1,100,4500) && b.calls==9);
}''')
            binary=root/('replay.exe' if os.name=='nt' else 'replay')
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror',
                            str(path),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    def test_paired_layer_retains_storage_only(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            text=(root/'native/vulkan.cpp').read_text()
            layer=text[text.index('Target previewLayer_'):text.index('struct Alloc {',text.index('bool StartPreviewLayer'))]
            start=text[text.index('bool StartPreviewLayer'):text.index('struct Alloc {',text.index('bool StartPreviewLayer'))]
            anchors=['im.w != source.w','Retire(im)','const bool reused','CreateImage(',
                     'Transition(im, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)','vkCmdClearColorImage(',
                     'BO_PREVIEW_CACHE_REUSED','source.previewLayerId = previewActive_ = ++previewSequence_']
            positions=[start.index(a) for a in anchors]
            self.assertEqual(positions,sorted(positions))
            path=root/'layer.cpp'
            path.write_text('''#include <cassert>
#include <chrono>
#include <cstdint>
#include <string_view>
enum { kBgra=1, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT=1, VK_IMAGE_USAGE_SAMPLED_BIT=2,
       VK_IMAGE_USAGE_TRANSFER_DST_BIT=4, VK_IMAGE_USAGE_TRANSFER_SRC_BIT=8,
       VK_IMAGE_VIEW_TYPE_2D=10, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL=11, VK_IMAGE_ASPECT_COLOR_BIT=12 };
struct VkClearColorValue { unsigned rgba[4]; };
struct VkImageSubresourceRange { unsigned aspect,level,levels,base,layers; };
struct Backend {
    struct Image {
        unsigned image=0,w=0,h=0,fmt=kBgra;
        bool view=false,attach=false;
        explicit operator bool() const { return image!=0; }
    };
    struct Target { Image img{}; unsigned w=640,h=360; uint64_t previewLayerId=0; };
    unsigned created=0,retired=0,clears=0,reports=0,phase=0;
    bool dirty=false,fail=false;
    void Retire(Image& im) { assert(im); im={}; ++retired; }
    bool CreateImage(Image& im,int,unsigned w,unsigned h,int,int,int,int,int) {
        assert(!im);
        if(fail) return false;
        im={++created,w,h,kBgra,true,true};
        return true;
    }
    void EndRender(){ assert(!phase); phase=1; }
    void Transition(Image& im,int layout) {
        assert(phase==1 && im && layout==VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        phase=2;
    }
    int Cb(){ return 1; }
    void vkCmdClearColorImage(int,unsigned id,int layout,const VkClearColorValue* color,
                              unsigned n,const VkImageSubresourceRange* range) {
        assert(phase==2 && !previewActive_ && id==previewLayer_.img.image);
        assert(layout==VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && n==1);
        assert(range->aspect==VK_IMAGE_ASPECT_COLOR_BIT && !range->level && !range->base);
        assert(range->layers==1 && range->levels==1);
        for(auto channel:color->rgba) assert(!channel);
        phase=0; dirty=false; ++clears;
    }
    void LOGR(std::string_view message,...) {
        if(message=="BO_PREVIEW_CACHE_REUSED"){assert(!dirty); ++reports;}
    }
''' + layer + '''
};
int main() {
    Backend b;
    Backend::Target target;
    b.pairTracking_=true;
    for(int cycle=0;cycle<100;++cycle){
        auto old=target.previewLayerId;
        assert(b.StartPreviewLayer(target));
        assert(!b.dirty && target.previewLayerId>old && b.previewActive_==target.previewLayerId);
        b.dirty=true;
        b.FinishPreviewLayer(true);
        assert(!b.previewActive_ && !b.previewIdle_);
        for(unsigned gap=1;gap<=4;++gap){
            b.FinishPreviewLayer(true);
            assert(!b.previewActive_ && b.previewIdle_==gap && !b.retired);
        }
    }
    assert(b.created==1 && b.clears==100 && b.reports==1);
    b.FinishPreviewLayer(true);
    assert(b.retired==1 && !b.previewLayer_.img && !b.previewIdle_);
    b.FinishPreviewLayer(true);
    assert(b.retired==1 && !b.previewLayer_.img);
    for(int paired=0;paired<2;++paired){
        Backend other;
        other.pairTracking_=paired;
        assert(other.StartPreviewLayer(target));
        other.FinishPreviewLayer(true);
        other.FinishPreviewLayer(!paired);
        assert(other.retired==1 && !other.previewActive_);
    }
    assert(b.StartPreviewLayer(target));
    b.FinishPreviewLayer(true);
    b.FinishPreviewLayer(true);
    ++target.w;
    assert(b.StartPreviewLayer(target) && b.created==3 && b.retired==2);
    target.h=0;
    assert(!b.StartPreviewLayer(target) && !b.previewActive_);
    target.h=360;
    b.previewLayer_.img.attach=false;
    assert(!b.StartPreviewLayer(target) && !b.previewActive_ && b.retired==3);
    b.fail=true;
    assert(!b.StartPreviewLayer(target) && !b.previewActive_ && b.clears==102);
    b.pairReports_=360;
    b.pairComposed_=b.pairRequested_=true;
    b.ReportPairPresent(true);
    assert(!b.pairComposed_ && !b.pairRequested_ && !b.pairMask_);
}''')
            binary=root/('layer.exe' if os.name=='nt' else 'layer')
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror',
                            str(path),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    def test_paired_timeline_reset_waits_for_exact_slot(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            text=(root/'native/vulkan.cpp').read_text()
            self.assertIn('void ResetFrame(Frame& f, bool pairedPresent = false);',text)
            self.assertEqual(text.count('ResetFrame(next, pairTracking_);'),1)
            self.assertEqual(text.count('ResetFrame(f);'),1)
            body=text.split('void VulkanBackend::ResetFrame(Frame& f, bool pairedPresent) {',1)[1]
            body=body.split('blackcoop::LocalVulkanMarks().ResetMark(0,',1)[0]
            path=root/'slot.cpp'
            path.write_text('''
#include <cassert>
#include <cstdint>
constexpr int VK_SUCCESS=0,VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO_KHR=3;
struct VkSemaphoreWaitInfoKHR {
 int type, semaphoreCount=0;
 const int* pSemaphores=nullptr;
 const uint64_t* pValues=nullptr;
};
unsigned marks=0;
struct Marks {
 void WaitMark(int kind,bool end,int){assert(kind==2&&end==(marks==1));++marks;}
};
namespace blackcoop { Marks LocalVulkanMarks(){return {};} }
int SDL_GetTicks(){return 0;}
struct Frame {uint64_t value;};
int main(){
 for(unsigned mask=0;mask<16;++mask){
  const bool pairedPresent=mask&1,timeline_ok_=mask&2,fail=mask&8;
  const uint64_t expected=mask&4?0x1000000A5ULL:0;
  Frame f{expected};
  int dev_=1,timeline_=2;
  unsigned direct=0,stock=0;
  marks=0;
  auto wait_semaphores_=[&](int dev,const VkSemaphoreWaitInfoKHR* wi,uint64_t timeout){
   assert(dev==dev_&&wi->type==3&&wi->semaphoreCount==1&&timeout==UINT64_MAX);
   assert(wi->pSemaphores==&timeline_&&*wi->pValues==expected&&marks==1);
   ++direct;return fail?-1:VK_SUCCESS;
  };
  auto WaitValue=[&](uint64_t v){assert(v==expected&&marks==2*direct);++stock;};
''' + body + '''
  const bool eligible=pairedPresent&&timeline_ok_&&expected;
  assert(direct==unsigned(eligible)&&stock==unsigned(!eligible||fail));
  assert(f.value==expected&&marks==2*direct);
 }
}
''')
            binary=root/('slot.exe' if os.name=='nt' else 'slot')
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror',
                            str(path),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    def test_touch_look_budget_and_original_sampling(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            path=root/'native/touch.cpp'
            path.write_bytes(path.read_bytes().replace(b'\r\n',b'\n').replace(b'\n',b'\r\n'))
            prepare(root)
            text=path.read_text()
            self.assertIn('f.role = Role::Look;\n        ObserveRoomTouchLook(0);',text)
            body=text.split('bool TakeMouse(float& dx, float& dy) {',1)[1].split('\n}',1)[0]
            for item in ('g_touch_dx.exchange(0)','g_touch_dy.exchange(0)','Active()',
                         'g_take_ms.exchange(now) >= kPlayMs','o.touch_sensitivity;'):
                self.assertEqual(body.count(item),2 if item=='o.touch_sensitivity;' else 1)
            self.assertLess(body.index('if (stale)'),body.index('if (!Active())'))
            self.assertLess(body.index('ObserveRoomTouchLook(2)'),body.index('ObserveRoomTouchLook(3)'))
            self.assertIn('LOGR("BO_TOUCH_LOOK_C%u",kind)',text)
            self.assertIn('count.fetch_add(1u,std::memory_order_relaxed)<48u',text)
            self.assertIn('FingerMove(e.tfinger.fingerID, x, y, e.tfinger.timestamp);',text)
            self.assertIn('!pad.rx && g_fingers.size() == 1',text)
            self.assertIn('Role::Look && !InMenus() && input::Active()',text)
            self.assertIn('if (f.roomStick && f.role == Role::Look)',text)
            self.assertIn('f.roomMotion = timestamp;',text)
            self.assertIn('LOGR("BO_GUEST_STICK_RX")',text)
            self.assertIn('if (__system_property_get("ro.kernel.qemu", qemu) != 1',text)
            self.assertIn('std::filesystem::path(dir) / "bo-lab-stick"',text)

    def test_live_stick_staged_freshness(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            text=(root/'native/touch.cpp').read_text()
            helper=text[text.index('static int16_t RoomLiveStick'):text.index('static void ObserveRoomTouchLook')]
            path=root/'stick.cpp'
            path.write_text('#include <algorithm>\n#include <cmath>\n#include <cstdint>\n#include <cassert>\n'+helper+'''
int main() {
    assert(RoomLiveStick(-.7f,1,250000000)==-32767);
    assert(RoomLiveStick(.7f,1,250000001)==0);
    assert(RoomLiveStick(.7f,0,1)==0 && RoomLiveStick(.7f,2,1)==0);
    assert(RoomLiveStick(.1f,1,1)>0 && RoomLiveStick(.039f,1,1)==0);
    assert(RoomLiveStick(NAN,1,1)==0 && RoomLiveStick(INFINITY,1,1)==0);
}''')
            binary=root/('stick.exe' if os.name=='nt' else 'stick')
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror',
                            str(path),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    def test_input_ingress_anchor_drift_is_atomic(self):
        for name,old,new in (
                ('app/src/main/java/com/racas/black/BlackActivity.java',
                 'if (e.getRepeatCount() == 0)', 'if (e.getRepeatCount() <= 0)'),
                ('native/touch.cpp','        f.role = Role::Look;', '        f.role = Role::None;'),
                ('native/vulkan.cpp','    vkBeginCommandBuffer(Cb(), &bi);','    beginChanged();'),
                ('native/audio.cpp','        p.render(p.mix.data(), kBlock);','        changed();'),
                ('src/sound/streams.cpp','    v.packets.push_back(pk);','    changed();'),
                ('src/sound/mixer.cpp','        Complete(v, pk, 0);','        changed();'),
                ('src/game/hud.cpp','    g_film = CurrentFilm();','    changed();'),
                ('native/input.cpp','    int bit, analog;', '    int bit=0, analog;'),
                ('native/input.cpp','    touch::Apply(port, p);','    touch::Apply(0, p);')):
            with self.subTest(name=name,anchor=old), tempfile.TemporaryDirectory() as directory:
                root=pathlib.Path(directory)
                self.source(root)
                p=root/name
                p.write_text(p.read_text().replace(old,new))
                before={n:(root/n).read_bytes() for n in INPUTS}
                with self.assertRaises(ValueError):
                    prepare(root)
                self.assertFalse((root/'src/coop').exists())
                for n,data in before.items():
                    self.assertEqual((root/n).read_bytes(),data)

    def source(self, root):
        upstream=pathlib.Path(os.environ['BO_UPSTREAM_REFERENCE'])
        for name in INPUTS:
            destination=root/name
            destination.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(upstream/name,destination)
    def test_camera_hle_binding_mismatch_is_atomic(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            config=root/'config/game.toml'
            config.write_text(config.read_text().replace('0x26AAE0','0x26AAE4'))
            before={name:(root/name).read_bytes() for name in INPUTS}
            with self.assertRaisesRegex(ValueError,'SetTransform HLE binding'):
                prepare(root)
            self.assertFalse((root/'src/coop').exists())
            for name,content in before.items():
                self.assertEqual((root/name).read_bytes(),content)
    def test_network_test_package_has_real_but_isolated_android_bridge(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            modified=prepare(root)
            self.assertGreaterEqual(len(modified),26)
            self.assertEqual(PACKAGE,'org.bocoop.black.roomnet')
            manifest=(root/'app/src/main/AndroidManifest.xml').read_text(encoding='utf-8')
            self.assertIn('android.permission.INTERNET',manifest)
            self.assertIn('android.permission.ACCESS_NETWORK_STATE',manifest)
            self.assertNotIn('com.racas.black.coop.RoomLobbyActivity',manifest)
            self.assertIn('android.permission.INTERNET',manifest)
            self.assertNotIn('android.permission.MANAGE_EXTERNAL_STORAGE',manifest)
            self.assertIn('applicationId "'+PACKAGE+'"',(root/'app/build.gradle').read_text(encoding='utf-8'))
            java=(root/'app/src/main/java/com/racas/black/BlackActivity.java').read_text(encoding='utf-8')
            self.assertIn('public void openCoopRoom(int row)',java)
            self.assertIn('RoomAppRooms.statusLine(row)',java)
            self.assertIn('public void coopRecordWorldTick(int code)',java)
            self.assertIn('code >= 2130 && code <= 2151',java)
            self.assertTrue((root/'src/coop/room_original_authorized_part_adapter.hpp').is_file())
            self.assertIn('RoomDiagnostics.originalPostFrameEvent(code)',java)
            self.assertIn('RoomAppRooms.offerOriginalHostPropDepletionFromGameThread(',java)
            post_frame=(root/'src/coop/room_original_post_frame_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('#define BO_COOP_ENABLE_GUEST_PART_APPLY 0',post_frame)
            self.assertIn('ApplyOriginalGuestPartOnFrame(ctx,s.world,signedMatch)',post_frame)
            self.assertIn('HasOriginalWorldUnitMembership(OriginalUnitMembershipMemory{},s.world)',post_frame)
            self.assertIn('if(hasUnitMembership)\n     SendSafeWorldCodeToAndroid(2131)',post_frame)
            self.assertIn('lifecycle->ObserveRunningFrame(OriginalUnitMembershipMemory{},s.world)',post_frame)
            self.assertIn('ObserveOriginalPostWorldFrame(ctx)',
                          (root/'src/game/cheats.cpp').read_text(encoding='utf-8'))
            # Frame-gap telemetry observes the original frame boundary without
            # changing admission or moving/calling the original body twice.
            frame_header='room_original_frame_continuity_contract.hpp'
            self.assertEqual((root/'src/coop'/frame_header).read_bytes(),
                             (pathlib.Path(__file__).parent/'room_network'/frame_header).read_bytes().replace(b'\r\n',b'\n'))
            lifetime_header='room_original_scene_lifetime_trace.hpp'
            self.assertEqual((root/'src/coop'/lifetime_header).read_bytes(),
                             (pathlib.Path(__file__).parent/'room_network'/lifetime_header).read_bytes().replace(b'\r\n',b'\n'))
            self.assertEqual(post_frame.count('OriginalLocalFrameGapTrace().Post({});'),2)
            self.assertIn('OriginalLocalFrameGapTrace().Post(postScope);',post_frame)
            self.assertIn('applicationScene.Observe(postScope);',post_frame)
            self.assertIn('applicationScene.Matches({signedMatch.originalEpisode,s.world,',post_frame)
            self.assertEqual(post_frame.count('gate.Reset();applicationScene.Reset();guestBarrier.Reset();return;'),2)
            frame_source=(root/'src/game/cheats.cpp').read_text(encoding='utf-8').split(
                'X86_FUNC(sub_001F1080) {',1)[1].split('\n}',1)[0]
            self.assertEqual(frame_source.count('__imp__sub_001F1080(ctx,base)'),1)
            self.assertLess(frame_source.index('OriginalLocalFrameGapTrace().Enter(SDL_GetTicks())'),
                            frame_source.index('__imp__sub_001F1080(ctx,base)'))
            self.assertLess(frame_source.index('__imp__sub_001F1080(ctx,base)'),
                            frame_source.index('OriginalLocalFrameGapTrace().Returned(SDL_GetTicks())'))
            self.assertLess(frame_source.index('OriginalLocalFrameGapTrace().Returned(SDL_GetTicks())'),
                            frame_source.index('ObserveStageDispatch(false)'))
            self.assertLess(frame_source.index('ObserveOriginalPostWorldFrame(ctx)'),
                            frame_source.index('OriginalLocalFrameGapTrace().Finished(SDL_GetTicks())'))
            self.assertLess(frame_source.index('__imp__sub_001F1080(ctx,base)'),
                            frame_source.index('ObserveOriginalPostWorldFrame(ctx)'))
            checkpoint_source=(root/'src/game/cheats.cpp').read_text(encoding='utf-8').split(
                'X86_FUNC(sub_001C8D20) {',1)[1].split('\n}',1)[0]
            self.assertEqual(checkpoint_source.count('__imp__sub_001C8D20(ctx,base)'),1)
            self.assertLess(checkpoint_source.index('ObserveOriginalCheckpointBefore()'),
                            checkpoint_source.index('__imp__sub_001C8D20(ctx,base)'))
            self.assertLess(checkpoint_source.index('__imp__sub_001C8D20(ctx,base)'),
                            checkpoint_source.index('ObserveOriginalCheckpointAfter(before)'))
            self.assertIn('ORIGINAL_LOCAL_CHECKPOINT_UNIT_',java)
            hit_source=(root/'src/game/cheats.cpp').read_text(encoding='utf-8').split(
                'X86_FUNC(sub_001E74B0) {',1)[1].split('\n}',1)[0]
            self.assertEqual(hit_source.count('__imp__sub_001E74B0(ctx, base)'),1)
            self.assertLess(hit_source.index('ObserveOriginalNpcHitBefore(ctx.ecx, ctx.esp)'),
                            hit_source.index('Doom(ctx.ecx, R32(ctx.esp + 0x18))'))
            self.assertLess(hit_source.index('Doom(ctx.ecx, R32(ctx.esp + 0x18))'),
                            hit_source.index('__imp__sub_001E74B0(ctx, base)'))
            self.assertLess(hit_source.index('__imp__sub_001E74B0(ctx, base)'),
                            hit_source.index('Spare(doomed)'))
            self.assertLess(hit_source.index('Spare(doomed)'),
                            hit_source.index('ObserveOriginalNpcHitAfter(observed)'))
            self.assertIn('if (!game::Opt().one_hit_kill && !doomed.who)',hit_source)
            self.assertIn('FlushOriginalNpcHit(postScope);',post_frame)
            self.assertEqual(post_frame.count('FlushOriginalNpcHit({});'),2)
            self.assertIn('ORIGINAL_LOCAL_PLAYER_AI_HEALTH_DECREASE_SOURCE_HINT',java)
            for filename in ('room_original_launch_difficulty_witness.hpp',
                             'room_original_streaming_stage_witness.hpp'):
                self.assertIn('OriginalLocalFrameGapTrace().LifecycleBoundary();',
                              (root/'src/coop'/filename).read_text(encoding='utf-8'))
            self.assertIn('guestBarrier.ObserveAfterInteraction(',post_frame)
            callback=post_frame.split('inline void ObserveOriginalPostWorldFrame(X86Context& ctx)noexcept{',1)[1]
            self.assertIn('const OriginalPostFrameGate::Dispatch dispatch(gate);\n if(!dispatch)return;',callback)
            self.assertLess(callback.index('if(!dispatch)return;'),callback.index('static OriginalHostHumanLanes'))
            self.assertLess(callback.index('if(!dispatch)return;'),callback.index('OriginalGuestSpanCommitted('))
            guest_post=post_frame.split('OriginalGuestLaunchMatchKey signedMatch{};',1)[1]
            self.assertLess(guest_post.index('const auto interactionBoundaries=ObserveOriginalBoundarySnapshot();'),
                            guest_post.index('ObserveOriginalGuestPendingPart(s.world,signedMatch,interactionAt);'))
            self.assertLess(guest_post.index('ApplyOriginalGuestPartOnFrame(ctx,s.world,signedMatch);'),
                            guest_post.index('const auto now=static_cast<uint64_t>(SDL_GetTicks());'))
            self.assertIn('OriginalGuestPartLocalScopeCurrent(s.world,signedMatch,now)&&',guest_post)
            self.assertIn('!OriginalObservedBoundaryFaults(interactionBoundaries,ObserveOriginalBoundarySnapshot());',guest_post)
            self.assertLess(guest_post.index('const bool localCurrent='),
                            guest_post.index('if(guestBarrier.ObserveAfterInteraction('))
            self.assertIn('interactionAt,now,localCurrent))',guest_post)
            self.assertLess(guest_post.index('if(guestBarrier.ObserveAfterInteraction('),
                            guest_post.index('ApplyOriginalGuestObjectiveTransition(ctx,s.world,signedMatch,guestBarrier);'))
            canonical_barrier=(root/'src/coop/room_original_guest_canonical_source_barrier.hpp').read_text(encoding='utf-8')
            post_interaction=canonical_barrier.split('bool ObserveAfterInteraction(',1)[1].split('// Final read-only objective dispatch check.',1)[0]
            self.assertIn('if(!interactionAt||now<interactionAt||!localCurrent)',post_interaction)
            self.assertIn('stable_=0;lastObservedAt_=0;return false;',post_interaction)
            self.assertIn('return Observe(key,scene,players,npcs,now)&&',post_interaction)
            self.assertIn('MatchesForApplication(key,scene,players,npcs,now);',post_interaction)
            canonical_tick=canonical_barrier.split('template<class IO>OriginalCanonicalApplyStatus Tick(',1)[1].split('bool AfterVerifiedEngineTeardown(',1)[0]
            self.assertIn('if(at<checkedAt){clockLost=true;return false;}',canonical_tick)
            self.assertIn('barrier.MatchesForApplication(key,nativeScene,players,npcs,at)',canonical_tick)
            self.assertIn('players.SameAcceptedFrame(capturedPlayers,at)',canonical_tick)
            self.assertIn('npcs.SameAcceptedFrame(capturedNpcs,at)',canonical_tick)
            self.assertIn('object!=OriginalObjectApplyResult::AlreadyConverged',canonical_tick)
            self.assertIn('for(unsigned i=0;i<4;++i)',canonical_tick)
            self.assertEqual(canonical_tick.count('if(!current())return OriginalCanonicalApplyStatus::Waiting;'),2)
            self.assertLess(canonical_tick.index('const auto object=objects.ApplyNext('),
                            canonical_tick.rindex('if(!current())return OriginalCanonicalApplyStatus::Waiting;'))
            self.assertLess(canonical_tick.rindex('if(!current())return OriginalCanonicalApplyStatus::Waiting;'),
                            canonical_tick.index('if(object==OriginalObjectApplyResult::Empty)'))
            npc_apply=(root/'src/coop/room_original_guest_host_npc_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('const OriginalGuestHostNpcInbox captured=inbox;',npc_apply)
            self.assertIn('if(!captured.Read(slot,now,value))continue;',npc_apply)
            self.assertIn('inbox.SameAcceptedFrame(captured,now)',npc_apply)
            npc_live=npc_apply.split('const auto live=[&]{',1)[1].split('};',1)[0]
            self.assertIn('current()&&io.OriginalScene()==nativeScene&&',npc_live)
            self.assertIn('io.StillOwnsOriginalNpc(t.value.slot,t.actor,t.generation)&&',npc_live)
            self.assertIn('io.OriginalScene()==nativeScene&&current();',npc_live)
            self.assertIn('!live()||!io.VerifyOriginalNpc(t.actor,t.value)||!live()',npc_apply)
            object_apply=(root/'src/coop/room_original_guest_host_object_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('!live()||!io.VerifyOriginalHostState(actor,event.kind,event.state)||!live()',object_apply)
            self.assertIn('ApplyOriginalGuestObjectiveTransition(ctx,s.world,signedMatch,guestBarrier);',post_frame)
            self.assertIn('guestBarrier.MatchesForObjectiveDispatch(key,live,nativeScene,',post_frame)
            objective_apply=post_frame.split('inline void ApplyOriginalGuestObjectiveTransition(',1)[1].split('inline void ObserveOriginalGuestPendingPart(',1)[0]
            self.assertIn('GuestOriginalLaunchMatch().ReadMatchedKey(live,world)',objective_apply)
            self.assertIn('OriginalGuestHostWorld(),GuestOriginalHostNpcs(),SDL_GetTicks()',objective_apply)
            self.assertLess(objective_apply.index('if(!sourceCurrent())return;'),
                            objective_apply.index('env->CallObjectMethod(activity,poll,scope)'))
            self.assertLess(objective_apply.index('env->CallBooleanMethod(activity,current,scope,'),
                            objective_apply.index('if(!javaCurrent())return 0;'))
            final_authority='!ConfirmOriginalObjectiveFinalAuthority(javaCurrent,preparedCurrent))return 0;'
            self.assertIn('return ConfirmOriginalObjectivePreparedState(memory,world,key.level,key.stage,',objective_apply)
            self.assertIn('table,remote,selected,activation,parameter,preparedMenu)&&sourceCurrent();',objective_apply)
            self.assertIn('preparedMenu=menu;',objective_apply)
            self.assertLess(objective_apply.index('if(!javaCurrent())return 0;'),
                            objective_apply.index('objective_source::Table reread{};'))
            self.assertLess(objective_apply.index('objective_source::Table reread{};'),
                            objective_apply.index(final_authority))
            self.assertLess(objective_apply.index('if(!dispatch::Find(writer)||'),
                            objective_apply.index(final_authority))
            self.assertLess(objective_apply.index(final_authority),
                            objective_apply.index('quarantined=true;'))
            objective_contract=(root/'src/coop/room_original_objective_source.hpp').read_text(encoding='utf-8')
            self.assertIn('return javaCurrent()&&nativeCurrent();',objective_contract)
            self.assertIn('return localCurrent()&&readback()&&localCurrent();',objective_contract)
            self.assertIn('SameOriginalGuestCanonicalScope(key,live)',objective_apply)
            self.assertIn('!OriginalObservedBoundaryFaults(objectiveBoundaries,ObserveOriginalBoundarySnapshot())',objective_apply)
            self.assertIn('if(!localCurrent()||!GuestOriginalLaunchMatch().ReadMatchedKey(live,world))return false;',objective_apply)
            self.assertLess(objective_apply.index('kernel::CallGuest(invocation,writer,'),
                            objective_apply.index('if(!ConfirmOriginalObjectiveReadback(localCurrent,'))
            final_mark='if(!markCompleted())return failedReadback;'
            self.assertLess(objective_apply.index('}))return failedReadback;'),
                            objective_apply.index(final_mark))
            self.assertLess(objective_apply.index(final_mark),
                            objective_apply.rindex('quarantined=false;'))
            mark_completed=objective_apply.split('const auto markCompleted=',1)[1].split('};',1)[0]
            self.assertIn('return completed.Complete(key,world,sequence);',mark_completed)
            self.assertEqual(objective_apply.count('completed.Complete('),1)
            self.assertEqual(objective_apply.count('markCompleted()'),2)
            self.assertIn('static OriginalGuestObjectiveCompletionWatermark completed;',objective_apply)
            self.assertLess(objective_apply.index('if(!completed.Allows(key,world,sequence))return 0;'),
                            objective_apply.index('CaptureOriginalObjectiveRecords(memory,world,key.level,key.stage,local)'))
            watermark=objective_contract.split('class OriginalGuestObjectiveCompletionWatermark final',1)[1].split('// Final independent read-only authority checks',1)[0]
            self.assertIn('!ValidOriginalGuestCanonicalScope(key)||!world||(world&3u)',watermark)
            self.assertIn('key.originalEpisode==completed_.originalEpisode&&',watermark)
            self.assertIn('key.sceneEpoch==completed_.sceneEpoch&&key.tokenHi==completed_.tokenHi&&',watermark)
            self.assertIn('key.tokenLo==completed_.tokenLo;',watermark)
            self.assertIn('return world==world_&&SameOriginalGuestCanonicalScope(key,completed_)&&',watermark)
            self.assertIn('sequence>sequence_;',watermark)
            self.assertLess(watermark.index('if(!Allows(key,world,sequence))return false;'),
                            watermark.index('completed_=key;world_=world;sequence_=sequence;'))
            convergence=objective_apply.split('if(std::equal(local.begin(),local.end(),remote.begin(),remote.end())){',1)[1].split('OriginalObjectiveActivation target{};',1)[0]
            self.assertIn('if(ConfirmOriginalObjectiveConvergence(memory,world,key.level,key.stage,',convergence)
            self.assertIn('table,remote,javaCurrent,sourceCurrent))markCompleted();',convergence)
            self.assertIn('return 0;',convergence)
            self.assertNotIn('CallGuest',convergence)
            self.assertNotIn('quarantined=',convergence)
            convergence_contract=objective_contract.split('bool ConfirmOriginalObjectiveConvergence(',1)[1].split('struct OriginalObjectiveActivation',1)[0]
            self.assertIn('!javaCurrent()||!nativeCurrent())return false;',convergence_contract)
            self.assertLess(convergence_contract.index('!javaCurrent()||!nativeCurrent()'),
                            convergence_contract.index('CaptureOriginalObjectiveRecords('))
            self.assertIn('before==expected&&',convergence_contract)
            self.assertIn('std::equal(local.begin(),local.end(),remote.begin(),remote.end())&&',convergence_contract)
            self.assertIn('after==expected&&\n               nativeCurrent();',convergence_contract)
            self.assertIn('finalTable==expected;',objective_contract)
            self.assertIn('memory.Read32(descriptor+0x10u)!=parameter',objective_contract)
            self.assertLess(objective_apply.index('quarantined=true;'),
                            objective_apply.index('kernel::CallGuest(invocation,writer,'))
            self.assertIn('"coopOriginalHostObjectiveFrame","([I)[B"',post_frame)
            self.assertIn('"coopOriginalHostObjectiveCurrent","([IJ)Z"',post_frame)
            object_witness=(root/'src/coop/room_original_guest_host_object_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('"coopCaptureOriginalHostPropTicket","(III)[I"',object_witness)
            self.assertIn('"coopOfferOriginalHostPropDepletion","([IIIIJIIII)Z"',object_witness)
            self.assertIn('coopCaptureOriginalHostPropTicket(int episode, int level, int stage)',java)
            self.assertIn('coopOfferOriginalHostPropDepletion(int[] expected,',java)
            self.assertIn('CaptureOriginalHostPropTicket(source,ticket)',post_frame)
            self.assertIn('CaptureOriginalHostPropTicket(env,activity,source,out)',post_frame)
            self.assertIn('OfferOriginalHostPropPayload(env,activity,observed.ticket,payload',post_frame)
            prop_offer=post_frame.split('inline void OfferOriginalPropDepletionToHostRoom(',1)[1].split('inline OriginalPropDamageObservation ObserveOriginalPropDamageBefore(',1)[0]
            self.assertIn('const auto outcome=OfferOriginalHostPropPayload(env,activity,observed.ticket,payload,sourceCurrent);',prop_offer)
            self.assertIn('if(bridgeClean&&outcome==OriginalHostPropOfferResult::Accepted&&sourceCurrent())',prop_offer)
            self.assertLess(prop_offer.index('env->PopLocalFrame(nullptr);'),
                            prop_offer.index('OriginalHostObjectiveCadence().NotePropDepletion('))
            self.assertLess(prop_offer.index('OriginalHostObjectiveCadence().NotePropDepletion('),
                            prop_offer.index('report(static_cast<jint>(outcome));'))
            self.assertIn('scene.level,scene.stage,observed.ticket[0],now);',prop_offer)
            objective_cadence=(root/'src/coop/room_original_objective_source.hpp').read_text(encoding='utf-8')
            self.assertIn('if(signedEpoch<=0||static_cast<uint32_t>(signedEpoch)!=epoch_)return;',objective_cadence)
            self.assertIn('OriginalUnitPublications().Generation()==observed.before.prop.generation',post_frame)
            self.assertIn('OriginalObservedBoundaryFaults(observed.source.boundaries,ObserveOriginalBoundarySnapshot())',post_frame)
            self.assertIn('const auto boundaries=ObserveOriginalBoundarySnapshot();',post_frame)
            boundary_guard='OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot())'
            prop_before=post_frame.split('inline OriginalPropDamageObservation ObserveOriginalPropDamageBefore(',1)[1].split('inline void ObserveOriginalPropDamageAfter(',1)[0]
            self.assertEqual(prop_before.count(boundary_guard),2)
            self.assertEqual(post_frame.count(boundary_guard),4)
            contract=(root/'src/coop/room_original_post_frame_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('OriginalObservedBoundaryFaults(captured.boundaries,current.boundaries)',contract)
            self.assertIn('coopOriginalHostObjectScopeCurrent(int[] scope, int sequence)',java)
            self.assertIn('RoomAppRooms.isHostObjectScopeCurrentFromGameThread(scope,sequence)',java)
            self.assertIn('OriginalHostObjectAuthorityCurrent(env,activity,match,event.sequence)',post_frame)
            part_scope=post_frame.split('inline bool OriginalGuestPartLocalScopeCurrent(',1)[1].split('inline void ObserveOriginalGuestPendingPart(',1)[0]
            self.assertIn('GuestOriginalLaunchMatch().ReadMatchedKey(live,world)',part_scope)
            self.assertIn('SameOriginalGuestCanonicalScope(match,live)',part_scope)
            self.assertIn('OriginalModHumanSceneCurrent(scene,now)',part_scope)
            part_probe=post_frame.split('inline void ObserveOriginalGuestPendingPart(',1)[1].split('inline void ApplyOriginalGuestPartOnFrame(',1)[0]
            checks=['const auto boundaries=ObserveOriginalBoundarySnapshot();',
                    'OriginalHostObjectAuthorityCurrent(env,activity,match,event.sequence)',
                    'return OriginalGuestPartLocalScopeCurrent(world,match,SDL_GetTicks())&&',
                    'OriginalUnitPublications().Generation()==generation',
                    '!OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot())',
                    'if(!current())return;',
                    'SampleOriginalPropPartOnFrameThread(world,key,event.partIndex,sample)',
                    'sample.prop.generation!=generation',
                    'OriginalHostObjectAuthorityCurrent(env,liveActivity,match,event.sequence)',
                    'if(!stillAuthorized||!current())return;',
                    'SampleOriginalPropPartOnFrameThread(world,key,event.partIndex,verified)',
                    'if(resolved!=sampled||(resolved&&verified!=sample)||!current())return;',
                    'SendSafeWorldCodeToAndroid(code);']
            offsets=[part_probe.index(check) for check in checks]
            self.assertEqual(offsets,sorted(offsets))
            self.assertIn('return OriginalGuestPartLocalScopeCurrent(world,expected,SDL_GetTicks())&&',post_frame)
            self.assertIn('OriginalGuestLaunchMatchKey guestMatch{};',post_frame)
            self.assertIn('return {world,key,before,source,ticket,guestMatch};',post_frame)
            self.assertIn('LocalGuestPartReceipts().Record(match,observed.source,current,observed.key,',post_frame)
            self.assertIn('return LocalGuestPartReceipts().Consume(match,world,ObserveOriginalBoundarySnapshot(),',post_frame)
            self.assertEqual(post_frame.count('LocalGuestPartReceipts().Reset();'),3)
            object_contract=(root/'src/coop/room_original_guest_host_object_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('class OriginalGuestLocalPartReceipts final',object_contract)
            self.assertIn('!OriginalPartDepletionPreStateMatches(event,entry.before)',object_contract)
            self.assertIn('entry.after!=live||!IsOriginalPartDepletion(entry.before,live)',object_contract)
            self.assertIn('entry={};return true; // one ordered event, no second original writer',object_contract)
            self.assertIn('result==OriginalObjectApplyResult::AlreadyConverged)PopHead();',object_contract)
            self.assertIn('constexpr uint64_t kReceiptMs=3000u;',object_contract)
            adapter=(root/'src/coop/room_original_authorized_part_adapter.hpp').read_text(encoding='utf-8')
            self.assertIn('return native_.CurrentOriginalPartEvent(key,event)&&\n         authority_(key,event.sequence)&&\n         native_.CurrentOriginalPartEvent(key,event);',adapter)
            self.assertIn('return native_.ConfirmNaturallyDepletedPart(match,event,key,live);',adapter)
            scoped_part=adapter.split('bool RunOriginalPartDepletionWithLocalScope(',1)[1].split('// NativeIO owns',1)[0]
            self.assertIn('if(!current()||!sample(live)||live!=before||!current())return false;',scoped_part)
            self.assertLess(scoped_part.index('if(!current()'),scoped_part.index('write(live);'))
            self.assertIn('return current()&&sample(after)&&IsOriginalPartDepletion(live,after)&&current();',scoped_part)
            native_part=post_frame.split('struct NativePartIO {',1)[1].split('OriginalAuthorizedPartAdapter adapter(native,authority);',1)[0]
            self.assertIn('OriginalGuestLaunchMatchKey expected;',native_part)
            self.assertIn('!OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot());',native_part)
            self.assertEqual(native_part.count(boundary_guard),1)
            local_current=native_part.split('bool LocalCurrent()const noexcept{',1)[1].split('\n  }',1)[0]
            self.assertIn('return OriginalGuestPartLocalScopeCurrent(world,expected,SDL_GetTicks())&&',local_current)
            self.assertIn('!'+boundary_guard+';',local_current)
            self.assertIn('if(!SameOriginalGuestCanonicalScope(expected,match)||!LocalCurrent())return false;',native_part)
            self.assertIn('SameOriginalGuestCanonicalScope(expected,key)&&LocalCurrent();',native_part)
            self.assertIn('NativePartIO native{ctx,world,match,ObserveOriginalBoundarySnapshot()};',native_part)
            self.assertLess(native_part.index('TryWithGeneration(before.prop.generation,'),
                            native_part.index('RunOriginalPartDepletionWithLocalScope(before,'))
            self.assertLess(native_part.index('RunOriginalPartDepletionWithLocalScope(before,'),
                            native_part.index('kernel::CallGuest(invocation,0x001E5070u,'))
            self.assertIn('[&]{return LocalCurrent();}',native_part)
            cheats=(root/'src/game/cheats.cpp').read_text(encoding='utf-8')
            config=(root/'config/game.toml').read_text(encoding='utf-8')
            self.assertIn('at = 0x001DEDC9\ncall = "CoopRouteOriginalSetupModel"',config)
            self.assertIn('OriginalSetupModelRoute::AtModelSelection(ctx)',cheats)
            local_update=cheats.split('X86_FUNC(sub_001E5FA0) {',1)[1].split('\n}',1)[0]
            self.assertIn('OriginalHumanUpdateDispatch::ActiveFor(me)',local_update)
            self.assertIn('if (!extraHuman) bo_probe::ObservePlayer(me,base);',local_update)
            self.assertEqual(local_update.count('if (!extraHuman && me && me == Player()'),2)
            self.assertEqual(local_update.count('__imp__sub_001E5FA0(ctx, base);'),1)
            for address, name, argument, after in (
                ('001EB1F0','Unlink','ctx.esp','before'),
                ('001EB7F0','Poll','ctx.ecx','unit,ctx.eax'),
                ('001EB440','Link','ctx.esp','unit'),
            ):
                body=cheats.split(f'X86_FUNC(sub_{address}) {{',1)[1].split('\n}',1)[0]
                original=f'__imp__sub_{address}(ctx,base);'
                self.assertEqual(body.count(original),1)
                self.assertLess(body.index('OriginalUnitPublicationActivity::Mutation'),
                                body.index(original))
                self.assertLess(body.index(f'Before{name}(memory,{argument})'),body.index(original))
                self.assertLess(body.index(original),body.index(f'After{name}(memory,{after})'))
            damage=cheats.split('X86_FUNC(sub_001E5070) {',1)[1].split('\n}',1)[0]
            writer='__imp__sub_001E5070(ctx,base);'
            self.assertEqual(damage.count(writer),1)
            self.assertLess(damage.index('ObserveOriginalPropDamageBefore(ctx.eax,ctx.esp)'),damage.index(writer))
            self.assertLess(damage.index(writer),damage.index('ObserveOriginalPropDamageAfter(before)'))
            self.assertIn('coopRecordOriginalPlayerEye(int xCm,int yCm,int zCm,',java)
            self.assertIn('coopPollTrustedHumanInputsFromGameThread()',java)
            self.assertIn('coopPollHostWorldSnapshotFromGameThread()',java)
            # A source-unavailable NPC candidate must not become a complete
            # snapshot with that slot silently omitted. This is source-only.
            npc_source=(root/'src/coop/room_original_host_npc_source_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('auto& cadence=OriginalHostNpcCadence();',npc_source)
            self.assertLess(npc_source.index('cadence.Take(originalSceneVerified,episode,world,level,stage,signedHostEpoch,now)'),
                            npc_source.index('OriginalBotSlotRead(poolAddr,root)'))
            self.assertLess(npc_source.index('env->CallObjectMethod(activity,capture,'), 
                            npc_source.index('OriginalBotSlotRead(poolAddr,root)'))
            self.assertLess(npc_source.index('if(capturedEpoch!=signedHostEpoch)return;'),
                            npc_source.index('OriginalBotSlotRead(poolAddr,root)'))
            self.assertIn('"coopRecordOriginalHostNpcSampleFromGameThread","([III[II)V"',npc_source)
            self.assertIn('coopRecordOriginalHostNpcSampleFromGameThread(int[] expected,int level,int stage,int[] sample,int sourceAgeMs)',java)
            self.assertIn('RoomAppRooms.originalHostNpcSampleFromGameThread(expected,level,stage,sample,sourceAgeMs)',java)
            npc_java=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8').split('public static void originalHostNpcSampleFromGameThread(',1)[1].split('private static final java.util.concurrent.atomic.AtomicBoolean npcFirstSent',1)[0]
            self.assertIn('s.publishScopedOriginalHostNpcWorldFromGameThread(expected,sample[0],level,stage,actors,callbackAtNs,sourceAgeMs)',npc_java)
            self.assertLess(npc_java.index('final long callbackAtNs=System.nanoTime();'),npc_java.index('synchronized(RoomAppRooms.class)'))
            self.assertLess(npc_java.index('final long callbackAtNs=System.nanoTime();'),npc_java.index('new java.util.ArrayList<>(sample[1])'))
            self.assertIn('sourceAgeMs<0||sourceAgeMs>350||expected==null',npc_java)
            npc_session=(root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8').split('/** Production carries the bounded duration spent before Java entry.',1)[1].split('/** Scoped source fixture adapter;',1)[0]
            self.assertIn('if(callbackAge<0||callbackAge>350000000L-nativeAgeNs)return false;',npc_session)
            self.assertIn('npcs,callbackAtNs-nativeAgeNs);',npc_session)
            scan=npc_source.split('for(uint32_t i=0;i<32u;i++){',1)[1].split('uint32_t stillRoot=0;',1)[0]
            self.assertEqual(scan.count('continue;'),1)
            self.assertIn('if(!templatePtr||!controller)continue;',scan)
            self.assertIn('if(!readValue(npc,templatePtr,values[i]))return;',scan)
            self.assertIn('data[at+4]=value.health;data[at+5]=value.dead;',scan)
            self.assertIn('return ReadOriginalHostNpcWireValue(npc,model,OriginalBotSlotRead,read8,',npc_source)
            self.assertLess(npc_source.index('stillRoot!=root)return;'),
                            npc_source.index('env->CallVoidMethod(activity,method,expected,static_cast<jint>(level),'))
            self.assertIn('membership[i]={templatePtr,controller};',scan)
            self.assertLess(scan.index('membership[i]={templatePtr,controller};'),
                            scan.index('if(!templatePtr||!controller)continue;'))
            self.assertLess(npc_source.index('env->SetIntArrayRegion(raw,0,size,data.data());'),
                            npc_source.index('OriginalHostNpcSnapshotStillCurrent(root,membership,values,OriginalBotSlotRead,readValue)'))
            self.assertLess(npc_source.index('OriginalHostNpcSnapshotStillCurrent(root,membership,values,OriginalBotSlotRead,readValue)'),
                            npc_source.index('env->CallVoidMethod(activity,method,expected,static_cast<jint>(level),'))
            npc_membership=(root/'src/coop/room_original_eye_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('static thread_local OriginalHostNpcPublishCadence cadence;',npc_membership)
            self.assertIn('elapsed<200u&&(!hitAt_||elapsed<100u)',npc_membership)
            self.assertIn('hitAt_=observedAt;',npc_membership)
            self.assertIn('now-hitAt_>200u',npc_membership)
            hit_after=post_frame.split('inline void ObserveOriginalNpcHitAfter(',1)[1].split('inline void FlushOriginalNpcHit(',1)[0]
            self.assertLess(hit_after.index('!IsOriginalLocalNpcHealthDecrease(observed.before,after))return;'),
                            hit_after.index('PendingOriginalNpcHit().Record(scope,observed.boundaries,'))
            flush_hit=post_frame.split('inline void FlushOriginalNpcHit(',1)[1].split('struct OriginalPropDamageObservation',1)[0]
            self.assertLess(flush_hit.index('observed.scope!=postScope'),
                            flush_hit.index('OriginalHostNpcCadence().NoteNpcHit('))
            self.assertLess(flush_hit.index('OriginalObservedBoundaryFaults(observed.boundaries,ObserveOriginalBoundarySnapshot())'),
                            flush_hit.index('OriginalHostNpcCadence().NoteNpcHit('))
            self.assertIn('postScope.level,postScope.stage,observed.observedAt);',flush_hit)
            self.assertLess(flush_hit.index('OriginalObservedBoundaryFaults(observed.boundaries,ObserveOriginalBoundarySnapshot())'),
                            flush_hit.index('OriginalHostObjectiveCadence().NoteNpcDefeat('))
            self.assertIn('if(observed.defeatAt)',flush_hit)
            self.assertIn('postScope.level,postScope.stage,observed.defeatAt);',flush_hit)
            self.assertLess(flush_hit.index('OriginalHostObjectiveCadence().NoteNpcDefeat('),
                            flush_hit.index('if(reportedEpisode!=postScope.episode)'))
            hit_contract=(root/'src/coop/room_original_post_frame_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('IsOriginalLocalNpcHealthDecrease(before,after)&&',hit_contract)
            self.assertIn('after.dying||after.dead||!after.healthBits',hit_contract)
            self.assertIn('scope==current&&!OriginalObservedBoundaryFaults(boundaries,stamp)',hit_contract)
            self.assertIn('IsOriginalLocalNpcDefeat(before,after)?now:retained',hit_contract)
            self.assertLess(flush_hit.index('OriginalHostNpcCadence().NoteNpcHit('),
                            flush_hit.index('if(reportedEpisode!=postScope.episode)'))
            self.assertIn('if(!read(poolAddr,currentRoot)||currentRoot!=root)return false;',npc_membership)
            self.assertIn('return sceneCurrent()&&membershipCurrent()&&sceneCurrent();',npc_membership)
            self.assertIn('return OriginalEyeSampleAgeMs(sampledAt,clock(),before)&&\n        ConfirmOriginalHostNpcPublication(sceneCurrent,membershipCurrent)&&\n        OriginalEyeSampleAgeMs(sampledAt,clock(),ageMs);',npc_membership)
            self.assertLess(npc_source.index('const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());'),npc_source.index('env->CallObjectMethod(activity,capture,'))
            self.assertIn('static_cast<jint>(stage),raw,static_cast<jint>(sourceAgeMs));',npc_source)
            self.assertIn('scene.world!=world||scene.level!=static_cast<uint32_t>(level)',npc_source)
            self.assertIn('IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),kernel::R32(world+0x5AE4u))',npc_source)
            self.assertIn('if(capturedEpoch!=signedHostEpoch)return;\n if(!sceneCurrent())return;',npc_source)
            self.assertLess(npc_source.index('env->SetIntArrayRegion(raw,0,size,data.data());'),
                            npc_source.index('ConfirmOriginalHostNpcTimedPublication(now,'))
            self.assertLess(npc_source.index('ConfirmOriginalHostNpcTimedPublication(now,'),
                            npc_source.index('env->CallVoidMethod(activity,method,expected,static_cast<jint>(level),'))
            self.assertIn('model!=captured[i].model||controller!=captured[i].controller',npc_membership)
            self.assertIn('if(model&&controller&&!valueCurrent(i,slot,model))return false;',npc_membership)
            self.assertIn('return readValue(slot,model,current)&&current==values[i];',npc_membership)
            self.assertIn('!std::isfinite(hp)||hp< -10000.0f||hp>10000.0f',npc_membership)
            self.assertIn('!contains(model,0x60u)',npc_membership)
            self.assertIn('return read(poolAddr,currentRoot)&&currentRoot==root;',npc_membership)
            self.assertIn('coopPollOtherHumanPresentationFromGameThread()',java)
            hooks=(root/'src/game/hooks.cpp').read_text(encoding='utf-8')
            self.assertIn('ReadOriginalModHumanPresentation(env,activity,originalGrid,clock,scene,packet)',hooks)
            self.assertIn('blackcoop::DrawOriginalModHumans(scene,packet,originalGrid,clock, env, activity);',hooks)
            self.assertIn('const auto clock=[]() noexcept -> uint64_t { return static_cast<uint64_t>(SDL_GetTicks()); };',hooks)
            presentation_witness=(root/'src/coop/room_mod_human_presentation_witness.hpp').read_text(encoding='utf-8')
            self.assertLess(presentation_witness.index('const uint64_t now=clock();'),
                            presentation_witness.index('env->CallObjectMethod(activity, method)'))
            self.assertLess(presentation_witness.index('env->GetIntArrayRegion(reply, 0, n, raw.data());'),
                            presentation_witness.index('const uint64_t checkedAt=clock();'))
            self.assertLess(presentation_witness.index('DecodeModHumanPresentation('),
                            presentation_witness.index('const uint64_t checkedAt=clock();'))
            self.assertIn('checkedAt<now || checkedAt-s.atMs>350u ||',presentation_witness)
            self.assertLess(presentation_witness.index('!OriginalModHumanSceneCurrent(s, checkedAt)'),
                            presentation_witness.index('scene = s;'))
            self.assertNotIn('OriginalRemoteHumanBotVisual(peer).Draw',hooks)
            self.assertIn('#include <SDL3/SDL_timer.h>',hooks)
            self.assertEqual(hooks.count('__imp__sub_000D1500(ctx,base);'),1)
            marks = ['.GridBegin(SDL_GetTicks())', '__imp__sub_000D1500(ctx,base);',
                     '.GridReturned(SDL_GetTicks())', 'blackcoop::DrawOriginalModHumans(scene,packet,',
                     'env->DeleteLocalRef(activity);', '.ModFinished(SDL_GetTicks())']
            grid = hooks.split('X86_FUNC(sub_000D1500) {', 1)[1].split('\n}', 1)[0]
            positions = [grid.index(mark) for mark in marks]
            self.assertEqual(positions, sorted(positions))
            sdkdraw=(root/'src/d3d/d3d8.cpp').read_text(encoding='utf-8')
            replay=(root/'src/d3d/render_thread.cpp').read_text(encoding='utf-8')
            markers=('const auto submitStart = SDL_GetTicks();','uint64_t id = Submit();',
                     'const auto submitEnd = SDL_GetTicks();','const auto waitStart = SDL_GetTicks();',
                     'Wait(last_present_, WaitFor::Frame, nullptr);','const auto waitEnd = SDL_GetTicks();',
                     'OriginalLocalFrameGapTrace().PresentQueue(', 'last_present_ = id;')
            for marker in markers:
                self.assertEqual(replay.count(marker),1)
            self.assertEqual(sorted(markers,key=replay.index),list(markers))
            worker=replay.split('    void Run() {',1)[1].split('    void Execute(',1)[0]
            order=('sample.begin = SDL_GetTicks()', 'sample.present = SDL_GetTicks()',
                   'Execute(*b, c);', 'sample.returned = SDL_GetTicks()', 'b->cmds.clear()',
                   'std::lock_guard lock(m_);', 'previousReplay_ = latestReplay_',
                   'latestReplay_ = sample;', 'done_.store(id);', 'done_cv_.notify_all();')
            self.assertEqual(sorted(order,key=worker.index),list(order))
            self.assertEqual(worker.count('Execute(*b, c);'),1)
            self.assertIn('std::unique_lock lock(m_, std::try_to_lock);',replay)
            self.assertIn('prior.Overlap(last_present_, waitStart, waitEnd)',replay)
            vk=(root/'native/vulkan.cpp').read_text().split('void VulkanBackend::Present(',1)[1].split('\n}',1)[0]
            marks=[f'LocalVulkanMarks().Mark({i}, SDL_GetTicks())' for i in range(6)]
            order=[marks[0],'AcquireImage(index)',marks[1],'DrawFrame(t, index)',marks[2],
                   'Submit(false, shown)',marks[3],'vkQueuePresentKHR(',marks[4],'ResetFrame(next, pairTracking_)',marks[5]]
            self.assertEqual(sorted(order,key=vk.index),order)
            reset=(root/'native/vulkan.cpp').read_text().split('void VulkanBackend::ResetFrame(',1)[1].split('\n}',1)[0]
            order=['if (pairedPresent && timeline_ok_ && f.value)', 'const uint64_t target = f.value;',
                   'wi.pSemaphores = &timeline_;','wi.pValues = &target;', 'WaitMark(2, false',
                   'satisfied = wait_semaphores_(dev_, &wi, UINT64_MAX) == VK_SUCCESS;',
                   'WaitMark(2, true', 'if (!satisfied) WaitValue(f.value);','ResetMark(0, SDL_GetTicks())','if (f.bodyQuery)',
                   'FinishPreview(sample)','ResetMark(1, SDL_GetTicks())','for (Image& im : f.images)', 'vkResetDescriptorPool(']
            self.assertEqual(sorted(order,key=reset.index),order)
            self.assertEqual(reset.count('WaitValue('),1)
            completed=(root/'native/vulkan.cpp').read_text().split('uint64_t VulkanBackend::Completed()',1)[1].split('\n}',1)[0]
            order=['ProbeMark(false, 0', 'lock(fence_lock_)','ProbeMark(false, 1','PollFences()',
                   'ProbeMark(false, 2','return fenced_', 'ProbeMark(true, 0','counter_value_(',
                   'ProbeMark(true, 1','return v;']
            self.assertEqual(sorted(order,key=completed.index),order)
            for token in order:
                self.assertEqual(completed.count(token),1)
            wait=(root/'native/vulkan.cpp').read_text().split('void VulkanBackend::WaitValue(',1)[1].split('\n}',1)[0]
            order=['Completed()', 'WaitMark(1, false', 'vkWaitForFences(', 'WaitMark(1, true',
                   'PollFences()', 'WaitMark(2, false', 'wait_semaphores_(', 'WaitMark(2, true']
            self.assertEqual(sorted(order,key=wait.index),order)
            for token in order:
                self.assertEqual(wait.count(token),1)
            self.assertIn('void blackcoop::DrawOriginalModHumans(',sdkdraw)
            self.assertIn('SubmitModHumanPresentation(*d3d::g_backend',sdkdraw)
            self.assertIn('ReadOriginalModHumanPresentation(env, activity, grid, clock,',sdkdraw)
            self.assertIn('ReadOriginalModHumanPresentation(env,activity,grid,clock,liveScene,livePacket)',sdkdraw)
            name_witness=(root/'src/coop/room_mod_name_mask_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('ReadOriginalModHumanPresentation(env,activity,grid,clock,liveScene,live)',name_witness)
            self.assertIn('SameModHumanTicket(packet, livePacket)',sdkdraw)
            self.assertIn('motion.Render(packet,scene.world,camera.serial,renderAt)',sdkdraw)
            self.assertLess(sdkdraw.index('std::lock_guard<std::recursive_mutex> lock(d3d::Lock());'),
                            sdkdraw.index('const uint64_t renderAt=clock();'))
            self.assertLess(sdkdraw.index('const uint64_t renderAt=clock();'),
                            sdkdraw.index('!ModHumanCapturedSceneCurrent(scene, renderAt)'))
            self.assertLess(sdkdraw.index('!ModHumanCapturedSceneCurrent(scene, renderAt)'),
                            sdkdraw.index('attemptedSerial = camera.serial;'))
            self.assertIn('return scene.atMs&&now>=scene.atMs&&now-scene.atMs<=350u&&',presentation_witness)
            self.assertIn('OriginalModHumanSceneCurrent(scene,now);',presentation_witness)
            self.assertIn('!ModHumanCapturedSceneCurrent(scene, clock())',sdkdraw)
            self.assertIn('ModHumanCapturedSceneCurrent(scene,clock())&&',sdkdraw)
            self.assertIn('liveScene.world==scene.world&&ModHumanCapturedSceneCurrent(scene,clock())&&',name_witness)
            self.assertNotIn('OriginalModHumanSceneCurrent(scene,',sdkdraw)
            self.assertIn('camera, rendered, scope,&completedPeers,',sdkdraw)
            self.assertIn('ModHumanDrawOrder(d3d::State(),camera,rendered)',sdkdraw)
            self.assertIn('const auto& b=rendered.bodies[slot];',sdkdraw)
            self.assertIn('ReadOriginalModNameTexture(env,activity,grid,clock,scene,packet,b.peer,texture)',sdkdraw)
            self.assertIn('if(!bodyBatchFinished)motion.Reset();',sdkdraw)
            self.assertIn('ModHumanPadTintStillCurrent(packet, livePacket, peer)',sdkdraw)
            self.assertIn('ModHumanPositionStillCurrent(rendered,livePacket,peer)',sdkdraw)
            self.assertIn('ModHumanPositionStillCurrent(rendered,livePacket,b.peer)',sdkdraw)
            peer_motion_skip=sdkdraw.split('if (!ModHumanHasRecentOriginalPose(livePacket, peer)',1)[1].split('return ModHumanDrawScope::SkipPeer;',1)[0]
            self.assertIn('motion.BreakPeer(peer);',peer_motion_skip)
            self.assertIn('ModHumanPositionStillCurrent(rendered,livePacket,peer)',peer_motion_skip)
            self.assertIn('!ModHumanHeadingStillCurrent(rendered,livePacket,peer)',peer_motion_skip)
            self.assertNotIn('ModHumanHeadingStillCurrent(rendered,livePacket,b.peer)',sdkdraw)
            self.assertNotIn('motion.Reset()',peer_motion_skip)
            self.assertIn('motion.Reset();\n        return ModHumanDrawScope::StopBatch;',sdkdraw)
            presentation=(root/'src/coop/room_mod_human_presentation.hpp').read_text(encoding='utf-8')
            self.assertIn('ModHumanPadIntentColor(colors[b.peer - 1],b.flags&3)',presentation)
            self.assertIn('kMaxGapMs=150,kMaxBlendMs=100',presentation)
            self.assertIn('kModHumanMaxBlendDistanceCm=200',presentation)
            self.assertIn('kModHumanMaxBlendHeading=9000',presentation)
            self.assertIn('if(turn>18000)turn-=36000;',presentation)
            self.assertIn('if(turn< -18000)turn+=36000;',presentation)
            self.assertIn('ModHumanShortHeadingDelta(rendered.bodies[i].yaw,live.bodies[j].yaw,turn)',presentation)
            self.assertIn('if(ModHumanShortHeadingDelta(a.yaw,b.yaw,turn)&&',presentation)
            self.assertEqual(presentation.count('turn>=-kModHumanMaxBlendHeading&&turn<=kModHumanMaxBlendHeading'),2)
            self.assertIn('dx*dx+dy*dy+dz*dz<=limit*limit',presentation)
            self.assertIn('kModHumanMaxBlendDistanceCm*kModHumanMaxBlendDistanceCm',presentation)
            self.assertIn('now-observedAt_>=duration_',presentation)
            self.assertIn('p.tick-target_.tick==1',presentation)
            self.assertIn('serial-serial_==1',presentation)
            self.assertIn('from_=Sample(target_,now);',presentation)
            self.assertIn('brokenPeers_|=1u<<(peer-1)',presentation)
            self.assertIn('body.flags&=~kModHumanRecentOriginalPose;',presentation)
            self.assertIn('if(!bodyBatchFinished||!completedPeers)return;',sdkdraw)
            self.assertIn('&bodyBatchFinished,',sdkdraw)
            self.assertIn('OriginalLocalFrameGapTrace().BodyWait(start,end);',sdkdraw)
            self.assertIn('if(finishedWithoutBatchFailure)*finishedWithoutBatchFailure=false;',presentation)
            self.assertIn('if(finishedWithoutBatchFailure)*finishedWithoutBatchFailure=true;',presentation)
            self.assertIn('SameModNameSource(packet,livePacket,b.peer)',sdkdraw)
            self.assertIn('SubmitModNameQuad(*d3d::g_backend,nameUpload,quad,textureHeader,nameScope)',sdkdraw)
            init=sdkdraw.split('void EnsureBackend(uint32_t w, uint32_t h) {',1)[1].split('\n}',1)[0]
            self.assertIn('if (initialized && g_backend)\n        blackcoop::OriginalModNameTextures().ReserveAtBackendInit(*g_backend);',init)
            self.assertLess(init.index('CreateThreadedBackend'),init.index('ReserveAtBackendInit'))
            self.assertEqual(sdkdraw.count('ReserveAtBackendInit(*g_backend)'),1)
            swap=sdkdraw.split('HLE_STDCALL(D3DDevice_Swap, 1) {',1)[1].split('\n}',1)[0]
            self.assertIn('OriginalLocalFrameGapTrace().PresentBegin(SDL_GetTicks());\n'
                          '        g_backend->Present(SurfaceOf(g_buffers[1]));\n'
                          '        blackcoop::OriginalLocalFrameGapTrace().PresentReturned(SDL_GetTicks());\n'
                          '        blackcoop::OriginalModNameTextures().ObserveSubmittedPresent(*g_backend);',swap)
            self.assertEqual(sdkdraw.count('ObserveSubmittedPresent(*g_backend)'),1)
            self.assertNotIn('ConfirmSubmittedPresent',swap)
            for name in ('room_original_scene_scope_witness.hpp','room_original_guest_span.hpp',
                         'room_mod_human_presentation.hpp','room_mod_human_presentation_witness.hpp',
                         'room_mod_placeholder_draw.hpp','room_mod_placeholder_submit.hpp',
                         'room_mod_placeholder_upload_kernel.hpp','room_mod_name_texture.hpp',
                         'room_mod_name_mask_witness.hpp','room_mod_name_texture_slots.hpp',
                         'room_mod_name_texture_lifetime.hpp','room_mod_name_submit.hpp'):
                self.assertTrue((root/'src/coop'/name).is_file())
            body_submit=(root/'src/coop/room_mod_placeholder_submit.hpp').read_text(encoding='utf-8')
            self.assertEqual(body_submit.count('backend.WaitFence(fence);'),1)
            self.assertLess(body_submit.index('start=observe ? timing.clock()'),body_submit.index('backend.WaitFence(fence);'))
            self.assertLess(body_submit.index('backend.WaitFence(fence);'),body_submit.index('timing.record(start,timing.clock())'))
            self.assertLess(body_submit.index('backend.WaitFence(fence);'),body_submit.index('backend.FencePending(fence) || backend.Busy(lease.header)'))
            body_after_wait=body_submit.split('backend.WaitFence(fence);',1)[1]
            self.assertLess(body_after_wait.index('backend.Busy(lease.header)'),body_after_wait.index('io.Free(lease);'))
            body_drain=(root/'src/coop/room_mod_placeholder_upload_kernel.hpp').read_text(encoding='utf-8').split('bool Drain(',1)[1]
            self.assertLess(body_drain.index('backend.Busy(e.lease.header)'),body_drain.index('e.quarantined = false;'))
            facade=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8')
            self.assertIn('s.namedOtherHumanPresentationFromGameThread()',facade)
            raster=root/'app/src/main/java/com/racas/black/coop/RoomNameRaster.java'
            source=pathlib.Path(__file__).resolve().parent/'lobby/android/com/racas/black/coop/RoomNameRaster.java'
            self.assertEqual(raster.read_text(encoding='utf-8'),source.read_text(encoding='utf-8'))
            self.assertIn('coopPollOriginalNameMaskFromGameThread(int[] expected,int peer)',java)
            self.assertIn('nameMasks.poll(expected,current,peer)',facade)
            cache=root/'app/src/main/java/com/racas/black/coop/RoomNameMaskCache.java'
            self.assertEqual(cache.read_text(encoding='utf-8'),source.with_name('RoomNameMaskCache.java').read_text(encoding='utf-8'))
            self.assertIn('coopOfferOriginalGuestController(int episode,int level,int stage,',java)
            self.assertIn('RoomAppRooms.offerOriginalGuestControllerFromGameThread(',java)
            self.assertIn('RoomAppRooms.pollHostWorldSnapshotFromGameThread()',java)
            self.assertIn('RoomAppRooms.pollTrustedHumanInputsFromGameThread()',java)
            self.assertIn('RoomAppRooms.originalPlayerEyeFromGameThread(',java)
            self.assertIn('xCm,yCm,zCm,bx,by,bz,yawCentiDeg,episode,level,stage,padIntentFlags,padShaped,sourceAgeMs)',java)
            staging=(root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8')
            self.assertIn('hostHumanPoses.observeHostSourceFeet(',staging)
            self.assertIn('eye.playerSlot,eye.camera,eye.receivedAtNs,System.nanoTime())',staging)
            self.assertIn('prepareObservedHostStageFromGameThread()',staging)
            self.assertIn('session.prepareObservedHostStageFromGameThread(episode,level,stage)',facade)
            self.assertNotIn('session.prepareObservedHostStageFromGameThread()',facade)
            callback_prepare=staging.split('boolean prepareObservedHostStageFromGameThread(int episode,int level,int stage){',1)[1].split('/**',1)[0]
            self.assertIn('synchronized(lock){',callback_prepare)
            self.assertIn('episode<=retiredOriginalSceneEpisode',callback_prepare)
            self.assertIn('episode!=lastSourceStage.originalEpisode',callback_prepare)
            self.assertIn('level!=lastSourceStage.level||stage!=lastSourceStage.stage)return false;',callback_prepare)
            self.assertLess(callback_prepare.index('level!=lastSourceStage.level||stage!=lastSourceStage.stage)return false;'),
                            callback_prepare.index('return prepareObservedHostStageFromGameThread();'))
            self.assertIn('guestPreparedStoryFromOriginalFrontend()',staging)
            self.assertIn('originalGuestFrontendThread',staging)
            self.assertIn('host.firstStageFrontendPlan():',staging)
            self.assertIn('client.pendingFrontendPlan(true);',staging)
            self.assertIn('return client.pendingFrontendPlan(false);',staging)
            self.assertIn('coopPollGuestPreparedStoryFromOriginalFrontend()',java)
            self.assertIn('sourceStagePrepare.nextOffer(',staging)
            source_prepare=staging.split('boolean prepareObservedHostStageFromGameThread(){',1)[1].split('/**',1)[0]
            self.assertLess(source_prepare.index('sourceStagePrepare.markOffered('),source_prepare.index('originalHostSourcePreparedTicket=ticket;'))
            self.assertIn('sourceStagePrepare.nextExplicitRetry(',source_prepare)
            self.assertIn('epoch,retryTarget.rosterRevision)',source_prepare)
            retry_intent=staging.split('boolean requestObservedStageRetryFromLobby(',1)[1].split('/**',1)[0]
            self.assertIn('observedStageRetryRequested=true;',retry_intent)
            self.assertNotIn('prepareStory',retry_intent)
            self.assertIn('originalHostSourcePreparedEpisode=lastSourceStage.originalEpisode;',source_prepare)
            lobby_start=staging.split('boolean requestTwoPhoneFirstStageFromLobby(){',1)[1].split('/**',1)[0]
            self.assertLess(lobby_start.index('sourceStagePrepare.markTwoPhoneFirstStageOffered('),
                            lobby_start.index('lobbyFirstStageAwaitingSource=ticket;'))
            self.assertNotIn('originalHostSourcePreparedEpisode=',lobby_start)
            match=staging.split('void matchLobbyFirstStageSourceLocked(',1)[1].split('boolean observeOriginalStageIdentityFromGameThread(',1)[0]
            self.assertLess(match.index('progress.ticket.same(expected)'),match.index('originalHostSourcePreparedTicket=expected;'))
            self.assertIn('originalHostSourcePreparedEpisode=episode;',match)
            self.assertLess(match.index('progress.ticket.same(expected)'),
                            match.index('sourceStagePrepare.matchTwoPhoneFirstStageSource('))
            self.assertLess(match.index('sourceStagePrepare.matchTwoPhoneFirstStageSource('),
                            match.index('originalHostSourcePreparedTicket=expected;'))
            self.assertEqual(staging.count('matchLobbyFirstStageSourceLocked(episode,level,stage);'),2)
            host_unload=staging.split('boolean retireOriginalHostUnloadFromGameThread(',1)[1].split('/**',1)[0]
            self.assertIn('originalHostSourcePreparedEpisode==episode?',host_unload)
            self.assertLess(host_unload.index('current.same(prepared)'),host_unload.index('host.cancelStoryIfCurrent(current)'))
            self.assertIn('retiredOriginalSceneEpisode=episode;',host_unload)
            self.assertIn('ORIGINAL_HOST_STAGE_TLS_PREPARE_QUEUED_NOT_SCENE_READY',
                (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            self.assertIn('hostHumanPoses.acceptAuthenticated(',staging)
            self.assertIn('hostHumanPoses.acceptAuthenticated(exact,sample.playerSlot,',staging)
            drain=staging.split('private java.util.List<RoomTls.Server.TrustedInput> drainHumanInputsLocked(',1)[1].split('/**',1)[0]
            self.assertIn('if(expected==null){',drain)
            self.assertLess(drain.index('}else if(originalHostInputScopeCurrentLocked(exact)){'),
                            drain.index('hostHumanPoses.acceptOrStageAuthenticated(exact,sample.playerSlot,'))
            self.assertEqual(drain.count('sample.value,System.nanoTime(),sample.receivedAtMs);'),2)
            self.assertNotIn('final long now=System.nanoTime();',drain)
            self.assertLess(staging.index('hostHumanPoses.reconcileOriginalGuestFeet(exact,'),
                            staging.index('hostHumanPoses.applyStagedAuthenticated(exact,System::nanoTime);'))
            self.assertLess(staging.index('hostHumanPoses.applyStagedAuthenticated(exact,System::nanoTime);'),
                            staging.index('hostHumanPoses.remotePosesAtNs(exact,System.nanoTime())'))
            tls=(root/'app/src/main/java/com/racas/black/coop/RoomTls.java').read_text(encoding='utf-8')
            self.assertIn('cameraReceiptFresh(p.latestEyeAtNs,at)',tls)
            self.assertIn('receivedAtNs>0&&atNs>=receivedAtNs&&',tls)
            host_frontend=tls.split('int[] firstStageFrontendPlan(){',1)[1].split('/** A false hostSceneLoaded()',1)[0]
            guest_frontend=tls.split('int[] pendingFrontendPlan(boolean firstStageOnly){',1)[1].split('/**',1)[0]
            self.assertIn('synchronized(lock){',host_frontend)
            self.assertIn('packPendingFrontendPlan(story,storyCommitted,snapshot(),true,true)',host_frontend)
            self.assertLess(host_frontend.index('(storyReadyMask&1)!=0'),host_frontend.index('packPendingFrontendPlan('))
            self.assertIn('synchronized(lifecycle){',guest_frontend)
            self.assertIn('packPendingFrontendPlan(story,storyCommitted,view,false,firstStageOnly)',guest_frontend)
            self.assertLess(guest_frontend.index('storyReadySent||readySourceRetired'),guest_frontend.index('packPendingFrontendPlan('))
            self.assertIn('if(story!=null&&storyCommitted){\n                            rejection=RoomWire.REJECT_ACTIVE_STORY;',tls)
            self.assertIn('if(peer==null){reject(out,rejection);return;}',tls)
            prepare_control=tls.split('public RoomStoryWire.Ticket prepareStory(',1)[1].split('RoomStoryWire.Ticket prepareStoryForRoster(',1)[0]
            commit_control=tls.split('private boolean maybeCommitStoryLocked()',1)[1].split('private void abortStoryLocked()',1)[0]
            object_control=tls.split('public boolean offerObjectEvent(',1)[1].split('boolean offerOriginalPartDepletion(',1)[0]
            self.assertLess(prepare_control.index('peer.dead.get()||peer.stopRequested||peer.outbound.remainingCapacity()<2'),
                            prepare_control.index('peer.outbound.offer(state('))
            self.assertLess(commit_control.index('peer.dead.get()||peer.stopRequested||peer.outbound.remainingCapacity()<1'),
                            commit_control.index('peer.outbound.offer(commit)'))
            self.assertLess(object_control.index('p.dead.get()||p.stopRequested||p.outbound.remainingCapacity()<1'),
                            object_control.index('p.outbound.offer(frame)'))
            self.assertIn('reason==RoomWire.REJECT_ACTIVE_STORY?"Mission in progress; join between missions":',staging)
            self.assertIn('new TrustedInput(peer.id,storySlots.get(peer.id),input,peer.latestInputAt)',tls)
            self.assertIn('at-peer.latestInputAt<=INPUT_FRESH_MS',tls)
            reader=tls.split('while(!closed&&!owned.dead.get()){',1)[1].split('if(++packets>10)',1)[0]
            self.assertLess(reader.index('byte[] frame=RoomWire.read(in);'),
                            reader.index('final long receivedAtNs=System.nanoTime();'))
            self.assertLess(reader.index('final long receivedAtNs=System.nanoTime();'),
                            reader.index('RoomWire.Packet p=RoomWire.decode(frame);'))
            self.assertLess(reader.index('final long receivedAtNs=System.nanoTime();'),
                            reader.index('synchronized(lock){'))
            self.assertIn('owned.latestInputAt=receivedAtNs/1_000_000L;',reader)
            self.assertIn('owned.latestEyeAtNs=receivedAtNs;',reader)
            self.assertNotIn('owned.latestInputAt=now()',reader)
            self.assertNotIn('owned.latestEyeAtNs=System.nanoTime()',reader)
            self.assertIn('sample.value,System.nanoTime(),sample.receivedAtMs)',drain)
            self.assertNotIn('sample.value,now,sample.receivedAtMs)',drain)
            self.assertIn('hostHumanPoses.remotePosesAtNs(exact,System.nanoTime())',staging)
            self.assertIn('allOtherHumanBodiesFromGameThread(true)',staging)
            render_source=staging.split('private int[] otherHumanPresentationFromGameThread(boolean named)',1)[1].split('private RoomStoryWire.Ticket originalOtherHumanBodyTicketLocked()',1)[0]
            self.assertLess(render_source.index('t=originalOtherHumanBodyTicketLocked()'),
                            render_source.index('poses=allOtherHumanBodiesFromGameThread(true)'))
            self.assertIn('if(!t.same(originalOtherHumanBodyTicketLocked())||',render_source)
            self.assertLess(render_source.index('if(named){'),
                            render_source.index('return t.same(originalOtherHumanBodyTicketLocked())&&'))
            self.assertLess(render_source.index('return t.same(originalOtherHumanBodyTicketLocked())&&'),
                            render_source.index('originalOtherHumanWorldTickCurrentLocked(t,poses[2],true)?frame:empty;'))
            legacy_bodies=staging.split('private RoomStoryWire.Ticket originalOtherHumanBodyTicketLocked()',1)[1].split('private int[] allOtherHumanBodiesFromGameThread(boolean presentation)',1)[0]
            self.assertIn('if(phase==Phase.JOINED)return originalGuestSourceTicketLocked();',legacy_bodies)
            self.assertIn('originalHostInputScopeCurrentLocked(ticket)?ticket:null',legacy_bodies)
            self.assertLess(legacy_bodies.index('before=originalOtherHumanBodyTicketLocked()'),
                            legacy_bodies.index('bodies=allOtherHumanBodiesFromGameThread(false)'))
            self.assertIn('!before.same(originalOtherHumanBodyTicketLocked())',legacy_bodies)
            self.assertLess(legacy_bodies.index('!before.same(originalOtherHumanBodyTicketLocked())'),
                            legacy_bodies.index('!originalOtherHumanWorldTickCurrentLocked(before,bodies[2],false)'))
            self.assertIn('phase==Phase.HOSTING?currentPublishedEyeWorld(ticket):',legacy_bodies)
            self.assertIn('phase==Phase.JOINED&&client!=null?client.worldSnapshot(ticket):null',legacy_bodies)
            self.assertIn('current!=null&&current.matches(ticket)&&current.tick==tick',legacy_bodies)
            self.assertIn('s.allOtherHumanBodiesFromGameThread()', 
                (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            self.assertIn('presentation?v.presentationFlags():v.flags',staging)
            self.assertIn('RoomWire.storySlot(current,current.self)',tls)
            retirement=tls.split('boolean discardPendingOriginalSource(',1)[1].split('boolean revokeOriginalObjectSource(',1)[0]
            self.assertIn('synchronized(lifecycle){',retirement)
            self.assertLess(retirement.index('!story.same(exact)'),retirement.index('readySourceRetired=true;'))
            ready_worker=tls.split('private void sendReadyFromNetworkWorker(',1)[1].split('public boolean offerOriginalCameraEye(',1)[0]
            self.assertLess(ready_worker.index('final int selected=readySelectionState(expected);'),ready_worker.index('synchronized(out)'))
            self.assertLess(ready_worker.index('synchronized(out)'),ready_worker.index('atOutput=readySelectionState(expected);'))
            self.assertLess(ready_worker.index('atOutput=readySelectionState(expected);'),ready_worker.index('if(atOutput>0)RoomWire.write(out,ready);'))
            self.assertIn('if(atOutput<=0)return;',ready_worker)
            self.assertIn('record("STORY_GUEST_RETIRED_READY_NOT_SELECTED");',ready_worker)
            self.assertIn('record("STORY_GUEST_RETIRED_READY_AT_OUTPUT");',ready_worker)
            ready_selection=ready_worker.split('private int readySelectionState(',1)[1]
            self.assertIn('synchronized(lifecycle){',ready_selection)
            self.assertIn('!story.same(expected)',ready_selection)
            self.assertIn('!storyReadySent||storyCommitted||state==null',ready_selection)
            self.assertIn('!MessageDigest.isEqual(state.session,expected.session())',ready_selection)
            self.assertIn('if(slot<2||slot>4||!expected.includes(slot))return 0;',ready_selection)
            self.assertIn('return readySourceRetired?-1:1;',ready_selection)
            motion_authority=tls.split('boolean motionFrameCurrentForWrite(',1)[1].split('private void writeInputs()',1)[0]
            self.assertIn('synchronized(lifecycle){',motion_authority)
            self.assertIn('if(readySourceRetired||!currentCanonicalTicketLocked(ticket))return false;',motion_authority)
            motion_worker=tls.split('private void writeInputs()',1)[1].split('public String failure()',1)[0]
            self.assertLess(motion_worker.index('selector.next('),motion_worker.index('motionFrameCurrentForWrite(packet)'))
            self.assertLess(motion_worker.index('motionFrameCurrentForWrite(packet)'),motion_worker.index('synchronized(out)'))
            self.assertLess(motion_worker.index('synchronized(out)'),motion_worker.index('synchronized(lifecycle){'))
            self.assertLess(motion_worker.index('synchronized(lifecycle){'),motion_worker.index('eligible=motionFrameCurrentForWrite(packet);'))
            self.assertLess(motion_worker.index('eligible=motionFrameCurrentForWrite(packet);'),motion_worker.index('superseded=eligible&&(camera?'))
            self.assertIn('RoomCameraEyeWire.parse(packet).sequence<lastQueuedEyeSequence:',motion_worker)
            self.assertIn('RoomHumanInputWire.parse(packet).sequence<lastQueuedInputSequence);',motion_worker)
            self.assertLess(motion_worker.index('superseded=eligible&&(camera?'),motion_worker.index('expired=eligible&&!superseded&&!queued.freshAt(System.nanoTime());'))
            self.assertLess(motion_worker.index('expired=eligible&&!superseded&&!queued.freshAt(System.nanoTime());'),motion_worker.index('if(eligible&&!superseded&&!expired)RoomWire.write(out,frame);'))
            self.assertIn('if(!eligible){',motion_worker)
            self.assertIn('record("GUEST_INPUT_SUPERSEDED_AT_OUTPUT");',motion_worker)
            self.assertIn('record("GUEST_CAMERA_SUPERSEDED_AT_OUTPUT");',motion_worker)
            self.assertIn('record("GUEST_MOTION_REVOKED_AT_OUTPUT");',motion_worker)
            self.assertIn('return offerHumanInput(expected,seq,x,y,yaw,lookX,lookY,fire,jump,null);',tls)
            self.assertIn('return expected!=null&&offerHumanInput(expected,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs);',tls)
            self.assertIn('return offerOriginalCameraEye(expected,sequence,x,y,z,bx,by,bz,yaw,null);',tls)
            self.assertIn('return expected!=null&&offerOriginalCameraEye(expected,sequence,x,y,z,bx,by,bz,yaw,sourceAtNs);',tls)
            camera_offer=tls.split('private boolean offerOriginalCameraEye(RoomStoryWire.Ticket expected,',1)[1].split('/** Only the RoomSession',1)[0]
            self.assertIn('sourceAtNs==null?checkedAt:sourceAtNs,true',camera_offer)
            self.assertLess(camera_offer.index('RoomCameraEyeWire.encode(ticket,'),camera_offer.index('final long checkedAt=System.nanoTime();'))
            self.assertLess(camera_offer.index('if(!publication.freshAt(checkedAt))return false;'),camera_offer.index('lastQueuedEyeSequence=sequence;'))
            self.assertLess(camera_offer.index('lastQueuedEyeSequence=sequence;'),camera_offer.index('cameraFrames.clear();'))
            self.assertLess(camera_offer.index('cameraFrames.clear();'),camera_offer.index('cameraFrames.offer(publication)'))
            input_offer=tls.split('private boolean offerHumanInput(RoomStoryWire.Ticket expected,',1)[1].split('boolean motionFrameCurrentForWrite(',1)[0]
            self.assertIn('sourceAtNs==null?checkedAt:sourceAtNs,false',input_offer)
            self.assertLess(input_offer.index('RoomHumanInputWire.encode(ticket,'),input_offer.index('final long checkedAt=System.nanoTime();'))
            self.assertLess(input_offer.index('if(!publication.freshAt(checkedAt))return false;'),input_offer.index('lastQueuedInputSequence=seq;'))
            self.assertLess(input_offer.index('lastQueuedInputSequence=seq;'),input_offer.index('inputFrames.clear();'))
            self.assertLess(input_offer.index('inputFrames.clear();'),input_offer.index('inputFrames.offer(publication)'))
            for motion_offer in (camera_offer,input_offer):
                self.assertIn('synchronized(lifecycle){',motion_offer)
                self.assertIn('closed.get()||readySourceRetired||!storyCommitted',motion_offer)
            self.assertIn('story=incoming;storyReadySent=false;storyCommitted=false;\n                                readySourceRetired=false;',tls)
            self.assertIn('host.prepareStoryForRoster(0,1,epoch,current.revision)',staging)
            self.assertIn('if(!dead.get()&&!offerHostHeartbeat(lock,outbound,data))stop();',tls)
            self.assertIn('synchronized(monitor){return outbound.offer(frame);}',tls)
            self.assertIn('synchronized(monitor){return outbound.isEmpty()?latest.getAndSet(null):null;}',tls)
            world_writer=tls.split('owned.writer=thread(()->{',1)[1].split('// A bounded data cycle',1)[0]
            self.assertIn('synchronized(lock){',world_writer)
            self.assertLess(world_writer.index('revision!=story.rosterRevision'),world_writer.index('takeHostWorldFrame(lock,owned.outbound,owned.latestWorldFrame)'))
            self.assertLess(world_writer.index('takeHostWorldFrame(lock,owned.outbound,owned.latestWorldFrame)'),world_writer.index('world.freshAt(System.nanoTime())'))
            self.assertLess(world_writer.index('world.freshAt(System.nanoTime())'),world_writer.index('RoomWire.write(out,world.frame)'))
            world_offer=tls.split('private RoomWorldSnapshotWire.Snapshot queueWorldSnapshot(RoomStoryWire.Ticket expected,int tick,',1)[1].split('// A real ORIGINAL host-source sample:',1)[0]
            self.assertIn('return expected==null?null:queueWorldSnapshot(expected,tick,avatars,sourceAtNs);',tls)
            self.assertIn('return queueWorldSnapshot(expected,tick,avatars,null)!=null;',tls)
            self.assertLess(world_offer.index('peer.outbound.worldPublished();'),world_offer.index('return snap;'))
            self.assertIn('sourceAtNs==null?checkedAt:sourceAtNs',world_offer)
            self.assertLess(world_offer.index('RoomWorldSnapshotWire.encode(snap)'),world_offer.index('final long checkedAt=System.nanoTime();'))
            self.assertLess(world_offer.index('if(!publication.freshAt(checkedAt))return null;'),world_offer.index('lastWorldSnapshotTick=tick;'))
            self.assertLess(world_offer.index('lastWorldSnapshotTick=tick;'),world_offer.index('peer.latestWorldFrame.set(publication);'))
            self.assertLess(world_offer.index('peer.latestWorldFrame.set(publication);'),
                            world_offer.index('peer.outbound.worldPublished();'))
            self.assertLess(world_writer.index('owned.outbound.awaitControl(owned.latestWorldFrame,20)'),
                            world_writer.index('synchronized(lock){'))
            self.assertNotIn('owned.latestWorldFrame.getAndSet(null)',world_writer)
            self.assertIn('owned.send(RoomWire.pulse(RoomWire.PONG,sequence));',tls)
            roster_admission=tls.split('RoomStoryWire.Ticket prepareStoryForRoster(',1)[1].split('/** Stage unload',1)[0]
            self.assertIn('synchronized(lock){',roster_admission)
            self.assertLess(roster_admission.index('expectedRevision<=0||revision!=expectedRevision'),roster_admission.index('return prepareStory(mission,stage,epoch);'))
            self.assertIn('if(ticket!=null)host.cancelStoryIfCurrent(ticket);',staging)
            direct=tls.split('worldSnapshot(RoomStoryWire.Ticket expected){',1)[1].split('private boolean matchesWorldLocked',1)[0]
            self.assertIn('synchronized(lifecycle){\n                return matchesWorldLocked(expected)&&worldRemainingMs(lastWorldSnapshotAt,now())>=0\n                    ?worldSnapshot:null;',direct)
            self.assertNotIn('worldReceived(',direct)
            self.assertIn('private boolean matchesWorldLocked(RoomStoryWire.Ticket expected){\n            return currentCanonicalTicketLocked(expected)&&worldSnapshot!=null&&\n                worldSnapshot.matches(expected);',tls)
            self.assertIn("selectWorld(RoomStoryWire.Ticket expected){\n            synchronized(lifecycle){\n                if(!matchesWorldLocked(expected))return null;\n                long at=now();\n                int remaining=worldRemainingMs(lastWorldSnapshotAt,at);\n                if(remaining>=0)return new WorldReceived(worldSnapshot,remaining,lastWorldSnapshotAt);",tls)
            self.assertIn("return selected==EXPIRED_WORLD?null:selected;",tls)
            self.assertIn('npcWorld(RoomStoryWire.Ticket expected){\n            NpcReceived value=npcReceived(expected);',tls)
            self.assertIn('return expected!=null&&offerNpcWorld(expected,tick,npcs,null);',tls)
            self.assertIn('return expected!=null&&offerNpcWorld(expected,tick,npcs,sourceAtNs);',tls)
            npc_selector=tls.split('private NpcPart selectNpcPartLocked(',1)[1].split('static final class ObjectivePublication',1)[0]
            objective_offer=tls.split('private boolean offerObjectiveSnapshot(RoomStoryWire.Ticket exact,',1)[1].split('/** Host-only',1)[0]
            self.assertIn('return offerObjectiveSnapshot(exact,sequence,records,null);',tls)
            self.assertIn('return offerObjectiveSnapshot(exact,sequence,records,sourceAtNs);',tls)
            self.assertLess(objective_offer.index('RoomObjectiveChunks.encode(story,sequence,records)'),objective_offer.index('final long checkedAt=objectiveClock.getAsLong();'))
            self.assertIn('sourceAtNs==null?checkedAt:sourceAtNs',objective_offer)
            self.assertLess(objective_offer.index('if(!publication.freshAt(checkedAt))return false;'),objective_offer.index('lastObjectiveSequence=sequence;'))
            self.assertLess(objective_offer.index('lastObjectiveSequence=sequence;'),objective_offer.index('p.objective=publication;p.objectivePart=0;'))
            self.assertIn('p.objective.freshAt(checkedAt)&&',objective_offer)
            self.assertNotIn('p.objective.freshAt(publication.publishedAtNs)',objective_offer)
            self.assertIn('static final int OBJECTIVE_PARTS_PER_CYCLE=8;',tls)
            objective_writer=tls.split('for(int objectivePartInCycle=0;',1)[1].split('}catch(IOException e){owned.stop();}',1)[0]
            self.assertIn('objectivePartInCycle<OBJECTIVE_PARTS_PER_CYCLE;',objective_writer)
            self.assertLess(objective_writer.index('synchronized(lock){'),
                            objective_writer.index('owned.outbound.isEmpty()'))
            self.assertLess(objective_writer.index('owned.outbound.isEmpty()'),
                            objective_writer.index('selectedObjective=publication;'))
            self.assertIn('if(objectiveFrame==null)break;',objective_writer)
            self.assertIn('OBJECTIVE_HOST_BOUNDED_BURST_SENT',objective_writer)
            self.assertLess(objective_writer.index('selectedObjective=publication;'),
                            objective_writer.index('!selectedObjective.freshAt(objectiveClock.getAsLong())'))
            self.assertLess(objective_writer.index('!selectedObjective.freshAt(objectiveClock.getAsLong())'),
                            objective_writer.index('RoomWire.write(out,objectiveFrame);'))
            self.assertIn('if(owned.objective==selectedObjective)',objective_writer)
            self.assertIn('new Server(ctx,bind,port,host,room,System::nanoTime)',tls)
            self.assertIn('new NpcPart(pending,true)',npc_selector)
            self.assertIn('new NpcPart(latest,false)',npc_selector)
            npc_writer=tls.split('for(int part=0;part<2;part++){',1)[1].split('byte[] objectiveFrame=null;',1)[0]
            self.assertLess(npc_writer.index('selected=selectNpcPartLocked('),npc_writer.index('selected.publication.freshAt(System.nanoTime())'))
            self.assertLess(npc_writer.index('selected.publication.freshAt(System.nanoTime())'),npc_writer.index('RoomWire.write(out,selected.frame)'))
            self.assertIn('if(owned.npcContinuation==selected.publication)',npc_writer)
            self.assertIn('break; // leave the objective lane eligible',npc_writer)
            npc_offer=tls.split('private boolean offerNpcWorld(RoomStoryWire.Ticket expected,',1)[1].split('/**',1)[0]
            self.assertIn('synchronized(lock){',npc_offer)
            self.assertLess(npc_offer.index('(expected!=null&&!story.same(expected))'),npc_offer.index('RoomNpcWorldWire.split(story,tick,npcs)'))
            self.assertLess(npc_offer.index('RoomNpcWorldWire.encode(chunks.get(1))'),npc_offer.index('final long checkedAt=System.nanoTime();'))
            self.assertIn('sourceAtNs==null?checkedAt:sourceAtNs',npc_offer)
            self.assertLess(npc_offer.index('if(!publication.freshAt(checkedAt))return false;'),npc_offer.index('lastNpcSnapshotTick=tick;'))
            self.assertLess(npc_offer.index('lastNpcSnapshotTick=tick;'),npc_offer.index('p.latestNpc=publication;'))
            npc_producer=staging.split('public boolean publishScopedOriginalHostNpcWorldFromGameThread(',1)[1].split('/**',1)[0]
            self.assertIn('originalHostObjectTicketLocked(originalEpisode)',npc_producer)
            self.assertIn('t.mission!=level||t.stage!=stage',npc_producer)
            self.assertLess(npc_producer.index('!java.util.Arrays.equals(expected,originalHostPropTicketValues(t))'),
                            npc_producer.index('offerOriginalNpcWorldLocked(t,npcs,sourceAtNs)'))
            npc_offer_locked=staging.split('private boolean offerOriginalNpcWorldLocked(',1)[1].split('/**',1)[0]
            self.assertLess(npc_offer_locked.index('host.offerOriginalNpcWorld(t,hostNpcTick+1,npcs,sourceAtNs)'),
                            npc_offer_locked.index('hostNpcTick++'))
            self.assertIn('npcReceived(RoomStoryWire.Ticket expected){\n            synchronized(lifecycle){\n                int remaining=npcRemainingMs(lastNpcAt,now());',tls)
            self.assertIn('currentCanonicalTicketLocked(expected)&&npcWorld!=null&&\n                    npcWorld.matches(expected)&&remaining>=0?\n                    new NpcReceived(npcWorld,remaining,lastNpcAt):null;',tls)
            npc_reader=tls.split('if(packet.type==RoomWire.NPC_WORLD){',1)[1].split('if(packet.type!=RoomWire.ROSTER)',1)[0]
            self.assertIn('synchronized(lifecycle){',npc_reader)
            self.assertLess(npc_reader.index('if(part.tick<=lastNpcTick)continue;'),npc_reader.index('npcAssembly.accept(part,receivedAtMs)'))
            self.assertNotIn('npcAssembly.accept(part,now())',npc_reader)
            guest_reader=tls.split('private void receive(){',1)[1].split('public void close(){',1)[0]
            self.assertLess(guest_reader.index('byte[] frame=RoomWire.read(in);'),
                            guest_reader.index('final long receivedAtMs=now();'))
            self.assertLess(guest_reader.index('final long receivedAtMs=now();'),
                            guest_reader.index('RoomWire.Packet packet=RoomWire.decode(frame);'))
            self.assertLess(guest_reader.index('final long receivedAtMs=now();'),
                            guest_reader.index('synchronized(lifecycle){'))
            human_reader=guest_reader.split('if(packet.type==RoomWire.WORLD_SNAPSHOT){',1)[1].split('if(packet.type==RoomWire.OBJECT_EVENT){',1)[0]
            self.assertIn('lastWorldSnapshotAt=receivedAtMs;',human_reader)
            self.assertNotIn('lastWorldSnapshotAt=now()',human_reader)
            self.assertIn('lastNpcAt=completed.firstReceivedAtMs;',npc_reader)
            self.assertIn('if(pending!=null&&part.tick<=pending.tick)return null;',tls)
            self.assertEqual(tls.count('npcWorld=null;npcAssembly.clear();lastNpcTick=0;lastNpcAt=0;'),4)
            self.assertIn("RoomTls.Client.WorldReceived received=client.worldReceived(before);",staging)
            self.assertIn("RoomGuestHostWorldSource.pack(before,received.world,roster)",staging)
            self.assertIn("timed[timed.length-1]=received.remainingMs;",staging)
            self.assertNotIn('client.worldSnapshot(before)',staging)
            self.assertIn('RoomTls.Client.NpcReceived received=client.npcReceived(before);',staging)
            self.assertIn('if(received==null||!received.world.matches(before))return empty;',staging)
            self.assertIn('new int[4+source.npcs.size()*6]',staging)
            self.assertIn('frame[frame.length-1]=received.remainingMs;',staging)
            self.assertNotIn('client.npcWorld(before)',staging)
            self.assertIn('client.worldReceivedCurrent(before,received)?frame:empty;',staging)
            self.assertIn('client.npcReceivedCurrent(before,received)?scoped:empty;',staging)
            self.assertIn('selected!=null&&matchesWorldLocked(expected)&&worldSnapshot==selected.world&&',tls)
            self.assertIn('lastWorldSnapshotAt==selected.receivedAtMs&&worldRemainingMs(lastWorldSnapshotAt,now())>=0',tls)
            self.assertIn('npcWorld==selected.world&&npcWorld.matches(expected)',tls)
            self.assertIn('lastNpcAt==selected.receivedAtMs&&npcRemainingMs(lastNpcAt,now())>=0',tls)
            self.assertEqual(staging.count('client.worldSnapshot(t)'),1)
            self.assertEqual(staging.count('client.selectWorld(t)'),1)
            self.assertIn('numbers[2]=selfSlot', (root/'app/src/main/java/com/racas/black/coop/RoomGuestHostWorldSource.java').read_text(encoding='utf-8'))
            self.assertIn('frame[at]=trusted.playerSlot', (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            self.assertNotIn('new RoomWorldSnapshotWire.Avatar(item.peerId,',staging)
            kinematics=(root/'app/src/main/java/com/racas/black/coop/RoomHostHumanKinematics.java').read_text(encoding='utf-8')
            self.assertIn('final class RoomHostHumanKinematics',kinematics)
            pending=kinematics.split('boolean acceptOrStageAuthenticated(',1)[1].split('void applyStagedAuthenticated(',1)[0]
            self.assertLess(pending.index('RoomTls.remainingInputFreshMs(receivedAtMs,nowNs/1_000_000L)<0'),
                            pending.index('stagedInputs[peer]=new StagedInput(input,receivedAtMs);'))
            self.assertIn('input.sequence<=old.value.sequence',pending)
            self.assertIn('receivedAtMs<old.receivedAtMs',pending)
            staged_apply=kinematics.split('void applyStagedAuthenticated(RoomStoryWire.Ticket current,LongSupplier clock)',1)[1].split('/**',1)[0]
            self.assertIn('!sameOwner()||!seeded||!scope(current)||clock==null',staged_apply)
            self.assertLess(staged_apply.index('stagedInputs[id]=null;'),
                            staged_apply.index('acceptAuthenticated(current,id,sample.value,clock.getAsLong(),sample.receivedAtMs);'))
            self.assertLess(staged_apply.index('for(int id=2;id<=4;id++)'),staged_apply.index('clock.getAsLong()'))
            self.assertIn('if(sample!=null)',staged_apply)
            feet_reconcile=kinematics.split('boolean reconcileOriginalGuestFeet(',1)[1].split('List<RoomWorldSnapshotWire.Avatar> remotePoses(',1)[0]
            self.assertIn('if((double)moveX*moveX+(double)moveY*moveY+(double)moveZ*moveZ>maxStep*maxStep){',feet_reconcile)
            self.assertIn('moveX=(long)stepX;moveY=(long)stepY;moveZ=(long)stepZ;',feet_reconcile)
            self.assertLess(feet_reconcile.index('!RoomTls.cameraReceiptFresh(receivedAtNs,nowNs)'),feet_reconcile.index('p.x=(int)nx'))
            self.assertLess(feet_reconcile.index('!RoomTls.cameraReceiptFresh(receivedAtNs,nowNs)'),feet_reconcile.index('p.lastSourceSeq=sample.sequence'))
            self.assertIn('MAX_STEP_CM',kinematics)
            self.assertIn('while(lastGuest>1&&!ticket.includes(lastGuest))--lastGuest;',kinematics)
            self.assertIn('final int direction=(long)x+(long)(lastGuest-1)*OFFSET_CM>MAX_CM?-1:1;',kinematics)
            self.assertIn('long proposedX=(long)x+(long)direction*(id-1)*OFFSET_CM;',kinematics)
            self.assertIn('RoomTls.remainingInputFreshMs(receivedAtMs,nowNs/1_000_000L)<0',kinematics)
            self.assertIn('receivedAtMs<p.lastInputReceivedAtMs',kinematics)
            self.assertIn('long dtMs=p.sequence==0?25L:receivedAtMs-p.lastInputReceivedAtMs;',kinematics)
            self.assertIn('dtMs=Math.min(50L,dtMs);',kinematics)
            self.assertNotIn('lastInputNs',kinematics)
            self.assertIn('p.lastInputReceivedAtMs=receivedAtMs;',kinematics)
            self.assertIn('nowMs-p.lastInputReceivedAtMs<=RoomTls.INPUT_FRESH_MS',kinematics)
            self.assertIn('p.yaw,fresh?p.flags:0',kinematics)
            self.assertIn('return (int)Math.max(-MAX_CM,Math.min(MAX_CM,proposed));',kinematics)
            self.assertIn('if(proposed!=bounded||(bounded==MAX_CM&&remainder>0)||',kinematics)
            self.assertIn('(bounded== -MAX_CM&&remainder<0))return 0.0;',kinematics)
            self.assertIn('final double previewX=dx/norm*step+(p.sourceActive?0.0:p.previewRemainderX);',kinematics)
            self.assertIn('final double previewZ=dz/norm*step+(p.sourceActive?0.0:p.previewRemainderZ);',kinematics)
            self.assertIn('if(!p.sourceActive){\n            p.x=boundPreviewAxis(nx);p.z=boundPreviewAxis(nz);p.yaw=input.yaw;\n            p.previewRemainderX=boundPreviewRemainder(nx,p.x,previewX-vx);\n            p.previewRemainderZ=boundPreviewRemainder(nz,p.z,previewZ-vz);\n        }',kinematics)
            preview=kinematics.split('boolean acceptAuthenticated(',1)[1].split('boolean reconcileOriginalGuestFeet(',1)[0]
            self.assertLess(preview.index('input.sequence<=p.sequence'),preview.index('p.previewRemainderX=boundPreviewRemainder('))
            self.assertLess(preview.index('p.previewRemainderZ=boundPreviewRemainder('),preview.index('p.flags=(input.fire?1:0)|(input.jump?2:0);'))
            self.assertNotIn('if(!p.sourceActive&&(nx< -MAX_CM',preview)
            self.assertIn('p.yaw=sample.yawCentiDeg;',kinematics)
            self.assertNotIn('CallGuest(',kinematics)
            self.assertIn('WORLD_LOCAL_PLAYER_UPDATE_SEEN',java)
            self.assertIn('WORLD_POINTER_CHANGED_UNVERIFIED',java)
            self.assertIn('WORLD_MISSION_LAUNCH_ATTEMPT',java)
            self.assertIn('ORIGINAL_LAUNCH_DIFFICULTY_BLACK_OPS_NOT_MISSION',java)
            self.assertIn('ORIGINAL_LAUNCH_DIFFICULTY_UNAVAILABLE',java)
            self.assertIn('RoomAppRooms.originalLevelResourceHintFromGameThread(code - 30)',java)
            self.assertIn('ORIGINAL_NON_FRONTEND_PLAYER_STABLE_UNVERIFIED_MISSION',java)
            for safe in ('GPU_V36_DECL_CANDIDATE',
                         'GPU_V36_SLOT12_PACKED_DECL','GPU_V36_SLOT16_PACKED_DECL',
                         'GPU_V36_SLOT20_PACKED_DECL','GPU_V36_SLOT24_NORMPACK_DECL',
                         'GPU_V36_SLOT28_FLOAT2_DECL',
                         'GPU_V36_BOUND_INDEXED_DRAW',
                         'GPU_V36_BOUND_ARRAY_DRAW',
                         'GPU_V36_BOUND_SAME_STREAM_12_20'):
                self.assertIn(safe,java)
            self.assertIn('RoomAppRooms.shutdown()',java)
            overlay=(root/'app/src/main/java/com/racas/black/coop/RoomOverlay.java').read_text(encoding='utf-8')
            self.assertIn('RoomAppRooms.obtain()',overlay)
            self.assertIn('session.firstStageStartStatusFromLobby()',overlay)
            self.assertIn('startStatus==RoomSession.FirstStageStartStatus.AVAILABLE',overlay)
            self.assertIn('firstStageStartLabel(startStatus)',overlay)
            self.assertIn('firstStageStartStatusLocked(current)!=FirstStageStartStatus.AVAILABLE',lobby_start)
            self.assertIn('RoomScanGate.shouldAutoScan(',overlay)
            self.assertIn('HOST_BLOCKED_ALREADY_ACTIVE',overlay)
            scan_gate=(root/'app/src/main/java/com/racas/black/coop/RoomScanGate.java').read_text(encoding='utf-8')
            self.assertIn('phase==RoomSession.Phase.IDLE || phase==RoomSession.Phase.ERROR',scan_gate)
            self.assertIn('RoomPresence.scan(',overlay)
            join=overlay.split('private void join(String address,RoomPresence.Peer peer){',1)[1].split('private void scan()',1)[0]
            self.assertIn('cancelScan.set(true);',join)
            self.assertIn('displayedScan=null;\n            results.removeAllViews();\n            nextScan=0;',join)
            self.assertIn('if(displayedScan==cancelled&&!closed&&tab==-103)join(target,peer);',overlay)
            self.assertIn('RoomDiagnostics.event(route.routeEvent(networkError?lastRoute:null));',join)
            self.assertIn('dialog.setOnDismissListener',overlay)
            self.assertIn('shouldDismissGuestOnAuthenticatedFirstStage(',overlay)
            self.assertIn('MENU_GUEST_FIRST_STAGE_AUTO_DISMISSED',overlay)
            self.assertIn('shouldDismissGuestOnNewFirstStage(state.phase,story,state.roster,storyAtOpen)',overlay)
            self.assertIn('!story.committed&&story.ticket!=null',overlay)
            self.assertIn('!story.ticket.same(atOpen)',overlay)
            initial_dismiss=overlay.split('static boolean shouldDismissGuestOnNewFirstStage(',1)[1].split('// Only the authenticated',1)[0]
            self.assertIn('!story.guestReadyQueued&&!story.guestReadyRetired',initial_dismiss)
            self.assertIn('if(!story.committed&&t.mission==0&&t.stage==1)',overlay)
            self.assertIn('تقاعد المصدر المحلي للمرحلة الأولى',overlay)
            self.assertIn('dialog.dismiss();\n                return;',overlay)
            self.assertNotIn('session.stop();\n                dialog.dismiss();',overlay)
            self.assertNotIn('HOST_VERIFIED',overlay)
            self.assertNotIn('guestPin',overlay)
            self.assertNotIn('hostPin',overlay)
            self.assertIn('RoomAppRooms.attach(this)',java)
            self.assertNotIn('new Intent(this, com.racas.black.coop.RoomLobbyActivity.class)',java)
            self.assertIn('RoomOverlay.show(this,row)',java)
            shots=(root/'app/src/main/java/com/racas/black/coop/RoomGameShots.java').read_text(encoding='utf-8')
            self.assertIn('RoomGameShots.addControl(activity,session,statusPanel)',overlay)
            self.assertIn('RoomGameShots.stop(this);',java)
            self.assertIn('PixelCopy.request(surface,',shots)
            self.assertIn('activity.hasWindowFocus()',shots)
            self.assertIn('session.storyStatus().ticket',shots)
            self.assertIn('MediaStore.MediaColumns.IS_PENDING',shots)
            self.assertNotIn('PixelCopy.request(activity.getWindow()',shots)
            self.assertNotIn('java.net',shots)
            diagnostics=(root/'app/src/main/java/com/racas/black/coop/RoomDiagnostics.java').read_text(encoding='utf-8')
            self.assertIn('coop_room_events.log',diagnostics)
            self.assertNotIn('RoomLobbyActivity.java',str(modified))
            self.assertIn('LAN / VPN', (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            ui=(root/'src/game/options_menu.cpp').read_text(encoding='utf-8')
            self.assertIn('blackcoop::OpenAndroidLobby(row->id)',ui)
            self.assertIn('blackcoop::AndroidRoomRow(-104)',ui)
            self.assertIn('g_room_route.Take(blackcoop::Page::Options)',ui)
            self.assertNotIn('case -102: return "NOT AVAILABLE";',ui)
            header=(root/'src/coop/room_net_ui.hpp').read_text(encoding='utf-8')
            self.assertIn('std::chrono::milliseconds(500)',header)
            self.assertIn('SDL_GetAndroidJNIEnv()',header)
            # A sampled local game-player update is not proof of an actually
            # loaded campaign stage. Source-only witness; never sends READY.
            native=(root/'src/game/cheats.cpp').read_text(encoding='utf-8')
            camera_hook=(root/'src/game/hooks.cpp').read_text(encoding='utf-8')
            self.assertIn('X86_FUNC(sub_0002B830)',camera_hook)
            self.assertEqual(camera_hook.count('__imp__sub_0002B830(ctx,base);'),1)
            self.assertIn('kernel::R32(ctx.esp+8u)',camera_hook)
            self.assertIn('ObserveOriginalWorldCameraAfterBegin(sourceRwCamera,ctx.eax)',camera_hook)
            self.assertTrue((root/'src/coop/room_original_world_camera_witness.hpp').is_file())
            witness=(root/'src/coop/room_original_world_camera_witness.hpp').read_text(encoding='utf-8')
            self.assertNotIn('kernel::W32',witness)
            self.assertNotIn('CallGuest(',witness)
            self.assertNotIn('SubmitModPlaceholder',witness)
            self.assertIn('d3d::State()',witness)
            self.assertIn('d3d::Lock()',witness)

            self.assertIn('blackcoop::ObserveLocalWorldTick(R32(kWorld))',native)
            self.assertIn('blackcoop::ObserveOriginalPlayerEye(me)',native)
            self.assertIn('blackcoop::ObserveOriginalHostInputTick(me)',native)
            self.assertIn('#include "coop/room_original_trusted_input_witness.hpp"',native)
            self.assertIn('#include "coop/room_original_eye_witness.hpp"',native)
            # Header must be compiled by Android's actual game source.
            # Staging alone is insufficient: compile-only inclusion proves
            # SDK types coexist without invoking an original guest actor.
            self.assertIn('#include "coop/room_original_host_player_storage_kernel.hpp"',native)
            self.assertIn('#include "coop/room_original_host_player_shadow_plan.hpp"',native)
            shadow=(root/'src/coop/room_original_host_player_shadow_plan.hpp').read_text(encoding='utf-8')
            self.assertIn('class OriginalHostPlayerShadowPlan final',shadow)
            self.assertIn('!io.CopyGuest(',shadow)
            self.assertNotIn('kernel::W32',shadow)
            self.assertNotIn('CallGuest(',shadow)
            storage=(root/'src/coop/room_original_host_player_storage_kernel.hpp').read_text(encoding='utf-8')
            proxy=(root/'src/coop/room_original_host_proxy_engine.hpp').read_text(encoding='utf-8')
            kernel=(root/'src/coop/room_original_host_proxy_kernel.hpp').read_text(encoding='utf-8')
            self.assertIn('bool OwnsActor(uint32_t address,uint32_t size)',storage)
            self.assertIn('!io.OwnsActor(b.actor,0x900)',proxy)
            self.assertIn('OriginalProxySceneLedger',proxy)
            self.assertIn('bool OwnsActor(uint32_t,uint32_t)',kernel)
            self.assertNotIn('OriginalHostProxyEngine()=default;',proxy)
            eye=(root/'src/coop/room_original_eye_witness.hpp').read_text(encoding='utf-8')
            self.assertEqual(eye,(pathlib.Path(__file__).parent/
                'room_network/room_original_eye_witness.hpp').read_text(encoding='utf-8'))
            diagnostic=eye.split('const uint32_t gateMask=',1)[1].split(
                'OriginalModHumanScenes().Observe',1)[0]
            self.assertIn('#include "core/log.h"',eye)
            self.assertIn('while(reports<16u)',diagnostic)
            self.assertEqual(diagnostic.count('LOGR('),1)
            self.assertIn('LOGR("OriginalSceneGate mask=%u",static_cast<unsigned>(gateMask));',
                          diagnostic)
            for forbidden in ('Observe(', 'ConfirmMatched(', 'SendSafeWorldCodeToAndroid',
                              'kernel::', 'JNI', '%s', '%p', '%f'):
                self.assertNotIn(forbidden,diagnostic)
            for bit in range(1,13):
                self.assertIn('1u<<'+str(bit)+':0u',diagnostic)
            contract=(root/'src/coop/room_original_eye_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('kernel::G<float>(original_player+0x100)',eye)
            self.assertIn('kernel::G<float>(original_player+0x104)',eye)
            self.assertIn('kernel::G<float>(original_player+0x108)',eye)
            self.assertIn('kernel::G<float>(original_player+0xA0)',eye)
            self.assertIn('kernel::G<float>(original_player+0xA4)',eye)
            self.assertIn('kernel::G<float>(original_player+0xA8)',eye)
            self.assertIn('QuantizeOriginalBodyFeet(',eye)
            self.assertIn('"coopRecordOriginalPlayerEye","(IIIIIIIIIIIZI)V"',eye)
            self.assertIn('static_cast<jboolean>(eyeSourceQualified&&padShaped)',eye)
            self.assertLess(eye.index('const bool padShaped=sceneQualified&&'),
                            eye.index('ConfirmOriginalEyePublication(sceneQualified,'))
            self.assertIn('static_cast<jint>(eyeSourceQualified?coreEpisode:0u)',eye)
            self.assertIn('static_cast<jint>(eyeSourceQualified?coreLevel:-1)',eye)
            self.assertIn('static_cast<jint>(eyeSourceQualified?coreStage:-1)',eye)
            self.assertIn('static_cast<jint>(eyeSourceQualified?padIntentFlags:0)',eye)
            self.assertIn('static_cast<jint>(sourceAgeMs));',eye)
            self.assertIn('if(!OriginalEyeSampleFresh(sampledAt,now))return false;',contract)
            self.assertIn('ageMs=static_cast<uint32_t>(now-sampledAt);return true;',contract)
            self.assertIn('const uint32_t sampledEpisode=g_originalStageFileOpen.ActiveEpisode();',eye)
            self.assertLess(eye.index('const uint32_t sampledEpisode='),eye.index('QuantizeOriginalEye(kernel::G<float>'))
            self.assertIn('sampledEpisode==episode',contract)
            self.assertIn('sceneCurrent()&&OriginalEyeSampleFresh(sampledAt,clock());',contract)
            self.assertIn('uint64_t(world)+0x30u==player&&OriginalEyeSampleFresh(sampledAt,clock())',contract)
            self.assertIn('if(!eyeSourceQualified)padIntent=OriginalScenePadIntent{};',eye)
            self.assertLess(eye.index('"coopRecordOriginalPlayerEye","(IIIIIIIIIIIZI)V"'),
                            eye.index('ConfirmOriginalEyePublication(sceneQualified,'))
            self.assertLess(eye.index('ConfirmOriginalEyePublication(sceneQualified,'),
                            eye.index('OriginalEyeSampleAgeMs(at,SDL_GetTicks(),sourceAgeMs))env->CallVoidMethod(activity,method,'))
            self.assertIn('padIntent.Observe(LocalPadTap(),sceneQualified,',eye)
            self.assertIn('coreEpisode,world,coreLevel,coreStage,static_cast<uint64_t>(SDL_GetTicks())',eye)
            session=(root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8')
            self.assertIn('episode!=originalRunningReadyEpisode',session)
            eye_java=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8').split('public static void originalPlayerEyeFromGameThread(',1)[1].split('/** Only called from real original player hook',1)[0]
            self.assertLess(eye_java.index('final long callbackAtNs=System.nanoTime();'),eye_java.index('synchronized(RoomAppRooms.class)'))
            self.assertIn('padIntentFlags,callbackAtNs,sourceAgeMs,padShaped)',eye_java)
            self.assertIn('final long capturedAtNs=callbackAtNs-nativeAgeNs;',session)
            self.assertLess(session.index('if(callbackAge<0||callbackAge>350000000L-nativeAgeNs)return false;'),session.index('lastEye=new LocalEye(x,y,z,sourceYaw,capturedAtNs);'))
            guest_eye=session.split('if(phase==Phase.JOINED&&client!=null&&localEyeTransportSeq<Integer.MAX_VALUE){',1)[1].split('}else if(phase==Phase.HOSTING',1)[0]
            self.assertIn('client.offerScopedOriginalCameraEye(exact,',guest_eye)
            self.assertIn('if(exact!=null&&eyeAge>=0&&eyeAge<=300000000L)',guest_eye)
            self.assertIn('final int sequence=localEyeTransportSeq+1;',guest_eye)
            self.assertIn('if(client.offerScopedOriginalCameraEye(exact,\n                            sequence,x,y,z,bx,by,bz,sourceYaw,sourceAtNs))\n                            localEyeTransportSeq=sequence;',guest_eye)
            self.assertLess(guest_eye.index('if(exact!=null&&eyeAge>=0&&eyeAge<=300000000L)'),guest_eye.index('final int sequence=localEyeTransportSeq+1;'))
            self.assertNotIn('++localEyeTransportSeq',guest_eye)
            self.assertLess(guest_eye.index('final long sourceAtNs=lastEye.atNs;'),guest_eye.index('RoomStoryWire.Ticket exact=originalGuestSourceTicketLocked();'))
            self.assertLess(guest_eye.index('RoomStoryWire.Ticket exact=originalGuestSourceTicketLocked();'),guest_eye.index('client.offerScopedOriginalCameraEye(exact,'))
            self.assertNotIn('client.offerOriginalCameraEye(exact,',guest_eye)
            self.assertIn('host.offerOriginalWorldSnapshot(exact,tick,avatars,sourceAtNs)',session)
            host_eye=session.split('else if(phase==Phase.HOSTING&&host!=null&&host.isRunning()&&',1)[1].split('}catch(IOException sourceOrTransportError)',1)[0]
            self.assertLess(host_eye.index('RoomStoryWire.Ticket exact=originalHostObjectTicketLocked(episode);'),
                            host_eye.index('hostHumanPoses.observeHostSourceFeet('))
            self.assertLess(host_eye.index('if(!exact.same(originalHostObjectTicketLocked(episode)))return true;'),
                            host_eye.index('hostHumanPoses.applyStagedAuthenticated(exact,System::nanoTime);'))
            self.assertLess(host_eye.rindex('if(!exact.same(originalHostObjectTicketLocked(episode)))return true;'),
                            host_eye.index('final int tick=hostEyeWorldTick+1;'))
            self.assertIn('RoomWorldSnapshotWire.Snapshot accepted= '
                          'host.offerOriginalWorldSnapshot(exact,tick,avatars,sourceAtNs); '
                          'if(accepted==null)return true;', ' '.join(host_eye.split()))
            self.assertNotIn('RoomWorldSnapshotWire.create(',host_eye)
            self.assertLess(host_eye.index('if(accepted==null)return true;'),
                             host_eye.index('hostEyeWorldTick=tick;'))
            self.assertLess(host_eye.index('if(exact.same(originalHostObjectTicketLocked(episode))){'),
                            host_eye.index('publishedEyeWorld=accepted;'))
            self.assertLess(host_eye.index('hostEyeWorldTick=tick;'),
                            host_eye.index('if(exact.same(originalHostObjectTicketLocked(episode))){'))
            self.assertNotIn('++hostEyeWorldTick',host_eye)
            self.assertLess(host_eye.index('final long sourceAtNs=lastEye.atNs;'),host_eye.index('hostHumanPoses.reconcileOriginalGuestFeet(exact,'))
            self.assertLess(host_eye.index('host.offerOriginalWorldSnapshot(exact,tick,avatars,sourceAtNs)'),host_eye.index('publishedEyeWorldAtNs=sourceAtNs;'))
            self.assertNotIn('publishedEyeWorldAtNs=lastEye.atNs;',host_eye)
            eye_bridge=(root/'src/coop/room_original_eye_value_bridge.hpp').read_text(encoding='utf-8')
            self.assertIn('SDL_GetAndroidJNIEnv()',eye_bridge)
            self.assertLess(eye.index('if(!AcquireOriginalEyeValueBridge(env,activity,cls))return;'),
                            eye.index('PollOriginalOtherHumanBodySource(env,activity,cls,'))
            self.assertLess(eye.index('if(!AcquireOriginalEyeValueBridge(env,activity,cls))return;'),
                            eye.index('PollHostNpcValuesOnOriginalGuestThread(env,activity,cls,'))
            self.assertIn('AllOtherHumanBodies().Reset();',eye_bridge)
            other_humans=(root/'src/coop/room_other_human_body_source_witness.hpp').read_text(encoding='utf-8')
            self.assertLess(other_humans.index('const auto started=static_cast<uint64_t>(SDL_GetTicks());'),
                            other_humans.index('env->CallObjectMethod(activity,method)'))
            self.assertLess(other_humans.index('env->GetIntArrayRegion('),
                            other_humans.index('AllOtherHumanBodies().IngestAfterRead('))
            self.assertIn('static_cast<size_t>(n),started,static_cast<uint64_t>(SDL_GetTicks()));',other_humans)
            self.assertIn('GuestOriginalHostNpcs().InvalidateValues();',eye_bridge)
            self.assertNotIn('GuestOriginalHostObjects()',eye_bridge)
            self.assertIn('NonFrontendOriginalPlayerWitness stable;',eye)
            self.assertIn('#include "kernel/coop_stage_resource_contract.hpp"',eye)
            self.assertIn('g_originalStageFileOpen',eye)
            self.assertIn('TakeCandidateFromOriginalPlayer(folder,episode)',eye)
            self.assertIn('stable.IsStable()',eye)
            self.assertEqual(eye.count('ResourcePairForEpisode(coreEpisode)'),1)
            self.assertIn('resourceEvidence.Observe(resourcePair,resourceScene,at,&continuityDiagnostic)',eye)
            self.assertLess(eye.index('OriginalLocalFrameGapTrace().Eye('),
                            eye.index('resourceEvidence.Observe(resourcePair,resourceScene,at,&continuityDiagnostic)'))
            self.assertIn('LOGR("OriginalSceneGapV2 gap=%u entry=%u post=%u faults=%u skips=%u boundaries=%u backing=%u",',eye)
            self.assertIn('(frameGap.skips<<17)',eye)
            early=eye.split('inline void ObserveOriginalPlayerEye(',1)[1].split('uint32_t game=',1)[0]
            for cause in ('NoPlayer','Throttle','Contended','Eye','Body','ForwardSpan','Yaw'):
                self.assertEqual(early.count('EyeSkipped(OriginalEyeSkip::'+cause+');return;'),1)
            self.assertNotIn('OriginalSceneGapV2',early)
            self.assertIn('OriginalPlayerVectorReadable(original_player,offset,',early)
            self.assertIn('return OriginalGuestSpanCommitted(at,bytes);',early)
            self.assertIn('if(!readable(0x100u)||!QuantizeOriginalEye(',early)
            self.assertIn('if(!readable(0xA0u)||!QuantizeOriginalBodyFeet(',early)
            self.assertLess(early.index('if(!readable(0xF0u)){'),
                            early.index('if(!QuantizeOriginalForwardYaw('))
            self.assertIn('mem::CoopSystemAllocationGeneration(a,n)',eye)
            self.assertIn('mem::CoopContiguousAllocationGeneration(a,n)',eye)
            self.assertIn('if(OriginalObservedBoundaryFaults(boundaryBefore,boundaryAfter))backing={};',eye)
            self.assertNotIn('OriginalLocalFrameContinuity ',eye)
            self.assertNotIn('TakeForCurrentFrame(',eye)
            self.assertIn('while(reports<16u)',eye)
            self.assertIn('lastContinuityCode.exchange(continuityCode,std::memory_order_relaxed)',eye)
            self.assertIn('LOGR("OriginalSceneContinuity reason=%u deltaBucket=%u",',eye)
            self.assertNotIn('resourceEvidence.ConfirmMatched',eye)
            self.assertIn('if(running&&game&&state&&state!=game+layout::kFrontEnd&&identityReadable&&coreEpisode&&',eye)
            self.assertIn('SendSafeWorldCodeToAndroid(30+folder)',eye)
            self.assertIn('g_originalMissionFieldHints.ForCorrelatedEpisode(episode)',eye)
            self.assertIn('EncodeOriginalMissionFieldEvent(',eye)
            self.assertIn('originalMissionFieldCandidateFromGameThread(code)',java)
            stage=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8')
            self.assertIn('session.originalStageFolderHintFromGameThread()!=folder',stage)
            self.assertIn('_UNPROVEN',stage)
            self.assertIn('SendSafeWorldCodeToAndroid(13)',eye)
            self.assertIn('const auto roots=CaptureOriginalEyeSceneRoots(',eye)
            self.assertIn('layout::kGame,layout::kWorld,layout::kGameState,layout::kFrontEnd,',eye)
            self.assertIn('return OriginalGuestSpanCommitted(addr,size);',eye)
            self.assertIn('[](uint32_t addr) noexcept {return kernel::R32(addr);}',eye)
            self.assertNotIn('kernel::R32(game+layout::kGameState)',eye)
            self.assertNotIn('kernel::R32(layout::kGame)',eye)
            # Initial root acquisition must still use the guarded helper.
            # The new final eye-source gate may reread the world root only
            # after checking its exact span and the full expected world.
            final_eye=eye.split('const auto eyeSceneCurrent=',1)[1].split('const bool eyeSourceQualified=ConfirmOriginalEyePublication(',1)[0]
            self.assertIn('eyeSceneCurrent);',eye.split('const bool eyeSourceQualified=ConfirmOriginalEyePublication(',1)[1].split('if(!eyeSourceQualified)padIntent=',1)[0])
            dispatch, player_eye=eye.split('inline void ObserveOriginalPlayerEye',1)
            self.assertEqual(player_eye.count('kernel::R32(layout::kWorld)'),1)
            self.assertEqual(dispatch.count('kernel::R32(layout::kWorld)'),2)
            self.assertIn('kernel::R32(layout::kWorld)!=world',dispatch)
            self.assertLess(frame_source.index('ObserveStageDispatch(true)'),frame_source.index('__imp__sub_001F1080'))
            self.assertLess(frame_source.index('__imp__sub_001F1080'),frame_source.index('ObserveStageDispatch(false)'))
            self.assertIn('at = 0x001EE752\ncall = "CoopStageTerminal"',config)
            self.assertEqual(config.count('call = "CoopStageInvalidate"'),5)
            self.assertIn('OriginalGuestSpanCommitted(layout::kWorld,4u)&&\n'
                          '                    OriginalGuestSpanCommitted(world,0x5CC0u)&&\n'
                          '                    kernel::R32(layout::kWorld)==world&&',final_eye)
            self.assertIn('OriginalModHumanSceneCurrent(eyeScene,SDL_GetTicks())&&',final_eye)
            self.assertIn('kernel::R32(original_player)==0x28CFE0u&&kernel::R32(original_player+0xC4u)==2u'.replace('&&kernel','&&\n                    kernel'),final_eye)
            self.assertLess(eye.index('const auto roots=CaptureOriginalEyeSceneRoots('),
                            eye.index('stable.Observe(game,state,layout::kFrontEnd,world,true)'))
            self.assertIn('const uint32_t game=roots.game,world=roots.world,state=roots.state;',eye)
            self.assertNotIn('return;',eye.split('const auto roots=CaptureOriginalEyeSceneRoots(',1)[1].split('stable.Observe(',1)[0])
            self.assertIn('layout::kFrontEnd',eye)
            non_front=(root/'src/coop/room_nonfrontend_original_player.hpp').read_text(encoding='utf-8')
            self.assertIn('consecutive_<30',non_front)
            self.assertLess(non_front.index('if(!contains(gameAt,4u)||!contains(worldAt,4u))return {};'),
                            non_front.index('read32(gameAt),world=read32(worldAt)'))
            self.assertIn('stateAt+4u>0x100000000ull',non_front)
            self.assertIn('uint64_t(game)+frontEndOffset>UINT32_MAX',non_front)
            self.assertLess(non_front.index('!contains(static_cast<uint32_t>(stateAt),4u)'),
                            non_front.index('read32(static_cast<uint32_t>(stateAt))'))
            self.assertNotIn('reportSceneLoadedFromGameThread',non_front)
            self.assertIn('QuantizeOriginalEye',contract)
            self.assertNotIn('reportSceneLoadedFromGameThread',eye+contract)
            difficulty=(root/'src/game/difficulty.cpp').read_text(encoding='utf-8')
            self.assertIn('blackcoop::ObserveMissionLaunchCandidate()',difficulty)
            self.assertIn('__imp__sub_00124CF0(ctx, base)',difficulty)
            self.assertIn('blackcoop::ObserveOriginalLaunchDifficulty()',difficulty)
            self.assertIn('#include "coop/room_original_launch_difficulty_witness.hpp"',difficulty)
            difficulty_witness=(root/'src/coop/room_original_launch_difficulty_witness.hpp').read_text(encoding='utf-8')
            difficulty_guard=(root/'src/coop/room_original_launch_difficulty_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('kernel::R32(game+kDifficulty)',difficulty_witness)
            self.assertIn('constexpr uint32_t kDifficulty=0x2014C',difficulty_witness)
            self.assertIn('g_originalStageFileOpen.BeginOriginalLaunchAttempt()',difficulty_witness)
            self.assertIn('g_originalMissionFieldHints.CaptureAtOriginalLaunch(',difficulty_witness)
            self.assertIn('kernel::R16(0x2D0D60)',difficulty_witness)
            self.assertIn('kernel::R16(0x2D0D68)',difficulty_witness)
            self.assertIn('g_originalMissionFieldHints.CompleteOriginalLaunch(',difficulty_witness)
            self.assertIn('blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode)',difficulty)
            self.assertIn('X86_FUNC(sub_001EDC90)',difficulty)
            for symbol,kind in (('00124CF0','Launch'),('001EDC90','Stream'),('001EBD60','Unload')):
                wrapped=difficulty.split('X86_FUNC(sub_'+symbol+') {',1)[1].split('\n}',1)[0]
                original='__imp__sub_'+symbol+'(ctx, base)'
                self.assertEqual(wrapped.count(original),1)
                self.assertLess(wrapped.index('OriginalBoundaryKind::'+kind),wrapped.index(original))
                self.assertNotIn('CallGuest(',wrapped)
            unload=difficulty.split('X86_FUNC(sub_001EBD60) {',1)[1].split('\n}',1)[0]
            self.assertLess(unload.index('ObserveOriginalUnloadBefore()'),unload.index('__imp__sub_001EBD60(ctx, base)'))
            self.assertLess(unload.index('__imp__sub_001EBD60(ctx, base)'),unload.index('ObserveOriginalUnloadAfter(unloadBefore)'))
            self.assertIn('ObservedOriginalRunningUnload(before,after)',difficulty_witness)
            self.assertIn('OriginalModHumanSceneCurrent(scene,now)',difficulty_witness)
            self.assertIn('#include "coop/room_original_scene_scope_witness.hpp"',difficulty_witness)
            self.assertIn('#include "coop/room_original_guest_span.hpp"',difficulty_witness)
            self.assertNotIn('room_mod_human_presentation_witness.hpp',difficulty_witness)
            self.assertNotIn('room_original_bot_pool_witness.hpp',difficulty_witness)
            self.assertIn('"coopRetireOriginalSceneUnload","(III)V"',difficulty_witness)
            self.assertIn('coopRetireOriginalSceneUnload(int episode,int level,int stage)',java)
            self.assertIn('RoomAppRooms.retireOriginalSceneUnloadFromGameThread(',java)
            self.assertIn('OriginalModHumanScenes().Retire(before.episode,before.world,',difficulty_witness)
            self.assertIn('GuestOriginalLaunchMatch().RetireOriginalUnload(before.episode)',difficulty_witness)
            self.assertIn('!OriginalModHumanScenes().Retired(coreEpisode)',eye)
            self.assertIn('session.retireOriginalSceneUnloadFromGameThread(episode,level,stage)',facade)
            self.assertIn('blackcoop::ObserveOriginalStreamingStageEntry()',difficulty)
            self.assertIn('blackcoop::ObserveOriginalStreamingStageEntry();\n        __imp__sub_001EDC90(ctx, base); // unchanged original game function',difficulty)
            self.assertIn('blackcoop::ObserveOriginalGuestPreparedStoryFrontend()',difficulty)
            exit_menu=(root/'src/game/exit_menu.cpp').read_text(encoding='utf-8')
            self.assertNotIn('blackcoop::ObserveOriginalFirstStageAutoMenu(ctx)',difficulty)
            self.assertIn('#include "coop/room_original_first_stage_auto_menu_witness.hpp"',exit_menu)
            self.assertIn('blackcoop::ObserveOriginalFirstStageAutoMenu(ctx);\n    Tick(ctx, ctx.ebp);',exit_menu)
            self.assertEqual(exit_menu.count('blackcoop::ObserveOriginalFirstStageAutoMenu(ctx)'),1)
            self.assertEqual(exit_menu.count('blackcoop::ObserveOriginalLaterMissionContinue(ctx,'),1)
            self.assertIn('title == &kTitleMenus[1]',exit_menu)
            self.assertIn('Member(ctx, root, "continueButton")',exit_menu)
            self.assertIn('return stock && focus == stock &&',exit_menu)
            self.assertIn('flash::Level(flash::kMenuLevel) != root) return false;',exit_menu)
            self.assertIn('flash::Level(flash::kMenuLevel) == root;',exit_menu)
            witness=(root/'src/coop/room_original_first_stage_auto_menu_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('ctx.ebp!=ui',witness)
            first_menu=witness.split('inline void ObserveOriginalFirstStageAutoMenu(',1)[1].split('inline bool OriginalLaterMissionOpen(',1)[0]
            self.assertIn('kernel::R32(ui+layout::kPageAsked)!=1u&&\n       kernel::R32(ui+layout::kMenuInput)==layout::kNoInput,\n       layout::InputTaken(ui)};',first_menu)
            self.assertIn('plan,initial.page,true,initial.idle,initial.inputReady',first_menu)
            self.assertIn('plan,current.page,true,current.idle,current.inputReady',first_menu)
            self.assertIn('layout::kUi',witness)
            self.assertIn('layout::kMenuInput,layout::kInputConfirm',witness)
            self.assertIn('ObserveOriginalGuestPreparedStoryFrontend(0,true)',witness)
            self.assertIn('SameLaterMissionMenuTicket(proposed,current)',witness)
            self.assertIn('OriginalLaterMissionOpen(current.mission)',witness)
            later_menu=witness.split('inline void ObserveOriginalLaterMissionContinue(',1)[1]
            self.assertIn('if(!capture&&(game!=expectedGame||ui!=expectedUi))return false;',later_menu)
            self.assertIn('if(eligible&&capture){expectedGame=game;expectedUi=ui;}',later_menu)
            self.assertLess(later_menu.index('if(!ready(true)||!focused())return;'),
                            later_menu.index('ObserveOriginalGuestPreparedStoryFrontend(0,true)'))
            final_stock='if(!focused()||!ready()||!OriginalLaterMissionOpen(current.mission)||'
            self.assertLess(later_menu.index('ObserveOriginalGuestPreparedStoryFrontend(0,true)'),
                            later_menu.index(final_stock))
            self.assertLess(later_menu.index(final_stock),later_menu.index('!gate.Consume(current))return;'))
            self.assertLess(later_menu.index('!gate.Consume(current))return;'),
                            later_menu.index('kernel::W32(ctx.ebp+layout::kMenuInput,layout::kInputConfirm)'))
            self.assertIn('#include "coop/room_original_guest_prepared_story_witness.hpp"',difficulty)
            prepared=(root/'src/coop/room_original_guest_prepared_story_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('coopPollGuestPreparedStoryFromOriginalFrontend',prepared)
            self.assertIn('GuestOriginalFrontendPrepare().IngestAfterRead(',prepared)
            self.assertIn('safe.data(),safe.size(),at,completed,&accepted);',prepared)
            self.assertLess(prepared.index('env->GetIntArrayRegion('),prepared.index('const auto completed=static_cast<uint64_t>(SDL_GetTicks());'))
            self.assertLess(prepared.index('const auto completed=static_cast<uint64_t>(SDL_GetTicks());'),prepared.index('GuestOriginalFrontendPrepare().IngestAfterRead('))
            self.assertLess(prepared.index('GuestOriginalFrontendPrepare().IngestAfterRead('),prepared.index('PinLaunch(launchEpisode,at)'))
            prepared_contract=(root/'src/coop/room_original_guest_prepared_story_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('if(!started||completed<started||completed-started>kFreshMs)',prepared_contract)
            self.assertIn('return Ingest(v,count,started,accepted);',prepared_contract)
            stream=(root/'src/coop/room_original_streaming_stage_witness.hpp').read_text(encoding='utf-8')
            self.assertEqual(stream.count('g_originalStageFileOpen.ArmOriginalResourceCollection(episode)'),1)
            self.assertIn('OriginalGuestSpanCommitted(layout::kGame,4u)',stream)
            self.assertIn('uint64_t(game)+0x2020Eu+1u<=0x100000000ull',stream)
            self.assertIn('OriginalGuestSpanCommitted(game+0x2020Cu,3u)',stream)
            self.assertIn('readable?kernel::G<uint8_t>(game+0x2020Cu):UINT32_MAX',stream)
            self.assertIn('readable?kernel::G<uint8_t>(game+0x2020Eu):UINT32_MAX',stream)
            self.assertLess(stream.index('g_originalStreamingStageHints.CaptureAtStreamingEntry('),stream.index('if(!readable)return;'))
            self.assertNotIn('ArmOriginalResourceCollection',difficulty_witness)
            self.assertIn('GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry(',stream)
            self.assertIn('GuestOriginalFrontendPrepare().FreshForLaunch(',stream)
            self.assertIn('if(ObserveOriginalGuestPreparedStoryFrontend(0,true)&&',stream)
            self.assertLess(stream.index('if(first){'),stream.index('ObserveOriginalGuestPreparedStoryFrontend(0,true)'))
            self.assertLess(stream.index('ObserveOriginalGuestPreparedStoryFrontend(0,true)'),stream.index('GuestOriginalFrontendPrepare().FreshForLaunch('))
            self.assertNotIn('PinLaunch(',stream)
            self.assertIn('g_originalStageFileOpen.ActiveEpisode()==episode',stream)
            self.assertIn('kernel::R32(layout::kGame)==game',stream)
            self.assertIn('kernel::G<uint8_t>(game+0x2020Cu)==level',stream)
            self.assertIn('kernel::G<uint8_t>(game+0x2020Eu)==stage&&sameRoot()',stream)
            self.assertIn('return sameRoot()&&OriginalGuestSpanCommitted(game+0x2020Cu,3u)',stream)
            self.assertLess(stream.index('GuestOriginalFrontendPrepare().FreshForLaunch('),stream.index('sourceStillCurrent()){'))
            self.assertLess(stream.index('sourceStillCurrent()){'),stream.index('GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry('))
            self.assertIn('if(epoch)ObserveOriginalGuestPreparedStoryFrontend(epoch);',difficulty_witness)
            self.assertIn('if(launchEpisode&&accepted)',prepared)
            self.assertIn('PinLaunch(launchEpisode,at)',prepared)
            launch_body=difficulty.split('X86_FUNC(sub_00124CF0) {',1)[1].split('\n}',1)[0]
            self.assertLess(launch_body.index('ObserveOriginalLaunchDifficulty()'),launch_body.index('__imp__sub_00124CF0(ctx, base)'))
            self.assertIn('GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(',eye)
            self.assertIn('OriginalRunningSceneSourceGate localSceneRun',eye)
            self.assertIn('localSceneRun.Observe(',eye)
            self.assertIn('"coopAttestOriginalRunningScene","(IIIIIIII[B)V"',eye)
            self.assertIn('"coopPublishOriginalHostObjectives","([IIIIJ[BI)V"',eye)
            self.assertIn('const bool sampleScene=originalLocalSceneRunning&&',eye)
            self.assertIn('if(sampleScene){',eye)
            ready_source=eye.split('if(sampleScene){',1)[1].split('int peerMask=0;',1)[0]
            self.assertIn('return eyeSourceQualified&&ConfirmOriginalEyePublication(sceneQualified,',ready_source)
            self.assertIn('sampledEpisode,coreEpisode,world,original_player,at,',ready_source)
            self.assertIn('eyeSceneCurrent);',ready_source)
            self.assertIn('guestLaunch,guestKey,coreEpisode,world,coreLevel,coreStage,nativeReadyCurrent);',ready_source)
            self.assertLess(ready_source.index('if(readySourceCurrent()){'),ready_source.index('env->GetMethodID('))
            self.assertLess(ready_source.index('ReadOriginalObjectivePayload('),ready_source.index('if(!env->ExceptionCheck()&&readySourceCurrent())'))
            self.assertLess(ready_source.index('if(!env->ExceptionCheck()&&readySourceCurrent())'),ready_source.index('env->CallVoidMethod(activity,readyMethod,'))
            ready_contract=(root/'src/coop/room_original_guest_launch_match_contract.hpp').read_text(encoding='utf-8').split('inline bool ConfirmOriginalRunningReadySource(',1)[1]
            self.assertIn('!ValidOriginalGuestCanonicalScope(expected)',ready_contract)
            self.assertIn('expected.originalEpisode!=episode||expected.level!=level||expected.stage!=stage',ready_contract)
            self.assertIn('!launch.ReadMatchedKey(live,world)',ready_contract)
            self.assertIn('!SameOriginalGuestCanonicalScope(expected,live)',ready_contract)
            self.assertLess(ready_contract.index('else if(launch.ReadMatchedKey(live))return false;'),ready_contract.index('return nativeCurrent();'))
            self.assertNotIn('if(sampleScene&&signedHostEpoch',eye)
            self.assertIn('PublishOriginalHostNpcValues(env,activity,cls,coreEpisode,world,coreLevel,coreStage,\n'
                          '            originalLocalSceneRunning&&lookSourceMatched&&peerMask!=0,signedHostEpoch);',eye)
            self.assertLess(eye.index('signedHostEpoch=env->CallIntMethod(activity,epochMethod)'),
                            eye.index('PublishOriginalHostNpcValues(env,activity,cls,coreEpisode,'))
            self.assertIn('auto& objectiveCadence=OriginalHostObjectiveCadence();',eye)
            objective_cadence=(root/'src/coop/room_original_objective_source.hpp').read_text(encoding='utf-8')
            self.assertIn('static thread_local OriginalHostObjectivePublishCadence cadence;',objective_cadence)
            self.assertIn('elapsed<1000u&&(!refreshAt_||elapsed<250u)',objective_cadence)
            self.assertIn('if(elapsed<1000u&&!refreshIsRetry_)retryableHint_=refreshAt_;',objective_cadence)
            resample=objective_cadence.split('bool ResampleAfterUnstableRead(',1)[1].split('\n    }',1)[0]
            self.assertIn('attemptAt!=lastAttempt_',resample)
            self.assertIn('static_cast<uint32_t>(signedEpoch)!=epoch_',resample)
            self.assertIn('const auto hint=retryableHint_;retryableHint_=0;',resample)
            self.assertIn('now<hint||now-hint>1000u',resample)
            self.assertIn('refreshAt_=hint;refreshIsRetry_=true;',resample)
            refresh_call='NoteRefresh(episode,world,level,stage,now);'
            self.assertEqual(objective_cadence.count(refresh_call),3)
            for entry in ('NoteCheckpointAdvance','NoteNpcDefeat','NotePropDepletion'):
                hint=objective_cadence.split('void '+entry+'(',1)[1].split('\n    }',1)[0]
                self.assertEqual(hint.count(refresh_call),1,entry)
                if entry=='NotePropDepletion':
                    self.assertLess(hint.index('if(signedEpoch<=0||static_cast<uint32_t>(signedEpoch)!=epoch_)return;'),
                                    hint.index(refresh_call))
            checkpoint_witness=(root/'src/coop/room_original_post_frame_witness.hpp').read_text(encoding='utf-8')
            checkpoint_after=checkpoint_witness.split('inline void ObserveOriginalCheckpointAfter(',1)[1].split('// The existing natural soldier receiver',1)[0]
            self.assertLess(checkpoint_after.index('!IsOriginalCheckpointAdvance(prior.before,after))return;'),
                            checkpoint_after.index('OriginalHostObjectiveCadence().NoteCheckpointAdvance('))
            self.assertLess(eye.index('signedHostEpoch=env->CallIntMethod(activity,epochMethod)'),
                            eye.index('if(objectiveCadence.Take(coreEpisode,world,coreLevel,coreStage,signedHostEpoch,at))'))
            self.assertLess(eye.index('if(objectiveCadence.Take(coreEpisode,world,coreLevel,coreStage,signedHostEpoch,at))'),
                            eye.index('"coopPublishOriginalHostObjectives","([IIIIJ[BI)V"'))
            objective_capture=eye.split('if(objectiveCadence.Take(coreEpisode,world,coreLevel,coreStage,signedHostEpoch,at))',1)[1].split('PollHostNpcValuesOnOriginalGuestThread(',1)[0]
            self.assertLess(objective_capture.index('env->CallObjectMethod(activity,capture,'),
                            objective_capture.index('ReadOriginalObjectivePayload('))
            self.assertLess(objective_capture.index('capturedEpoch==signedHostEpoch'),
                            objective_capture.index('ReadOriginalObjectivePayload('))
            self.assertLess(objective_capture.index('if(OriginalModHumanSceneCurrent(objectiveScene,SDL_GetTicks())&&'),
                            objective_capture.index('env->CallVoidMethod(activity,publish,expected,'))
            self.assertLess(objective_capture.index('const uint64_t objectiveStarted='),
                            objective_capture.index('env->CallObjectMethod(activity,capture,'))
            self.assertIn('objectiveStarted>=at&&',objective_capture)
            source_age='OriginalHostObjectiveSourceAgeMs(objectiveStarted,SDL_GetTicks(),objectiveAgeMs)'
            self.assertEqual(objective_capture.count(source_age),2)
            self.assertLess(objective_capture.index(source_age),objective_capture.index('ReadOriginalObjectivePayload('))
            self.assertLess(objective_capture.index('ReadOriginalObjectivePayload('),objective_capture.rindex(source_age))
            self.assertLess(objective_capture.rindex(source_age),objective_capture.index('env->CallVoidMethod(activity,publish,expected,'))
            self.assertIn('static_cast<jint>(objectiveAgeMs));',objective_capture)
            self.assertIn('OriginalObjectivePayload::StateRecords,&unstableState);',objective_capture)
            retry_read=objective_capture.split('}else if(unstableState&&!env->ExceptionCheck()&&',1)[1]
            self.assertIn('OriginalModHumanSceneCurrent(objectiveScene,SDL_GetTicks())',retry_read)
            self.assertIn('objectiveCadence.ResampleAfterUnstableRead(coreEpisode,world,',retry_read)
            self.assertNotIn('CallVoidMethod',retry_read)
            self.assertIn('kOriginalHostObjectiveQueueMs=15000u',objective_cadence)
            self.assertIn('if(!started||now<started||now-started>kOriginalHostObjectiveQueueMs)return false;',objective_cadence)
            self.assertIn('coopPublishOriginalHostObjectives(int[] expected,int episode,int level,int stage,',java)
            objective_java=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8').split('public static void publishOriginalHostObjectivesFromGameThread(',1)[1].split('public static byte[] originalHostObjectiveFrame(',1)[0]
            self.assertIn('session.publishScopedOriginalHostObjectiveSnapshotFromGameThread(',objective_java)
            self.assertLess(objective_java.index('final long callbackAtNs=System.nanoTime();'),objective_java.index('synchronized(RoomAppRooms.class)'))
            self.assertIn('expected,episode,level,stage,sequence,records,callbackAtNs,sourceAgeMs);',objective_java)
            self.assertIn('long sequence,byte[] records,int sourceAgeMs)',java)
            self.assertIn('expected,episode,level,stage,sequence,records,sourceAgeMs);',java)
            self.assertIn('coopAttestOriginalRunningScene(int episode,int level,int stage,',java)
            self.assertIn('originalRunningSceneFromGameThread(', (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            self.assertIn('attestOriginalRunningSceneFromGameThread(',staging)
            self.assertIn('CaptureOriginalObjectiveBindingIds(Memory{},world,level,stage,records,&capturedTable)',eye)
            self.assertIn('CaptureOriginalObjectiveRecords(Memory{},world,level,stage,records,&capturedTable)',eye)
            payload=eye.split('inline jbyteArray ReadOriginalObjectivePayload(',1)[1].split('inline void ObserveOriginalPlayerEye(',1)[0]
            self.assertLess(payload.index('CaptureOriginalObjectiveRecords(Memory{},world,level,stage,records,&capturedTable)'),
                            payload.index('env->SetByteArrayRegion('))
            self.assertLess(payload.index('env->SetByteArrayRegion('),
                            payload.index('!objective_source::RecordsStillCurrent(Memory{},world,level,stage,capturedTable,records)'))
            self.assertIn('if(bytes&&kind==OriginalObjectivePayload::StateRecords&&',payload)
            self.assertIn('if(unstableState)*unstableState=false;',payload)
            self.assertEqual(payload.count('if(unstableState)*unstableState=true;'),1)
            self.assertLess(payload.index('!objective_source::RecordsStillCurrent('),payload.index('if(unstableState)*unstableState=true;'))
            self.assertLess(payload.index('CaptureOriginalObjectiveBindingIds(Memory{},world,level,stage,records,&capturedTable)'),
                            payload.index('env->SetByteArrayRegion('))
            self.assertLess(payload.index('env->SetByteArrayRegion('),
                            payload.index('!objective_source::BindingIdsStillCurrent(Memory{},world,level,stage,capturedTable,records)'))
            self.assertIn('if(bytes&&kind==OriginalObjectivePayload::BindingIds&&',payload)
            self.assertLess(payload.index('!objective_source::BindingIdsStillCurrent('),payload.index('return bytes;'))
            binding_readback=objective_contract.split('bool BindingIdsStillCurrent(',1)[1].split('// Allocation-free exact readback',1)[0]
            self.assertIn('ids.size()!=uint64_t(table.count)*8u',binding_readback)
            self.assertIn('if(memory.Read32(row)!=descriptor)return false;',binding_readback)
            self.assertIn('memory.Read32(descriptor),memory.Read32(descriptor+4u)',binding_readback)
            self.assertIn('current!=table',binding_readback)
            self.assertIn('current==table',binding_readback)
            self.assertEqual(binding_readback.count('memory.Read32('),3)
            self.assertLess(payload.index('!objective_source::RecordsStillCurrent('),payload.index('return bytes;'))
            capture=objective_contract.split('bool CaptureOriginalObjectiveRecords(',1)[1].split('// A naturally matching guest table',1)[0]
            self.assertLess(capture.index('if (!RecordsStillCurrent(memory,world,level,stage,table,snapshot)) return false;'),
                            capture.index('if(capturedTable)*capturedTable=table;'))
            readback=objective_contract.split('bool RecordsStillCurrent(',1)[1].split('}  // namespace objective_source',1)[0]
            self.assertIn('snapshot.size()!=uint64_t(table.count)*kWireRecordSize',readback)
            self.assertEqual(readback.count('current != table'),2)
            self.assertIn('if (memory.Read32(row) != descriptor) return false;',readback)
            self.assertIn('memory.Read32(row + 4u), memory.Read32(row + 8u)',readback)
            self.assertIn('first[field * 4u + byte] !=',readback)
            self.assertIn('OriginalObjectivePayload::BindingIds):nullptr;',eye)
            self.assertIn('OriginalObjectivePayload::StateRecords,&unstableState);',eye)
            self.assertIn('attestOriginalRunningSceneIdsFromGameThread(', (root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8'))
            self.assertIn('guestSlot,localIds,8);',staging)
            pre_ready=staging.split('int tokenHi,int tokenLo,int guestSlot,byte[] localObjectives,int bindingStride){',1)[1].split('/** Source-only evidence',1)[0]
            self.assertIn('if(valid)bindOriginalObjectiveIds(ticket,episode,ids);',pre_ready)
            self.assertIn('localObjectives.length%bindingStride==0',pre_ready)
            self.assertLess(pre_ready.index('if(valid)bindOriginalObjectiveIds(ticket,episode,ids);'),pre_ready.index('client.acknowledgeOriginalSceneLoaded('))
            identity_capture=objective_contract.split('bool CaptureOriginalObjectiveBindingIds(',1)[1].split('bool CaptureOriginalObjectiveRecords(',1)[0]
            self.assertNotIn('memory.Read32(row + 4u)',identity_capture)
            self.assertNotIn('memory.Read32(row+4u)',identity_capture)
            self.assertNotIn('memory.Read32(row + 8u)',identity_capture)
            self.assertNotIn('memory.Read32(row+8u)',identity_capture)
            self.assertIn('std::adjacent_find(unique.begin(),unique.end())',identity_capture)
            self.assertIn('idsOut.swap(bytes);',identity_capture)
            self.assertLess(identity_capture.index('if(!BindingIdsStillCurrent(memory,world,level,stage,table,bytes))return false;'),
                            identity_capture.index('if(capturedTable)*capturedTable=table;'))
            self.assertLess(pre_ready.index('!originalSourceStageFreshLocked()'),pre_ready.index('host.hostOriginalSceneLoaded('))
            self.assertLess(pre_ready.index('!originalSourceStageFreshLocked()'),pre_ready.index('client.acknowledgeOriginalSceneLoaded('))
            bind_scope=staging.split('public boolean bindOriginalObjectiveIdsFromGameThread(',1)[1].split('private boolean bindOriginalObjectiveIds(',1)[0]
            self.assertLess(bind_scope.index('!originalSourceStageFreshLocked()'),bind_scope.index('return bindOriginalObjectiveIds('))
            fresh_stage=staging.split('private boolean originalSourceStageFreshLocked(){',1)[1].split('}',1)[0]
            self.assertIn('lastSourceStageAtNs!=0&&age>=0&&age<=3000000000L',fresh_stage)
            self.assertIn('if(!client.acknowledgeOriginalSceneLoaded(ticket,level,stage,sceneEpoch,readySourceAtNs))',staging)
            self.assertNotIn('client.acknowledgeSceneLoaded(level,stage,sceneEpoch)',staging)
            self.assertIn('return queueSceneLoaded(null,mission,stage,epoch,false,null);',tls)
            self.assertIn('return expected!=null&&queueSceneLoaded(expected,mission,stage,epoch,true,sourceAtNs);',tls)
            ready_admission=tls.split('private boolean queueSceneLoaded(',1)[1].split('private void sendReadyFromNetworkWorker(',1)[0]
            self.assertIn('synchronized(lifecycle){',ready_admission)
            self.assertLess(ready_admission.index('(expected!=null&&!ticket.same(expected))'),ready_admission.index('readyWriter.execute('))
            self.assertIn('final long readySourceAtNs=lastSourceStageAtNs;',pre_ready)
            self.assertLess(pre_ready.index('final long readySourceAtNs=lastSourceStageAtNs;'),pre_ready.index('host.hostOriginalSceneLoaded('))
            self.assertLess(ready_admission.index('!originalReadySourceFresh(sourceAtNs,System.nanoTime())'),ready_admission.index('readyWriter.execute('))
            self.assertLess(pre_ready.rindex('!originalSourceStageFreshLocked()'),pre_ready.index('if(valid)bindOriginalObjectiveIds(ticket,episode,ids);'))
            self.assertIn('host.hostOriginalSceneLoaded(ticket,level,stage,ticket.sceneEpoch,readySourceAtNs)',staging)
            self.assertNotIn('host.hostSceneLoaded(level,stage,ticket.sceneEpoch)',staging)
            self.assertIn('return expected!=null&&markHostSceneLoaded(expected,mission,stage,epoch,sourceAtNs);',tls)
            host_ready_admission=tls.split('private boolean markHostSceneLoaded(',1)[1].split('private boolean maybeCommitStoryLocked(',1)[0]
            self.assertIn('synchronized(lock){',host_ready_admission)
            self.assertLess(host_ready_admission.index('(expected!=null&&!story.same(expected))'),host_ready_admission.index('storyReadyMask|=1;'))
            self.assertLess(host_ready_admission.index('!originalReadySourceFresh(sourceAtNs,System.nanoTime())'),host_ready_admission.index('storyReadyMask|=1;'))
            gate=(root/'src/coop/room_original_guest_launch_match_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('class OriginalGuestLaunchMatchGate final',gate)
            self.assertIn('samples_>=30&&!signaled_',gate)
            self.assertNotIn('CallGuest(',gate)
            self.assertNotIn('acknowledgeSceneLoaded(',gate)
            self.assertNotIn('acknowledgeOriginalSceneLoaded(',gate)
            self.assertIn('ORIGINAL_GUEST_RUNNING_LEVEL_MATCHES_HOST_STAGE_NO_SHARED_WORLD',java)
            self.assertNotIn('CallGuest(',prepared)
            self.assertIn('ORIGINAL_GUEST_HOST_STAGE_ON_FRONTEND_ENGINE_THREAD_NO_LOADER',java)
            self.assertIn('__imp__sub_001EDC90(ctx, base)',difficulty)
            self.assertIn('#include "coop/room_original_streaming_stage_witness.hpp"',difficulty)
            stream=(root/'src/coop/room_original_streaming_stage_witness.hpp').read_text(encoding='utf-8')
            stream_guard=(root/'src/coop/room_original_streaming_stage_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('g_originalStageFileOpen.ActiveEpisode()',stream)
            self.assertLess(stream.index('OriginalGuestSpanCommitted(game+0x2020Cu,3u)'),
                            stream.index('const uint32_t level=readable?kernel::G<uint8_t>(game+0x2020Cu):UINT32_MAX;'))
            self.assertLess(stream.index('OriginalGuestSpanCommitted(game+0x2020Cu,3u)'),
                            stream.index('const uint32_t stage=readable?kernel::G<uint8_t>(game+0x2020Eu):UINT32_MAX;'))
            self.assertIn('EncodeOriginalStreamingStageHint(',eye)
            self.assertIn('corePhase.Observe(coreEpisode,world',eye)
            self.assertIn('g_originalStageFileOpen.ResourcePairForEpisode(coreEpisode)',eye)
            self.assertIn('kernel::R32(world+0x5AE0u)',eye)
            self.assertIn('SendSafeWorldCodeToAndroid(14)',eye)
            self.assertIn('OriginalCoreStageIdentityWitness coreStageIdentity',eye)
            self.assertIn('OriginalGuestSpanCommitted(world+0x5AECu,2u)',eye)
            self.assertIn('kernel::G<uint8_t>(world+0x5AECu)',eye)
            self.assertIn('kernel::G<uint8_t>(world+0x5AEDu)',eye)
            self.assertIn('coreStageIdentity.Observe(',eye)
            self.assertIn('if(identityCode)SendSafeWorldCodeToAndroid(identityCode)',eye)
            self.assertIn('code == 67',java)
            self.assertIn('code == 68',java)
            self.assertIn('code == 69',java)
            self.assertIn('coopRecordOriginalStageIdentity(int episode,int level,int stage)',java)
            self.assertIn('coopHostAppearancePeerMaskFromGameThread()',java)
            self.assertIn('hostAppearancePeerMaskFromGameThread()',java)
            self.assertIn('lookSourceMatched=coreStageIdentity.Matched(coreEpisode,world)',eye)
            self.assertIn('ObserveOriginalHumanLookPlanHint(coreEpisode,world,',eye)
            self.assertIn('lookSourceMatched&&coreEpisode>0',eye)
            self.assertIn('at-lastStageRefreshAt>=2000u',eye)
            self.assertIn('"coopRecordOriginalStageIdentity","(III)V"',eye)
            stage_hint=eye.split('static uint64_t lastStageRefreshAt=0;',1)[1].split('static uint64_t lastReadyAt=0;',1)[0]
            self.assertIn('const OriginalStageHintSource expected{coreEpisode,game,world,state,coreLevel,coreStage};',stage_hint)
            self.assertIn('live.game!=game||live.world!=world||live.state!=state',stage_hint)
            self.assertIn('live.state==live.game+layout::kFrontEnd',stage_hint)
            self.assertIn('OriginalGuestSpanCommitted(world+0x5AE0u,14u)',stage_hint)
            self.assertIn('IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),',stage_hint)
            self.assertIn('stream.episode!=coreEpisode||stream.level!=level||stream.stage!=stage',stage_hint)
            self.assertEqual(stage_hint.count('g_originalStageFileOpen.ActiveEpisode()!=coreEpisode'),2)
            self.assertEqual(stage_hint.count('OriginalModHumanScenes().Retired(coreEpisode)'),2)
            self.assertLess(stage_hint.index('cls,"coopRecordOriginalStageIdentity","(III)V"'),stage_hint.index('if(ConfirmOriginalStageHintPublication('))
            self.assertLess(stage_hint.index('if(ConfirmOriginalStageHintPublication('),stage_hint.index('env->CallVoidMethod(activity,stageMethod,'))
            self.assertNotIn('originalLocalSceneRunning',stage_hint.split('// 2nd independent',1)[0])
            stage_contract=(root/'src/coop/room_original_core_stage_identity_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('witness.MatchedExact(expected.episode,expected.world,expected.level,expected.stage)',stage_contract)
            self.assertIn('if(before<sampledAt||before-sampledAt>350u)return false;',stage_contract)
            self.assertIn('if(!(readCurrent()==expected))return false;',stage_contract)
            self.assertIn('return after>=before&&after-sampledAt<=350u;',stage_contract)
            self.assertNotIn('STORY_READY', (root/'src/coop/room_original_core_stage_identity_contract.hpp').read_text(encoding='utf-8').split('class OriginalCoreStageIdentityWitness')[1])
            self.assertIn('OriginalGuestSpanCommitted(world+0x5AE0u,8u)',eye)
            self.assertIn('kernel::R32(world+0x5AE0u),kernel::R32(world+0x5AE4u)',eye)
            self.assertIn('ObserveOriginalBotPoolSourceHint(coreEpisode,candidateReady',eye)
            pool=(root/'src/coop/room_original_bot_pool_witness.hpp').read_text(encoding='utf-8')
            poolContract=(root/'src/coop/room_original_bot_pool_contract.hpp').read_text(encoding='utf-8')
            span=(root/'src/coop/room_original_guest_span.hpp').read_text(encoding='utf-8')
            self.assertIn('#include "room_original_guest_span.hpp"',pool)
            self.assertIn('mem::IsCommitted(',span)
            self.assertIn('kPoolGlobal=0x002D1980u',pool)
            self.assertIn('kFirst=0xA0u,kStride=0x3C0u,kCount=32u',pool)
            self.assertIn('model!=0u,controller!=0u',pool)
            self.assertIn('CountOriginalBotLookSlots(slots)',pool)
            self.assertIn('ReadOriginalFreeSoldierMask(OriginalBotSlotRead,root,freeBefore)',pool)
            self.assertIn('ReadOriginalFreeSoldierMask(OriginalBotSlotRead,root,freeAfter)',pool)
            self.assertIn('freeAfter!=freeBefore',pool)
            self.assertIn('MarkOriginalBotFreeSlots(slots,freeAfter)',pool)
            self.assertIn('ranges[i]={instance,partA,partB}',pool)
            self.assertIn('MarkOriginalBotDistinctVisualRanges(slots,ranges)',pool)
            self.assertIn('planner.InvalidateUnavailable()',pool)
            self.assertIn('OriginalHumanLookPlanner planner',pool)
            self.assertIn('ReadOriginalBotPoolAvailability(summary,&slots)',pool)
            self.assertIn('code=rosterMask==0x02u?70:',pool)
            self.assertIn('code=75;',pool)
            self.assertNotIn('kernel::W32(',pool)
            self.assertIn('emptyVisualSlots>=3',poolContract)
            self.assertNotIn('CallGuest(',pool+poolContract)
            self.assertNotIn('kernel::W32(',pool+poolContract)
            self.assertIn('code == 64',java)
            self.assertIn('code == 14',java)
            self.assertIn('ORIGINAL_CORE_PHASE_1C_RESOURCE_STREAM_STABLE_SOURCE_HINT_NOT_READY',java)
            self.assertIn('code == 16',java)
            self.assertIn('FIRST_AUTHENTICATED_HOST_WORLD_ON_ORIGINAL_GUEST_GAME_THREAD_NO_RENDERER',java)
            self.assertIn('OriginalCoreRunningPhaseWitness', (root/'src/coop/room_original_core_phase_witness.hpp').read_text(encoding='utf-8'))
            self.assertNotIn('PollOriginalHostHumanInputs(env,activity,cls)',eye)
            verified=(root/'src/coop/room_original_trusted_input_witness.hpp').read_text(encoding='utf-8')
            contract=(root/'src/coop/room_original_trusted_input_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('OriginalHostHumanInbox',contract)
            self.assertIn('coopPollTrustedHumanInputsFromGameThread',verified)
            self.assertIn('kFieldsPerPeer=9',contract)
            self.assertIn('kScopeWords=11,kMaxScopedFrame=kScopeWords+kMaxFrame',contract)
            self.assertIn('OriginalHostHumanInbox::kMaxScopedFrame',verified)
            self.assertIn('scope->participants&(1u<<(id-1))',contract)
            self.assertLess(contract.index('const auto checkedAt=finalClock();'),contract.index('if(roomChanged||epoch_!=epoch){'))
            self.assertIn('scope->session!=scope_.session',contract)
            self.assertIn('(epoch_==epoch&&!scope_.same(*scope))',contract)
            self.assertIn('now>receiveDeadline_[peer]',contract)
            self.assertIn('const auto invalid=[this]()noexcept->unsigned{ClearCommands();return 0;};',contract)
            self.assertLess(contract.index('if(!onOwner())return 0;'),contract.index('const auto invalid='))
            self.assertIn('if(!data||length<2||length>kMaxFrame)return invalid();',contract)
            self.assertIn('if(now<queryStarted)return invalid();',contract)
            self.assertIn('length!=2u+static_cast<size_t>(count)*kFieldsPerPeer)return invalid();',contract)
            self.assertIn('row[8]<-1||row[8]>kMaxReceiveBudgetMs)return invalid();',contract)
            self.assertIn('if(!roomChanged&&epoch_&&epoch<epoch_)return 0;',contract)
            self.assertIn('if(cmd.sequence<=lastSequence_[cmd.peer])continue;',contract)
            neutral=contract.split('void ClearCommands()noexcept{',1)[1].split('uint32_t Epoch()',1)[0]
            self.assertIn('commands_={};lastPoll_={};acceptedAt_={};receiveDeadline_={};',neutral)
            self.assertNotIn('lastSequence_',neutral)
            self.assertNotIn('epoch_=',neutral)
            self.assertLess(verified.index('const auto queryStarted='),verified.index('env->CallObjectMethod(activity,method)'))
            self.assertIn('std::chrono::steady_clock::now(),queryStarted,',verified)
            self.assertIn('[]()noexcept{return std::chrono::steady_clock::now();})!=0)',verified)
            self.assertLess(contract.index('row[8]<-1||row[8]>kMaxReceiveBudgetMs'),contract.index('const auto checkedAt=finalClock();'))
            self.assertLess(contract.index('if(checkedAt<now)return invalid();'),contract.index('if(!owned_){owner_='))
            self.assertLess(contract.index('if(checkedAt<now)return invalid();'),contract.index('if(roomChanged||epoch_!=epoch){'))
            self.assertIn('checkedAt-queryStarted>std::chrono::milliseconds(remaining)',contract)
            self.assertIn('checkedAt-now>kExpiryTime',contract)
            self.assertIn('acceptedAt_[cmd.peer]=now;',contract)
            self.assertIn('receiveDeadline_[cmd.peer]=queryStarted+std::chrono::milliseconds(remaining);',contract)
            self.assertLess(contract.index('lastSequence_[cmd.peer]=cmd.sequence;'),contract.index('checkedAt-queryStarted>std::chrono::milliseconds(remaining)'))
            self.assertIn('inline void ObserveOriginalHostInputTick(uint32_t originalPlayer)',verified)
            self.assertIn('now-last<25',verified)
            self.assertIn('PollOriginalHostHumanInputs(env,activity,cls)',verified)
            self.assertIn('PollOriginalGuestHostWorld(env,activity,cls)',verified)
            self.assertIn('OriginalGuestHostWorld().InvalidateValues();',verified)
            clear_reads=verified.split('const auto clearReads=[]()noexcept{',1)[1].split('};',1)[0]
            self.assertIn('OriginalGuestPadReports().Reset();',clear_reads)
            self.assertIn('OfferOriginalGuestController(env,activity,cls,originalPlayer)',verified)
            pad=(root/'src/coop/room_original_guest_pad_witness.hpp').read_text(encoding='utf-8')
            padContract=(root/'src/coop/room_original_guest_pad_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('reports.Observe(LocalPadTap(),qualified,scope,scene.world,now)',pad)
            self.assertIn('auto& reports=OriginalGuestPadReports();',pad)
            self.assertIn('currentScope,currentScene.world,sendAt);',pad)
            self.assertIn('if(!method){reports.Reset();return;}',pad)
            self.assertIn('if(env->ExceptionCheck()){env->ExceptionClear();reports.Reset();return;}',pad)
            pad_tap=(root/'src/coop/room_original_local_pad_tap.hpp').read_text(encoding='utf-8')
            self.assertIn('class OriginalGuestScopedPadReportGate final',pad_tap)
            capture=pad_tap.split('void Capture(OriginalLocalPadFrame sample,',1)[1].split('OriginalLocalPadFrame Read(',1)[0]
            self.assertIn('captureFloor_=0;',pad_tap)
            self.assertIn('if(!nowMs||nowMs<captureFloor_||',capture)
            self.assertIn('(!timestamp_&&nowMs==captureFloor_)||serial_==UINT64_MAX',capture)
            self.assertLess(capture.index('std::lock_guard guard(lock_);'),capture.index('nowMs<captureFloor_'))
            self.assertLess(capture.index('frame_={};timestamp_=0;return;'),capture.index('++serial_;'))
            self.assertIn('timestamp_=captureFloor_=nowMs;',capture)
            self.assertLess(capture.index('sample.ageMs=0;'),capture.index('frame_=sample;'))
            pad_read=pad_tap.split('OriginalLocalPadFrame ReadAfter(',1)[1].split('void Reset()',1)[0]
            self.assertLess(pad_read.index('std::lock_guard guard(lock_);'),pad_read.index('sample.ageMs=static_cast<uint32_t>(nowMs-timestamp_);'))
            self.assertLess(pad_read.index('nowMs-timestamp_>kFreshMs'),pad_read.index('sample.ageMs=static_cast<uint32_t>(nowMs-timestamp_);'))
            tap_reset=pad_tap.split('    void Reset()noexcept{',1)[1].split('\n    }',1)[0]
            self.assertIn('timestamp_=0;',tap_reset)
            self.assertNotIn('captureFloor_=',tap_reset)
            self.assertIn('if(!SameOriginalGuestCanonicalScope(key_,key)){',pad_tap)
            self.assertIn('Reset();key_=key;',pad_tap)
            self.assertIn('static thread_local OriginalGuestScopedPadReportGate reports;',pad_tap)
            self.assertIn('GuestOriginalLaunchMatch().ReadMatchedKey(key,scene.world)',pad)
            self.assertIn('OriginalModHumanSceneCurrent(scene,now)',pad)
            self.assertIn('IsOriginalWorldRunning(kernel::R32(scene.world+0x5AE0u)',pad)
            self.assertIn('SameOriginalGuestCanonicalScope(scope,currentScope)',pad)
            self.assertLess(pad.index('reports.Observe(LocalPadTap(),qualified,'),
                            pad.index('env->GetMethodID(cls,'))
            self.assertLess(pad.index('SameOriginalGuestCanonicalScope(scope,currentScope)'),
                            pad.index('const auto sendAt='))
            self.assertIn('OriginalModHumanSceneCurrent(currentScene,sendAt)',pad)
            self.assertLess(pad.index('const auto sendAt='),
                            pad.index('report=reports.Observe(LocalPadTap(),true,'))
            self.assertLess(pad.index('report=reports.Observe(LocalPadTap(),true,'),
                            pad.index('QuantizeOriginalGuestPad(report.connected,'))
            self.assertLess(pad.index('QuantizeOriginalGuestPad(report.connected,'),
                            pad.index('env->CallBooleanMethod(activity,method,'))
            self.assertNotIn('input::Poll(0);',pad)
            stagedInput=(root/'native/input.cpp').read_text(encoding='utf-8')
            self.assertIn('const Pad beforeTouch=p;',stagedInput)
            self.assertLess(stagedInput.index('touch::Apply(port, p);'),stagedInput.index('LocalPadTap().Capture({'))
            self.assertLess(stagedInput.index('LocalPadTap().Capture({'),stagedInput.index('if (app::kGame.pad) app::kGame.pad(port, p);'))
            self.assertEqual(stagedInput.count('if (app::kGame.pad) app::kGame.pad(port, p);'),1)
            self.assertIn('OriginalHostPadPortBridge::Route(',stagedInput)
            self.assertIn('port,false,false);',stagedInput)
            self.assertIn('#include "coop/room_original_host_inbox.hpp"',stagedInput)
            self.assertIn('class OriginalHostPadPortBridge final',
                (root/'src/coop/room_original_host_pad_port_bridge.hpp').read_text(encoding='utf-8'))
            self.assertLess(stagedInput.index('OriginalHostPadPortBridge::Route('),
                stagedInput.index('if (app::kGame.pad) app::kGame.pad(port, p);'))
            self.assertIn('FIRST_ORIGINAL_GUEST_TOUCH_INPUT_QUEUED_NOT_GAMEPLAY',java)
            self.assertIn('FIRST_SOURCE_ORIGINAL_GUEST_MERGED_INPUT_QUEUED_NOT_GAMEPLAY',java)
            self.assertIn('ORIGINAL_GUEST_SOURCE_FORWARD_YAW_NOT_AVAILABLE_USING_NEUTRAL',java)
            self.assertIn('ObserveOriginalHostInputTick(me)',stagedInput if False else (root/'src/game/cheats.cpp').read_text(encoding='utf-8'))
            self.assertIn('QuantizeOriginalForwardYaw(',eye)
            self.assertIn('sourceYaw',eye)
            self.assertIn('RotateOriginalSoldierHorizontalBasis(', (root/'src/coop/room_original_live_remote_bot.hpp').read_text(encoding='utf-8'))
            self.assertIn('avatars.add(new RoomWorldSnapshotWire.Avatar(1,bx,by,bz,sourceYaw,padIntentFlags,true))',
               (root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8'))
            self.assertIn('QuantizeOriginalGuestPad(',pad)
            self.assertIn('coopOfferOriginalGuestController',pad)
            self.assertIn('"(IIIIIIIIIIIIIIZZI)Z"',pad)
            self.assertIn('static_cast<jint>(report.connected?report.ageMs:0u)',pad)
            self.assertIn('boolean fire,boolean jump,int sourceAgeMs)',java)
            self.assertIn('x,y,yaw,lookX,lookY,fire,jump,sourceAgeMs);',java)
            self.assertIn('QuantizeOriginalPadAxis',padContract)
            self.assertIn('if(raw>=-4096&&raw<=4096)return 0;',padContract)
            self.assertIn('if(raw==32767)return 1000;',padContract)
            self.assertIn('inline int16_t ExpandOriginalPadAxis(int32_t normalized)noexcept',padContract)
            self.assertIn('if(magnitude>=125&&raw<=4096)raw=4097;',padContract)
            host_pad_plan=(root/'src/coop/room_original_host_remote_pad_plan.hpp').read_text(encoding='utf-8')
            self.assertIn('#include "room_original_guest_pad_contract.hpp"',host_pad_plan)
            self.assertIn('result.lx=ExpandOriginalPadAxis(source.x);result.ly=ExpandOriginalPadAxis(source.y);',host_pad_plan)
            self.assertIn('result.rx=source.lookX;result.ry=source.lookY;',host_pad_plan)
            self.assertNotIn('static int16_t axis(',host_pad_plan)
            self.assertNotIn('CallGuest(',pad+padContract)
            self.assertIn('code == 65',java)
            guest=(root/'src/coop/room_original_guest_host_world_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('coopPollHostWorldSnapshotFromGameThread',guest)
            self.assertIn('DecodeOriginalGuestCanonicalScope(',guest)
            self.assertIn('inbox.IngestScoped(scope,',guest)
            self.assertLess(guest.index('const uint64_t queryStarted='),guest.index('env->CallObjectMethod(activity,method)'))
            self.assertIn("n!=13+6*safe[11]",guest)
            self.assertIn("static_cast<size_t>(n)-kOriginalCanonicalScopeWords-1u,",guest)
            self.assertIn("queryStarted,budget,[]()noexcept{return static_cast<uint64_t>(SDL_GetTicks());})",guest)
            npc_guest=(root/'src/coop/room_original_guest_host_npc_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('DecodeOriginalGuestCanonicalScope(',npc_guest)
            self.assertIn('inbox.IngestScoped(scope,',npc_guest)
            self.assertLess(npc_guest.index('const uint64_t queryStarted='),npc_guest.index('env->CallObjectMethod(activity,method)'))
            self.assertIn('n!=12+6*safe[10]',npc_guest)
            self.assertIn('static_cast<size_t>(n)-kOriginalCanonicalScopeWords-1u,',npc_guest)
            self.assertIn('queryStarted,budget,[]()noexcept{return static_cast<uint64_t>(SDL_GetTicks());})',npc_guest)
            for witness in (guest,npc_guest):
                self.assertLess(witness.index('ReadMatchedKey(captured)'),witness.index('env->CallObjectMethod(activity,method)'))
                self.assertLess(witness.index('env->GetIntArrayRegion('),witness.index('ReadMatchedKey(live)'))
                self.assertIn('!SameOriginalGuestCanonicalScope(captured,scope)',witness)
                self.assertIn('!SameOriginalGuestCanonicalScope(captured,live)',witness)
                self.assertLess(witness.index('!SameOriginalGuestCanonicalScope(captured,live)'),witness.index('inbox.IngestScoped(scope,'))
                self.assertIn('inbox.InvalidateValues();',witness)
                self.assertNotIn('.Clear();',witness)
            npc_contract=(root/'src/coop/room_original_guest_host_npc_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('candidate.sourceScope_=scope;candidate.freshBudget_=remainingMs;',npc_contract)
            self.assertIn('candidate.npcs_!=npcs_',npc_contract)
            self.assertIn('if(owner())receivedAt_=0;',npc_contract)
            self.assertIn('receivedAt_=0;return false;',npc_contract)
            self.assertIn('candidate.tick_<tick_||now<scopedAcceptedAt_',npc_contract)
            self.assertIn('candidate.scopedAcceptedAt_=now;',npc_contract)
            self.assertIn('receivedAt_=scopedAcceptedAt_=0;',npc_contract)
            self.assertIn('const auto reject=[&]()noexcept{receivedAt_=0;return false;};',npc_contract)
            self.assertIn('now-receivedAt_<=freshBudget_',npc_contract)
            self.assertIn('now-receivedAt_>freshBudget_',npc_contract)
            barrier=(root/'src/coop/room_original_guest_canonical_source_barrier.hpp').read_text(encoding='utf-8')
            self.assertIn('players.MatchesSourceScope(key)',barrier)
            self.assertIn('npcs.MatchesSourceScope(key)',barrier)
            guestContract=(root/'src/coop/room_original_guest_host_world_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('OriginalGuestHostWorldInbox',guestContract)
            self.assertIn('kFreshMs=350',guestContract)
            scoped_humans=guestContract.split('bool IngestScoped(',1)[1].split('bool MatchesSourceScope(',1)[0]
            self.assertLess(scoped_humans.index('if(candidate.PlayerMask(now)!=scope.participants)return reject();'),
                            scoped_humans.index('candidate.sourceScope_=scope;'))
            self.assertLess(scoped_humans.index('if(candidate.PlayerMask(now)!=scope.participants)return reject();'),
                            scoped_humans.index('if(SameOriginalGuestCanonicalScope(scope,sourceScope_))'))
            self.assertIn("candidate.sourceScope_=scope;candidate.freshBudget_=remainingMs;",guestContract)
            self.assertIn('candidate.actors_!=actors_',guestContract)
            self.assertIn('if(onOwner())lastAt_=0;',guestContract)
            self.assertIn('lastAt_=0;return false;',guestContract)
            self.assertIn('candidate.tick_<tick_||now<scopedAcceptedAt_',guestContract)
            self.assertIn('candidate.scopedAcceptedAt_=now;',guestContract)
            self.assertIn('lastAt_=scopedAcceptedAt_=0;',guestContract)
            self.assertIn('const auto reject=[&]()noexcept{lastAt_=0;return false;};',guestContract)
            self.assertIn("now-lastAt_<=freshBudget_",guestContract)
            self.assertIn("nowMs-lastAt_>freshBudget_",guestContract)
            for scoped_contract,parsed in ((guestContract,'if(candidate.PlayerMask(now)!=scope.participants)return reject();'),
                                           (npc_contract,'if(!candidate.Ingest(f,n,now))return reject();')):
                ingress=scoped_contract.split('bool IngestScoped(',1)[1].split('bool MatchesSourceScope(',1)[0]
                self.assertLess(ingress.index(parsed),ingress.index('const uint64_t checkedAt=clock();'))
                self.assertLess(ingress.index('const uint64_t checkedAt=clock();'),
                                ingress.index('if(checkedAt<now||checkedAt-now>remainingMs)return reject();'))
                self.assertLess(ingress.index('if(checkedAt<now||checkedAt-now>remainingMs)return reject();'),
                                ingress.index('if(SameOriginalGuestCanonicalScope(scope,sourceScope_))'))
                self.assertLess(ingress.index('if(checkedAt<now||checkedAt-now>remainingMs)return reject();'),
                                ingress.index('*this=candidate;return true;'))
                self.assertIn('candidate.scopedAcceptedAt_=now;',ingress)
            obj=(root/'src/coop/room_original_guest_host_object_witness.hpp').read_text(encoding='utf-8')
            objContract=(root/'src/coop/room_original_guest_host_object_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('coopPollHostObjectEventFromGameThread',obj)
            self.assertIn('GuestOriginalHostObjects().Ingest(',obj)
            rejected_poll=obj.split('if(!GuestOriginalHostObjects().Ingest(',1)[1]
            self.assertLess(rejected_poll.index('GuestOriginalHostObjects().QuarantineRejectedPoll();'),
                            rejected_poll.index('SendSafeWorldCodeToAndroid(103)'))
            self.assertIn('void QuarantineRejectedPoll()noexcept{',objContract)
            self.assertIn('if(owner())poisoned_=true;',objContract)
            object_poll=obj.split('inline void PollHostObjectEventsOnOriginalGuestThread(',1)[1]
            before_call,after_call=object_poll.split('jobject response=env->CallObjectMethod(activity,method,scope,static_cast<jboolean>(canDequeue));',1)
            self.assertIn('"coopPollHostObjectEventFromGameThread","([IZ)[I"',before_call)
            self.assertIn('ReadMatchedKey(key,world)',before_call)
            self.assertIn('ReadMatchedKey(live,world)',before_call)
            self.assertIn('!SameOriginalGuestCanonicalScope(key,live)',before_call)
            self.assertLess(before_call.index('env->SetIntArrayRegion(scope,0,9,fields)'),before_call.index('ReadMatchedKey(live,world)'))
            self.assertIn('env->DeleteLocalRef(scope);return;',before_call)
            self.assertIn('env->DeleteLocalRef(scope);',after_call)
            self.assertLess(before_call.index('GuestOriginalHostObjects().CheckLocalLaunch(key)'),
                            before_call.index('const bool canDequeue=GuestOriginalHostObjects().CanAcceptPolledEvent();'))
            self.assertIn('(!canDequeue&&n!=1)',after_call)
            self.assertIn('!GuestOriginalLaunchMatch().ReadMatchedKey(completed,world)',after_call)
            self.assertIn('!SameOriginalGuestCanonicalScope(key,completed)',after_call)
            self.assertIn('(void)GuestOriginalHostObjects().CheckLocalLaunch(completed);return;',after_call)
            self.assertLess(after_call.index('env->GetIntArrayRegion(arr,0,n,raw.data())'),
                            after_call.index('ReadMatchedKey(completed,world)'))
            self.assertLess(after_call.index('ReadMatchedKey(completed,world)'),
                            after_call.index('if(n==1)'))
            self.assertLess(after_call.index('!SameOriginalGuestCanonicalScope(key,completed)'),
                            after_call.index('GuestOriginalHostObjects().Ingest('))
            self.assertIn('return owner()&&!applying_&&!poisoned_&&count_<kCapacity;',objContract)
            self.assertIn('GuestOriginalHostObjects().CheckLocalLaunch(key)',before_call)
            lookup=before_call.split('jmethodID method=env->GetMethodID(cls,',1)[1].split('const bool canDequeue=',1)[0]
            self.assertNotIn('GuestOriginalHostObjects().Reset()',lookup)
            self.assertIn('if(!method)return;',lookup)
            self.assertIn('const auto unavailable=[&]() noexcept {\n  if(canDequeue)GuestOriginalHostObjects().Reset();',before_call)
            self.assertIn('env->ExceptionClear();unavailable();return;',after_call)
            self.assertIn('if(!response){unavailable();return;}',after_call)
            self.assertIn('env->ExceptionClear();unavailable();env->DeleteLocalRef(arr);return;',after_call)
            self.assertIn('GuestOriginalHostObjects().Reset();env->DeleteLocalRef(arr);return;',after_call)
            self.assertIn('PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,',eye)
            self.assertIn('OriginalGuestHostObjectInbox',objContract)
            self.assertIn('kCapacity=64u',objContract)
            self.assertIn('if(data[0]<=0||data[1]==0||data[4]<=0||data[5]<=0||',objContract)
            self.assertIn('static_cast<uint32_t>(data[1])!=matched.rosterRevision',objContract)
            self.assertNotIn('data[1]<=0',objContract)
            puppet=(root/'src/coop/room_original_live_remote_bot.hpp').read_text(encoding='utf-8')
            puppetAnim=(root/'src/coop/room_original_remote_human_motion_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('applyOriginalSoldierAnimation(ctx,body,now);',puppet)
            self.assertIn('reportVisualGate(2204)',puppet)
            self.assertIn('reportVisualGate(2205)',puppet)
            self.assertIn('reportVisualGate(2207)',puppet)
            self.assertIn('reportVisualGate(2209)',puppet)
            self.assertIn('reportVisualGate(2210)',puppet)
            self.assertIn('ClearOriginalSoldierCallRegisters(call);',puppet)
            self.assertIn('call.eax=call.ecx=call.edx=call.ebx=call.esi=call.edi=0;',puppet)
            self.assertIn('call.eax=blank;call.esi=dstInst;',puppet)
            self.assertIn('call.ecx=replica_;',puppet)
            self.assertNotIn('ctx.eax=replicaInstance_;',puppet)
            self.assertNotIn('ctx.ecx=replica_;ctx.esi=0;',puppet)
            self.assertIn('visualCodesReported_',puppet)
            self.assertNotIn('modelType>255u',puppet)
            self.assertIn('static_cast<uint64_t>(modelType)*0x60u',puppet)
            self.assertIn('ORIGINAL_REMOTE_VISUAL_ORIGINAL_RENDER_THREAD_MISMATCH',java)
            self.assertIn('ORIGINAL_REMOTE_VISUAL_PEER_BODY_MISSING_OR_STALE',java)
            self.assertIn('ORIGINAL_REMOTE_VISUAL_DRAW_METHOD_UNAVAILABLE',java)
            self.assertIn('dispatch::Find(0x0017E130u)',puppet)
            self.assertIn('kernel::CallGuest(call,0x0017E130u,',puppet)
            self.assertIn('CopyOriginalSoldierLookWords(',puppet)
            self.assertIn('slotIdentity_.Matches(',puppet)
            self.assertIn('OriginalFreeSoldierSlot(read,root,blank)',puppet)
            self.assertIn('TM_AR_S_001',puppet)
            self.assertIn('TM_AR_S_MOV',puppet)
            self.assertIn('OriginalRemoteHumanMotionPlan',puppetAnim)
            mod_order=(root/'src/coop/room_mod_human_presentation.hpp').read_text(encoding='utf-8')
            self.assertIn('allLeft &= clip[0] < -clip[3];',mod_order)
            self.assertIn('allRight &= clip[0] > clip[3];',mod_order)
            self.assertIn('allBelow &= clip[1] < -clip[3];',mod_order)
            self.assertIn('allAbove &= clip[1] > clip[3];',mod_order)
            self.assertIn('allLeft||allRight||allBelow||allAbove;',mod_order)
            self.assertIn('if(whollyClipExcluded)continue;',mod_order)
            self.assertIn('streak_>=2',puppetAnim)
            self.assertLess(puppetAnim.index('if(tick<=tick_||atMs<=atMs_)return;'),puppetAnim.index('if(dt>350u){'))
            gap=puppetAnim.split('if(dt>350u){',1)[1].split('}',1)[0]
            self.assertIn('tick_=tick;x_=xCm;z_=zCm;atMs_=atMs;',gap)
            self.assertIn('streak_=0;walking_=pendingWalk_=false;return;',gap)
            self.assertLess(puppetAnim.index('if(dt>350u){'),puppetAnim.index('const bool wantsWalk='))
            self.assertNotIn('kernel::W32(',puppetAnim)
            self.assertNotIn('CallGuest(',puppetAnim)
            physics=(root/'src/coop/room_original_host_physics_proxy_witness.hpp').read_text(encoding='utf-8')
            physicsContract=(root/'src/coop/room_original_host_physics_proxy_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('0x002D45F4u',physics)
            self.assertIn('0x2960u',physics)
            self.assertIn('OriginalGuestSpanCommitted(motion,0xB0u)',physics)
            self.assertIn('ObserveOriginalHostPhysicsProxyReadiness(coreEpisode,',eye)
            self.assertIn('kLeaveForNpc=1u',physicsContract)
            actorGate=(root/'src/coop/room_original_host_extra_actor_witness.hpp').read_text(encoding='utf-8')
            actorContract=(root/'src/coop/room_original_host_extra_actor_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('ObserveOriginalHostExtraActorGate(coreEpisode,world,original_player,',eye)
            self.assertIn('coopHostCommittedOriginalSceneEpochFromGameThread',eye)
            self.assertIn('signedHostSceneEpoch',actorGate)
            self.assertIn('inputs.signedStoryEpoch=signedHostSceneEpoch',actorGate)
            self.assertIn('inputs.inputEpoch=OriginalHostHumanInputs().Epoch()',actorGate)
            signed_epoch=staging.split('public int hostCommittedOriginalSceneEpochFromGameThread(){',1)[1].split('// Called under the session lock',1)[0]
            self.assertIn('originalHostObjectTicketLocked(originalRunningReadyEpisode)',signed_epoch)
            self.assertIn('return t!=null?t.sceneEpoch:0;',signed_epoch)
            host_object_scope=staging.split('private RoomStoryWire.Ticket originalHostObjectTicketLocked(int episode){',1)[1].split('/** Guest consumes',1)[0]
            self.assertIn('episode<=retiredOriginalSceneEpisode',host_object_scope)
            self.assertIn('lastSourceStageAtNs==0',host_object_scope)
            self.assertIn('originalRunningReadyEpisode!=episode',host_object_scope)
            self.assertIn('if(age<0||age>3000000000L)return null;',host_object_scope)
            self.assertIn('t.same(originalRunningReadyTicket)',host_object_scope)
            self.assertNotIn('inputs.signedStoryEpoch=OriginalHostHumanInputs().Epoch()',actorGate)
            self.assertIn('MatchesActorScope(episode,authenticatedMask,signedHostSceneEpoch)',actorGate)
            self.assertIn('OriginalHostHumanInputs().Fresh(peer,command,checkedAt)',actorGate)
            self.assertLess(actorGate.index('ReadOriginalBotPoolAvailability('),
                            actorGate.index('const auto checkedAt='))
            self.assertLess(actorGate.index('inputs.coarseStatus()'),
                            actorGate.index('SendSafeWorldCodeToAndroid('))
            self.assertIn('ReadOriginalHostPhysicsProxyCapacity(',actorGate)
            self.assertIn('ReadOriginalAiTargetPool(',actorGate)
            self.assertIn('ReadOriginalBotPoolAvailability(',actorGate)
            self.assertIn('inputs.coarseStatus()',actorGate)
            self.assertIn('targets.localOriginalPlayerBound',actorContract)
            self.assertIn('appearances.emptyVisualSlots>=n?4:0',actorContract)
            self.assertIn('if(!(hints&4))return 2126;',actorContract)
            self.assertIn('const int resources=inputs.resourceHints()',actorGate)
            self.assertIn('HOST_RESOURCE_HINTS_',java)
            self.assertIn('ORIGINAL_HOST_EXTRA_ACTOR_GATE_SOURCE_ELIGIBLE_NO_GAMEPLAY_ACTOR',java)
            self.assertIn('ReadOriginalLocalControlHints(ControlMemory{},world,localOriginalPlayer)',actorGate)
            self.assertIn('ORIGINAL_LOCAL_CONTROL_OWNER_HOLD_OBSERVED',java)
            self.assertIn('ORIGINAL_LOCAL_CONTROL_SCRIPTED_SHAPE_OBSERVED',java)
            self.assertIn('ORIGINAL_LOCAL_CONTROL_NO_SOURCE_OBSERVED',java)
            self.assertIn('ORIGINAL_LOCAL_CONTROL_PAD_SHAPE_NO_INPUT_PROOF',java)
            self.assertIn('ORIGINAL_LOCAL_CONTROL_SHAPE_UNAVAILABLE',java)
            self.assertIn('guestControls.Sample(guestKey,world,readySourceCurrent',ready_source)
            self.assertIn('ReadOriginalLocalControlHints(LocalControlMemory{},world,original_player)',ready_source)
            self.assertIn('static_cast<int>(2180u+i)',ready_source)
            self.assertIn('GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY',java)
            self.assertNotIn('CallGuest(',actorGate+actorContract)
            self.assertNotIn('kernel::W32(',actorGate+actorContract)
            self.assertNotIn('kernel::W32(',physics+physicsContract)
            self.assertNotIn('CallGuest(',physics+physicsContract)
            self.assertIn('ORIGINAL_HOST_PHYSICS_PROXY_CAPACITY_SOURCE_ELIGIBLE_NO_NEW_ACTOR',java)
            self.assertNotIn('kernel::W32(',obj+objContract)
            self.assertNotIn('CallGuest(',obj+objContract)
            app=(root/'app/src/main/java/com/racas/black/coop/RoomAppRooms.java').read_text(encoding='utf-8')
            self.assertIn('pollOriginalHostObjectEventFrameFromGameThread(scope,allowDequeue)',app)
            self.assertIn('coopPollHostObjectEventFromGameThread(int[] scope,boolean allowDequeue)',java)
            object_poll=staging.split('private int[] pollOriginalHostObjectEventFrameLocked(int[] scope,boolean allowDequeue,boolean scoped){',1)[1].split('public boolean isOriginalHostObjectScopeCurrentFromGameThread(',1)[0]
            self.assertLess(object_poll.index('RoomStoryWire.Ticket identity=originalGuestSourceTicketLocked(false);'),
                            object_poll.index('if(!allowDequeue)return new int[]{0};'))
            self.assertLess(object_poll.index('if(!allowDequeue)return new int[]{0};'),
                            object_poll.index('client.pollHostObjectEvent(ticket)'))
            self.assertLess(object_poll.index('if(scoped&&!originalObjectPollScopeMatchesLocked(ticket,scope))return new int[]{-1};'),
                            object_poll.index('if(!allowDequeue)return new int[]{0};'))
            self.assertIn('(scoped&&!originalObjectPollScopeMatchesLocked(identity,scope))?-1:-2',object_poll)
            exact_poll=staging.split('private boolean originalObjectPollScopeMatchesLocked(',1)[1].split('private int[] pollOriginalHostObjectEventFrameLocked(',1)[0]
            for field in range(9):
                self.assertIn('scope['+str(field)+']',exact_poll)
            self.assertIn('java.security.MessageDigest.isEqual(roster.session,ticket.session())',exact_poll)
            self.assertIn('RoomWire.storySlot(roster,roster.self)==scope[7]',exact_poll)
            object_scope=staging.split('public boolean isOriginalHostObjectScopeCurrentFromGameThread(',1)[1].split('public boolean bindOriginalObjectiveIdsFromGameThread(',1)[0]
            self.assertLess(object_poll.index('RoomStoryWire.Ticket ticket=originalGuestSourceTicketLocked();'),object_poll.index('client.pollHostObjectEvent(ticket)'))
            self.assertLess(object_poll.index('RoomStoryWire.Ticket identity=originalGuestSourceTicketLocked(false);'),object_poll.index('client.pollHostObjectEvent(ticket)'))
            self.assertEqual(staging.count('originalGuestSourceTicketLocked(false)'),1)
            self.assertIn('if(requireFresh&&(age<0||age>3000000000L))return null;',staging)
            self.assertIn('if(raw[0]!=0&&raw[0]!=-2)GuestOriginalHostObjects().Reset();',obj)
            self.assertIn('RoomStoryWire.Ticket ticket=originalGuestSourceTicketLocked();',object_scope)
            objective_scoped_publish=staging.split('public boolean publishScopedOriginalHostObjectiveSnapshotFromGameThread(',1)[1].split('public boolean publishOriginalHostObjectiveSnapshotFromGameThread(',1)[0]
            self.assertIn('originalHostObjectTicketLocked(localEpisode)',objective_scoped_publish)
            self.assertIn('if(sourceAgeMs<0)return false;',objective_scoped_publish)
            self.assertIn('final long budgetNs=RoomTls.Server.ObjectivePublication.QUEUE_TTL_NS;',objective_scoped_publish)
            self.assertIn('if(nativeAgeNs>budgetNs||callbackAge<0||callbackAge>budgetNs-nativeAgeNs)return false;',objective_scoped_publish)
            self.assertIn('level,stage,sequence,records,callbackAtNs-nativeAgeNs);',objective_scoped_publish)
            self.assertLess(objective_scoped_publish.index('!java.util.Arrays.equals(expected,originalHostPropTicketValues(t))'),
                            objective_scoped_publish.index('host.offerOriginalObjectiveSnapshot(t,sequence,records,sourceAtNs)'))
            objective_publish=staging.split('public boolean publishOriginalHostObjectiveSnapshotFromGameThread(',1)[1].split('public RoomObjectiveChunks.Snapshot readHostObjectivesFromGameThread()',1)[0]
            objective_read=staging.split('public RoomObjectiveChunks.Snapshot readHostObjectivesFromGameThread()',1)[1].split('public boolean isHostObjectiveSnapshotCurrentFromGameThread(',1)[0]
            self.assertLess(objective_publish.index('System.nanoTime()-lastSourceStageAtNs<0'),objective_publish.index('originalHostObjectTicketLocked(localEpisode)'))
            self.assertLess(objective_publish.index('originalHostObjectTicketLocked(localEpisode)'),objective_publish.index('host.offerObjectiveSnapshot(t,sequence,records)'))
            self.assertLess(objective_read.index('RoomStoryWire.Ticket t=originalGuestSourceTicketLocked();'),objective_read.index('client.latestObjectiveSnapshot(t)'))
            self.assertIn('return originalObjectiveCompletionCurrentLocked(t,value)?value:null;',objective_read)
            objective_final=staging.split('private boolean originalObjectiveCompletionCurrentLocked(',1)[1].split('public boolean isHostObjectiveSnapshotCurrentFromGameThread(',1)[0]
            self.assertIn('selected.ticket.same(expected)',objective_final)
            self.assertIn('expected.same(originalObjectiveBindingTicket)',objective_final)
            self.assertIn('originalRunningReadyEpisode==originalObjectiveBindingEpisode',objective_final)
            self.assertIn('expected.same(originalGuestSourceTicketLocked())&&\n            client.latestObjectiveSnapshot(expected)==selected;',objective_final)
            objective_latest=tls.split('public RoomObjectiveChunks.Snapshot latestObjectiveSnapshot(',1)[1].split('private void clearObjectivesLocked()',1)[0]
            self.assertIn('currentCanonicalTicketLocked(exact)&&!objectiveSourceRevoked&&',objective_latest)
            roster_publish=tls.split('void publish(RoomWire.State next)throws IOException{',1)[1].split('private void receive(){',1)[0]
            self.assertIn('synchronized(lifecycle){',roster_publish)
            self.assertLess(roster_publish.index('if(closed.get())return;'),roster_publish.index('view=next;'))
            self.assertLess(roster_publish.index('next.revision<old.revision'),roster_publish.index('boolean invalidated='))
            self.assertIn('!MessageDigest.isEqual(next.session,old.session)',roster_publish)
            self.assertIn('!MessageDigest.isEqual(next.nonce,old.nonce)',roster_publish)
            self.assertLess(roster_publish.index('if(next.revision==old.revision){'),roster_publish.index('next.players.size()!=old.players.size()'))
            self.assertLess(roster_publish.index('next.players.size()!=old.players.size()'),roster_publish.index('before.id!=after.id||!before.name.equals(after.name)'))
            self.assertLess(roster_publish.index('before.id!=after.id||!before.name.equals(after.name)'),roster_publish.index('boolean invalidated='))
            self.assertLess(roster_publish.index('story.rosterRevision!=next.revision'),roster_publish.index('story=null;'))
            self.assertLess(roster_publish.index('story=null;'),roster_publish.index('view=next;'))
            self.assertLess(roster_publish.index('objectEvents.clear();'),roster_publish.index('view=next;'))
            self.assertLess(roster_publish.index('clearObjectivesLocked();'),roster_publish.index('view=next;'))
            roster_receive=tls.split('if(packet.type!=RoomWire.ROSTER)',1)[1].split('}catch(IOException|RuntimeException e)',1)[0]
            self.assertIn('publish(next);',roster_receive)
            self.assertNotIn('synchronized(lifecycle)',roster_receive)
            object_poll=tls.split('private RoomObjectEventWire.Event pollHostObjectEventLocked(',1)[1].split('/**',1)[0]
            self.assertLess(object_poll.index('!currentCanonicalTicketLocked(expected)'),object_poll.index('objectEvents.removeFirst()'))
            self.assertIn('objectiveSnapshotAtNs!=0&&age>=0&&age<=OBJECTIVE_TTL_NS?',objective_latest)
            self.assertIn('originalObjectiveCompletionCurrentLocked(retained.ticket,retained);',staging)
            self.assertIn('ORIGINAL_GUEST_HOST_OBJECT_EVENT_INBOX_NOT_NATIVE_DOOR_APPLIED',java)
            self.assertNotIn('CallGuest(',guest+guestContract)
            self.assertIn('auto& inbox=OriginalHostHumanInputs()',verified)
            self.assertIn('inbox.IngestScoped(safe.data()',verified)
            self.assertIn('SendSafeWorldCodeToAndroid(15)',verified)
            self.assertIn('code == 15',java)
            self.assertIn('FIRST_AUTHENTICATED_HUMAN_INPUT_ON_ORIGINAL_GAME_THREAD_NO_ACTOR',java)
            self.assertIn('session.drainOriginalHostInputsFromGameThread(before.ticket)',app)
            self.assertIn('new int[13+items.size()*9]',app)
            self.assertIn('frame[11]=after.ticket.sceneEpoch;',app)
            self.assertIn('frame[12]=items.size();',app)
            self.assertIn('int at=13+i*9;',app)
            self.assertIn('session.originalHostInputEnvelopeFromGameThread(after.ticket)',app)
            self.assertIn('System.arraycopy(identity,0,frame,0,11);',app)
            self.assertIn('if(active!=session)return new int[]{0,0};',app)
            input_envelope=staging.split('public int[] originalHostInputEnvelopeFromGameThread(',1)[1].split('private boolean originalHostInputScopeCurrentLocked(',1)[0]
            self.assertIn('if(!originalHostInputScopeCurrentLocked(expected))return null;',input_envelope)
            self.assertIn('java.nio.ByteBuffer.wrap(expected.session())',input_envelope)
            self.assertIn('return new int[]{originalRunningReadyEpisode,expected.mission,expected.stage,',input_envelope)
            self.assertIn('RoomTls.remainingInputFreshMs(trusted.receivedAtMs,',app)
            self.assertIn('frame[at+8]=remaining',app)
            self.assertIn('session.originalHostInputScopeCurrentFromGameThread(after.ticket)',app)
            self.assertIn('source==null||!after.committed',app)
            self.assertNotIn('session.drainHumanInputsFromGameThread()',app)
            self.assertIn('observeOriginalStageIdentityFromGameThread(episode,level,stage)',app)
            self.assertIn('ORIGINAL_CORE_STREAM_STAGE_IDENTITY_CACHED_NOT_SCENE_READY',app)
            self.assertIn('originalStageCandidateFromGameThread()', (root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8'))
            self.assertIn('hostAppearancePeerMaskFromGameThread()',app)
            self.assertIn('hostAppearancePeerMaskFromGameThread()', (root/'app/src/main/java/com/racas/black/coop/RoomSession.java').read_text(encoding='utf-8'))
            self.assertIn('session.pollOriginalGuestHumanWorldFrameFromGameThread()',app)
            self.assertIn('s.pollOriginalGuestNpcWorldFrameFromGameThread()',app)
            self.assertIn('int[] frame=originalGuestCanonicalEnvelopeLocked(before,roster,timed);',staging)
            self.assertIn('originalRunningReadyEpisode!=lastSourceStage.originalEpisode',staging)
            guest_source=staging.split('private RoomStoryWire.Ticket originalGuestSourceTicketLocked(){',1)[1].split('private int[] originalGuestCanonicalEnvelopeLocked(',1)[0]
            self.assertLess(guest_source.index('originalRunningReadyEpisode<=retiredOriginalSceneEpisode'),
                            guest_source.index('RoomStoryWire.Ticket t=client.storyTicket();'))
            self.assertLess(guest_source.index('lastSourceStageAtNs==0'),
                            guest_source.index('long age=System.nanoTime()-lastSourceStageAtNs;'))
            human_poll=staging.split('public int[] pollOriginalGuestHumanWorldFrameFromGameThread(){',1)[1].split('public int[] pollOriginalGuestNpcWorldFrameFromGameThread(){',1)[0]
            npc_poll=staging.split('public int[] pollOriginalGuestNpcWorldFrameFromGameThread(){',1)[1].split('private RoomWorldSnapshotWire.Snapshot currentPublishedEyeWorld(',1)[0]
            self.assertIn('return frame!=null&&before.same(originalGuestSourceTicketLocked())&&\n                    client.worldReceivedCurrent(before,received)?frame:empty;',human_poll)
            self.assertIn('return scoped!=null&&before.same(originalGuestSourceTicketLocked())&&\n                client.npcReceivedCurrent(before,received)?scoped:empty;',npc_poll)
            self.assertLess(human_poll.index('int[] frame=originalGuestCanonicalEnvelopeLocked(before,roster,timed);'),human_poll.index('return frame!=null&&before.same(originalGuestSourceTicketLocked())&&'))
            self.assertLess(npc_poll.index('int[] scoped=originalGuestCanonicalEnvelopeLocked(before,client.snapshot(),frame);'),npc_poll.index('return scoped!=null&&before.same(originalGuestSourceTicketLocked())&&'))
            guest_pad_java=app.split('public static boolean offerOriginalGuestControllerFromGameThread(',1)[1].split('public static void shutdown()',1)[0]
            self.assertIn('session.offerNextScopedOriginalGuestInputFromGameThread(ticket,episode,level,stage,',guest_pad_java)
            self.assertLess(guest_pad_java.index('final long callbackAtNs=System.nanoTime();'),guest_pad_java.index('synchronized(RoomAppRooms.class)'))
            self.assertLess(guest_pad_java.index('sourceAgeMs<0||sourceAgeMs>250'),guest_pad_java.index('session.offerNextScopedOriginalGuestInputFromGameThread('))
            self.assertIn('x,y,yaw,lookX,lookY,fire,jump,callbackAtNs,sourceAgeMs);',guest_pad_java)
            pad_producer=staging.split('public boolean offerNextScopedOriginalGuestInputFromGameThread(',1)[1].split('/** Scoped fixture entry:',1)[0]
            self.assertIn('synchronized(lock){',pad_producer)
            self.assertLess(pad_producer.index('if(!validStoryThread()||expected==null)return false;'),pad_producer.index('final int sequence=previous+1;'))
            self.assertIn('expected.same(localPadTransportTicket)?localPadTransportSequence:0',pad_producer)
            self.assertIn('callbackAtNs,sourceAgeMs))return false;',pad_producer)
            self.assertLess(pad_producer.index('callbackAtNs,sourceAgeMs))return false;'),pad_producer.index('localPadTransportSequence=sequence;'))
            self.assertNotIn('padSequence',app)
            self.assertIn('if(sourceAgeMs<0||sourceAgeMs>250||System.nanoTime()-callbackAtNs<0)return false;',staging)
            self.assertIn('final long sourceAtNs=callbackAtNs-sourceAgeMs*1000000L;',staging)
            self.assertIn('revision,token,slot,participants,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs);',staging)
            scoped_pad=staging.split('public boolean offerScopedOriginalGuestInputFromGameThread(',1)[1].split('/** Scoped fixture entry:',1)[0]
            self.assertLess(scoped_pad.index('!current.same(expected)||episode!=originalRunningReadyEpisode'),scoped_pad.index('client.offerScopedOriginalHumanInput(current,seq,x,y,yaw,lookX,lookY,fire,jump,sourceAtNs)'))
            self.assertIn('RoomStoryWire.Ticket current=originalGuestSourceTicketLocked();',staging)
            self.assertIn('!current.same(expected)||episode!=originalRunningReadyEpisode',staging)
            self.assertIn('padTicket.same(story.ticket)',app)
            self.assertEqual(staging.count('localPadTransportTicket=null;localPadTransportSequence=0;'),2)
            self.assertIn('before.ticket.same(after.ticket)',app)
            self.assertIn('input.matches(after.ticket)',app)
            self.assertNotIn('reportSceneLoadedFromGameThread',app+verified+contract)
            self.assertNotIn('reportSceneLoadedFromGameThread',stream+stream_guard)
            self.assertLess(difficulty.index('const uint32_t originalLaunchEpisode='),difficulty.index('__imp__sub_00124CF0(ctx, base);'))
            self.assertLess(difficulty.index('__imp__sub_00124CF0(ctx, base);'),difficulty.index('blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode)'))
            self.assertIn('kernel::R16(0x2EC598)',difficulty_witness)
            self.assertNotIn('kernel::R32(0x2D0D60)',difficulty_witness)
            self.assertIn('const int c=EncodeOriginalMissionFieldEvent(3,hints.menuCandidate,folder)',eye)
            self.assertIn('hints.launchBeforeCandidate',eye)
            self.assertIn('hints.launchAfterCandidate',eye)
            self.assertIn('code >= 100 && code <= 423',java)
            self.assertIn('code >= 500 && code <= 2029',java)
            self.assertIn('originalStreamingStageFromGameThread(code)',java)
            self.assertIn('if(code<500||code>2029)return;',stage)
            self.assertIn('code>423',stage)
            self.assertIn('#include "kernel/coop_stage_resource_contract.hpp"',difficulty_witness)
            self.assertIn('ClassifyOriginalLaunchDifficulty',difficulty_guard)
            self.assertNotIn('reportSceneLoadedFromGameThread',difficulty_guard+difficulty_witness)
            self.assertNotIn('reportSceneLoadedFromGameThread',difficulty)
            self.assertIn('#include "coop/room_world_tick.hpp"',native)
            witness=(root/'src/coop/room_world_tick.hpp').read_text(encoding='utf-8')
            guard=(root/'src/coop/world_tick_contract.hpp').read_text(encoding='utf-8')
            self.assertIn('WorldTickObserver observer;',witness)
            self.assertIn('SDL_GetAndroidJNIEnv()',witness)
            self.assertIn('std::atomic<uint32_t>',guard)
            self.assertNotIn('reportSceneLoadedFromGameThread',witness)
            self.assertNotIn('acknowledgeSceneLoaded',witness)
            # This observes the genuine title's D3D shader input declaration,
            # not a shader program, original vertex buffer or claimed skinned NPC.
            shader_source=(root/'src/d3d/d3d8.cpp').read_text(encoding='utf-8')
            self.assertIn('gpu::ParseDeclaration(*vs);',shader_source)
            self.assertIn('blackcoop::ObserveOriginalGpuDecl(*vs)',shader_source)
            self.assertIn('blackcoop::ObserveOriginalGpuDraw(g_state, false)',shader_source)
            self.assertIn('blackcoop::ObserveOriginalGpuDraw(g_state, true)',shader_source)
            # Both hooks must be immediately adjacent to the unchanged
            # original backend draw, not a synthetic draw or a side path.
            self.assertIn('''    if (g_backend && a[2] != 0)
        blackcoop::ObserveOriginalGpuDraw(g_state, false); // bounded draw witness
    if (g_backend) g_backend->Draw(g_state, a[0], a[1], a[2], nullptr);''',shader_source)
            self.assertIn('''    if (g_backend && a[1] != 0)
        blackcoop::ObserveOriginalGpuDraw(g_state, true); // bounded indexed witness
    if (g_backend) g_backend->Draw(g_state, a[0], 0, a[1], indices);''',shader_source)
            self.assertIn('if (g_backend) g_backend->Draw(g_state, a[0], a[1], a[2], nullptr)',shader_source)
            self.assertIn('if (g_backend) g_backend->Draw(g_state, a[0], 0, a[1], indices)',shader_source)
            self.assertIn('#include "coop/gpu_decl_witness.hpp"',shader_source)
            gpu_guard=(root/'src/coop/gpu_decl_contract.hpp').read_text(encoding='utf-8')
            gpu_reporter=(root/'src/coop/gpu_decl_witness.hpp').read_text(encoding='utf-8')
            self.assertIn('gpu_probe::Classify(desc)',gpu_reporter)
            self.assertIn('static gpu_probe::Once observed',gpu_reporter)
            self.assertIn('kStride36',gpu_guard)
            self.assertIn('SendSafeWorldCodeToAndroid(9)',gpu_reporter)
            self.assertIn('gpu_probe::ClassifyBoundDraw(desc,bound,indexed)',gpu_reporter)
            self.assertIn('static gpu_probe::Once observedDraws',gpu_reporter)
            self.assertIn('SendSafeWorldCodeToAndroid(12)',gpu_reporter)
            self.assertIn('kDrawPacked12And20SameStream',gpu_guard)
            self.assertNotIn('reportSceneLoadedFromGameThread',gpu_guard+gpu_reporter)
            self.assertNotIn('acknowledgeSceneLoaded',gpu_guard+gpu_reporter)
    def test_pinned_original_difficulty_crlf_on_windows(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            target=root/'src/game/difficulty.cpp'
            original=target.read_bytes().replace(b'\r\n',b'\n')
            target.write_bytes(original.replace(b'\n',b'\r\n'))
            changed=prepare(root)
            self.assertIn('src/game/difficulty.cpp',changed)
            fixed=target.read_text(encoding='utf-8')
            self.assertIn('X86_FUNC(sub_001EDC90)',fixed)
            self.assertIn('blackcoop::ObserveOriginalStreamingStageEntry()',fixed)
            self.assertIn('blackcoop::ObserveOriginalLaunchReturn(originalLaunchEpisode)',fixed)
            self.assertEqual(fixed.count('__imp__sub_001EDC90(ctx, base)'),1)
            self.assertNotIn('reportSceneLoadedFromGameThread',fixed)

    def test_fail_closed_on_changed_anchor(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            p=root/'src/game/options_menu.cpp'
            p.write_text(p.read_text(encoding='utf-8').replace('    const Row* row = g_page.rows[g_page.top + slot];',
                                                    '    const Row* row = g_page.rows.at(g_page.top + slot);'),encoding='utf-8')
            # Base probe read-only transform must reject this upstream drift.
            before={str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()}
            with self.assertRaises(ValueError):prepare(root)
            self.assertEqual(before,{str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()})
    def test_prior_frame_wait_drift_is_atomic(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            p=root/'src/d3d/render_thread.cpp'
            p.write_text(p.read_text().replace('Wait(last_present_,','Wait(id,',1))
            before={str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()}
            with self.assertRaises(ValueError):prepare(root)
            self.assertEqual(before,{str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()})
    def test_backend_lifetime_drift_is_atomic(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            p=root/'src/d3d/d3d8.cpp'
            p.write_text(p.read_text().replace('    if (g_backend) return;','    g_backend.reset();',1))
            before={str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()}
            with self.assertRaises(ValueError):prepare(root)
            self.assertEqual(before,{str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()})
    def test_no_overwrite_on_second_transform(self):
        with tempfile.TemporaryDirectory() as directory:
            root=pathlib.Path(directory)
            self.source(root)
            prepare(root)
            before={str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()}
            with self.assertRaises(ValueError):prepare(root)
            self.assertEqual(before,{str(p.relative_to(root)):p.read_bytes() for p in root.rglob('*') if p.is_file()})
