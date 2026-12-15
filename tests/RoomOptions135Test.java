package org.openbw.androidtest;

import java.io.*;
import java.lang.reflect.Field;
import java.nio.ByteBuffer;
import java.util.*;

/** Real lobby revision/transport state with a counted, deterministic engine. */
public final class RoomOptions135Test {
  static int checks,edits,preparesSaved,stalePackets,directPrepares,batchedPrepares;
  static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static int epoch(RoomMatch game)throws Exception{Field f=RoomMatch.class.getDeclaredField("epoch");f.setAccessible(true);return f.getInt(game);}
  static final class Engine extends RoomMatchTest.Engine {
    int prepares;MatchSetup preparedSetup;boolean throwPrepare;
    final List<String> events=new ArrayList<>();
    @Override public long[] prepare(byte[] map,MatchSetup setup,int local,boolean bw)throws Exception{
      prepares++;events.add("prepare");if(throwPrepare)throw new IOException("Injected prepare failure");
      preparedSetup=setup.copy();super.prepare(map,setup,local,bw);state=state*31+setup.matchOptions113;
      return new long[]{12345,hash()};
    }
  }
  static final class Network extends RoomMatchTest.Network {
    int configs;
    Network(int n,MatchSetup settings,byte[] saved)throws Exception{
      super(n,null,settings);delay=true;
      for(int i=0;i<n;i++)replace(i);
      games[0].hostSettings(settings,saved);games[0].hostMap(map,"Options latency fixture",true);
    }
    void replace(int id){
      Engine engine=new Engine();engines[id]=engine;
      games[id]=new RoomMatch(id==0,id%3,"Player "+id,engine,new RoomMatch.Link(){
        public void send(int to,byte[] packet){try{if(RoomProtocol.read(packet).type==RoomProtocol.CONFIG)configs++;}catch(Exception e){throw new RuntimeException(e);}schedule(id,to,packet);}
        public void drop(int peer){}public void close(){}
      },null,clock);
    }
    Engine engine(int id){return(Engine)engines[id];}
    void twoReady(){connect(1);until(()->games[0].ready,4000,"Initial lobby");}
    void settled(int options){until(()->games[0].ready&&games[1].ready&&games[1].setup.matchOptions113==options,4000,"Final settings");}
  }
  static MatchSetup settings(){MatchSetup s=new MatchSetup(true);s.starts=4;return s;}
  static byte[] snapshot(Engine engine)throws Exception{byte[][] commands=new byte[8][];Arrays.fill(commands,RoomProtocol.EMPTY);return new RoomSnapshot(engine.snapshot(),commands,0).encode();}
  static void stale(Network n,int oldEpoch,long oldHash)throws Exception{
    byte[] ready=ByteBuffer.allocate(16).putLong(12345).putLong(oldHash).array();
    for(byte[] packet:new byte[][]{RoomProtocol.pack(RoomProtocol.MAP_READY,oldEpoch,0,0,ready),RoomProtocol.pack(RoomProtocol.READY,oldEpoch,0,oldHash,RoomProtocol.EMPTY)}){
      n.games[0].receive(1,packet);stalePackets++;check(!n.games[0].closed,"Old readiness closed the lobby");check(!n.games[0].ready,"Old readiness reenabled Start");
    }
  }
  static void batching()throws Exception{
    Network n=new Network(2,settings(),null);n.twoReady();RoomMatch host=n.games[0];Engine engine=n.engine(0);
    int before=engine.prepares,configs=n.configs,oldEpoch=epoch(host);long oldHash=engine.hash();
    host.beginMatchOptions135();host.endMatchOptions135();host.preparePending135();check(engine.prepares==before&&host.ready,"Opening unchanged options rebuilt map");
    host.beginMatchOptions135();
    for(int mask=1;mask<16;mask++){
      host.changeMatchOptions113(mask,(mask&1)!=0);edits++;
      check(host.setup.matchOptions113==mask,"Option was not immediately observable by next UI frame");
      check(!host.ready&&!host.playing&&host.countdown==0,"Dirty options retained readiness");
      host.preparePending135();check(engine.prepares==before,"Open editor reinitialized native engine");
      host.start();check(host.countdown==0,"Dirty options started match");
    }
    check(n.configs==configs,"Partly edited options reached clients before prepare");stale(n,oldEpoch,oldHash);
    engine.events.add("selected-frame-presented");host.endMatchOptions135();
    check(engine.prepares==before,"Closing editor rebuilt before presentation");
    engine.events.add("closed-frame-presented");host.preparePending135();
    check(engine.prepares==before+1,"Multiple edits were not one final prepare");
    check(engine.events.get(engine.events.size()-2).equals("closed-frame-presented"),"Preparation preceded final frame");
    check(engine.preparedSetup.matchOptions113==15&&engine.preparedSetup.heroMode,"Prepared stale options");
    host.preparePending135();check(engine.prepares==before+1,"Pending work prepared twice");
    stale(n,oldEpoch,oldHash);n.settled(15);check(n.engine(1).preparedSetup.matchOptions113==15,"Client prepared stale options");
    check(n.engine(0).hash()==n.engine(1).hash(),"Final initial state differs");batchedPrepares=engine.prepares-before;
    n.start();n.runFrames(16);for(int frame=1;frame<=16;frame++)check(n.engines[0].trace.get(frame).equals(n.engines[1].trace.get(frame)),"Batched setup changed lockstep");
    host.beginMatchOptions135();host.changeMatchOptions113(0,false);host.endMatchOptions135();host.preparePending135();check(host.setup.matchOptions113==15,"Running match accepted edit");
  }
  static void baselineAndReverted()throws Exception{
    Network direct=new Network(2,settings(),null);direct.twoReady();int before=direct.engine(0).prepares;
    for(int mask=1;mask<16;mask++)direct.games[0].changeMatchOptions113(mask,(mask&1)!=0);
    directPrepares=direct.engine(0).prepares-before;
    check(directPrepares==15,"Direct-call baseline did not prepare for every edit");
    check(direct.engine(0).preparedSetup.matchOptions113==15&&direct.engine(0).preparedSetup.heroMode,"Direct baseline prepared wrong final options");
    preparesSaved=directPrepares-batchedPrepares;check(preparesSaved==14,"Measured preparation reduction differs");
    Network reverted=new Network(2,settings(),null);reverted.twoReady();RoomMatch host=reverted.games[0];before=reverted.engine(0).prepares;
    long originalHash=reverted.engine(0).hash();String originalSetup=host.setup.json().toString();
    host.beginMatchOptions135();host.changeMatchOptions113(1,false);host.changeMatchOptions113(0,false);
    check(host.setup.json().toString().equals(originalSetup),"Reverted edit did not restore visible setup");
    check(!host.ready&&reverted.engine(0).prepares==before,"Reverted editor revived stale preparation");
    host.endMatchOptions135();host.preparePending135();host.preparePending135();
    check(reverted.engine(0).prepares==before+1,"Reverted edits need exactly one current preparation");
    check(reverted.engine(0).hash()==originalHash,"Reverted edits changed original initial hash");
    reverted.settled(0);check(host.ready&&reverted.games[1].ready,"Reverted settings did not regain readiness");
    check(reverted.engine(1).hash()==originalHash,"Client reverted preparation differs from original");
    check(host.setup.json().toString().equals(originalSetup),"Final reverted settings differ from original");
  }
  static void roster()throws Exception{
    Network n=new Network(3,settings(),null);n.twoReady();RoomMatch host=n.games[0];int count=n.engine(0).prepares;
    host.beginMatchOptions135();host.changeMatchOptions113(3,false);host.setSlot(2,1);n.connect(2);
    n.until(()->host.joined()==3,4000,"Join while editing");check(n.engine(0).prepares==count,"Join bypassed editing batch");
    host.disconnected(1);n.online[1]=false;n.queue.removeIf(p->p.from==1||p.to==1);n.replace(1);n.online[1]=true;n.connect(1);
    n.until(()->host.joined()==3,4000,"Reconnect while editing");check(n.engine(0).prepares==count,"Reconnect bypassed editing batch");
    host.endMatchOptions135();host.preparePending135();check(n.engine(0).prepares==count+1,"Roster batch prepared more than once");
    n.until(()->host.ready&&n.games[1].ready&&n.games[2].ready,4000,"Final roster ready");
    for(int i=1;i<3;i++){check(Arrays.equals(host.occupants,n.games[i].occupants),"Final occupants differ");check(Arrays.equals(host.names,n.games[i].names),"Final names differ");check(host.setup.json().toString().equals(n.games[i].setup.json().toString()),"Final setup differs");}
  }
  static void guards()throws Exception{
    Network n=new Network(2,settings(),null);n.twoReady();RoomMatch host=n.games[0],guest=n.games[1];int base=n.engine(1).prepares;
    guest.beginMatchOptions135();guest.changeMatchOptions113(7,true);guest.endMatchOptions135();guest.preparePending135();check(guest.setup.matchOptions113==0&&n.engine(1).prepares==base,"Client edited match options");
    host.start();host.beginMatchOptions135();host.changeMatchOptions113(7,true);host.endMatchOptions135();host.preparePending135();check(host.countdown==5&&host.setup.matchOptions113==0,"Countdown edited options");
    for(boolean failure:new boolean[]{false,true}){
      Network closed=new Network(2,settings(),null);RoomMatch h=closed.games[0];int count=closed.engine(0).prepares;
      h.beginMatchOptions135();h.changeMatchOptions113(7,false);if(failure)h.fail("Test close");else h.leave();h.endMatchOptions135();h.preparePending135();check(h.closed&&closed.engine(0).prepares==count,"Closed lobby prepared queued options");
    }
    Network failing=new Network(2,settings(),null);RoomMatch f=failing.games[0];f.beginMatchOptions135();f.changeMatchOptions113(4,false);f.endMatchOptions135();failing.engine(0).throwPrepare=true;f.preparePending135();check(f.closed&&f.status.equals("Injected prepare failure"),"Prepare failure bypassed normal room failure");
    MatchSetup ums=settings();ums.setMapSettings(new int[]{6,6,0,0,0,0,0,0},new int[]{1,1,1,1,1,1,1,1},new int[8],true,0);ums.eudTiming99=1;
    Network u=new Network(2,ums,null);int count=u.engine(0).prepares;u.games[0].beginMatchOptions135();u.games[0].changeEudTiming(2);check(u.engine(0).prepares==count+1,"UMS accidentally entered Match Options batch");
    Network reload=new Network(2,settings(),null);RoomMatch h=reload.games[0];byte[] saved=snapshot(reload.engine(0));count=reload.engine(0).prepares;
    h.beginMatchOptions135();h.changeMatchOptions113(7,true);MatchSetup restored=settings();h.reload(reload.map,"Reloaded",true,restored,saved);check(h.resuming&&reload.engine(0).prepares==count+1,"Reload deferred saved-game preparation");
    h.endMatchOptions135();h.preparePending135();check(reload.engine(0).prepares==count+1,"Reload left stale pending work");
    h.beginMatchOptions135();h.changeMatchOptions113(1,false);h.preparePending135();check(h.setup.matchOptions113==0,"Resume allowed editing");
    Network immediate=new Network(2,settings(),null);count=immediate.engine(0).prepares;immediate.games[0].changeMatchOptions113(1,false);check(immediate.engine(0).prepares==count+1,"Non-editor API behavior changed");
    count=immediate.engine(0).prepares;immediate.games[0].beginMatchOptions135();immediate.games[0].changeMatchOptions113(3,false);immediate.games[0].endMatchOptions135();immediate.games[0].changeRace(0);
    check(immediate.engine(0).prepares==count+1,"Ordinary reconfiguration did not supersede pending work");immediate.games[0].preparePending135();check(immediate.engine(0).prepares==count+1,"Superseded pending work rebuilt twice");
  }
  public static void main(String[] args)throws Exception{
    batching();baselineAndReverted();roster();guards();
    check(RoomProtocol.BUILD==86&&NearbyProtocol.BUILD==123,"Presentation batching changed simulation compatibility");
    // Retain the original mechanics checks without its obsolete build113 pin.
    MatchOptions113Test.schema();MatchOptions113Test.roomCases();MatchOptions113Test.nearbyCases();
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"retainedOptionChecks\":"+MatchOptions113Test.checks+",\"batchedEdits\":"+edits+",\"directPrepares\":"+directPrepares+",\"batchedPrepares\":"+batchedPrepares+",\"preparesAvoided\":"+preparesSaved+",\"revertedEditPreparedOnce\":true,\"staleReadinessPackets\":"+stalePackets+",\"framesBeforePreparation\":true,\"physicalAndroidTested\":false}");
  }
}
