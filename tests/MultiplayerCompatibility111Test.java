package org.openbw.androidtest;
import java.util.*;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;

/** Simulation-version gates are exercised through production HELLO processing. */
public final class MultiplayerCompatibility111Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static byte[] hello(int build)throws Exception{return new JSONObject().put("build",build).put("race",1).put("name","Other device").toString().getBytes(StandardCharsets.UTF_8);}
  static final class Engine implements NearbyMatch.Engine {
    int prepared,starts,frames,options=-1;long state=17;String stopped="";
    public void configure(MatchSetup setup){options=setup.nativeEudOptions109();}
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
  static int optionRoomFrames,optionNearbyFrames;
  static MatchSetup optionSetup(int options)throws Exception {
    MatchSetup value=new MatchSetup(true);
    value.setMapSettings(new int[]{6,6,0,0,0,0,0,0},new int[]{1,1,1,1,1,1,1,1},new int[]{0,0,0,0,0,0,0,0},true,0);
    value.eudOptions109=options;return value;
  }
  static void optionCases()throws Exception {
    MatchSetup ordinary=new MatchSetup(true);ordinary.eudOptions109=3;
    check(ordinary.nativeEudOptions109()==0&&!ordinary.json().has("eudOptions"),"Ordinary matches exposed EUD options");
    ordinary.validateRestoredEudOptions109(0);checks++;
    try{ordinary.validateRestoredEudOptions109(3);throw new AssertionError("Ordinary restore accepted EUD options");}catch(java.io.IOException expected){checks++;}
    JSONObject legacy=optionSetup(0).json();legacy.remove("eudOptions");
    check(MatchSetup.read(legacy,true).eudOptions109==0,"Legacy UMS options did not default to strict classic layout");
    for(Object bad:new Object[]{-1,4,255,1.5,"1",true,JSONObject.NULL}) {
      JSONObject invalid=optionSetup(0).json();invalid.put("eudOptions",bad);
      try{MatchSetup.read(invalid,true);throw new AssertionError("Invalid EUD options accepted: "+bad);}catch(java.io.IOException expected){checks++;}
    }
    JSONObject invalidOrdinary=new MatchSetup(true).json();invalidOrdinary.put("eudOptions",0);
    try{MatchSetup.read(invalidOrdinary,true);throw new AssertionError("NonUMS options key accepted");}catch(java.io.IOException expected){checks++;}
    for(int mask=0;mask<4;mask++) {
      final int original=mask,changed=mask^1;
      MatchSetup setup=optionSetup(mask);
      setup.validateRestoredEudOptions109(mask);checks++;
      try{setup.validateRestoredEudOptions109(mask^1);throw new AssertionError("Mismatched restored EUD options accepted");}catch(java.io.IOException expected){checks++;}
      check(setup.copy().eudOptions109==mask&&MatchSetup.read(setup.json(),true).nativeEudOptions109()==mask,"Options were lost during copy/JSON parsing");
      RoomMatchTest.Network room=new RoomMatchTest.Network(2,null,setup);room.lobby();
      check(room.games[0].setup.eudOptions109==mask&&room.games[1].setup.eudOptions109==mask,"Room host/guest options differ");
      room.games[1].changeEudOptions109(changed);
      check(room.games[0].setup.eudOptions109==mask&&room.games[1].setup.eudOptions109==mask,"Guest changed host-owned options");
      try{room.games[0].changeEudOptions109(4);throw new AssertionError("Host accepted unknown option bits");}catch(java.io.IOException expected){checks++;}
      check(room.games[0].setup.eudOptions109==mask,"Rejected option changed host setup");
      room.games[0].changeEudOptions109(changed);
      room.until(()->room.games[0].ready&&room.games[1].ready&&room.games[1].setup.eudOptions109==changed,4000,"EUD option broadcast");
      room.games[0].start();check(room.games[0].countdown>0,"Options countdown test did not enter countdown");
      room.games[0].changeEudOptions109(original);
      check(room.games[0].setup.eudOptions109==changed,"Countdown permitted options mutation");
      room.until(()->room.games[0].playing&&room.games[1].playing,1500,"options start");room.runFrames(24);optionRoomFrames+=24;
      room.games[0].changeEudOptions109(original);
      check(room.games[0].setup.eudOptions109==changed&&room.games[1].setup.eudOptions109==changed,"Running match permitted options mutation");
      final byte[][] saved={null};room.games[0].save(bytes->saved[0]=bytes);room.until(()->saved[0]!=null,3000,"options save barrier");
      MatchSetup savedSetup=room.games[0].savedSetup();check(savedSetup.eudOptions109==changed,"Saved setup lost options");
      RoomMatchTest.Network resumed=new RoomMatchTest.Network(2,saved[0],savedSetup);
      resumed.games[0].changeEudOptions109(original);check(resumed.games[0].setup.eudOptions109==changed,"Resuming match permitted options mutation");
      resumed.lobby();resumed.start();resumed.runFrames(12);optionRoomFrames+=12;
      check(resumed.games[1].setup.eudOptions109==changed,"Resumed guest lost options");
      resumed.games[0].leave();resumed.games[0].changeEudOptions109(original);
      check(resumed.games[0].closed&&resumed.games[0].setup.eudOptions109==changed,"Closed room permitted options mutation");
      Time time=new Time();Peer host=new Peer(true,time),guest=new Peer(false,time);
      host.match.hostSettings(setup,null);host.match.hostMap(new byte[4096],"EUD options",true);host.match.connected();guest.match.connected();
      for(int i=0;i<2000&&(!host.match.ready||!guest.match.ready);i++){deliver(host,guest);deliver(guest,host);time.now+=16;}
      check(host.match.ready&&guest.match.ready&&host.engine.options==mask&&guest.engine.options==mask,"Nearby engine configuration lost options");
      check(host.match.setup.eudOptions109==mask&&guest.match.setup.eudOptions109==mask,"Nearby setup options differ");
      host.match.start();
      for(int i=0;i<2000&&Math.min(host.engine.frames,guest.engine.frames)<24;i++){
        deliver(host,guest);deliver(guest,host);time.now+=16;host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);
        check(!host.match.closed&&!guest.match.closed,"Nearby options match disconnected");
      }
      int frames=Math.min(host.engine.frames,guest.engine.frames);check(frames>=24,"Nearby options match did not advance");optionNearbyFrames+=frames;
    }
  }
  public static void main(String[] args)throws Exception {
    check(RoomProtocol.BUILD==80,"Room simulation gate is not build 80");
    check(NearbyProtocol.BUILD==111,"Nearby simulation gate is not build 111");
    optionCases();
    // Simulation changes reject delivered110 Room79 and other incompatible versions.
    for(boolean host:new boolean[]{true,false}) {
      for(int old:new int[]{76,77,78,79,81}) {
        RoomMatchTest.Network pair=new RoomMatchTest.Network(2,null,null);RoomMatch room=pair.games[host?0:1];RoomMatchTest.Engine engine=pair.engines[host?0:1];
        room.connected(host?1:0,"Other build device");room.receive(host?1:0,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello(old)));
        check(room.closed&&!room.playing,"Room accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(engine.starts==0&&engine.frame==0,"Mixed Room builds started gameplay");
        check(room.status.contains("same StarDroid version"),"Room mismatch explanation is missing");
      }
      for(int old:new int[]{105,106,107,108,109,110,112}) {
        Time time=new Time();Peer peer=new Peer(host,time);if(host)peer.match.hostMap(new byte[32],"Version fixture",true);
        peer.match.connected();peer.match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello(old)));
        check(peer.match.closed&&peer.closed&&!peer.match.playing,"Nearby accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(peer.engine.prepared==0&&peer.engine.starts==0&&peer.engine.frames==0,"Mixed Nearby builds reached preparation/gameplay");
        check(peer.engine.stopped.contains("same StarDroid version"),"Nearby mismatch explanation is missing");
      }
    }
    // Positive Room control uses actual production lobby, countdown and turn flow.
    RoomMatchTest.Network currentRoom=new RoomMatchTest.Network(2,null,null);currentRoom.lobby();currentRoom.start();currentRoom.runFrames(120);
    check(currentRoom.engines[0].frame>=120&&currentRoom.engines[1].frame>=120&&!currentRoom.games[0].closed&&!currentRoom.games[1].closed,"Matching Room80 peers did not advance");
    // Positive control: two current Nearby peers exchange an unchanged map and advance.
    Time time=new Time();Peer host=new Peer(true,time),guest=new Peer(false,time);host.match.hostMap(new byte[70001],"Current simulation",true);host.match.connected();guest.match.connected();
    for(int i=0;i<2000&&(!host.match.ready||!guest.match.ready);i++){deliver(host,guest);deliver(guest,host);time.now+=16;}
    check(host.match.ready&&guest.match.ready&&!host.match.closed&&!guest.match.closed,"Matching Nearby111 peers failed handshake/map transfer");
    host.match.start();
    for(int i=0;i<400;i++){deliver(host,guest);deliver(guest,host);time.now+=16;host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);check(!host.match.closed&&!guest.match.closed,"Matching Nearby111 peers disconnected");}
    check(host.engine.starts==1&&guest.engine.starts==1&&host.engine.frames>=100&&guest.engine.frames>=100,"Matching Nearby111 peers failed to advance");
    System.out.println("RESULT {\"testedBuild\":111,\"roomProtocol\":80,\"nearbyBuild\":111,\"checks\":"+checks+",\"rejectedRoom79BeforeGameplay\":true,\"rejectedNearby110BeforePreparation\":true,\"roomRejectsDelivered110\":true ,\"optionRoomFrames\":"+optionRoomFrames+",\"optionNearbyFrames\":"+optionNearbyFrames+",\"currentRoomFrames\":"+Math.min(currentRoom.engines[0].frame,currentRoom.engines[1].frame)+",\"currentNearbyFrames\":"+Math.min(host.engine.frames,guest.engine.frames)+"}");
  }
}
