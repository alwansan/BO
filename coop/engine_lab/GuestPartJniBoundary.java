// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

/** Actual JVM/native-thread diagnostic, not an original-engine replay. */
public final class GuestPartJniBoundary {
 private static native boolean snapshot(int phase);
 private static native boolean constructOnNativeThread();
 public static void main(String[] args)throws Exception{
  if(args.length!=2)throw new IllegalArgumentException("Probe and existing library required");
  System.load(args[0]);
  if(!snapshot(0))throw new AssertionError("Signal baseline unavailable");
  System.load(args[1]);
  if(!snapshot(1))throw new AssertionError("Existing library changed signal disposition");
  PrivatePartAuthorityFixture.warm();
  if(!snapshot(2)||!constructOnNativeThread())
   throw new AssertionError("Native-thread fixture boundary failed");
  System.out.println("BO_GUEST_PART_JNI_BOUNDARY_COMPLETED");
 }
}
