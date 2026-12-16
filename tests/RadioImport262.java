package org.openbw.androidtest;

import java.io.*;
import java.nio.file.Files;
import java.util.*;
import java.util.zip.*;

// Exercise the installed-content check and the exact bundles the game opens.
public final class RadioImport262 {
  private static void check(boolean ok, String message) {
    if (!ok) throw new AssertionError(message);
  }
  private static void export(File mpq, File dest, List<String> tracks) throws Exception {
    File staged = new File(dest.getParentFile(), "music.pending");
    try (FileInputStream in = new FileInputStream(mpq); FileOutputStream out = new FileOutputStream(staged)) {
      MissionBundle.exportMusic(in.getChannel(), tracks, out, message -> {});
    }
    MusicData.install(staged, dest);
  }
  public static void main(String[] args) throws Exception {
    File mpq = new File(args[0]), dir = new File(args[1]);
    Files.createDirectories(dir.toPath());
    File bw = new File(dir, "StarDroid-Music-BroodWar.zip"), base = new File(dir, MusicData.NAME);
    check(MusicData.inspect(bw) == MusicData.Contents.ABSENT, "Expected a fresh directory");
    List<String> other = new ArrayList<>(MusicData.names());
    check(other.remove("music\\radiofreezerg.wav"), "Radio missing from import list");
    export(mpq, base, other);
    check(MusicData.inspect(base) == MusicData.Contents.MUSIC, "Ordinary tracks enabled radio");
    check(NativeData.prepare(base, dir, "without") != null, "Ordinary compact archive missing");
    export(mpq, bw, MusicData.names());
    check(MusicData.inspect(bw) == MusicData.Contents.WITH_RADIO, "Missing radio after import");
    check(NativeData.prepare(bw, dir, "with") != null, "Radio compact archive missing");
    File broken = new File(dir, "missing-block.zip");
    try (ZipFile zip = new ZipFile(bw); ZipOutputStream out = new ZipOutputStream(new FileOutputStream(broken))) {
      for (String name : new String[]{"manifest.json", "header.bin", "hash-table.bin", "block-table.bin"}) {
        out.putNextEntry(new ZipEntry(name));
        try (InputStream stream = zip.getInputStream(zip.getEntry(name))) { out.write(NativeData.read(stream, 8 << 20)); }
        out.closeEntry();
      }
    }
    check(MusicData.inspect(broken) == MusicData.Contents.DAMAGED, "Metadata alone enabled radio");
    Files.copy(bw.toPath(), base.toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING);
    Files.delete(bw.toPath());
    check(MusicData.inspect(bw) == MusicData.Contents.ABSENT, "Stale expansion track");
    check(MusicData.inspect(base) == MusicData.Contents.WITH_RADIO, "Base bundle fallback missing");
    Files.delete(base.toPath());
    check(MusicData.inspect(base) == MusicData.Contents.ABSENT, "Stale radio after removal");
    System.out.println("PASS Radio Free Zerg import, missing track, missing block, base fallback and removal");
  }
}
