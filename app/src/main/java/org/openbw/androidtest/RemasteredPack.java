package org.openbw.androidtest;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/** Transactional import of a local StarCraft installation or extracted graphics archive. */
final class RemasteredPack {
  static final long MAX_BYTES = 32L << 30;
  static final long MAX_FILE = 4L << 30;
  static final long SPACE_RESERVE = 128L << 20;
  static final int MAX_ENTRIES = 100000;

  interface Progress {
    /** False asks the current copy/extraction to stop before publishing the new pack. */
    boolean update(String message, long completed, long total);
  }
  interface Source {
    void copyTo(File target, Progress progress) throws IOException;
    default SourceView open(File staging, Progress progress) throws IOException {
      copyTo(staging, progress);
      return new SourceView(staging);
    }
  }

  /** The input directory can contain short-lived capabilities for a selected document tree. */
  static class SourceView implements AutoCloseable {
    final File directory;
    SourceView(File directory) { this.directory = directory; }
    @Override public void close() {}
  }
  interface Extractor { int extract(File installation, File target, Progress progress) throws IOException; }
  interface Companion { Prepared prepare(File generation, Progress progress) throws IOException; }
  interface Prepared extends AutoCloseable {
    String summary();
    default File stageGraphicsPointer(File root) throws IOException { return null; }
    void commit() throws IOException;
    void close() throws IOException;
  }

  static final class Result {
    final int sprites;
    final boolean terrain;
    final boolean interfaceArt;
    final boolean portraits;
    String contentSummary = "";
    String carbotSummary = "";
    Result(File directory, int sprites) {
      this.sprites = sprites;
      terrain = new File(directory, "hd2/tileset").isDirectory();
      interfaceArt = new File(directory, "hd2/game").isDirectory();
      portraits = new File(directory, "portrait").isDirectory() || new File(directory, "hd2/portrait").isDirectory();
    }
    String summary() {
      return "Remastered graphics installed. " + sprites + " sprite animation types"
          + (terrain ? ", terrain" : "") + (interfaceArt ? ", interface" : "")
          + (portraits ? ", portraits" : "") + "." + (carbotSummary.isEmpty() ? "" : "\n" + carbotSummary)
          + (contentSummary.isEmpty() ? "" : "\n" + contentSummary);
    }
  }

  static void check(Progress progress, String message, long done, long total) throws IOException {
    if (Thread.currentThread().isInterrupted() || !progress.update(message, done, total))
      throw new IOException("Import cancelled. Your previous graphics are unchanged.");
  }

  static String safePath(String value) throws IOException {
    String path = value.replace('\\', '/');
    if (path.isEmpty() || path.length() > 1024 || path.startsWith("/")
        || path.indexOf(':') >= 0 || path.indexOf('\0') >= 0)
      throw new IOException("Invalid archive path.");
    String[] parts = path.split("/", -1);
    for (int i = 0; i < parts.length; i++) {
      String part = parts[i];
      if (part.equals("..") || part.equals(".") || (part.isEmpty() && i != parts.length - 1))
        throw new IOException("Invalid archive path.");
    }
    return path.toLowerCase(Locale.ROOT);
  }

  static long requireSpace(File directory, long additional) throws IOException {
    if (!directory.isDirectory()) throw new IOException("Game data storage is unavailable.");
    long free = directory.getUsableSpace();
    if (additional < 0 || additional > MAX_BYTES) throw new IOException("Selected data exceeds the import size limit.");
    if (free < SPACE_RESERVE || additional > free - SPACE_RESERVE)
      throw new IOException("Not enough free space on the selected game data storage.\nAvailable: " + (free >> 20)
          + " MiB\nRequired for this step: " + ((additional + SPACE_RESERVE + 1048575) >> 20) + " MiB");
    return free - SPACE_RESERVE;
  }

