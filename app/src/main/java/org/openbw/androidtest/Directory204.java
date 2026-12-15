package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.math.BigInteger;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.interfaces.ECPublicKey;
import java.security.spec.X509EncodedKeySpec;
import java.util.*;

/** StarDroid room directory. Every node can discover, advertise and exchange verified records. */
final class Directory204 {
    static final int PORT=49387, MAGIC=0x53444434;
    private static final int VERSION=1, HELLO=1, ACK=2, PROOF=3, AD=4, INTEREST=5, INTRO=6;
    private static final long LIFE=45000, INTERVAL=10000;
    private static final int MAX_WIRE=1180, LIMIT=64, LINKS=12, FANOUT=4;
    private static final BigInteger P256_ORDER=new BigInteger("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551",16);
    interface Wire { void send(InetSocketAddress to,byte[] data) throws IOException; InetSocketAddress local(); }
    interface Events {
        void found(String id,String label);
        default void found(String id,String label,boolean observerOnly){found(id,label);}
        void lost(String id);
        void interest(byte[] guest,List<InetSocketAddress> candidates);
    }
    interface Clock { long wall(); }
    static final class Ad {
        final byte[] id; final List<InetSocketAddress> candidates;
        final Map<String,InetSocketAddress> helpers; final String label,title;
        final boolean protectedRoom; final long session;
        Ad(byte[] id,List<InetSocketAddress> candidates,Map<String,InetSocketAddress> helpers,
           String label,String title,boolean protectedRoom,long session){
            this.id=id;this.candidates=Collections.unmodifiableList(candidates);this.helpers=Collections.unmodifiableMap(helpers);
            this.label=label;this.title=title;this.protectedRoom=protectedRoom;this.session=session;
        }
        String roomId(){return "inet/"+hex(id);}
    }
    private static final class Record {
        Ad ad; byte[] bytes; long sequence,expires; InetSocketAddress from;
    }
    private static final class Link {
        byte[] id; long lastSeen,nextIntro; boolean serves; int cursor;
    }
    private static final class Pending {
        long nonce,expires;byte[] pin;
        Pending(long nonce,long expires,byte[] pin){this.nonce=nonce;this.expires=expires;this.pin=pin;}
    }
    private static final class Frame {
        int kind;byte[] id,bytes;long issued,nonce;DataInputStream body;
    }
    private static final class Budget {
        double credit;long last;final int rate,burst;
        Budget(int rate,int burst){this.rate=rate;this.burst=burst;credit=burst;}
        boolean take(long now){credit=Math.min(burst,credit+Math.max(0L,now-last)*rate/1000.0);last=now;if(credit<1)return false;credit--;return true;}
    }
    private interface Body { void write(DataOutputStream out) throws IOException; }
    private final KeyPair keys;private final byte[] me;private final int build;
    private final List<InetSocketAddress> seeds; private final boolean serves,hosting;private final Events events;
    private final Clock clock;private final SecureRandom random=new SecureRandom();private final long session=random.nextLong();
    private final Map<InetSocketAddress,Link> links=new LinkedHashMap<>();
    private final Map<InetSocketAddress,Pending> pending=new LinkedHashMap<>(),challenges=new LinkedHashMap<>();
    private final Map<InetSocketAddress,Long> tried=new LinkedHashMap<>();
    private final Map<String,Record> records=new LinkedHashMap<>();
    private final Map<String,Long> seenInterest=new LinkedHashMap<>();
    private final Map<InetAddress,Budget> sources=new LinkedHashMap<>();
    private final Budget verifyBudget=new Budget(100,100),sendBudget=new Budget(80,100);
    private final Map<String,InetSocketAddress> helpers=new LinkedHashMap<>();
    private final LinkedHashSet<InetSocketAddress> observed=new LinkedHashSet<>();
    private Wire wire;private long nextPulse,nextAd,lastSequence;private boolean available,locked;
    private String name="",map="";private int seats,capacity;private byte[] currentAd;private long currentExpires;

