package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import java.util.function.BooleanSupplier;

/** Actual StarDroid peers on loopback. Drop, replay and rebind our own datagrams while the match runs. */
public final class InternetRoom204Test {
    static void check(boolean v,String why){if(!v)throw new AssertionError(why);}
    static InetAddress loop()throws IOException{return InetAddress.getByName("127.0.0.1");}
    static DatagramSocket socket()throws IOException{return new DatagramSocket(new InetSocketAddress(loop(),0));}
    static final class PathHarness implements InternetRoom204.Paths {
        InternetRoom204 room;int sent,lost,reordered,duplicates,tampered; volatile boolean disturb;
        byte[] held,old;InetSocketAddress heldTo;volatile InetSocketAddress recent;
        volatile boolean failNextSealed;
        public void attach(InternetRoom204 owner){room=owner;}
        public void send(byte[] target,InetSocketAddress fallback,byte[] payload)throws IOException {
            recent=fallback;
            if(payload[5]==InternetRoom204.SEALED&&failNextSealed){
                failNextSealed=false;throw new IOException("Temporary route unavailable");
            }
            if(payload[5]==InternetRoom204.SEALED && disturb){
                sent++;
                if(sent%13==0){lost++;return;}
                if(sent%17==0){byte[] altered=payload.clone();altered[altered.length-1]^=2;room.raw(fallback,altered);tampered++;}
                if(sent%7==0){room.raw(fallback,payload);duplicates++;}
                if(held==null && sent%11==0){held=payload.clone();heldTo=fallback;return;}
                if(old==null)old=payload.clone();
            }
            room.raw(fallback,payload);
            if(held!=null){room.raw(heldTo,held);held=null;reordered++;}
        }
    }
    static final class Endpoint implements LanRoom198.Listener {
        final String name;final RoomMatchTest.Clock clock;
        final RoomMatchTest.Engine engine=new RoomMatchTest.Engine();
        final RoomMatch game;
        final InternetRoom204 wire;
        final PathHarness paths=new PathHarness();
        final ArrayList<String> errors=new ArrayList<>();
        int joins,drops,peer;
        Endpoint(boolean host,String label,String password,KeyPair key,Queue<Runnable> tasks,RoomMatchTest.Clock clock)throws Exception {
            this.name=label;this.clock=clock;
            wire=new InternetRoom204(host,label,password,key,tasks::add,this,paths);
            game=new RoomMatch(host,host?0:2,label,engine,new RoomMatch.Link(){
                public void send(int id,byte[] bytes){wire.send(id,bytes);}
                public void drop(int id){wire.drop(id);}
                public void close(){}
            },null,clock);
        }
        public void status(String s){if(s.contains("timed out")||s.contains("accepted"))errors.add(s);}
        public void found(String id,String name){}
        public void lost(String id){}
        public void connected(int id,String n){joins++;peer=id;game.connected(id,n);}
        public void received(int id,byte[] bytes){game.receive(id,bytes);}
        public void disconnected(int id){drops++;game.disconnected(id);}
        public void failed(String s){errors.add(s);}
    }
    static void pump(Queue<Runnable> tasks){Runnable r;while((r=tasks.poll())!=null)r.run();}
    static void until(Queue<Runnable> tasks,BooleanSupplier condition,long ms,String why)throws Exception {
        long end=System.nanoTime()+ms*1000000;
        while(System.nanoTime()<end){pump(tasks);if(condition.getAsBoolean())return;Thread.sleep(4);}
        throw new AssertionError(why);
    }
    static void identity()throws Exception {
        Path folder=Files.createTempDirectory("sd-identity");
        try{
            KeyPair a=InternetIdentity204.open(folder.toFile()),b=InternetIdentity204.open(folder.toFile());
            check(Arrays.equals(a.getPublic().getEncoded(),b.getPublic().getEncoded()),"new identity on restart");
            byte[] bytes={2,0,4};
            check(InternetIdentity204.verify(b.getPublic(),"probe",bytes,InternetIdentity204.sign(a.getPrivate(),"probe",bytes)),"saved identity not usable");
            Files.write(folder.resolve("room-identity-v1"),new byte[]{4,3,2,1});
            try{InternetIdentity204.open(folder.toFile());throw new AssertionError("corrupt key quietly replaced");}catch(IOException expected){}
        }finally{for(File f:folder.toFile().listFiles())f.delete();folder.toFile().delete();}
    }
    static void fragments()throws Exception {
        ArrayList<byte[]> ab=new ArrayList<>(),ba=new ArrayList<>(),got=new ArrayList<>();
        InternetReliable204 a=new InternetReliable204(ab::add,p->{throw new AssertionError();});
        InternetReliable204 b=new InternetReliable204(ba::add,got::add);
        Random rng=new Random(204);List<byte[]> want=new ArrayList<>();
        for(int length:new int[]{1,719,720,721,1440,1441,16384+26}){
            byte[] data=new byte[length];rng.nextBytes(data);want.add(data);a.send(data);
        }
        for(long now=1;now<15001&&got.size()<want.size();now+=100){
            a.tick(now);if(now==1)ab.remove(0);
            Collections.reverse(ab);
            for(byte[] v:ab){b.receive(v);b.receive(v);} ab.clear();
            b.tick(now);for(byte[] v:ba)a.receive(v);ba.clear();
        }
        check(got.size()==want.size(),"loss/reorder stalled fragments");
        for(int i=0;i<want.size();i++)check(Arrays.equals(got.get(i),want.get(i)),"fragment mismatch");
        check(a.outgoing.isEmpty(),"acknowledgements left packets");
        try{a.send(new byte[16384+27]);throw new AssertionError("oversized room message");}catch(IOException expected){}
        byte[] bad={2,0,0,127,127,0,0,0,0};
        try{a.receive(bad);throw new AssertionError("unsent data acknowledged");}catch(IOException expected){}
    }
    public static void main(String[] ignored)throws Exception {
        identity();fragments();
        Queue<Runnable> tasks=new ConcurrentLinkedQueue<>();RoomMatchTest.Clock clock=new RoomMatchTest.Clock();
        KeyPair hostKey=RoomWire198.identity(),guestKey=RoomWire198.identity();
        Endpoint h=new Endpoint(true,"Host","river",hostKey,tasks,clock),g=new Endpoint(false,"Guest","",guestKey,tasks,clock);
        try{
            DatagramSocket hSocket=socket(),gSocket=socket();int initialPort=gSocket.getLocalPort();
            h.wire.start(hSocket);g.wire.start(gSocket);
            byte[] map=new byte[66009];new Random(912).nextBytes(map);
            MatchSetup setup=new MatchSetup(true);setup.starts=2;setup.controllers[0]=1;setup.controllers[1]=1;
            setup.races[0]=0;setup.races[1]=2;
            h.game.hostSettings(setup,null);h.game.hostMap(map,"UDP network change",true);
            byte[] fp=InternetIdentity204.fingerprint(hostKey.getPublic());
            InetSocketAddress dest=new InetSocketAddress(loop(),hSocket.getLocalPort());
            ArrayList<Boolean> prompts=new ArrayList<>();LanRoom198.PasswordPrompt199 ask=(id,title,retry)->prompts.add(retry);
            g.wire.join(dest,fp,null,ask,"test","Host");
            until(tasks,()->prompts.size()==1,4000,"missing password prompt");
            g.wire.join(dest,fp,"wrong",ask,"test","Host");
            until(tasks,()->prompts.size()==2,4000,"wrong password prompt");
            check(prompts.equals(Arrays.asList(false,true))&&h.joins==0&&g.joins==0,"password admitted or prompt wrong");
            h.paths.disturb=true;g.paths.disturb=true;h.paths.failNextSealed=true;
            g.wire.join(dest,fp,"river",ask,"test","Host");
            until(tasks,()->h.joins==1&&g.joins==1,7000,"authenticated handshake");
            boolean started=false,changed=false,queued=false;
            DatagramSocket old=null;
            long end=System.nanoTime()+45000000000L;int replacementPort=-1;
            while(System.nanoTime()<end&&Math.min(h.engine.frame,g.engine.frame)<170){
                pump(tasks);clock.now+=10;
                h.game.pulse(false);g.game.pulse(false);h.game.tick(10);g.game.tick(10);
                if(!started&&h.game.ready){h.game.start();started=true;}
                if(g.engine.frame>=32&&!changed){
                    changed=true;g.wire.networkLost();
                    Thread.sleep(130);
                    g.game.say("Queued through network handover");
                    DatagramSocket fresh=socket();replacementPort=fresh.getLocalPort();
                    check(initialPort!=replacementPort,"port reused by OS");
                    g.wire.replaceSocket(fresh);
                    old=new DatagramSocket(new InetSocketAddress(loop(),initialPort));
                }
                if(changed&&!queued&&g.engine.frame>58&&g.paths.old!=null){
                    // An obsolete path resends a previously captured authenticated datagram.
                    queued=true;old.send(new DatagramPacket(g.paths.old,g.paths.old.length,dest));
                }
                check(!h.game.closed&&!g.game.closed,"room closed while exchanging turns: "+h.engine.stopped+"/"+g.engine.stopped);
                Thread.sleep(2);
            }
            if(old!=null)old.close();
            int n=Math.min(h.engine.frame,g.engine.frame);
            check(n>=170,"game stopped at "+n+" errors="+h.errors+g.errors+" ready="+h.game.ready);
            for(Map.Entry<Integer,Long> e:g.engine.trace.entrySet())if(h.engine.trace.containsKey(e.getKey()))
                check(h.engine.trace.get(e.getKey()).equals(e.getValue()),"simulation split at frame "+e.getKey());
            check(queued&&h.drops+g.drops==0&&h.joins+g.joins==2,"session was recreated");
            check(h.game.chat.toString().contains("Queued through network handover"),"missing queued chat");
            check(h.paths.recent.getPort()==replacementPort,"old replay moved authenticated route backward");
            check(h.paths.lost+g.paths.lost>0&&h.paths.tampered+g.paths.tampered>0,"fault harness inactive");
            System.out.println("PASS RoomMatch "+n+" shared frames; one authenticated join after first verdict send failure, password prompts, encrypted map, chat and live socket handover; drops="+(h.paths.lost+g.paths.lost)+" reorders="+(h.paths.reordered+g.paths.reordered)+" duplicates="+(h.paths.duplicates+g.paths.duplicates)+" invalidTags="+(h.paths.tampered+g.paths.tampered));
        }finally{h.wire.close();g.wire.close();}
    }
}