  static long copy(InputStream in, File target, long expected, long maximum,
                   Progress progress, String message, long done, long total, CRC32 crc) throws IOException {
    Files.createDirectories(target.getParentFile().toPath());
    byte[] buffer = new byte[256 * 1024];
    long count = 0, nextSpaceCheck = 0;
    try (FileOutputStream out = new FileOutputStream(target)) {
      for (int n; (n = in.read(buffer)) != -1;) {
        if (n == 0) continue;
        if (count > maximum - n) throw new IOException("Selected data exceeds the import size limit.");
        if (count >= nextSpaceCheck) {
          long limit = expected >= 0 ? Math.min(maximum, expected) : maximum;
          long remaining = Math.max(n, limit - count);
          long free = requireSpace(target.getParentFile(), n);
          nextSpaceCheck = count + Math.min(remaining, Math.min(8L << 20, free));
        }
        check(progress, message, done + count, total);
        out.write(buffer, 0, n);
        if (crc != null) crc.update(buffer, 0, n);
        count += n;
      }
      if (expected >= 0 && count != expected) throw new IOException("An input file is incomplete. Copy it again and retry.");
      out.getFD().sync();
    }
    return count;
  }

  static String assetPath(String name) {
    if (name.equals("sd/tileset/platform.spk")) return name;
    if (name.equals("locale-info149.json") || name.equals("source-build.info")) return name;
    if (RemasteredLocales149.localizedAsset(name)) return name;
    if (CarbotPack141.sourcePath(name)) return name;
    if (name.matches("hd2/anim/main_[0-9]{3}\\.anim")) return name.substring(9);
    if (name.matches("main_[0-9]{3}\\.anim")) return name;
    if (name.equals("images.rel") || name.equals("sd/images.rel") || name.equals("anim/main.lit")) return name;
    if (name.matches("arr/(images|portdata)\\.(dat|tbl)")) return name;
    if (name.startsWith("classic-webm/") && name.endsWith(".webm")) return name;
    if (name.startsWith("hd2/") || name.startsWith("portrait/")
        || (name.startsWith("glue/") && name.endsWith(".webm"))) return name;
    if (name.matches("interstitials/[a-z0-9_/-]+\\.webm")
        || name.matches("interstitials/sounds/[a-z0-9_-]+\\.wav")
        || name.matches("font/[a-z0-9_.-]+\\.(ttf|otf|fnt|dds|krf)")
        || name.matches("sd/rez/[a-z0-9_.-]+\\.ui\\.json")
        || name.equals("rez/flc.json")
        || name.matches("locales/[a-z]{4}/assets/rez/[a-z0-9_.-]+\\.(txt|json)")
        || name.equals("tileset/foliage.bin")
        || name.matches("tileset/(badlands|platform|install|ashworld|jungle|desert|ice|twilight)\\.fol")) return name;
    return null;
  }

  /** An already extracted private file. Moving it retains one expanded copy. */
  static final class ArchiveFile {
    final String name;
    final File file;
    final long size;
    ArchiveFile(String name, File file, long size) { this.name = name; this.file = file; this.size = size; }
  }

  private static String dataPrefix(String name) {
    if (name.startsWith("data/")) return "";
    int at = name.indexOf("/data/");
    return at < 0 ? null : name.substring(0, at + 1);
  }

  private static String spritePrefix(String name) {
    String marker = "hd2/anim/";
    int at = name.indexOf(marker);
    if (at >= 0 && (at == 0 || name.charAt(at - 1) == '/')
        && name.substring(at + marker.length()).matches("(?:(?:carbot|presale)/)?main_[0-9]{3}\\.anim"))
      return name.substring(0, at);
    int slash = name.lastIndexOf('/');
    return name.substring(slash + 1).matches("main_[0-9]{3}\\.anim") ? name.substring(0, slash + 1) : null;
  }

  static boolean archiveCandidate(String raw, long size) throws IOException {
    String name = safePath(raw);
    if (name.equals(".build.info") || name.endsWith("/.build.info")) {
      if (size > (1L << 20)) throw new IOException("Invalid .build.info file.");
      return true;
    }
    if (dataPrefix(name) != null) return true;
    // The installation/graphics root can be wrapped in one or more folders.
    for (int at = 0; at < name.length();) {
      if (assetPath(name.substring(at)) != null) return true;
      int slash = name.indexOf('/', at);
      if (slash < 0) break;
      at = slash + 1;
    }
    return false;
  }

