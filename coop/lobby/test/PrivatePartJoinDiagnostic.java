// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
/** Same private TLS fixture, connection only: never prepares/attests a story. */
public final class PrivatePartJoinDiagnostic {
 public static void main(String[] args)throws Exception{
  if(System.getenv("BO_HEADLESS_PROP_INTEGRATED_ADAPTER")==null)
   throw new IllegalStateException("Explicit asynchronous fixture mode required");
  java.security.KeyStore keys=java.security.KeyStore.getInstance("PKCS12");
  try(java.io.InputStream in=java.nio.file.Files.newInputStream(
      java.nio.file.Path.of(System.getenv("BO_HEADLESS_CONTROL_TEST_IDENTITY")))){
   keys.load(in,"test-only".toCharArray());
  }
  int validity=1;
  try{
   ((java.security.cert.X509Certificate)keys.getCertificate("room")).checkValidity();
  }catch(java.security.cert.CertificateExpiredException expired){validity=2;}
   catch(java.security.cert.CertificateNotYetValidException future){validity=3;}
  System.out.println("PRIVATE_PART_IDENTITY_VALIDITY category="+validity);
  PrivatePartAuthorityFixture.warm();
  PrivatePartAuthorityFixture fixture=new PrivatePartAuthorityFixture();
  try{
   long deadline=System.nanoTime()+10_000_000_000L;
   while(true){
    int[] state=fixture.connectionProbeState();
    if(state[1]==RoomSession.Phase.ERROR.ordinal()||
       state[1]==RoomSession.Phase.JOINED.ordinal()||System.nanoTime()>=deadline){
     System.out.println("PRIVATE_PART_JOIN_RESULT host="+state[0]+" guest="+state[1]+
      " count="+state[2]+" errorCategory="+state[3]);
     if(state[1]!=RoomSession.Phase.JOINED.ordinal())throw new IllegalStateException("Join not established");
     return;
    }
    // This entry point has no story-prepare/attestation branch, even if the
    // network worker completes JOINED concurrently with the observation.
    fixture.advanceConnectionProbe();
    Thread.sleep(5);
   }
  }finally{fixture.close();}
 }
}
