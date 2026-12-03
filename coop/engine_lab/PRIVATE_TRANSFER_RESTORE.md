# Private Work67 input transfer

Verified uploaded asset:
https://github.com/alwansan/BO/releases/tag/work67-private-input-transfer-20261203

GitHub asset825254760 has size1366415424 and SHA256
`c71f3926e13a119b072fa2e8d22d667e694d145e1e1c73097889e92d65f3e45a`,
matching the locally verified ciphertext. Full decryption and tar listing passed.

This transfer preserves existing lab inputs, **not a runnable co-op APK or
gameplay certification**. Never commit decrypted files, the password, or the
private manifest. Keep all restoration in private storage.

The encrypted archive contains the retained title/SDK, original generated
objects and source, authored lab units, Java fixture classes, H experiment
library, SDL headers, harness, transition fixture and owner ISO. The internal
manifest contains original paths, sizes and SHA256 values. These paths explain
the old lab layout; do not extract with tar `-P` or overwrite existing files.

Excluded: historical raw logs, expired/test TLS identity, JVM/compiler and
system libraries. Regenerate a private test identity with certificate
validation enabled. Install/provide a compatible **Android ARM64** host
runtime, JVM and compiler. A standard Linux x86 JVM cannot load these native
libraries. Archive availability alone does not supply the execution host.

1. Obtain the encrypted asset and public SHA256 receipt.
2. Obtain `DECRYPTION_KEY.txt` separately from the owner, never GitHub.
3. Check the encrypted asset SHA256 against the receipt **before decrypting**.
4. In a new private directory:

   ```sh
   openssl enc -d -aes-256-cbc -pbkdf2 -iter 600000 \
     -pass file:/private/DECRYPTION_KEY.txt \
     -in black-work67-inputs.tar.gz.enc -out inputs.tar.gz
   tar -tzf inputs.tar.gz
   tar -xzf inputs.tar.gz -C /private/fresh-restore
   ```

5. Verify extracted regular files against the internal private manifest,
   accounting for the stripped leading `/` and restoration root. Fail on any
   mismatch. Do not print the manifest into CI logs.
6. Rebase configured paths explicitly; do not replace the current repository
   with the archive's old staged title sources. Use the latest
   `experiment/black-coop` lab tools and inspect their `--help`.
7. Integrate the latest optional update-owned startup unit and run the bounded
   exact-adapter experiment only in a disposable copy. Original input hashes
   must remain unchanged. D's alternate ABORT is not integrated-adapter proof.

AES-CBC does not itself authenticate a ciphertext: independently verify the
public receipt hash first, then internal file hashes. The password must stay
outside the asset/receipt channel.

An ordinary code handoff receipt is not evidence of Android shared gameplay.
Future APK/emulator tests must identify the exact source/APK hashes and
actually exercise original application and independent players.

### Rebuild with Android NDK r28c / API 29

If the retained SDK objects require `std::__ndk1::__hash_memory` and the
selected Android libc++ lacks it, pass `--rebuild-sdk-libcxx` to
`build_guest_scene_gate_probe.py` along with
`--integrated-adapter --update-startup`. It rebuilds the archived SDK
`kernel/objects.cpp` and `kernel/threads.cpp` in the fresh output directory
and links with undefined-symbol checks enabled. The original object hashes
and the generated override/import checks still apply.

This option reproduced the emulated trial's library byte-for-byte with
the restored inputs and the same NDK. It makes no runtime compatibility
claim for another JVM, device, or libc++ version.
