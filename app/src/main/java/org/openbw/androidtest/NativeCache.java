package org.openbw.androidtest;

import java.io.File;
import java.nio.file.Files;

/** Reclaim abandoned work files only, before the first import/game in this process. */
final class NativeCache {
  private static boolean started;
  static File engineDirectory(File data, File internal, File cache) {
    return new File(data.equals(internal) ? cache : data, "native-mpq");
  }
  static void retireInternalArchives(File cache, File engine) {
    File old = new File(cache, "native-mpq");
    if (old.equals(engine)) return;
    discardDerivedArchives(old);
    clean(engine, true);
  }
  static void discardDerivedArchives(File old) {
    if (Files.isSymbolicLink(old.toPath())) return;
    File[] derived = old.listFiles((dir,name) -> name.matches("(?:content[0-6]|mission|launch-title-music201|cinematic)\\.(?:mpq|stamp|tmp)"));
    if (derived != null) for (File file : derived) if (file.isFile()) file.delete();
  }
  static synchronized void beginSession(File cache) {
    if (started) return;
    started = true;
    clean(cache, false);
    clean(new File(cache, "native-mpq"), true);
  }
  private static void clean(File directory, boolean engine) {
    if (Files.isSymbolicLink(directory.toPath())) return;
    File[] files = directory.listFiles();
    if (files == null) return;
    for (File file : files) {
      String name = file.getName();
      boolean temporary = name.matches("(?:map-import-|mission-export-|mission-map-|save-import-|saved-map-).+")
          || engine && (name.matches("(?:content[0-6]|mission)\\.tmp")
              || name.matches("cinematic\\.(?:mpq|stamp|tmp)"));
      if (temporary && file.isFile() && !Files.isSymbolicLink(file.toPath())) file.delete();
    }
  }
}
