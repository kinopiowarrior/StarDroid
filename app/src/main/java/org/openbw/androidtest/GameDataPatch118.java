package org.openbw.androidtest;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Objects;

/** Identifies the active patch archive, independently of the Android/engine version.
 * Runs on the I/O executor. Repacked/localized archives are compared by decoded
 * gameplay data; identical historical patches are reported as a version range.
 * No persistent or size/mtime-only result cache. */
final class GameDataPatch118 {
  static final long MAX_BYTES = 512L * 1024 * 1024;
  // Retained historical reference identifiers; the current catalog records the
  // independently checked version groups instead of assuming a unique release.
  static final String KNOWN_1161 = "0cdf6b90bb4aecdbada88fed031933c7650ef54493d0a4b9fa25bf0ccdde5dcc";
  static final String REFERENCE_1161 = "7cd5f830ee0d97d2039885b71ad6bf84b10faba0a53cb8c6b7d565591f4615dc";

  enum State { KNOWN, UNKNOWN, MISSING, UNAVAILABLE, CHANGED, INVALID, TEST_DATA }
  interface Probe { byte[] read(File archive) throws IOException; }
  private static final Probe NATIVE_PROBE = archive -> {
    try { return NativeBridge.patchData119(archive.getAbsolutePath()); }
    catch (LinkageError missingNativeLibrary) { throw new IOException("Patch reader unavailable", missingNativeLibrary); }
  };

  static final class Result {
    final State state;
    final String sha256, version;
    final boolean contentMatch;
    Result(State state, String sha256) { this(state, sha256, "", false); }
    Result(State state, String sha256, String version, boolean contentMatch) {
      this.state = state; this.sha256 = sha256; this.version = version;
      this.contentMatch = contentMatch;
    }
    String value() {
      switch (state) {
        case KNOWN: return version + (contentMatch ? " (data match)" : "");
        case MISSING: return "No patch file";
        case UNAVAILABLE: return "Unavailable";
        case CHANGED: return "Files changed; reopen options";
        case INVALID: return "Invalid or unsupported patch";
        case TEST_DATA: return "Developer test data — import StarCraft game files";
        default: return "Unrecognized or modified patch";
      }
    }
  }

  static String label(String value) {
    String suffix = " (data match)";
    String display = value.endsWith(suffix)
        ? PortText.text(value.substring(0, value.length() - suffix.length())) + " " + PortText.text("(data match)")
        : PortText.text(value);
    return PortText.text("Game-data patch") + ": " + display;
  }
  static String label(Result result) { return label(result.value()); }

  static Result inspect(File directory) {
    if (directory == null) return new Result(State.UNAVAILABLE, "");
    // This is the canonical archive opened by NativeSurface, not a similarly
    // named download that has never been imported into the active storage.
    return inspectArchive(new File(directory, "patch_rt.mpq"));
  }

  private static boolean unchanged(BasicFileAttributes before, BasicFileAttributes after) {
    return after.isRegularFile() && after.size() == before.size()
        && after.lastModifiedTime().equals(before.lastModifiedTime())
        && Objects.equals(after.fileKey(), before.fileKey());
  }

  private static String hex(byte[] bytes) {
    StringBuilder result = new StringBuilder(bytes.length * 2);
    for (byte value : bytes) {
      int n = value & 255;
      result.append("0123456789abcdef".charAt(n >>> 4));
      result.append("0123456789abcdef".charAt(n & 15));
    }
    return result.toString();
  }

