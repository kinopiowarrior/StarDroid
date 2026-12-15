package org.openbw.androidtest;

import java.io.BufferedReader;
import java.io.Closeable;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;

/** Drives the desktop build of the production native engine for the device test. */
final class NativeHostEngine204 implements RoomMatch.Engine, Closeable {
    private final String executable;
    private final String coreArchives;
    private final String mapArchive;
    private Process child;
    private PrintWriter writer;
    private BufferedReader reader;
    private byte[][] names = new byte[8][];
    private int frame;

    NativeHostEngine204(String executable, String coreArchives, String mapArchive) {
        this.executable = executable;
        this.coreArchives = coreArchives;
        this.mapArchive = mapArchive;
    }

    public void sessionIdentity(byte[][] names, int host) {
        if (host != 0) throw new IllegalArgumentException("Fixture uses the first host slot");
        this.names = names;
    }

    public long[] prepare(byte[] map, MatchSetup settings, int slot, boolean expansion) throws Exception {
        if (!expansion || settings.useMapSettings || settings.freeForAll || settings.heroMode ||
                settings.teamGame || settings.matchOptions113 != 0) throw new IOException("Unexpected fixture setup");
        close();
        child = new ProcessBuilder(executable, coreArchives, mapArchive, Integer.toString(slot),
                Integer.toString(settings.difficulty)).redirectError(ProcessBuilder.Redirect.INHERIT).start();
        reader = new BufferedReader(new InputStreamReader(child.getInputStream(), StandardCharsets.US_ASCII));
        writer = new PrintWriter(new OutputStreamWriter(child.getOutputStream(), StandardCharsets.US_ASCII));
        for (int[] a : new int[][]{settings.races, settings.controllers, settings.teams, settings.colors}) {
            for (int n : a) writer.print(n + " ");
            writer.println();
        }
        for (byte[] n : names) writer.println(n == null ? "" : Directory204.hex(n));
        writer.flush();
        String line;
        do { line = reader.readLine(); } while (line != null && !line.startsWith("LOBBY_HASH "));
        if (line == null) throw new IOException("Native engine failed to initialize");
        String[] fields = line.split(" ");
        frame = 0;
        System.out.println("NATIVE_READY slot=" + slot + " " + line);
        return new long[]{Long.parseUnsignedLong(fields[1]), Long.parseUnsignedLong(fields[2])};
    }

    private String command(String line) {
        try {
            writer.println(line);
            writer.flush();
            String reply;
            do { reply = reader.readLine(); } while (reply != null && !reply.startsWith("RESULT "));
            if (reply == null) throw new IOException("Native process ended");
            return reply.substring(7);
        } catch (IOException e) {
            throw new IllegalStateException(e);
        }
    }

    public byte[] collect() {
        String hex = command("collect");
        byte[] out = new byte[hex.length() / 2];
        for (int i = 0; i < out.length; i++) out[i] = (byte) Integer.parseInt(hex.substring(2*i, 2*i+2), 16);
        return out;
    }
    public long hash() { return Long.parseUnsignedLong(command("hash")); }
    public int worldFrame198() { return frame; }
    public void apply(byte[][] commands) {
        StringBuilder line = new StringBuilder("apply");
        for (byte[] b : commands) line.append(' ').append(b == null || b.length == 0 ? "-" : Directory204.hex(b));
        if (!"ok".equals(command(line.toString()))) throw new IllegalStateException("Native apply failed");
    }
    public void step() {
        frame = Integer.parseInt(command("step"));
        if (frame % 32 == 0) System.out.println("NATIVE_FRAME " + frame + " hash=" + Long.toHexString(hash()));
    }
    public byte[] snapshot() { throw new UnsupportedOperationException("Fixture does not save"); }
    public void restore(byte[] state) { throw new UnsupportedOperationException("Fixture does not restore"); }
    public void started() { System.out.println("MATCH_STARTED"); }
    public void stopped(String message, boolean surrender) { System.out.println("ROOM_STOP " + message); }
    public void countdown(int seconds) { System.out.println("MATCH_COUNTDOWN " + seconds); }
    public void reloading() {}
    public void close() {
        if (writer != null) writer.close();
        if (child != null) {
            try {
                if (!child.waitFor(3, java.util.concurrent.TimeUnit.SECONDS)) child.destroyForcibly();
            } catch (InterruptedException e) {
                child.destroyForcibly();
                Thread.currentThread().interrupt();
            }
        }
        child = null;
        writer = null;
        if (reader != null) try { reader.close(); } catch (IOException ignored) {}
    }
}