    Directory204(KeyPair keys,int build,Collection<InetSocketAddress> seeds,boolean serves,boolean hosting,Events events) throws GeneralSecurityException {
        this(keys,build,seeds,serves,hosting,events,System::currentTimeMillis);
    }
    Directory204(KeyPair keys,int build,Collection<InetSocketAddress> seeds,boolean serves,boolean hosting,Events events,Clock clock) throws GeneralSecurityException {
        this.keys=keys;me=digest(keys.getPublic().getEncoded());this.build=build;
        this.seeds=new ArrayList<>();for(InetSocketAddress a:seeds)if(valid(a)&&!this.seeds.contains(a)&&this.seeds.size()<8)this.seeds.add(a);
        this.serves=serves;this.hosting=hosting;this.events=events;this.clock=clock;
    }
    void attach(Wire wire){this.wire=wire;nextPulse=nextAd=0;}
    interface Sender {void send(InetSocketAddress to,byte[] data)throws IOException;}
    interface Address {InetSocketAddress local();}
    void attach(Sender sender,Address address){attach(new Wire(){
        public void send(InetSocketAddress a,byte[] b)throws IOException{sender.send(a,b);}
        public InetSocketAddress local(){return address.local();}
    });}
    void rebound(){observed.clear();pending.clear();challenges.clear();tried.clear();nextAd=nextPulse=0;}
    void refresh(){nextPulse=0;}
    void lobby(String player,String map,int seats,int capacity,boolean open,boolean locked){
        String n=clean(player,48),m=clean(map,96);int s=Math.min(16,Math.max(0,seats)),c=Math.min(16,Math.max(1,capacity));
        if(!n.equals(name)||!m.equals(this.map)||s!=this.seats||c!=this.capacity||available!=open||this.locked!=locked){
            this.name=n;this.map=m;this.seats=s;this.capacity=c;this.available=open;this.locked=locked;nextAd=0;
        }
    }
    void setHelpers(Map<String,InetSocketAddress> entries){
        Map<String,InetSocketAddress> copy=new LinkedHashMap<>();
        for(Map.Entry<String,InetSocketAddress> h:entries.entrySet()){
            if(copy.size()>=3)break;
            if(h.getKey().matches("(?i)[0-9a-f]{64}")&&valid(h.getValue()))copy.put(h.getKey().toLowerCase(Locale.ROOT),h.getValue());
        }
        if(!helpers.equals(copy)){helpers.clear();helpers.putAll(copy);nextAd=0;}
    }
    Ad find(String id){Record r=records.get(id);return r!=null&&r.expires>=clock.wall()?r.ad:null;}
    byte[] fingerprint(){return me.clone();}
    private static String clean(String raw,int max){
        if(raw==null)return "";String s=raw.replaceAll("[\\p{Cc}\\p{Cf}]"," ").trim();if(s.length()>max)s=s.substring(0,max);
        while(s.getBytes(StandardCharsets.UTF_8).length>max)s=s.substring(0,s.length()-1);
        return s;
    }
    static String hex(byte[] bytes){char[] h="0123456789abcdef".toCharArray(),out=new char[bytes.length*2];for(int i=0;i<bytes.length;i++){out[i*2]=h[(bytes[i]&255)>>>4];out[i*2+1]=h[bytes[i]&15];}return new String(out);}
    private static byte[] unhex(String s){byte[] b=new byte[s.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);return b;}
    private static byte[] digest(byte[] bytes)throws GeneralSecurityException{return MessageDigest.getInstance("SHA-256").digest(bytes);}
    static boolean valid(InetSocketAddress addr){return addr!=null&&!addr.isUnresolved()&&addr.getPort()>0&&!addr.getAddress().isMulticastAddress()&&!addr.getAddress().isAnyLocalAddress()&&!addr.getAddress().isLinkLocalAddress()&&!addr.getAddress().getHostAddress().equals("255.255.255.255");}
    private static void writeAddress(DataOutputStream out,InetSocketAddress a)throws IOException{
        if(!valid(a))throw new IOException("Invalid directory endpoint");byte[] b=a.getAddress().getAddress();
        out.writeByte(b.length);out.write(b);out.writeShort(a.getPort());
    }
    private static InetSocketAddress readAddress(DataInputStream in)throws IOException{
        int n=in.readUnsignedByte();if(n!=4&&n!=16)throw new IOException("Address size");
        byte[] raw=new byte[n];in.readFully(raw);InetSocketAddress a=new InetSocketAddress(InetAddress.getByAddress(raw),in.readUnsignedShort());
        if(!valid(a))throw new IOException("Endpoint");return a;
    }
    private List<InetSocketAddress> candidates(){
        LinkedHashSet<InetSocketAddress> result=new LinkedHashSet<>(observed);
        InetSocketAddress local=wire==null?null:wire.local();if(valid(local))result.add(local);
        if(local!=null&&local.getPort()>0&&local.getAddress().isAnyLocalAddress())try{
            Enumeration<NetworkInterface> interfaces=NetworkInterface.getNetworkInterfaces();
            while(interfaces!=null&&interfaces.hasMoreElements()&&result.size()<4){
                NetworkInterface nic=interfaces.nextElement();if(!nic.isUp()||nic.isLoopback())continue;
                for(Enumeration<InetAddress> a=nic.getInetAddresses();a.hasMoreElements()&&result.size()<4;){
                    InetSocketAddress ep=new InetSocketAddress(a.nextElement(),local.getPort());if(valid(ep))result.add(ep);
                }
            }
        }catch(SocketException ignored){}
        return new ArrayList<>(result);
    }
    private void writeCandidates(DataOutputStream d)throws IOException{
        List<InetSocketAddress> list=candidates();int n=Math.min(4,list.size());d.writeByte(n);
        for(int i=0;i<n;i++)writeAddress(d,list.get(i));
    }
    private static List<InetSocketAddress> readCandidates(DataInputStream in,InetSocketAddress source)throws IOException{
        int count=in.readUnsignedByte();if(count>4)throw new IOException("Too many candidates");List<InetSocketAddress> list=new ArrayList<>();
        for(int i=0;i<count;i++){InetSocketAddress ep=readAddress(in);if(!ep.getAddress().isLoopbackAddress()||source.getAddress().isLoopbackAddress())if(!list.contains(ep))list.add(ep);}
        return list;
    }
    private static void text(DataOutputStream d,String s)throws IOException{byte[] b=s.getBytes(StandardCharsets.UTF_8);d.writeByte(b.length);d.write(b);}
    private static String text(DataInputStream d,int max)throws IOException{
        int n=d.readUnsignedByte();if(n>max)throw new IOException("Text limit");byte[] b=new byte[n];d.readFully(b);
        String s=StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(b)).toString();
        if(!clean(s,max).equals(s))throw new IOException("Invalid text");return s;
    }
    private byte[] signed(int kind,Body body)throws IOException,GeneralSecurityException{
        ByteArrayOutputStream raw=new ByteArrayOutputStream();DataOutputStream d=new DataOutputStream(raw);
        d.writeInt(MAGIC);d.writeByte(VERSION);d.writeByte(kind);d.writeInt(build);d.writeLong(clock.wall());d.writeLong(random.nextLong());
        byte[] pub=keys.getPublic().getEncoded();d.writeByte(pub.length);d.write(pub);body.write(d);
        Signature signature=Signature.getInstance("SHA256withECDSA");signature.initSign(keys.getPrivate());signature.update(raw.toByteArray());
        byte[] sig=signature.sign();d.write(sig);d.writeByte(sig.length);
        byte[] result=raw.toByteArray();if(result.length>MAX_WIRE)throw new IOException("Directory packet too large");return result;
    }
    private Frame decode(byte[] data,long wall)throws IOException,GeneralSecurityException{
        int sigLen=data[data.length-1]&255,limit=data.length-1-sigLen;
        if(sigLen<8||sigLen>72||limit<90)throw new IOException("Directory signature");
        DataInputStream d=new DataInputStream(new ByteArrayInputStream(data,0,limit));
        if(d.readInt()!=MAGIC||d.readUnsignedByte()!=VERSION)throw new IOException("Directory version");
        Frame f=new Frame();f.kind=d.readUnsignedByte();if(f.kind<HELLO||f.kind>INTRO||d.readInt()!=build)throw new IOException("Directory topic");
        f.issued=d.readLong();if(f.issued<wall-LIFE||f.issued>wall+7500)throw new IOException("Expired directory packet");
        f.nonce=d.readLong();int n=d.readUnsignedByte();if(n!=91)throw new IOException("Invalid public key size");
        byte[] pub=new byte[n];d.readFully(pub);PublicKey key=KeyFactory.getInstance("EC").generatePublic(new X509EncodedKeySpec(pub));
        if(!(key instanceof ECPublicKey)||!Arrays.equals(pub,key.getEncoded())||!P256_ORDER.equals(((ECPublicKey)key).getParams().getOrder()))throw new IOException("Invalid directory key");
        Signature s=Signature.getInstance("SHA256withECDSA");s.initVerify(key);s.update(data,0,limit);if(!s.verify(data,limit,sigLen))throw new IOException("Invalid signature");
        f.id=digest(pub);f.body=d;f.bytes=data;return f;
    }
    private boolean send(InetSocketAddress to,byte[] bytes,long now){
        if(wire==null||!valid(to)||!sendBudget.take(now))return false;
        try{wire.send(to,bytes);return true;}
        catch(IOException unavailable){return false;}
    }
    private void greet(InetSocketAddress to,byte[] expected,long now)throws IOException,GeneralSecurityException{
        if(!valid(to)||pending.size()>=32||pending.containsKey(to))return;
        long nonce=random.nextLong();pending.put(to,new Pending(nonce,now+8000,expected));
        send(to,signed(HELLO,o->{o.writeLong(nonce);o.writeBoolean(serves);o.write(new byte[32]);}),now);
    }
    private void connected(InetSocketAddress from,byte[] id,boolean serves,long now){
        Link l=links.get(from);if(l==null){if(links.size()>=LINKS)return;l=new Link();links.put(from,l);}
        l.id=id;l.serves=serves;l.lastSeen=now;
    }
    private void observed(InetSocketAddress a){
        if(observed.contains(a))return;if(observed.size()>=3)observed.remove(observed.iterator().next());observed.add(a);nextAd=0;
    }
    private void fanout(byte[] packet,InetSocketAddress except,long now)throws IOException{
        for(InetSocketAddress a:links.keySet())if(!a.equals(except))send(a,packet,now);
    }
    private void publish(long now)throws IOException,GeneralSecurityException{
        if(!hosting||name.isEmpty())return;
        long seq=lastSequence=Math.max(lastSequence+1,clock.wall());
        currentAd=signed(AD,d->{d.writeLong(session);d.writeLong(seq);d.writeBoolean(available);d.writeBoolean(locked);
            d.writeByte(seats);d.writeByte(capacity);text(d,name);text(d,map);writeCandidates(d);d.writeByte(helpers.size());
            for(Map.Entry<String,InetSocketAddress> entry:helpers.entrySet()){d.write(unhex(entry.getKey()));writeAddress(d,entry.getValue());}});
        currentExpires=clock.wall()+LIFE;fanout(currentAd,null,now);
    }
    void joinInterest(Ad ad)throws IOException{
        Record r=records.get(ad.roomId());if(r==null||r.ad!=ad||r.expires<clock.wall())throw new IOException("Internet room expired. Search again.");
        try{byte[] msg=signed(INTEREST,d->{d.write(ad.id);d.writeLong(ad.session);writeCandidates(d);});
            if(!send(r.from,msg,lastNow))throw new IOException("Directory route unavailable. Search again.");}
        catch(GeneralSecurityException e){throw new IOException("Could not sign join request",e);}
    }
    private long lastNow;
    void tick(long now){
        lastNow=now;if(wire==null)return;long wall=clock.wall();
        pending.values().removeIf(p->p.expires<=now);challenges.values().removeIf(p->p.expires<=now);
        tried.values().removeIf(t->t<=now);seenInterest.values().removeIf(t->t<=wall);
        links.values().removeIf(l->now-l.lastSeen>35000);sources.values().removeIf(b->now-b.last>60000);
        Iterator<Map.Entry<String,Record>> it=records.entrySet().iterator();
        while(it.hasNext()){Map.Entry<String,Record> r=it.next();if(r.getValue().expires<wall){boolean open=r.getValue().ad!=null;it.remove();if(open)events.lost(r.getKey());}}
        try{
            if(now>=nextAd){nextAd=now+INTERVAL;publish(now);}
            if(now<nextPulse)return;nextPulse=now+INTERVAL;
            LinkedHashSet<InetSocketAddress> peers=new LinkedHashSet<>(seeds);peers.addAll(links.keySet());
            for(InetSocketAddress p:peers){Link l=links.get(p);greet(p,l==null?null:l.id,now);}
            for(Map.Entry<InetSocketAddress,Link> p:links.entrySet())share(p.getKey(),p.getValue(),now);
        }catch(IOException|GeneralSecurityException ignored){/* A network change is retried on the next pulse. */}
    }
    private void share(InetSocketAddress to,Link link,long now)throws IOException,GeneralSecurityException{
        if(currentAd!=null&&currentExpires>clock.wall())send(to,currentAd,now);
        ArrayList<Record> rows=new ArrayList<>(records.values());
        for(int i=0;i<Math.min(FANOUT,rows.size());i++){
            Record r=rows.get(Math.floorMod(link.cursor++,rows.size()));if(!to.equals(r.from)&&r.expires>clock.wall())send(to,r.bytes,now);
        }
        if(now>=link.nextIntro){
            for(Map.Entry<InetSocketAddress,Link> peer:links.entrySet()){
                if(peer.getKey().equals(to)||!peer.getValue().serves)continue;
                // This endpoint proved control of the advertised key at this address and opted into introductions.
                send(to,signed(INTRO,d->{d.write(peer.getValue().id);writeAddress(d,peer.getKey());}),now);break;
            }
            link.nextIntro=now+30000;
        }
    }
    private void acceptAd(InetSocketAddress from,Frame f,long now)throws IOException{
        DataInputStream d=f.body;long epoch=d.readLong(),seq=d.readLong();boolean open=d.readBoolean(),locked=d.readBoolean();
        int seats=d.readUnsignedByte(),cap=d.readUnsignedByte();String player=text(d,48),map=text(d,96);
        if(cap<1||cap>16||seats>cap||seq<f.issued-LIFE||seq>f.issued+7500||player.isEmpty())return;
        List<InetSocketAddress> candidates=readCandidates(d,from);int count=d.readUnsignedByte();if(count>3)return;
        Map<String,InetSocketAddress> helpers=new LinkedHashMap<>();for(int i=0;i<count;i++){byte[] key=new byte[32];d.readFully(key);InetSocketAddress ep=readAddress(d);if(!ep.getAddress().isLoopbackAddress()||from.getAddress().isLoopbackAddress())helpers.put(hex(key),ep);}
        if(d.available()!=0||Arrays.equals(me,f.id))return;
        boolean origin=Arrays.equals(links.get(from).id,f.id);
        if(origin&&!candidates.contains(from))candidates.add(0,from);
        String key="inet/"+hex(f.id);Record r=records.get(key);
        if(r!=null&&r.sequence>=seq){if(origin&&r.sequence==seq){r.from=from;if(r.ad!=null&&!r.ad.candidates.contains(from)){List<InetSocketAddress> updated=new ArrayList<>(r.ad.candidates);updated.add(0,from);r.ad=new Ad(f.id,updated,helpers,r.ad.label,r.ad.title,r.ad.protectedRoom,r.ad.session);}}return;}
        if(r==null){if(records.size()>=LIMIT)return;r=new Record();records.put(key,r);}
        boolean wasOpen=r.ad!=null;r.sequence=seq;r.expires=f.issued+LIFE;r.from=from;r.bytes=f.bytes;
        String label=player+(map.isEmpty()?"":" · "+map)+" · "+seats+"/"+cap;
        if(open&&seats==cap)label+=" · Observers only";
        r.ad=open?new Ad(f.id,candidates,helpers,label,player,locked,epoch):null;
        if(r.ad!=null)events.found(key,label,seats==cap);else if(wasOpen)events.lost(key);
        fanout(f.bytes,from,now);
    }
    boolean receive(InetSocketAddress from,byte[] data,long now){
        lastNow=now;if(data==null||data.length<4||ByteBuffer.wrap(data).getInt()!=MAGIC)return false;
        if(wire==null||!valid(from)||data.length<120||data.length>MAX_WIRE)return true;
        Budget per=sources.get(from.getAddress());
        if(per==null){if(sources.size()>=128)return true;per=new Budget(24,36);sources.put(from.getAddress(),per);}
        if(!per.take(now)||!verifyBudget.take(now))return true;
        try{
            long wall=clock.wall();Frame f=decode(data,wall);DataInputStream d=f.body;if(Arrays.equals(me,f.id))return true;
            Link link=links.get(from);boolean direct=link!=null&&Arrays.equals(link.id,f.id);
            switch(f.kind){
            case HELLO:{
                long nonce=d.readLong();d.readBoolean();
                // Padding keeps an unverified-source challenge smaller than its request, including IPv6.
                if(d.available()!=32)return true;for(int i=0;i<32;i++)if(d.readByte()!=0)return true;
                if(challenges.size()>=32&&!challenges.containsKey(from))return true;
                long challenge=random.nextLong();challenges.put(from,new Pending(challenge,now+8000,f.id));
                send(from,signed(ACK,o->{o.writeLong(nonce);o.writeLong(challenge);o.writeBoolean(serves);writeAddress(o,from);}),now);break;}
            case ACK:{
                long nonce=d.readLong(),challenge=d.readLong();boolean serve=d.readBoolean();InetSocketAddress reported=readAddress(d);
                Pending p=pending.get(from);if(d.available()!=0||p==null||p.expires<now||p.nonce!=nonce||p.pin!=null&&!Arrays.equals(p.pin,f.id))return true;
                pending.remove(from);observed(reported);boolean fresh=!direct;connected(from,f.id,serve,now);
                send(from,signed(PROOF,o->{o.writeLong(challenge);o.writeBoolean(serves);writeAddress(o,from);}),now);
                if(fresh&&links.containsKey(from))share(from,links.get(from),now);break;}
            case PROOF:{
                long nonce=d.readLong();boolean serve=d.readBoolean();InetSocketAddress reported=readAddress(d);
                Pending p=challenges.get(from);if(d.available()!=0||p==null||p.expires<now||p.nonce!=nonce||!Arrays.equals(p.pin,f.id))return true;
                challenges.remove(from);observed(reported);boolean fresh=!direct;connected(from,f.id,serve,now);if(fresh&&links.containsKey(from))share(from,links.get(from),now);break;}
            case AD:if(link!=null)acceptAd(from,f,now);break;
            case INTRO:{
                if(!direct||links.size()>=LINKS)return true;byte[] id=new byte[32];d.readFully(id);InetSocketAddress ep=readAddress(d);
                if(d.available()!=0||Arrays.equals(me,id)||links.containsKey(ep)||ep.getAddress().isLoopbackAddress()&&!from.getAddress().isLoopbackAddress()||tried.containsKey(ep)||tried.size()>=32)return true;
                // Observed endpoints are introductions only; verify identity and return reachability before sending records.
                if(!from.getAddress().isSiteLocalAddress()&&!from.getAddress().isLoopbackAddress()&&ep.getAddress().isSiteLocalAddress())return true;
                tried.put(ep,now+60000);greet(ep,id,now);break;}
            case INTEREST:{
                if(link==null)return true;byte[] host=new byte[32];d.readFully(host);long target=d.readLong();List<InetSocketAddress> paths=readCandidates(d,from);
                if(d.available()!=0)return true;String dedup=hex(f.id)+"/"+f.nonce;if(seenInterest.containsKey(dedup)||seenInterest.size()>=256)return true;seenInterest.put(dedup,f.issued+LIFE);
                if(Arrays.equals(host,me)){if(hosting&&available&&target==session)events.interest(f.id,paths);}
                else {Record r=records.get("inet/"+hex(host));if(r!=null&&r.ad!=null&&r.ad.session==target&&!from.equals(r.from)&&links.containsKey(r.from))send(r.from,data,now);}
                break;}
            }
        }catch(IOException|GeneralSecurityException|IllegalArgumentException ignored){/* Invalid datagrams are discarded before delivery. */}
        return true;
    }
}
