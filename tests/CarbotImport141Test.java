package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/** Runs the actual importer/view builder against caller-owned assets, plus destructive copies. */
public final class CarbotImport141Test {
  private static int checks;
  private static final RemasteredPack.Progress GO = (message, done, total) -> true;
  private static void need(boolean value, String message) {
    ++checks;
    if (!value) throw new AssertionError(message);
  }
  private static void linkTree(Path source, Path target) throws Exception {
    Files.createDirectories(target);
    try (java.util.stream.Stream<Path> paths = Files.walk(source)) {
      for (Path p : (Iterable<Path>)paths::iterator) {
        String relative = source.relativize(p).toString().replace('\\','/');
        if (relative.isEmpty() || relative.startsWith("classic/") || relative.equals("classic")
            || relative.startsWith("classic-webm/") || relative.equals("classic-webm")
            || relative.startsWith(CarbotPack141.VIEW + "/") || relative.equals(CarbotPack141.VIEW)) continue;
        Path out = target.resolve(relative);
        if (Files.isDirectory(p)) Files.createDirectories(out);
        else { Files.createDirectories(out.getParent()); Files.createLink(out, p); }
      }
    }
  }
  private static void replace(Path path, byte[] bytes) throws Exception {
    Files.delete(path); Files.write(path, bytes); // Never alter an input through a hard link.
  }
  static int validate(File tool, File directory) throws IOException {
    try {
      Process p = new ProcessBuilder(tool.getAbsolutePath(), directory.getAbsolutePath()).redirectErrorStream(true).start();
      byte[] bytes;
      try (java.io.InputStream in = p.getInputStream(); java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream()) {
        byte[] buffer = new byte[4096]; for (int n; (n=in.read(buffer)) >= 0;) out.write(buffer,0,n);
        bytes=out.toByteArray();
      }
      int code=p.waitFor(); String text=new String(bytes,StandardCharsets.UTF_8).trim();
      if (code != 0) throw new IOException("Native validator failed: " + text);
      return Integer.parseInt(text);
    } catch (InterruptedException e) { Thread.currentThread().interrupt(); throw new IOException(e); }
  }
  public static void main(String[] args) throws Exception {
    Path source = new File(args[0]).toPath(), work = new File(args[1]).toPath();
    File tool = new File(args[2]);
    Files.createDirectories(work);
    Hd2SpritePack.Validator validator = directory -> validate(tool, directory);
    int count = validator.validate(source.toFile());
    need(count > 0, "Base Remastered validation failed");
    need(!CarbotPack141.available(null), "Null generation exposes Carbot");
    File missing = work.resolve("absent").toFile(); missing.mkdirs();
    need(CarbotPack141.prepare(missing, count, validator, GO).isEmpty(), "Absent Carbot is not optional");
    need(!CarbotPack141.available(missing), "Absent data exposes Carbot");

    Path actual = work.resolve("actual"); linkTree(source, actual);
    String summary = CarbotPack141.prepare(actual.toFile(), count, validator, GO);
    need(summary.equals("Carbot graphics installed."), "Authentic data rejected: " + summary);
    need(CarbotPack141.available(actual.toFile()), "Validated view not available");
    Path view = actual.resolve(CarbotPack141.VIEW);
    need(validator.validate(view.toFile()) == count, "Carbot coverage differs from normal");
    need(!Files.exists(view.resolve("classic")), "Classic simulation content leaked into view");
    need(!Files.exists(view.resolve("carbot")), "Unnormalized Carbot files leaked into view");
    need(Files.isSameFile(view.resolve("font/blizzard-regular.ttf"), actual.resolve("font/blizzard-regular.ttf")), "Shared fonts duplicated");
    need(Files.isSameFile(view.resolve("main_000.anim"), actual.resolve("hd2/anim/carbot/main_000.anim")), "Carbot sprite not selected");
    need(Files.isSameFile(view.resolve("main_027.anim"), actual.resolve("hd2/anim/carbot/main_011.anim")), "Carbot sprite alias not resolved");
    need(Files.isSameFile(view.resolve("hd2/portrait/tmarine/tmafid00.webm"), actual.resolve("carbot/portrait/tmarine/tmafid00.webm")), "Carbot portrait not selected");
    need(Files.isSameFile(view.resolve("glue/campaign/terr.webm"), actual.resolve("carbot/glue/campaign/terr.webm")), "Carbot menu movie not selected");
    need(Files.isSameFile(view.resolve("hd2/glue/campaign/terr.webm"), actual.resolve("carbot/glue/campaign/terr.webm")), "HD movie resolution bypasses Carbot");
    need(Files.isSameFile(view.resolve("anim/main.lit"), actual.resolve("anim/carbot/main.lit")), "Normal lighting mixed into Carbot");
    need(Files.isSameFile(view.resolve("tileset/badlands.fol"), actual.resolve("carbot/tileset/badlands.fol")), "Normal foliage mixed into Carbot");
    byte[] hidden = Files.readAllBytes(view.resolve("carbot-hidden-shadows.bin"));
    int hiddenCount = 0; for (byte value : hidden) if(value == 1) ++hiddenCount;
    need(hidden.length == 999 && hiddenCount == 35 && hidden[106] == 1, "Authored missing shadows not suppressed");
    need(!Files.exists(view.resolve("main_106.anim")), "A stock shadow slipped into Carbot");
    need(!Files.exists(view.resolve("tileset/desert.vx4ex")), "Carbot data altered simulation terrain");

    Path empty = work.resolve("empty"); Files.createDirectories(empty.resolve(CarbotPack141.VIEW));
    Files.copy(view.resolve("carbot-ready141"), empty.resolve(CarbotPack141.VIEW + "/carbot-ready141"));
    need(!CarbotPack141.available(empty.toFile()), "An empty view can forge availability");
    Path critical = view.resolve("hd2/tileset/ice.dds.vr4"); Files.delete(critical);
    need(!CarbotPack141.available(actual.toFile()), "Missing critical terrain still available");
    Files.createLink(critical, actual.resolve("hd2/carbot/tileset/ice.dds.vr4"));
    need(CarbotPack141.available(actual.toFile()), "Restored terrain not available");
    Path marker = view.resolve("carbot-ready141"), markerBackup = work.resolve("marker-backup"); Files.move(marker, markerBackup);
    Files.createSymbolicLink(marker, markerBackup);
    need(!CarbotPack141.available(actual.toFile()), "Marker symlink accepted");
    Files.delete(marker); Files.move(markerBackup, marker);

    for (String name : Arrays.asList("missing-sprite", "missing-portrait", "missing-terrain", "bad-texture", "bad-movie", "bad-manifest", "bad-alias", "cancel")) {
      Path root = work.resolve(name); linkTree(source, root);
      if (name.equals("missing-sprite")) Files.delete(root.resolve("hd2/anim/carbot/main_000.anim"));
      if (name.equals("missing-portrait")) Files.delete(root.resolve("carbot/portrait/tmarine/tmafid00.webm"));
      if (name.equals("missing-terrain")) Files.delete(root.resolve("hd2/carbot/tileset/ice.dds.vr4"));
      if (name.equals("bad-texture")) replace(root.resolve("hd2/carbot/game/consoles/terran/console_center.dds"), new byte[128]);
      if (name.equals("bad-movie")) replace(root.resolve("carbot/portrait/tmarine/tmafid00.webm"), new byte[128]);
      if (name.equals("bad-manifest")) replace(root.resolve("hd2/anim/carbot/skin.json"), "{\"id\":2,\"imageList\":[0,1.5]}".getBytes(StandardCharsets.UTF_8));
      if (name.equals("bad-alias")) {
        byte[] rel = Files.readAllBytes(root.resolve("images.rel")); rel[27*8+4]=27; rel[27*8+5]=0;
        replace(root.resolve("images.rel"), rel);
      }
      boolean cancelled = false;
      try {
        String result = CarbotPack141.prepare(root.toFile(), count, validator,
            name.equals("cancel") ? (message, done, total) -> !message.startsWith("Preparing Carbot") || done < 3 : GO);
        if (name.equals("missing-sprite")) {
          need(CarbotPack141.available(root.toFile()), "Missing skin sprite disabled installed skin");
          need(Files.isSameFile(root.resolve(CarbotPack141.VIEW).resolve("main_000.anim"),
                                root.resolve("main_000.anim")), "Missing skin sprite must use base animation");
          Hd2SpritePack.removeGeneration(root.toFile());
          continue;
        }
        need(!result.equals("Carbot graphics installed."), name + " accepted");
      } catch (IOException error) { cancelled = true; need(name.equals("cancel"), name + " should not prevent normal HD import"); }
      need(!name.equals("cancel") || cancelled, "Cancellation swallowed");
      need(!CarbotPack141.available(root.toFile()) && !Files.exists(root.resolve(CarbotPack141.VIEW)), name + " published partial view");
      if (!name.equals("bad-alias")) need(validator.validate(root.toFile()) == count, name + " damaged base Remastered data");
      Hd2SpritePack.removeGeneration(root.toFile());
    }

    for (String path : Arrays.asList("hd2/anim/carbot/skin.json", "carbot/portrait/tmarine/tmafid00.webm", "carbot/glue/campaign/terr.webm", "carbot/tileset/foliage.bin", "anim/carbot/main.lit"))
      need(CarbotPack141.sourcePath(path) && RemasteredPack.archiveCandidate("Wrapper/" + path, 100), "Carbot archive path dropped: " + path);
    for (String path : Arrays.asList("carbot/arr/units.dat", "carbot/scripts/iscript.bin", "carbot/account.txt", "carbot-render141/carbot-ready141"))
      need(!CarbotPack141.sourcePath(path) && !RemasteredPack.archiveCandidate(path, 100), "Untrusted skin content admitted: " + path);

    Path archiveRoot = work.resolve("archive"), staged = work.resolve("staged"); Files.createDirectories(archiveRoot); Files.createDirectories(staged);
    List<RemasteredPack.ArchiveFile> files = new ArrayList<>();
    for (String path : Arrays.asList("Wrapper/HD2/anim/main_000.anim", "Wrapper/HD2/anim/carbot/main_000.anim", "Wrapper/HD2/anim/carbot/skin.json", "Wrapper/carbot/portrait/test.webm")) {
      Path input=staged.resolve(Integer.toString(files.size())); Files.write(input,new byte[]{1});
      files.add(new RemasteredPack.ArchiveFile(path,input.toFile(),1));
    }
    RemasteredPack.stageArchive(files,null,archiveRoot.toFile(),GO);
    need(Files.exists(archiveRoot.resolve("main_000.anim")) && Files.exists(archiveRoot.resolve("hd2/anim/carbot/main_000.anim")), "Skin sprite confused wrapper detection");

    System.out.println("RESULT {\"passed\":true,\"checks\":" + checks + ",\"spriteCoverage\":" + count
        + ",\"hiddenShadows\":" + hiddenCount + ",\"authenticCarbot\":true,\"physicalAndroid\":false}");
    System.out.println("VIEW " + view.toAbsolutePath());
  }
}
