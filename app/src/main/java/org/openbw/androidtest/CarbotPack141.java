package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** An immutable Cartooned presentation view. Shared art is linked, never copied into game data. */
final class CarbotPack141 {
  static final String VIEW = "carbot-render141";
  private static final String MARKER = "carbot-ready141";
  private static final byte[] READY = "StarDroid Cartooned presentation 141\n".getBytes(StandardCharsets.US_ASCII);
  private static final String[] TILESETS = {"badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight"};
  private static final LinkOption[] NO_LINKS = {LinkOption.NOFOLLOW_LINKS};
  private static final long MAX_FILE = 512L << 20;

  private static final class InvalidData extends IOException {
    InvalidData(String message) { super(message); }
  }

  static boolean available(File generation) { return renderDirectory(generation) != null; }

  static File renderDirectory(File generation) {
    if (generation == null || !Files.isDirectory(generation.toPath(), NO_LINKS)) return null;
    File view = new File(generation, VIEW);
    return isRenderDirectory(view) ? view : null;
  }

  static boolean isRenderDirectory(File view) {
    if (view == null) return false;
    File marker = new File(view, MARKER);
    try {
      if (!Files.isDirectory(view.toPath(), NO_LINKS) || !Files.isRegularFile(marker.toPath(), NO_LINKS)
          || marker.length() != READY.length || !Arrays.equals(Files.readAllBytes(marker.toPath()), READY)) return false;
      for (String name : new String[]{"main_000.anim", "images.rel", "hd2/unit/cmdicons/cmdicons.dds.grp"})
        if (!safeReadyFile(view.toPath(), name)) return false;
      for (String tileset : TILESETS)
        if (!safeReadyFile(view.toPath(), "hd2/tileset/" + tileset + ".dds.vr4")) return false;
      for (String race : new String[]{"terran", "zerg", "protoss"})
        if (!safeReadyFile(view.toPath(), "hd2/game/consoles/" + race + "/console_center.dds")) return false;
      return true;
    } catch (IOException unavailable) { return false; }
  }

  private static boolean safeReadyFile(Path root, String relative) throws IOException {
    Path at = root;
    String[] parts = relative.split("/");
    for (int i = 0; i < parts.length; ++i) {
      at = at.resolve(parts[i]);
      if (i + 1 < parts.length) { if (!Files.isDirectory(at, NO_LINKS)) return false; }
      else if (!regular(at) || Files.size(at) <= 0) return false;
    }
    return true;
  }

  /** Actual CASC namespaces; a skin can never supply scripts, unit tables or executable content. */
  static boolean sourcePath(String name) {
    if (name.matches("hd2/anim/carbot/(main_[0-9]{3}\\.anim|skin\\.json)")) return true;
    if (name.equals("anim/carbot/main.lit")) return true;
    if (name.matches("hd2/carbot/(tileset|unit|game|effect|parallax|cursor|glue|portrait|smk)/.+")) return true;
    if (name.matches("carbot/(portrait|glue)/.+\\.webm")) return true;
    return name.matches("carbot/tileset/[a-z0-9_/]+\\.(fol|bin|cv5|vf4|vx4|vx4ex|wpe)");
  }

  private static boolean regular(Path path) { return Files.isRegularFile(path, NO_LINKS); }

  private static void require(Path path) throws InvalidData {
    try {
      if (!regular(path) || Files.size(path) < 1 || Files.size(path) > MAX_FILE)
        throw new InvalidData("Missing or invalid Carbot asset.");
    } catch (IOException error) { throw new InvalidData("Missing or invalid Carbot asset."); }
  }

  private static Set<Integer> imageList(Path manifest) throws InvalidData {
    require(manifest);
    try {
      if (Files.size(manifest) > (128L << 10)) throw new InvalidData("Invalid Carbot manifest.");
      String text = new String(Files.readAllBytes(manifest), StandardCharsets.UTF_8);
      if (text.startsWith("\ufeff")) text = text.substring(1);
      JSONObject skin = new JSONObject(text);
      JSONArray list = skin.getJSONArray("imageList");
      if (skin.getInt("id") != 2 || list.length() < 1 || list.length() > 4096)
        throw new InvalidData("Invalid Carbot manifest.");
      Set<Integer> ids = new HashSet<>();
      for (int i = 0; i < list.length(); ++i) {
        Object value = list.get(i);
        if (!(value instanceof Number)) throw new InvalidData("Invalid Carbot image ID.");
        double number = ((Number)value).doubleValue();
        if (!Double.isFinite(number) || number != Math.rint(number) || number < 0 || number >= 999)
          throw new InvalidData("Invalid Carbot image ID.");
        ids.add((int)number); // Retail manifests intentionally repeat image IDs.
      }
      return ids;
    } catch (IOException | JSONException error) { throw new InvalidData("Invalid Carbot manifest."); }
  }

  private static long u32(byte[] bytes, int offset) {
    return (bytes[offset] & 255L) | ((bytes[offset+1] & 255L) << 8)
        | ((bytes[offset+2] & 255L) << 16) | ((bytes[offset+3] & 255L) << 24);
  }