  static void stageArchive(List<ArchiveFile> files, ArchiveFile companion,
                           File target, Progress progress) throws IOException {
    if (files.size() > MAX_ENTRIES) throw new IOException("The archive contains too many files.");
    String prefix = null;
    boolean installation = false;
    for (ArchiveFile file : files) {
      String name = safePath(file.name);
      if (name.equals(".build.info") || name.endsWith("/.build.info")) {
        if (prefix != null || companion != null)
          throw new IOException("Choose one StarCraft installation and only one .build.info file.");
        prefix = name.substring(0, name.length() - 11);
        installation = true;
      }
    }
    if (companion != null) {
      if (!safePath(companion.name).equals(".build.info")) throw new IOException("Select the installation's .build.info file.");
      for (ArchiveFile file : files) {
        String found = dataPrefix(safePath(file.name));
        if (found == null) continue;
        if (prefix != null && !prefix.equals(found)) throw new IOException("Choose an archive with only one Data folder.");
        prefix = found;
      }
      if (prefix == null) throw new IOException("The selected archive does not contain the StarCraft Data folder.");
      installation = true;
    }
    if (prefix == null) {
      for (ArchiveFile file : files) {
        String found = spritePrefix(safePath(file.name));
        if (found == null) continue;
        if (prefix != null && !prefix.equals(found)) throw new IOException("Choose an archive with only one graphics folder.");
        prefix = found;
      }
    }
    if (prefix == null) {
      for (ArchiveFile file : files) if (dataPrefix(safePath(file.name)) != null)
        throw new IOException(".build.info is missing. Select it together with the archive and all its parts.");
      throw new IOException("Archive needs .build.info and Data, or an extracted HD2 graphics folder.");
    }
    Map<String, ArchiveFile> outputs = new LinkedHashMap<>();
    if (companion != null) outputs.put(".build.info", companion);
    for (ArchiveFile file : files) {
      String name = safePath(file.name);
      if (!name.startsWith(prefix)) continue;
      String relative = name.substring(prefix.length());
      String output = installation ? (relative.equals(".build.info") ? relative
          : relative.startsWith("data/") ? "Data/" + relative.substring(5) : null) : assetPath(relative);
      if (output == null) continue;
      if (outputs.put(output, file) != null) throw new IOException("The archive contains duplicate graphics files.");
    }
    long total = 0;
    boolean data = false;
    for (Map.Entry<String, ArchiveFile> output : outputs.entrySet()) {
      ArchiveFile file = output.getValue();
      long limit = output.getKey().equals(".build.info") ? 1L << 20 : MAX_FILE;
      if (file.size < 0 || file.size > limit || total > MAX_BYTES - file.size
          || !file.file.isFile() || Files.isSymbolicLink(file.file.toPath()) || file.file.length() != file.size)
        throw new IOException("The archive contains an oversized or incomplete file.");
      total += file.size;
      data |= output.getKey().startsWith("Data/");
    }
    if (installation && !data) throw new IOException("Data folder is missing from the selected archive.");
    requireSpace(target, 0); // Expanded files already exist on the same private filesystem.
    long done = 0;
    for (Map.Entry<String, ArchiveFile> output : outputs.entrySet()) {
      check(progress, "Preparing Remastered graphics…", done, total);
      File destination = new File(target, output.getKey());
      Files.createDirectories(destination.getParentFile().toPath());
      Files.move(output.getValue().file.toPath(), destination.toPath());
      done += output.getValue().size;
    }
    check(progress, "Preparing Remastered graphics…", done, total);
  }

