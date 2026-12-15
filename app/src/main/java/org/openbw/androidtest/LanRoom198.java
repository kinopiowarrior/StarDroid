package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

/** IPv4 room queries and advertisements on one LAN. Game traffic uses ordered TCP. */
final class LanRoom198 implements Closeable {
    interface PasswordPrompt199 {void request(String id,String title,boolean retry);}
    interface Listener {
        void status(String text); void found(String id,String name); void lost(String id);
        default void found(String id,String name,boolean observerOnly){found(id,name);}
        void connected(int id,String name); void received(int id,byte[] data);
        void disconnected(int id); void failed(String reason);
    }
    static final int PORT = 49382, QUERY = 0x53445131, ADVERT = 0x53444131, EXPIRY = 6000;
    final boolean host;
    final InetAddress address, broadcast;
    final int prefix, discoveryPort;
    final String name, password;
    final Listener listener;
    final Executor callbacks;
    final RoomWire198.Admission joins = new RoomWire198.Admission();
    final RoomWire198.Budget replies = new RoomWire198.Budget(32,16,RoomWire198.now());
    final Semaphore handshakes = new Semaphore(4);
    final Map<Integer,LocalTransport.Pipe> links = new ConcurrentHashMap<>();
    final Set<Socket> pending = Collections.newSetFromMap(new ConcurrentHashMap<Socket,Boolean>());
    final Map<String,Entry> rooms = new ConcurrentHashMap<>();
    final AtomicInteger nextId = new AtomicInteger(1);
    final AtomicBoolean connecting = new AtomicBoolean();
    final long queryId = LocalTransport.RANDOM.nextLong();
    volatile boolean closed, accepting = true;
    volatile String mapName="";
    volatile int seats=1,capacity=8;
    synchronized void lobby(String map,int occupied,int total,boolean open){
        mapName=map==null?"":map;seats=occupied;capacity=total;accepting=open;
    }
    volatile InetAddress direct;
    volatile DatagramSocket discovery;
    volatile ServerSocket server;
    KeyPair key;
    static final class Entry {
        final InetAddress address; final int port,build; final byte[] identity; final String label,title;
        final long seen;
        Entry(InetAddress a,int p,int b,byte[] i,String l,long s) {
            this(a,p,b,i,l,s,l);
        }
        Entry(InetAddress a,int p,int b,byte[] i,String l,long s,String roomTitle){
            address=a; port=p; build=b; identity=i; label=l; seen=s;title=roomTitle;
        }
        String id() {return address.getHostAddress()+"/"+Base64.getUrlEncoder().withoutPadding().encodeToString(identity);}
    }
    LanRoom198(boolean host, InetAddress address, InetAddress broadcast, int prefix, int port,
               String name, String password, Executor callbacks, Listener listener) {
        this.host=host; this.address=address; this.broadcast=broadcast; this.prefix=prefix; this.discoveryPort=port;
        this.name=NearbyProtocol.name(name); this.password=password; this.callbacks=callbacks; this.listener=listener;
    }
    static void worker(Runnable action) {
        Thread t = new Thread(action,"StarDroid LAN"); t.setDaemon(true); t.start();
    }
    void event(Runnable action) {if(closed)return;callbacks.execute(()->{if(!closed)action.run();});}
    boolean local(InetAddress other) {
        byte[] a=address.getAddress(),b=other.getAddress();
        if(a.length!=4||b.length!=4||prefix<1||prefix>32||other.isMulticastAddress()||other.isAnyLocalAddress())return false;
        for(int bit=0;bit<prefix;bit++)if(((a[bit/8]^b[bit/8])&(128>>(bit%8)))!=0)return false;
        return true;
    }
    void start() {
        worker(()->{
            try {
                synchronized(this) {
                    if(closed)return;
                    if(host){key=RoomWire198.identity();server=new ServerSocket();server.bind(new InetSocketAddress(address,0),8);}
                    discovery=new DatagramSocket(null); discovery.setBroadcast(true);
                    // Hosts receive directed broadcasts on the interface subnet as well as unicast queries.
                    discovery.bind(new InetSocketAddress(host?null:address,host?discoveryPort:0));
                    discovery.setSoTimeout(300);
                }
                if(host)worker(this::acceptLoop);
                event(()->listener.status(host?"LAN room open on "+address.getHostAddress():"Searching this Wi-Fi LAN…"));
                runDiscovery();
            }catch(Exception e){event(()->listener.failed("LAN unavailable: "+e.getMessage()));}
        });
    }
    synchronized byte[] advert(long token) throws Exception {
        ByteArrayOutputStream bytes=new ByteArrayOutputStream(); DataOutputStream out=new DataOutputStream(bytes);
        out.writeInt(ADVERT);out.writeLong(token);out.writeInt(RoomProtocol.BUILD);out.writeShort(server.getLocalPort());
        out.write(RoomWire198.fingerprint(key.getPublic().getEncoded()));out.writeBoolean(!password.isEmpty());LocalTransport.text(out,name);
        LocalTransport.text(out,mapName.isEmpty()?name:mapName);out.writeByte(seats);out.writeByte(capacity);
        return bytes.toByteArray();
    }
    static byte[] query(long token) throws IOException {
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(bytes);
        out.writeInt(QUERY);out.writeLong(token);return bytes.toByteArray();
    }
    void send(DatagramSocket socket,byte[] data,InetAddress dest,int port) throws IOException {
        socket.send(new DatagramPacket(data,data.length,dest,port));
    }
    volatile boolean refresh = true;
    void refresh(){refresh=true;}
    void query(String ip) throws IOException {
        if(!ip.matches("[0-9]{1,3}(\\.[0-9]{1,3}){3}"))throw new IOException("Enter a local IPv4 address");
        String[] octets=ip.split("\\.");byte[] bytes=new byte[4];
        for(int i=0;i<4;i++){int n=Integer.parseInt(octets[i]);if(n>255)throw new IOException("Invalid IPv4 address");bytes[i]=(byte)n;}
        InetAddress dest=InetAddress.getByAddress(bytes);
        if(!local(dest))throw new IOException("The host must be on this LAN");
        direct=dest;refresh();
    }
    void expire(long now) {
        for(Entry e:rooms.values())if(now-e.seen>=EXPIRY&&rooms.remove(e.id(),e))event(()->listener.lost(e.id()));
    }
    private void runDiscovery() throws Exception {
        byte[] buffer=new byte[257];long queried=-2000;
        while(!closed) {
            long now=RoomWire198.now();
            if(!host&&(refresh||now-queried>=1500)) {
                refresh=false;queried=now;byte[] q=query(queryId);
                if(broadcast!=null)send(discovery,q,broadcast,discoveryPort);
                InetAddress target=direct;if(target!=null)send(discovery,q,target,discoveryPort);
                expire(now);
            }
            DatagramPacket packet=new DatagramPacket(buffer,buffer.length);
            try{discovery.receive(packet);}catch(SocketTimeoutException timeout){continue;}
            if(!local(packet.getAddress())||packet.getLength()>256)continue;
            try{
                DataInputStream in=new DataInputStream(new ByteArrayInputStream(buffer,0,packet.getLength()));int type=in.readInt();long token=in.readLong();
                if(host){
                    if(accepting&&type==QUERY&&in.available()==0&&replies.take(now))
                        send(discovery,advert(token),packet.getAddress(),packet.getPort());
                }else if(type==ADVERT&&token==queryId){
                    int build=in.readInt(),port=in.readUnsignedShort();if(build<=0||port==0)continue;
                    byte[] fp=new byte[32];in.readFully(fp);boolean locked=in.readBoolean();String owner=LocalTransport.text(in),map=LocalTransport.text(in);
                    int joined=in.readUnsignedByte(),limit=in.readUnsignedByte();
                    if(in.available()!=0||joined<1||joined>limit||limit>8)continue;
                    String label=owner+(map.equals(owner)?"":" · "+map)+" · "+joined+"/"+limit+(joined==limit?" · Observers only":"")+(locked?" · Password":"")+(build==RoomProtocol.BUILD?"":" · Incompatible build "+build);
                    Entry e=new Entry(packet.getAddress(),port,build,fp,label,now,map);String id=e.id();
                    if(rooms.size()>=64&&!rooms.containsKey(id))continue;
                    Entry previous=rooms.put(id,e);if(previous==null||!previous.label.equals(label))event(()->listener.found(id,label,joined==limit));
                }
            }catch(IOException malformed){/* Other datagrams on the discovery port do not create a room. */}
        }
    }
    private void acceptLoop(){
        try{while(!closed){
            Socket s=server.accept();
            if(!accepting||!local(s.getInetAddress())||links.size()>=RoomProtocol.MAX_GUESTS204||
                    !joins.allow(s.getInetAddress().getHostAddress(),RoomWire198.now())||!handshakes.tryAcquire()){s.close();continue;}
            pending.add(s);worker(()->{try{attach(s,nextId.getAndIncrement(),null,password);}catch(Exception e){closeSocket(s);}
                finally{pending.remove(s);handshakes.release();}});
        }}catch(IOException e){event(()->listener.failed("LAN room closed: "+e.getMessage()));}
    }
    void join(String id) {join(id,password,null);}
    void join(String id,String entered,PasswordPrompt199 prompt) {
        Entry room=rooms.get(id);
        if(host||closed)return;
        if(room==null||RoomWire198.now()-room.seen>=EXPIRY){
            event(()->listener.status("This room is no longer available. Search again."));return;
        }
        if(room.build!=RoomProtocol.BUILD){event(()->listener.status("Install the same StarDroid version on both devices"));return;}
        if(!connecting.compareAndSet(false,true))return;
        worker(()->{Socket s=new Socket();pending.add(s);try{
            s.bind(new InetSocketAddress(address,0));s.connect(new InetSocketAddress(room.address,room.port),4000);attach(s,0,room,entered);
        }catch(Exception e){
            closeSocket(s);connecting.set(false);
            if(prompt!=null&&e instanceof RoomWire198.PasswordRequest199){
                boolean retry=((RoomWire198.PasswordRequest199)e).retry;
                event(()->prompt.request(id,room.title,retry));
            }else event(()->listener.status("Could not join: "+e.getMessage()));
        }
        finally{pending.remove(s);}});
    }
    private void attach(Socket s,int id,Entry room,String entered) throws Exception {
        if(closed)throw new IOException("Room closed");
        s.setSoTimeout(5000);s.setTcpNoDelay(true);
        byte[] secret=RoomWire198.exchange(s.getInputStream(),s.getOutputStream(),host,
                host?key:RoomWire198.identity(),host?null:room.identity);
        byte[] admitted=RoomWire198.admit(s.getInputStream(),s.getOutputStream(),host,secret,entered);
        s.setSoTimeout(0);
        LocalTransport.Pipe pipe=new LocalTransport.Pipe(s.getInputStream(),s.getOutputStream(),s,admitted,host,callbacks,
            new LocalTransport.StreamListener(){
                public void frame(LocalTransport.Frame f){if(closed||!links.containsKey(id))return;
                    if(f.type!=LocalTransport.DATA){drop(id);listener.disconnected(id);return;}listener.received(id,f.data);}
                public void ended(){if(links.remove(id)!=null&&!closed){if(!host)connecting.set(false);listener.disconnected(id);}}
            });
        synchronized(this){if(closed||host&&links.size()>=RoomProtocol.MAX_GUESTS204){pipe.close();return;}links.put(id,pipe);}
        event(()->{if(!links.containsKey(id))return;listener.connected(id,host?"LAN player":room.label);pipe.start();});
    }
    void send(int id,byte[] data) {
        LocalTransport.Pipe pipe=links.get(id);if(pipe==null)return;
        try{pipe.send(new LocalTransport.Frame(LocalTransport.DATA,0,data));}
        catch(IOException e){drop(id);event(()->listener.disconnected(id));}
    }
    void drop(int id){LocalTransport.Pipe p=links.remove(id);if(p!=null)p.close();if(!host)connecting.set(false);}
    String diagnostics(){return "Wi-Fi LAN · "+links.size()+" TCP connections";}
    static void closeSocket(Closeable s){if(s!=null)try{s.close();}catch(IOException ignored){}}
    public synchronized void close(){
        closed=true;if(discovery!=null)discovery.close();closeSocket(server);
        for(Socket s:pending)closeSocket(s);for(int id:links.keySet())drop(id);
        rooms.clear();
    }
}