  private static byte[] relations(Path root) throws InvalidData {
    try {
      Path file = root.resolve("images.rel");
      require(file);
      if (Files.size(file) != 999 * 8) throw new InvalidData("Invalid image relations.");
      return Files.readAllBytes(file);
    } catch (IOException error) { throw new InvalidData("Invalid image relations."); }
  }

  private static String sprite(int id) { return String.format(Locale.ROOT, "main_%03d.anim", id); }

  private static boolean baseAsset(String name) {
    return !sourcePath(name) && !name.startsWith(VIEW + "/") && !name.startsWith("classic-webm/")
        && !name.equals("anim/main.lit") && !name.equals("tileset/foliage.bin")
        && !name.matches("tileset/[a-z]+\\.fol") && !name.equals("hd2/tileset/foliage.anim")
        && RemasteredPack.assetPath(name) != null;
  }

  private static String overridePath(String name) {
    if (name.startsWith("hd2/carbot/")) return "hd2/" + name.substring(11);
    if (name.startsWith("carbot/portrait/") && name.endsWith(".webm")) return "hd2/" + name.substring(7);
    if (name.startsWith("carbot/glue/") && name.endsWith(".webm")) return name.substring(7);
    if (name.equals("anim/carbot/main.lit")) return "anim/main.lit";
    if (name.matches("carbot/tileset/[a-z0-9_]+\\.(fol|bin)")) return name.substring(7);
    return null;
  }

  private static void requiredAssets(Path root, Map<String, Path> output) throws InvalidData {
    for (String tileset : TILESETS) {
      require(root.resolve("hd2/carbot/tileset/" + tileset + ".dds.vr4"));
      require(root.resolve("hd2/carbot/tileset/" + tileset + ".dds.grp"));
      for (String suffix : new String[]{".tmsk", "_mask.dds.grp"})
        if (regular(root.resolve("hd2/tileset/" + tileset + suffix)))
          require(root.resolve("hd2/carbot/tileset/" + tileset + suffix));
    }
    for (String race : new String[]{"terran", "zerg", "protoss"})
      for (String piece : new String[]{"console_left.dds", "console_center.dds", "console_right.dds", "conover.dds"})
        require(root.resolve("hd2/carbot/game/consoles/" + race + "/" + piece));
    require(root.resolve("hd2/carbot/unit/cmdicons/cmdicons.dds.grp"));
    for (String kind : new String[]{"wirefram", "grpwire", "tranwire"})
      require(root.resolve("hd2/carbot/unit/wirefram/" + kind + ".dds.grp"));
    require(root.resolve("hd2/carbot/parallax/star.spk"));
    require(root.resolve("hd2/carbot/parallax/star.dds.grp"));
    // Portraits have matching normal/Carbot names; a partial set would alternate styles.
    int portraits = 0;
    for (String name : output.keySet()) if (name.startsWith("hd2/portrait/") && name.endsWith(".webm")) {
      require(root.resolve("carbot/" + name.substring(4))); ++portraits;
    }
    if (portraits == 0) throw new InvalidData("Missing Carbot portraits.");
    // Only the skin's own foliage catalog and sprites can be combined.
    if (regular(root.resolve("hd2/carbot/tileset/foliage.anim"))) {
      require(root.resolve("carbot/tileset/foliage.bin"));
      for (String tileset : TILESETS) require(root.resolve("carbot/tileset/" + tileset + ".fol"));
    }
  }

  /** Structural checks before a file is offered to the lazy image/movie decoders. */
  private static void checkPresentation(Path file) throws InvalidData {
    require(file);
    String name = file.getFileName().toString();
    try (RandomAccessFile input = new RandomAccessFile(file.toFile(), "r")) {
      if (name.endsWith(".webm")) {
        if (input.length() < 64 || input.readInt() != 0x1a45dfa3) throw new InvalidData("Invalid Carbot movie.");
      } else if (name.endsWith(".dds")) {
        byte[] header = new byte[128]; input.readFully(header);
        if (u32(header,0) != 0x20534444 || u32(header,4) != 124 || u32(header,76) != 32
            || u32(header,12) < 1 || u32(header,12) > 16384 || u32(header,16) < 1 || u32(header,16) > 16384)
          throw new InvalidData("Invalid Carbot texture.");
      } else if (name.endsWith(".dds.grp") || name.endsWith(".dds.vr4")) {
        byte[] header = new byte[8]; input.readFully(header);
        int count = (header[4]&255) | ((header[5]&255)<<8);
        if (u32(header,0) != input.length() || count < 1 || count > 16384
            || (header[6]&255) != 2 || (header[7]&255) != 16)
          throw new InvalidData("Invalid Carbot texture group.");
        long at = 8;
        for (int i = 0; i < count; ++i) {
          if (at > input.length() - 12) throw new InvalidData("Truncated Carbot texture group.");
          input.seek(at); byte[] frame = new byte[12]; input.readFully(frame);
          long size = u32(frame,8);
          int width = (frame[4]&255) | ((frame[5]&255)<<8), height = (frame[6]&255) | ((frame[7]&255)<<8);
          if (u32(frame,0) != 0 || width < 1 || height < 1 || width > 16384 || height > 16384
              || size < 128 || size > input.length() - at - 12)
            throw new InvalidData("Invalid Carbot texture frame.");
          input.seek(at + 12);
          if (input.readInt() != 0x44445320) throw new InvalidData("Invalid Carbot texture frame.");
          at += 12 + size;
        }
        if (at != input.length()) throw new InvalidData("Trailing Carbot texture group data.");
      }
    } catch (IOException error) { throw new InvalidData("Invalid or incomplete Carbot presentation data."); }
  }

