package org.openbw.androidtest;
import java.io.*;import java.util.*;
/** Production room transport; native timer and player-removal semantics have a separate integration test. */
public final class RoomDrop105Test {
 static int checks;
 static void need(boolean b,String why){++checks;if(!b)throw new AssertionError(why);}
 static final class Engine implements RoomMatch.Engine {
  int frame,slot,seconds=45,records,lastLeft=-1;int[] removed=new int[8];String stopped="";TreeMap<Integer,Long> trace=new TreeMap<Integer,Long>();
  public long[] prepare(byte[] map,MatchSetup setup,int local,boolean bw){frame=0;slot=local;records=0;lastLeft=-1;Arrays.fill(removed,0);trace.clear();return new long[]{12345,hash()};}
  public int dropWaitSeconds(){return seconds;}
  public long dropClock105(){return (frame*42L)&0xffffffffL;}
  public byte[] collect(){return new byte[0];}
  public long hash(){long h=frame*31+records;h=h*31+lastLeft;for(int n:removed)h=h*31+n;return h;}
  public void apply(byte[][] all){for(int p=0;p<8;p++)for(int at=0;at<all[p].length;){int n=(all[p][at]&255)|((all[p][at+1]&255)<<8),op=all[p][at+2]&255;if(op==215){records++;lastLeft=all[p][at+7]&255;}else if(op==87)removed[p]=all[p][at+3]&255;else throw new AssertionError("Unexpected mock command");at+=n+2;}}
  public void step(){frame++;trace.put(frame,hash());}
  public byte[] snapshot()throws Exception{ByteArrayOutputStream b=new ByteArrayOutputStream();DataOutputStream d=new DataOutputStream(b);d.writeInt(frame);d.writeInt(records);d.writeInt(lastLeft);for(int n:removed)d.writeInt(n);return b.toByteArray();}
  public void restore(byte[] b)throws Exception{DataInputStream d=new DataInputStream(new ByteArrayInputStream(b));frame=d.readInt();records=d.readInt();lastLeft=d.readInt();for(int i=0;i<8;i++)removed[i]=d.readInt();trace.clear();}
  public void started(){}public void stopped(String why,boolean surrendered){stopped=why;}public void countdown(int n){}public void reloading(){}
 }
 static final class Net {
  RoomMatchTest.Clock clock=new RoomMatchTest.Clock();Random random=new Random(105);RoomMatch[] games;Engine[] engines;boolean[] online,hold,pause,freeze;
  PriorityQueue<RoomMatchTest.Packet> queue=new PriorityQueue<>((a,b)->a.due==b.due?Long.compare(a.order,b.order):Long.compare(a.due,b.due));
  ArrayList<RoomMatchTest.Packet> held=new ArrayList<>();Map<String,Long> routes=new HashMap<>();long order;byte[] map=new byte[4096];MatchSetup setup;
  Net(int count,byte[] snapshot,MatchSetup prior)throws Exception{
   games=new RoomMatch[count];engines=new Engine[count];online=new boolean[count];hold=new boolean[count];pause=new boolean[count];freeze=new boolean[count];Arrays.fill(online,true);random.nextBytes(map);
   setup=prior==null?new MatchSetup(true):prior.copy();if(prior==null){setup.starts=8;Arrays.fill(setup.controllers,0);for(int i=0;i<count;i++)setup.controllers[i]=1;}
   for(int i=0;i<count;i++){final int id=i;engines[i]=new Engine();Map<String,byte[]> cache=new HashMap<>();
    games[i]=new RoomMatch(i==0,1,"Peer "+i,engines[i],new RoomMatch.Link(){public void send(int to,byte[] b){String route=id+":"+to;long due=Math.max(clock.now+4+random.nextInt(85),routes.getOrDefault(route,0L)+1);routes.put(route,due);queue.add(new RoomMatchTest.Packet(id,to,b,due,order++));}public void drop(int peer){if(id==0)online[peer]=false;}public void close(){}},new NearbyMatch.MapCache(){public byte[] read(String d,int n){return cache.get(d);}public void write(String d,byte[] b){cache.put(d,b);}},clock);
   }
   games[0].hostSettings(setup,snapshot);games[0].hostMap(map,"Drop fixture",true);
  }
  void step()throws Exception{clock.now+=16;while(!queue.isEmpty()&&queue.peek().due<=clock.now){RoomMatchTest.Packet p=queue.remove();if(!online[p.from]||!online[p.to])continue;if(p.to==0&&hold[p.from]&&RoomProtocol.read(p.data).type==RoomProtocol.INPUT){held.add(p);continue;}games[p.to].receive(p.from,p.data);}
   for(int i=0;i<games.length;i++)if(online[i]){games[i].pulse(pause[i]);if(!freeze[i])games[i].tick(16);need(!games[i].closed,"room stopped "+i+": "+engines[i].stopped);}
  }
  void until(java.util.function.BooleanSupplier good,String why)throws Exception{for(int i=0;i<10000&&!good.getAsBoolean();i++)step();need(good.getAsBoolean(),why+" timed out: "+games[0].status);}
  void cycles(int count)throws Exception{for(int i=0;i<count;i++)step();}
  void start()throws Exception{for(int i=1;i<games.length;i++){games[0].connected(i,"Peer "+i);games[i].connected(0,"Peer0");}until(()->games[0].ready,"ready");games[0].start();until(()->{for(RoomMatch g:games)if(!g.playing)return false;return true;},"start");run(32);}
  void run(int count)throws Exception{int target=engines[0].frame+count;until(()->{for(int i=0;i<engines.length;i++)if(online[i]&&engines[i].frame<target)return false;return true;},"run");compare();}
  void compare(){for(int frame:engines[0].trace.keySet())for(int i=1;i<engines.length;i++)if(online[i]&&engines[i].trace.containsKey(frame))need(engines[0].trace.get(frame).equals(engines[i].trace.get(frame)),"state differs frame="+frame+" peer="+i);}
  void recover(int peer){hold[peer]=false;for(Iterator<RoomMatchTest.Packet> it=held.iterator();it.hasNext();){RoomMatchTest.Packet p=it.next();if(p.from==peer){p.due=clock.now;queue.add(p);it.remove();}}}
 }
 static void dropCase(int seconds,boolean saveFirst)throws Exception{
  Net net=new Net(3,null,null);net.start();for(Engine e:net.engines)e.seconds=seconds;
  net.hold[1]=true;final byte[][] saved={null};if(saveFirst){net.cycles(30);net.games[0].save(b->saved[0]=b);}
  net.until(()->net.games[0].dropSeconds105()>=0,"window");need(!net.games[2].canDropWaiting105(),"guest may drop peers");
  if(seconds>0){need(!net.games[0].canDropWaiting105(),"drop allowed early");int frame=net.engines[0].frame;net.cycles(100);need(net.engines[0].frame==frame,"missing input did not stop simulation");need(!net.games[0].canDropWaiting105(),"countdown ignored");}
  net.until(()->net.games[0].canDropWaiting105(),"drop available");int slot=net.games[0].slotOf(1);net.games[0].dropWaiting105();
  need(!net.online[1],"provider did not disconnect chosen peer");if(!saveFirst)net.games[0].save(b->saved[0]=b);net.until(()->saved[0]!=null,"save during drop receipt");
  need(net.engines[0].removed[slot]==6,"lost peer treated as voluntary leave");need(net.engines[0].records==1&&net.engines[0].lastLeft==0,"countdown close not ordered before save");
  MatchSetup setup=net.games[0].savedSetup();need(setup.controllers[slot]==0,"saved roster includes dropped peer");net.run(100);net.compare();
  Net restored=new Net(2,saved[0],setup);restored.start();restored.run(64);need(restored.engines[0].records==1,"restore lost closed countdown");need(restored.engines[0].removed[slot]==6,"restore lost dropped result");
 }
 public static void main(String[] args)throws Exception{
  dropCase(0,false);dropCase(45,false);dropCase(0,true);
  for(long now:new long[]{0,1,120000,120001,0xfffffff0L})for(long last:new long[]{0,0xfff00000L,0xffff0000L})for(int left:new int[]{0,1,2,3,45})need(RoomMatch.dropPolicy105(now,last,left)==(now>((last+120000)&0xffffffffL)?45:Math.max(0,left-2)),"Pending unsigned policy differs");
  Net recover=new Net(3,null,null);recover.start();recover.hold[1]=true;recover.until(()->recover.games[0].dropSeconds105()>=0,"recovery window");recover.cycles(200);recover.recover(1);recover.run(80);
  need(recover.engines[0].records==1&&recover.engines[0].lastLeft>0&&recover.engines[0].lastLeft<45,"recovered timer receipt incorrect");for(int n:recover.engines[0].removed)need(n==0,"recovery dropped a healthy peer");
  Net paused=new Net(3,null,null);paused.start();paused.pause[1]=true;paused.cycles(300);need(paused.games[0].dropSeconds105()==-1&&!paused.games[0].canDropWaiting105(),"background suspension offered a drop");paused.pause[1]=false;paused.run(40);
  Net pending=new Net(3,null,null);pending.start();pending.hold[1]=true;pending.until(()->pending.games[0].dropSeconds105()>=0,"pending window");pending.cycles(100);int left=pending.games[0].dropSeconds105();pending.pause[2]=true;pending.cycles(20);pending.pause[2]=false;pending.until(()->pending.games[0].dropSeconds105()>=0,"pending reopen");need(pending.games[0].dropSeconds105()<=Math.max(0,left-2),"Pending close did not reduce reopened budget");pending.recover(1);pending.run(32);
  Net skew=new Net(3,null,null);skew.start();skew.freeze[2]=true;skew.until(()->skew.games[0].dropSeconds105()>=0,"skew window");skew.pause[0]=true;skew.cycles(50);need(!skew.games[2].closed,"Two-turn-lagging receiver rejected future close");skew.freeze[2]=false;skew.pause[0]=false;skew.run(48);
  Net departedLag=new Net(3,null,null);departedLag.start();departedLag.freeze[2]=true;departedLag.until(()->departedLag.games[0].dropSeconds105()>=0,"departure lag window");int departedSlot=departedLag.games[0].slotOf(1);departedLag.games[0].disconnected(1);departedLag.cycles(50);need(!departedLag.games[2].closed,"Lagging survivor rejected future departure");departedLag.freeze[2]=false;departedLag.run(64);need(departedLag.engines[0].removed[departedSlot]==6&&departedLag.engines[2].removed[departedSlot]==6,"Lagged departure did not apply equally");
  // Protocol and player/provider separation, with a healthy survivor remaining.
  Net forged=new Net(3,null,null);forged.start();int epoch=RoomProtocol.read(forged.queue.peek().data).epoch;
  forged.games[0].receive(1,RoomProtocol.pack(RoomProtocol.DROP_CLOCK,epoch,1,0,new byte[0]));forged.run(32);need(forged.engines[0].records==0,"guest forged a provider timer");
  System.out.println("PASS "+checks+" RoomMatch authored/default countdown, delayed input, host drop, reason6, survivors, recovery, ordered receipt, save/reload and pause assertions");
 }
}
