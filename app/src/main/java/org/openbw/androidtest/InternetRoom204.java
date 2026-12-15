package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.security.*;
import java.util.*;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.Executor;
import java.util.concurrent.Semaphore;
import javax.crypto.Cipher;

/** An Internet socket carries room discovery, route negotiation and authenticated RoomMatch traffic. */
final class InternetRoom204 implements Closeable {
    interface Paths {
        default void attach(InternetRoom204 room) {}
        default boolean receive(InetSocketAddress from,byte[] packet,long now)throws Exception{return false;}
        void send(byte[] destination,InetSocketAddress fallback,byte[] datagram)throws IOException;
        default void tick(long now)throws Exception {}
        default void rebound()throws Exception {}
        default void connected(int peer,byte[] fingerprint,InetSocketAddress endpoint) {}
        default void disconnected(int peer,byte[] fingerprint) {}
        default String routeStatus(){return "";}
        default void close() {}
    }
    static final int MAGIC=0x53445255,VERSION=1,WIRE_MAX=1000;
    static final int KNOCK=1,COOKIE=2,HELLO=3,REPLY=4,SEALED=5;
    private static final int FINISH=1,VERDICT=2,GAME=3,ALIVE=4,BYE=5;
    private static final int WAIT_COOKIE=0,WAIT_REPLY=1,WAIT_FINISH=2,WAIT_VERDICT=3,READY=4,DENIED=5;
    private static final int ACCEPT=0,PASSWORD=1,WRONG=2,FULL=3;
    static final int TIMEOUT=20000, MAX_PEERS=15;
    private final boolean host;
    private final String name,password;
    private final KeyPair identity;
    private final byte[] fingerprint, cookieKey=LocalTransport.random(32);
    final Paths paths;
    private final Executor callbacks;
    private final LanRoom198.Listener listener;
    private final ArrayBlockingQueue<Runnable> queue=new ArrayBlockingQueue<>(1024);
    private final Semaphore callbackWindow=new Semaphore(256);
    private final RoomWire198.Admission admission=new RoomWire198.Admission();
    private final RoomWire198.Budget cookieBudget=new RoomWire198.Budget(32,16,RoomWire198.now());
    private final Map<Long,Peer> peers=new HashMap<>();
    private Peer guest;
    private int nextPeer=1;
    private final Set<DatagramSocket> pendingSockets=new HashSet<>();
    private volatile boolean closed,closing,accepting=true;
    private volatile DatagramSocket socket;
    private Thread io;

    private static final class Peer {
        long id,lastRx,lastTx,created,lastHandshake,txCounter,highest=-1,seenLo,seenHi;
        int stage,number,result; boolean notified;
        InetSocketAddress endpoint;
        String entered,title,displayId,remoteName;
        byte[] remoteId,initial,response,initialHash,challenge,cookie,transcript;
        KeyPair ephemeral; InternetIdentity204.Keys keys; InternetReliable204 data;
        LanRoom198.PasswordPrompt199 prompt;
        boolean seen(long value) {
            if(value<0)return true;
            if(value>highest)return false;
            long delta=highest-value;
            return delta>=128 || ((delta<64?seenLo:seenHi)&(1L<<(delta&63)))!=0;
        }
        void mark(long value){
            if(value<=highest){
                long d=highest-value;if(d<64)seenLo|=1L<<d;else seenHi|=1L<<(d-64);return;
            }
            long d=value-highest;
            if(highest<0||d>=128){seenLo=1;seenHi=0;}
            else if(d>=64){seenHi=seenLo<<(d-64);seenLo=1;}
            else {seenHi=seenHi<<d|seenLo>>>(64-d);seenLo=seenLo<<d|1;}
            highest=value;
        }
    }

