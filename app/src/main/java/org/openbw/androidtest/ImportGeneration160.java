package org.openbw.androidtest;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.StandardCopyOption;

/** Extraction compatibility, deliberately independent of the application version. */
final class ImportGeneration160 {
  static final int REQUIRED_REVISION = 2;
  static final String RECEIPT = "stardroid-import-revision.txt";
  private static final String MAGIC = "StarDroid asset import 1\n";

  static boolean current(File generation) {
    // Original MPQs are copied intact. A Classic-only installation has no
    // extracted graphics generation and does not need Remastered artwork.
    if (generation == null) return true;
    File receipt = new File(generation, RECEIPT);
    try {
      if (!Files.isDirectory(generation.toPath(), LinkOption.NOFOLLOW_LINKS)
          || !Files.isRegularFile(receipt.toPath(), LinkOption.NOFOLLOW_LINKS)
          || receipt.length() < MAGIC.length() || receipt.length() > 96) return false;
      String value = new String(Files.readAllBytes(receipt.toPath()), StandardCharsets.US_ASCII);
      if (!value.startsWith(MAGIC)) return false;
      String[] fields = value.substring(MAGIC.length()).split("\n", -1);
      return fields.length == 3 && fields[0].matches("[1-9][0-9]{0,5}")
          && Integer.parseInt(fields[0]) >= REQUIRED_REVISION
          && (fields[1].equals("installation") || fields[1].equals("graphics")) && fields[2].isEmpty();
    } catch (IOException | RuntimeException unavailable) { return false; }
  }

  static boolean installationSource(File generation) {
    if (generation == null) return false;
    // These files were produced by the full installation importer. The Blizzard
    // build number alone says nothing about our extraction revision.
    return new File(generation, "source-build.info").exists()
        || new File(generation, "locale-info149.json").exists()
        || new File(generation, "classic-webm").isDirectory();
  }

  static void requireSuitable(File previous, boolean installation) throws IOException {
    if (installationSource(previous) && !installation)
      throw new IOException("This graphics-only import would remove installed Classic and language assets. "
          + "Select the folder containing Data and .build.info, or an archive containing both. "
          + "A sprites-only archive cannot refresh its Classic space backgrounds and language assets. "
          + "Your existing data and saves were kept.");
  }

  static void validatePrepared(File generation, boolean installation) throws IOException {
    if (!installation) return;
    File stars = new File(generation, "sd/tileset/platform.spk");
    File languages = new File(generation, "locale-info149.json");
    if (!Files.isRegularFile(stars.toPath(), LinkOption.NOFOLLOW_LINKS)
        || stars.length() < 1 || stars.length() > (512L << 20)
        || !Files.isRegularFile(languages.toPath(), LinkOption.NOFOLLOW_LINKS)
        || languages.length() < 1 || languages.length() > (1L << 20))
      throw new IOException("The installation did not provide the required Classic space background and language information. "
          + "Import a complete StarCraft installation containing Data and .build.info. Your previous graphics were kept.");
  }

  /** Seal validated graphics before publishing their pointer. */
  static void committed(File generation, boolean installation) throws IOException {
    if (!Files.isDirectory(generation.toPath(), LinkOption.NOFOLLOW_LINKS))
      throw new IOException("Cannot record the completed data import.");
    File pending = new File(generation, RECEIPT + ".pending");
    File receipt = new File(generation, RECEIPT);
    if (Files.exists(pending.toPath(), LinkOption.NOFOLLOW_LINKS)
        || Files.isSymbolicLink(receipt.toPath())) throw new IOException("Invalid import receipt path.");
    boolean sealed = false;
    try {
      try (FileOutputStream out = new FileOutputStream(pending)) {
        out.write((MAGIC + REQUIRED_REVISION + "\n" + (installation ? "installation" : "graphics") + "\n")
            .getBytes(StandardCharsets.US_ASCII));
        out.getFD().sync();
      }
      Files.move(pending.toPath(), receipt.toPath(), StandardCopyOption.ATOMIC_MOVE,
          StandardCopyOption.REPLACE_EXISTING);
      sealed = true;
    } finally {
      // Once the atomic receipt is published, no cleanup failure may turn that
      // successful commit into a reported failure with a misleading fresh mark.
      if (!sealed) try { Files.deleteIfExists(pending.toPath()); } catch (IOException ignored) {}
    }
  }

  static String explanation(File generation) {
    return "StarDroid 1.9 requires a fresh import of your game data before playing.\n\n"
        + (generation != null
            ? (installationSource(generation)
                ? "Import your complete StarCraft installation again: the folder containing Data and .build.info, or an archive containing both."
                : "Re-import StarDat.mpq, BrooDat.mpq and Patch_rt.mpq, plus your graphics archive. You can also import a complete StarCraft installation.")
            : "Re-import all three Classic game files: StarDat.mpq, BrooDat.mpq and Patch_rt.mpq. You can select them together or one at a time, or import a complete StarCraft installation.")
        + "\n\nPlayer IDs, campaign progress, saves, replays, imported maps and settings are kept. The requirement clears only after the imports succeed.";
  }

  private ImportGeneration160() {}
}
