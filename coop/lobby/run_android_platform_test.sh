#!/usr/bin/env bash
set -euo pipefail
: "${ANDROID_HOME:?Android SDK required}"
: "${RUNNER_TEMP:?Temporary runner directory required}"
out="$RUNNER_TEMP/black-tls-platform"
mkdir -p "$out/classes" "$out/dex"
source "$(dirname "${BASH_SOURCE[0]}")/platform/stop_owned_emulator.sh"
cleanup() {
    local code=$?
    if [[ "$code" != 0 && -f "$out/emulator.log" ]]; then tail -100 "$out/emulator.log"; fi
    if [[ -n "${emulator_pid:-}" ]]; then
        if stop_owned_emulator "$emulator_pid"; then
            echo "BO_TLS_OWNED_EMULATOR_EXITED_BEFORE_CLEANUP"
        elif [[ "$code" == 0 ]]; then
            code=1
        fi
    fi
    if ! rm -f "$out/signing.p12" && [[ "$code" == 0 ]]; then code=1; fi
    exit "$code"
}
trap cleanup EXIT
sdk="$ANDROID_HOME/cmdline-tools/latest/bin"
"$sdk/sdkmanager" --install 'platforms;android-34' 'build-tools;34.0.0' 'system-images;android-29;default;x86_64' 'platform-tools' 'emulator' </dev/null
jar="$ANDROID_HOME/platforms/android-34/android.jar"
bt="$ANDROID_HOME/build-tools/34.0.0"
javac --release 8 -Xlint:all,-options -Werror -cp "$jar" -d "$out/classes" \
    coop/lobby/java/com/racas/black/coop/*.java \
    coop/lobby/android/com/racas/black/coop/RoomIdentity.java \
    coop/lobby/android/com/racas/black/coop/RoomAppRooms.java \
    coop/lobby/android/com/racas/black/coop/RoomNameRaster.java \
    coop/lobby/android/com/racas/black/coop/RoomNameMaskCache.java \
    coop/lobby/android/com/racas/black/coop/RoomDiagnostics.java \
    coop/lobby/android/com/racas/black/coop/RoomGameShots.java \
    coop/lobby/android/com/racas/black/coop/RoomOverlay.java \
    coop/lobby/platform/PlatformInstrumentation.java \
    coop/lobby/platform/RoomHarnessActivity.java \
    coop/lobby/platform/RoomLobbyActivity.java
if command -v rg >/dev/null 2>&1; then
    rg --files "$out/classes" -g '*.class' > "$out/class-list.txt"
else
    find "$out/classes" -type f -name '*.class' > "$out/class-list.txt"
fi
mapfile -t classes < "$out/class-list.txt"
(( ${#classes[@]} > 0 ))
"$bt/d8" --lib "$jar" --min-api 29 --output "$out/dex" "${classes[@]}"
"$bt/aapt2" link -I "$jar" --manifest coop/lobby/platform/AndroidManifest.xml -o "$out/unsigned.apk"
zip -q -j "$out/unsigned.apk" "$out/dex/classes.dex"
"$bt/zipalign" -f 4 "$out/unsigned.apk" "$out/aligned.apk"
keytool -genkeypair -alias test -keyalg RSA -keysize 2048 -validity 2 -dname CN=TestFixture -storetype PKCS12 -keystore "$out/signing.p12" -storepass test-only -keypass test-only -noprompt
"$bt/apksigner" sign --ks "$out/signing.p12" --ks-pass pass:test-only --key-pass pass:test-only --out "$out/test.apk" "$out/aligned.apk"
# Use one explicit AVD registry for Java avdmanager and the native emulator.
export ANDROID_USER_HOME="$out/android-user"
export ANDROID_EMULATOR_HOME="$ANDROID_USER_HOME"
export ANDROID_AVD_HOME="$out/avds"
mkdir -p "$ANDROID_USER_HOME" "$ANDROID_AVD_HOME"
# All files are synthetic test code. No game data or production identities enter this job.
printf 'no\n' | "$sdk/avdmanager" create avd --force -n black_tls -p "$ANDROID_AVD_HOME/black_tls.avd" -k 'system-images;android-29;default;x86_64'
"$ANDROID_HOME/emulator/emulator" -list-avds | tee "$out/avd-list.txt"
grep -qx 'black_tls' "$out/avd-list.txt"
if [[ -e /dev/kvm ]]; then sudo chmod 666 /dev/kvm; ls -l /dev/kvm; fi
"$ANDROID_HOME/emulator/emulator" -accel-check || true
"$ANDROID_HOME/emulator/emulator" -avd black_tls -no-window -gpu swiftshader_indirect -no-audio -no-boot-anim -no-snapshot -memory 2048 -cores 2 -wipe-data > "$out/emulator.log" 2>&1 &
emulator_pid=$!
adb="$ANDROID_HOME/platform-tools/adb"
# ADB can hang indefinitely if a launched emulator never becomes ONLINE.
# Every adb invocation MUST be bounded with TERM and a hard KILL fallback.
timeout -k 3s 12s "$adb" start-server
booted=false
for ((i=0;i<65;i++)); do
    if ! kill -0 "$emulator_pid" 2>/dev/null; then
        echo "Emulator exited before boot"; tail -100 "$out/emulator.log"; exit 1
    fi
    state="$(timeout -k 2s 5s "$adb" -s emulator-5554 get-state 2>/dev/null || true)"
    if [[ "$state" == device ]]; then
        completed="$(timeout -k 2s 5s "$adb" -s emulator-5554 shell getprop sys.boot_completed 2>/dev/null | tr -d '\r' || true)"
        if [[ "$completed" == 1 ]]; then booted=true; break; fi
    fi
    if (( i % 10 == 0 )); then
        echo "Emulator boot poll $i/65: ADB state=${state:-unavailable}"
        timeout -k 2s 5s "$adb" devices -l || true
        tail -12 "$out/emulator.log" || true
    fi
    sleep 2
done
if [[ "$booted" != true ]]; then
    echo "Emulator failed to boot in bounded ADB poll"
    tail -120 "$out/emulator.log"
    exit 1
fi
# Android SDK adb may stall in its incremental/streaming install server
# even though the emulator has booted. Stage as an ordinary shell-owned file
# and ask PackageManager to install it directly. No game assets are involved.
remote=/data/local/tmp/bo_coop_tls_platform.apk
timeout -k 5s 40s "$adb" -s emulator-5554 push "$out/test.apk" "$remote"
# sys.boot_completed can precede PackageManager readiness on a cold AVD.
package_ready=false
for attempt in {1..12}; do
    if timeout -k 2s 8s "$adb" -s emulator-5554 shell cmd package list packages android 2>/dev/null | tr -d '\r' | grep -q '^package:android$'; then
        package_ready=true
        break
    fi
    echo "Waiting for Android PackageManager service ($attempt/12)"
    sleep 2
done
if [[ "$package_ready" != true ]]; then
    echo "Emulator PackageManager never became ready"
    exit 1
fi
installed=false
for attempt in {1..3}; do
    result="$(timeout -k 5s 35s "$adb" -s emulator-5554 shell pm install -r -t "$remote" 2>&1 | tr -d '\r')" || result=""
    if [[ "$result" == *Success* ]]; then
        installed=true
        break
    fi
    existing="$(timeout -k 2s 8s "$adb" -s emulator-5554 shell pm path org.bocoop.black.tlsplatform 2>/dev/null || true)"
    if [[ "$existing" == *package:* ]]; then
        installed=true
        break
    fi
    echo "Bounded PackageManager install retry $attempt/3 (cold AVD service)"
    sleep 3
done
if [[ "$installed" != true ]]; then
    echo "Synthetic APK could not be installed; no owner game code executed"
    exit 1
fi
echo 'BO_TLS_ANDROID_PACKAGE_INSTALL_PASS'
timeout -k 3s 10s "$adb" -s emulator-5554 shell rm -f "$remote" || true
timeout -k 5s 90s "$adb" -s emulator-5554 shell am instrument -w -r org.bocoop.black.tlsplatform/com.racas.black.coop.PlatformInstrumentation | tee "$out/result.txt"
if command -v rg >/dev/null 2>&1; then
    passed=$(rg -c 'TLS_PLATFORM_PASS' "$out/result.txt" || true)
else
    passed=$(grep -c 'TLS_PLATFORM_PASS' "$out/result.txt" || true)
fi
if [[ "$passed" != 1 ]] || ! grep -q "ROOM_NAME_RASTER_ANDROID_PASS" "$out/result.txt" || ! grep -q "ROOM_NAME_MASK_SCOPE_ASYNC_PASS" "$out/result.txt" || ! grep -q "ROOM_NAME_MASK_BOUNDED_RECOVERY_ANDROID_PASS" "$out/result.txt" || ! grep -q "ROOM_LATER_MISSION_MANUAL_CONTINUE_PASS" "$out/result.txt" || ! grep -q "LEVEL_ZERO_OTHER_STAGE_MANUAL_RETURN_ANDROID_PASS" "$out/result.txt" || ! grep -q "HOST_NEXT_STAGE_READY_LABEL_ANDROID_PASS" "$out/result.txt" || ! grep -q "GUEST_LOCAL_SOURCE_STATUS_ANDROID_PASS" "$out/result.txt" || ! grep -q "GUEST_OBSERVED_STAGE_MISMATCH_ANDROID_PASS" "$out/result.txt" || ! grep -q "GUEST_LATER_MISSION_READY_DISPLAY_ANDROID_PASS" "$out/result.txt" || ! grep -q "HOST_PENDING_STORY_WITHDRAWAL_ANDROID_PASS" "$out/result.txt" || ! grep -q "HOST_FIRST_STAGE_START_ELIGIBILITY_ANDROID_PASS" "$out/result.txt" || ! grep -q "GUEST_FIRST_STAGE_READY_DISPLAY_ANDROID_PASS" "$out/result.txt" || ! grep -q "ROOM_STORY_ROSTER_LABEL_ANDROID_PASS" "$out/result.txt"; then
    timeout -k 3s 10s "$adb" -s emulator-5554 logcat -d -s BlackTlsPlatform:E AndroidRuntime:E || true
    exit 1
fi
