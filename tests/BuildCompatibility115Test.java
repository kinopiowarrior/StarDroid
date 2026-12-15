package org.openbw.androidtest;
import java.nio.charset.StandardCharsets;

final class BuildCompatibility115Test {
 static int checks;
 static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
 static final class Engine implements NearbyMatch.Engine,RoomMatch.Engine {
  int prepared,started,steps;String stopped="";
  public long[] prepare(byte[] m,int a,int b,int s,boolean x){prepared++;return new long[]{1,2};}
  public long[] prepare(byte[] m,MatchSetup s,int p,boolean x){prepared++;return new long[]{1,2};}
  public byte[] collect(){return new byte[0];}public long hash(){return 2;}
  public void apply(byte[] a,byte[] b){}public void apply(byte[][] a){}public void step(){steps++;}
  public void started(){started++;}public void stopped(String why,boolean surrender){stopped=why;}
  public byte[] snapshot(){return new byte[32];}public void restore(byte[] b){}public void countdown(int seconds){}public void reloading(){}
 }
 public static void main(String[] args)throws Exception {
  check(NearbyProtocol.BUILD==115&&RoomProtocol.BUILD==83,"Candidate network versions incorrect");
  for(boolean host:new boolean[]{false,true})for(boolean old:new boolean[]{false,true}) {
   Engine engine=new Engine();NearbyMatch match=new NearbyMatch(host,1,"Player",engine,new NearbyMatch.Link(){public void send(byte[] b){}public void close(){}});
   if(host)match.hostMap(new byte[32],"Test",true);match.connected();
   String hello="{\"build\":"+(old?113:115)+",\"race\":1,\"name\":\"Peer\"}";
   match.receive(NearbyProtocol.pack(NearbyProtocol.HELLO,0,0,hello.getBytes(StandardCharsets.UTF_8)));
   check(match.closed==old,"Nearby old/new handshake outcome");
   if(old){check(engine.stopped.contains("same StarDroid version"),"Nearby mismatch explanation");check(engine.prepared==0&&engine.steps==0&&engine.started==0,"Nearby old build reached simulation");}
   else check(engine.stopped.isEmpty()&&!match.playing,"Nearby current handshake did not stay in lobby");
   engine=new Engine();RoomMatch room=new RoomMatch(host,1,"Player",engine,new RoomMatch.Link(){public void send(int p,byte[] b){}public void drop(int p){}public void close(){}},null,()->0);
   if(host){room.hostSettings(new MatchSetup(true),null);room.hostMap(new byte[32],"Test",true);}int peer=host?1:0;room.connected(peer,"Peer");int roomPrepared=engine.prepared;
   hello="{\"build\":"+(old?82:83)+",\"name\":\"Peer\"}";
   room.receive(peer,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello.getBytes(StandardCharsets.UTF_8)));
   check(room.closed==old,"Room old/new handshake outcome");
   if(old){check(engine.stopped.contains("same StarDroid version"),"Room mismatch explanation");check(engine.prepared==roomPrepared&&engine.steps==0&&engine.started==0,"Room old build reached simulation");}
   else check(engine.stopped.isEmpty()&&!room.playing,"Room current handshake did not stay in lobby");
  }
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"oldAppBuild\":114,\"nearbyBuild\":115,\"roomBuild\":83}");
 }
}
