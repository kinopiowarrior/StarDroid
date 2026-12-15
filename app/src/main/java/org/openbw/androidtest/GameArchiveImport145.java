package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Recognize installation archives even when selected through the original-file picker. */
final class GameArchiveImport145 {
  // Installation archives are often larger than the original MPQ import's 4 GiB.
  // Keep the existing installation bounds, streamed extraction and integrity checks.
  static final ArchiveImports.Limits LIMITS = new ArchiveImports.Limits(
      RemasteredPack.MAX_BYTES, RemasteredPack.MAX_BYTES,
      RemasteredPack.MAX_FILE, RemasteredPack.MAX_ENTRIES);

  static ArchiveImports.Limits limits(String name) {
    String lower = name.toLowerCase(Locale.ROOT);
    return lower.endsWith(".mpq") || lower.matches("install(?:\\s*\\([0-9]+\\))?\\.exe")
        ? GameContentImport.LIMITS : LIMITS;
  }

  static boolean accept(String name, long size) throws IOException {
    if (RemasteredPack.archiveCandidate(name, size)) return true;
    // Do not apply original-content size limits to unrelated installation files.
    return GameContentImport.accept(name, 0) && GameContentImport.accept(name, size);
  }

  static boolean remastered(ArchiveImports.Prepared prepared) throws IOException {
    GameImportSource1910.check(prepared, null);
    if (!prepared.archive) return false;
    boolean data = false, original = false;
    for (ArchiveImports.Entry entry : prepared.files) {
      String name = RemasteredPack.safePath(entry.name);
      if (name.equals(".build.info") || name.endsWith("/.build.info")
          || name.matches("(?:.*/)?(?:hd2/anim/(?:(?:carbot|presale)/)?)?main_[0-9]{3}\\.anim")
          || name.matches("(?:.*/)?data/(?:config|indices)/.+")
          || name.matches("(?:.*/)?data/data/(?:data\\.[0-9]+|[^/]+\\.idx)")) return true;
      data |= name.startsWith("data/") || name.contains("/data/");
      original |= GameContentImport.accept(name, 0);
    }
    // Give an incomplete Data-only archive the actionable .build.info error.
    return data && !original;
  }

  static RemasteredPack.Source source(ArchiveImports.Prepared prepared) {
    final List<RemasteredPack.ArchiveFile> files = new ArrayList<>();
    for (ArchiveImports.Entry entry : prepared.files)
      files.add(new RemasteredPack.ArchiveFile(entry.name, entry.file, entry.size));
    // Move the validated expanded files; never copy or extract the archive twice.
    return (target, progress) -> RemasteredPack.stageArchive(files, null, target, progress);
  }

  private GameArchiveImport145() {}
}
