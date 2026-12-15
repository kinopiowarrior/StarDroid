package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Same-filesystem content replacement with rollback and interrupted-import recovery. */
final class ContentImportTransaction implements AutoCloseable {
  private static final String DIRECTORY = "content-import.pending";
  private static final int MAGIC = 0x53444931, MAX_FILES = 128;
  private static final String RETIRED = "retired-import-210-";
  private static final java.util.concurrent.Executor RECLAIM =
      java.util.concurrent.Executors.newSingleThreadExecutor(job -> {
        Thread worker = new Thread(job, "StarDroid import cleanup");
        worker.setDaemon(true);
        worker.setPriority(Thread.MIN_PRIORITY);
        return worker;
      });
  private static final Set<File> deleting = new HashSet<>();
  private static final Set<String> ACTIVE = new HashSet<String>();
  interface Finalizer { void finish(File root) throws IOException; }
  interface Moves { void move(File source, File target) throws IOException; }
  private static final Moves ATOMIC = (source, target) -> Files.move(source.toPath(), target.toPath(),
      StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
  private final File root, work, output, backups;
  private final String key;
  private boolean keepRecovery, closed;

  private ContentImportTransaction(File directory) throws IOException {
    root = directory.getCanonicalFile(); key = root.getPath();
    synchronized (ACTIVE) {
      if (ACTIVE.contains(key)) throw new IOException("Another game-data import is already running.");
      recoverLocked(root, false);
      if (!root.isDirectory() && !root.mkdirs()) throw new IOException("Cannot create the game-data folder.");
      work = new File(root, DIRECTORY); output = new File(work, "output"); backups = new File(work, "backup");
      if (!work.mkdir()) throw new IOException("Cannot create the game-data import staging folder.");
      try {
        writeMarker(new File(work, "owner"));
        if (!output.mkdir() || !backups.mkdir()) throw new IOException("Cannot create the game-data import staging folder.");
      } catch (IOException error) { removeTree(work); throw error; }
      ACTIVE.add(key);
    }
  }
  static ContentImportTransaction begin(File directory) throws IOException { return new ContentImportTransaction(directory); }
  File output() { return output; }
  File stageGraphicsPointer(File graphicsRoot) throws IOException {
    if (!new File(root,"hd2-unit-sprites").equals(graphicsRoot.getCanonicalFile()))
      return null; // A separate legacy graphics volume cannot join this filesystem transaction.
    File staged = new File(output, "hd2-unit-sprites");
    Files.createDirectory(staged.toPath());
    return staged;
  }
  File scratch() throws IOException {
    File scratch = new File(work, "scratch");
    if (!scratch.isDirectory() && !scratch.mkdir()) throw new IOException("Cannot create the import scratch folder.");
    return scratch;
  }

  /** Safe during Activity recreation: a live importer owns its journal until close. */
  static void recover(File directory) throws IOException {
    recover(directory, false);
  }
  static void recover(File directory, boolean deferDeletion) throws IOException {
    File root = directory.getCanonicalFile();
    synchronized (ACTIVE) {
      if (!ACTIVE.contains(root.getPath())) recoverLocked(root, deferDeletion);
    }
  }
  private static void recoverLocked(File root, boolean deferDeletion) throws IOException {
    File work = new File(root, DIRECTORY);
    if (!Files.exists(work.toPath(), LinkOption.NOFOLLOW_LINKS)) return;
    if (!Files.isDirectory(work.toPath(), LinkOption.NOFOLLOW_LINKS))
      throw new IOException("The interrupted-import staging path is not a folder.");
    File owner = new File(work, "owner");
    if (!Files.exists(owner.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      String[] entries = work.list();
      if (entries != null && entries.length == 0) { Files.delete(work.toPath()); return; }
      throw recoveryError();
    }
    requireMarker(owner);
    File journal = new File(work, "journal"), complete = new File(work, "committed");
    if (Files.exists(complete.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      requireMarker(complete);
    } else if (Files.exists(journal.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      List<Record> records = readJournal(journal);
      restore(root, new File(work, "backup"), records, ATOMIC);
    }
    // Only retire the journal after all of its replacements have been recovered.
    if (!deferDeletion || !retire(work)) removeTree(work);
  }

  static boolean retire(File obsolete) {
    File retired = new File(obsolete.getParentFile(), RETIRED + UUID.randomUUID());
    if (!obsolete.renameTo(retired)) return false;
    scheduleDeletion(retired);
    return true;
  }
  static void resumeDeletion(File parent) {
    if (Files.isSymbolicLink(parent.toPath())) return;
    File[] pending = parent.listFiles((dir,name) -> name.matches(RETIRED + "[0-9a-f-]{36}"));
    if (pending != null) for (File file : pending) scheduleDeletion(file);
  }
  private static void scheduleDeletion(File file) {
    synchronized (deleting) { if (!deleting.add(file)) return; }
    RECLAIM.execute(() -> {
      try { removeTree(file); }
      catch (IOException | SecurityException unavailable) { /* Retry after the volume is mounted again. */ }
      finally { synchronized (deleting) { deleting.remove(file); } }
    });
  }

  void commit() throws IOException { commit(ATOMIC); }
  void commitWithFinalizer(Finalizer finish) throws IOException { commit(ATOMIC,finish); }
  void commit(Moves moves) throws IOException { commit(moves,null); }
  private void commit(Moves moves,Finalizer finish) throws IOException {
    if (closed) throw new IOException("The game-data import is already closed.");
    List<String> names = new ArrayList<String>(); collect(output, "", names);
    if (names.isEmpty() || names.size() > MAX_FILES) throw new IOException("No supported game data was found.");
    Collections.sort(names); List<Record> records = new ArrayList<Record>();
    for (String name : names) {
      File destination = target(root, name);
      boolean previous = Files.exists(destination.toPath(), LinkOption.NOFOLLOW_LINKS);
      if (previous) requireRegular(destination);
      records.add(new Record(name, previous));
    }
    writeJournal(new File(work, "journal"), records);
    keepRecovery = true;
    try {
      for (int i = 0; i < records.size(); i++) {
        Record record = records.get(i); File destination = target(root, record.name);
        if (record.previous) moves.move(destination, new File(backups, Integer.toString(i)));
        moves.move(new File(output, record.name), destination);
      }
      if(finish!=null)finish.finish(root);
      File marker = new File(work, "committed.tmp");
      writeMarker(marker);
      ATOMIC.move(marker, new File(work, "committed"));
      keepRecovery = false;
    } catch (Exception failure) {
      IOException error = failure instanceof IOException ? (IOException) failure : new IOException("Game-data replacement failed.", failure);
      try { restore(root, backups, records, ATOMIC); keepRecovery = false; }
      catch (IOException rollback) { error.addSuppressed(rollback); throw new IOException("Import failed. Original files were kept in the recovery folder; reopen the app to restore them.", error); }
      throw error;
    }
  }
  private static void collect(File directory, String prefix, List<String> names) throws IOException {
    File[] files = directory.listFiles(); if (files == null) throw new IOException("Cannot read staged game data.");
    for (File file : files) {
      String relative = prefix + file.getName();
      if ((relative.equals("mpq") || relative.equals("hd2-unit-sprites"))
          && Files.isDirectory(file.toPath(), LinkOption.NOFOLLOW_LINKS)) collect(file, relative+"/", names);
      else { requireRegular(file); if (!allowed(relative)) throw new IOException("Unexpected staged game-data filename."); names.add(relative); }
      if (names.size() > MAX_FILES) throw new IOException("Too many game-data files.");
    }
  }
  private static boolean allowed(String name) {
    if (name.equals(CoreImport175.RECEIPT) || name.equals("mpq/stardroid-unit-voices.tsv") || name.equals("hd2-unit-sprites/current")) return true;
    if (name.equals("mpq/STARDAT.MPQ") || name.equals("mpq/BROODAT.MPQ") || name.equals("mpq/patch_rt.mpq")) return true;
    if (name.matches("StarDroid-(?:Music|Story|Cinematics)(?:-BroodWar)?\\.zip") || name.equals("StarDroid-Interface.zip")) return true;
    for (Object[] row : CampaignCatalog.ALL) {
      String id = CampaignCatalog.id((Integer) row[0]);
      if (name.equals("StarDroid-" + Character.toUpperCase(id.charAt(0)) + id.substring(1) + ".zip")) return true;
    }
    return false;
  }
  private static File target(File root, String name) throws IOException {
    if (!allowed(name)) throw recoveryError();
    if (name.equals("hd2-unit-sprites/current") &&
        !Files.isDirectory(new File(root, "hd2-unit-sprites").toPath(), LinkOption.NOFOLLOW_LINKS))
      throw new IOException("The graphics destination is unavailable.");
    if (name.startsWith("mpq/")) {
      File mpq = new File(root, "mpq");
      if (!Files.exists(mpq.toPath(), LinkOption.NOFOLLOW_LINKS) && !mpq.mkdir()) throw new IOException("Cannot create the MPQ folder.");
      if (!Files.isDirectory(mpq.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("The MPQ destination is not a normal folder.");
    }
    return new File(root, name);
  }
  private static final class Record {
    final String name; final boolean previous;
    Record(String name, boolean previous) { this.name = name; this.previous = previous; }
  }
  private static void writeJournal(File journal, List<Record> records) throws IOException {
    File pending = new File(journal.getParentFile(), "journal.tmp");
    try (FileOutputStream file = new FileOutputStream(pending); DataOutputStream out = new DataOutputStream(file)) {
      out.writeInt(MAGIC); out.writeInt(records.size());
      for (Record record : records) { out.writeUTF(record.name); out.writeBoolean(record.previous); }
      out.flush(); file.getFD().sync();
    }
    ATOMIC.move(pending, journal);
  }
  private static List<Record> readJournal(File journal) throws IOException {
    requireRegular(journal); if (journal.length() > 32768) throw recoveryError();
    List<Record> result = new ArrayList<Record>(); Set<String> seen = new HashSet<String>();
    try (DataInputStream in = new DataInputStream(new FileInputStream(journal))) {
      if (in.readInt() != MAGIC) throw recoveryError(); int count = in.readInt();
      if (count < 1 || count > MAX_FILES) throw recoveryError();
      for (int i = 0; i < count; i++) {
        String name = in.readUTF(); boolean previous = in.readBoolean();
        if (!allowed(name) || !seen.add(name)) throw recoveryError();
        result.add(new Record(name, previous));
      }
      if (in.read() != -1) throw recoveryError();
    }
    return result;
  }
  private static void restore(File root, File backups, List<Record> records, Moves moves) throws IOException {
    if (!Files.isDirectory(backups.toPath(), LinkOption.NOFOLLOW_LINKS)) throw recoveryError();
    IOException problem = null;
    for (int i = records.size() - 1; i >= 0; i--) {
      try {
        Record record = records.get(i); File destination = target(root, record.name), backup = new File(backups, Integer.toString(i));
        if (Files.exists(backup.toPath(), LinkOption.NOFOLLOW_LINKS)) {
          requireRegular(backup);
          if (Files.exists(destination.toPath(), LinkOption.NOFOLLOW_LINKS)) requireRegular(destination);
          moves.move(backup, destination);
        } else if (!record.previous) {
          if (Files.exists(destination.toPath(), LinkOption.NOFOLLOW_LINKS)) { requireRegular(destination); Files.delete(destination.toPath()); }
        } else requireRegular(destination);
      } catch (IOException error) { if (problem == null) problem = error; else problem.addSuppressed(error); }
    }
    if (problem != null) throw problem;
  }
  private static void writeMarker(File marker) throws IOException {
    try (FileOutputStream file = new FileOutputStream(marker); DataOutputStream data = new DataOutputStream(file)) {
      data.writeInt(MAGIC); data.flush(); file.getFD().sync();
    }
  }
  private static void requireMarker(File marker) throws IOException {
    requireRegular(marker); if (marker.length() != 4) throw recoveryError();
    try (DataInputStream in = new DataInputStream(new FileInputStream(marker))) { if (in.readInt() != MAGIC) throw recoveryError(); }
  }
  private static void requireRegular(File file) throws IOException {
    if (!Files.isRegularFile(file.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("The game-data path is not a normal file: " + file.getName());
  }
  private static IOException recoveryError() { return new IOException("An interrupted game-data import could not be recovered. Its original backups remain in the recovery folder."); }
  private static void removeTree(File file) throws IOException {
    if (!Files.exists(file.toPath(), LinkOption.NOFOLLOW_LINKS)) return;
    if (Files.isDirectory(file.toPath(), LinkOption.NOFOLLOW_LINKS)) {
      File[] children = file.listFiles(); if (children == null) throw new IOException("Cannot clean the import staging folder.");
      for (File child : children) removeTree(child);
    }
    Files.delete(file.toPath());
  }
  @Override public void close() {
    synchronized (ACTIVE) {
      if (closed) return; closed = true;
      try { if (!keepRecovery) removeTree(work); } catch (IOException ignored) { /* Startup recovery retries cleanup. */ }
      finally { ACTIVE.remove(key); }
    }
  }
}
