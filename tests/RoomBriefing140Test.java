package org.openbw.androidtest;

import java.io.*;import java.util.*;import java.lang.reflect.*;import org.json.*;

/** Actual RoomMatch handshake and barriers on an ordered, delayed transport. */
public final class RoomBriefing140Test {
  static int checks,scenarios;
  static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
  static int field(RoomMatch m,String name)throws Exception{Field f=RoomMatch.class.getDeclaredField(name);f.setAccessible(true);return f.getInt(m);}
  static long fieldLong(RoomMatch m,String name)throws Exception{Field f=RoomMatch.class.getDeclaredField(name);f.setAccessible(true);return f.getLong(m);}
  static final class Engine extends RoomMatchTest.Engine{
    int briefs,cancelled,prepares,changedFiles;long assets=12345,stateDelta;boolean noManifest,badManifest;
    public JSONObject coreData139()throws Exception{
      if(noManifest)return null;
      JSONArray entries=new JSONArray();for(int i=0;i<3;i++)entries.put(new JSONObject().put("name",new String[]{"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"}[i]).put("size",100+i).put("sha256",String.format("%064x",10+i+((changedFiles&(1<<i))!=0?100:0))));
      return new JSONObject().put("version",badManifest?99:1).put("files",entries);
    }
    public long hash(){return super.hash()+stateDelta;}
    public long[] prepare(byte[] map,MatchSetup s,int slot,boolean bw)throws Exception{prepares++;long[] result=super.prepare(map,s,slot,bw);result[0]=assets;return result;}
    public boolean briefing140(){briefs++;return true;}
    public void briefingCancelled140(){cancelled++;}
  }
  static final class Packet {int from,to;byte[] bytes;long due,order;Packet(int f,int t,byte[] b,long d,long o){from=f;to=t;bytes=b;due=d;order=o;}}
  static final class Net {
    final RoomMatchTest.Clock clock=new RoomMatchTest.Clock();final RoomMatch[] games;final Engine[] engines;final boolean[] online,paused;
    final PriorityQueue<Packet> packets=new PriorityQueue<>((a,b)->a.due==b.due?Long.compare(a.order,b.order):Long.compare(a.due,b.due));
    final Map<String,Long> routes=new HashMap<>();final Random random=new Random(140);final byte[] map=new byte[8192];long order;
    Net(int count,boolean ums,int timing,byte[] saved)throws Exception{this(count,ums,timing,saved,false);}
    Net(int count,boolean ums,int timing,byte[] saved,boolean deferred)throws Exception{
      scenarios++;games=new RoomMatch[count];engines=new Engine[count];online=new boolean[count];paused=new boolean[count];Arrays.fill(online,true);random.nextBytes(map);
      MatchSetup setup=new MatchSetup(true);Arrays.fill(setup.controllers,0);setup.starts=8;
      if(ums){int[] owners=new int[8],races=new int[8],forces=new int[8];for(int i=0;i<count;i++){owners[i]=6;races[i]=i%3;forces[i]=i%2;}setup.setMapSettings(owners,races,forces,true,0);setup.eudTiming99=timing;setup.eudOptions109=timing==2?3:0;}
      else for(int i=0;i<count;i++){setup.controllers[i]=1;setup.races[i]=i%3;}
      for(int i=0;i<count;i++){final int id=i;engines[i]=new Engine();games[i]=new RoomMatch(i==0,i%3,"Player "+i,engines[i],new RoomMatch.Link(){public void send(int to,byte[] packet){String route=id+":"+to;long due=Math.max(clock.now+4+random.nextInt(25),routes.getOrDefault(route,0L)+1);routes.put(route,due);packets.add(new Packet(id,to,packet,due,order++));}public void close(){}public void drop(int id){}},null,clock);}
      games[0].hostSettings(setup,saved);games[0].hostMap(map,"Briefing map",true);
      if(!deferred){connect();until(()->games[0].ready,5000,"lobby");}
    }
    void connect(){for(int i=1;i<games.length;i++){games[0].connected(i,"Player "+i);games[i].connected(0,"Player 0");}}
    void step(){step(true);}
    void step(boolean assertOpen){clock.now+=16;int guard=0;while(!packets.isEmpty()&&packets.peek().due<=clock.now){Packet p=packets.remove();if(online[p.from]&&online[p.to])games[p.to].receive(p.from,p.bytes);if(++guard>10000)throw new AssertionError("packet loop");}for(int i=0;i<games.length;i++)if(online[i]){games[i].pulse(paused[i]);games[i].tick(16);if(assertOpen)check(!games[i].closed,"Peer "+i+" failed: "+games[i].status);}}
    void ticks(int n){for(int i=0;i<n;i++)step();}
    void until(java.util.function.BooleanSupplier yes,int max,String name){for(int i=0;i<max&&!yes.getAsBoolean();i++)step();check(yes.getAsBoolean(),name+" timed out: "+games[0].status);}
    boolean allBrief(){for(int i=0;i<games.length;i++)if(online[i]&&!games[i].briefing140)return false;return true;}
    boolean allPlaying(){for(int i=0;i<games.length;i++)if(online[i]&&!games[i].playing)return false;return true;}
    void enter(){games[0].start();until(this::allBrief,200,"brief entry");}
    void ready(){for(int i=0;i<games.length;i++)if(online[i])games[i].finishBriefing140();}
    void assertFrozen(String why){for(int i=0;i<games.length;i++)if(online[i])check(!games[i].playing&&engines[i].frame==0,why+" peer "+i);}
    void synchronizedFrames(){until(()->engines[0].frame>=80,5000,"simulation");for(int frame:engines[0].trace.keySet())for(int i=1;i<games.length;i++)if(online[i]&&engines[i].trace.containsKey(frame))check(engines[0].trace.get(frame).equals(engines[i].trace.get(frame)),"Post-briefing state differs at "+frame);}
  }
  public static void main(String[] args)throws Exception{
    for(int n=2;n<=8;n++)for(int timing:new int[]{1,2}){
      Net net=new Net(n,true,timing,null);net.enter();net.ticks(400);net.assertFrozen("Briefing advanced simulation");
      int prepares=net.engines[0].prepares;net.games[0].changeMatchOptions113(0,false);net.games[0].changeEudTiming(timing==1?2:1);net.games[0].settingsChanged();
      check(net.engines[0].prepares==prepares,"Settings reconfigured an active briefing");
      for(int i=0;i<n-1;i++)net.games[i].finishBriefing140();net.ticks(400);net.assertFrozen("Fast readers bypassed last reader");check(net.games[0].countdown==0,"Countdown before every reader ready");
      net.games[n-1].finishBriefing140();net.until(()->net.games[0].countdown>0,200,"all ready countdown");net.until(net::allPlaying,500,"start");
      if(n==2){net.games[0].receive(1,RoomProtocol.pack(RoomProtocol.BRIEFING_CANCEL,field(net.games[0],"epoch"),field(net.games[0],"briefingRound140"),fieldLong(net.games[0],"initialHash"),RoomProtocol.EMPTY));check(!net.games[0].closed,"A late briefing cancel killed a started match");}
      for(int i=0;i<n;i++)check(net.engines[i].briefs==1&&net.engines[i].starts==1,"Brief/start ran more than once");net.synchronizedFrames();
    }
    for(int canceller:new int[]{0,1})for(boolean countdown:new boolean[]{false,true}){
      Net net=new Net(3,true,1,null);net.enter();int oldRound=field(net.games[0],"briefingRound140"),epoch=field(net.games[0],"epoch");long hash=net.engines[1].hash();
      if(countdown){net.ready();net.until(()->net.games[0].countdown>0,200,"countdown");}
      net.games[canceller].cancelBriefing140();net.until(()->!net.games[0].briefing140&&!net.games[1].briefing140&&!net.games[2].briefing140,300,"cancel");net.ticks(400);net.assertFrozen("Cancelled briefing started");
      for(Engine e:net.engines)check(e.cancelled==1,"Cancel did not return all readers to lobby");
      net.enter();net.games[0].receive(1,RoomProtocol.pack(RoomProtocol.BRIEFING_READY,epoch,oldRound,hash,RoomProtocol.EMPTY));net.games[0].finishBriefing140();net.games[2].finishBriefing140();net.ticks(400);net.assertFrozen("Stale previous-ready bypassed barrier");
      net.games[1].finishBriefing140();net.until(net::allPlaying,500,"restart after cancel");net.synchronizedFrames();
    }
    Net paused=new Net(2,true,2,null);paused.enter();paused.paused[1]=true;paused.ticks(20);paused.ready();paused.ticks(400);paused.assertFrozen("Background reader started game");check(paused.games[0].countdown==0,"Paused briefing began countdown");
    paused.paused[1]=false;paused.until(()->paused.games[0].countdown>0,300,"foreground restart");paused.ticks(40);paused.paused[1]=true;paused.until(()->paused.games[0].countdown==0,300,"pause cancels countdown");paused.paused[1]=false;paused.until(paused::allPlaying,600,"resume ready briefing");paused.synchronizedFrames();
    Net departure=new Net(3,true,1,null);departure.enter();departure.online[2]=false;departure.games[0].disconnected(2);departure.until(()->!departure.games[0].briefing140&&!departure.games[1].briefing140,500,"departure cancels brief");
    departure.games[0].setSlot(2,0);departure.until(()->departure.games[0].ready,500,"close departed slot");departure.enter();departure.ready();departure.until(departure::allPlaying,500,"remaining players start");departure.synchronizedFrames();
    Net hostGone=new Net(2,true,1,null);hostGone.enter();hostGone.games[1].disconnected(0);check(hostGone.games[1].closed&&hostGone.engines[1].stopped.contains("Host disconnected"),"Host loss stranded brief room");
    Net melee=new Net(2,false,1,null);melee.games[0].start();melee.until(melee::allPlaying,500,"melee");check(melee.engines[0].briefs==0&&melee.engines[1].briefs==0,"Melee gained unwanted briefing");
    Net savedSource=new Net(2,true,1,null);savedSource.enter();savedSource.ready();savedSource.until(savedSource::allPlaying,500,"saved source");final byte[][] saved={null};savedSource.games[0].save(b->saved[0]=b);savedSource.until(()->saved[0]!=null,500,"save");
    Net restored=new Net(2,true,1,saved[0]);restored.games[0].start();restored.until(restored::allPlaying,500,"restore");check(restored.engines[0].briefs==0&&restored.engines[1].briefs==0,"Saved match replayed initial briefing");restored.synchronizedFrames();
    for(int mask=1;mask<8;mask++){
      Net mismatch=new Net(2,false,1,null,true);mismatch.engines[1].assets++;mismatch.engines[1].changedFiles=mask;mismatch.connect();for(int i=0;i<150;i++)mismatch.step(false);
      for(int peer=0;peer<2;peer++){String reason=mismatch.engines[peer].stopped;check(mismatch.games[peer].closed&&reason.startsWith("Different game files:"),"Specific file error not delivered to peer "+peer+": "+reason);
        for(int f=0;f<3;f++){String name=new String[]{"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"}[f];check(reason.contains(name)==((mask&(1<<f))!=0),"Wrong differing file list "+reason);}}
    }
    Net state=new Net(2,false,1,null,true);state.engines[1].stateDelta=1;state.connect();for(int i=0;i<150;i++)state.step(false);
    for(Engine e:state.engines)check(e.stopped.contains("Core game files match")&&e.stopped.contains("starting game state differs"),"State mismatch misreported as file mismatch");
    Net restoredMismatch=new Net(2,true,1,saved[0],true);restoredMismatch.engines[1].stateDelta=1;restoredMismatch.connect();for(int i=0;i<200;i++)restoredMismatch.step(false);
    for(Engine e:restoredMismatch.engines)check(e.stopped.contains("Core game files match")&&e.stopped.contains("restored game state differs"),"Restored state mismatch misreported as file mismatch");
    Net longError=new Net(2,false,1,null);StringBuilder detail=new StringBuilder("Different game files: STARDAT.MPQ, BROODAT.MPQ, patch_rt.mpq.\n");for(int i=0;i<30;i++)detail.append("Full readable detail on both devices.\n");String expected=CoreDataDiagnostics139.errorText(detail.toString());longError.games[0].fail(detail.toString());for(int i=0;i<100;i++)longError.step(false);
    for(Engine e:longError.engines)check(e.stopped.equals(expected)&&e.stopped.length()>180&&e.stopped.contains("\n"),"Full multiline error was truncated");
    for(int invalid=0;invalid<3;invalid++){
      Net optional=new Net(2,false,1,null,true);optional.engines[1].assets++;optional.engines[1].noManifest=invalid==0;optional.engines[1].badManifest=invalid==1;optional.connect();for(int i=0;i<150;i++)optional.step(false);
      check(optional.games[0].closed&&optional.games[1].closed,"Optional metadata bypassed native archive guard");
      check(optional.engines[0].stopped.contains(invalid==2?"file details could not isolate it":"Core game files differ"),"Invalid/unavailable metadata fallback mislabeled data");
    }
    Net multiple=new Net(3,false,1,null,true);multiple.engines[2].assets++;multiple.engines[2].changedFiles=4;multiple.connect();for(int i=0;i<180;i++)multiple.step(false);
    check(!multiple.games[0].closed&&!multiple.games[1].closed&&multiple.games[2].closed,"Mismatch closed unrelated players");
    check(multiple.games[0].diagnostics().contains("Player 2: Different game files: patch_rt.mpq"),"Host lost offending player/file detail");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"scenarios\":"+scenarios+"}");
  }
}
