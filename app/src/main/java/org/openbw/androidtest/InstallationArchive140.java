package org.openbw.androidtest;
import java.io.*;
import java.util.*;
import java.nio.channels.Channels;
import java.nio.file.*;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.zip.Deflater;
import java.util.zip.DeflaterOutputStream;
final class InstallationArchive140 {
  /** Stable, bounded MPQ assembled from a locally decoded installation. No payload is buffered whole. */
  static void write(File destination, Map<String, File> source,
                                  RemasteredPack.Progress progress) throws IOException {
    write(destination, source, progress, false);
  }
  static void write(File destination, Map<String, File> source,
                    RemasteredPack.Progress progress, boolean compress) throws IOException {
    if (source.isEmpty() || source.size() > 65536) throw new IOException("Invalid classic installation file count.");
    TreeMap<String, File> files = new TreeMap<>();
    Map<String, Long> sizes = new HashMap<>();
    long total = 0;
    for (Map.Entry<String, File> item : source.entrySet()) {
      String name = RemasteredPack.safePath(item.getKey());
      File file = item.getValue();
      if (name.endsWith("/") || files.put(name, file) != null)
        throw new IOException("Conflicting classic installation files.");
      BasicFileAttributes attributes = attributes(file);
      long size = attributes.size();
      if (!attributes.isRegularFile() || size < 1 || size > (512L << 20) || total > (2L << 30) - size)
        throw new IOException("Invalid or oversized classic installation file: " + name);
      sizes.put(name, size);
      total += size;
    }
    int slots = 4; while (slots < files.size() * 2) slots <<= 1;
    byte[] hashes = new byte[slots * 16], blocks = new byte[files.size() * 16], header = new byte[32];
    Arrays.fill(hashes, (byte)255);
    long archiveBytes = 32L + total + hashes.length + blocks.length;
    if (archiveBytes > (2L << 30)) throw new IOException("The classic installation archive is too large.");
    RemasteredPack.requireSpace(destination.getParentFile(), archiveBytes);
    if (!destination.createNewFile()) throw new IOException("Classic archive staging file already exists.");
    try (RandomAccessFile out = new RandomAccessFile(destination, "rw")) {
      out.setLength(0); out.write(header);
      byte[] buffer = new byte[64 * 1024]; int index = 0; long copied = 0;
      OutputStream archive = Channels.newOutputStream(out.getChannel());
      MessageDigest digest = sha256();
      for (Map.Entry<String, File> item : files.entrySet()) {
        String name = item.getKey(); File file = item.getValue();
        BasicFileAttributes before = attributes(file);
        long size = sizes.get(name), offset = out.getFilePointer();
        if (!before.isRegularFile() || before.size() != size) throw changed(name);
        int slot = NativeData.hash(name, 0) & (slots - 1);
        while (NativeData.u32(hashes, slot * 16 + 12) != 0xffffffffL) slot = (slot + 1) & (slots - 1);
        put(hashes, slot * 16, NativeData.hash(name, 1)); put(hashes, slot * 16 + 4, NativeData.hash(name, 2));
        put(hashes, slot * 16 + 8, 0); put(hashes, slot * 16 + 12, index);
        byte[] first;
        boolean compressed = false;
        if (compress) {
          // The archive is private transaction output. Write the candidate block here
          // rather than creating, rereading and deleting a temporary file on the SD card.
          out.write(2);
          Deflater compressor = new Deflater(6);
          try {
            DeflaterOutputStream encoded = new DeflaterOutputStream(archive, compressor, buffer.length);
            first = stream(file, name, size, encoded, digest, buffer, progress, copied, total);
            encoded.finish();
          } finally { compressor.end(); }
          compressed = out.getFilePointer() - offset < size;
          if (!compressed) {
            out.seek(offset);
            if (!Arrays.equals(first, stream(file, name, size, archive, digest, buffer, progress, copied, total)))
              throw changed(name);
          }
        } else {
          first = stream(file, name, size, archive, digest, buffer, progress, copied, total);
        }
        long stored = out.getFilePointer() - offset;
        put(blocks, index * 16, (int)offset); put(blocks, index * 16 + 4, (int)stored);
        put(blocks, index * 16 + 8, (int)size); put(blocks, index * 16 + 12, compressed ? 0x81000200 : 0x81000000);
        BasicFileAttributes after = attributes(file);
        if (!after.isRegularFile() || after.size() != size) throw changed(name);
        // A removable volume can report a new file key or timestamp for the same
        // bytes. Recheck content on that slow path before deciding the input changed.
        if ((!before.lastModifiedTime().equals(after.lastModifiedTime()) || !Objects.equals(before.fileKey(), after.fileKey()))
            && !Arrays.equals(first, stream(file, name, size, null, digest, buffer, progress, copied, total)))
          throw changed(name);
        copied += size; index++;
      }
      int hashOffset = (int)out.getFilePointer(); out.write(NativeData.cipher(hashes, NativeData.hash("(hash table)"), true));
      int blockOffset = (int)out.getFilePointer(); out.write(NativeData.cipher(blocks, NativeData.hash("(block table)"), true));
      archiveBytes = out.getFilePointer();
      out.setLength(archiveBytes);
      put(header, 0, 0x1a51504d); put(header, 4, 32); put(header, 8, (int)archiveBytes); put(header, 12, 3 << 16);
      put(header, 16, hashOffset); put(header, 20, blockOffset); put(header, 24, slots); put(header, 28, files.size());
      out.seek(0); out.write(header); out.getFD().sync();
    } catch (IOException | RuntimeException error) {
      destination.delete(); throw error;
    }
  }

  private static BasicFileAttributes attributes(File file) throws IOException {
    return Files.readAttributes(file.toPath(), BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
  }

  private static IOException changed(String name) {
    return new IOException("Classic installation data changed during import: " + name);
  }

  private static MessageDigest sha256() {
    try { return MessageDigest.getInstance("SHA-256"); }
    catch (NoSuchAlgorithmException impossible) { throw new AssertionError(impossible); }
  }

  private static byte[] stream(File file, String name, long size, OutputStream output, MessageDigest digest,
                               byte[] buffer, RemasteredPack.Progress progress, long copied, long total) throws IOException {
    long count = 0;
    try (InputStream input = Files.newInputStream(file.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      for (int n; (n = input.read(buffer)) != -1;) {
        if (count > size - n) throw changed(name);
        RemasteredPack.check(progress, "Preparing classic game data…", copied + count, total);
        digest.update(buffer, 0, n);
        if (output != null) output.write(buffer, 0, n);
        count += n;
      }
    }
    if (count != size) throw changed(name);
    return digest.digest();
  }

  private static void put(byte[] b,int p,int v){for(int k=0;k<4;k++)b[p+k]=(byte)(v>>>(k*8));}
  private InstallationArchive140(){}
}
