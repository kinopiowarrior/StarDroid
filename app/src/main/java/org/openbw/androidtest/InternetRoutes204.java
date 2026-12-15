package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.security.*;
import java.util.*;

/** Direct checks and bounded fallbacks for one StarDroid Internet room, on its gameplay socket. */
final class InternetRoutes204 implements InternetRoom204.Paths {
    private static final int PUNCH=0x53445034,PROBE=1,REPLY=2;
    private static final int MAX_CANDIDATES=4,MAX_HELPERS=3;
    private final Directory204 directory;
    private final InetSocketAddress relay;
    private final byte[] relayId,access;
    private final Map<String,Peer> peers=new LinkedHashMap<>();
    private final Map<String,InetSocketAddress> helpers=new LinkedHashMap<>();
    private final GameRelay204.Budget checks=new GameRelay204.Budget();
    private volatile String status="";
    private GameRelay204.Wire wire;
    private Inbound inbound;
    private KeyPair identity;
    private byte[] me,joinedHost;
    private boolean hosting;
    private GameRelay204.Server serving;
    private long time,nextHelpers;
    interface Inbound {void packet(InetSocketAddress source,byte[] raw) throws Exception;}
    private static final class Peer {
        final byte[] id,host;final List<InetSocketAddress> candidates=new ArrayList<>();
        final Map<String,InetSocketAddress> helpers=new LinkedHashMap<>();
        final Map<String,GameRelay204.Client> clients=new LinkedHashMap<>();
        final GameRelay204.Budget checkBudget=new GameRelay204.Budget();
        byte[] nonce;InetSocketAddress direct,fallback;GameRelay204.Client via;
        long pendingSince,nonceUntil,directAt,viaAt,nextProbe,lastProbe,lastActivity;
        boolean member;
        Peer(byte[] host,byte[] id,long now){this.host=host.clone();this.id=id.clone();pendingSince=lastActivity=now;}
    }
    InternetRoutes204(Directory204 directory,InetSocketAddress relay,String credential){
        this.directory=directory;this.relay=relay;
        if(relay!=null){
            if(!valid(relay))throw new IllegalArgumentException("Invalid game relay address");
            String[] p=credential==null?new String[0]:credential.trim().split("\\.",-1);
            if(p.length!=2)throw new IllegalArgumentException("Use the relay credential supplied by its operator");
            relayId=GameRelay204.unhex(p[0]);access=GameRelay204.unhex(p[1]);
        }else{relayId=null;access=null;}
    }
    @Override public void attach(InternetRoom204 r){
        setup(r.identity(),r.hosting(),r::raw,r::inbound,RoomWire198.now());
        if(directory!=null)directory.attach(r::raw,r::localAddress);
    }
    void setup(KeyPair identity,boolean host,GameRelay204.Wire wire,Inbound inbound,long now){
        this.identity=identity;this.hosting=host;this.wire=wire;this.inbound=inbound;this.time=now;
        try{
            me=GameRelay204.fp(identity);
            serving=new GameRelay204.Server(identity,null,wire,(scope,from,to,src)->
                !hosting&&joinedHost!=null&&GameRelay204.eq(joinedHost,scope));
        }catch(Exception e){throw new IllegalStateException("Could not initialize room routing",e);}
    }
    static boolean valid(InetSocketAddress a){
        if(a==null||a.isUnresolved()||a.getPort()<1)return false;
        InetAddress ip=a.getAddress();byte[] raw=ip.getAddress();
        return !ip.isAnyLocalAddress()&&!ip.isMulticastAddress()&&!ip.isLinkLocalAddress()&&
            !(raw.length==4&&((raw[0]&255)>=240||(raw[3]&255)==255));
    }
    private static boolean id(byte[] b){return b!=null&&b.length==32;}
    private static void addCandidate(Peer p,InetSocketAddress a){
        if(valid(a)&&!p.candidates.contains(a)&&p.candidates.size()<MAX_CANDIDATES)p.candidates.add(a);
    }
    /** Called only after a verified signed room announcement or targeted join interest. */
    void target(byte[] host,byte[] peer,List<InetSocketAddress> candidates,Map<String,InetSocketAddress> offered){
        if(me==null||!id(host)||!id(peer)||GameRelay204.eq(me,peer)||
           (hosting?!GameRelay204.eq(host,me):!GameRelay204.eq(host,peer)))return;
        String key=GameRelay204.hex(peer);Peer p=peers.get(key);
        if(p==null){
            if(peers.size()>=24)return;
            p=new Peer(host,peer,time);peers.put(key,p);
        }
        p.lastActivity=time;
        if(candidates!=null&&!candidates.isEmpty()){
            List<InetSocketAddress> fresh=new ArrayList<>();
            for(InetSocketAddress a:candidates)
                if(valid(a)&&!fresh.contains(a)&&fresh.size()<MAX_CANDIDATES)fresh.add(a);
            if(!fresh.isEmpty()&&!p.candidates.equals(fresh)){
                p.candidates.clear();p.candidates.addAll(fresh);p.nextProbe=Math.min(p.nextProbe,Math.max(time,p.lastProbe+650));
                if(p.fallback==null||(!direct(p)&&p.via==null))p.fallback=fresh.get(0);
            }
        }
        if(offered!=null){
            p.helpers.clear();
            for(Map.Entry<String,InetSocketAddress> e:offered.entrySet()){
                if(p.helpers.size()>=MAX_HELPERS)break;
                if(!valid(e.getValue())||!e.getKey().matches("(?i)[0-9a-f]{64}"))continue;
                String helper=e.getKey().toLowerCase(Locale.ROOT);
                if(!helper.equals(key)&&!helper.equals(GameRelay204.hex(me)))p.helpers.put(helper,e.getValue());
            }
        }
    }
    @Override public void connected(int peer,byte[] hash,InetSocketAddress endpoint){
        if(!id(hash)||me==null)return;
        if(!hosting){joinedHost=hash.clone();}
        String key=GameRelay204.hex(hash);
        if(!peers.containsKey(key))target(hosting?me:hash,hash,Collections.singletonList(endpoint),Collections.emptyMap());
        Peer p=peers.get(key);
        if(p==null)return;p.member=true;p.lastActivity=time;
        if(p.via==null&&valid(endpoint)){p.direct=endpoint;p.directAt=time;addCandidate(p,endpoint);}
        publishHelpers();
    }
    @Override public void disconnected(int peer,byte[] hash){
        if(!id(hash))return;
        String key=GameRelay204.hex(hash);peers.remove(key);
        for(Peer p:peers.values()){p.helpers.remove(key);GameRelay204.Client old=p.clients.remove(key);if(p.via==old)p.via=null;}
        if(!hosting){joinedHost=null;serving.clear();}
        publishHelpers();
    }
    private void publishHelpers(){
        if(!hosting)return;
        helpers.clear();
        for(Map.Entry<String,Peer> e:peers.entrySet()){
            Peer p=e.getValue();
            if(p.member&&direct(p)&&helpers.size()<MAX_HELPERS)helpers.put(e.getKey(),p.direct);
        }
        if(directory!=null)directory.setHelpers(helpers);
    }
    private boolean direct(Peer p){return p.direct!=null&&time-p.directAt<9000;}
    private byte[] control(int type,Peer p,byte[] nonce)throws Exception{
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();DataOutputStream o=new DataOutputStream(bytes);
        o.writeInt(PUNCH);o.writeByte(type);o.write(p.host);o.write(p.id);o.write(nonce);
        GameRelay204.blob(o,identity.getPublic().getEncoded());
        return GameRelay204.withSig(bytes.toByteArray(),identity);
    }
    // UDP sends can report a route failure immediately for one address family while
    // the other candidates and active game sessions on this socket remain usable.
    private boolean attempt(InetSocketAddress address,byte[] data){
        try{wire.send(address,data);return true;}
        catch(IOException unavailable){return false;}
    }
    private void probes(Peer p)throws Exception{
        p.lastProbe=time;
        p.nextProbe=time+(direct(p)?3000:p.member?1200:time-p.pendingSince<3500?650:3000);
        p.nonce=GameRelay204.random(16);p.nonceUntil=time+5000;
        byte[] probe=control(PROBE,p,p.nonce);
        LinkedHashSet<InetSocketAddress> to=new LinkedHashSet<>();
        if(p.direct!=null)to.add(p.direct);
        if(p.fallback!=null)to.add(p.fallback);
        to.addAll(p.candidates);
        for(InetSocketAddress a:to)attempt(a,probe);
    }
    private void punch(InetSocketAddress from,byte[] bytes)throws Exception{
        if(bytes.length<170||bytes.length>350||!checks.take(time,1,160))return;
        DataInputStream in=GameRelay204.stream(bytes);in.skipBytes(4);int type=in.readUnsignedByte();
        if(type!=PROBE&&type!=REPLY)return;
        byte[] host=GameRelay204.read(in,32),dest=GameRelay204.read(in,32),nonce=GameRelay204.read(in,16),key=GameRelay204.blob(in,120);
        if(!GameRelay204.eq(dest,me))return;
        Peer p=peers.get(GameRelay204.hex(GameRelay204.sha(key)));
        if(p==null||!GameRelay204.eq(p.host,host)||!p.checkBudget.take(time,1,16))return;
        if(type==REPLY&&(p.nonce==null||time>p.nonceUntil||!GameRelay204.eq(nonce,p.nonce)))return;
        if(!GameRelay204.signature(in,GameRelay204.pub(key),bytes))return;
        p.lastActivity=time;
        if(type==REPLY){
            boolean changed=!from.equals(p.direct);
            p.direct=from;p.directAt=time;p.via=null;addCandidate(p,from);
            if(changed)publishHelpers();
        }else{
            // An authenticated request can reveal a peer-reflexive NAT mapping.
            // Prove that the peer can receive there before choosing it for game data.
            if(p.candidates.size()<MAX_CANDIDATES&&!p.candidates.contains(from)&&!from.equals(p.direct)){
                addCandidate(p,from);p.nextProbe=Math.min(p.nextProbe,Math.max(time+100,p.lastProbe+650));
            }
            attempt(from,control(REPLY,p,nonce));
        }
    }
    private void client(Peer p,String id,InetSocketAddress addr,byte[] secret)throws Exception{
        if(!valid(addr)||id.equals(GameRelay204.hex(p.id))||id.equals(GameRelay204.hex(me)))return;
        GameRelay204.Client c=p.clients.get(id);
        if(c==null||!c.relay.equals(addr)){
            if(c==null&&p.clients.size()>=MAX_HELPERS+1)return;
            c=new GameRelay204.Client(addr,GameRelay204.unhex(id),secret,p.host,p.id,identity,wire);p.clients.put(id,c);
        }
        try{c.tick(time);}catch(IOException unavailable){/* Other helpers and peers may still be reachable. */}
    }
    @Override public void tick(long now)throws Exception{
        time=now;if(directory!=null)directory.tick(now);serving.expire(now);
        if(hosting&&now>=nextHelpers){publishHelpers();nextHelpers=now+3000;}
        for(Iterator<Peer> it=peers.values().iterator();it.hasNext();){
            Peer p=it.next();
            if(!p.member&&now-p.lastActivity>45000){it.remove();continue;}
            if(p.nextProbe<=now)probes(p);
            if(direct(p))continue;
            long elapsed=now-p.pendingSince;
            if(elapsed>=900){
                Map<String,InetSocketAddress> list=hosting?helpers:p.helpers;
                for(Map.Entry<String,InetSocketAddress> e:list.entrySet())client(p,e.getKey(),e.getValue(),null);
            }
            if(relay!=null&&elapsed>=2000 && (p.via==null||p.via.access!=null||time-p.viaAt>=5000))
                client(p,GameRelay204.hex(relayId),relay,access);
        }
        String next="";
        for(Peer p:peers.values()){
            next=describe(p);
            if(!direct(p))break;
        }
        status=next;
    }
    private String describe(Peer p){
        if(direct(p))return "Direct UDP";
        if(p.via!=null&&time-p.viaAt<5000)return p.via.access==null?"Participant relay":"Configured game relay";
        if(time-p.pendingSince<2100)return "Checking peer addresses";
        return relay==null?"No direct reply; waiting for a participant relay":"Waiting for an authorized relay route";
    }
    public String routeStatus(){return status;}
    @Override public boolean receive(InetSocketAddress from,byte[] bytes,long now)throws Exception{
        time=now;
        if(directory!=null&&directory.receive(from,bytes,now))return true;
        if(bytes.length<5||!valid(from))return false;
        int kind=GameRelay204.kind(bytes);
        if(kind==0&&java.nio.ByteBuffer.wrap(bytes).getInt()!=PUNCH)return false;
        try{
            if(kind==0){punch(from,bytes);return true;}
            if(kind==GameRelay204.HELLO||kind==GameRelay204.ALLOC||kind==GameRelay204.SEND||kind==GameRelay204.KEEP){
                if(!hosting&&joinedHost!=null)serving.receive(from,bytes,time);
                return true;
            }
            for(Peer p:peers.values()){
                for(GameRelay204.Client c:p.clients.values()){
                    if(!from.equals(c.relay))continue;
                    if(c.receive(bytes,time,data->{
                        if(data.length<5||data.length>GameRelay204.MAX_PAYLOAD||
                           java.nio.ByteBuffer.wrap(data).getInt()!=InternetRoom204.MAGIC||p.fallback==null)return;
                        p.via=c;p.viaAt=time;p.lastActivity=time;inbound.packet(p.fallback,data);
                    }))return true;
                }
            }
        }catch(IOException|GeneralSecurityException|IllegalArgumentException malformed){/* Ignore malformed or unauthorized route records. */}
        return true;
    }
    @Override public void send(byte[] peer,InetSocketAddress fallback,byte[] data)throws IOException{
        Peer p=id(peer)?peers.get(GameRelay204.hex(peer)):null;
        if(p==null){if(valid(fallback))attempt(fallback,data);return;}
        // Transport passes the last authenticated source after opening a sealed packet.
        // Re-probe a changed endpoint without overwriting the last working direct path.
        if(valid(fallback)){p.fallback=fallback;addCandidate(p,fallback);}
        try{
            InetSocketAddress failedDirect=null;
            if(direct(p)){
                if(attempt(p.direct,data))return;
                failedDirect=p.direct;p.direct=null;
            }
            GameRelay204.Client failedRelay=null;
            if(p.via!=null&&time-p.viaAt<5000&&p.via.lease!=null){
                try{p.via.send(data);return;}
                catch(IOException unavailable){failedRelay=p.via;p.via=null;}
            }
            if(p.fallback!=null&&!p.fallback.equals(failedDirect))attempt(p.fallback,data);
            for(GameRelay204.Client c:p.clients.values())if(c.lease!=null&&c!=failedRelay){
                try{c.send(data);}catch(IOException unavailable){/* Try the other authorized route. */}
            }
        }catch(GeneralSecurityException e){throw new IOException("Game route failed",e);}
        catch(Exception e){throw new IOException("Could not encode game relay record",e);}
    }
    @Override public void rebound()throws Exception{
        time=RoomWire198.now();if(directory!=null)directory.rebound();
        for(Peer p:peers.values()){
            p.direct=null;p.via=null;p.pendingSince=time;p.nextProbe=0;
            for(GameRelay204.Client c:p.clients.values())c.reset();
        }
        publishHelpers();
    }
    @Override public void close(){peers.clear();helpers.clear();if(serving!=null)serving.clear();joinedHost=null;}
}
