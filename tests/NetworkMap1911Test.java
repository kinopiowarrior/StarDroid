package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import org.json.*;

/** Real map bytes pass the same Java admission point used by the Android engine adapter. */
public final class NetworkMap1911Test {
  static int checks, maps, rooms;
  static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  interface Action { void run() throws Exception; }
  static void rejects(Action action,String why)throws Exception {
    boolean rejected=false;try{action.run();}catch(IOException expected){rejected=true;}
    check(rejected,why);
  }
  static byte[] bytes(File file)throws IOException{return Files.readAllBytes(file.toPath());}
  static void put32(byte[] bytes,int at,long value){for(int i=0;i<4;i++)bytes[at+i]=(byte)(value>>>(i*8));}

  static final class Engine extends RoomMatchTest.Engine {
    final File directory; final byte[] expected; File map; int prepares;
    Engine(File directory,byte[] expected){this.directory=directory;this.expected=expected;}
    @Override public long[] prepare(byte[] data,MatchSetup setup,int slot,boolean expansion)throws Exception {
      check(Arrays.equals(data,expected),"RoomMatch changed the received map bytes");
      map=NativeData.nearbyMap(data,directory);prepares++;
      check(Arrays.equals(bytes(map),expected),"Android map-cache admission changed map bytes");
      return super.prepare(data,setup,slot,expansion);
    }
  }
  static final class Packet {final int from,to;final byte[] data;Packet(int f,int t,byte[] d){from=f;to=t;data=d;}}
  static final class Pair {
    final RoomMatchTest.Clock clock=new RoomMatchTest.Clock();
    final ArrayDeque<Packet> queue=new ArrayDeque<>();
    final RoomMatch[] match=new RoomMatch[2]; final Engine[] engines=new Engine[2];
    final NearbyMapCache[] caches=new NearbyMapCache[2]; final byte[] original;
    Pair(File root,byte[] data,boolean preCached)throws Exception {
      original=data;
      for(int i=0;i<2;i++) {
        final int id=i;File directory=new File(root,"device-"+i);directory.mkdirs();
        engines[i]=new Engine(directory,data);caches[i]=new NearbyMapCache(new File(directory,"received"));
        if(preCached&&i==1)caches[i].write(NearbyProtocol.digest(data),data);
        match[i]=new RoomMatch(i==0,1,"Peer "+i,engines[i],new RoomMatch.Link(){
          public void send(int to,byte[] packet){queue.add(new Packet(id,to,packet));}
          public void drop(int peer){} public void close(){}
        },caches[i],clock);
      }
      MatchSetup setup=new MatchSetup(true);
      int[] owners=new int[8],races=new int[8],forces=new int[8];
      owners[0]=owners[1]=6;races[0]=races[1]=1;
      setup.setMapSettings(owners,races,forces,true,0);
      match[0].hostSettings(setup,null);
      match[0].hostMap(data,"Protected map transfer",true);
      check(engines[0].prepares==1,"Host must admit the map before any peer connects");
      match[0].connected(1,"Peer 1");match[1].connected(0,"Peer 0");
    }
    void step(){
      clock.now+=16;int pending=queue.size();
      for(int i=0;i<pending;i++){Packet p=queue.remove();match[p.to].receive(p.from,p.data);}
      for(RoomMatch game:match){game.pulse(false);game.tick(16);check(!game.closed,"Room stopped: "+game.status);}
    }
    void until(java.util.function.BooleanSupplier condition,int count,String why){
      for(int i=0;i<count&&!condition.getAsBoolean();i++)step();
      check(condition.getAsBoolean(),why);
    }
    void run()throws Exception {
      until(()->match[0].ready&&match[1].ready,10000,"Both map receivers should become ready");
      check(engines[1].prepares>0,"Guest did not pass map admission");
      check(Arrays.equals(original,bytes(engines[0].map))&&Arrays.equals(original,bytes(engines[1].map)),"Host/guest map differs");
      check(Arrays.equals(original,caches[1].read(NearbyProtocol.digest(original),original.length)),"Verified map cache differs");
      match[0].start();until(()->match[0].playing&&match[1].playing,1000,"Countdown did not complete");
      until(()->engines[0].frame>=80&&engines[1].frame>=80,2000,"Ordered fake-engine turns did not advance");
      for(Integer frame:engines[0].trace.keySet())if(engines[1].trace.containsKey(frame))
        check(engines[0].trace.get(frame).equals(engines[1].trace.get(frame)),"Map transfer affected retained turn identity");
      match[0].leave();match[1].leave();rooms++;
    }
  }

