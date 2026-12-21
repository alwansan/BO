package com.racas.black.coop;
import java.net.*;import java.nio.file.*;import java.util.*;import java.util.concurrent.atomic.*;
public final class PresenceTest {
 private static RoomSession.Status join(RoomSession session,RoomPresence.Peer peer,byte[] pin)throws Exception{
  session.join(peer.address.getHostAddress()+":"+peer.info.port,RoomPeerTrust.hex(pin),"Routed");
  long end=System.nanoTime()+5000000000L;
  while(session.snapshot().phase==RoomSession.Phase.CONNECTING&&System.nanoTime()<end)Thread.sleep(10);
  return session.snapshot();
 }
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
     TlsRoomTest.check(single.routeEvent(null).equals("JOIN_ROUTE_SINGLE"));
     TlsRoomTest.check(primary.routeEvent(null).equals("JOIN_ROUTE_MULTIPLE"));
     TlsRoomTest.check(single.routeEvent(single).equals("JOIN_ROUTE_REPEATED"));
     TlsRoomTest.check(backup.routeEvent(primary).equals("JOIN_ROUTE_CHANGED"));
     TlsRoomTest.check(!primary.address.equals(backup.address));
     TlsRoomTest.check(single.routeAfterFailure(single)==single);
     TlsRoomTest.check(primary.routeAfterFailure(backup)==primary);
     var failed=primary.address.equals(c)?primary:backup;
     var wrong=RoomPresence.scan(List.of(c),alias.port(),700,own,new AtomicBoolean()).get(0);
     wrong.info.fingerprint[0]^=1;
     TlsRoomTest.check(failed.routeEvent(wrong).equals("JOIN_ROUTE_DIFFERENT_HOST"));
     TlsRoomTest.check(failed.routeAfterFailure(wrong)==failed);
     TlsRoomTest.check(single.mergeRoutes(wrong)==single);
     // Both addresses answer discovery, but only B has a TCP listener.
     try(RoomSession session=RoomSession.create()){
      var refusal=join(session,failed,failed.info.fingerprint);
      TlsRoomTest.check(refusal.phase==RoomSession.Phase.ERROR&&refusal.roster==null&&
          refusal.description.equals("Host unreachable: check Wi-Fi or VPN peer connectivity"));
      var route=failed.routeAfterFailure(failed);
      TlsRoomTest.check(route.address.equals(b)&&host.snapshot().players.size()==1);
      var joined=join(session,route,route.info.fingerprint);
      TlsRoomTest.check(joined.phase==RoomSession.Phase.JOINED&&joined.roster.players.size()==2);
     }
     long end=System.nanoTime()+3000000000L;
     while(host.snapshot().players.size()!=1&&System.nanoTime()<end)Thread.sleep(10);
     TlsRoomTest.check(host.snapshot().players.size()==1);
     try(RoomSession session=RoomSession.create()){
      var rejected=join(session,single,wrong.info.fingerprint);
      TlsRoomTest.check(rejected.phase==RoomSession.Phase.ERROR&&rejected.roster==null&&
          rejected.description.startsWith("Automatic connection failed;"));
      TlsRoomTest.check(host.snapshot().players.size()==1);
     }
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
