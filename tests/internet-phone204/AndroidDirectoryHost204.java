package org.openbw.androidtest;

import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.SocketException;
import java.nio.ByteBuffer;
import java.net.InetSocketAddress;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.security.KeyPair;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

/** Independent Internet host and directory seed for the Android activity test. */
public final class AndroidDirectoryHost204 implements Directory204.Events, LanRoom198.Listener, RoomMatch.Link {
    private static final String HOST = "Internet204";
    private static final String MAP = "Opposing City States 98";

    private final BlockingQueue<Runnable> events = new LinkedBlockingQueue<>();
    private final Set<Integer> observers = new HashSet<>();
    private InternetRoom204 internet;
    private InternetRoutes204 routes;
    private Directory204 directory;
    private RoomMatch match;

    public void found(String id, String title) {}
    public void found(String id, String title, boolean observerOnly) {}
    public void lost(String id) {}

    public void interest(byte[] id, List<InetSocketAddress> candidates) {
        System.out.println("SIGNED_INTEREST " + Directory204.hex(id) + " candidateCount=" + candidates.size());
        routes.target(directory.fingerprint(), id, candidates, Collections.emptyMap());
    }

    public void status(String text) { System.out.println("NETWORK " + text); }
    public void failed(String error) { System.out.println("NETWORK_FAILED " + error); }

    public void connected(int id, String name) {
        System.out.println("SECURE_CONNECTED " + id + " " + name);
        match.connected(id, name);
    }

    public void disconnected(int id) {
        System.out.println("DISCONNECTED " + id);
        observers.remove(id);
        match.disconnected(id);
    }

    public void received(int id, byte[] bytes) {
        match.receive(id, bytes);
        int type;
        try {
            type = RoomProtocol.read(bytes).type;
        } catch (Exception invalid) {
            System.out.println("ROOM_PACKET_ERROR " + invalid.getMessage());
            return;
        }
        if (type == RoomProtocol.HELLO) {
            if (match.slotOf(id) < 0 && !match.observerRoster204().isEmpty()) observers.add(id);
            System.out.println("ROOM_HELLO playerCount=" + match.joined() + " observers=" + match.observerRoster204());
        }
        if (type == RoomProtocol.MAP_READY || type == RoomProtocol.READY) {
            System.out.println("READY_MESSAGE type=" + type + " " + match.status + " closed=" + match.closed);
        }
        if (type == RoomProtocol.CHAT) System.out.println("ROOM_CHAT " + match.chat);
    }

    public void send(int id, byte[] bytes) { internet.send(id, bytes); }
    public void drop(int id) { internet.drop(id); }
    public void close() { internet.close(); }

    private boolean readyToStart() {
        if (!match.ready) return false;
        for (int id : observers) if (!match.observerReady204(id)) return false;
        return true;
    }

    /** Test-only, bounded packet metadata. Keys, credentials and game payloads are never logged. */
    private static final class TraceSocket extends DatagramSocket {
        private int gameRecords = 120;
        private int routeRecords = 12;
        private int failedSends = 4;
        TraceSocket(int port) throws SocketException { super(new InetSocketAddress("127.0.0.1", port)); }
        private synchronized void log(String direction, DatagramPacket packet) {
            if (packet.getLength() < 6) return;
            ByteBuffer header = ByteBuffer.wrap(packet.getData(), packet.getOffset(), packet.getLength());
            int magic = header.getInt();
            int version = header.get() & 255, type = header.get() & 255;
            if (magic == Directory204.MAGIC) return;
            if (magic == InternetRoom204.MAGIC) {
                if (gameRecords <= 0) return;
                --gameRecords;
            } else {
                if (routeRecords <= 0) return;
                --routeRecords;
            }
            System.out.println("WIRE " + direction + " " + Integer.toHexString(magic) + " v=" + version +
                    " type=" + type + " endpoint=" + packet.getSocketAddress() + " size=" + packet.getLength());
        }
        @Override public void send(DatagramPacket packet) throws IOException {
            log("send", packet);
            try {
                super.send(packet);
            } catch (IOException failed) {
                if (failedSends > 0) {
                    --failedSends;
                    System.out.println("WIRE send failed " + packet.getSocketAddress() + " " + failed.getMessage());
                }
                throw failed;
            }
        }
        @Override public void receive(DatagramPacket packet) throws IOException { super.receive(packet); log("recv", packet); }
    }

