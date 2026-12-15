package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;

public final class RemasteredLan200Test {
    private static int checks;
    private static final InetAddress HOST=ip("192.168.0.88"),GUEST=ip("192.168.0.2");
    private static Path fixtures;
    private static void check(boolean ok,String reason){if(!ok)throw new AssertionError(reason);checks++;}
    private static byte[] read(String name)throws IOException{return Files.readAllBytes(fixtures.resolve(name+".bin"));}
    private static InetAddress ip(String ip){try{return InetAddress.getByName(ip);}catch(IOException e){throw new AssertionError(e);}}
    private static void accept(RemasteredMdns200 browser,String name,InetAddress ip,long now)throws IOException{
        byte[] b=read(name);browser.receive(b,b.length,ip,now);
    }
    private static String hex(byte[] b){
        StringBuilder s=new StringBuilder();for(byte v:b)s.append(String.format(Locale.ROOT,"%02x",v));return s.toString();
    }
    private static byte[] unhex(String s){byte[] b=new byte[s.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);return b;}
    private static void capture()throws Exception{
        RemasteredMdns200 browser=new RemasteredMdns200();
        check(hex(browser.query(0)).equals("000000000001000000000000075f736578706539045f737562095f626c697a7a617264045f756470056c6f63616c00000c0001"),"standard PTR query for captured subtype");
        accept(browser,"presence_probe",GUEST,0);accept(browser,"presence_announcement",GUEST,0);
        check(browser.rooms(0).isEmpty(),"presence and probes never become games");
        accept(browser,"game_announcement",HOST,1000);
        check(browser.rooms(1000).size()==1,"exact game announcement");
        RemasteredMdns200.Room room=browser.rooms(1000).values().iterator().next();
        check(room.name.equals("B")&&room.map.equals("Bottleneck")&&room.title().equals("B · Bottleneck · 1/2"),"game metadata");
        check(room.mapFile.equals("(2)Bottleneck.scm") && room.mapMd5.equals("725EAA6B3C05137A2ECAF973F1441CA0") &&
              room.mapCrc==1484706167L && room.mapFileSize==68376, "advertised map identity");
        check(room.sdkType==13 && room.subtype==1 && room.speed==6 && room.turnRate==24 && room.computers==0 &&
              room.closedSlots==0 && room.observers==0 && room.flags==0 && room.sdkFlags==0 && !room.proxy && !room.replay && room.saveGameId==0 && room.hostName.equals("B"), "captured direct room options");
        check(room.host.equals(HOST)&&room.port==6112,"sender and actual SRV port");
        check(RemasteredMdns200.isRoomId(room.id)&&!RemasteredMdns200.isRoomId("192.168.0.88/fingerprint"),"PC and Android never collide");
        accept(browser,"presence_and_game",HOST,2000);
        check(browser.rooms(2000).size()==1 && browser.rooms(2000).containsKey(room.id),"update preserves identity and ignores presence");
        accept(browser,"game_goodbye",GUEST,2100);
        check(browser.rooms(2100).size()==1,"other sender cannot withdraw the observed game");
        accept(browser,"game_goodbye",HOST,2200);
        check(browser.rooms(2200).isEmpty(),"captured goodbye removes room");
        accept(browser,"game_announcement",HOST,3000);accept(browser,"game_announcement",GUEST,3100);
        check(browser.rooms(3100).size()==2,"two hosts can both call their game B");
        check(browser.rooms(63000).size()==1 && browser.rooms(63100).isEmpty(),"silent stale entries drop independently");
        // A PTR-only answer permits a targeted metadata/SRV follow-up but cannot populate a room.
        byte[] partial=unhex("000084000000000100000000075f736578706539045f737562095f626c697a7a617264045f756470056c6f63616c00000c00010000007800040142c019");
        browser.receive(partial,partial.length,HOST,70000);
        check(browser.rooms(70000).isEmpty() && browser.query(70000)[5]==3,"split response requests missing metadata");
        accept(browser,"game_announcement",HOST,71000);
        check(browser.rooms(71000).size()==1 && browser.query(71000)[5]==1,"complete records stop follow-up");
        RemasteredMdns200 empty=new RemasteredMdns200();
        byte[] original=read("game_announcement");
        for(int n=0;n<original.length;n++){
            try{empty.receive(original,n,HOST,0);}catch(IOException expected){}
            if(!empty.rooms(0).isEmpty())throw new AssertionError("truncated datagram published "+n);
        }
        check(empty.rooms(0).isEmpty(),"every truncated announcement rejected atomically");
        byte[] loop=unhex("000084000000000100000000c00c000c0001000000780002c00c");
        try{empty.receive(loop,loop.length,HOST,0);throw new AssertionError("DNS pointer cycle");}catch(IOException expected){}
        check(empty.rooms(0).isEmpty(),"self-referencing names rejected");
        check(RemasteredLanBrowser200.localPeer(HOST,24,GUEST) && !RemasteredLanBrowser200.localPeer(HOST,24,ip("192.168.1.2")),"selected IPv4 subnet");
    }

    private static void socket()throws Exception{
        NetworkInterface nic=NetworkInterface.getByInetAddress(ip("127.0.0.1"));
        InterfaceAddress local=null;for(InterfaceAddress i:nic.getInterfaceAddresses())if(i.getAddress() instanceof Inet4Address)local=i;
        if(local==null)throw new AssertionError("missing loopback IPv4 interface");
        InetAddress group=ip("224.0.0.251");
        CountDownLatch found=new CountDownLatch(1),lost=new CountDownLatch(1);
        RemasteredMdns200.Room[] visible=new RemasteredMdns200.Room[1];
        try(MulticastSocket peer=new MulticastSocket(null)){
            peer.setReuseAddress(true);peer.bind(new InetSocketAddress(RemasteredMdns200.PORT));
            peer.setNetworkInterface(nic);peer.joinGroup(new InetSocketAddress(group,RemasteredMdns200.PORT),nic);
            peer.setSoTimeout(4000);peer.setTimeToLive(0); // kernel loopback only
            RemasteredLanBrowser200 browser=new RemasteredLanBrowser200(local,s->{},Runnable::run,new RemasteredLanBrowser200.Listener(){
                public void found(RemasteredMdns200.Room r){visible[0]=r;found.countDown();}
                public void lost(String id){if(visible[0].id.equals(id))lost.countDown();}
            });
            try{
                browser.start();
                byte[] buf=new byte[8192];DatagramPacket q=new DatagramPacket(buf,buf.length);
                peer.receive(q);check(Arrays.equals(Arrays.copyOf(buf,q.getLength()),new RemasteredMdns200().query(0)),"actual UDP query on selected loopback interface");
                byte[] a=read("game_announcement");
                peer.send(new DatagramPacket(a,a.length,group,RemasteredMdns200.PORT));
                check(found.await(4,TimeUnit.SECONDS) && browser.find(visible[0].id)!=null,"socket delivers recorded PC advertisement");
                a=read("game_goodbye");peer.send(new DatagramPacket(a,a.length,group,RemasteredMdns200.PORT));
                check(lost.await(4,TimeUnit.SECONDS) && browser.find(visible[0].id)==null,"socket removes withdrawn room");
            }finally{browser.close();}
            check(browser.find("scr:closed")==null,"closed browser releases its cache");
        }
    }
    public static void main(String[] args)throws Exception{fixtures=Paths.get(args[0]);capture();socket();System.out.println("PASS "+checks+" SCR LAN checks, captured actual PC mDNS, loopback UDP discovery");}
}
