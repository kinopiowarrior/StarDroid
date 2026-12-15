package org.openbw.androidtest;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Objects;
import org.json.*;

/** Optional file diagnostics. Native multiplayer checks remain authoritative. */
final class CoreDataDiagnostics139 {
  private static final String[] NAMES = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
  private static final long MAX_BYTES = 8L * 1024 * 1024 * 1024;
  private static final int MAX_ERROR = 1024;

  private CoreDataDiagnostics139() {}

  /** Caller caches this only while the same installed archives remain open. */
  static JSONObject scan(File directory) throws IOException {
    if (directory == null) throw new IOException("Core game data is unavailable.");
    try {
      JSONArray files = new JSONArray();
      for (String name : NAMES) files.put(fingerprint(new File(directory, name), name));
      return new JSONObject().put("version", 1).put("files", files);
    } catch (JSONException error) {
      throw new IOException("Could not describe the installed core files.", error);
    }
  }

  private static JSONObject fingerprint(File file, String name) throws IOException, JSONException {
    try {
      BasicFileAttributes before = Files.readAttributes(file.toPath(), BasicFileAttributes.class);
      if (!before.isRegularFile() || before.size() > MAX_BYTES)
        throw new IOException("Unsupported core file");
      MessageDigest digest = MessageDigest.getInstance("SHA-256");
      long count = 0;
      byte[] buffer = new byte[64 * 1024];
      try (FileInputStream input = new FileInputStream(file)) {
        int amount;
        while ((amount = input.read(buffer)) != -1) {
          count += amount;
          if (count > before.size() || count > MAX_BYTES)
            throw new IOException("Core file changed while reading");
          digest.update(buffer, 0, amount);
        }
        if (count != input.getChannel().size())
          throw new IOException("Core file changed while reading");
      }
      BasicFileAttributes after = Files.readAttributes(file.toPath(), BasicFileAttributes.class);
      if (!after.isRegularFile() || count != before.size() || count != after.size()
          || !before.lastModifiedTime().equals(after.lastModifiedTime())
          || !Objects.equals(before.fileKey(), after.fileKey()))
        throw new IOException("Core file changed while reading");
      return new JSONObject().put("name", name).put("size", count)
          .put("sha256", hex(digest.digest()));
    } catch (IOException | SecurityException | NoSuchAlgorithmException error) {
      // Never send a device-local storage path to the other player.
      throw new IOException("Cannot fingerprint " + name + ". Check the installed file and try again.", error);
    }
  }

  private static String hex(byte[] bytes) {
    final char[] digits = "0123456789abcdef".toCharArray();
    char[] out = new char[bytes.length * 2];
    for (int i = 0; i < bytes.length; i++) {
      int value = bytes[i] & 255;
      out[i * 2] = digits[value >>> 4];
      out[i * 2 + 1] = digits[value & 15];
    }
    return new String(out);
  }

  private static boolean integer(Object value) {
    return value instanceof Byte || value instanceof Short || value instanceof Integer || value instanceof Long;
  }

  /** An optional, malformed diagnostic never changes multiplayer acceptance. */
  static JSONObject read(JSONObject manifest) {
    if (manifest == null) return null;
    try {
      Object version = manifest.opt("version");
      if (manifest.length() != 2 || !integer(version) || ((Number) version).longValue() != 1) return null;
      JSONArray files = manifest.optJSONArray("files");
      if (files == null || files.length() != NAMES.length) return null;
      JSONObject[] ordered = new JSONObject[NAMES.length];
      for (int i = 0; i < files.length(); i++) {
        JSONObject entry = files.optJSONObject(i);
        if (entry == null || entry.length() != 3) return null;
        Object rawName = entry.opt("name"), rawSize = entry.opt("size"), rawHash = entry.opt("sha256");
        if (!(rawName instanceof String) || !integer(rawSize) || !(rawHash instanceof String)) return null;
        long size = ((Number) rawSize).longValue();
        String hash = (String) rawHash;
        if (size < 0 || size > MAX_BYTES || !hash.matches("[0-9a-f]{64}")) return null;
        int slot = -1;
        for (int n = 0; n < NAMES.length; n++) if (NAMES[n].equals(rawName)) slot = n;
        if (slot < 0 || ordered[slot] != null) return null;
        ordered[slot] = new JSONObject().put("name", NAMES[slot]).put("size", size).put("sha256", hash);
      }
      JSONArray copy = new JSONArray();
      for (JSONObject entry : ordered) { if (entry == null) return null; copy.put(entry); }
      return new JSONObject().put("version", 1).put("files", copy);
    } catch (Exception invalid) {
      return null;
    }
  }

  /** Called only after the existing aggregate core-file check has failed. */
  static String mismatch(JSONObject local, JSONObject remote) {
    local = read(local); remote = read(remote);
    if (local == null || remote == null)
      return "Core game files differ. Compare STARDAT.MPQ, BROODAT.MPQ and patch_rt.mpq in diagnostics, or import the same copies on both devices.";
    try {
      JSONArray ours = local.getJSONArray("files"), theirs = remote.getJSONArray("files");
      StringBuilder names = new StringBuilder();
      for (int i = 0; i < NAMES.length; i++) {
        JSONObject a = ours.getJSONObject(i), b = theirs.getJSONObject(i);
        if (a.getLong("size") != b.getLong("size") || !a.getString("sha256").equals(b.getString("sha256"))) {
          if (names.length() != 0) names.append(", ");
          names.append(NAMES[i]);
        }
      }
      if (names.length() == 0)
        return "Core game checksum differs, but the file details could not isolate it. Return both devices to the menu and try again, then compare diagnostics.";
      return "Different game files: " + names + ".\nImport the same copy of each listed file on both devices.";
    } catch (JSONException invalid) {
      return "Core game files differ. Compare the installed core files in diagnostics.";
    }
  }

  static String format(JSONObject manifest) {
    manifest = read(manifest);
    if (manifest == null) return "Multiplayer core file fingerprints unavailable.";
    StringBuilder out = new StringBuilder("Multiplayer core files (SHA-256)\n");
    try {
      JSONArray files = manifest.getJSONArray("files");
      for (int i = 0; i < NAMES.length; i++) {
        JSONObject entry = files.getJSONObject(i);
        out.append(NAMES[i]).append(": ").append(entry.getLong("size")).append(" bytes\n")
            .append(entry.getString("sha256")).append('\n');
      }
    } catch (JSONException invalid) { return "Multiplayer core file fingerprints unavailable."; }
    return out.toString();
  }

  /** Preserve readable detail without accepting unbounded peer-controlled text. */
  static String errorText(String text) {
    if (text == null) return "Multiplayer connection failed";
    StringBuilder out = new StringBuilder(Math.min(MAX_ERROR, text.length()));
    for (int at = 0; at < text.length();) {
      int point = text.codePointAt(at); at += Character.charCount(point);
      if (point == '\r') {
        if (at < text.length() && text.charAt(at) == '\n') at++;
        point = '\n';
      }
      if (point != '\n' && Character.isISOControl(point)) continue;
      if (point >= Character.MIN_SURROGATE && point <= Character.MAX_SURROGATE) continue;
      if (out.length() + Character.charCount(point) > MAX_ERROR) break;
      out.appendCodePoint(point);
    }
    String result = out.toString().trim();
    return result.isEmpty() ? "Multiplayer connection failed" : result;
  }
}
