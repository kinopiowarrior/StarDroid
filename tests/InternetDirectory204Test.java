package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.function.BooleanSupplier;

public final class InternetDirectory204Test {
    static void check(boolean v,String message){if(!v)throw new AssertionError(message);}
    static KeyPair key()throws Exception{return RoomWire198.identity();}
    static final class Peer implements Closeable,LanRoom198.Listener,Directory204.Events{
        final DatagramSocket sock;
        final Directory204 dir;
        final InternetRoutes204 routes;
        final InternetRoom204 room;
        final KeyPair key;
        final Map<String,String> found=new ConcurrentHashMap<>();
        final List<byte[]> received=new CopyOnWriteArrayList<>();
        volatile boolean observerOnly;volatile int interests,peer=-1;volatile String failure="";
        Peer(boolean host,boolean serves,InetSocketAddress... seeds)throws Exception{
            sock=new DatagramSocket(new InetSocketAddress(InetAddress.getLoopbackAddress(),0));key=key();
            dir=new Directory204(key,RoomProtocol.BUILD,Arrays.asList(seeds),serves,host,this);
            routes=new InternetRoutes204(dir,null,"");
            room=new InternetRoom204(host,"peer","",key,Runnable::run,this,routes);
            room.start(sock);
        }
        InetSocketAddress endpoint(){return (InetSocketAddress)sock.getLocalSocketAddress();}
        public void found(String id,String label){found.put(id,label);}
        public void found(String id,String label,boolean observerOnly){this.observerOnly=observerOnly;found(id,label);}
        public void lost(String id){found.remove(id);}
        public void status(String text){}
        public void failed(String msg){failure=msg;}
        public void disconnected(int id){}
        public void connected(int id,String name){peer=id;}
        public void received(int id,byte[] p){received.add(p);}
        public void interest(byte[] key,List<InetSocketAddress> candidates){interests++;routes.target(dir.fingerprint(),key,candidates,Collections.emptyMap());}
        void join(String id){
            room.post(()->{
                Directory204.Ad ad=dir.find(id);check(ad!=null,"No signed advertisement");
                try{
                    routes.target(ad.id,ad.id,ad.candidates,ad.helpers);
                    dir.joinInterest(ad);
                    room.join(ad.candidates.get(0),ad.id,null,(a,b,c)->{throw new AssertionError("Unexpected password");},id,ad.title);
                }catch(Exception e){failure=e.toString();}
            });
        }
        public void close(){room.close();}
    }
    static void until(BooleanSupplier ok,String why,Peer... peers)throws Exception{
        long end=System.nanoTime()+25000000000L;
        while(!ok.getAsBoolean()&&System.nanoTime()<end){for(Peer p:peers)check(p.failure.isEmpty(),p.failure);Thread.sleep(10);}
        check(ok.getAsBoolean(),why);
    }
    static void realUdp()throws Exception{
        try(Peer seed=new Peer(false,true);Peer host=new Peer(true,false,seed.endpoint());Peer guest=new Peer(false,false,seed.endpoint())){
            host.room.post(()->host.dir.lobby("Ro","City States",1,1,true,false));
            String id="inet/"+Directory204.hex(host.dir.fingerprint());
            until(()->guest.found.containsKey(id)&&seed.found.containsKey(id),"Advertisement did not traverse the intermediate seed",host,seed,guest);
            check(guest.observerOnly&&guest.found.get(id).contains("City States · 1/1 · Observers only"),"Full-room observer availability");
            guest.join(id);
            until(()->host.peer!= -1&&guest.peer!= -1&&host.interests>0,"Authenticated introduction and game join failed",host,seed,guest);
            byte[] game=RoomProtocol.pack(RoomProtocol.PING,4,3,0,new byte[]{41,22});
            guest.room.send(guest.peer,game);
            until(()->!host.received.isEmpty(),"No room packet",guest,host);
            check(Arrays.equals(game,host.received.get(0)),"Room packet changed in transit");
            host.room.post(()->host.dir.lobby("Ro","City States",1,1,false,false));
            until(()->!guest.found.containsKey(id)&&!seed.found.containsKey(id),"Host withdrawal did not propagate",host,seed,guest);
        }
    }
    static final class Simulation {
        long now=100000,wall=1800000000000L;
        final Deque<Runnable> q=new ArrayDeque<>();final Map<InetSocketAddress,Directory204> nodes=new HashMap<>();
        final Map<String,byte[]> lastAd=new HashMap<>();int count,adPackets,unreachableAttempts;
        Directory204 node(int port,boolean host,boolean serves,InetSocketAddress seed,List<String> found,int build,InetSocketAddress... extraSeeds)throws Exception{
            InetSocketAddress a=ep(port);
            List<InetSocketAddress> seeds=new ArrayList<>();
            if(seed!=null)seeds.add(seed);
            Collections.addAll(seeds,extraSeeds);
            Directory204 dir=new Directory204(key(),build,seeds,serves,host,new Directory204.Events(){
                public void found(String id,String label){if(!found.contains(id))found.add(id);}
                public void lost(String id){found.remove(id);}
                public void interest(byte[] key,List<InetSocketAddress> ep){}
            },()->wall);
            nodes.put(a,dir);dir.attach((to,data)->{
                if(to.equals(ep(31009))){unreachableAttempts++;throw new SocketException("Network is unreachable");}
                if(data[5]==4){lastAd.put(a.toString(),data.clone());adPackets++;}
                count++;q.add(()->{Directory204 dst=nodes.get(to);if(dst!=null)dst.receive(a,data,now);});
            },()->a);return dir;
        }
        InetSocketAddress ep(int p){return new InetSocketAddress("127.0.0.1",p);}
        void tick(int seconds){
            for(int i=0;i<seconds;i++){
                now+=1000;wall+=1000;for(Directory204 d:nodes.values())d.tick(now);
                int budget=2000;while(!q.isEmpty()&&--budget>0)q.remove().run();check(budget>0,"Gossip loop");
            }
        }
    }
    static void gossipControls()throws Exception{
        Simulation s=new Simulation();List<String> rooms=new ArrayList<>();
        Directory204 first=s.node(31001,false,true,null,new ArrayList<>(),200);
        s.node(31002,false,true,s.ep(31001),new ArrayList<>(),200);
        Directory204 host=s.node(31003,true,true,s.ep(31001),new ArrayList<>(),200);
        Directory204 browser=s.node(31004,false,false,s.ep(31009),rooms,200,s.ep(31002));
        List<String> other=new ArrayList<>();s.node(31005,false,false,s.ep(31001),other,201);
        host.lobby("Host","Map",1,2,true,true);s.tick(24);
        String k="inet/"+Directory204.hex(host.fingerprint());check(rooms.equals(Collections.singletonList(k)),"Multi-seed gossip");
        check(s.unreachableAttempts>=1&&s.unreachableAttempts<=3,"Repeated unreachable seed ahead of working seed");
        check(other.isEmpty(),"Crossed room build/topic");check(browser.find(k).protectedRoom,"Lost password flag");
        byte[] genuine=s.lastAd.get(s.ep(31003).toString());int count=s.count;
        byte[] changed=genuine.clone();changed[changed.length-9]^=0x40;
        for(int i=0;i<250;i++){browser.receive(s.ep(31002),changed,s.now);browser.receive(s.ep(31001),new byte[]{1,2,3,4},s.now);}
        check(rooms.size()==1&&s.count==count,"Invalid packet was forwarded or mutated room");
        s.nodes.remove(s.ep(31003));s.tick(52);
        check(rooms.isEmpty()&&browser.find(k)==null,"Expired room retained by gossip");
        browser.receive(s.ep(31002),genuine,s.now);check(rooms.isEmpty(),"Expired replay resurrected room");
        check(s.adPackets<250,"Unbounded gossip amplification");
    }
    public static void main(String[] args)throws Exception{
        gossipControls();realUdp();
        System.out.println("PASS signed multi-seed gossip, protocol build isolation, forgery rejection, expiry, bounded duplicate fanout, and three-peer UDP discovery/RoomMatch payload/withdrawal");
    }
}
