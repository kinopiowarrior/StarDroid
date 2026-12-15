package org.openbw.androidtest;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import org.json.JSONObject;

/** Real production setup parsing and transport, with deterministic engine boundary probes. */
public final class MatchOptions113Test {
  static int checks,roomFrames,nearbyFrames;
  static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
  static MatchSetup setup(int mask,boolean ums)throws Exception {
    MatchSetup setup=new MatchSetup(true);setup.matchOptions113=mask;
    if(ums)setup.setMapSettings(new int[]{6,6,0,0,0,0,0,0},new int[]{1,1,1,1,1,1,1,1},new int[8],true,0);
    return setup;
  }
  static final class RoomEngine extends RoomMatchTest.Engine {
    int options=-1;
    public long[] prepare(byte[] map,MatchSetup setup,int local,boolean bw)throws Exception {
      super.prepare(map,setup,local,bw);options=setup.matchOptions113;state=state*31+options;
      return new long[]{12345,hash()};
    }
    public byte[] snapshot()throws Exception {byte[] result=super.snapshot();ByteBuffer.wrap(result).putInt(16,options);return result;}
    public void restore(byte[] state)throws Exception {
      if(ByteBuffer.wrap(state).getInt(16)!=options)throw new IOException("Saved match options mismatch");
      super.restore(state);
    }
  }
  static final class Room extends RoomMatchTest.Network {
    Room(MatchSetup selected,byte[] saved)throws Exception {
      super(2,saved,selected);
      for(int i=0;i<2;i++) {
        final int id=i;engines[i]=new RoomEngine();
        games[i]=new RoomMatch(i==0,i,"Options player "+i,engines[i],new RoomMatch.Link(){
          public void send(int to,byte[] data){schedule(id,to,data);}public void drop(int peer){}public void close(){}
        },null,clock);
      }
      games[0].hostSettings(selected,saved);games[0].hostMap(map,"Options map",true);
    }
  }
  static final class Clock implements NearbyMatch.Clock {long now;public long now(){return now;}}
  static final class NearbyEngine implements NearbyMatch.Engine {
    int options=-1,frame,started;long state;String stopped="";
    public void configure(MatchSetup setup){options=setup.matchOptions113;}
    public long[] prepare(byte[] map,int first,int second,int slot,boolean bw){state=17*31+options;frame=0;return new long[]{12345,hash()};}
    public byte[] collect(){return new byte[0];}
    public long hash(){return state*31+frame;}
    public void apply(byte[] a,byte[] b){for(byte[] part:new byte[][]{a,b})for(byte v:part)state=state*31+(v&255);}
    public void step(){state=state*31+frame++;}
    public void started(){started++;}
    public void stopped(String reason,boolean surrendered){stopped=reason;}
    public byte[] snapshot(){return ByteBuffer.allocate(40).putInt(options).putInt(frame).putLong(state).array();}
    public void restore(byte[] bytes)throws Exception {ByteBuffer in=ByteBuffer.wrap(bytes);if(in.getInt()!=options)throw new IOException("Saved match options mismatch");frame=in.getInt();state=in.getLong();}
  }
  static final class Peer {
    final NearbyEngine engine=new NearbyEngine();final ArrayDeque<byte[]> wire=new ArrayDeque<>();final NearbyMatch game;
    Peer(boolean host,Clock clock){game=new NearbyMatch(host,1,host?"Host":"Guest",engine,new NearbyMatch.Link(){public void send(byte[] data){wire.add(data);}public void close(){}},null,clock);}
  }
  static final class Pair {
    final Clock clock=new Clock();final Peer host=new Peer(true,clock),guest=new Peer(false,clock);
    Pair(MatchSetup setup,byte[] saved)throws Exception {
      host.game.hostSettings(setup,saved);host.game.hostMap(new byte[4096],"Options test",true);host.game.connected();guest.game.connected();
    }
    void step(){if(!host.wire.isEmpty())guest.game.receive(host.wire.remove());if(!guest.wire.isEmpty())host.game.receive(guest.wire.remove());clock.now+=16;host.game.pulse(false);guest.game.pulse(false);host.game.tick(16);guest.game.tick(16);check(!host.game.closed&&!guest.game.closed,"Nearby stopped: "+host.engine.stopped+" / "+guest.engine.stopped);}
    void until(java.util.function.BooleanSupplier done,String name){for(int i=0;i<4000&&!done.getAsBoolean();i++)step();check(done.getAsBoolean(),name);}
    void lobby(){until(()->host.game.ready&&guest.game.ready,"Nearby ready");}
    void play(int frames){int wanted=host.engine.frame+frames;host.game.start();until(()->host.engine.frame>=wanted&&guest.engine.frame>=wanted,"Nearby frames");nearbyFrames+=frames;}
  }
  static void schema()throws Exception {
    check(new MatchSetup(false).matchOptions113==0&&new MatchSetup(true).matchOptions113==0,"Fresh setup enables gameplay options");
    for(boolean original:new boolean[]{false,true})for(boolean single:new boolean[]{false,true}){
      int value=MatchSetup.migrateLarvaPreferences113(original,single);
      check(value==((original?0:1)|(single?2:0)),"Legacy controls migration changed semantics");
      check((value&12)==0,"Legacy migration enabled new gameplay changes");
    }
    for(boolean ums:new boolean[]{false,true}) {
      JSONObject legacy=setup(0,ums).json();legacy.remove("matchOptions113");check(MatchSetup.read(legacy,true).matchOptions113==0,"Legacy setup did not default to zero");
      for(Object invalid:new Object[]{-1,16,255,1.5,"1",true,JSONObject.NULL}) {
        JSONObject value=setup(0,ums).json();value.put("matchOptions113",invalid);
        try{MatchSetup.read(value,true);throw new AssertionError("Invalid options accepted "+invalid);}catch(IOException expected){checks++;}
      }
      for(int mask=0;mask<16;mask++) {
        MatchSetup value=setup(mask,ums);
        check(MatchSetup.read(value.json(),true).matchOptions113==mask,"JSON lost mask");
        check(value.copy().matchOptions113==mask,"Copy lost mask");
      }
    }
  }
  static void roomCases()throws Exception {
    for(boolean ums:new boolean[]{false,true})for(int mask=0;mask<16;mask++) {
      MatchSetup selected=setup(mask,ums);Room room=new Room(selected,null);room.lobby();
      for(int i=0;i<2;i++)check(room.games[i].setup.matchOptions113==mask&&((RoomEngine)room.engines[i]).options==mask,"Room initial options lost");
      int next=mask^8;
      room.games[1].changeMatchOptions113(next,!ums);
      check(room.games[0].setup.matchOptions113==mask&&room.games[1].setup.matchOptions113==mask,"Guest changed options");
      try{room.games[0].changeMatchOptions113(16,false);throw new AssertionError("Invalid host options");}catch(IOException expected){checks++;}
      if(ums)try{room.games[0].changeMatchOptions113(mask,true);throw new AssertionError("UMS hero enabled");}catch(IOException expected){checks++;}
      room.games[0].changeMatchOptions113(next,!ums);
      check(!room.games[0].ready,"Changing options did not invalidate ready state");
      room.until(()->room.games[0].ready&&room.games[1].ready&&room.games[1].setup.matchOptions113==next,4000,"Options broadcast");
      check(((RoomEngine)room.engines[0]).options==next&&((RoomEngine)room.engines[1]).options==next,"Engine did not reconfigure options");
      room.games[0].start();check(room.games[0].countdown>0,"No countdown");room.games[0].changeMatchOptions113(mask,false);
      check(room.games[0].setup.matchOptions113==next,"Countdown changed options");
      room.until(()->room.games[0].playing&&room.games[1].playing,1500,"Options start");room.runFrames(16);roomFrames+=16;
      room.games[0].changeMatchOptions113(mask,false);check(room.games[0].setup.matchOptions113==next,"Running match changed options");
      final byte[][] saved={null};room.games[0].save(bytes->saved[0]=bytes);room.until(()->saved[0]!=null,3000,"Options save");
      MatchSetup savedSetup=room.games[0].savedSetup();check(savedSetup.matchOptions113==next,"Saved setup lost options");
      Room restored=new Room(savedSetup,saved[0]);restored.games[0].changeMatchOptions113(mask,false);
      check(restored.games[0].setup.matchOptions113==next,"Resume changed options");restored.lobby();restored.start();restored.runFrames(12);roomFrames+=12;
      check(((RoomEngine)restored.engines[0]).options==next&&((RoomEngine)restored.engines[1]).options==next,"Restored engines lost options");
      restored.games[0].leave();restored.games[0].changeMatchOptions113(mask,false);check(restored.games[0].setup.matchOptions113==next,"Closed host changed options");
    }
  }
  static void nearbyCases()throws Exception {
    for(int mask=0;mask<16;mask++) {
      MatchSetup selected=setup(mask,false);Pair pair=new Pair(selected,null);pair.lobby();
      check(pair.host.engine.options==mask&&pair.guest.engine.options==mask,"Nearby configured options differ");pair.play(16);
      final byte[][] saved={null};pair.host.game.save(bytes->saved[0]=bytes);pair.until(()->saved[0]!=null,"Nearby save");
      Pair restored=new Pair(pair.host.game.setup.copy(),saved[0]);restored.lobby();restored.play(12);
      check(restored.host.engine.options==mask&&restored.guest.engine.options==mask,"Nearby restore lost options");
    }
  }
  static void versions()throws Exception {
    check(RoomProtocol.BUILD==82&&NearbyProtocol.BUILD==113,"Wrong simulation gates");
    byte[] hello=new JSONObject().put("build",81).put("race",1).put("name","Old").toString().getBytes(StandardCharsets.UTF_8);
    Room room=new Room(setup(0,false),null);room.games[0].connected(1,"Old");room.games[0].receive(1,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello));
    check(room.games[0].closed&&!room.games[0].playing&&room.engines[0].starts==0,"Room112 reached gameplay");
    hello=new JSONObject().put("build",112).put("race",1).put("name","Old").toString().getBytes(StandardCharsets.UTF_8);
    Pair pair=new Pair(setup(0,false),null);pair.host.game.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello));
    check(pair.host.game.closed&&pair.host.engine.started==0,"Nearby112 reached gameplay");
  }
  public static void main(String[] args)throws Exception {
    schema();versions();roomCases();nearbyCases();
    System.out.println("RESULT {\"testedBuild\":113,\"checks\":"+checks+",\"roomFrames\":"+roomFrames+",\"nearbyFrames\":"+nearbyFrames+",\"all16Masks\":true,\"umsOptions\":true,\"saveResume\":true,\"hostGuards\":true,\"rejects112\":true}");
  }
}
