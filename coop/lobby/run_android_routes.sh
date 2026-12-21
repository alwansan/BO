#!/usr/bin/env bash
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
# Disposable Android 14 lab only. No game files, application install or room secrets.
set -euo pipefail
umask 077
: "${ANDROID_HOME:?}" "${R8_JAR:?Use the official R8 8.7.18 jar}" "${ANDROID_SERIAL:?Select one lab endpoint}"
[[ ${BO_DISPOSABLE_ANDROID:-} == 1 ]] || exit 2
[[ $(adb shell getprop ro.build.version.sdk | tr -d '\r') == 34 ]] || exit 2
cd "$(dirname "$0")"
sdk="$ANDROID_HOME/platforms/android-34/android.jar"
out=$(mktemp -d)
remote=
cleanup() {
    if [[ -n $remote ]]; then
        adb shell rm -f "$remote/test.p12" "$remote/stage.jar" || return 1
        adb shell rmdir "$remote" || return 1
    fi
}
trap 'result=$?; rm -rf -- "$out"; cleanup || result=1; exit "$result"' EXIT
mkdir "$out/classes"
javac --release 11 -g -d "$out/classes" java/com/racas/black/coop/*.java test/{PresenceTest,TlsRoomTest}.java
javac --release 17 -g -cp "$out/classes" -d "$out/classes" test/RoomTwoPhoneFirstStageStartTlsTest.java
jar cf "$out/input.jar" -C "$out/classes" .
java -cp "$R8_JAR" com.android.tools.r8.D8 --lib "$sdk" --min-api 34 --output "$out/stage.jar" "$out/input.jar"
keytool -genkeypair -alias room -keyalg RSA -keysize 2048 -validity 2 -dname CN=localhost \
    -storetype PKCS12 -keystore "$out/test.p12" -storepass test-only -keypass test-only -noprompt
target=$(adb shell mktemp -d /data/local/tmp/bo-routes-XXXXXXXX | tr -d '\r')
[[ $target =~ ^/data/local/tmp/bo-routes-[a-zA-Z0-9]{8}$ ]] || exit 2
remote=$target
adb push "$out/stage.jar" "$out/test.p12" "$remote/" >/dev/null
adb shell chmod 444 "$remote/stage.jar"
for suite in PresenceTest RoomTwoPhoneFirstStageStartTlsTest; do
    timeout 40 adb shell dalvikvm -cp "$remote/stage.jar" "com.racas.black.coop.$suite" "$remote/test.p12" >"$out/result"
    case "$suite" in
        PresenceTest) marker=PRESENCE_PASS ;;
        *) marker=TWO_PHONE_FIRST_STAGE_START_REAL_TLS_PASS ;;
    esac
    grep -q "^$marker:" "$out/result"
    echo "$marker Android ART loopback; synthetic game callbacks only"
done
