package org.openbw.androidtest;

import java.io.BufferedOutputStream;
import java.io.Closeable;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Collections;

/** Receives the selected LAN map and serves that same verified file when the host assigns a peer. */
final class ScrMapTransfer201 implements Closeable {
    interface Sender { void send(int peer, byte[] packet) throws IOException; }
    interface Installer { File install(File staged, String name) throws Exception; }

    private final long size, crc;
    private final String md5, name;
    private final File cache;
    private final Installer installer;
    private File installed, staged;
    private BufferedOutputStream output;
    private RandomAccessFile source;
    private int recipient = -1, sendOffset;
    private int id = -1, received;
    private boolean resumedAfterMismatch;

    ScrMapTransfer201(long size, long crc, String md5, String name, File installed, File cache, Installer installer) {
        if (size <= 0 || size > NearbyProtocol.MAX_MAP || cache == null || installer == null) {
            throw new IllegalArgumentException("Invalid shared map details");
        }
        this.size = size;
        this.crc = crc;
        this.md5 = md5;
        this.name = name;
        this.installed = installed;
        this.cache = cache;
        this.installer = installer;
    }

    File file() { return installed; }
    void verifyInstalled() throws IOException {
        if (installed != null) installed = ScrRoomMap200.find(Collections.singletonList(installed), size, crc, md5);
    }
    int percent() { return installed == null ? (int)(100L * received / size) : 100; }

    void receive(int from, byte[] packet, Sender sender) throws IOException {
        ByteBuffer data = ByteBuffer.wrap(packet).order(ByteOrder.LITTLE_ENDIAN);
        if (packet.length < 5 || data.get() != 0x4f || (data.getShort() & 65535) != data.remaining()) {
            throw new IOException("Invalid PC map message");
        }
        int operation = data.get() & 255;
        int offered = data.get() & 255;
        if (operation == 1 && from == 0) {
            if (data.remaining() < 10 || packet[packet.length - 1] != 0
                    || Integer.toUnsignedLong(data.getInt()) != size || Integer.toUnsignedLong(data.getInt()) != crc) {
                throw new IOException("The PC host changed maps. Join the room again.");
            }
            if (id != -1 && id != offered) throw new IOException("The PC host replaced the shared map.");
            id = offered;
            if (installed == null && staged == null) {
                if (cache.getUsableSpace() < size + (64L << 20)) throw new IOException("Not enough space to receive the PC map.");
                staged = File.createTempFile("pc-map-", ".part", cache);
                output = new BufferedOutputStream(new FileOutputStream(staged));
            }
            status(sender);
        } else if (offered != id) {
            return;
        } else if (operation == 2 && from == 0 && installed != null && data.remaining() == 5) {
            int target = data.get() & 255, offset = data.getInt();
            if (target < 1 || target > 7 || offset < 0 || offset >= size) return;
            stopSending();
            source = new RandomAccessFile(installed, "r");
            recipient = target;
            sendOffset = offset;
            for (int i = 0; i < 32 && sendOffset < size; ++i) sendChunk(sender);
        } else if (operation == 5 && from == recipient && data.remaining() == 5 && data.get() == 0) {
            int ack = data.getInt();
            if (ack < 0 || ack > sendOffset) return;
            if (ack == size) { stopSending(); status(sender); }
            else if (sendOffset < size) sendChunk(sender);
        } else if (operation == 6 && from == recipient && data.remaining() == 1 && data.get() == 0) {
            stopSending();
            status(sender);
        } else if (operation == 3 && from == 0 && installed == null) {
            throw new IOException("The PC host stopped sharing the map.");
        } else if (operation == 4) {
            if (data.remaining() < 7 || data.get() != 0) throw new IOException("Invalid PC map chunk");
            int offset = data.getInt();
            int length = data.getShort() & 65535;
            if (length == 0 || length > 512 || data.remaining() != length) throw new IOException("Invalid PC map chunk length");
            if (installed != null || offset != received || (long)received + length > size) {
                sender.send(from, message(6,1).put((byte)0).array());
                status(sender);
                return;
            }
            output.write(packet, data.position(), length);
            received += length;
            sender.send(from, message(5,5).put((byte)0).putInt(received).array());
            if (received == size) finish(sender);
        }
    }

    private void sendChunk(Sender sender) throws IOException {
        int length = Math.min(256, (int)size - sendOffset);
        ByteBuffer chunk = message(4, 7 + length).put((byte)0).putInt(sendOffset).putShort((short)length);
        source.seek(sendOffset);
        source.readFully(chunk.array(),chunk.position(),length);
        sender.send(recipient,chunk.array());
        sendOffset += length;
    }

    private void stopSending() {
        if (source != null) try { source.close(); } catch (IOException ignored) {}
        source = null;
        recipient = -1;
    }

    private void finish(Sender sender) throws IOException {
        output.close();
        output = null;
        if (ScrRoomMap200.find(Collections.singletonList(staged), size, crc, md5) == null) {
            if (resumedAfterMismatch) throw new IOException("The shared map does not match the PC room.");
            resumedAfterMismatch = true;
            received = 0;
            output = new BufferedOutputStream(new FileOutputStream(staged));
        } else {
            try {
                installed = installer.install(staged, name);
                if (installed == null || !installed.isFile()) throw new IOException("Map was not saved");
            } catch (Exception failure) {
                throw new IOException("Cannot open the shared PC map", failure);
            }
        }
        status(sender);
    }

    private ByteBuffer message(int operation, int bodyLength) {
        ByteBuffer out = ByteBuffer.allocate(5 + bodyLength).order(ByteOrder.LITTLE_ENDIAN);
        return out.put((byte)0x4f).putShort((short)(2 + bodyLength)).put((byte)operation).put((byte)id);
    }

    private void status(Sender sender) throws IOException {
        sender.send(0, message(0,6).put((byte)0).put((byte)(source == null ? 1 : 3)).putInt(installed == null ? received : (int)size).array());
    }

    @Override public void close() {
        stopSending();
        if (output != null) try { output.close(); } catch (IOException ignored) {}
        if (staged != null) staged.delete();
    }
}