    InternetRoom204(boolean host,String name,String password,KeyPair key,Executor callback,
                    LanRoom198.Listener events,Paths routes)throws GeneralSecurityException {
        this.host=host;this.name=NearbyProtocol.name(name);this.password=password==null?"":password;
        identity=key;fingerprint=InternetIdentity204.fingerprint(key.getPublic());callbacks=callback;listener=events;
        paths=routes==null?this::direct:routes;
    }
    private void direct(byte[] fingerprint,InetSocketAddress address,byte[] data)throws IOException {raw(address,data);}
    boolean hosting(){return host;}
    KeyPair identity(){return identity;}
    InetSocketAddress localAddress(){DatagramSocket s=socket;return s==null?null:(InetSocketAddress)s.getLocalSocketAddress();}
    void lobby(String map,int seats,int total,boolean open){accepting=open;}
    String diagnostics(){
        String status=paths.routeStatus();
        return "Internet · authenticated UDP"+(status.isEmpty()?"":" · "+status);
    }
    synchronized void start(DatagramSocket s)throws SocketException {
        if(closed||closing||io!=null){s.close();throw new SocketException("Internet session already started");}
        s.setSoTimeout(18);socket=s;
        io=new Thread(this::run,"StarDroid Internet room");io.setDaemon(true);io.start();
    }
    void post(Runnable task){
        if(!closed&&!closing&&!queue.offer(task))fail("Internet room cannot keep up");
    }
    private void event(Runnable task){if(!closed&&!closing)callbacks.execute(()->{if(!closed&&!closing)task.run();});}
    private void fail(String why){if(!closed){close();callbacks.execute(()->listener.failed(why));}}
    void networkLost(){post(()->{DatagramSocket old=socket;socket=null;if(old!=null)old.close();});}
    synchronized void replaceSocket(DatagramSocket replacement)throws SocketException {
        replacement.setSoTimeout(18);
        if(closed||closing){replacement.close();return;}
        pendingSockets.add(replacement);
        if(!queue.offer(()->{
            synchronized(this){pendingSockets.remove(replacement);if(closed||closing){replacement.close();return;}}
            DatagramSocket old=socket;socket=replacement;if(old!=null)old.close();
            try{
                paths.rebound();
                for(Peer p:peers.values()){
                    if(p.stage==READY){p.data.rebound();sealed(p,ALIVE,new byte[0]);}
                    else if(!host && p.stage==WAIT_REPLY){
                        // The old source-bound cookie cannot be reused on a new Android network.
                        p.stage=WAIT_COOKIE;p.cookie=null;p.lastHandshake=0;
                    }
                }
            }
            catch(Exception e){event(()->listener.status("Finding a new internet path"));}
        })){pendingSockets.remove(replacement);replacement.close();fail("Internet room cannot keep up");}
    }
    void raw(InetSocketAddress to,byte[] wire)throws IOException {
        if(to==null||to.isUnresolved()||to.getPort()==0||wire==null||wire.length<1||wire.length>4096)
            throw new IOException("Invalid internet route");
        DatagramSocket s=socket;
        // A transient Android network loss is handled by rebind and reliable retransmission.
        if(s==null||s.isClosed())return;
        try{s.send(new DatagramPacket(wire,wire.length,to));}catch(NoRouteToHostException|PortUnreachableException ignored){}
    }
    private void run(){
        byte[] b=new byte[4097];
        try{
            paths.attach(this);
            while(!closed&&!closing){
                Runnable action;int budget=64;
                while(budget-->0 && (action=queue.poll())!=null)action.run();
                DatagramSocket s=socket;
                if(s!=null&&!s.isClosed()){
                    DatagramPacket p=new DatagramPacket(b,b.length);
                    try{
                        s.receive(p);
                        if(p.getLength()<=4096){
                            byte[] wire=Arrays.copyOf(b,p.getLength());InetSocketAddress from=(InetSocketAddress)p.getSocketAddress();
                            try{
                                if(wire.length>=4&&ByteBuffer.wrap(wire).getInt()==MAGIC)inbound(from,wire);
                                else paths.receive(from,wire,RoomWire198.now());
                            }catch(IOException|GeneralSecurityException|IllegalArgumentException|java.nio.BufferUnderflowException ignored){/* Unknown or invalid datagram. */}
                        }
                    }catch(SocketTimeoutException ignored){}catch(SocketException e){
                        if(!closed&&s==socket){s.close();socket=null;event(()->listener.status("Waiting for internet network"));}
                    }
                }else Thread.sleep(16);
                long now=RoomWire198.now();
                try{paths.tick(now);}catch(IOException ignored){/* Keep active RoomMatch state through path discovery. */}
                for(Peer p:new ArrayList<>(peers.values())){
                    if(now-p.lastRx>(p.stage==DENIED?3500:TIMEOUT)){remove(p,"Internet peer timed out");continue;}
                    try{
                        if(p.stage==READY){
                            p.data.tick(now);
                            if(now-p.lastTx>=900)sealed(p,ALIVE,new byte[0]);
                        }else if(p.stage!=DENIED&&now-p.lastHandshake>=700)handshake(p,now);
                    }catch(IOException lostPath){/* Next tick retries from the same sequence. */}
                }
            }
        }catch(Exception e){if(!closed)fail("Internet room closed: "+e.getMessage());}
        finally{
            if(closing)for(Peer p:peers.values())if(p.stage==READY)try{sealed(p,BYE,new byte[0]);}catch(Exception ignored){}
            closed=true;
            DatagramSocket s=socket;if(s!=null)s.close();
            synchronized(this){for(DatagramSocket pending:pendingSockets)pending.close();pendingSockets.clear();}
            paths.close();queue.clear();peers.clear();
        }
    }
    void join(InetSocketAddress to,byte[] expected,String entered,LanRoom198.PasswordPrompt199 prompt,String displayId,String title){
        byte[] pin=expected==null?null:expected.clone();
        post(()->{
            if(host||guest!=null||pin==null||pin.length!=32||to==null||to.isUnresolved())return;
            try{
                long now=RoomWire198.now();Peer p=new Peer();
                p.id=LocalTransport.RANDOM.nextLong();p.number=0;p.created=p.lastRx=now;
                p.remoteId=pin;p.endpoint=to;p.entered=entered;p.prompt=prompt;p.title=title;p.displayId=displayId;
                p.ephemeral=RoomWire198.identity();p.challenge=LocalTransport.random(32);
                p.initial=signed(KNOCK,p.id,pin,p.ephemeral.getPublic(),p.challenge,null);
                p.initialHash=InternetIdentity204.hash(p.initial);guest=p;peers.put(p.id,p);
                try{handshake(p,now);}catch(IOException unavailable){/* Retry the first knock on the next interval. */}
            }catch(Exception e){
                if(guest!=null)remove(guest,"Could not start the encrypted internet connection");
                else event(()->listener.status("Could not start the encrypted internet connection"));
            }
        });
    }
    private byte[] signed(int role,long id,byte[] recipient,PublicKey ephemeral,byte[] nonce,byte[] previous)throws Exception {
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(bytes);
        out.writeByte(VERSION);out.writeByte(role);out.writeLong(id);out.write(recipient);
        if(previous!=null)out.write(previous);
        InternetIdentity204.field(out,identity.getPublic().getEncoded());InternetIdentity204.field(out,ephemeral.getEncoded());
        out.write(nonce);LocalTransport.text(out,name);
        byte[] body=bytes.toByteArray();InternetIdentity204.field(out,InternetIdentity204.sign(identity.getPrivate(),"handshake",body));
        return bytes.toByteArray();
    }
    private static final class IdentityMessage {PublicKey who,exchange;byte[] fp;String name;}
    private IdentityMessage readSigned(int role,long id,byte[] signed,byte[] previous)throws Exception {
        DataInputStream in=input(signed);
        if(in.readUnsignedByte()!=VERSION||in.readUnsignedByte()!=role||in.readLong()!=id||!MessageDigest.isEqual(read(in,32),fingerprint)
                ||previous!=null&&!MessageDigest.isEqual(read(in,32),previous))throw new IOException("Wrong room handshake");
        IdentityMessage m=new IdentityMessage();
        m.who=InternetIdentity204.publicKey(InternetIdentity204.field(in,128));m.fp=InternetIdentity204.fingerprint(m.who);
        m.exchange=InternetIdentity204.publicKey(InternetIdentity204.field(in,128));read(in,32);m.name=LocalTransport.text(in);
        int prefix=signed.length-in.available();byte[] sig=InternetIdentity204.field(in,90);
        if(in.available()!=0||!InternetIdentity204.verify(m.who,"handshake",Arrays.copyOf(signed,prefix),sig))
            throw new IOException("Invalid internet room signature");
        return m;
    }
    private byte[] cookie(InetSocketAddress ep,long sid,byte[] caller,long period)throws GeneralSecurityException{
        byte[] key=ByteBuffer.allocate(ep.getAddress().getAddress().length+4+8+32+8)
                .put(ep.getAddress().getAddress()).putInt(ep.getPort()).putLong(sid).put(caller).putLong(period).array();
        return LocalTransport.mac(cookieKey,key);
    }
    private static byte[] wire(int kind,long id,byte[]... items)throws IOException {
        ByteArrayOutputStream b=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(b);
        out.writeInt(MAGIC);out.writeByte(VERSION);out.writeByte(kind);out.writeLong(id);for(byte[] a:items)out.write(a);
        return b.toByteArray();
    }
    private static DataInputStream input(byte[] bytes){return new DataInputStream(new ByteArrayInputStream(bytes));}
    private static byte[] read(DataInputStream in,int n)throws IOException{if(in.available()<n)throw new EOFException();byte[] b=new byte[n];in.readFully(b);return b;}
    private void handshake(Peer p,long now)throws Exception{
        p.lastHandshake=now;
        switch(p.stage){
        case WAIT_COOKIE:paths.send(p.remoteId,p.endpoint,wire(KNOCK,p.id,fingerprint,p.remoteId));break;
        case WAIT_REPLY:paths.send(p.remoteId,p.endpoint,wire(HELLO,p.id,fingerprint,p.cookie,p.initial));break;
        case WAIT_FINISH:paths.send(p.remoteId,p.endpoint,wire(REPLY,p.id,p.response));break;
        case WAIT_VERDICT:
            byte[] proof=p.entered==null?new byte[32]:RoomWire198.proof(p.keys.proof,p.transcript,"guest",p.entered);
            sealed(p,FINISH,joinBytes(new byte[]{(byte)(p.entered==null?0:1)},proof));break;
        }
    }
    private static byte[] joinBytes(byte[] a,byte[] b){byte[] c=Arrays.copyOf(a,a.length+b.length);System.arraycopy(b,0,c,a.length,b.length);return c;}
    void inbound(InetSocketAddress from,byte[] bytes)throws Exception {
        if(bytes.length<14||bytes.length>WIRE_MAX)return;
        DataInputStream in=input(bytes);
        if(in.readInt()!=MAGIC||in.readUnsignedByte()!=VERSION)return;
        int type=in.readUnsignedByte();long id=in.readLong();long now=RoomWire198.now();
        Peer p=peers.get(id);
        if(host&&type==KNOCK){
            if(!accepting||in.available()!=64||!cookieBudget.take(now))return;
            byte[] caller=read(in,32);if(!MessageDigest.isEqual(read(in,32),fingerprint))return;
            paths.send(caller,from,wire(COOKIE,id,cookie(from,id,caller,now/15000)));
        }else if(!host&&p!=null&&type==COOKIE&&(p.stage==WAIT_COOKIE||p.stage==WAIT_REPLY)&&in.available()==32){
            // COOKIE never authorizes the endpoint or extends a pending join's deadline.
            p.cookie=read(in,32);p.stage=WAIT_REPLY;handshake(p,now);
        }else if(host&&type==HELLO){
            byte[] caller=read(in,32),token=read(in,32),initial=read(in,in.available());
            long period=now/15000;
            if(!MessageDigest.isEqual(token,cookie(from,id,caller,period))&&!MessageDigest.isEqual(token,cookie(from,id,caller,period-1)))return;
            if(p!=null){
                if(p.stage==WAIT_FINISH&&Arrays.equals(initial,p.initial)&&now-p.lastHandshake>=120)handshake(p,now);
                return;
            }
            if(!accepting||peers.size()>=MAX_PEERS+4||!admission.allow(from.getAddress().getHostAddress(),now))return;
            IdentityMessage m=readSigned(KNOCK,id,initial,null);
            if(!MessageDigest.isEqual(caller,m.fp)||MessageDigest.isEqual(caller,fingerprint))return;
            Peer q=new Peer();q.id=id;q.initial=initial;q.initialHash=InternetIdentity204.hash(initial);
            q.remoteId=m.fp;q.remoteName=m.name;q.endpoint=from;q.created=q.lastRx=now;q.stage=WAIT_FINISH;
            q.ephemeral=RoomWire198.identity();q.response=signed(REPLY,id,m.fp,q.ephemeral.getPublic(),LocalTransport.random(32),q.initialHash);
            q.transcript=InternetIdentity204.hash(q.initial,q.response);
            q.keys=new InternetIdentity204.Keys(q.ephemeral.getPrivate(),m.exchange,q.transcript,true);q.ephemeral=null;
            peers.put(id,q);handshake(q,now);
        }else if(!host&&type==REPLY&&p!=null&&p.stage==WAIT_REPLY){
            byte[] response=read(in,in.available());IdentityMessage m=readSigned(REPLY,id,response,p.initialHash);
            if(!MessageDigest.isEqual(p.remoteId,m.fp))return;
            p.remoteName=m.name;p.transcript=InternetIdentity204.hash(p.initial,response);
            p.keys=new InternetIdentity204.Keys(p.ephemeral.getPrivate(),m.exchange,p.transcript,false);
            p.ephemeral=null;p.stage=WAIT_VERDICT;p.lastRx=now;handshake(p,now);
        }else if(type==SEALED&&p!=null&&p.keys!=null){
            long counter=in.readLong();
            if(p.seen(counter))return;
            byte[] plain=InternetIdentity204.gcm(p.keys.rx,counter,Arrays.copyOf(bytes,22),read(in,in.available()),Cipher.DECRYPT_MODE);
            if(plain.length==0)return;
            boolean newest=counter>p.highest;p.mark(counter);p.lastRx=now;
            if(newest&&!p.endpoint.equals(from))p.endpoint=from;
            int kind=plain[0]&255;byte[] payload=Arrays.copyOfRange(plain,1,plain.length);
            if(host&&kind==FINISH&&payload.length==33){
                if(p.stage==WAIT_FINISH){
                    int mode=payload[0]&255;
                    if(mode>1)return;
                    if(!accepting||readyCount()>=MAX_PEERS||alreadyJoined(p.remoteId))p.result=FULL;
                    else if(mode==0&&!password.isEmpty())p.result=PASSWORD;
                    else if(mode==1&&!MessageDigest.isEqual(Arrays.copyOfRange(payload,1,33),RoomWire198.proof(p.keys.proof,p.transcript,"guest",password)))p.result=WRONG;
                    p.stage=p.result==ACCEPT?READY:DENIED;
                    if(p.stage==READY){
                        p.number=nextPeer++;
                        // A failed or lost verdict is retransmitted when the guest repeats FINISH.
                        // Configure the reliable receiver exactly once, even on a transient send error.
                        connected(p);
                    }
                    sealed(p,VERDICT,new byte[]{(byte)p.result});
                }else if(p.stage==READY||p.stage==DENIED)sealed(p,VERDICT,new byte[]{(byte)p.result});
            }else if(!host&&kind==VERDICT&&p.stage==WAIT_VERDICT&&payload.length==1){
                int result=payload[0]&255;
                if(result==ACCEPT){p.stage=READY;connected(p);}
                else {
                    peers.remove(id);guest=null;
                    if((result==PASSWORD||result==WRONG)&&p.prompt!=null)
                        event(()->p.prompt.request(p.displayId,p.title,result==WRONG));
                    else event(()->listener.status(result==FULL?"Internet room is full or is already playing":"Room password was not accepted"));
                }
            }else if(p.stage==READY){
                if(kind==GAME){
                    try{p.data.receive(payload);}
                    catch(Exception malformed){remove(p,"Invalid reliable internet game packet");}
                }
                else if(kind==BYE&&payload.length==0)remove(p,"Internet peer left");
            }
        }
    }
    private int readyCount(){int n=0;for(Peer p:peers.values())if(p.stage==READY)n++;return n;}
    private boolean alreadyJoined(byte[] id){for(Peer p:peers.values())if(p.stage==READY&&MessageDigest.isEqual(id,p.remoteId))return true;return false;}
    private void connected(Peer p){
        p.data=new InternetReliable204(bytes->sealed(p,GAME,bytes),bytes->{
            if(!callbackWindow.tryAcquire())throw new IOException("Internet room receiver cannot keep up");
            callbacks.execute(()->{try{if(!closed)listener.received(p.number,bytes);}finally{callbackWindow.release();}});
        });
        p.notified=true;paths.connected(p.number,p.remoteId.clone(),p.endpoint);event(()->listener.connected(p.number,p.remoteName));
    }
    private void sealed(Peer p,int type,byte[] data)throws Exception {
        if(p.txCounter==Long.MAX_VALUE)throw new IOException("Internet room key exhausted");
        long counter=p.txCounter++;
        byte[] header=wire(SEALED,p.id,ByteBuffer.allocate(8).putLong(counter).array());
        byte[] body=InternetIdentity204.gcm(p.keys.tx,counter,header,joinBytes(new byte[]{(byte)type},data),Cipher.ENCRYPT_MODE);
        paths.send(p.remoteId,p.endpoint,joinBytes(header,body));p.lastTx=RoomWire198.now();
    }
    void send(int peer,byte[] data){
        if(data==null||data.length>InternetReliable204.MAX_PACKET){drop(peer);return;}
        byte[] copy=data.clone();
        post(()->{Peer p=find(peer);if(p!=null)try{p.data.send(copy);}catch(IOException e){remove(p,e.getMessage());}});
    }
    private Peer find(int id){for(Peer p:peers.values())if(p.stage==READY&&p.number==id)return p;return null;}
    void drop(int peer){post(()->{Peer p=find(peer);if(p!=null){try{sealed(p,BYE,new byte[0]);}catch(Exception ignored){}remove(p,"Internet peer left");}});}
    private void remove(Peer p,String reason){
        if(peers.remove(p.id)==null)return;
        if(guest==p)guest=null;
        if(p.notified){paths.disconnected(p.number,p.remoteId.clone());event(()->listener.disconnected(p.number));}
        else if(!host){
            String path=paths.routeStatus();
            event(()->listener.status(path.isEmpty()?reason:reason+" · "+path));
        }
    }
    @Override public synchronized void close(){
        if(closed||closing)return;closing=true;
        if(io==null){closed=true;for(DatagramSocket pending:pendingSockets)pending.close();pendingSockets.clear();}
    }
}
