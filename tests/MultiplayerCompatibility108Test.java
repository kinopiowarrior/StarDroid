package org.openbw.androidtest;
import java.util.*;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;

/** Simulation-version gates are exercised through production HELLO processing. */
public final class MultiplayerCompatibility108Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static byte[] hello(int build)throws Exception{return new JSONObject().put("build",build).put("race",1).put("name","Other device").toString().getBytes(StandardCharsets.UTF_8);}
  static final class Engine implements NearbyMatch.Engine {
    int prepared,starts,frames;long state=17;String stopped="";
    public long[] prepare(byte[] map,int first,int second,int slot,boolean bw){prepared++;return new long[]{12345,state};}
    public byte[] collect(){return new byte[0];}
    public long hash(){return state;}
    public void apply(byte[] first,byte[] second){for(byte[] b:new byte[][]{first,second})for(byte value:b)state=state*31+(value&255);}
    public void step(){state=state*31+frames++;}
    public void started(){starts++;}
    public void stopped(String reason,boolean surrendered){stopped=reason;}
  }
  static final class Time implements NearbyMatch.Clock {long now;public long now(){return now;}}
  static final class Peer {
    final Engine engine=new Engine();final ArrayDeque<byte[]> packets=new ArrayDeque<>();final NearbyMatch match;boolean closed;
    Peer(boolean host,Time time){match=new NearbyMatch(host,1,host?"Host":"Guest",engine,new NearbyMatch.Link(){public void send(byte[] data){packets.add(data);}public void close(){closed=true;}},null,time);}
  }
  static void deliver(Peer from,Peer to){if(!from.packets.isEmpty())to.match.receive(from.packets.remove());}
  public static void main(String[] args)throws Exception {
    check(RoomProtocol.BUILD==77,"Room simulation gate is not build 77");
    check(NearbyProtocol.BUILD==108,"Nearby simulation gate is not build 108");
    // Simulation changes reject delivered107 Room76 and other incompatible versions.
    for(boolean host:new boolean[]{true,false}) {
      for(int old:new int[]{75,76,78}) {
        RoomMatchTest.Network pair=new RoomMatchTest.Network(2,null,null);RoomMatch room=pair.games[host?0:1];RoomMatchTest.Engine engine=pair.engines[host?0:1];
        room.connected(host?1:0,"Other build device");room.receive(host?1:0,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello(old)));
        check(room.closed&&!room.playing,"Room accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(engine.starts==0&&engine.frame==0,"Mixed Room builds started gameplay");
        check(room.status.contains("same StarDroid version"),"Room mismatch explanation is missing");
      }
      for(int old:new int[]{105,106,107,109}) {
        Time time=new Time();Peer peer=new Peer(host,time);if(host)peer.match.hostMap(new byte[32],"Version fixture",true);
        peer.match.connected();peer.match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello(old)));
        check(peer.match.closed&&peer.closed&&!peer.match.playing,"Nearby accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(peer.engine.prepared==0&&peer.engine.starts==0&&peer.engine.frames==0,"Mixed Nearby builds reached preparation/gameplay");
        check(peer.engine.stopped.contains("same StarDroid version"),"Nearby mismatch explanation is missing");
      }
    }
    // Positive Room control uses actual production lobby, countdown and turn flow.
    RoomMatchTest.Network currentRoom=new RoomMatchTest.Network(2,null,null);currentRoom.lobby();currentRoom.start();currentRoom.runFrames(120);
    check(currentRoom.engines[0].frame>=120&&currentRoom.engines[1].frame>=120&&!currentRoom.games[0].closed&&!currentRoom.games[1].closed,"Matching Room77 peers did not advance");
    // Positive control: two current Nearby peers exchange an unchanged map and advance.
    Time time=new Time();Peer host=new Peer(true,time),guest=new Peer(false,time);host.match.hostMap(new byte[70001],"Current simulation",true);host.match.connected();guest.match.connected();
    for(int i=0;i<2000&&(!host.match.ready||!guest.match.ready);i++){deliver(host,guest);deliver(guest,host);time.now+=16;}
    check(host.match.ready&&guest.match.ready&&!host.match.closed&&!guest.match.closed,"Matching Nearby108 peers failed handshake/map transfer");
    host.match.start();
    for(int i=0;i<400;i++){deliver(host,guest);deliver(guest,host);time.now+=16;host.match.tick(16);guest.match.tick(16);check(!host.match.closed&&!guest.match.closed,"Matching Nearby108 peers disconnected");}
    check(host.engine.starts==1&&guest.engine.starts==1&&host.engine.frames>=100&&guest.engine.frames>=100,"Matching Nearby108 peers failed to advance");
    System.out.println("RESULT {\"testedBuild\":108,\"roomProtocol\":77,\"nearbyBuild\":108,\"checks\":"+checks+",\"rejectedRoom76BeforeGameplay\":true,\"rejectedNearby107BeforePreparation\":true,\"roomRejectsDelivered107\":true,\"currentRoomFrames\":"+Math.min(currentRoom.engines[0].frame,currentRoom.engines[1].frame)+",\"currentNearbyFrames\":"+Math.min(host.engine.frames,guest.engine.frames)+"}");
  }
}
