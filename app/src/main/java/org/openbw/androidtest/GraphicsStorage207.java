package org.openbw.androidtest;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.FileVisitResult;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;

/** Keeps new graphics and import scratch on the selected game-data volume. */
final class GraphicsStorage207 {
  private static final String GRAPHICS = "hd2-unit-sprites";
  static File destination(File data) { return new File(data, GRAPHICS); }

  static File readRoot(File data, File internal) {
    File target = destination(data);
    // Up to 1.9.25 an SD installation kept its only graphics generation internally.
    if (!data.equals(internal) && data.isDirectory() && !new File(target, "current").exists()) {
      File legacy = destination(internal);
      if (new File(legacy, "current").isFile()) return legacy;
    }
    return target;
  }

  static File workRoot(File data, File internal, File noBackup) {
    return ImportStaging170.directory(data.equals(internal) ? noBackup : data);
  }

  private static MessageDigest sha256() {
    try { return MessageDigest.getInstance("SHA-256"); }
    catch (NoSuchAlgorithmException impossible) { throw new AssertionError(impossible); }
  }

  private static void copyVerified(File from, File to, byte[] buffer) throws IOException {
    long expected = from.length();
    if (expected > to.getParentFile().getUsableSpace() - ImportedDataMove.RESERVE)
      throw new IOException("Not enough space on the destination to move Remastered graphics.");
    MessageDigest actual = sha256();
    long copied = 0;
    try (FileInputStream in = new FileInputStream(from); FileOutputStream out = new FileOutputStream(to)) {
      for (int n; (n = in.read(buffer)) != -1;) {
        out.write(buffer, 0, n);
        actual.update(buffer, 0, n);
        copied += n;
      }
      out.getFD().sync();
    }
    if (expected != copied || to.length() != copied || !Arrays.equals(actual.digest(), ImportedDataMove.hash(to)))
      throw new IOException("Could not verify the copied Remastered graphics.");
  }

  /** Stage the active generation, attach its pointer with the storage preference, then retire the old one. */
  static void move(File sourceData, File targetData, File internal, ImportedDataMove.Check available,
                   ImportedDataMove.Commit changeVolume, ImportedDataMove.Progress progress) throws IOException {
    File sourceRoot = readRoot(sourceData, internal);
    File targetRoot = destination(targetData);
    Hd2SpritePack.Selection source = Hd2SpritePack.selection(sourceRoot);
    boolean sameRoot = sourceRoot.getCanonicalFile().equals(targetRoot.getCanonicalFile());
    if (source.directory == null || sameRoot) {
      if (!sameRoot && Hd2SpritePack.current(targetRoot) != null)
        throw new IOException("The destination already contains other Remastered graphics. Nothing was moved.");
      ImportedDataMove.move(sourceData, targetData, targetData.getUsableSpace(), available, changeVolume, progress);
      return;
    }
    available.check();
    Files.createDirectories(targetRoot.toPath());
    if (Files.isSymbolicLink(targetRoot.toPath()) || Files.isSymbolicLink(sourceRoot.toPath()) ||
        !Files.isDirectory(source.directory.toPath(), LinkOption.NOFOLLOW_LINKS))
      throw new IOException("Invalid Remastered graphics folder.");
    Hd2SpritePack.Selection oldTarget = Hd2SpritePack.selection(targetRoot);
    // A killed copy is never selected. A retry can reclaim partial data even on a nearly full card.
    File[] abandoned = targetRoot.listFiles((dir, name) -> name.startsWith("move-"));
    if (abandoned == null) throw new IOException("Cannot access the destination graphics folder.");
    for (File partial : abandoned) Hd2SpritePack.removeGeneration(partial);
    File copying = Files.createTempDirectory(targetRoot.toPath(), "move-").toFile();
    File staged = new File(targetRoot, "pack-" + copying.getName());
    final Path base = source.directory.toPath();
    byte[] buffer = new byte[256 * 1024];
    boolean[] committed = {false};
    try {
      Files.walkFileTree(base, new SimpleFileVisitor<Path>() {
        @Override public FileVisitResult preVisitDirectory(Path dir, BasicFileAttributes attrs) throws IOException {
          available.check();
          Files.createDirectories(copying.toPath().resolve(base.relativize(dir)));
          return FileVisitResult.CONTINUE;
        }
        @Override public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) throws IOException {
          if (!attrs.isRegularFile()) throw new IOException("Invalid file in Remastered graphics.");
          copyVerified(file.toFile(), copying.toPath().resolve(base.relativize(file)).toFile(), buffer);
          return FileVisitResult.CONTINUE;
        }
      });
      ImportedDataMove.move(sourceData, targetData, targetData.getUsableSpace(), available, () -> {
        available.check();
        Files.move(copying.toPath(), staged.toPath());
        Hd2SpritePack.select(targetRoot, staged, source.enabled, source.carbot);
        try {
          changeVolume.select();
          committed[0] = true;
        } finally {
          if (!committed[0]) {
            if (oldTarget.directory == null) Files.deleteIfExists(new File(targetRoot, "current").toPath());
            else Hd2SpritePack.select(targetRoot, oldTarget.directory, oldTarget.enabled, oldTarget.carbot);
          }
        }
      }, progress);
      // The app's exclusive data lease and renderer shutdown cover the transfer. On ejection leave both copies.
      try {
        available.check();
        if (staged.equals(Hd2SpritePack.current(targetRoot)) && source.directory.equals(Hd2SpritePack.current(sourceRoot))) {
          Files.delete(new File(sourceRoot, "current").toPath());
          Hd2SpritePack.removeGeneration(source.directory);
          retireInactive(sourceRoot);
        }
      } catch (IOException detached) { /* Destination has committed; duplicate files can be reclaimed later. */ }
    } finally {
      Hd2SpritePack.removeGeneration(copying);
      if (!committed[0] && !staged.equals(Hd2SpritePack.current(targetRoot)))
        Hd2SpritePack.removeGeneration(staged);
    }
  }

  private static void retireInactive(File root) {
    File[] files = root.listFiles();
    if (files != null) for (File file : files)
      if (file.getName().startsWith("pack-") || file.getName().startsWith("import-"))
        Hd2SpritePack.removeGeneration(file);
  }

  private GraphicsStorage207() {}
}
