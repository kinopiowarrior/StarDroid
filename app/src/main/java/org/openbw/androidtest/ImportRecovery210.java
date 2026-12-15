package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;

/** Cold-process import recovery, before any renderer or importer owns the disk state. */
final class ImportRecovery210 {
  static void run(File data, File graphics, File work, File cache, File engine) throws IOException {
    for (File root : new File[]{data, graphics, work, cache}) ContentImportTransaction.resumeDeletion(root);
    ContentImportTransaction.recover(data, true);
    for (File parent : new File[]{work, cache}) {
      if (Files.isSymbolicLink(parent.toPath())) continue;
      File[] stages = parent.listFiles((dir,name) -> name.matches("archive-import-[0-9]+"));
      if (stages != null) for (File stage : stages) ContentImportTransaction.retire(stage);
    }
    if (Files.isDirectory(graphics.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      File active = Hd2SpritePack.current(graphics);
      boolean selected = active != null && ImportGeneration160.current(active);
      boolean noPointer = Files.notExists(new File(graphics, "current").toPath(), LinkOption.NOFOLLOW_LINKS);
      File[] files = graphics.listFiles();
      if (files != null) for (File file : files) {
        String name = file.getName();
        if (name.matches("(?:move|import)-[0-9]+")) {
          ContentImportTransaction.retire(file);
        } else if (name.matches("pack-(?:move-)?[0-9]+") && !file.equals(active)) {
          // With an unreadable or missing pointer preserve completed legacy packs for recovery.
          boolean unfinished = noPointer && Files.notExists(new File(file, "pack-info.txt").toPath())
              && !ImportGeneration160.current(file);
          if (selected || unfinished) ContentImportTransaction.retire(file);
        }
      }
    }
    NativeCache.retireInternalArchives(cache, engine);
  }
  private ImportRecovery210() {}
}
