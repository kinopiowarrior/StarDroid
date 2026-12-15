package org.openbw.androidtest;
import java.io.*;import java.util.*;
/** Real RoomMatch transport/barriers with a small deterministic paused engine.
 * Native allowance/command semantics are separately checked by native_eud_pause104. */
public final class RoomPause104Test {
 static int checks;
 static void need(boolean b,String why){++checks;if(!b)throw new AssertionError(why);}
 static final class Engine implements RoomMatch.Engine {
  int frame,slot,collected,applied;boolean paused;int[] budget=new int[8];boolean[] humans=new boolean[8];
  ByteArrayOutputStream pending=new ByteArrayOutputStream();String stopped="";
  public long[] prepare(byte[] map,MatchSetup settings,int local,boolean bw){frame=0;slot=local;paused=false;Arrays.fill(budget,3);for(int i=0;i<8;i++)humans[i]=settings.controllers[i]==1;return new long[]{12345,hash()};}
  void command(int op){pending.write(1);pending.write(0);pending.write(op);}
  public byte[] collect(){++collected;byte[] b=pending.toByteArray();pending.reset();return b;}
  public long hash(){long h=frame*31+(paused?1:0);for(int i=0;i<8;i++)h=h*31+budget[i]+(humans[i]?256:0);return h;}
  public void apply(byte[][] all){++applied;for(int p=0;p<8;p++)for(int at=0;at<all[p].length;){int n=(all[p][at]&255)|((all[p][at+1]&255)<<8),op=all[p][at+2]&255;at+=2+n;
   if(op==16&&!paused&&humans[p]&&budget[p]>0){paused=true;--budget[p];}else if(op==17)paused=false;else if(op==87)humans[p]=false;
  }}
  public void step(){if(!paused)frame++;}public boolean gamePaused(){return paused;}
  public byte[] snapshot()throws Exception{ByteArrayOutputStream b=new ByteArrayOutputStream();DataOutputStream d=new DataOutputStream(b);d.writeInt(frame);d.writeBoolean(paused);for(int i=0;i<8;i++){d.writeInt(budget[i]);d.writeBoolean(humans[i]);}return b.toByteArray();}
  public void restore(byte[] b)throws Exception{DataInputStream d=new DataInputStream(new ByteArrayInputStream(b));frame=d.readInt();paused=d.readBoolean();for(int i=0;i<8;i++){budget[i]=d.readInt();humans[i]=d.readBoolean();}}
  public void started(){}public void stopped(String why,boolean surrendered){stopped=why;}public void countdown(int n){}public void reloading(){}
 }
 static final class Net {
  RoomMatchTest.Clock clock=new RoomMatchTest.Clock();Random random=new Random(104);RoomMatch[] games;Engine[] engines;EudPause104[] menus;boolean[] open,background,online;
  PriorityQueue<RoomMatchTest.Packet> queue=new PriorityQueue<>((a,b)->a.due==b.due?Long.compare(a.order,b.order):Long.compare(a.due,b.due));Map<String,Long> routes=new HashMap<>();long order;byte[] map=new byte[4096];MatchSetup setup;
  Net(int n,byte[] snapshot,MatchSetup prior)throws Exception{
   games=new RoomMatch[n];engines=new Engine[n];menus=new EudPause104[n];open=new boolean[n];background=new boolean[n];online=new boolean[n];Arrays.fill(online,true);random.nextBytes(map);
   setup=prior==null?new MatchSetup(true):prior.copy();if(prior==null){setup.starts=8;Arrays.fill(setup.controllers,0);for(int i=0;i<n;i++)setup.controllers[i]=1;}
   for(int i=0;i<n;i++){final int id=i;engines[i]=new Engine();menus[i]=new EudPause104();Map<String,byte[]> cache=new HashMap<>();
    games[i]=new RoomMatch(i==0,1,"Peer "+i,engines[i],new RoomMatch.Link(){public void send(int to,byte[] b){String key=id+":"+to;long due=Math.max(clock.now+4+random.nextInt(76),routes.getOrDefault(key,0L)+1);routes.put(key,due);queue.add(new RoomMatchTest.Packet(id,to,b,due,order++));}public void drop(int p){}public void close(){}},new NearbyMatch.MapCache(){public byte[] read(String d,int n){return cache.get(d);}public void write(String d,byte[] b){cache.put(d,b);}},clock);
   }
   games[0].hostSettings(setup,snapshot);games[0].hostMap(map,"Pause fixture",true);
  }
  void step(){clock.now+=16;while(!queue.isEmpty()&&queue.peek().due<=clock.now){RoomMatchTest.Packet p=queue.remove();if(online[p.from]&&online[p.to])games[p.to].receive(p.from,p.data);}
   for(int i=0;i<games.length;i++)if(online[i]){int op=menus[i].update(games[i].playing,open[i]);if(op!=0)engines[i].command(op);games[i].pulse(background[i]);games[i].tick(16);need(!games[i].closed,"room stopped: "+engines[i].stopped);}
  }
  void until(java.util.function.BooleanSupplier okay,String why){for(int i=0;i<6000&&!okay.getAsBoolean();i++)step();need(okay.getAsBoolean(),why+" timed out");}
  void cycles(int n){for(int i=0;i<n;i++)step();}
  void start(){for(int i=1;i<games.length;i++){games[0].connected(i,"Peer "+i);games[i].connected(0,"Peer 0");}until(()->games[0].ready,"ready");games[0].start();until(()->{for(RoomMatch g:games)if(!g.playing)return false;return true;},"start");}
  boolean allPaused(boolean paused){for(int i=0;i<games.length;i++)if(online[i]&&engines[i].paused!=paused)return false;return true;}
  void runFrames(int n){final int target=engines[0].frame+n;until(()->{for(int i=0;i<engines.length;i++)if(online[i]&&engines[i].frame<target)return false;return true;},"running simulation");}
  void sameBudgets(){for(int i=1;i<engines.length;i++)if(online[i])need(Arrays.equals(engines[0].budget,engines[i].budget),"quota differs across peers");}
 }
 public static void main(String[] args)throws Exception {
  Net net=new Net(3,null,null);net.start();net.runFrames(12);
  net.open[1]=true;net.until(()->net.allPaused(true),"menu pause delivered");net.sameBudgets();need(net.engines[0].budget[net.engines[1].slot]==2,"one ordered pause allowance "+Arrays.toString(net.engines[0].budget)+" slot="+net.engines[1].slot);
  int frame=net.engines[0].frame,turns=net.engines[0].applied;net.cycles(160);need(net.engines[0].frame==frame,"shared pause did not freeze world");need(net.engines[0].applied>turns+3,"paused transport stopped collecting resume");
  // The other peer resumes; the already open menu must not requeue Pause.
  net.engines[2].command(17);net.until(()->net.allPaused(false),"remote resume delivered");net.runFrames(24);need(net.engines[0].budget[net.engines[1].slot]==2,"open menu re-paused after remote resume");
  net.open[1]=false;net.cycles(80);need(net.allPaused(false),"closing menu changed resumed game");
  // Consume the final two allowances through the actual menu -> collect -> ordered path.
  for(int i=0;i<2;i++){net.open[1]=true;net.until(()->net.allPaused(true),"next pause delivered");net.open[1]=false;net.until(()->net.allPaused(false),"menu close resume delivered");}
  need(net.engines[0].budget[net.engines[1].slot]==0,"three menu transitions did not exhaust allowance");net.open[1]=true;net.runFrames(32);need(net.allPaused(false),"exhausted allowance froze transport");net.open[1]=false;net.cycles(60);
  int[] budget=net.engines[0].budget.clone();net.background[1]=true;net.cycles(60);frame=net.engines[0].frame;net.cycles(80);need(net.engines[0].frame==frame,"background transport hold missing");need(Arrays.equals(budget,net.engines[0].budget),"background spent pause allowance");net.background[1]=false;net.runFrames(16);
  net.open[2]=true;net.until(()->net.allPaused(true),"pause for checkpoint");final byte[][] saved={null};net.games[0].save(b->saved[0]=b);net.until(()->saved[0]!=null,"save barrier while shared paused");MatchSetup settings=net.games[0].savedSetup();
  Net fresh=new Net(3,saved[0],settings);fresh.start();fresh.until(()->fresh.allPaused(true),"fresh paused restore");frame=fresh.engines[0].frame;fresh.cycles(100);need(fresh.engines[0].frame==frame,"fresh restore lost pause");
  // The pausing peer leaves. Exhausted survivor can still resume by open/close.
  fresh.games[0].disconnected(2);fresh.online[2]=false;fresh.cycles(100);need(fresh.engines[0].budget[fresh.engines[1].slot]==0,"fresh restore reset allowance");fresh.open[1]=true;fresh.cycles(50);fresh.open[1]=false;fresh.until(()->fresh.allPaused(false),"exhausted survivor resume after departure");fresh.runFrames(32);fresh.sameBudgets();
  System.out.println("PASS "+checks+" RoomMatch pause delivery, shared freeze/continued transport, quota denial, remote resume, background separation, paused snapshot/fresh reload, departed-owner resume assertions");
 }
}
