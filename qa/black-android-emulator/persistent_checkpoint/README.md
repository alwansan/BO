# Batch 18 — persistent checkpoint and explicit rollback across four app processes

[Archive regression 47568391036 / job 145825331555](https://github.com/alwansan/BO/actions/runs/47568391036/job/145825331555) passed: 17 timing tests, 19 archives and 237 rejected archive mutations. Complete lab tree inventory checked at 61c773bcada8e806058b711595d78798d2f714c0; earlier SurfaceView Activity recreation restores a Bundle token but is not a private persistent-file or distinct-process readback test.

One clean owned Android 35 x86_64 AVD under the established public SDK inventory/initial-data, KVM and libpulse runtime gates. Java-only synthetic self-target instrumentation package org.blacklab.checkpointprobe with no permissions, activities, services, native libraries or NDK; install once. No game/private APK or ISO, game save, actual user data, external storage, other process termination, app data clear, reinstall or forced crash.

## Record and serial transaction contract

Use public [android.util.AtomicFile](https://developer.android.com/reference/android/util/AtomicFile) startWrite/finishWrite/failWrite/openRead in a dedicated private getFilesDir child. Android documents explicit commit/abort and requires the caller to serialize access. Check canonical own directory, empty initial directory, one settled base file and no other entries both before and after each read; no automatic recovery by openRead may hide a preexisting extra file. Read at most 512 bytes, verify 4-byte BLCP magic, big-endian generation 1 or 2, deterministic synthetic payload, full SHA-256. Independently derive expected digest in Python. Diagnostic base-file read only after AtomicFile read closes and no writer active, compare bytes/digests; never write through base path. No raw content, raw private path or unrelated process inventory retained.

| Phase | Before | Operation | After |
|---|---|---|---|
| seed | empty directory | complete generation 1, 512 bytes, finishWrite | generation 1 |
| rollback | fresh process reads generation 1 | write only first 73 bytes of generation 2, check stream size/position, explicit failWrite | generation 1 |
| replace | fresh process reads generation 1 again | complete generation 2, 512 bytes, finishWrite | generation 2 |
| verify | fresh process reads generation 2 | no write | read-only verification |

Record write-call returned byte count and actual staged stream size/position separately; finish/fail return is not sufficient, require exact accepted readback. Exception cleanup only through failWrite for an outstanding stream; no retry. Fail closed on unexpected directory entries, short/wrong content or any partial result. Six settled read observations in total, three across new process boundaries. Explicit failWrite is intentional API rollback, not abrupt crash recovery or power-loss durability.

## Process boundary and evidence

[Instrumentation.finish](https://developer.android.com/reference/android/app/Instrumentation#finish(int,android.os.Bundle)) documents application process exit. Do not assume it from the return code: before and after each of four sequential am instrument invocations require two consecutive bounded observations of exact package process absence (pidof return/empty output plus parsed ps PID/NAME inventory) and absence of all prior observed synthetic PIDs, including current PID after finish. No kill or force-stop to manufacture absence. Stop if old process remains, inventory malformed, PID reused, UID changes or identity unverified. In-app exact package/process name, own app UID, primary ABI and kernel x86_64 and 64-bit process checked; host independently checks same UID and four distinct PIDs. Retain only synthetic UID/PIDs, phase/length/digest/count/booleans and bounded observation counts; not other process entries. Each instrumentation call bounded to 40s; each absence window bounded to 15s plus at most in-flight inventory queries. All four phases, their accepted readback and their before/after process evidence required for pass. Offline parser controls reject write without readback, wrong generation, rollback corruption, stale artifacts, same PID, changed UID, missing restart observation, partial or malformed reports.

This establishes only serial private-file API commit/abort and readback across independently observed process lifetimes on the one x86_64 AVD. No concurrent writer, crash injection, sudden power loss, reboot, hardware storage guarantee, real BLACK save compatibility, native ARM64 or shared gameplay. CI pending; no compiled or runtime result claimed at publication. Source-only workflow path filters exclude README and archives.
