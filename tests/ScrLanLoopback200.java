package org.openbw.androidtest;

import java.net.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.SecureRandom;
import java.util.*;

/** Two separate local processes, using the production direct-LAN provider. Game Sync inputs are Windows fixture data. */
public final class ScrLanLoopback200 {
  static final InetAddress LOCAL;
  static {try{LOCAL=InetAddress.getByAddress(new byte[]{127,0,0,1});}catch(Exception e){throw new AssertionError(e);}}
  static final int[] SELECT={11525,11526,11527,11524,11531,11530,11528};
  final DatagramSocket socket;
  final long senderKey=new SecureRandom().nextLong();
  final Map<String,byte[]> refs=new HashMap<>();
  InetSocketAddress peer;
  ScrLanLoopback200(DatagramSocket s,String vectors) throws Exception {
    socket=s;socket.setSoTimeout(5000);
    for(String line:Files.readAllLines(Paths.get(vectors),StandardCharsets.US_ASCII)){
      String[] fields=line.split(" ");refs.put(fields[0],ScrLanPeer200Test.hex(fields[1]));
    }
  }
  void send(ScrLanPeer200.Packet p) throws Exception {
    byte[] b=ScrLanPeer200.Proxy.data(p,senderKey,0,new byte[0]);
    socket.send(new DatagramPacket(b,b.length,peer));
  }
  ScrLanPeer200.Packet receive() throws Exception {
    byte[] b=new byte[2048];DatagramPacket in=new DatagramPacket(b,b.length);
    socket.receive(in);
    if(!in.getAddress().equals(LOCAL))throw new AssertionError("Expected local loopback");
    InetSocketAddress from=(InetSocketAddress)in.getSocketAddress();
    if(peer==null)peer=from;else if(!peer.equals(from))throw new AssertionError("Endpoint changed");
    return ScrLanPeer200.Proxy.parse(Arrays.copyOf(b,in.getLength())).packet();
  }
  void sendRoomReference(String name) throws Exception {send(ScrLanPeer200.Packet.parse(refs.get(name)));}
  void run(boolean host) throws Exception {
    ScrLanPeer200.Join join=new ScrLanPeer200.Join("A");ScrLanPeer200.RoomSetup setup=new ScrLanPeer200.RoomSetup();
    if(host){
      send(ScrLanPeer200.Join.accept(receive()));
      ScrLanPeer200.Packet confirm=receive(), request=receive();
      ScrLanPeer200Test.check(confirm.subtype==3 && request.subtype==7 && Arrays.equals(request.payload,new byte[]{65,0,0,0}),"Missing peer setup");
      for(String n:new String[]{"ROOM","ASSIGN","MAP"})sendRoomReference(n);
      ScrLanPeer200.Packet status=receive();
      ScrLanPeer200Test.eq(status.payload,ScrLanPeer200.matchingMapStatus(ScrLanPeer200.Packet.parse(refs.get("MAP")).payload,
                  68376,0x587ed177L),"Peer claimed different map");
      for(String n:new String[]{"SLOT0","SLOT1","START","SEED"})sendRoomReference(n);
    }else{
      send(join.request());for(ScrLanPeer200.Packet p:join.confirm(receive()))send(p);
      for(int i=0;i<3;i++){
        ScrLanPeer200.Packet p=receive();setup.message(true,p.payload);
        if(p.payload[0]==0x4f)send(new ScrLanPeer200.Packet(1,8,1,0,1,0,ScrLanPeer200.matchingMapStatus(p.payload,68376,0x587ed177L)));
      }
      for(int i=0;i<4;i++){ScrLanPeer200.Packet p=receive();setup.hostTurn(p.seq,p.payload);}
      ScrLanPeer200Test.check(setup.assigned==1 && setup.seed==0x6abcbee2L && setup.seedTurn==319 && setup.mapName.equals("(2)Bottleneck.scm"),"Missed host setup");
    }
    ScrLanPeer200.Turns turns=new ScrLanPeer200.Turns(322);
    int local=host?0:1,count=0;
    for(int n=322;n<=355;n++){
      byte[] self=ScrLanPeer200.gameTurn(refs.get("S"+(host?"H":"J")+n),host&&n==341?SELECT:new int[0]);
      send(new ScrLanPeer200.Packet(n,n+1,2,0,local,0,self));count+=turns.receive(local,n,self).size();
      ScrLanPeer200.Packet remote=receive();
      ScrLanPeer200Test.check(remote.seq==n && remote.channel==2 && remote.player==1-local,"Peer turn order");
      ScrLanPeer200Test.eq(remote.payload,ScrLanPeer200.gameTurn(refs.get("S"+(host?"J":"H")+n),
                         !host&&n==341?SELECT:new int[0]),"Received peer gameplay");
      count+=turns.receive(1-local,n,remote.payload).size();
    }
    ScrLanPeer200Test.check(count==34 && turns.next()==356,"Two-peer delivery");
    System.out.println("PASS "+(host?"host":"joiner")+" 34 paired wire turns");
  }
  public static void main(String[] args)throws Exception{
    boolean host=args[0].equals("host");
    try(DatagramSocket socket=new DatagramSocket(new InetSocketAddress(LOCAL,0))){
      ScrLanLoopback200 test=new ScrLanLoopback200(socket,args[1]);
      if(host){System.out.println(socket.getLocalPort());System.out.flush();}
      else{test.peer=new InetSocketAddress(LOCAL,Integer.parseInt(args[2]));}
      test.run(host);
    }
  }
}
