package org.openbw.androidtest;

import android.content.ContentResolver;
import android.database.Cursor;
import android.os.ParcelFileDescriptor;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** Storage Access Framework adapter; only the selected installation's data is copied. */
final class RemasteredDocuments {
  private static final String[] COLUMNS = {
    DocumentsContract.Document.COLUMN_DOCUMENT_ID,
    DocumentsContract.Document.COLUMN_DISPLAY_NAME,
    DocumentsContract.Document.COLUMN_MIME_TYPE,
    DocumentsContract.Document.COLUMN_SIZE
  };
  private static final class Entry {
    String id, name, path;
    boolean directory;
    long size;
    boolean direct;
  }

  static RemasteredPack.Source source(ContentResolver resolver, Uri tree) {
    return source(resolver, tree, DocumentsContract.getTreeDocumentId(tree));
  }

  static RemasteredPack.Source source(ContentResolver resolver, Uri tree, String rootId) {
    return source(resolver, tree, rootId, null, null);
  }

  static RemasteredPack.Source source(ContentResolver resolver, Uri tree, String rootId,
                                      String knownInfoId, File privateView) {
    return new RemasteredPack.Source() {
      @Override public void copyTo(File target, RemasteredPack.Progress progress) throws IOException {
        stage(resolver, tree, rootId, knownInfoId, target, null, progress).close();
      }

      @Override public RemasteredPack.SourceView open(File target, RemasteredPack.Progress progress) throws IOException {
        return stage(resolver, tree, rootId, knownInfoId, target, privateView, progress);
      }
    };
  }

  private static final class ReadView extends RemasteredPack.SourceView {
    final List<ParcelFileDescriptor> handles = new ArrayList<>();
    ReadView(File directory) { super(directory); }

    @Override public void close() {
      Hd2SpritePack.removeGeneration(directory);
      for (ParcelFileDescriptor handle : handles) try { handle.close(); } catch (IOException ignored) {}
      handles.clear();
    }
  }

  private static RemasteredPack.SourceView stage(ContentResolver resolver, Uri tree, String rootId, String knownInfoId,
      File target, File privateView, RemasteredPack.Progress progress) throws IOException {
    List<Entry> root = children(resolver, tree, rootId);
    Entry info = null, data = null;
    for (Entry entry : root) {
      if (entry.name.equalsIgnoreCase(".build.info") && !entry.directory) {
        if (info != null) throw new IOException("Duplicate .build.info files.");
        info = entry;
      }
      if (entry.name.equalsIgnoreCase("Data") && entry.directory) {
        if (data != null) throw new IOException("Duplicate Data folders.");
        data = entry;
      }
    }
    if (info == null && knownInfoId != null) {
      info = new Entry(); info.id = knownInfoId; info.name = ".build.info"; info.size = -1;
    }
    if (info == null || data == null)
      throw new IOException("Select the StarCraft folder containing Data and .build.info. If you selected Data, go back one folder.");
    if (info.size > (1L << 20)) throw new IOException("Invalid .build.info file.");
    info.path = ".build.info";
    List<Entry> files = new ArrayList<>();
    files.add(info);
    Set<String> visited = new HashSet<>();
    visited.add(rootId);
    collect(resolver, tree, data.id, "Data", files, visited, 0, progress);
    long known = 0;
    for (Entry entry : files) if (entry.size > 0) {
      if (entry.size > RemasteredPack.MAX_FILE || known > RemasteredPack.MAX_BYTES - entry.size)
        throw new IOException("Selected installation exceeds the import size limit.");
      known += entry.size;
    }
    ReadView view = null;
    boolean keep = false;
    try {
      if (privateView != null) {
        // This directory lives on the internal private filesystem (SD cards commonly lack symlinks).
        // Clear only our abandoned aliases. The source we link to never belongs to cleanup.
        Hd2SpritePack.removeGeneration(privateView);
        if (privateView.mkdir()) {
          view = new ReadView(privateView);
          for (Entry entry : files) {
            if (view.handles.size() == 64) break;
            if (!entry.path.matches("Data/(data|darch)/data\\.[0-9]{3}")) continue;
            RemasteredPack.check(progress, "Opening StarCraft archive segments…", 0, 0);
            entry.direct = linkSegment(resolver, tree, entry, view);
          }
          if (!view.handles.isEmpty()) {
            // Small/stream-only inputs are copied onto the chosen game storage. The
            // extractor sees them next to direct segments through this temporary tree.
            try {
              for (Entry entry : files) if (!entry.direct) {
                File alias = new File(privateView, entry.path);
                Files.createDirectories(alias.getParentFile().toPath());
                Files.createSymbolicLink(alias.toPath(), new File(target, entry.path).getAbsoluteFile().toPath());
              }
            } catch (IOException | UnsupportedOperationException | SecurityException unavailable) {
              view.close(); view = null;
              for (Entry entry : files) entry.direct = false;
            }
          } else { view.close(); view = null; }
        }
      }
      long direct = 0, toCopy = 0;
      boolean unknown = false;
      for (Entry entry : files) {
        if (entry.direct) direct += entry.size;
        else if (entry.size > 0) toCopy += entry.size;
        else unknown = true;
      }
      if (direct > RemasteredPack.MAX_BYTES - toCopy)
        throw new IOException("Selected installation exceeds the import size limit.");
      RemasteredPack.requireSpace(target, toCopy);
      long done = 0, total = unknown ? 0 : toCopy;
      for (Entry entry : files) if (!entry.direct) {
        RemasteredPack.check(progress, "Copying StarCraft data…", done, total);
        Uri uri = DocumentsContract.buildDocumentUriUsingTree(tree, entry.id);
        try (InputStream in = resolver.openInputStream(uri)) {
          if (in == null) throw new IOException("Cannot read " + entry.name + ".");
          done += RemasteredPack.copy(in, new File(target, entry.path), entry.size,
              Math.min(entry == info ? 1L << 20 : RemasteredPack.MAX_FILE, RemasteredPack.MAX_BYTES - direct - done),
              progress, "Copying StarCraft data…", done, total, null);
        }
      }
      keep = true;
      return view == null ? new RemasteredPack.SourceView(target) : view;
    } finally {
      if (view != null && !keep) view.close();
    }
  }

