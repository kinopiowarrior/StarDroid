package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import org.json.*;

/** Real archived maps through the production metadata and persistent importer. */
public final class UmsCorpus90Test {
  static int checks;
  static void check(boolean value, String message) {
    checks++;
    if (!value) throw new AssertionError(message);
  }
  static String sha(byte[] data) throws Exception {
    StringBuilder out = new StringBuilder();
    for (byte b : MessageDigest.getInstance("SHA-256").digest(data))
      out.append(String.format(Locale.ROOT, "%02x", b & 255));
    return out.toString();
  }
  public static void main(String[] args) throws Exception {
    Path corpus = Paths.get(args[0]), manifest = Paths.get(args[1]);
    JSONArray inputs = new JSONObject(Files.readString(manifest)).getJSONArray("maps"), results = new JSONArray();
    Path temp = Files.createTempDirectory("ums-corpus90-");
    try {
      File files = Files.createDirectory(temp.resolve("files")).toFile();
      File cache = Files.createDirectory(temp.resolve("cache")).toFile();
      HashSet<String> unique = new HashSet<String>();
      for (int i = 0; i < inputs.length(); i++) {
        JSONObject entry = inputs.getJSONObject(i);
        String name = entry.getString("filename"), expected = entry.getString("sha256");
        byte[] original = Files.readAllBytes(corpus.resolve("maps").resolve(name));
        byte[] chk = Files.readAllBytes(corpus.resolve("chk").resolve(name + ".chk"));
        check(sha(original).equals(expected), "Pinned map archive changed: " + name);
        check(unique.add(expected), "Duplicate archive: " + name);
        NativeMapCheck.validate(chk);
        NativeMapInfo info = NativeMapInfo.parse(chk);
        check(info.width > 0 && info.height > 0, "Missing dimensions: " + name);
        check(info.triggerCount > 0, "Expected real trigger corpus: " + name);
        NativeMaps.Imported imported = NativeMaps.importMaps(
            NativeMaps.stage(new ByteArrayInputStream(original), name, cache), files,
            file -> { check(Arrays.equals(Files.readAllBytes(file.toPath()), original), "Staging modified map"); NativeMapCheck.validate(chk); },
            (done, total) -> check(done == total && total == 1, "Single-map import progress"));
        check(imported.accepted == 1 && imported.rejected == 0 && imported.first != null, "Import failed: " + name);
        check(sha(Files.readAllBytes(imported.first.toPath())).equals(expected), "Import modified MPQ/custom content: " + name);
        int before = NativeMaps.list(files).size();
        NativeMaps.Imported duplicate = NativeMaps.importMaps(
            NativeMaps.stage(new ByteArrayInputStream(original), name, cache), files,
            file -> NativeMapCheck.validate(chk), (done, total) -> {});
        check(duplicate.accepted == 1 && NativeMaps.list(files).size() == before, "Reimport duplicated map: " + name);
        check(duplicate.first.equals(imported.first), "Reimport changed installed path: " + name);
        check(cache.list().length == 0, "Import temporary files leaked: " + name);
        results.put(new JSONObject().put("filename", name).put("title", info.title)
            .put("sha256", expected).put("humanSlots", info.humanSlots())
            .put("triggers", info.triggerCount).put("customNamesOrStats", info.hasCustomUnitSettings)
            .put("eudWarning", info.eudWarning).put("unsupportedFeatures", info.unsupportedFeatures)
            .put("archivePreserved", true).put("deduplicated", true).put("passed", true));
      }
      System.out.println(new JSONObject().put("passed", true).put("checks", checks)
          .put("mapCount", inputs.length()).put("maps", results).toString(2));
    } finally {
      try (java.util.stream.Stream<Path> paths = Files.walk(temp)) {
        paths.sorted(Comparator.reverseOrder()).forEach(p -> {
          try { Files.delete(p); } catch (IOException e) { throw new UncheckedIOException(e); }
        });
      }
    }
  }
}
