package org.openbw.androidtest;

import android.content.res.AssetManager;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import org.json.*;

public final class BundledUmsMaps89Test {
  static int checks;
  static void check(boolean b, String why) { checks++; if (!b) throw new AssertionError(why); }
  static String sha(byte[] bytes) throws Exception {
    StringBuilder out = new StringBuilder(); for (byte b : MessageDigest.getInstance("SHA-256").digest(bytes)) out.append(String.format(Locale.ROOT, "%02x", b & 255)); return out.toString();
  }
  public static void main(String[] args) throws Exception {
    Path assets = Paths.get(args[0]).toAbsolutePath(), temp = Files.createTempDirectory("bundled-ums89-");
    try {
      File files = Files.createDirectory(temp.resolve("files")).toFile(), cache = Files.createDirectory(temp.resolve("cache")).toFile();
      AssetManager manager = new AssetManager(assets.toFile());
      BundledUmsMaps.install(manager, files, cache);
      JSONArray maps = new JSONObject(new String(Files.readAllBytes(assets.resolve("ums/manifest.json")), StandardCharsets.UTF_8)).getJSONArray("maps");
      check(maps.length() >= 5 && NativeMaps.list(files).size() == maps.length() + 1, "Bundled maps did not appear in collection");
      Set<String> bundledNames = new HashSet<String>();
      for (int i = 0; i < maps.length(); i++) {
        JSONObject map = maps.getJSONObject(i); String digest = map.getString("sha256");
        bundledNames.add(map.getString("filename"));
        byte[] original = Files.readAllBytes(assets.resolve("ums/" + map.getString("filename")));
        File installed = new File(new File(files, "melee-maps"), digest + ".scx");
        check(original.length == map.getLong("bytes") && sha(original).equals(digest), "Bundled source hash/size differs");
        check(Arrays.equals(original, Files.readAllBytes(installed.toPath())), "Bundled original MPQ bytes changed");
        check(NativeMaps.label(installed).equals(map.getString("filename").replaceFirst("(?i)\\.(scm|scx)$", "")), "Bundled collection label differs");
        if (map.optBoolean("original", false))
          check(map.getString("license").equals("CC0-1.0") && map.getString("author").equals("StarDroid project"), "Original lab attribution not retained");
        else check(map.getString("license").equals("CC-BY-4.0") && map.getString("author").contains("acodcha"), "Community map attribution not retained");
        check(Files.isRegularFile(assets.resolve("ums/" + map.getString("licenseFile"))), "Bundled license text is missing");
      }
      check(bundledNames.contains("StarDroid_UmsNamesTextCarrierLab.scx") && bundledNames.contains("StarDroid_UmsLightsStackingLab.scx"), "Feature labs are missing");
      BundledUmsMaps.install(manager, files, cache);
      check(NativeMaps.list(files).size() == maps.length() + 1 && cache.list().length == 0, "Reopening collection duplicates maps or leaks files");
      Path invalid = Files.createDirectories(temp.resolve("invalid/ums"));
      Files.write(invalid.resolve("manifest.json"), "{\"version\":1,\"maps\":[{\"filename\":\"../escape.scx\",\"sha256\":\"bad\",\"bytes\":1}]}".getBytes(StandardCharsets.UTF_8));
      try { BundledUmsMaps.install(new AssetManager(invalid.getParent().toFile()), files, cache); throw new AssertionError("Unsafe manifest path accepted"); }
      catch (IOException expected) { checks++; }
      Files.write(invalid.resolve("manifest.json"), new byte[65537]);
      try { BundledUmsMaps.install(new AssetManager(invalid.getParent().toFile()), files, cache); throw new AssertionError("Oversized manifest accepted"); }
      catch (IOException expected) { checks++; }
      System.out.println("PASS " + checks + " bundled UMS checks: all attributed community maps and original feature labs, pinned size/hash, complete MPQ preservation, labels, deduplication and malformed manifests.");
    } finally { try (java.util.stream.Stream<Path> paths = Files.walk(temp)) { paths.sorted(Comparator.reverseOrder()).forEach(p -> { try { Files.delete(p); } catch (IOException e) { throw new UncheckedIOException(e); } }); } }
  }
}
