# Independent host Linux UNIX stream SO_PEEK_OFF
Stock non-root x86_64 Linux only. One anonymous owned AF_UNIX SOCK_STREAM pair, nonblocking and non-inheritable. No external network. No descriptor numbers or raw payloads archived.

- Three deterministic writes: 83, 23, 17 bytes. Verify default cursor -1, explicit cursor 7, sequential MSG_PEEK advancement, ordinary read subtraction and clamp to zero.
- At cursor 29 (end of queued data), poll still reports ordinary readability but peek returns EAGAIN. Add 23 bytes, peek them from the retained cursor, then consume all remaining data exactly once.
- Reset to -1, repeat identical default peeks and consume the final 17 bytes.
- Expect 18 exact cursor/readiness pairs, seven peek reads (92 bytes), four consuming reads (123 bytes), 215 repeated byte comparisons, three EAGAIN checks, two sockets and one registration retired. Self-test uses independent byte slices and rejects changed trace/data.
- One bounded CI attempt. Unsupported option or unexpected short read is a failed observation, not a fallback or retry. Host Linux x86_64 only, no Android, native ARM64, timing, concurrent readers, TCP, datagram cursor, game or phone acceptance. Distinct from ordinary datagram pending length and earlier record-boundary/half-close tests. No installs, SDK/emulator/KVM, permission changes, private paths/assets/keys or co-op changes.