  private static boolean linkSegment(ContentResolver resolver, Uri tree, Entry entry, ReadView view) throws IOException {
    Uri uri = DocumentsContract.buildDocumentUriUsingTree(tree, entry.id);
    ParcelFileDescriptor handle = null;
    try {
      handle = resolver.openFileDescriptor(uri, "r");
      if (handle == null || handle.getStatSize() <= 0) return false;
      File fd = new File("/proc/self/fd/" + handle.getFd());
      // Opening the path as the extractor does catches pipe-backed documents,
      // unreadable descriptors, and providers that only permit sequential reads.
      long length;
      try (RandomAccessFile probe = new RandomAccessFile(fd, "r")) {
        length = probe.length();
        if (length <= 0) return false;
        probe.seek(length - 1);
      }
      if (length > RemasteredPack.MAX_FILE || entry.size >= 0 && entry.size != length) return false;
      File alias = new File(view.directory, entry.path);
      Files.createDirectories(alias.getParentFile().toPath());
      Files.createSymbolicLink(alias.toPath(), fd.toPath());
      view.handles.add(handle); handle = null;
      entry.size = length;
      return true;
    } catch (IOException | UnsupportedOperationException | SecurityException unavailable) {
      return false;
    } finally {
      if (handle != null) try { handle.close(); } catch (IOException ignored) {}
    }
  }

  private static void collect(ContentResolver resolver, Uri tree, String id, String path,
                              List<Entry> files, Set<String> visited, int depth,
                              RemasteredPack.Progress progress) throws IOException {
    if (depth > 16 || !visited.add(id)) throw new IOException("Invalid installation folder structure.");
    RemasteredPack.check(progress, "Checking StarCraft folder…", files.size(), 0);
    Set<String> names = new HashSet<>();
    for (Entry entry : children(resolver, tree, id)) {
      String name = RemasteredPack.safePath(entry.name);
      if (!names.add(name)) throw new IOException("Duplicate installation files.");
      entry.path = path + "/" + name;
      if (entry.directory) collect(resolver, tree, entry.id, entry.path, files, visited, depth + 1, progress);
      else files.add(entry);
      if (files.size() + visited.size() > RemasteredPack.MAX_ENTRIES)
        throw new IOException("The selected folder contains too many files.");
    }
  }

  private static List<Entry> children(ContentResolver resolver, Uri tree, String parent) throws IOException {
    List<Entry> result = new ArrayList<>();
    Uri uri = DocumentsContract.buildChildDocumentsUriUsingTree(tree, parent);
    try (Cursor cursor = resolver.query(uri, COLUMNS, null, null, null)) {
      if (cursor == null) throw new IOException("Cannot read selected folder.");
      while (cursor.moveToNext()) {
        Entry entry = new Entry();
        entry.id = cursor.getString(0);
        entry.name = cursor.getString(1);
        if (entry.id == null || entry.name == null || entry.name.indexOf('/') >= 0 || entry.name.indexOf('\\') >= 0)
          throw new IOException("Invalid file name in selected folder.");
        entry.directory = DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2));
        entry.size = cursor.isNull(3) ? -1 : cursor.getLong(3);
        // Some providers report zero when the size is not known until opening.
        if (entry.size <= 0) entry.size = -1;
        result.add(entry);
        if (result.size() > RemasteredPack.MAX_ENTRIES) throw new IOException("Selected folder is too large.");
      }
    } catch (SecurityException error) {
      throw new IOException("Folder access was lost. Select the StarCraft folder again.", error);
    }
    return result;
  }

  private RemasteredDocuments() {}
}
