#!/usr/bin/env bash
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
set -euo pipefail
: "${ANDROID_HOME:?}" "${RUNNER_TEMP:?}"
destination="${1:?Output APK required}"
out=$(mktemp -d "$RUNNER_TEMP/black-document-fixture.XXXXXXXX")
trap 'rm -f "$out/key.p12"' EXIT
sdk="$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager"
"$sdk" 'platforms;android-34' 'build-tools;34.0.0' </dev/null >/dev/null
bt="$ANDROID_HOME/build-tools/34.0.0"
jar="$ANDROID_HOME/platforms/android-34/android.jar"
mkdir "$out/classes" "$out/dex"
javac --release 8 -Xlint:all,-options -Werror -cp "$jar" -d "$out/classes" coop/android_visual_lab/FixtureDocumentsProvider.java coop/android_visual_lab/FixtureUiInstrumentation.java
"$bt/d8" --lib "$jar" --min-api 29 --output "$out/dex" "$out/classes/org/bocoop/black/fixture/"*.class
"$bt/aapt2" link -I "$jar" --manifest coop/android_visual_lab/fixture-manifest.xml -o "$out/unsigned.apk"
(cd "$out/dex" && zip -q "$out/unsigned.apk" classes.dex)
"$bt/zipalign" -f 4 "$out/unsigned.apk" "$out/aligned.apk"
keytool -genkeypair -alias fixture -keyalg RSA -keysize 2048 -validity 2 -dname CN=DisposableFixture -storetype PKCS12 -keystore "$out/key.p12" -storepass test-only -keypass test-only -noprompt >/dev/null 2>&1
"$bt/apksigner" sign --ks "$out/key.p12" --ks-pass pass:test-only --out "$destination" "$out/aligned.apk"
"$bt/apksigner" verify "$destination"
"$bt/aapt2" link -I "$jar" --manifest coop/android_visual_lab/fixture-ui-manifest.xml -o "$out/ui-unsigned.apk"
(cd "$out/dex" && zip -q "$out/ui-unsigned.apk" classes.dex)
"$bt/zipalign" -f 4 "$out/ui-unsigned.apk" "$out/ui-aligned.apk"
"$bt/apksigner" sign --ks "$out/key.p12" --ks-pass pass:test-only --out "${destination%.apk}-ui.apk" "$out/ui-aligned.apk"
"$bt/apksigner" verify "${destination%.apk}-ui.apk"
