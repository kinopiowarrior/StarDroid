package org.openbw.androidtest;

import java.net.DatagramSocket;
import java.net.InetSocketAddress;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.security.KeyPair;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

/** Optional separate-process native guest for verifying the device fixture without a device. */
public final class NativeGuest204 implements Directory204.Events, LanRoom198.Listener, RoomMatch.Link {
    private final BlockingQueue<Runnable> callbacks = new LinkedBlockingQueue<>();
    private Directory204 directory;
    private InternetRoutes204 routes;
    private InternetRoom204 internet;
    private RoomMatch match;
    private volatile String failure;
    private boolean attempted;
    private boolean expectObserver;

    public void found(String id, String title) { found(id, title, false); }

    public void found(String id, String title, boolean observerOnly) {
        if (attempted) return;
        attempted = true;
        Directory204.Ad ad = directory.find(id);
        if (ad == null || observerOnly != expectObserver ||
                (expectObserver && !title.contains("1/1 · Observers only"))) {
            failure = "Unexpected directory seat availability: " + title;
            return;
        }
        System.out.println("FOUND_AD " + title + " observerOnly=" + observerOnly);
        try {
            routes.target(ad.id, ad.id, ad.candidates, ad.helpers);
            directory.joinInterest(ad);
            internet.join(ad.candidates.get(0), ad.id, null, null, id, ad.title);
        } catch (Exception error) {
            failure = error.toString();
        }
    }

    public void lost(String id) {}
    public void interest(byte[] id, List<InetSocketAddress> endpoints) {}
    public void status(String text) {}
    public void failed(String reason) { failure = reason; }
    public void connected(int id, String name) { match.connected(id, name); }
    public void disconnected(int id) { match.disconnected(id); }
    public void received(int id, byte[] bytes) { match.receive(id, bytes); }
    public void send(int id, byte[] bytes) { internet.send(id, bytes); }
    public void close() { internet.close(); }
    public void drop(int id) { internet.drop(id); }

    private void run(String[] args) throws Exception {
        if (args.length != 5 || !(args[4].equals("observer") || args[4].equals("player"))) {
            throw new IllegalArgumentException("Expected NATIVE_DRIVER CORE_DIR MAP_ARCHIVE EXTRACTED_CHK ROLE");
        }
        expectObserver = args[4].equals("observer");
        int port = Integer.getInteger("stardroid.test.port", 49387);
        InetSocketAddress endpoint = new InetSocketAddress("127.0.0.1", port);
        KeyPair key = RoomWire198.identity();
        directory = new Directory204(key, RoomProtocol.BUILD, Collections.singletonList(endpoint), false, false, this);
        routes = new InternetRoutes204(directory, null, "");
        internet = new InternetRoom204(false, "JVMGuest", "", key, callbacks::add, this, routes);
        try (NativeHostEngine204 engine = new NativeHostEngine204(args[0], args[1], args[2])) {
            match = new RoomMatch(false, 0, "JVMGuest", engine, this, null, RoomWire198::now);
            match.requestObserver204(expectObserver);
            internet.start(new DatagramSocket(new InetSocketAddress("127.0.0.1", 0)));
            Path controls = Paths.get(args[3]).toAbsolutePath().getParent();
            long last = RoomWire198.now(), deadline = last + 60000;
            boolean requestedStart = false;
            while (RoomWire198.now() < deadline) {
                Runnable event = callbacks.poll(10, TimeUnit.MILLISECONDS);
                if (event != null) event.run();
                if (failure != null) throw new IllegalStateException(failure);
                if (match.closed) throw new IllegalStateException(match.status);
                if (match.ready && !requestedStart) {
                    if (match.observing204() != expectObserver) throw new AssertionError("Incorrect guest role");
                    System.out.println("CLIENT_READY observer=" + expectObserver);
                    match.say("External native guest ready");
                    Files.createFile(controls.resolve("start-match"));
                    requestedStart = true;
                }
                long now = RoomWire198.now();
                match.pulse(false);
                match.tick(now - last);
                last = now;
                if (engine.worldFrame198() >= 64) {
                    System.out.println("CLIENT_PASS observer=" + expectObserver);
                    return;
                }
            }
            throw new IllegalStateException("Timed out: " + match.status);
        } finally {
            internet.close();
        }
    }

    public static void main(String[] args) throws Exception { new NativeGuest204().run(args); }
}
