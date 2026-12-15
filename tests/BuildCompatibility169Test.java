package org.openbw.androidtest;
import java.nio.charset.StandardCharsets;
final class BuildCompatibility169Test {
 static int checks,handshakes;
 static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
 static final class Engine implements NearbyMatch.Engine,RoomMatch.Engine {
  int prepared,started,steps;String stopped="";
  public org.json.JSONObject coreData139(){return null;}
  public long[] prepare(byte[] m,int a,int b,int s,boolean x){prepared++;return new long[]{1,2};}
  public long[] prepare(byte[] m,MatchSetup s,int p,boolean x){prepared++;return new long[]{1,2};}
  public byte[] collect(){return new byte[0];}public long hash(){return 2;}
  public void apply(byte[] a,byte[] b){}public void apply(byte[][] a){}public void step(){steps++;}
  public void started(){started++;}public void stopped(String why,boolean surrender){stopped=why;}
  public byte[] snapshot(){return new byte[32];}public void restore(byte[] b){}public void countdown(int seconds){}public void reloading(){}
 }
 public static void main(String[] args)throws Exception {
  check(args.length==2,"Expected explicit Nearby and Room versions");
  int nearby=Integer.parseInt(args[0]),roomBuild=Integer.parseInt(args[1]);
  check(NearbyProtocol.BUILD==nearby&&RoomProtocol.BUILD==roomBuild,"Candidate network versions incorrect");
  int[] nearbyPeers={nearby,168,167,166,165,164,163,162,161,160,159,158,151,137},roomPeers={roomBuild,168,167,166,165,164,163,162,161,160,159,158,151,87};
  for(boolean host:new boolean[]{false,true})for(int version=0;version<nearbyPeers.length;version++) {
   boolean reject=nearbyPeers[version]!=nearby;
   Engine engine=new Engine();NearbyMatch match=new NearbyMatch(host,1,"Player",engine,new NearbyMatch.Link(){public void send(byte[] b){}public void close(){}});
   if(host)match.hostMap(new byte[32],"Test",true);match.connected();
   String hello="{\"build\":"+nearbyPeers[version]+",\"race\":1,\"name\":\"Peer\"}";
   match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello.getBytes(StandardCharsets.UTF_8)));
   handshakes++;
   check(match.closed==reject,"Nearby historical/current handshake outcome");
   if(reject){check(engine.stopped.contains("same StarDroid version"),"Nearby mismatch explanation");check(engine.prepared==0&&engine.steps==0&&engine.started==0,"Nearby incompatible build reached simulation");}
   else check(engine.stopped.isEmpty()&&!match.playing,"Nearby accepted handshake did not stay in lobby");
   reject=roomPeers[version]!=roomBuild;
   engine=new Engine();RoomMatch room=new RoomMatch(host,1,"Player",engine,new RoomMatch.Link(){public void send(int p,byte[] b){}public void drop(int p){}public void close(){}},null,()->0);
   if(host){room.hostSettings(new MatchSetup(true),null);room.hostMap(new byte[32],"Test",true);}int peer=host?1:0;room.connected(peer,"Peer");int roomPrepared=engine.prepared;
   hello="{\"build\":"+roomPeers[version]+",\"name\":\"Peer\"}";
   room.receive(peer,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello.getBytes(StandardCharsets.UTF_8)));
   handshakes++;
   check(room.closed==reject,"Room historical/current handshake outcome");
   if(reject){check(engine.stopped.contains("same StarDroid version"),"Room mismatch explanation");check(engine.prepared==roomPrepared&&engine.steps==0&&engine.started==0,"Room incompatible build reached simulation");}
   else check(engine.stopped.isEmpty()&&!room.playing,"Room accepted handshake did not stay in lobby");
  }
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"previousAppBuild\":168,\"handshakes\":"+handshakes+",\"nearbyBuild\":"+nearby+",\"roomBuild\":"+roomBuild+"}");
 }
}