    private void start(String[] args) throws Exception {
        if (args.length != 4) throw new IllegalArgumentException("Expected NATIVE_DRIVER CORE_DIR MAP_ARCHIVE EXTRACTED_CHK");
        KeyPair keys = RoomWire198.identity();
        directory = new Directory204(keys, RoomProtocol.BUILD, Collections.emptyList(), true, true, this);
        routes = new InternetRoutes204(directory, null, "");
        internet = new InternetRoom204(true, HOST, "", keys, events::add, this, routes);
        NativeHostEngine204 engine = new NativeHostEngine204(args[0], args[1], args[2]);
        Runtime.getRuntime().addShutdownHook(new Thread(engine::close));
        match = new RoomMatch(true, 1, HOST, engine, this, null, RoomWire198::now);

        MatchSetup setup = new MatchSetup(true);
        setup.starts = 4;
        Arrays.fill(setup.controllers, 0);
        setup.controllers[0] = setup.controllers[1] = 1;
        setup.races[0] = 1;
        setup.races[1] = 0;
        Path scenario = Paths.get(args[3]).toAbsolutePath();
        if (Files.deleteIfExists(scenario.getParent().resolve("observer-only"))) setup.controllers[1] = 2;
        match.hostSettings(setup, null);
        match.allowObservers204(true);
        match.hostMap(Files.readAllBytes(scenario), MAP, true);
        int port = Integer.getInteger("stardroid.test.port", 49387);
        internet.start(new TraceSocket(port));
        int lastJoined = -1;
        int lastCapacity = -1;
        boolean lastOpen = false;
        System.out.println("HOST_AD port=" + port);

        boolean starting = false;
        boolean paused = false;
        long last = RoomWire198.now();
        Path controls = scenario.getParent();
        while (!Thread.currentThread().isInterrupted()) {
            Runnable event = events.poll(20, TimeUnit.MILLISECONDS);
            if (event != null) event.run();
            if (Files.deleteIfExists(controls.resolve("start-match"))) {
                starting = true;
                if (match.joined() == 1) match.setSlot(1, 2);
                System.out.println("START_REQUEST playerCount=" + match.joined() + " observers=" + match.observerRoster204());
            }
            if (starting && readyToStart()) {
                match.start();
                starting = false;
            }
            if (Files.deleteIfExists(controls.resolve("pause-match"))) {
                paused = true;
                System.out.println("MATCH_PAUSE");
            }
            if (Files.deleteIfExists(controls.resolve("resume-match"))) {
                paused = false;
                System.out.println("MATCH_RESUME");
            }
            int occupied = match.joined();
            int capacity = match.humans();
            boolean accepting = match.acceptingJoins204();
            if (occupied != lastJoined || capacity != lastCapacity || accepting != lastOpen) {
                internet.lobby(MAP, occupied, capacity, accepting);
                internet.post(() -> directory.lobby(HOST, MAP, occupied, capacity, accepting, false));
                System.out.println("ROOM_AD humanSeats=" + occupied + "/" + capacity + " open=" + accepting);
                lastJoined = occupied;
                lastCapacity = capacity;
                lastOpen = accepting;
            }
            long now = RoomWire198.now();
            match.pulse(paused);
            match.tick(now - last);
            last = now;
        }
    }

    public static void main(String[] args) throws Exception { new AndroidDirectoryHost204().start(args); }
}
