# Independent host Linux owned inotify mask updates

A positive-only synthetic probe of the same watch descriptor's mask accumulation via IN_MASK_ADD and ordinary replacement, with a second unchanged file watch on the same owned instance. Distinct from prior inotify rename and one-shot tests. Non-root stock Linux x86_64, standard Python ctypes and libc. Two private temporary synthetic regular files; no private inputs.

Each phase opens, reads and closes A then B, draining the local nonblocking event queue after each file. A masks 32/33/49/1/16 (OPEN, OPEN+ACCESS, OPEN+ACCESS+CLOSE_NOWRITE, ACCESS only, CLOSE_NOWRITE only); B always OPEN+CLOSE_NOWRITE. Require exact ordered records, distinct watch IDs and preserved A ID, 6 positive add-watch calls (2 initial/2 additive/2 replacement), 4 identity checks, 5 phases, 10 sequences, 18 ordinary events, 450 bytes compared, 11 drained queues, two exact IN_IGNORED removals and 13 descriptor closes. Twelve reference assertions. No raw paths, payloads, IDs, timing, denied operations, concurrency, external network, permissions changes, installation, emulator, SDK, KVM, Batch 121/212 or co-op activity. No Android, native ARM64, game, or physical phone claim. Stop on any failure; no retry.

CI self-test and one observation; read actual logs before declaring success.