  static Source archiveSource(List<ArchiveImports.Source> sources, File cache) {
    // Snapshot the selection before the activity can replace its pending picker state.
    final List<ArchiveImports.Source> selected = new ArrayList<>(sources);
    return (target, progress) -> {
      List<ArchiveImports.Group> groups = ArchiveImports.groups(selected);
      ArchiveImports.Group archive = null, metadata = null;
      for (ArchiveImports.Group group : groups) {
        if (safePath(group.name).equals(".build.info")) {
          if (metadata != null) throw new IOException("Select only one .build.info file.");
          metadata = group;
        } else {
          String name = group.name.toLowerCase(Locale.ROOT);
          if (archive != null || !(name.endsWith(".zip") || name.endsWith(".rar") || name.matches(".*\\.r[0-9]{2}")))
            throw new IOException("Choose one ZIP or RAR archive, including all its parts.");
          archive = group;
        }
      }
      if (archive == null) throw new IOException("Choose a ZIP or RAR graphics archive.");
      ArchiveImports.Progress callback = (message, done, total) -> {
        check(progress, message, done, total);
        return true;
      };
      ArchiveImports.Prepared info = null;
      try {
        ArchiveFile companion = null;
        if (metadata != null) {
          info = ArchiveImports.prepare(metadata, cache,
              new ArchiveImports.Limits(1L << 20, 1L << 20, 1L << 20, 1),
              (name, size) -> safePath(name).equals(".build.info"), callback);
          if (info.archive || info.files.size() != 1) throw new IOException("Select the installation's .build.info file.");
          ArchiveImports.Entry entry = info.files.get(0);
          companion = new ArchiveFile(entry.name, entry.file, entry.size);
        }
        try (ArchiveImports.Prepared prepared = ArchiveImports.prepare(archive, cache,
            new ArchiveImports.Limits(MAX_BYTES, MAX_BYTES, MAX_FILE, MAX_ENTRIES),
            RemasteredPack::archiveCandidate, callback)) {
          if (!prepared.archive) throw new IOException("Choose a ZIP or RAR graphics archive.");
          List<ArchiveFile> files = new ArrayList<>();
          for (ArchiveImports.Entry entry : prepared.files) files.add(new ArchiveFile(entry.name, entry.file, entry.size));
          stageArchive(files, companion, target, progress);
        }
      } finally {
        if (info != null) info.close();
      }
    };
  }

  static Source zipSource(InputStream input) {
    return (target, progress) -> {
      File archive = new File(target, "source.zip");
      copy(input, archive, -1, MAX_BYTES, progress, "Copying selected ZIP…", 0, 0, null);
      check(progress, "Checking ZIP…", 0, 0);
      ZipImportBounds.check(archive, MAX_ENTRIES, MAX_BYTES);
      try (ZipFile zip = new ZipFile(archive)) {
        if (zip.size() > MAX_ENTRIES) throw new IOException("The ZIP contains too many files.");
        String prefix = null;
        boolean installation = false;
        Enumeration<? extends ZipEntry> entries = zip.entries();
        while (entries.hasMoreElements()) {
          ZipEntry entry = entries.nextElement();
          String name = safePath(entry.getName());
          if (!entry.isDirectory() && (name.equals(".build.info") || name.endsWith("/.build.info"))) {
            if (prefix != null) throw new IOException("Choose a ZIP with only one StarCraft installation.");
            prefix = name.substring(0, name.length() - 11);
            installation = true;
          }
        }
        if (prefix == null) {
          entries = zip.entries();
          while (entries.hasMoreElements()) {
            String name = safePath(entries.nextElement().getName());
            int at = name.indexOf("hd2/anim/main_");
            if (at >= 0 && (at == 0 || name.charAt(at - 1) == '/')) {
              String found = name.substring(0, at);
              if (prefix != null && !prefix.equals(found))
                throw new IOException("Choose a ZIP with only one graphics folder.");
              prefix = found;
            }
          }
        }
        if (prefix == null) throw new IOException("ZIP needs .build.info and Data, or an extracted HD2 folder.");
        Set<String> written = new HashSet<>();
        long total = 0;
        entries = zip.entries();
        while (entries.hasMoreElements()) {
          ZipEntry entry = entries.nextElement();
          String name = safePath(entry.getName());
          if (entry.isDirectory() || !name.startsWith(prefix)) continue;
          String relative = name.substring(prefix.length());
          String output = installation ? (relative.equals(".build.info") ? relative
              : relative.startsWith("data/") ? "Data/" + relative.substring(5) : null) : assetPath(relative);
          if (output == null) continue;
          long size = entry.getSize();
          if (size < 0 || size > (output.equals(".build.info") ? (1L << 20) : MAX_FILE) || total > MAX_BYTES - size)
            throw new IOException("The ZIP contains an oversized or incomplete file.");
          total += size;
        }
        requireSpace(target, total);
        long done = 0;
        entries = zip.entries();
        while (entries.hasMoreElements()) {
          ZipEntry entry = entries.nextElement();
          String name = safePath(entry.getName());
          if (entry.isDirectory() || !name.startsWith(prefix)) continue;
          String relative = name.substring(prefix.length());
          String output = installation ? (relative.equals(".build.info") ? relative
              : relative.startsWith("data/") ? "Data/" + relative.substring(5) : null) : assetPath(relative);
          if (output == null) continue;
          if (!written.add(output)) throw new IOException("The ZIP contains duplicate graphics files.");
          CRC32 crc = new CRC32();
          try (InputStream in = zip.getInputStream(entry)) {
            done += copy(in, new File(target, output), entry.getSize(),
                output.equals(".build.info") ? (1L << 20) : MAX_FILE, progress,
                "Reading graphics ZIP…", done, total, crc);
          }
          if (entry.getCrc() != crc.getValue()) throw new IOException("The ZIP is damaged. Copy it again and retry.");
        }
      } finally {
        archive.delete();
      }
    };
  }