  static void map(File input,File output)throws Exception {
    byte[] original=bytes(input);check(original.length<NearbyProtocol.MAX_MAP,"Map exceeds existing wire limit");
    output.mkdirs();File transferred=NativeData.nearbyMap(original,output);
    check(Arrays.equals(original,bytes(transferred)),"Raw map changed on admission");
    byte[] wire=NearbyMapCodec.encode(original);
    check(Arrays.equals(original,NearbyMapCodec.decode(wire,original.length,wire!=original)),"Map codec lost bytes");
    rejects(()->NearbyMapCodec.decode(wire,original.length-1,wire!=original),"Wrong expanded map length accepted");
    NearbyMapCache cache=new NearbyMapCache(new File(output,"map-cache"));String hash=NearbyProtocol.digest(original);
    cache.write(hash,original);check(Arrays.equals(original,cache.read(hash,original.length)),"Cache altered map");
    byte[] wrong=original.clone();wrong[wrong.length-1]^=1;
    rejects(()->cache.write(hash,wrong),"Cache accepted wrong digest");
    check(Arrays.equals(original,cache.read(hash,original.length)),"Failed cache write destroyed valid map");

    // A table outside the physical file remains invalid, even for a protected MPQ.
    byte[] corrupt=original.clone();int base=0;
    while(base+32<=corrupt.length&&NativeData.u32(corrupt,base)!=0x1a51504dL)base+=512;
    check(base+32<=corrupt.length,"Expected MPQ header");put32(corrupt,base+16,0xfffffff0L);
    rejects(()->NativeData.nearbyMap(corrupt,output),"Physical out-of-file hash table accepted");
    check(Arrays.equals(original,bytes(transferred)),"Rejected map replaced the active map");
    check(!new File(output,"nearby-map.pending").exists(),"Rejected map left partial staging file");

    NativeSaves store=new NativeSaves(new File(output,"player"));byte[] state=CacheSaves80Test.snapshot();
    JSONObject info=new JSONObject().put("missionCode",0).put("race",1).put("frame",10).put("name",input.getName());
    store.write(0,info,state,transferred);
    check(store.info(0).getInt("format")==1,"Bounded maps changed save container version");
    try(NativeSaves.Loaded loaded=store.read(0,output)) {
      check(Arrays.equals(state,loaded.state),"Save state changed");
      check(Arrays.equals(original,bytes(loaded.map)),"Saved protected map bytes changed");
    }
    check(output.listFiles((dir,name)->name.startsWith("saved-map-")).length==0,"Save reader leaked temporary map");
    new Pair(new File(output,"uncached"),original,false).run();
    new Pair(new File(output,"cached"),original,true).run();maps++;
  }
  public static void main(String[] args)throws Exception {
    File output=new File(args[0]);output.mkdirs();
    for(int i=1;i<args.length;i++)map(new File(args[i]),new File(output,"map-"+i));
    check(maps>0,"No supplied maps tested");
    check(RoomProtocol.BUILD==174&&NearbyProtocol.BUILD==174,"Protocol changed");
    check(NearbyProtocol.MAX_MAP==32*1024*1024,"Wire limit changed");
    System.out.println("RESULT "+new JSONObject().put("passed",true).put("checks",checks).put("maps",maps).put("rooms",rooms));
  }
}
