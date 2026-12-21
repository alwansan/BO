package com.racas.black.coop;
import java.net.*;import java.nio.file.*;import java.util.*;import java.util.concurrent.atomic.*;
public final class PresenceTest {
 public static void main(String[]args)throws Exception{
  InetAddress a=InetAddress.getByName("127.0.0.1"),b=InetAddress.getByName("127.0.0.2");
  byte[] own=new byte[16],other=new byte[16];Arrays.fill(own,(byte)1);Arrays.fill(other,(byte)2);
  AtomicReference<RoomPresence.Provider> state=new AtomicReference<>(()->RoomPresence.Info.idle("Phone B"));
  try(RoomPresence.Service first=RoomPresence.Service.start(a,0,own,()->RoomPresence.Info.idle("Phone A"));
      RoomPresence.Service second=RoomPresence.Service.start(b,first.port(),other,()->state.get().get())){
   TlsRoomTest.check(second.port()==first.port());
   var peers=RoomPresence.scan(List.of(a,b),first.port(),500,own,new AtomicBoolean());
   TlsRoomTest.check(peers.size()==1&&peers.get(0).info.role==0&&peers.get(0).info.name.equals("Phone B"));
   try(RoomTls.Server host=RoomTls.Server.start(TlsRoomTest.host(Paths.get(args[0])),b,0,"B","Friends")){
    state.set(()->RoomPresence.Info.host("Phone B",host.snapshot(),host.port(),TlsRoomTest.fingerprint(Paths.get(args[0]))));
    peers=RoomPresence.scan(List.of(a,b),first.port(),700,own,new AtomicBoolean());
    TlsRoomTest.check(peers.size()==1&&peers.get(0).info.role==1&&peers.get(0).info.port==host.port());
    var single=peers.get(0);
    InetAddress c=InetAddress.getByName("127.0.0.3");
    try(RoomPresence.Service alias=RoomPresence.Service.start(c,first.port(),other,()->state.get().get())){
     var rows=RoomPresence.scan(List.of(b,c),alias.port(),1100,own,new AtomicBoolean());
     TlsRoomTest.check(rows.size()==1);
     var primary=rows.get(0);
     var backup=primary.routeAfterFailure(primary);
     TlsRoomTest.check(!primary.address.equals(backup.address));
     TlsRoomTest.check(single.routeAfterFailure(single)==single);
     TlsRoomTest.check(primary.routeAfterFailure(backup)==primary);
     var failed=primary.address.equals(c)?primary:backup;
     var route=primary.routeAfterFailure(failed);
     TlsRoomTest.check(route.address.equals(b));
     var wrong=RoomPresence.scan(List.of(c),alias.port(),700,own,new AtomicBoolean()).get(0);
     wrong.info.fingerprint[0]^=1;
     TlsRoomTest.check(failed.routeAfterFailure(wrong)==failed);
     TlsRoomTest.check(single.mergeRoutes(wrong)==single);
     try(RoomTls.Client client=RoomDirect.join(route.address.getHostAddress()+":"+route.info.port,
         RoomPeerTrust.hex(route.info.fingerprint),"Routed")){
      TlsRoomTest.check(client.isRunning());
     }
     long end=System.nanoTime()+3000000000L;
     while(host.snapshot().players.size()!=1&&System.nanoTime()<end)Thread.sleep(10);
     TlsRoomTest.check(host.snapshot().players.size()==1);
    }
    try(RoomTls.Client client=RoomDirect.joinAutomatic(b.getHostAddress()+":"+host.port(),"Guest")){
     TlsRoomTest.check(client.isRunning());
     peers=RoomPresence.scan(List.of(a,b),first.port(),700,own,new AtomicBoolean());
     TlsRoomTest.check(peers.get(0).info.occupied==2);
    }
   }
  }
  System.out.println("PRESENCE_PASS: running idle devices discovered, self excluded, live host port and real roster reflected");
 }
}
