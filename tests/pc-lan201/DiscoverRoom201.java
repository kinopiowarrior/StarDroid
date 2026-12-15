package org.openbw.androidtest;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.net.InetAddress;
import java.net.Inet4Address;
import java.net.InterfaceAddress;
import java.net.NetworkInterface;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.TimeUnit;

/** Runs the production Android room browser on host IPv4 interfaces. */
final class DiscoverRoom201 {
    static RemasteredMdns200.Room read(Path advertisement,int port)throws Exception {
        if(advertisement==null)return find(port);
        byte[] datagram=Files.readAllBytes(advertisement);
        RemasteredMdns200 parser=new RemasteredMdns200();
        parser.receive(datagram,datagram.length,InetAddress.getByName("127.0.0.1"),0);
        var rooms=parser.rooms(0);
        if(rooms.size()!=1)throw new IOException("Expected the live host's four-player advertisement");
        RemasteredMdns200.Room result=rooms.values().iterator().next();
        if(result.port!=port) throw new IOException("Advertised endpoint changed");
        return verify(result);
    }
    static RemasteredMdns200.Room find(int port) throws Exception {
        ArrayBlockingQueue<RemasteredMdns200.Room> matches = new ArrayBlockingQueue<>(8);
        List<RemasteredLanBrowser200> browsers = new ArrayList<>();
        try {
            for (NetworkInterface nic : Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!nic.isUp()) continue;
                for (InterfaceAddress local : nic.getInterfaceAddresses()) {
                    if (!(local.getAddress() instanceof Inet4Address)) continue;
                    RemasteredLanBrowser200 browser = new RemasteredLanBrowser200(local,s->{},Runnable::run,new RemasteredLanBrowser200.Listener(){
                        public void found(RemasteredMdns200.Room r) {
                            if(r.port==port && r.name.startsWith("PC201-")) matches.offer(r);
                        }
                        public void lost(String id) {}
                    });
                    browsers.add(browser);
                    browser.start();
                }
            }
            RemasteredMdns200.Room r=matches.poll(10,TimeUnit.SECONDS);
            if(r==null) throw new IOException("Independent host was absent from production mDNS browser");
            return verify(r);
        } finally {
            for(RemasteredLanBrowser200 browser:browsers) browser.close();
        }
    }
    private static RemasteredMdns200.Room verify(RemasteredMdns200.Room r){
        System.out.printf("DISCOVERED %s sdk=%d subtype=%d rate=%d speed=%d crc=%08x md5=%s%n",
            r.title(),r.sdkType,r.subtype,r.turnRate,r.speed,r.mapCrc,r.mapMd5);
        if(r.players!=1 || r.limit!=4 || r.mapFileSize!=77080 || r.mapCrc!=0x2676f27dL ||
            !r.mapMd5.equalsIgnoreCase("4aa2c23bf68d5d857082deb1a777a878")) throw new AssertionError("Advertised room identity");
        return r;
    }
    public static void main(String[] args)throws Exception {read(args.length>1?Path.of(args[1]):null,Integer.parseInt(args[0]));}
}
