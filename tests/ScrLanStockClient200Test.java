package org.openbw.androidtest;

import java.io.File;
import java.net.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** An unmodified Windows host transcript drives the production UDP joiner and a real installed map.
 * Local Sync bytes are recorded reference inputs in this transport test. */
public final class ScrLanStockClient200Test implements ScrLanClient200.Listener {
    private final File map;
    private final Map<Integer,byte[]> hostTurns = new HashMap<>(), ownTurns = new HashMap<>();
    private final List<String> phases = new ArrayList<>();
    private int sent, applied;
    private final Set<Integer> countdown=new LinkedHashSet<>();
    private boolean namedRoster,readyMap,gameNames;
    private String reason;
    private final CountDownLatch ended = new CountDownLatch(1);
    private ScrLanClient200 client;
    private static void check(boolean condition, String detail) { if (!condition) throw new IllegalStateException(detail); }
    private ScrLanStockClient200Test(File map) { this.map = map; }
    public void status(String text) { phases.add(text); }
    public void gameNames202(String[] names) {
        gameNames=names.length==8 && "B".equals(names[0]) && "ReplayLocal".equals(names[1]);
    }
    public void lobby202(ScrLanPeer200.LobbyView view) {
        if(view.countdownSeconds>=0)countdown.add(view.countdownSeconds);
        if(view.localSlot<0)return;
        check(view.localSlot==1 && view.localPeer==1 && view.seats.length==8,"Windows player assignment");
        ScrLanPeer200.LobbySeat host=view.seats[0],own=view.seats[1];
        namedRoster|=host.host && host.name.equals("B") && host.type==2 && host.team==1 && host.race==0 &&
                own.local && own.name.equals("ReplayLocal") && own.type==2 && own.team==2 && own.race==1;
        readyMap|=own.mapReady && own.downloadPercent==100;
    }
    public void prepare(File path, int player, int[] races,long seed) {
        check(map.equals(path) && player == 1 && Arrays.equals(races,new int[]{0,1}) && seed == 0x6abcbee2L,"Native setup");
    }
    public byte[] localTurn(int update) {
        check(update == Math.max(1,sent),"Sync update cadence");
        int seq = 322 + sent++;
        return ownTurns.containsKey(seq) ? ownTurns.get(seq) : new byte[]{0x37,0,0,0,0,0,0};
    }
    public void turns(int sequence,byte[] host,byte[] own) {
        check(sequence == 321 + applied && Arrays.equals(hostTurns.get(sequence),host)
                && Arrays.equals(ownTurns.get(sequence),own),"Mismatched turn " + sequence);
        if (++applied == 35) client.close();
    }
    public void ended(String why) { reason=why;ended.countDown(); }

    private void run(Path trace) throws Exception {
        check(ScrLanClient200.wireName("12345678901234567890🎮!").equals("12345678901234567890🎮")
                && ScrLanClient200.wireName("123456789012345678901🎮").equals("123456789012345678901")
                && ScrLanClient200.wireName("가나다라마바사아자").equals("가나다라마바사아"),"UTF-8 player name boundary");
        final List<String[]> rows = new ArrayList<>();
        for (String line : Files.readAllLines(trace)) {
            String[] row = line.trim().split(" ");
            if (row.length != 3) continue;
            rows.add(row);
            ScrLanPeer200.Packet p = ScrLanPeer200.Packet.parse(ScrLanPeer200Test.hex(row[2]));
            if (p.channel == 2 && p.flags == 0) (row[1].equals("H") ? hostTurns : ownTurns).put(p.seq,p.payload);
        }
        Set<Integer> transmitted = new HashSet<>();
        boolean mapStatus=false,profile=false,join=false;
        try (DatagramSocket host = new DatagramSocket(0,InetAddress.getLoopbackAddress())) {
            host.setSoTimeout(3);
            client = new ScrLanClient200(host.getLocalAddress(),host.getLocalPort(),"ReplayLocal",map,this);
            client.start();
            try {
                byte[] data=new byte[2048];
                DatagramPacket in=new DatagramPacket(data,data.length);
                SocketAddress remote=null;
                long began=System.nanoTime(),lastArrival=began;
                int i=0;
                while (System.nanoTime()-began < TimeUnit.SECONDS.toNanos(33) && ended.getCount()!=0) {
                    try {
                        in.setLength(data.length);
                        host.receive(in);
                        if (remote==null) {remote=in.getSocketAddress();lastArrival=System.nanoTime();}
                        ScrLanPeer200.Proxy outer=ScrLanPeer200.Proxy.parse(Arrays.copyOf(data,in.getLength()));
                        if (!outer.isProbeAnswer()) {
                            ScrLanPeer200.Packet pkt=outer.packet();
                            if (pkt.channel==2 && pkt.flags==0 && pkt.payload.length>=7 && pkt.payload[0]==0x37) {
                                if (pkt.seq<=355) check(Arrays.equals(ownTurns.get(pkt.seq),pkt.payload),"UDP Sync turn " + pkt.seq);
                                transmitted.add(pkt.seq);
                            }
                            if (pkt.channel==2 && pkt.flags==0 && pkt.payload.length==364 && pkt.payload[0]==0x40) {
                                check(pkt.payload[9]==1 && pkt.payload[11]==5,"Join version");join=true;
                            }
                            if (pkt.channel==1 && pkt.flags==0 && pkt.payload.length==406 && pkt.payload[0]==0x3a) {
                                String name=new String(pkt.payload,206,11,"UTF-8");
                                check(name.equals("ReplayLocal"),"Actual local player name missing");profile=true;
                            }
                            if (pkt.channel==1 && pkt.flags==0 && pkt.payload.length==11 && pkt.payload[0]==0x4f) {
                                check(Arrays.equals(pkt.payload,ScrLanPeer200Test.hex("4f080000000001180b0100")),"Installed map response");
                                mapStatus=true;
                            }
                        }
                    } catch (SocketTimeoutException expected) { /* Time the next host send from the original trace. */ }
                    if (remote==null) continue;
                    long elapsed=TimeUnit.NANOSECONDS.toMillis(System.nanoTime()-lastArrival);
                    while (i<rows.size() && Integer.parseInt(rows.get(i)[0])<=elapsed) {
                        String[] row=rows.get(i++);
                        if (!row[1].equals("H")) continue;
                        ScrLanPeer200.Packet packet=ScrLanPeer200.Packet.parse(ScrLanPeer200Test.hex(row[2]));
                        byte[] wire=ScrLanPeer200.Proxy.data(packet,0x12345678L,0,new byte[0]);
                        host.send(new DatagramPacket(wire,wire.length,remote));
                    }
                }
            } finally { client.close(); }
        }
        check(ended.await(2,TimeUnit.SECONDS),"Client did not end");
        check(namedRoster && readyMap && gameNames && countdown.containsAll(Arrays.asList(5,4,3,2,1,0)),
                "Windows lobby state: namedRoster="+namedRoster+" gameNames="+gameNames+" ready="+readyMap+" countdown="+countdown);
        check(applied==35 && transmitted.contains(322) && transmitted.contains(355) && mapStatus && join && profile,
                "Production client stopped: " + reason + " frames=" + applied + ", issued=" + sent + " " + phases);
        System.out.println("PASS production joiner: original Windows host packets over UDP, named physical lobby seats, races, teams, map-ready, countdown 5 to 0, 34 game turns plus frame-zero warmup, both players' commands");
    }
    public static void main(String[] args) throws Exception { new ScrLanStockClient200Test(new File(args[1])).run(Paths.get(args[0])); }
}
