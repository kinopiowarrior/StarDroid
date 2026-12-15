package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Host identity follows the authoritative occupant0 through the real room wire. */
public final class EudHost98Test {
  static int checks;
  static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
  static final String HOST="主催者🔶HOST-長い名前abcdefghij";
  static final class Engine extends RoomMatchTest.Engine {
    byte[][] roster;int authoritativeHost=-1,identityCount,prepareCount;byte[] initialHost,simulationHost;
    public void sessionIdentity(byte[][] names,int hostSlot){
      check(names.length==8&&hostSlot>=0&&hostSlot<8,"invalid identity handoff");
      roster=names;authoritativeHost=hostSlot;initialHost=names[hostSlot].clone();identityCount++;
    }
    @Override public long[] prepare(byte[] map,MatchSetup settings,int local,boolean bw)throws Exception{
      check(identityCount==prepareCount+1,"identity must precede every preparation");prepareCount++;
      super.prepare(map,settings,local,bw);simulationHost=initialHost.clone();
      for(byte b:simulationHost)state=state*31+(b&255);return new long[]{12345,hash()};
    }
    @Override public byte[] snapshot()throws Exception{
      byte[] body=super.snapshot();ByteArrayOutputStream b=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(b);
      out.writeInt(body.length);out.write(body);out.writeInt(simulationHost.length);out.write(simulationHost);return b.toByteArray();
    }
    @Override public void restore(byte[] bytes)throws Exception{
      DataInputStream in=new DataInputStream(new ByteArrayInputStream(bytes));byte[] body=new byte[in.readInt()];in.readFully(body);super.restore(body);
      simulationHost=new byte[in.readInt()];in.readFully(simulationHost);
    }
  }
  static final class Network {
    final RoomMatchTest.Clock clock=new RoomMatchTest.Clock();final RoomMatch[] rooms;final Engine[] engines;
    final ArrayDeque<RoomMatchTest.Packet> wire=new ArrayDeque<>();final byte[] map=new byte[65536];
    final MatchSetup setup;
    Network(int count,String hostName,byte[] saved,MatchSetup previous)throws Exception{
      rooms=new RoomMatch[count];engines=new Engine[count];new Random(98).nextBytes(map);
      setup=previous==null?new MatchSetup(true):previous.copy();
      if(previous==null){setup.starts=8;Arrays.fill(setup.controllers,0);for(int i=0;i<count;i++)setup.controllers[i]=1;}
      for(int i=0;i<count;i++){final int id=i;Engine e=new Engine();engines[i]=e;HashMap<String,byte[]> cache=new HashMap<>();
        rooms[i]=new RoomMatch(i==0,i%3,i==0?hostName:"Guest-"+i+"-別名",e,new RoomMatch.Link(){
          public void send(int to,byte[] bytes){wire.add(new RoomMatchTest.Packet(id,to,bytes,0,0));}public void drop(int peer){}public void close(){}
        },new NearbyMatch.MapCache(){public byte[] read(String hash,int size){return cache.get(hash);}public void write(String hash,byte[] bytes){cache.put(hash,bytes);}},clock);
      }
      rooms[0].hostSettings(setup,saved);rooms[0].hostMap(map,"Host identity test",true);
      for(int i=1;i<count;i++){rooms[0].connected(i,"Guest-"+i);rooms[i].connected(0,hostName);}
      until(()->rooms[0].ready,1000,"lobby");
    }
    void tick(){clock.now+=16;int count=0;while(!wire.isEmpty()){RoomMatchTest.Packet p=wire.remove();rooms[p.to].receive(p.from,p.data);check(++count<10000,"packet loop");}
      for(RoomMatch room:rooms){room.pulse(false);room.tick(16);check(!room.closed,"room closed: "+room.status);}}
    void until(java.util.function.BooleanSupplier ready,int limit,String why){for(int i=0;i<limit&&!ready.getAsBoolean();i++)tick();check(ready.getAsBoolean(),why+" timed out");}
    void verify(int slot,byte[] name)throws Exception{for(int i=0;i<rooms.length;i++){
      check(rooms[i].hostSlot()==slot,"wire host slot differs by viewer");
      check(engines[i].authoritativeHost==slot,"engine received wrong host slot");
      check(Arrays.equals(engines[i].initialHost,name),"engine received viewer-local host name");
      check(engines[i].initialHost.length<=24,"encoded host name exceeds classic buffer");
      check(!new String(engines[i].initialHost,StandardCharsets.UTF_8).contains("\ufffd"),"UTF8 host name cut inside a character");
    }}
  }
  public static void main(String[] args)throws Exception{
    byte[] host=PlayerNames96.encode(new String[]{HOST,"","","","","","",""})[0];
    for(int count:new int[]{2,3,8}){
      Network net=new Network(count,HOST,null,null);net.verify(0,host);
      int destination=7;net.rooms[0].move(0,destination);net.until(()->net.rooms[0].ready&&net.engines[count-1].authoritativeHost==destination,1000,"moved host");net.verify(destination,host);
      net.rooms[0].start();net.until(()->net.rooms[count-1].playing,1000,"start");net.until(()->net.engines[count-1].frame>=40,1000,"play");
      final byte[][] saved={null};net.rooms[0].save(bytes->saved[0]=bytes);net.until(()->saved[0]!=null,1000,"save");
      check(RoomSnapshot.decode(saved[0]).hostSlot==destination,"snapshot lost authoritative host slot");
      Network resumed=new Network(count,"Different rehost name",saved[0],net.rooms[0].savedSetup());
      byte[] changed="Different rehost name".getBytes(StandardCharsets.UTF_8);resumed.verify(destination,changed);
      for(Engine e:resumed.engines)check(Arrays.equals(e.simulationHost,host),"restored engine did not retain recorded session identity");
      // The protocol already rejects missing or duplicated host IDs; the
      // handoff also rejects a locally malformed roster before native init.
      Arrays.fill(resumed.rooms[0].occupants,-1);boolean rejected=false;
      try{resumed.rooms[0].hostSlot();}catch(IOException expected){rejected=true;}check(rejected,"missing authoritative host accepted");
    }
    System.out.println("PASS EudHost98Test "+checks+" checks: real room handshake, 2/3/8 peers, host moves, Unicode, saved/rehosted session identity");
  }
}
