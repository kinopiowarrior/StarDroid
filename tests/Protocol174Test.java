package org.openbw.androidtest;
import java.nio.charset.StandardCharsets;

/** Exercise simulation compatibility through the production HELLO handlers. */
public final class Protocol174Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  public static void main(String[] args)throws Exception {
    int build = args.length == 0 ? 174 : Integer.parseInt(args[0]);
    int[] incompatible = {143,169,171,175};
    if (args.length > 1) {
      incompatible = new int[args.length-1];
      for (int i=0; i<incompatible.length; i++) incompatible[i] = Integer.parseInt(args[i+1]);
    }
    check(NearbyProtocol.BUILD==build && RoomProtocol.BUILD==build,"Wrong simulation handshake build");
    for(int old:incompatible) {
      for(boolean host:new boolean[]{false,true}) {
        MultiplayerOptions171Test.Time clock=new MultiplayerOptions171Test.Time();
        MultiplayerOptions171Test.Peer peer=new MultiplayerOptions171Test.Peer(host,clock);
        peer.match.connected();
        peer.match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,MultiplayerOptions171Test.hello(old)));
        check(peer.match.closed&&!peer.match.playing&&peer.engine.starts==0&&peer.engine.prepared==0,
              "Nearby mixed simulation builds reached engine preparation");
      }
      RoomMatchTest.Network room=new RoomMatchTest.Network(2,null,null);
      room.games[0].connected(1,"Old build");
      room.games[0].receive(1,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,MultiplayerOptions171Test.hello(old)));
      check(room.games[0].closed&&!room.games[0].playing&&room.engines[0].starts==0,
            "Room accepted mismatched simulation build");
    }
    int roomFrames=0;
    for(int count:new int[]{2,4,8}) {
      RoomMatchTest.Network room=new RoomMatchTest.Network(count,null,null);
      room.lobby();room.start();room.runFrames(48);
      for(int i=0;i<count;i++)check(!room.games[i].closed&&room.engines[i].starts==1&&room.engines[i].frame>=48,
                                  "Matching room peers did not advance");
      roomFrames+=48;
    }
    MultiplayerOptions171Test.Time clock=new MultiplayerOptions171Test.Time();
    MultiplayerOptions171Test.Peer host=new MultiplayerOptions171Test.Peer(true,clock),guest=new MultiplayerOptions171Test.Peer(false,clock);
    host.match.hostMap(new byte[4096],"Handshake test",true);host.match.connected();guest.match.connected();
    for(int i=0;i<3000&&(!host.match.ready||!guest.match.ready);i++){
      MultiplayerOptions171Test.deliver(host,guest);MultiplayerOptions171Test.deliver(guest,host);clock.now+=16;
    }
    check(host.match.ready&&guest.match.ready,"Matching Nearby peers failed to prepare");
    host.match.start();
    for(int i=0;i<3000&&Math.min(host.engine.frames,guest.engine.frames)<48;i++) {
      MultiplayerOptions171Test.deliver(host,guest);MultiplayerOptions171Test.deliver(guest,host);clock.now+=16;
      host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);
      check(!host.match.closed&&!guest.match.closed,"Matching Nearby peers disconnected");
    }
    check(Math.min(host.engine.frames,guest.engine.frames)>=48,"Nearby match did not advance");
    System.out.println("RESULT {\"passed\":true,\"build\":"+build+",\"checks\":"+checks+
      ",\"roomFrameChecks\":"+RoomMatchTest.checks+",\"roomFrames\":"+roomFrames+
      ",\"nearbyFrames\":"+Math.min(host.engine.frames,guest.engine.frames)+"}");
  }
}
