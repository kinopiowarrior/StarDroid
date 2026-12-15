package org.openbw.androidtest;

import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.io.IOException;

public final class ScrLanPeer200Test {
  static final long JOINER=0x9db4f0af0af2e7d6L,HOST=0x5b760efe3a6f074bL;
  static final int[] SELECT={11525,11526,11527,11524,11531,11530,11528};
  static byte[] hex(String text){byte[] out=new byte[text.length()/2];for(int i=0;i<out.length;i++)out[i]=(byte)Integer.parseInt(text.substring(2*i,2*i+2),16);return out;}
  static void check(boolean value,String message){if(!value)throw new AssertionError(message);}
  static void eq(byte[] a,byte[] b,String message){check(Arrays.equals(a,b),message);}
  public static void main(String[] args) throws Exception {
    List<String> refs=Files.readAllLines(Paths.get(args[2]),StandardCharsets.UTF_8);
    Map<String,byte[]> vectors=new HashMap<>();
    for(String line:refs){String[] pair=line.split(" ");vectors.put(pair[0],hex(pair[1]));}
    byte[] outer=vectors.get("PROBE");ScrLanPeer200.Proxy probe=ScrLanPeer200.Proxy.parse(outer);
    ScrLanPeer200.Join joiner=new ScrLanPeer200.Join("A");
    ScrLanPeer200.Packet request=joiner.request();
    check(probe.matchesKnownSenderTag(JOINER),"Join probe sender tag");
    eq(request.encode(),probe.packet().encode(),"Encoded join probe");
    eq(ScrLanPeer200.Proxy.data(request,JOINER,probe.timestamp(),probe.address()),outer,"Exact outer join probe");
    eq(probe.answerDirectProbe(),vectors.get("ANSWER"),"Exact return probe");
    for(String name:new String[]{"H0","H1","J0","J1"}){
      long key=name.startsWith("H")?HOST:JOINER;
      byte[] original=vectors.get(name);ScrLanPeer200.Proxy data=ScrLanPeer200.Proxy.parse(original);
      check(data.matchesKnownSenderTag(key),"Reference sender tag "+name);
      eq(ScrLanPeer200.Proxy.data(data.packet(),key,data.timestamp(),data.address()),original,"Ordinary outer "+name);
    }
    int all=0,totalSync=0;
    for(int f=0;f<2;f++){
      Map<String,ScrLanPeer200.Packet> packets=new HashMap<>();
      ScrLanPeer200.RoomSetup room=new ScrLanPeer200.RoomSetup();
      ScrLanPeer200.Turns turns=new ScrLanPeer200.Turns(322);int count=0,ready=0,syncs=0;
      for(String line:Files.readAllLines(Paths.get(args[f]),StandardCharsets.US_ASCII)){
        String[] fields=line.split(" ");String side=fields[1];byte[] bytes=hex(fields[2]);
        ScrLanPeer200.Packet p=ScrLanPeer200.Packet.parse(bytes);eq(p.encode(),bytes,"Provider packet");count++;
        if(p.flags!=0)continue;
        String id=side+":"+p.channel+":"+p.seq;
        if(packets.containsKey(id))continue;
        packets.put(id,p);
        if(p.channel==1)room.message(side.equals("H"),p.payload);
        if(p.channel==2 && side.equals("H"))room.hostTurn(p.seq,p.payload);
        if(p.channel==2 && p.seq>=322){
          byte[] expectedSync=vectors.get("S"+side+p.seq);check(expectedSync!=null,"Missing Windows Sync");
          eq(ScrLanPeer200.gameTurn(expectedSync,p.seq==341 && side.equals("H")?SELECT:new int[0]),p.payload,"Canonical turn");
          ready+=turns.receive(side.equals("H")?0:1,p.seq,p.payload).size();syncs++;
        }
      }
      check(room.width==128 && room.height==128 && room.seed==0x6abcbee2L && room.seedTurn==319
          && room.assigned==1 && room.mapConfirmed && room.mapName.equals("(2)Bottleneck.scm")
          && room.mapBytes==68376 && room.mapChecksum==0x587ed177L && Arrays.equals(room.slots[0],new int[]{0,2,0,1})
          && Arrays.equals(room.slots[1],new int[]{1,2,1,2}),"Retail lobby initialization differs");
      ScrLanPeer200.Join peer=new ScrLanPeer200.Join("A");
      eq(peer.request().encode(),packets.get("J:0:0").encode(),"Join request");
      eq(ScrLanPeer200.Join.accept(packets.get("J:0:0")).encode(),packets.get("H:0:1").encode(),"Host acceptance");
      ScrLanPeer200.Packet[] confirmation=peer.confirm(packets.get("H:0:1"));
      eq(confirmation[0].encode(),packets.get("J:0:1").encode(),"Confirm");
      eq(confirmation[1].encode(),packets.get("J:0:2").encode(),"Request local player");
      eq(ScrLanPeer200.matchingMapStatus(packets.get("H:1:6").payload,68376,0x587ed177L),
         packets.get("J:1:1").payload,"Matching map response");
      boolean rejected=false;
      try{ScrLanPeer200.matchingMapStatus(packets.get("H:1:6").payload,68376,0L);}catch(IOException mismatch){rejected=true;}
      check(rejected,"Incorrect map marked present");
      check(ready==(f==0?0:34) && turns.next()==(f==0?322:356),"Missing remote input inferred");
      all+=count;totalSync+=syncs;
    }
    ScrLanPeer200.Turns wrapping=new ScrLanPeer200.Turns(65535);
    check(wrapping.receive(1,0,new byte[]{1}).isEmpty()&&wrapping.receive(0,0,new byte[]{0}).isEmpty(),"Future turn released");
    check(wrapping.receive(1,65535,new byte[]{3}).isEmpty(),"Partial turn released");
    check(wrapping.receive(0,65535,new byte[]{2}).size()==2 && wrapping.next()==1,"Wrap or reorder failed");
    check(all==1389&&totalSync==69,"Fixture totals changed");
    System.out.println("PASS production Java 8 provider 1389/1389, direct proxy 6/6, predictive join/map outputs, 69 turns, 34 complete pairs");
  }
}
