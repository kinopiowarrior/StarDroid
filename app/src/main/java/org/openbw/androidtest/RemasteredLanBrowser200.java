package org.openbw.androidtest;

import java.io.Closeable;
import java.io.IOException;
import java.net.DatagramPacket;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.InterfaceAddress;
import java.net.MulticastSocket;
import java.net.NetworkInterface;
import java.net.SocketTimeoutException;
import java.util.Collections;
import java.util.Map;
import java.util.concurrent.Executor;

/** Read-only DNS-SD browsing scoped to the same LAN chosen for the room picker. */
final class RemasteredLanBrowser200 implements Closeable {
    interface Binder {void bind(MulticastSocket socket)throws IOException;}
    interface Listener {void found(RemasteredMdns200.Room room);void lost(String id);default void ended(){}}
    private final InterfaceAddress local;
    private final Binder binder;
    private final Executor callbacks;
    private final Listener listener;
    private volatile boolean closed, refresh=true;
    private MulticastSocket socket;
    private volatile Map<String,RemasteredMdns200.Room> visible=Collections.emptyMap();
    private volatile long publishedAt;
    RemasteredLanBrowser200(InterfaceAddress local,Binder binder,Executor callbacks,Listener listener){
        this.local=local;this.binder=binder;this.callbacks=callbacks;this.listener=listener;
    }
    void start(){
        Thread thread=new Thread(this::browse,"StarDroid Remastered LAN");thread.setDaemon(true);thread.start();
    }
    void refresh(){refresh=true;}
    RemasteredMdns200.Room find(String id){
        return closed || now()-publishedAt>=RemasteredMdns200.LEASE_MS ? null : visible.get(id);
    }
    private static long now(){return System.nanoTime()/1000000L;}
    static boolean localPeer(InetAddress local,int prefix,InetAddress peer){
        if(!(local instanceof Inet4Address) || !(peer instanceof Inet4Address) || prefix<1 || prefix>32
           || peer.isAnyLocalAddress() || peer.isMulticastAddress())return false;
        byte[] a=local.getAddress(),b=peer.getAddress();
        for(int bit=0;bit<prefix;bit++)if(((a[bit/8]^b[bit/8])&(128>>(bit%8)))!=0)return false;
        return true;
    }
    private void browse(){
        RemasteredMdns200 browse=new RemasteredMdns200();
        try(MulticastSocket s=new MulticastSocket(null)){
            synchronized(this){if(closed)return;socket=s;}
            NetworkInterface nic=NetworkInterface.getByInetAddress(local.getAddress());
            if(nic==null)return;
            s.setReuseAddress(true);binder.bind(s);
            s.bind(new InetSocketAddress(RemasteredMdns200.PORT));s.setNetworkInterface(nic);
            s.setTimeToLive(255);s.setSoTimeout(400);
            InetAddress group=InetAddress.getByName("224.0.0.251");
            s.joinGroup(new InetSocketAddress(group,RemasteredMdns200.PORT),nic);
            byte[] buffer=new byte[RemasteredMdns200.MAX_PACKET+1];long next=0,delay=1000;
            while(!closed){
                long clock=now();
                if(refresh || clock>=next){
                    if(refresh){delay=1000;refresh=false;}
                    byte[] q=browse.query(clock);
                    s.send(new DatagramPacket(q,q.length,group,RemasteredMdns200.PORT));
                    next=clock+delay;delay=Math.min(15000,delay*2);
                }
                DatagramPacket packet=new DatagramPacket(buffer,buffer.length);
                try {
                    s.receive(packet);
                    if(packet.getPort()==RemasteredMdns200.PORT && localPeer(local.getAddress(),local.getNetworkPrefixLength(),packet.getAddress())){
                        try{browse.receive(buffer,packet.getLength(),packet.getAddress(),now());}
                        catch(IOException invalid){/* Ignore malformed or incomplete datagrams. */}
                    }
                } catch(SocketTimeoutException timeout){/* Expire rooms after a silent departure. */}
                publish(browse.rooms(now()));
            }
        }catch(IOException | SecurityException unavailable){/* StarDroid rooms use an independent transport. */}
        finally{publish(Collections.emptyMap());post(listener::ended);}
    }
    private void publish(Map<String,RemasteredMdns200.Room> next){
        Map<String,RemasteredMdns200.Room> previous=visible;visible=next;publishedAt=now();
        for(String id:previous.keySet())if(!next.containsKey(id))post(()->listener.lost(id));
        for(RemasteredMdns200.Room room:next.values()){
            RemasteredMdns200.Room old=previous.get(room.id);
            if(old==null || !old.sameAdvertisement(room))post(()->listener.found(room));
        }
    }
    private void post(Runnable callback){if(!closed)callbacks.execute(()->{if(!closed)callback.run();});}
    public synchronized void close(){
        closed=true;if(socket!=null)socket.close();visible=Collections.emptyMap();
    }
}
