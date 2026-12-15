package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;

/** Import the actual downloadable corpus ZIP using the production importer. */
public final class MapPack102Test {
  private static int checks;
  private static void need(boolean value, String message) {
    ++checks; if (!value) throw new AssertionError(message);
  }
  private static String sha(File file) throws Exception {
    MessageDigest digest = MessageDigest.getInstance("SHA-256");
    try (InputStream in = new FileInputStream(file)) {
      byte[] buffer = new byte[65536]; int count;
      while ((count = in.read(buffer)) != -1) digest.update(buffer, 0, count);
    }
    StringBuilder result = new StringBuilder();
    for (byte b : digest.digest()) result.append(String.format(Locale.ROOT, "%02x", b & 255));
    return result.toString();
  }
  public static void main(String[] args) throws Exception {
    Map<String,String> expected = new TreeMap<>();
    for (String line : Files.readAllLines(Paths.get(args[1]))) {
      int split = line.indexOf("  ");
      if (split < 0) continue;
      expected.put(new File(line.substring(split + 2)).getName(), line.substring(0, split));
    }
    need(expected.size() == Integer.parseInt(args[2]), "Expected complete pinned community and regression inventory");
    Path temp = Files.createTempDirectory("stardroid-corpus102-");
    try {
      File cache = Files.createDirectory(temp.resolve("cache")).toFile();
      File files = Files.createDirectory(temp.resolve("files")).toFile();
      Set<String> seen = new TreeSet<>();
      for (int round = 0; round < 2; ++round) {
        List<NativeMaps.Staged> staged = NativeMaps.stage(new FileInputStream(args[0]), "corpus.zip", cache);
        need(staged.size() == expected.size(), "Documents leaked into map list or a map was dropped");
        for (NativeMaps.Staged map : staged) {
          need(expected.containsKey(map.name), "Unexpected import filename: " + map.name);
          need(map.file.getCanonicalFile().getParentFile().equals(cache.getCanonicalFile()), "Map escaped staging");
          need(sha(map.file).equals(expected.get(map.name)), "Staged map changed: " + map.name);
          if (round == 0) need(seen.add(map.name), "Duplicate name");
        }
        final int[] progress = {0};
        NativeMaps.Imported imported = NativeMaps.importMaps(staged, files, map -> {
          need(expected.containsValue(sha(map)), "Validator received modified bytes");
        }, (done, total) -> { need(done <= total, "Invalid progress"); progress[0] = done; });
        need(imported.accepted == expected.size() && imported.rejected == 0, "Corpus import failed");
        need(progress[0] == expected.size(), "Import did not finish reporting progress");
        need(cache.list().length == 0, "Import retained staged files");
        need(imported.collection.size() == expected.size() + 1 && imported.collection.get(0) == null, "Persistent map count or dedup differs");
        for (File map : imported.collection) if (map != null) {
          String label = NativeMaps.label(map);
          need(expected.containsKey(label + ".scx"), "Imported display name differs: " + label);
          need(sha(map).equals(expected.get(label + ".scx")), "Installed map changed");
        }
      }
      need(seen.equals(expected.keySet()), "Not every original imported");
      System.out.println("PASS checks=" + checks + " maps=" + expected.size() + " imports=" + (expected.size()*2) + " exactOriginalBytes=true deduplicated=true");
    } finally {
      try (java.util.stream.Stream<Path> paths = Files.walk(temp)) {
        paths.sorted(Comparator.reverseOrder()).forEach(path -> {
          try { Files.delete(path); } catch (IOException e) { throw new UncheckedIOException(e); }
        });
      }
    }
  }
}
