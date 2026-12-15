package org.openbw.androidtest;

import java.io.*;
import java.util.*;
import org.json.*;

/** Actual room configuration/authority and pacing; native ABI math is tested separately. */
public final class EudTiming99Test {
  static int checks;
  static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
  interface Checked {void run()throws Exception;}
  static void rejected(Checked action,String why)throws Exception {
    try{action.run();throw new AssertionError(why);}catch(IOException|JSONException expected){checks++;}
  }
  static MatchSetup setup(int count,int profile)throws Exception {
    MatchSetup s=new MatchSetup(true);int[] owners=new int[8],races=new int[8],forces=new int[8];
    Arrays.fill(owners,6);Arrays.fill(races,1);
    s.setMapSettings(owners,races,forces,true,-1);
    for(int i=count;i<8;i++)s.controllers[i]=0;
    s.eudTiming99=profile;return s;
  }
  static final class Engine extends RoomMatchTest.Engine {
    int preparedProfile=-1,simulationProfile=-1,preparations;
    @Override public long[] prepare(byte[] map,MatchSetup settings,int local,boolean bw)throws Exception {
      super.prepare(map,settings,local,bw);preparedProfile=simulationProfile=settings.nativeEudTiming();preparations++;
      state=state*31+preparedProfile;return new long[]{12345,hash()};
    }
    @Override public byte[] snapshot()throws Exception {
      byte[] body=super.snapshot();ByteArrayOutputStream bytes=new ByteArrayOutputStream();
      DataOutputStream out=new DataOutputStream(bytes);out.write(body);out.writeInt(simulationProfile);return bytes.toByteArray();
    }
    @Override public void restore(byte[] bytes)throws Exception {
      check(bytes.length==44,"unexpected timing mock save size");
      super.restore(Arrays.copyOf(bytes,40));simulationProfile=new DataInputStream(new ByteArrayInputStream(bytes,40,4)).readInt();
    }
  }
  static final class Network {
    final RoomMatchTest.Clock clock=new RoomMatchTest.Clock();final RoomMatch[] rooms;final Engine[] engines;
    final ArrayDeque<RoomMatchTest.Packet> wire=new ArrayDeque<>();final byte[] map=new byte[65536];byte[] lastConfig;
    Network(int count,MatchSetup settings,byte[] saved)throws Exception {
      rooms=new RoomMatch[count];engines=new Engine[count];new Random(99).nextBytes(map);
      for(int i=0;i<count;i++){final int id=i;Engine engine=new Engine();engines[i]=engine;
        rooms[i]=new RoomMatch(i==0,i%3,"Timing player "+i,engine,new RoomMatch.Link(){
          public void send(int to,byte[] bytes){
            try{if(RoomProtocol.read(bytes).type==RoomProtocol.CONFIG)lastConfig=bytes.clone();}
            catch(IOException malformed){throw new AssertionError(malformed);}
            wire.add(new RoomMatchTest.Packet(id,to,bytes,0,0));
          }
          public void drop(int peer){}public void close(){}
        },null,clock);
      }
      rooms[0].hostSettings(settings,saved);rooms[0].hostMap(map,"Timing selection",true);
      for(int i=1;i<count;i++){rooms[0].connected(i,"Guest");rooms[i].connected(0,"Host");}
      until(()->rooms[0].ready,1000,"lobby");
    }
    void tick(){clock.now+=16;int count=0;while(!wire.isEmpty()){
      RoomMatchTest.Packet packet=wire.remove();rooms[packet.to].receive(packet.from,packet.data);check(++count<10000,"packet loop");
    }for(RoomMatch room:rooms){room.pulse(false);room.tick(16);check(!room.closed,"room closed: "+room.status);}}
    void until(java.util.function.BooleanSupplier condition,int limit,String why){
      for(int i=0;i<limit&&!condition.getAsBoolean();i++)tick();check(condition.getAsBoolean(),why+" timed out");
    }
    void verify(int profile){for(int i=0;i<rooms.length;i++){
      check(rooms[i].setup.eudTiming99==profile,"profile differed across room");
      check(engines[i].preparedProfile==profile,"engine missed profile before preparation");
      check(engines[i].simulationProfile==profile,"simulation profile differs");
    }}
    void frames(int amount){int target=engines[0].frame+amount;
      until(()->{for(Engine engine:engines)if(engine.frame<target)return false;return true;},10000,"gameplay");
      for(int frame:engines[0].trace.keySet())for(int i=1;i<engines.length;i++)if(engines[i].trace.containsKey(frame))
        check(engines[0].trace.get(frame).equals(engines[i].trace.get(frame)),"frame hash differs across timing peers");
    }
  }
  static void metadata()throws Exception {
    MatchSetup melee=new MatchSetup(false);check(melee.eudTiming99==1&&melee.nativeEudTiming()==0,"new default/native melee profile");
    check(!melee.json().has("eudTiming"),"melee exposed an EUD setting");
    rejected(()->MatchSetup.read(melee.json().put("eudTiming",2),false),"nonUMS timing accepted");
    for(int profile=0;profile<=2;profile++){
      MatchSetup original=setup(2,profile),copy=original.copy(),decoded=MatchSetup.read(original.json(),true);
      check(copy.eudTiming99==profile&&decoded.eudTiming99==profile,"profile lost in copy or serialization");
      check(copy.nativeEudTiming()==profile,"wrong native profile");
    }
    JSONObject old=setup(2,1).json();old.remove("eudTiming");
    check(MatchSetup.read(old,true).eudTiming99==0,"old save timing silently changed");
    for(Object bad:new Object[]{-1,3,Integer.MAX_VALUE,4294967297L,1.5,"1",true,JSONObject.NULL}){
      JSONObject invalid=setup(2,1).json().put("eudTiming",bad);
      rejected(()->MatchSetup.read(invalid,true),"malformed profile accepted: "+bad);
    }
    rejected(()->new Network(2,setup(2,0),null),"new lobby accepted legacy timing");
    MatchSetup solo=setup(2,2);solo.selectSoloSlot(1);
    check(MatchSetup.read(solo.json(),false).eudTiming99==2,"solo setting lost");
    check(solo.eudTimingLabel().equals("EUD: Modern"),"modern label");
  }
  static void room()throws Exception {
    for(int profile:new int[]{1,2}){
      Network net=new Network(3,setup(3,profile),null);net.verify(profile);
      int next=profile==1?2:1,preparations=net.engines[0].preparations;
      net.rooms[1].changeEudTiming(next);for(int i=0;i<4;i++)net.tick();
      net.verify(profile);check(net.engines[0].preparations==preparations,"guest changed shared timing");
      net.rooms[0].changeEudTiming(next);net.until(()->net.rooms[0].ready&&net.engines[2].preparedProfile==next,1000,"timing change");net.verify(next);
      check(net.engines[0].preparations==preparations+1,"host setting did not rebuild initial world once");
      for(int bad:new int[]{-1,0,3})rejected(()->net.rooms[0].changeEudTiming(bad),"invalid host selection accepted");
      net.rooms[0].move(0,7);net.until(()->net.rooms[0].ready&&net.rooms[2].slotOf(0)==7,1000,"host move");net.verify(next);
      for(Engine e:net.engines)e.pacing=i->e.frame<40?21:e.frame<80?84:0;
      net.rooms[0].start();check(net.rooms[0].countdown>0,"countdown did not start");
      net.rooms[0].changeEudTiming(profile);net.verify(next);
      net.until(()->net.rooms[2].playing,1000,"start");net.frames(24);
      check(net.rooms[0].frameMs()==21,"selected ABI disconnected faster authored pacing");
      net.rooms[0].changeEudTiming(profile);net.verify(next);
      net.until(()->net.engines[0].frame>=44,1000,"slower timing");
      check(net.rooms[0].frameMs()==84,"selected ABI disconnected slower authored pacing");
      final byte[][] saved={null};net.rooms[0].save(bytes->saved[0]=bytes);net.until(()->saved[0]!=null,1000,"save");
      MatchSetup stored=net.rooms[0].savedSetup();check(stored.eudTiming99==next,"save metadata lost timing");
      Network resumed=new Network(3,stored,saved[0]);resumed.verify(next);
      preparations=resumed.engines[0].preparations;resumed.rooms[0].changeEudTiming(profile);resumed.verify(next);
      check(resumed.engines[0].preparations==preparations,"saved game allowed timing change");
      resumed.rooms[0].start();resumed.until(()->resumed.rooms[2].playing,1000,"resume");resumed.frames(40);
    }
    MatchSetup legacy=setup(2,0);Engine old=new Engine();old.simulationProfile=0;old.state=123;
    byte[][] commands=new byte[8][];Arrays.fill(commands,RoomProtocol.EMPTY);
    Network resumed=new Network(2,legacy,new RoomSnapshot(old.snapshot(),commands,0).encode());resumed.verify(0);
    resumed.rooms[0].changeEudTiming(2);resumed.verify(0);
    check(resumed.rooms[0].setup.eudTimingLabel().equals("EUD: Legacy StarDroid"),"legacy resume mislabeled");
    MatchSetup melee=new MatchSetup(true);Network ordinary=new Network(2,melee,null);
    int prepared=ordinary.engines[0].preparations;ordinary.rooms[0].changeEudTiming(2);
    check(ordinary.engines[0].preparedProfile==0&&ordinary.engines[0].preparations==prepared,"melee changed EUD ABI");
    // A new-game CONFIG cannot masquerade as an old save by omitting the ABI.
    for(boolean omitted:new boolean[]{true,false}){
      Network malformed=new Network(2,setup(2,1),null);
      RoomProtocol.Message message=RoomProtocol.read(malformed.lastConfig);
      JSONObject payload=new JSONObject(new String(message.data,"UTF-8"));
      if(omitted)payload.getJSONObject("setup").remove("eudTiming");else payload.getJSONObject("setup").put("eudTiming",0);
      malformed.rooms[1].receive(0,RoomProtocol.pack(RoomProtocol.CONFIG,message.epoch+1,message.number,message.hash,payload.toString().getBytes("UTF-8")));
      check(malformed.rooms[1].closed&&malformed.rooms[1].status.contains("EUD timing"),"new guest CONFIG accepted legacy timing");
    }
  }
  public static void main(String[] args)throws Exception{
    metadata();room();
    System.out.println("PASS EudTiming99Test "+checks+" checks: explicit UMS profiles, real room config, authority, host moves, paced frames, save/resume and legacy metadata");
  }
}
