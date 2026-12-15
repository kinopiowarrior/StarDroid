package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Validated game-data batches from raw MPQs, ZIPs or normalized RAR volumes. */
final class GameContentImport {
  static final long MAX_EXPANDED = 6L << 30, MAX_FILE = 2L << 30;
  static final ArchiveImports.Limits LIMITS = new ArchiveImports.Limits(4L << 30, MAX_EXPANDED, MAX_FILE, 4096);
  static boolean accept(String relative, long size) throws IOException {
    String name = relative.replace('\\', '/').toLowerCase(Locale.ROOT);
    String leaf = basename(name);
    if (GameImportSource1910.marker(name)) return size <= 65536;
    long bound = leaf.equals("manifest.json") ? 131072L : leaf.equals("header.bin") ? 32L
        : (leaf.equals("hash-table.bin") || leaf.equals("block-table.bin")) ? 8L << 20
        : name.matches("(?:.*/)?blocks/[0-9]+\\.bin") ? 128L << 20 : canonical(name) != null ? 512L << 20 : MAX_FILE;
    if (size > bound) throw new IOException("The archive contains an oversized " + leaf + ".");
    return name.endsWith(".mpq") || installArchiveName(name) || archiveName(name) || name.endsWith("/manifest.json") || name.equals("manifest.json")
        || name.endsWith("/header.bin") || name.equals("header.bin") || name.endsWith("/hash-table.bin") || name.equals("hash-table.bin")
        || name.endsWith("/block-table.bin") || name.equals("block-table.bin") || name.matches("(?:.*/)?blocks/[0-9]+\\.bin");
  }
  static String canonical(String name) {
    name = basename(name).replaceAll("(?i)\\s*\\(\\d+\\)(?=\\.mpq$)", "");
    for (String candidate : new String[]{"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"})
      if (candidate.equalsIgnoreCase(name)) return candidate;
    return null;
  }
  static void recover(File gameDirectory) throws IOException { ContentImportTransaction.recover(gameDirectory); }
  static String install(ArchiveImports.Prepared prepared, String sourceName, File gameDirectory,
                        GameContent.Names names, ArchiveImports.Progress progress) throws IOException {
    try (ContentImportTransaction transaction = ContentImportTransaction.begin(gameDirectory)) {
      Session session = new Session(transaction, gameDirectory, names, progress);
      session.consume(prepared, sourceName, 0);
      if (session.targets.isEmpty()) throw new IOException("No supported MPQs or prepared campaign, music, story or cinematic bundles were found.");
      session.report("Installing validated game data…", 0, 0);
      CoreImport175.stage(gameDirectory, transaction.output());
      transaction.commit();
      return String.join("\n", session.messages);
    }
  }
  private static boolean installArchiveName(String name) {
    return basename(name).toLowerCase(Locale.ROOT).matches("install(?:\\s*\\([0-9]+\\))?\\.exe");
  }
  private static boolean archiveName(String name) {
    return name.toLowerCase(Locale.ROOT).matches(".*(?:\\.zip|\\.rar|\\.[r-z][0-9]{2})$");
  }
  private static String basename(String name) {
    name = name.replace('\\', '/'); return name.substring(name.lastIndexOf('/') + 1);
  }
  private static final class Session {
    final ContentImportTransaction transaction;
    final File current, output;
    final GameContent.Names names;
    final ArchiveImports.Progress progress;
    final Set<String> targets = new HashSet<String>();
    final List<String> messages = new ArrayList<String>();
    long expanded;
    Session(ContentImportTransaction transaction, File current, GameContent.Names names, ArchiveImports.Progress progress) {
      this.transaction = transaction; this.current = current; this.output = transaction.output(); this.names = names; this.progress = progress;
    }
    void report(String message, long done, long total) throws IOException {
      if (progress != null && !progress.update(message, done, total)) throw new IOException("Import cancelled.");
    }
    void consume(ArchiveImports.Prepared prepared, String sourceName, int depth) throws IOException {
      GameImportSource1910.check(prepared, progress);
      Map<String, ArchiveImports.Entry> files = new LinkedHashMap<String, ArchiveImports.Entry>();
      for (ArchiveImports.Entry entry : prepared.files) {
        if (!Files.isRegularFile(entry.file.toPath(), LinkOption.NOFOLLOW_LINKS) || entry.size != entry.file.length())
          throw new IOException("The staged import changed while it was being read.");
        if (entry.size < 0 || entry.size > MAX_FILE || expanded > MAX_EXPANDED - entry.size)
          throw new IOException("The game-data archive expands beyond its size limit.");
        expanded += entry.size;
        String key = entry.name.replace('\\', '/').toLowerCase(Locale.ROOT);
        if (files.put(key, entry) != null) throw new IOException("Duplicate game-data filenames in the archive.");
      }
      if (!prepared.archive && prepared.files.size() == 1) {
        ArchiveImports.Entry entry = prepared.files.get(0);
        installMpq(entry.file, sourceName); return;
      }
      Set<String> consumed = new HashSet<String>();
      for (Map.Entry<String, ArchiveImports.Entry> item : files.entrySet()) {
        String key = item.getKey();
        if (!key.equals("manifest.json") && !key.endsWith("/manifest.json")) continue;
        String prefix = key.substring(0, key.length() - "manifest.json".length());
        installBundle(files, prefix, sourceName, item.getValue());
        for (String path : files.keySet()) if (path.startsWith(prefix) && bundleResource(path.substring(prefix.length()))) consumed.add(path);
      }
      Map<String, List<ArchiveImports.Source>> nested = new LinkedHashMap<String, List<ArchiveImports.Source>>();
      for (Map.Entry<String, ArchiveImports.Entry> item : files.entrySet()) {
        if (consumed.contains(item.getKey())) continue;
        final ArchiveImports.Entry entry = item.getValue();
        if (item.getKey().endsWith(".mpq") || installArchiveName(item.getKey())) installMpq(entry.file, entry.name);
        else if (archiveName(item.getKey())) {
          String key = item.getKey(); String parent = key.substring(0, key.lastIndexOf('/') + 1);
          List<ArchiveImports.Source> siblings = nested.get(parent);
          if (siblings == null) { siblings = new ArrayList<ArchiveImports.Source>(); nested.put(parent, siblings); }
          siblings.add(new ArchiveImports.Source() {
            public String name() { return basename(entry.name); }
            public InputStream open() throws IOException { return new FileInputStream(entry.file); }
          });
        }
      }
      if (!nested.isEmpty()) {
        if (depth >= 2) throw new IOException("The archive has too many nested archives.");
        for (List<ArchiveImports.Source> siblings : nested.values()) for (ArchiveImports.Group group : ArchiveImports.groups(siblings)) {
          long remaining = MAX_EXPANDED - expanded;
          if (remaining < 1) throw new IOException("Nested game data exceeds its total size limit.");
          ArchiveImports.Limits nestedLimits = new ArchiveImports.Limits(4L << 30, remaining, Math.min(MAX_FILE, remaining), 4096);
          try (ArchiveImports.Prepared unpacked = ArchiveImports.prepare(group, transaction.scratch(), nestedLimits,
              GameContentImport::accept, progress)) { consume(unpacked, group.name, depth + 1); }
        }
      }
    }
    void reserve(String name) throws IOException {
      if (!targets.add(name.toLowerCase(Locale.ROOT))) throw new IOException("More than one selected item replaces " + name + ". Import those items separately.");
    }
    void installMpq(File file, String sourceName) throws IOException {
      String core = canonical(sourceName);
      if (core != null) {
        reserve("mpq/" + core);
        File mpq = new File(output, "mpq"); if (!mpq.isDirectory() && !mpq.mkdir()) throw new IOException("Cannot stage game data.");
        File target = new File(mpq, core); copy(file, target, 512L << 20, core);
        GameImportSource1910.checkCore(target);
        try (FileInputStream in = new FileInputStream(target)) {
          byte[] header = new byte[4];
          if (target.length() < 32 || in.read(header) != 4 || header[0] != 'M' || header[1] != 'P' || header[2] != 'Q' || (header[3] != 26 && header[3] != 27))
            throw new IOException(core + " is not a valid MPQ archive.");
        }
        messages.add("Imported " + core + "."); return;
      }
      try (FileInputStream in = new FileInputStream(file)) {
        boolean expansion = MissionBundle.expansionArchive(in.getChannel());
        for (Object[] row : CampaignCatalog.ALL) {
          int code = (Integer) row[0]; if (CampaignCatalog.expansion(code) == expansion) reserve(CampaignData.filename(CampaignCatalog.id(code)));
        }
        reserve(expansion ? "StarDroid-Music-BroodWar.zip" : MusicData.NAME);
        reserve(expansion ? "StarDroid-Story-BroodWar.zip" : StoryData.NAME);
        reserve(expansion ? StoryData.EXP_MOVIES : StoryData.MOVIES);
        if (!expansion) { reserve(InterfaceData.NAME); seedInterface(); }
        String result = GameContent.install(in.getChannel(), output, expansion, names, message -> {
          try { report(message, 0, 0); } catch (IOException error) { throw new UncheckedIOException(error); }
        }, true);
        messages.add(result);
      }
    }
    void seedInterface() throws IOException {
      File staged = new File(output, InterfaceData.NAME); if (staged.exists()) return;
      File existing = new File(current, InterfaceData.NAME);
      if (!existing.exists()) existing = new File(current, "OpenBW-Interface.zip");
      if (Files.exists(existing.toPath(), LinkOption.NOFOLLOW_LINKS)) {
        if (!Files.isRegularFile(existing.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("The current interface path is not a normal file.");
        copy(existing, staged, 20L << 20, "Existing interface");
      }
    }
    void installBundle(Map<String, ArchiveImports.Entry> files, String prefix, String sourceName, ArchiveImports.Entry manifest) throws IOException {
      JSONObject object;
      try {
        object = new JSONObject(new String(read(manifest.file, 131072), "UTF-8"));
        String format = object.getString("format"), target;
        boolean movies = format.equals("openbw-cinematic-bundle-v1"), expansion = expansionName(sourceName) || expansionName(prefix.isEmpty() ? "" : prefix.substring(0, prefix.length() - 1));
        if (format.equals("openbw-mission-bundle-v1")) {
          String mission = object.getString("mission");
          if (!CampaignCatalog.supported(mission)) throw new IOException("Unsupported campaign mission.");
          target = CampaignData.filename(mission);
        } else if (format.equals("openbw-music-bundle-v1")) target = expansion ? "StarDroid-Music-BroodWar.zip" : MusicData.NAME;
        else if (format.equals("openbw-story-bundle-v1")) target = expansion ? "StarDroid-Story-BroodWar.zip" : StoryData.NAME;
        else if (movies) target = expansion ? StoryData.EXP_MOVIES : StoryData.MOVIES;
        else if (format.equals("openbw-interface-bundle-v1")) target = InterfaceData.NAME;
        else throw new IOException("This archive contains an unsupported prepared-content manifest.");
        reserve(target);
        LinkedHashSet<String> required = new LinkedHashSet<String>(Arrays.asList("manifest.json", "header.bin", "hash-table.bin", "block-table.bin"));
        JSONArray entries = object.getJSONArray("entries");
        if (entries.length() < 1 || entries.length() > 256) throw new IOException("Invalid prepared-content entries.");
        for (int i = 0; i < entries.length(); i++) {
          int block = entries.getJSONObject(i).getInt("block");
          if (block < 0 || block > 524287 || !required.add("blocks/" + block + ".bin")) throw new IOException("Invalid prepared-content block.");
        }
        File rebuilt = File.createTempFile("prepared-", ".zip", transaction.scratch());
        try {
          long total = 0;
          try (FileOutputStream raw = new FileOutputStream(rebuilt); ZipOutputStream zip = new ZipOutputStream(raw)) {
            zip.setLevel(0); byte[] buffer = new byte[65536];
            for (String relative : required) {
              ArchiveImports.Entry entry = files.get(prefix + relative);
              if (entry == null) throw new IOException("Prepared content is missing " + relative + ".");
              total += entry.size; if (total > 768L << 20) throw new IOException("Prepared content is too large.");
              report("Preparing " + target + "…", total, 0);
              zip.putNextEntry(new ZipEntry(relative));
              try (InputStream in = new FileInputStream(entry.file)) { int n; while ((n = in.read(buffer)) != -1) zip.write(buffer, 0, n); }
              zip.closeEntry();
            }
            zip.finish(); raw.getFD().sync();
          }
          File destination = new File(output, target);
          if (format.equals("openbw-mission-bundle-v1")) {
            try (InputStream in = new FileInputStream(rebuilt)) { CampaignData.copy(in, destination); }
          } else if (format.equals("openbw-music-bundle-v1")) MusicData.install(rebuilt, destination);
          else if (format.equals("openbw-interface-bundle-v1")) { seedInterface(); InterfaceData.install(rebuilt, destination); }
          else StoryData.install(rebuilt, destination, movies);
          messages.add("Imported " + target + ".");
        } finally { rebuilt.delete(); }
      } catch (JSONException error) { throw new IOException("Invalid prepared-content manifest.", error); }
    }
    void copy(File source, File target, long limit, String label) throws IOException {
      if (source.length() < 1 || source.length() > limit) throw new IOException(label + " exceeds its import size limit.");
      try (InputStream in = new FileInputStream(source); FileOutputStream out = new FileOutputStream(target)) {
        byte[] buffer = new byte[65536]; long total = 0, last = 0; int n;
        while ((n = in.read(buffer)) != -1) {
          if (total > limit - n) throw new IOException(label + " exceeds its import size limit.");
          out.write(buffer, 0, n); total += n;
          if (total - last >= 4L << 20) { report("Reading " + label + "…", total, source.length()); last = total; }
        }
        out.getFD().sync();
      }
    }
  }
  private static boolean bundleResource(String path) {
    return path.equals("manifest.json") || path.equals("header.bin") || path.equals("hash-table.bin") || path.equals("block-table.bin") || path.matches("blocks/[0-9]+\\.bin");
  }
  private static boolean expansionName(String name) {
    return basename(name).toLowerCase(Locale.ROOT).matches("(?:stardroid|openbw)-(?:music|story|cinematics)-broodwar(?:\\.(?:zip|rar|part[0-9]+\\.rar|[r-z][0-9]{2}))?");
  }
  private static byte[] read(File source, int limit) throws IOException {
    if (source.length() < 1 || source.length() > limit) throw new IOException("Missing or oversized prepared-content manifest.");
    try (InputStream in = new FileInputStream(source); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
      byte[] buffer = new byte[4096]; int n;
      while ((n = in.read(buffer)) != -1) { if (out.size() > limit - n) throw new IOException("Prepared-content manifest is too large."); out.write(buffer, 0, n); }
      return out.toByteArray();
    }
  }
  private GameContentImport() {}
}
