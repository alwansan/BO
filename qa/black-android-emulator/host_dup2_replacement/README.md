# Independent host Linux dup2 replacement

One stock non-root x86_64 Linux runner, two anonymous synthetic memfds of 97/83 bytes and a duplicate of the second. Replace only an already-owned target descriptor with `os.dup2(source, target, inheritable=False)`. Observe five exact identity/offset/image snapshots, 14 full readbacks, four sequential reads (17/13/9/7), a 23-byte positioned patch, survival of the displaced description and source alias after closing the original, 1320 repeated byte comparisons, CLOEXEC, three explicit descriptor closures and one implicit replacement. Reference-only self-test contains 14 assertions; runtime requires exact trace and successful cleanup.

No numeric descriptor or inode retained, private paths, assets, keys, installs, SDK, emulator, KVM, permissions change, cross-process or concurrent replacement, performance, external network, Batch 121/212 replay, co-op changes, Android/native ARM64/game/phone acceptance. Host-only evidence; CI pending.
