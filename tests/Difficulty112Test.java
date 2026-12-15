package org.openbw.androidtest;
import java.util.*;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;

/** Simulation-version gates are exercised through production HELLO processing. */
public final class Difficulty112Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static byte[] hello(int build)throws Exception{return new JSONObject().put("build",build).put("race",1).put("name","Other device").toString().getBytes(StandardCharsets.UTF_8);}
  static final class Engine implements NearbyMatch.Engine {
    int prepared,starts,frames,options=-1,difficulty=-1;long state=17;String stopped="";
    public void configure(MatchSetup setup){options=setup.nativeEudOptions109();difficulty=setup.difficulty;}
    public long[] prepare(byte[] map,int first,int second,int slot,boolean bw){prepared++;return new long[]{12345,state};}
    public byte[] collect(){return new byte[0];}
    public long hash(){return state;}
    public void apply(byte[] first,byte[] second){for(byte[] b:new byte[][]{first,second})for(byte value:b)state=state*31+(value&255);}
    public void step(){state=state*31+frames++;}
    public byte[] snapshot(){return java.nio.ByteBuffer.allocate(40).putLong(state).putInt(frames).putInt(difficulty).array();}
    public void restore(byte[] bytes)throws Exception{java.nio.ByteBuffer b=java.nio.ByteBuffer.wrap(bytes);long next=b.getLong();int frame=b.getInt(),savedDifficulty=b.getInt();if(savedDifficulty!=difficulty)throw new java.io.IOException("Saved CPU policy mismatch");state=next;frames=frame;}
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

  static final class RoomEngine112 extends RoomMatchTest.Engine {
    int difficulty=-1;
    @Override public long[] prepare(byte[] map,MatchSetup setup,int local,boolean bw)throws Exception {
      super.prepare(map,setup,local,bw);difficulty=setup.difficulty;state=state*31+difficulty;
      return new long[]{12345,hash()};
    }
  }
  static final class DifficultyRoom112 extends RoomMatchTest.Network {
    DifficultyRoom112(MatchSetup setup,byte[] saved)throws Exception {
      super(2,saved,setup);
      for(int i=0;i<2;i++) {
        final int id=i;engines[i]=new RoomEngine112();
        games[i]=new RoomMatch(i==0,i,"Difficulty player "+i,engines[i],new RoomMatch.Link(){
          public void send(int to,byte[] b){schedule(id,to,b);}public void drop(int peer){}public void close(){}
        },null,clock);
      }
      games[0].hostSettings(setup,saved);games[0].hostMap(map,"Difficulty test",true);
    }
  }
  static void difficultyCases112()throws Exception {
    check(new MatchSetup(false).difficulty==2,"Default difficulty changed");
    for(Object bad:new Object[]{-1,4,255,1.5,"3",true,JSONObject.NULL,4294967299L}) {
      JSONObject invalid=new MatchSetup(true).json();invalid.put("difficulty",bad);
      try{MatchSetup.read(invalid,true);throw new AssertionError("Invalid difficulty accepted: "+bad);}catch(java.io.IOException expected){checks++;}
    }
    MatchSetup cycling=new MatchSetup(false);cycling.difficulty=0;
    for(int value=0;value<4;value++){check(cycling.difficulty==value,"Fourth option missing from cycle");cycling.cycleDifficulty112();}
    check(cycling.difficulty==0,"Fourth option did not wrap");
    cycling.useMapSettings=true;cycling.difficulty=3;cycling.cycleDifficulty112();check(cycling.difficulty==3,"UMS difficulty control changed map rules");
    PortText.load(new java.io.FileInputStream("app/src/main/assets/native/ui-languages.tsv"));
    String[][] translated={{"Easy","Normal","Hard","Original"},{"Лёгкая","Обычная","Сложная","Оригинал"},{"Leicht","Normal","Schwer","Original"},{"Fácil","Normal","Difícil","Original"},{"Facile","Normale","Difficile","Original"}};
    String[] languages={"en","ru","de","es","fr"};
    for(int language=0;language<5;language++) {PortText.select(languages[language]);for(int value=0;value<4;value++) {
      cycling.difficulty=value;String label=cycling.difficultyLabel112();
      check(PortText.text(label).equals(translated[language][value]),"Untranslated CPU option: "+languages[language]+" "+label);
      check(PortText.text("Difficulty: "+label).endsWith(": "+translated[language][value]),"Untranslated lobby option");
    }}
    PortText.select("en");
    for(int value=0;value<4;value++) {
      final int selected=value,changed=(value+1)%4;MatchSetup setup=new MatchSetup(true);setup.difficulty=value;
      check(setup.copy().difficulty==value&&MatchSetup.read(setup.json(),true).difficulty==value,"Multiplayer copy/JSON lost difficulty");
      MatchSetup solo=new MatchSetup(false);solo.difficulty=value;check(MatchSetup.read(solo.json(),false).difficulty==value,"Solo save metadata lost difficulty");
      DifficultyRoom112 room=new DifficultyRoom112(setup,null);room.lobby();
      check(((RoomEngine112)room.engines[0]).difficulty==value&&((RoomEngine112)room.engines[1]).difficulty==value,"Room engine preparation lost difficulty");
      room.games[1].changeDifficulty112(changed);check(room.games[0].setup.difficulty==value&&room.games[1].setup.difficulty==value,"Guest changed host difficulty");
      try{room.games[0].changeDifficulty112(4);throw new AssertionError("Invalid host difficulty accepted");}catch(java.io.IOException expected){checks++;}
      room.games[0].changeDifficulty112(changed);room.until(()->room.games[0].ready&&room.games[1].ready&&room.games[1].setup.difficulty==changed,4000,"difficulty broadcast");
      check(((RoomEngine112)room.engines[0]).difficulty==changed&&((RoomEngine112)room.engines[1]).difficulty==changed,"Changed difficulty missed engine prepare");
      room.games[0].start();room.games[0].changeDifficulty112(selected);check(room.games[0].setup.difficulty==changed,"Countdown changed difficulty");
      room.until(()->room.games[0].playing&&room.games[1].playing,1500,"difficulty start");room.runFrames(24);
      room.games[0].changeDifficulty112(selected);check(room.games[0].setup.difficulty==changed,"Running game changed difficulty");
      final byte[][] saved={null};room.games[0].save(bytes->saved[0]=bytes);room.until(()->saved[0]!=null,3000,"difficulty save");
      MatchSetup savedSetup=room.games[0].savedSetup();check(savedSetup.difficulty==changed,"Saved setup lost difficulty");
      DifficultyRoom112 resumed=new DifficultyRoom112(savedSetup,saved[0]);resumed.games[0].changeDifficulty112(selected);check(resumed.games[0].setup.difficulty==changed,"Resuming game changed difficulty");
      resumed.lobby();resumed.start();resumed.runFrames(12);check(((RoomEngine112)resumed.engines[1]).difficulty==changed,"Restored guest engine lost difficulty");
      resumed.games[0].leave();resumed.games[0].changeDifficulty112(selected);check(resumed.games[0].setup.difficulty==changed,"Closed game changed difficulty");
      Time time=new Time();Peer host=new Peer(true,time),guest=new Peer(false,time);host.match.hostSettings(setup,null);host.match.hostMap(new byte[4096],"Difficulty test",true);host.match.connected();guest.match.connected();
      for(int i=0;i<2000&&(!host.match.ready||!guest.match.ready);i++){deliver(host,guest);deliver(guest,host);time.now+=16;}
      check(host.match.ready&&guest.match.ready&&host.engine.difficulty==value&&guest.engine.difficulty==value,"Nearby configuration lost difficulty");
      host.match.start();for(int i=0;i<2000&&Math.min(host.engine.frames,guest.engine.frames)<24;i++){deliver(host,guest);deliver(guest,host);time.now+=16;host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);}
      check(Math.min(host.engine.frames,guest.engine.frames)>=24,"Nearby fourth difficulty failed gameplay");
      final byte[][] nearbySaved={null};host.match.save(bytes->nearbySaved[0]=bytes);
      for(int i=0;i<2000&&nearbySaved[0]==null;i++){deliver(host,guest);deliver(guest,host);time.now+=16;host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);}
      check(nearbySaved[0]!=null,"Nearby difficulty save did not complete");
      int savedFrame=java.nio.ByteBuffer.wrap(MatchSnapshot.decode(nearbySaved[0]).state).getInt(8);
      MatchSetup nearbySetup=MatchSetup.read(host.match.setup.json(),true);
      Time reloadTime=new Time();Peer reloadHost=new Peer(true,reloadTime),reloadGuest=new Peer(false,reloadTime);
      reloadHost.match.hostSettings(nearbySetup,nearbySaved[0]);reloadHost.match.hostMap(new byte[4096],"Saved difficulty test",true);reloadHost.match.connected();reloadGuest.match.connected();
      for(int i=0;i<2000&&(!reloadHost.match.ready||!reloadGuest.match.ready);i++){deliver(reloadHost,reloadGuest);deliver(reloadGuest,reloadHost);reloadTime.now+=16;}
      check(reloadHost.match.ready&&reloadGuest.match.ready&&reloadHost.engine.difficulty==value&&reloadGuest.engine.difficulty==value&&reloadGuest.engine.frames==savedFrame,"Nearby restored setup lost difficulty");
      reloadHost.match.start();for(int i=0;i<2000&&Math.min(reloadHost.engine.frames,reloadGuest.engine.frames)<savedFrame+12;i++){deliver(reloadHost,reloadGuest);deliver(reloadGuest,reloadHost);reloadTime.now+=16;reloadHost.match.pulse(false);reloadGuest.match.pulse(false);reloadHost.match.tick(16);reloadGuest.match.tick(16);}
      check(Math.min(reloadHost.engine.frames,reloadGuest.engine.frames)>=savedFrame+12,"Nearby restored difficulty failed continuation");
      MatchSetup ums=optionSetup(0);ums.difficulty=value;DifficultyRoom112 scenario=new DifficultyRoom112(ums,null);scenario.games[0].changeDifficulty112(changed);check(scenario.games[0].setup.difficulty==value,"UMS allowed overriding map AI");
    }
    System.out.println("PASS four CPU difficulties: solo/Room/Nearby JSON, copy, initial prepare, host control, saved setup, restore, gameplay and five languages");
  }
  public static void main(String[] args)throws Exception {
    difficultyCases112();
    check(RoomProtocol.BUILD==81,"Room simulation gate is not build 81");
    check(NearbyProtocol.BUILD==112,"Nearby simulation gate is not build 112");
    optionCases();
    // Simulation changes reject delivered111 Room80 and other incompatible versions.
    for(boolean host:new boolean[]{true,false}) {
      for(int old:new int[]{77,78,79,80,82}) {
        RoomMatchTest.Network pair=new RoomMatchTest.Network(2,null,null);RoomMatch room=pair.games[host?0:1];RoomMatchTest.Engine engine=pair.engines[host?0:1];
        room.connected(host?1:0,"Other build device");room.receive(host?1:0,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello(old)));
        check(room.closed&&!room.playing,"Room accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(engine.starts==0&&engine.frame==0,"Mixed Room builds started gameplay");
        check(room.status.contains("same StarDroid version"),"Room mismatch explanation is missing");
      }
      for(int old:new int[]{106,107,108,109,110,111,113}) {
        Time time=new Time();Peer peer=new Peer(host,time);if(host)peer.match.hostMap(new byte[32],"Version fixture",true);
        peer.match.connected();peer.match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello(old)));
        check(peer.match.closed&&peer.closed&&!peer.match.playing,"Nearby accepted simulation build "+old+" as "+(host?"host":"guest"));
        check(peer.engine.prepared==0&&peer.engine.starts==0&&peer.engine.frames==0,"Mixed Nearby builds reached preparation/gameplay");
        check(peer.engine.stopped.contains("same StarDroid version"),"Nearby mismatch explanation is missing");
      }
    }
    // Positive Room control uses actual production lobby, countdown and turn flow.
    RoomMatchTest.Network currentRoom=new RoomMatchTest.Network(2,null,null);currentRoom.lobby();currentRoom.start();currentRoom.runFrames(120);
    check(currentRoom.engines[0].frame>=120&&currentRoom.engines[1].frame>=120&&!currentRoom.games[0].closed&&!currentRoom.games[1].closed,"Matching Room81 peers did not advance");
    // Positive control: two current Nearby peers exchange an unchanged map and advance.
    Time time=new Time();Peer host=new Peer(true,time),guest=new Peer(false,time);host.match.hostMap(new byte[70001],"Current simulation",true);host.match.connected();guest.match.connected();
    for(int i=0;i<2000&&(!host.match.ready||!guest.match.ready);i++){deliver(host,guest);deliver(guest,host);time.now+=16;}
    check(host.match.ready&&guest.match.ready&&!host.match.closed&&!guest.match.closed,"Matching Nearby112 peers failed handshake/map transfer");
    host.match.start();
    for(int i=0;i<400;i++){deliver(host,guest);deliver(guest,host);time.now+=16;host.match.pulse(false);guest.match.pulse(false);host.match.tick(16);guest.match.tick(16);check(!host.match.closed&&!guest.match.closed,"Matching Nearby112 peers disconnected");}
    check(host.engine.starts==1&&guest.engine.starts==1&&host.engine.frames>=100&&guest.engine.frames>=100,"Matching Nearby112 peers failed to advance");
    System.out.println("RESULT {\"testedBuild\":112,\"roomProtocol\":81,\"nearbyBuild\":112,\"checks\":"+checks+",\"rejectedRoom80BeforeGameplay\":true,\"rejectedNearby111BeforePreparation\":true,\"roomRejectsDelivered111\":true ,\"optionRoomFrames\":"+optionRoomFrames+",\"optionNearbyFrames\":"+optionNearbyFrames+",\"currentRoomFrames\":"+Math.min(currentRoom.engines[0].frame,currentRoom.engines[1].frame)+",\"currentNearbyFrames\":"+Math.min(host.engine.frames,guest.engine.frames)+"}");
  }
}
