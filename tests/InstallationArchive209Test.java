package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.nio.file.attribute.FileTime;
import java.util.*;
import java.util.zip.InflaterInputStream;

/** Exercises the real writer with file-key and timestamp changes during a read. */
public final class InstallationArchive209Test {
  private static final String NAME = "campaign/sample.wav";
  private static int cases;

  private static byte[] unpack(File archive, boolean expectCompressed) throws IOException {
    byte[] bytes = Files.readAllBytes(archive.toPath());
    int table = (int)NativeData.u32(bytes, 20);
    if (NativeData.u32(bytes, 8) != bytes.length) throw new AssertionError("Archive has a stale tail");
    byte[] block = NativeData.decodeTable(Arrays.copyOfRange(bytes, table, table + 16), "(block table)");
    int offset = (int)NativeData.u32(block, 0), length = (int)NativeData.u32(block, 4);
    boolean compressed = (NativeData.u32(block, 12) & 0x200) != 0;
    if (expectCompressed != compressed) throw new AssertionError("Unexpected block encoding");
    if (!compressed) return Arrays.copyOfRange(bytes, offset, offset + length);
    if (bytes[offset] != 2) throw new AssertionError("Invalid zlib marker");
    return NativeData.read(new InflaterInputStream(new ByteArrayInputStream(bytes, offset + 1, length - 1)), 1 << 20);
  }

  private static void run(File root, boolean compress, boolean random, String change) throws Exception {
    File dir = new File(root, "case-" + ++cases);
    Files.createDirectories(dir.toPath());
    File member = new File(dir, "member"), archive = new File(dir, "out.mpq");
    byte[] content = new byte[131211];
    if (random) new Random(793415).nextBytes(content);
    else Arrays.fill(content, (byte)11);
    Files.write(member.toPath(), content);
    boolean[] invoked = {false};
    RemasteredPack.Progress update = (message, done, total) -> {
      if (invoked[0]) return true;
      invoked[0] = true;
      try {
        if (change.equals("touch")) {
          Files.setLastModifiedTime(member.toPath(), FileTime.fromMillis(1234000));
        } else if (change.equals("cancel")) {
          return false;
        } else if (!change.equals("none")) {
          File other = new File(dir, "other");
          byte[] replacement = content.clone();
          if (change.equals("same-size mutation")) replacement[0]++;
          if (change.equals("truncated")) replacement = new byte[]{1};
          Files.write(other.toPath(), replacement);
          if (change.equals("symlink")) {
            Files.delete(member.toPath());
            Files.createSymbolicLink(member.toPath(), other.toPath().toAbsolutePath());
          } else {
            Files.move(other.toPath(), member.toPath(), StandardCopyOption.REPLACE_EXISTING);
          }
        }
      } catch (IOException e) { throw new UncheckedIOException(e); }
      return true;
    };
    boolean shouldPass = change.equals("none") || change.equals("touch") || change.equals("identical replacement");
    try {
      InstallationArchive140.write(archive, Collections.singletonMap(NAME, member), update, compress);
      if (!shouldPass) throw new AssertionError("Accepted " + change);
      if (!Arrays.equals(content, unpack(archive, compress && !random))) throw new AssertionError("Payload changed");
    } catch (IOException failure) {
      if (shouldPass) throw failure;
      if (archive.exists()) throw new AssertionError("Failure left an archive", failure);
    }
  }

  public static void main(String[] args) throws Exception {
    File root = new File(args[0]);
    Files.createDirectories(root.toPath());
    Path probe = new File(root, "symlink-probe").toPath();
    boolean allowLinks;
    try {
      Files.createSymbolicLink(probe, new File(root, "member").toPath().toAbsolutePath());
      Files.delete(probe);
      allowLinks = true;
    } catch (UnsupportedOperationException | IOException unavailable) {
      allowLinks = false;
      System.out.println("This volume cannot create symbolic links; skipping link replacement cases.");
    }
    for (boolean compress : new boolean[]{false, true})
      for (boolean random : new boolean[]{false, true})
        for (String change : Arrays.asList("none", "touch", "identical replacement", "same-size mutation", "truncated", "symlink", "cancel"))
          if (allowLinks || !change.equals("symlink")) run(root, compress, random, change);
    System.out.println("Passed " + cases + " Classic archive writer cases.");
  }
}
