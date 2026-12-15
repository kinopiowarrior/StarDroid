package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Install decoded Classic content, refreshing pre-1.9 conversions as one transaction. */
final class RemasteredClassic140 {
  private static final String[] CORE = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};

  static RemasteredPack.Prepared prepare(File generation, File gameDirectory,
      GameContent.Names names, RemasteredPack.Progress progress) throws IOException {
    File classic = new File(generation, "classic");
    if (!classic.isDirectory()) return new Prepared(null, "This graphics archive contains no classic game content.");
    // A full installation must regenerate old converted assets for the 1.9 refresh.
    // After that, graphics imports retain the existing core/campaign preference.
    boolean refresh175 = new File(generation, "source-build.info").isFile()
        && !CoreImport175.current(gameDirectory);
    List<String> missing = new ArrayList<>();
    boolean invalid = false;
    for (String name : CORE) {
      File existing = new File(new File(gameDirectory, "mpq"), name);
      if (!Files.exists(existing.toPath(), LinkOption.NOFOLLOW_LINKS)) missing.add(name);
      else if (!Files.isRegularFile(existing.toPath(), LinkOption.NOFOLLOW_LINKS) || existing.length() < 32) invalid = true;
    }
    if (!refresh175 && (invalid || missing.size() == 1 || missing.size() == 2)) {
      Hd2SpritePack.removeGeneration(classic);
      return new Prepared(null, "Remastered graphics installed. Classic game data was kept and was not combined with a different build. "
          + (invalid ? "Existing classic archives need repair. " : "Missing: " + String.join(", ", missing) + ". ")
          + "Import a complete matching set of classic game data to finish setup.");
    }
    if (!refresh175 && complete(gameDirectory)) {
      RemasteredLocales149.prepare(generation, gameDirectory, null, names, progress);
      Hd2SpritePack.removeGeneration(classic);
      return new Prepared(null, "Existing classic game and campaign files kept.");
    }
    ContentImportTransaction transaction = ContentImportTransaction.begin(gameDirectory);
    boolean success = false;
    try {
      File output = transaction.output(), scratch = transaction.scratch();
      prepareFiles(classic, progress);
      Map<String, File> core = new TreeMap<>(), media = new TreeMap<>();
      collect(classic, classic, core, media);
      validateCore(core);
      File archive = new File(scratch, "classic-core.mpq");
      List<String> namesToInstall = refresh175 ? Arrays.asList(CORE) : missing;
      File folder = new File(output, "mpq");
      if (!namesToInstall.isEmpty()) {
        Files.createDirectories(folder.toPath());
        archive = new File(folder, namesToInstall.get(0));
      }
      // Build the first archive in the transaction output. FAT/exFAT cannot hard-link
      // the aliases and would otherwise hold a fourth full copy in scratch.
      InstallationArchive140.write(archive, core, progress);
      if (!namesToInstall.isEmpty()) LocaleAvailability150.recordConvertedVoices(generation, output, core, UnitDialogue218.paths(core));
      for (int i = 1; i < namesToInstall.size(); i++) linkOrCopy(archive, new File(folder, namesToInstall.get(i)));
      MissionBundle.Progress updates = value -> {
        try { RemasteredPack.check(progress, value, 0, 0); }
        catch (IOException cancelled) { throw new UncheckedIOException(cancelled); }
      };
      // New core archives already carry every converted menu asset. This bundle
      // also supplies the original menu fonts when core archives were retained.
      if (refresh175 || !ProjectFiles.existing(gameDirectory, InterfaceData.NAME).isFile()) {
        try (FileInputStream in = new FileInputStream(archive)) {
          InterfaceData.importArchive(in.getChannel(), output, updates);
        }
      }
      int campaigns = 0;
      if (!media.isEmpty()) {
        File mediaArchive = new File(scratch, "classic-campaigns.mpq");
        // Presentation palettes and textures are needed by the opening scripts.
        for (Map.Entry<String, File> item : core.entrySet())
          if (item.getKey().startsWith("glue/") || item.getKey().startsWith("font/")) media.put(item.getKey(), item.getValue());
        InstallationArchive140.write(mediaArchive, media, progress, true);
        for (boolean expansion : new boolean[]{false, true}) {
          boolean available = false;
          for (Object[] row : CampaignCatalog.ALL) {
            int code = (Integer)row[0];
            if (CampaignCatalog.expansion(code) == expansion) {
              List<String> paths = names.forMission(CampaignCatalog.id(code));
              if (!paths.isEmpty() && media.containsKey(paths.get(0).replace('\\', '/').toLowerCase(Locale.ROOT))) available = true;
            }
          }
          if (available) try (FileInputStream in = new FileInputStream(mediaArchive)) {
            GameContent.install(in.getChannel(), output, expansion, names, updates, true);
          }
        }
      }
      File[] staged = output.listFiles();
      if (staged == null) throw new IOException("Cannot read converted content.");
      for (File file : staged) {
        if (file.isDirectory()) continue;
        // Existing campaigns/music/interface win; importing graphics must never
        // silently switch a working multiplayer installation or edited campaign.
        if (!refresh175 && ProjectFiles.existing(gameDirectory, file.getName()).exists()) Files.delete(file.toPath());
        else for (Object[] row : CampaignCatalog.ALL) if (file.getName().equals(CampaignData.filename(CampaignCatalog.id((Integer)row[0])))) { campaigns++; break; }
      }
      RemasteredLocales149.prepare(generation, gameDirectory, output, names, progress);
      RemasteredPack.check(progress, "Checking classic content…", 1, 1);
      CoreImport175.stage(gameDirectory, output);
      String summary = refresh175 ? "Classic game data refreshed from your Remastered installation." : missing.isEmpty() ? "Existing classic game archives kept." : "Classic game data installed from your Remastered installation.";
      if (campaigns > 0) summary += " " + campaigns + " campaign maps added.";
      summary += refresh175 ? " Available campaign and interface files were refreshed." : " Existing patch and campaign files were kept.";
      boolean movies = true;
      for (String name : CinematicCatalog.names()) {
        File movie = new File(generation, "classic-webm/" + name.replace('\\', '/').replace(".smk", ".webm"));
        if (!movie.isFile() || movie.length() == 0) { movies = false; break; }
      }
      if (movies) summary += "\nClassic cinematic movies are available from this installation.";
      String build = buildVersion(generation);
      if (!build.isEmpty()) summary += "\nSource: StarCraft " + build + ".";
      Prepared prepared = new Prepared(transaction, summary);
      success = true;
      // Converted MPQs and content bundles now own the data. Raw extraction is
      // temporary and is never kept as a second copy in the graphics generation.
      Hd2SpritePack.removeGeneration(classic);
      return prepared;
    } catch (UncheckedIOException error) { throw error.getCause(); }
    finally { if (!success) transaction.close(); }
  }

  static void prepareFiles(File root, RemasteredPack.Progress progress) throws IOException {
    ClassicImages140.convert(root, progress);
    ClassicStrings140.convert(root);
    alias(root, "unit/cmdicons/cmdicons.grp", "unit/cmdbtns/cmdicons.grp");
    alias(root, "game/ticon.pcx", "unit/cmdbtns/ticon.pcx");
    String[] races = {"zerg", "terran", "protoss"};
    for (String race : races) {
      alias(root, "game/consoles/" + race + "/cmdbtns.grp", "unit/cmdbtns/" + race.charAt(0) + "cmdbtns.grp");
      alias(root, "game/consoles/" + race + "/dlg.grp", "dlgs/" + race + ".grp");
    }
    ClassicImages140.panels(root);
    File rez = new File(root, "rez"), labelsFile = new File(rez, "rc3.json");
    if (!labelsFile.isFile()) throw new IOException("The installation is missing its classic menu text (rc3.json).");
    Map<String, String> labels = ClassicLayouts140.labels(Files.readAllBytes(labelsFile.toPath()));
    File[] files = rez.listFiles(); if (files == null) throw new IOException("Classic menu layouts are missing.");
    Arrays.sort(files, Comparator.comparing(File::getName));
    Set<String> supported = new HashSet<>(Arrays.asList("glumain", "glucmpgn", "gluexpcmpgn", "glulogin", "gluload", "gluconn", "gluchat", "glugamelobby", "glujoin", "glucustm", "gluhist", "glugamemode", "glurdyz", "glurdyt", "glurdyp", "gamemenu", "options", "abrtmenu", "statres", "statdata", "statlb", "statbtnt", "statbtnp", "statbtnz", "gluscore"));
    for (File file : files) if (file.getName().endsWith(".ui.json") && supported.contains(file.getName().substring(0, file.getName().length()-8))) {
      RemasteredPack.check(progress, "Preparing classic menu layouts…", 0, 0);
      String name = file.getName().substring(0, file.getName().length() - 8);
      if (name.equals("glugamelobby")) name = "gluchat";
      byte[] bin = ClassicLayouts140.convert(name, Files.readAllBytes(file.toPath()), labels);
      if (bin != null && bin.length > 0) Files.write(new File(rez, name + ".bin").toPath(), bin);
    }
  }

  private static boolean complete(File directory) {
    for (String name : CORE) if (!new File(new File(directory, "mpq"), name).isFile()) return false;
    for (Object[] row : CampaignCatalog.ALL) if (!ProjectFiles.existing(directory,
        CampaignData.filename(CampaignCatalog.id((Integer)row[0]))).isFile()) return false;
    for (String name : new String[]{InterfaceData.NAME, MusicData.NAME, "StarDroid-Music-BroodWar.zip", StoryData.NAME, "StarDroid-Story-BroodWar.zip"})
      if (!ProjectFiles.existing(directory, name).isFile()) return false;
    return true;
  }
  private static String buildVersion(File generation) throws IOException {
    File source = new File(generation, "source-build.info");
    if (!source.isFile() || source.length() > 1048576) return "";
    List<String> lines = Files.readAllLines(source.toPath(), java.nio.charset.StandardCharsets.UTF_8);
    if (lines.size() < 2) return "";
    String[] header = lines.get(0).split("\\|", -1); int version = -1, active = -1;
    for(int i=0;i<header.length;i++){if(header[i].startsWith("Version!"))version=i;if(header[i].startsWith("Active!"))active=i;}
    for(int i=1;i<lines.size();i++) {String[] fields=lines.get(i).split("\\|",-1);
      if(version>=0&&active>=0&&version<fields.length&&active<fields.length&&fields[active].equals("1")&&fields[version].matches("[0-9]+(?:\\.[0-9]+){1,5}")) return fields[version];}
    return "";
  }

  private static void alias(File root, String from, String to) throws IOException {
    File source = new File(root, from), destination = new File(root, to);
    if (!destination.exists() && source.isFile()) {
      Files.createDirectories(destination.getParentFile().toPath()); linkOrCopy(source, destination);
    }
  }
  private static void linkOrCopy(File from, File to) throws IOException {
    try { Files.createLink(to.toPath(), from.toPath()); }
    catch (UnsupportedOperationException | IOException noLinks) {
      if (Files.exists(to.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("Classic content staging destination already exists.", noLinks);
      Files.copy(from.toPath(), to.toPath());
      try (RandomAccessFile file = new RandomAccessFile(to, "rw")) { file.getFD().sync(); }
    }
  }
  private static void collect(File root, File dir, Map<String, File> core, Map<String, File> media) throws IOException {
    File[] files = dir.listFiles(); if (files == null) throw new IOException("Cannot read classic installation files.");
    Arrays.sort(files, Comparator.comparing(File::getName));
    for (File file : files) {
      if (Files.isSymbolicLink(file.toPath())) throw new IOException("Classic installation paths cannot contain links.");
      if (file.isDirectory()) { collect(root, file, core, media); continue; }
      String name = RemasteredPack.safePath(root.toPath().relativize(file.toPath()).toString());
      if (name.equals("stardroid-unit-voice-sources.tsv")) continue;
      if (name.endsWith(".dds") || name.endsWith(".json") || name.endsWith(".xml")) continue;
      if (name.startsWith("campaign/") || name.startsWith("music/") || name.startsWith("rez/") && name.endsWith(".txt")) media.put(name, file);
      else core.put(name, file);
    }
  }
  private static void validateCore(Map<String, File> files) throws IOException {
    String[] required = {"arr/units.dat", "arr/weapons.dat", "arr/flingy.dat", "arr/sprites.dat", "arr/images.dat", "arr/images.tbl",
        "arr/sfxdata.dat", "arr/sfxdata.tbl", "arr/portdata.dat", "arr/portdata.tbl", "arr/orders.dat", "arr/techdata.dat", "arr/upgrades.dat",
        "scripts/iscript.bin", "scripts/aiscript.bin", "scripts/bwscript.bin", "rez/stat_txt.tbl", "rez/network.tbl", "rez/tips.tbl", "game/tunit.pcx",
        "font/font8.fnt", "font/font10.fnt", "font/font16.fnt", "unit/cmdbtns/cmdicons.grp", "rez/glumain.bin", "rez/statres.bin", "rez/statdata.bin"};
    for (String name : required) require(files, name);
    for (String race : new String[]{"t", "p", "z"}) { require(files, "game/" + race + "console.pcx"); require(files, "rez/statbtn" + race + ".bin"); }
    for (String tileset : new String[]{"badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight"})
      for (String ext : new String[]{"cv5", "vf4", "vx4ex", "vr4", "wpe"}) require(files, "tileset/" + tileset + "." + ext);
    int[][] dat = {{19876,0},{5460,1},{3135,2},{3229,3},{37962,4}};
    for(int[] item:dat) if(files.get(required[item[1]]).length()!=item[0])
      throw new IOException("This installation uses an unsupported classic data-table format: " + required[item[1]] + ".");
  }
  private static void require(Map<String, File> files, String name) throws IOException {
    File file = files.get(name); if (file == null || file.length() == 0) throw new IOException("The installation is missing classic content: " + name + ".");
  }
  private static final class Prepared implements RemasteredPack.Prepared {
    private final ContentImportTransaction transaction;
    private final String summary;
    Prepared(ContentImportTransaction transaction, String summary) { this.transaction = transaction; this.summary = summary; }
    public String summary() { return summary; }
    public File stageGraphicsPointer(File root) throws IOException {
      return transaction == null ? null : transaction.stageGraphicsPointer(root);
    }
    public void commit() throws IOException {
      if (transaction == null) return;
      File[] entries = transaction.output().listFiles();
      if (entries == null || entries.length == 0) return;
      if (new File(transaction.output(),"mpq/"+LocaleAvailability150.UNIT_VOICE_RECEIPT).isFile())
        transaction.commitWithFinalizer(LocaleAvailability150::bindConvertedVoices);
      else transaction.commit();
    }
    public void close() throws IOException { if (transaction != null) transaction.close(); }
  }
  private RemasteredClassic140() {}
}