  static String prepare(File generation, int normalCount, Hd2SpritePack.Validator validator,
                        RemasteredPack.Progress progress) throws IOException {
    Path root = generation.toPath(), view = root.resolve(VIEW), manifest = root.resolve("hd2/anim/carbot/skin.json");
    if (Files.exists(view, NO_LINKS)) throw new IOException("Unexpected prebuilt Carbot graphics folder.");
    if (!Files.exists(manifest, NO_LINKS)) return "";
    boolean ready = false;
    try {
      Set<Integer> ids = imageList(manifest);
      byte[] aliases = relations(root);
      List<Path> files = new ArrayList<>();
      try (java.util.stream.Stream<Path> paths = Files.walk(root)) {
        java.util.Iterator<Path> iterator = paths.iterator();
        while (iterator.hasNext()) {
          Path path = iterator.next();
          if (Files.isSymbolicLink(path)) throw new IOException("Graphics paths cannot contain links.");
          if (regular(path)) files.add(path);
          if (files.size() > RemasteredPack.MAX_ENTRIES) throw new IOException("Too many graphics files.");
        }
      }
      Map<String, Path> output = new LinkedHashMap<>();
      for (Path file : files) {
        String name = RemasteredPack.safePath(root.relativize(file).toString());
        if (baseAsset(name)) output.put(name, file);
      }
      requiredAssets(root, output);
      for (Path file : files) {
        String name = RemasteredPack.safePath(root.relativize(file).toString()), target = overridePath(name);
        if (target != null) {
          checkPresentation(file); output.put(target, file);
          if (target.startsWith("glue/") && target.endsWith(".webm")) output.put("hd2/" + target, file);
        }
      }
      byte[] hiddenShadows = new byte[999];
      for (int id : ids) {
        Path own = root.resolve("hd2/anim/carbot/" + sprite(id));
        long relation = u32(aliases, id * 8);
        if (!regular(own) && relation == 8) {
          // Missing Cartooned shadow slots are intentionally transparent.
          hiddenShadows[id] = 1;
          output.remove(sprite(id));
          continue;
        }

        int resolved = id;
        Set<Integer> visited = new HashSet<>();
        while (u32(aliases, resolved * 8) == 512) {
          if (!visited.add(resolved)) throw new InvalidData("Cyclic Carbot sprite alias.");
          long next = u32(aliases, resolved * 8 + 4);
          if (next >= 999) throw new InvalidData("Invalid Carbot sprite alias.");
          resolved = (int)next;
        }
        String name = sprite(resolved);
        Path skin = root.resolve("hd2/anim/carbot/" + name);
        Path animation = ids.contains(resolved) && regular(skin) ? skin : output.get(name);
        if (animation != null) output.put(sprite(id), animation);
      }
      Files.createDirectory(view);
      int index = 0;
      for (Map.Entry<String, Path> entry : output.entrySet()) {
        RemasteredPack.check(progress, "Preparing Carbot graphics…", index++, output.size());
        Path target = view.resolve(entry.getKey()), source = entry.getValue();
        require(source);
        Files.createDirectories(target.getParent());
        try { Files.createLink(target, source); }
        catch (UnsupportedOperationException | IOException unavailable) {
          if (Files.exists(target, NO_LINKS)) throw new IOException("Carbot graphics destination already exists.", unavailable);
          try (InputStream in = Files.newInputStream(source)) {
            RemasteredPack.copy(in, target.toFile(), Files.size(source), MAX_FILE, progress,
                "Preparing Carbot graphics…", index, output.size(), null);
          }
        }
      }
      Files.write(view.resolve("carbot-hidden-shadows.bin"), hiddenShadows);
      RemasteredPack.check(progress, "Checking Carbot graphics…", output.size(), output.size());
      int count;
      try { count = validator.validate(view.toFile()); }
      catch (IOException unsupported) { throw new InvalidData("Unsupported Carbot sprites."); }
      // A partial Remastered installation may have a valid skin animation for a missing base slot.
      if (count < normalCount || count <= 0) throw new InvalidData("Incomplete Carbot sprites.");
      Files.write(view.resolve(MARKER), READY);
      ready = true;
      return "Carbot graphics installed.";
    } catch (InvalidData incomplete) {
      return "Carbot data was found but is incomplete or unsupported. Remastered graphics remain available.";
    } finally {
      if (!ready && Files.exists(view, NO_LINKS)) Hd2SpritePack.removeGeneration(view.toFile());
    }
  }

  private CarbotPack141() {}
}