  static Result install(File root, Source source, Extractor extractor,
                        Hd2SpritePack.Validator validator, Progress progress) throws IOException {
    return install(root, source, extractor, validator, progress, null);
  }

  static Result install(File root, Source source, Extractor extractor,
                        Hd2SpritePack.Validator validator, Progress progress, Companion companion) throws IOException {
    return install(root, root, source, extractor, validator, progress, companion);
  }

  static Result install(File root, File readRoot, Source source, Extractor extractor,
                        Hd2SpritePack.Validator validator, Progress progress, Companion companion) throws IOException {
    synchronized (Hd2SpritePack.class) {
      Files.createDirectories(root.toPath());
      Hd2SpritePack.Selection oldSelection = Hd2SpritePack.selection(root);
      File previous = readRoot.equals(root) ? oldSelection.directory : Hd2SpritePack.current(readRoot);
      File[] stale = root.listFiles();
      if (stale == null) throw new IOException("Cannot open graphics storage.");
      for (File file : stale) {
        if ((file.getName().startsWith("import-") || file.getName().startsWith("pack-"))
            && !file.equals(previous)) Hd2SpritePack.removeGeneration(file);
      }
      File incoming = Files.createTempDirectory(root.toPath(), "import-").toFile();
      File stage = Files.createTempDirectory(root.toPath(), "pack-").toFile();
      boolean committed = false, selected = false;
      Prepared prepared = null;
      try {
        boolean installation160;
        try (SourceView view = source.open(incoming, progress)) {
          File input = view.directory;
          installation160 = new File(input, ".build.info").isFile();
          ImportGeneration160.requireSuitable(previous, installation160);
          if (installation160) {
            if (!new File(input, "Data").isDirectory())
              throw new IOException("Data folder is missing. Select the StarCraft folder containing Data and .build.info.");
            check(progress, "Reading Remastered graphics…", 0, 0);
            extractor.extract(input, stage, progress);
            Files.copy(new File(input, ".build.info").toPath(), new File(stage, "source-build.info").toPath());
          } else {
            File[] files = input.listFiles();
            if (files == null) throw new IOException("Cannot read imported graphics.");
            for (File file : files) Files.move(file.toPath(), new File(stage, file.getName()).toPath());
          }
        }
        // The extractor is finished with the staged installation. Reclaim it before building companion MPQs.
        Hd2SpritePack.removeGeneration(incoming);
        preserveClassicMovies(previous, stage, progress);
        check(progress, "Checking imported graphics…", 0, 0);
        int count = validator.validate(stage);
        if (count <= 0) throw new IOException("No usable Remastered sprites were found. The previous graphics are unchanged.");
        Result result = new Result(stage, count);
        result.carbotSummary = CarbotPack141.prepare(stage, count, validator, progress);
        if (companion != null) {
          prepared = companion.prepare(stage, progress);
          if (prepared != null) result.contentSummary = prepared.summary();
        }
        ImportGeneration160.validatePrepared(stage, installation160);
        Files.write(new File(stage, "pack-info.txt").toPath(), result.summary().getBytes(StandardCharsets.UTF_8));
        check(progress, "Finishing import…", 1, 1);
        // Publish the validated pointer and its companion MPQs in the same
        // rollback journal. A process kill can then recover the entire import.
        ImportGeneration160.committed(stage, installation160);
        File stagedPointer = prepared == null ? null : prepared.stageGraphicsPointer(root);
        if (stagedPointer != null) {
          Hd2SpritePack.select(stagedPointer, stage, true, oldSelection.carbot);
        } else {
          Hd2SpritePack.select(root, stage, true);
          selected = true;
        }
        if (prepared != null) prepared.commit();
        committed = true;
        // Retain the previous generation until the next import. A paused renderer may
        // still hold a lazy texture cache referring to it until graphics are activated.
        return result;
      } finally {
        try {
          if (!committed && selected) {
            if (oldSelection.directory != null) Hd2SpritePack.select(root, oldSelection.directory, oldSelection.enabled, oldSelection.carbot);
            else Files.deleteIfExists(new File(root, "current").toPath());
          }
        } finally {
          try { if (prepared != null) prepared.close(); }
          finally {
            Hd2SpritePack.removeGeneration(incoming);
            if (!committed && !stage.equals(Hd2SpritePack.current(root))) Hd2SpritePack.removeGeneration(stage);
          }
        }
      }
    }
  }

