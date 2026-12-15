package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.function.BooleanSupplier;

/** Real StarDroid sockets. A bound silent local port models a pair that cannot reach each other. */
public final class InternetRoutes204Test {
    static void check(boolean condition,String why){if(!condition)throw new AssertionError(why);}
    static InetAddress loop()throws IOException{return InetAddress.getByName("127.0.0.1");}
    static DatagramSocket socket()throws IOException{return new DatagramSocket(new InetSocketAddress(loop(),0));}
    static InetSocketAddress address(DatagramSocket s){return (InetSocketAddress)s.getLocalSocketAddress();}
    static void until(BooleanSupplier done,String description,int sec)throws Exception{
        long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(sec);
        while(!done.getAsBoolean()){if(System.nanoTime()>end)throw new AssertionError("Timed out: "+description);Thread.sleep(20);}
    }
    static final class Relay implements AutoCloseable{
        final DatagramSocket s=socket();final KeyPair keys=GameRelay204.key();final byte[] access=GameRelay204.random(32);
        final GameRelay204.Server server;
        volatile boolean closed;volatile Throwable error;
        final Thread thread;
        Relay()throws Exception{
            s.setSoTimeout(50);server=new GameRelay204.Server(keys,access,(to,data)->s.send(new DatagramPacket(data,data.length,to)),(h,a,b,src)->true);
            thread=new Thread(()->{
                byte[] buffer=new byte[1500];
                while(!closed)try{
                    DatagramPacket p=new DatagramPacket(buffer,buffer.length);s.receive(p);
                    long now=RoomWire198.now();server.expire(now);
                    server.receive((InetSocketAddress)p.getSocketAddress(),Arrays.copyOf(buffer,p.getLength()),now);
                }catch(SocketTimeoutException idle){}catch(Throwable e){if(!closed)error=e;}
            },"local test relay");thread.setDaemon(true);thread.start();
        }
        String credential()throws Exception{return GameRelay204.hex(GameRelay204.fp(keys))+"."+GameRelay204.hex(access);}
        public void close(){closed=true;s.close();}
    }
    static final class Client implements LanRoom198.Listener,AutoCloseable{
        final KeyPair key=GameRelay204.key();final byte[] id=GameRelay204.fp(key);final DatagramSocket socket;
        final InternetRoom204 room;final InternetRoutes204 paths;
        final Map<String,Integer> peers=new ConcurrentHashMap<>();
        final BlockingQueue<byte[]> delivered=new LinkedBlockingQueue<>();
        final List<String> failures=new CopyOnWriteArrayList<>();
        Client(boolean host,String name,Relay relay)throws Exception{
            this(host,name,relay==null?null:address(relay.s),relay==null?null:relay.credential());
        }
        Client(boolean host,String name,InetSocketAddress relay,String credential)throws Exception{
            this(host,name,relay,credential,socket());
        }
        Client(boolean host,String name,InetSocketAddress relay,String credential,DatagramSocket socket)throws Exception{
            this.socket=socket;
            paths=new InternetRoutes204(null,relay,credential);
            room=new InternetRoom204(host,name,"",key,Runnable::run,this,paths);
            room.lobby("Test map",1,8,true);room.start(socket);
        }
        public void found(String id,String name){}public void lost(String id){}public void status(String m){}
        public void connected(int i,String n){peers.put(n,i);}
        public void received(int i,byte[] data){delivered.add(data);}
        public void disconnected(int i){peers.values().remove(i);}
        public void failed(String reason){failures.add(reason);}
        public void close(){room.close();}
        void target(Client host,Client peer,InetSocketAddress address,Map<String,InetSocketAddress> helpers){
            room.post(()->paths.target(host.id,peer.id,Collections.singletonList(address),helpers));
        }
        void join(InetSocketAddress a,Client host){room.join(a,host.id,"",null,"test","Host");}
    }
    static void exchange(Client one,int id,Client two,String payload)throws Exception{
        byte[] msg=new byte[4800];new Random(payload.hashCode()).nextBytes(msg);
        one.room.send(id,msg);byte[] received=two.delivered.poll(12,TimeUnit.SECONDS);
        check(Arrays.equals(msg,received),"Fragmented authenticated message "+payload);
    }
    static void realSockets()throws Exception{
        Map<String,InetSocketAddress> none=Collections.emptyMap();
        try(Relay relay=new Relay();DatagramSocket dark=socket();Client host=new Client(true,"Host",relay);
            Client helper=new Client(false,"Helper",null);Client guest=new Client(false,"Guest",relay)){
            InetSocketAddress dead=address(dark);
            host.target(host,helper,address(helper.socket),none);helper.target(host,host,address(host.socket),none);helper.join(address(host.socket),host);
            until(()->host.peers.containsKey("Helper")&&!helper.peers.isEmpty(),"direct helper admission",10);
            until(()->helper.paths.routeStatus().equals("Direct UDP"),"direct signed candidate",8);
            Map<String,InetSocketAddress> offers=Collections.singletonMap(GameRelay204.hex(helper.id),address(helper.socket));
            host.target(host,guest,dead,none);guest.target(host,host,dead,offers);guest.join(dead,host);
            until(()->host.peers.containsKey("Guest")&&!guest.peers.isEmpty(),"guest relay admission",15);
            final int g=host.peers.get("Guest");
            exchange(guest,0,host,"helper-out");exchange(host,g,guest,"helper-return");
            until(()->guest.paths.routeStatus().equals("Participant relay"),"peer relay bidirectional",6);
            host.room.replaceSocket(socket());
            exchange(guest,0,host,"participant path across host address change");
            exchange(host,g,guest,"participant path new host address");
            until(()->guest.paths.routeStatus().equals("Participant relay"),"same helper after host address change",6);
            helper.close();
            try{until(()->guest.paths.routeStatus().equals("Configured game relay"),"external fallback after participant loss",28);}
            catch(AssertionError failure){throw new AssertionError(failure.getMessage()+" host="+host.paths.routeStatus()+" guest="+guest.paths.routeStatus()+" hostRoster="+host.peers+" guestRoster="+guest.peers+" forwarded="+relay.server.forwarded+" leases="+relay.server.pairs.size()+" relayError="+relay.error+" networkErrors="+host.failures+guest.failures,failure);}
            exchange(guest,0,host,"external-out");exchange(host,g,guest,"external-return");
            check(relay.server.forwarded>0,"external operator service actually forwarded traffic");
            long forwarded=relay.server.forwarded;
            host.target(host,guest,address(guest.socket),none);guest.target(host,host,host.room.localAddress(),none);
            until(()->guest.paths.routeStatus().equals("Direct UDP"),"direct candidates restored",7);
            exchange(guest,0,host,"direct-again");
            check(relay.error==null&&host.failures.isEmpty()&&guest.failures.isEmpty(),"endpoint failure or relay crash");
            System.out.println("PASS real UDP direct helper, blocked pair, participant join, host socket change, helper loss, external relay, restored direct path; "+forwarded+" forwarded data records");
        }
    }
    static void twoPhoneRelay()throws Exception{
        Map<String,InetSocketAddress> none=Collections.emptyMap();
        try(Relay relay=new Relay();DatagramSocket dark=socket();Client host=new Client(true,"Host",relay);
            Client guest=new Client(false,"Guest",relay)){
            InetSocketAddress dead=address(dark);
            host.target(host,guest,dead,none);guest.target(host,host,dead,none);guest.join(dead,host);
            until(()->host.peers.containsKey("Guest")&&!guest.peers.isEmpty(),"two-way external relay admission",16);
            exchange(guest,0,host,"two-phone operator relay");exchange(host,host.peers.get("Guest"),guest,"two-phone reply");
            until(()->guest.paths.routeStatus().equals("Configured game relay"),"two-phone route status",4);
            check(relay.server.forwarded>0&&relay.error==null,"operator relay did not carry the two-party game");
            DatagramSocket moved=socket();InetSocketAddress newAddress=address(moved);
            host.room.replaceSocket(moved);
            exchange(guest,0,host,"host socket replacement");exchange(host,host.peers.get("Guest"),guest,"new path");
            check(host.room.localAddress().equals(newAddress)&&guest.peers.size()==1&&host.peers.size()==1,
                "host rebinding changed room membership");
            System.out.println("PASS two-party relay-only join, bidirectional fragmented traffic and host socket change without rejoining");
        }
    }
    static final class MixedFamilySocket extends DatagramSocket {
        final InetSocketAddress unroutable=new InetSocketAddress(InetAddress.getByName("2001:db8::4"),41234);
        final java.util.concurrent.atomic.AtomicInteger failedProbes=new java.util.concurrent.atomic.AtomicInteger();
        MixedFamilySocket()throws IOException{super(new InetSocketAddress(loop(),0));}
        @Override public void send(DatagramPacket packet)throws IOException{
            if(unroutable.equals(packet.getSocketAddress())){
                // Android and Linux can report EHOSTUNREACH/ENETUNREACH as a generic SocketException.
                if(java.nio.ByteBuffer.wrap(packet.getData(),packet.getOffset(),packet.getLength()).getInt()==0x53445034)
                    failedProbes.incrementAndGet();
                throw new SocketException("Network is unreachable");
            }
            super.send(packet);
        }
    }
    static void mixedFamilies()throws Exception{
        MixedFamilySocket hostSocket=new MixedFamilySocket(),oneSocket=new MixedFamilySocket(),twoSocket=new MixedFamilySocket();
        Map<String,InetSocketAddress> none=Collections.emptyMap();
        try(Client host=new Client(true,"Host",null,null,hostSocket);Client one=new Client(false,"One",null,null,oneSocket);
            Client two=new Client(false,"Two",null,null,twoSocket)){
            InetSocketAddress bad=hostSocket.unroutable,ha=address(hostSocket);
            byte[] absent=GameRelay204.fp(GameRelay204.key());
            host.room.post(()->{
                // The first peer has no usable route. It must not suppress checks against later peers.
                host.paths.target(host.id,absent,Collections.singletonList(bad),none);
                host.paths.target(host.id,one.id,Arrays.asList(bad,address(oneSocket)),none);
                host.paths.target(host.id,two.id,Arrays.asList(address(twoSocket),bad),none);
            });
            one.room.post(()->one.paths.target(host.id,host.id,Arrays.asList(bad,ha),none));
            two.room.post(()->two.paths.target(host.id,host.id,Arrays.asList(ha,bad),none));
            one.join(bad,host);two.join(ha,host);
            until(()->host.peers.size()==2&&!one.peers.isEmpty()&&!two.peers.isEmpty(),"dual-stack admission",12);
            exchange(one,0,host,"failed IPv6 first");exchange(host,host.peers.get("One"),one,"working second candidate");
            exchange(two,0,host,"failed IPv6 last");exchange(host,host.peers.get("Two"),two,"concurrent peer");
            check(hostSocket.failedProbes.get()>0&&oneSocket.failedProbes.get()>0&&twoSocket.failedProbes.get()>0,
                "failed family not exercised");
            check(host.failures.isEmpty()&&one.failures.isEmpty()&&two.failures.isEmpty(),"mixed-family disconnect");
        }
        System.out.println("PASS two concurrent real UDP games with a generic unreachable IPv6 candidate first/last and an unreachable earlier peer");
    }
    static void routeCadence()throws Exception{
        final long start=100000;
        KeyPair guest=GameRelay204.key(),host=GameRelay204.key(),relay=GameRelay204.key();
        byte[] h=GameRelay204.fp(host),r=GameRelay204.fp(relay);
        InetSocketAddress bad=new InetSocketAddress("2001:db8::19",41001),alsoBad=new InetSocketAddress("2001:db8::20",41002);
        InetSocketAddress helper=new InetSocketAddress("2001:db8::21",41003),external=new InetSocketAddress(loop(),41004);
        Map<String,InetSocketAddress> helpers=Collections.singletonMap(GameRelay204.hex(GameRelay204.fp(GameRelay204.key())),helper);
        InternetRoutes204 route=new InternetRoutes204(null,external,GameRelay204.hex(r)+"."+GameRelay204.hex(GameRelay204.random(32)));
        Map<InetSocketAddress,Integer> sends=new HashMap<>();
        route.setup(guest,false,(to,data)->{
            sends.put(to,sends.getOrDefault(to,0)+1);
            if(!to.equals(external))throw new SocketException("Network is unreachable");
        },(from,data)->{},start);
        for(int ms=0;ms<4000;ms+=10){
            // Frequent signed updates, a failing helper and two failing candidates on one UDP socket.
            route.target(h,h,ms%20==0?Arrays.asList(bad,alsoBad):Arrays.asList(alsoBad,bad),helpers);
            route.tick(start+ms);
        }
        for(InetSocketAddress a:Arrays.asList(bad,alsoBad,helper,external))
            check(sends.getOrDefault(a,0)>0&&sends.get(a)<=7,"route not reached or retried every tick: "+a+" "+sends);
        route.close();
        System.out.println("PASS bounded retry deadlines under 400 ticks, reordered candidates, unreachable participant relay and live external fallback");
    }
    /** An address-and-port-restricted mapping admits a reply only after the inside peer has sent to it. */
    static void restrictedNat()throws Exception{
        KeyPair[] keys={GameRelay204.key(),GameRelay204.key()};
        byte[][] ids={GameRelay204.fp(keys[0]),GameRelay204.fp(keys[1])};
        InetSocketAddress[] endpoints={new InetSocketAddress("192.0.2.11",50001),new InetSocketAddress("192.0.2.12",50002)};
        InternetRoutes204[] paths={new InternetRoutes204(null,null,null),new InternetRoutes204(null,null,null)};
        boolean[][] permits=new boolean[2][2];int[] drops={0},delivered={0};
        Deque<Runnable> queue=new ArrayDeque<>();long[] tick={1000};
        for(int i=0;i<2;i++){
            final int local=i,remote=1-i;
            paths[i].setup(keys[i],i==0,(to,payload)->{
                if(!endpoints[remote].equals(to))return;
                permits[local][remote]=true;
                if(!permits[remote][local]){drops[0]++;return;}
                queue.add(()->{try{
                    if(!paths[remote].receive(endpoints[local],payload,tick[0]))delivered[0]++;
                }catch(Exception e){throw new IllegalStateException(e);}});
            },(from,data)->{},tick[0]);
            paths[i].target(ids[0],ids[remote],Collections.singletonList(endpoints[remote]),Collections.emptyMap());
        }
        for(int i=0;i<10;i++){
            for(InternetRoutes204 path:paths)path.tick(tick[0]);
            while(!queue.isEmpty())queue.removeFirst().run();
            tick[0]+=400;
        }
        check(drops[0]>0&&paths[0].routeStatus().equals("Direct UDP")&&paths[1].routeStatus().equals("Direct UDP"),"bidirectional signed checks did not open filtered mappings");
        paths[1].send(ids[0],endpoints[0],new byte[]{83,68,82,85,1,5});
        while(!queue.isEmpty())queue.removeFirst().run();
        check(delivered[0]==1,"game datagram did not reuse the punched mapping");
        System.out.println("PASS simultaneous signed checks and subsequent game data through address-and-port-restricted mappings");
    }
    static void policy()throws Exception{
        KeyPair relay=GameRelay204.key(),host=GameRelay204.key(),guest=GameRelay204.key();
        byte[] access=GameRelay204.random(32),relayId=GameRelay204.fp(relay),h=GameRelay204.fp(host),g=GameRelay204.fp(guest);
        InetSocketAddress sa=new InetSocketAddress(loop(),50001),ha=new InetSocketAddress(loop(),50002),ga=new InetSocketAddress(loop(),50003);
        Map<InetSocketAddress,Deque<byte[]>> queues=new HashMap<>();for(InetSocketAddress a:Arrays.asList(sa,ha,ga))queues.put(a,new ArrayDeque<>());
        GameRelay204.Wire w=(to,data)->queues.get(to).add(data);
        GameRelay204.Server server=new GameRelay204.Server(relay,access,w,(scope,from,target,source)->true);
        GameRelay204.Client bad=new GameRelay204.Client(sa,relayId,GameRelay204.random(32),h,h,guest,w);
        long t=100000;bad.tick(t);server.receive(ga,queues.get(sa).remove(),t);
        bad.receive(queues.get(ga).remove(),t,data->{});server.receive(ga,queues.get(sa).remove(),t);
        check(server.pairs.isEmpty()&&queues.get(ga).isEmpty(),"Wrong operator credential allocated a route");
        GameRelay204.Client a=new GameRelay204.Client(sa,relayId,access,h,g,host,w);
        GameRelay204.Client b=new GameRelay204.Client(sa,relayId,access,h,h,guest,w);
        for(GameRelay204.Client c:new GameRelay204.Client[]{a,b}){
            InetSocketAddress src=c==a?ha:ga;c.tick(t);server.receive(src,queues.get(sa).remove(),t);
            c.receive(queues.get(src).remove(),t,data->{});byte[] registration=queues.get(sa).remove();
            server.receive(c==a?ga:ha,registration,t);check(queues.get(src).isEmpty(),"spoofed return-path cookie admitted");
            server.receive(src,registration,t);check(c.receive(queues.get(src).remove(),t,data->{}),"signed allocation");
            if(c==a){c.send(new byte[]{1});server.receive(src,queues.get(sa).remove(),t);check(server.forwarded==0,"unilateral forwarding");}
        }
        b.send(new byte[]{3,4,5});byte[] original=queues.get(sa).remove(),tampered=original.clone();tampered[tampered.length-1]^=1;
        server.receive(ga,tampered,t);server.receive(ha,original,t);check(queues.get(ha).isEmpty(),"tampered identity or payload admitted");
        server.receive(ga,original,t);server.receive(ga,original,t);check(queues.get(ha).size()==1,"hop replay forwarded twice");
        byte[] delivered=queues.get(ha).remove();int[] got={0};
        check(a.receive(delivered,t,data->{check(Arrays.equals(data,new byte[]{3,4,5}),"payload");got[0]++;}),"wire delivery");
        a.receive(delivered,t,data->{got[0]++;});check(got[0]==1,"replayed relay delivery reached transport");
        for(int i=0;i<500;i++){b.send(new byte[1000]);server.receive(ga,queues.get(sa).remove(),t);}
        check(queues.get(ha).size()>0&&queues.get(ha).size()<200,"per-sender traffic budget");
        server.expire(t+76000);check(server.ids.isEmpty()&&server.pairs.isEmpty(),"expired allocations");
        System.out.println("PASS permission, credential, address cookie, content authentication, replay, quotas and lease expiry");
    }
    public static void main(String[] args)throws Exception{policy();restrictedNat();routeCadence();mixedFamilies();twoPhoneRelay();realSockets();}
}
