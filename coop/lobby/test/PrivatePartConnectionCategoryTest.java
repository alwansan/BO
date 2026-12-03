// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
public final class PrivatePartConnectionCategoryTest {
 public static void main(String[] args){
  if(PrivatePartAuthorityFixture.connectionErrorCategory(null)!=0||
     PrivatePartAuthorityFixture.connectionErrorCategory("private arbitrary content")!=0||
     PrivatePartAuthorityFixture.connectionErrorCategory("Host unreachable: check Wi-Fi or VPN peer connectivity")!=8||
     PrivatePartAuthorityFixture.connectionErrorCategory("Automatic connection failed; check that both phones use the same game build")!=5||
     PrivatePartAuthorityFixture.connectionErrorCategory("Network connection closed or unavailable")!=10)
   throw new AssertionError("fixed connection categories");
  System.out.println("PRIVATE_PART_CONNECTION_CATEGORY_PASS");
 }
}