  // The native stream starts with the 14 language-independent gameplay members,
  // followed by release-discriminating interface resources. Hash both scopes:
  // localized interfaces may only identify the wider gameplay-data family.
  private static int coreLength(byte[] data) {
    byte[] magic = {'S','D','P','1','1','9',0,1};
    if (data == null || data.length < magic.length || data.length > 16 * 1024 * 1024) return -1;
    for (int i = 0; i < magic.length; i++) if (data[i] != magic[i]) return -1;
    String[] names = {"arr/units.dat", "arr/weapons.dat", "arr/flingy.dat", "arr/sprites.dat",
        "arr/images.dat", "arr/orders.dat", "arr/techdata.dat", "arr/upgrades.dat",
        "arr/sfxdata.dat", "arr/portdata.dat", "arr/mapdata.dat", "scripts/iscript.bin",
        "scripts/aiscript.bin", "scripts/bwscript.bin"};
    int at = magic.length;
    for (String name : names) {
      if (at > data.length - 4 || u32(data, at) != name.length()) return -1;
      at += 4;
      if (at > data.length - name.length() - 4) return -1;
      for (int i = 0; i < name.length(); i++) if (data[at + i] != (byte)name.charAt(i)) return -1;
      at += name.length(); long size = u32(data, at); at += 4;
      if (size == 0xffffffffL) continue;
      if (size > 2 * 1024 * 1024 || size > data.length - at) return -1;
      at += (int)size;
    }
    return at;
  }

  private static long u32(byte[] data, int at) {
    return (data[at] & 255L) | (data[at + 1] & 255L) << 8
        | (data[at + 2] & 255L) << 16 | (data[at + 3] & 255L) << 24;
  }

  private static String fileHash(File archive, long expected) throws IOException, NoSuchAlgorithmException {
    MessageDigest digest = MessageDigest.getInstance("SHA-256");
    byte[] buffer = new byte[65536]; long total = 0;
    try (FileInputStream in = new FileInputStream(archive)) {
      int count;
      while ((count = in.read(buffer)) != -1) {
        total += count;
        if (total > MAX_BYTES || Thread.currentThread().isInterrupted())
          throw new IOException("Patch inspection cancelled or exceeds limit");
        digest.update(buffer, 0, count);
      }
    }
    return total == expected ? hex(digest.digest()) : null;
  }

  static Result inspectArchive(File archive) { return inspectArchive(archive, NATIVE_PROBE); }

  static Result inspectArchive(File archive, Probe probe) {
    if (archive == null || Thread.currentThread().isInterrupted()) return new Result(State.UNAVAILABLE, "");
    try {
      if (!archive.exists()) return new Result(State.MISSING, "");
      BasicFileAttributes before = Files.readAttributes(archive.toPath(), BasicFileAttributes.class);
      if (!before.isRegularFile()) return new Result(State.UNAVAILABLE, "");
      if (before.size() < 32 || before.size() > MAX_BYTES) return new Result(State.INVALID, "");
      String hash = fileHash(archive, before.size());
      if (hash == null || !unchanged(before, Files.readAttributes(archive.toPath(), BasicFileAttributes.class)))
        return new Result(State.CHANGED, "");
      if (GameImportSource1910.isTestFixtureHash(hash))
        return new Result(State.TEST_DATA, hash);
      String version = PatchCatalog119.archiveVersion(hash);
      if (version != null) return new Result(State.KNOWN, hash, version, false);

      // The probe owns a separate read-only archive and never mounts it in the
      // live engine. All 29 member names, presence and decoded bytes contribute.
      byte[] data = probe.read(archive);
      if (Thread.currentThread().isInterrupted()) return new Result(State.UNAVAILABLE, "");
      // Rehash, not just stat: a replacement with the same size/time must not
      // associate the old file's archive digest with the new file's data digest.
      String afterHash = fileHash(archive, before.size());
      if (!hash.equals(afterHash) || !unchanged(before, Files.readAttributes(archive.toPath(), BasicFileAttributes.class)))
        return new Result(State.CHANGED, "");
      int coreEnd = coreLength(data);
      if (coreEnd < 0)
        return new Result(State.INVALID, hash);
      String contentHash = hex(MessageDigest.getInstance("SHA-256").digest(data));
      version = PatchCatalog119.detailVersion(contentHash);
      if (version == null) {
        MessageDigest core = MessageDigest.getInstance("SHA-256");
        core.update(data, 0, coreEnd);
        version = PatchCatalog119.dataVersion(hex(core.digest()));
      }
      return version == null ? new Result(State.UNKNOWN, hash)
          : new Result(State.KNOWN, hash, version, true);
    } catch (IOException | SecurityException | NoSuchAlgorithmException invalid) {
      return new Result(State.UNAVAILABLE, "");
    }
  }
}
