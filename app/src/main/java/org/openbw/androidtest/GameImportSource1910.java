package org.openbw.androidtest;

import java.io.*;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.*;

/** Distinguish our developer download and authored test data from game files. */
final class GameImportSource1910 {
  static final String SOURCE_ERROR = "This is StarDroid developer source, not StarCraft game data. Import files from your own StarCraft installation: Data and .build.info, or the original MPQ files.";
  static final String FIXTURE_ERROR = "These are StarDroid test files, not StarCraft game data. Import files from your own StarCraft installation: Data and .build.info, or the original MPQ files.";
  private static final int MARKER_LIMIT = 65536;
  private static final String PACKAGE = "org.openbw.androidtest";
  // Exactly the three synthetic core archives distributed in content128 fixtures.
  // Do not infer compatibility from a filename or require particular game members:
  // legitimate translated/repacked archives and art-only patches remain accepted.
  private static final String[] FIXTURES = {
    "a05c0c1feabd474ff1a4875b24704acc0ff9e155b21e2d16acfb071b768b7a29",
    "eb01604e3b67d5470245cc16e15affee0c2eaf3936838788b4076e960b62eca8",
    "709c057a09a86360f09dc0491719405e4645d6cf1bb0296e6c1cbdd02148d618"
  };

  static boolean marker(String path) {
    String name = normalize(path);
    return suffix(name, "app/build.gradle") || suffix(name, "app/build.gradle.kts")
        || suffix(name, "app/src/main/androidmanifest.xml");
  }

  static void check(ArchiveImports.Prepared prepared, ArchiveImports.Progress progress) throws IOException {
    List<ArchiveImports.Source> sources = new ArrayList<>();
    for (final ArchiveImports.Entry entry : prepared.files) if (marker(entry.name)) {
      sources.add(new ArchiveImports.Source() {
        public String name() { return entry.name; }
        public InputStream open() throws IOException { return new FileInputStream(entry.file); }
      });
    }
    checkSources(sources, progress);
  }

  static void checkSources(List<? extends ArchiveImports.Source> sources, ArchiveImports.Progress progress) throws IOException {
    Map<String, ArchiveImports.Source> markers = new HashMap<>();
    for (ArchiveImports.Source source : sources) if (marker(source.name()))
      markers.put(normalize(source.name()), source);
    for (Map.Entry<String, ArchiveImports.Source> entry : markers.entrySet()) {
      String path = entry.getKey();
      String tail = suffix(path, "app/build.gradle") ? "app/build.gradle"
          : suffix(path, "app/build.gradle.kts") ? "app/build.gradle.kts" : null;
      if (tail == null) continue;
      ArchiveImports.Source manifest = markers.get(path.substring(0, path.length() - tail.length())
          + "app/src/main/androidmanifest.xml");
      if (manifest != null && identifiesApp(entry.getValue(), progress) && identifiesApp(manifest, progress))
        throw new IOException(SOURCE_ERROR);
    }
  }

  private static boolean identifiesApp(ArchiveImports.Source source, ArchiveImports.Progress progress) throws IOException {
    ArchiveImports.check(progress, "Checking game files…", 0, 0);
    try (InputStream in = source.open(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
      if (in == null) throw new IOException("Cannot read selected file.");
      byte[] buffer = new byte[4096]; int count;
      while ((count = in.read(buffer)) != -1) {
        if (out.size() > MARKER_LIMIT - count) return false;
        out.write(buffer, 0, count);
      }
      return new String(out.toByteArray(), "UTF-8").contains(PACKAGE);
    }
  }

  static void checkCore(File file) throws IOException {
    if (file.length() != 50097) return;
    try {
      MessageDigest digest = MessageDigest.getInstance("SHA-256");
      try (InputStream in = new FileInputStream(file)) {
        byte[] buffer = new byte[8192]; int count;
        while ((count = in.read(buffer)) != -1) digest.update(buffer, 0, count);
      }
      StringBuilder hex = new StringBuilder(64);
      for (byte value : digest.digest()) hex.append(String.format(Locale.ROOT, "%02x", value & 255));
      if (isTestFixtureHash(hex.toString())) throw new IOException(FIXTURE_ERROR);
    } catch (NoSuchAlgorithmException unavailable) { throw new IOException("Cannot validate game files.", unavailable); }
  }

  static boolean isTestFixtureHash(String sha256) {
    for (String fixture : FIXTURES) if (fixture.equals(sha256)) return true;
    return false;
  }

  private static String normalize(String path) { return path.replace('\\', '/').toLowerCase(Locale.ROOT); }
  private static boolean suffix(String path, String ending) { return path.equals(ending) || path.endsWith("/" + ending); }
  private GameImportSource1910() {}
}