  /** SD movies belong to installed classic content as well as to this graphics pack. */
  static void preserveClassicMovies(File previous, File stage, Progress progress) throws IOException {
    if (previous == null) return;
    File old = new File(previous, "classic-webm");
    if (!old.exists()) return;
    if (!Files.isDirectory(old.toPath(), java.nio.file.LinkOption.NOFOLLOW_LINKS))
      throw new IOException("The installed classic animation folder is invalid.");
    List<java.nio.file.Path> files = new ArrayList<>();
    try (java.util.stream.Stream<java.nio.file.Path> paths = Files.walk(old.toPath())) {
      java.util.Iterator<java.nio.file.Path> iterator = paths.iterator();
      while (iterator.hasNext()) {
        java.nio.file.Path path = iterator.next();
        if (Files.isSymbolicLink(path)) throw new IOException("Classic animation paths cannot contain links.");
        if (Files.isRegularFile(path, java.nio.file.LinkOption.NOFOLLOW_LINKS)) files.add(path);
        if (files.size() > 4096) throw new IOException("Too many installed classic animations.");
      }
    }
    long total = 0;
    for (java.nio.file.Path path : files) {
      long size = Files.size(path);
      if (size < 1 || size > (128L << 20) || total > (512L << 20) - size) throw new IOException("Invalid installed classic animation size.");
      total += size;
    }
    for (int i = 0; i < files.size(); i++) {
      java.nio.file.Path path = files.get(i);
      String name = safePath(old.toPath().relativize(path).toString());
      if (!name.endsWith(".webm")) throw new IOException("Unexpected installed classic animation file.");
      File target = new File(stage, "classic-webm/" + name);
      if (target.exists()) continue;
      check(progress, "Keeping installed classic animations…", i, files.size());
      Files.createDirectories(target.getParentFile().toPath());
      try { Files.createLink(target.toPath(), path); }
      catch (UnsupportedOperationException | IOException unavailable) {
        if (Files.exists(target.toPath(), java.nio.file.LinkOption.NOFOLLOW_LINKS)) throw new IOException("Classic animation destination already exists.", unavailable);
        try (InputStream in = Files.newInputStream(path)) {
          copy(in, target, Files.size(path), 128L << 20, progress, "Keeping installed classic animations…", 0, 0, null);
        }
      }
    }
  }

  private RemasteredPack() {}
}
