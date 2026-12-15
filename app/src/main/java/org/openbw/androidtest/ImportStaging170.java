package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;

/** Active imports are required work, not disposable Android cache entries. */
final class ImportStaging170 {
  static File directory(File noBackupFiles) {
    // This root is app-private, is not subject to cache eviction, and is not
    // backed up. ArchiveImports owns per-import creation, stale cleanup and
    // close/failure cleanup; game data is still committed transactionally.
    return new File(noBackupFiles, "archive-work");
  }
  static void cleanLegacyCache(File cache) {
    try { ArchiveImports.cleanupAbandoned170(cache); }
    catch (IOException ignored) { /* Cache may already have been reclaimed. */ }
  }
  private ImportStaging170() {}
}
